#include "Runtime/Inspection/GridItemRuntimePreview.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/TargetPoint.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureCube.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "Materials/Material.h"
#include "Materials/MaterialInterface.h"
#include "Math/RotationMatrix.h"
#include "Misc/App.h"
#include "PreviewScene.h"
#include "Runtime/Inspection/GridItemPreviewActor.h"
#include "Runtime/GridItemVisualEffectsComponent.h"

namespace
{
	// Keep temporal antialiasing alive for a short burst after each change.
	constexpr int32 StaticSettleFrames = 12;

	bool HasPotentiallyAnimatedMaterial(const UStaticMeshComponent& Component)
	{
		if (!Component.GetStaticMesh()) return false;
		if (Component.GetNumMaterials() == 0) return true;
		for (int32 Index = 0; Index < Component.GetNumMaterials(); ++Index)
		{
			const UMaterialInterface* Material = Component.GetMaterial(Index);
			const UMaterial* Base = Material ? Material->GetMaterial() : nullptr;
			// Only the documented surface masters have a known time-dependent
			// channel (emissive pulse). Unknown shaders remain realtime.
			if (!Base || (Base->GetFName() != TEXT("M_GrimrockSurface_Master") &&
				Base->GetFName() != TEXT("M_GrimrockSurface_Masked_Master")))
			{
				return true;
			}
			float Pulse = 0.0f;
			if (!Material->GetScalarParameterValue(FMaterialParameterInfo(TEXT("EmissivePulseStrength")), Pulse) ||
				!FMath::IsNearlyZero(Pulse))
			{
				return true;
			}
		}
		return false;
	}

	bool AreTextureMipsResident(UStaticMeshComponent& Component)
	{
		TArray<UTexture*> Textures;
		Component.GetUsedTextures(Textures, EMaterialQualityLevel::Num);
		for (const UTexture* Texture : Textures)
		{
			if (const UTexture2D* Texture2D = Cast<UTexture2D>(Texture))
			{
				if (Texture2D->GetNumResidentMips() < Texture2D->GetNumMips()) return false;
			}
		}
		return true;
	}

	bool IsPreparingRenderAssets(UStaticMeshComponent& Component)
	{
		const UStaticMesh* Mesh = Component.GetStaticMesh();
		if (!Mesh)
		{
			return false;
		}
		// UE skips creating a scene proxy while the mesh is compiling and can
		// defer it while the component's graphics pipelines are being prepared.
		if (Mesh->IsCompiling() || Component.IsPSOPrecaching())
		{
			return true;
		}
#if WITH_EDITOR
		for (int32 Index = 0; Index < Component.GetNumMaterials(); ++Index)
		{
			const UMaterialInterface* Material = Component.GetMaterial(Index);
			if (Material && Material->IsCompiling())
			{
				return true;
			}
		}
		TArray<UTexture*> Textures;
		Component.GetUsedTextures(Textures, EMaterialQualityLevel::Num);
		for (const UTexture* Texture : Textures)
		{
			if (Texture && Texture->IsCompiling())
			{
				return true;
			}
		}
#endif
		return false;
	}
}

FGridItemRuntimePreview::FGridItemRuntimePreview() = default;

FGridItemRuntimePreview::~FGridItemRuntimePreview()
{
	Close();
}

bool FGridItemRuntimePreview::Open(UWorld* PlayerWorld, const FGridItemStudioSettings& Settings)
{
	Close();
	if (!IsValid(PlayerWorld) ||
		(PlayerWorld->WorldType != EWorldType::Game && PlayerWorld->WorldType != EWorldType::PIE))
	{
		return false;
	}

	// Match the Asset Viewer light path in an independent Engine preview world.
	Scene = MakeUnique<FPreviewScene>(FPreviewScene::ConstructionValues()
			.SetEditor(false)
			.SetCreatePhysicsScene(false)
			.ShouldSimulatePhysics(false)
			.AllowAudioPlayback(false)
			.SetTransactional(false)
			.SetForceMipsResident(false)
			.SetLightBrightness(FMath::Max(0.0f, Settings.KeyLightIntensity))
			.SetSkyBrightness(FMath::Max(0.0f, Settings.SkyLightIntensity)));
	UWorld* PreviewWorld = Scene->GetWorld();
	if (!PreviewWorld || PreviewWorld == PlayerWorld || PreviewWorld->WorldType != EWorldType::GamePreview)
	{
		Close();
		return false;
	}
	OwnerWorld = PlayerWorld;
	// UGameEngine ticks registered worlds in standalone and Shipping.
	// The studio owns this world's tick in every host.
	PreviewWorld->SetShouldTick(false);

	FActorSpawnParameters Params;
	Params.ObjectFlags = RF_Transient;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Actor = PreviewWorld->SpawnActor<AGridItemPreviewActor>(FVector::ZeroVector, FRotator::ZeroRotator, Params);
	if (!Actor.IsValid())
	{
		Close();
		return false;
	}

	Scene->DirectionalLight->SetMobility(EComponentMobility::Movable);
	Scene->DirectionalLight->SetLightSourceAngle(12.0f);
	Scene->SetSkyCubemap(Actor->GetStudioCubemap());

	UDirectionalLightComponent* Fill = NewObject<UDirectionalLightComponent>(GetTransientPackage(), NAME_None, RF_Transient);
	Fill->SetMobility(EComponentMobility::Movable);
	Fill->SetIntensity(FMath::Max(0.0f, Settings.FillLightIntensity));
	Fill->SetLightSourceAngle(30.0f);
	Fill->SetCastShadows(false);
	Scene->AddComponent(Fill, FTransform::Identity, false);
	FillLight = Fill;

	USceneCaptureComponent2D* CaptureComponent = NewObject<USceneCaptureComponent2D>(GetTransientPackage(), NAME_None, RF_Transient);
	CaptureComponent->SetMobility(EComponentMobility::Movable);
	CaptureComponent->bCaptureEveryFrame = false;
	CaptureComponent->bCaptureOnMovement = false;
	CaptureComponent->bAlwaysPersistRenderingState = true;
	CaptureComponent->bOverride_CustomNearClippingPlane = true;
	CaptureComponent->CustomNearClippingPlane = FGridItemInspectionOrbit::NearClipCm;
	CaptureComponent->CaptureSource = SCS_FinalToneCurveHDR;
	CaptureComponent->ShowFlags.SetMotionBlur(false);
	CaptureComponent->ProfilingEventName = TEXT("ItemExamination");
	FPostProcessSettings& StudioSettings = CaptureComponent->PostProcessSettings;
	StudioSettings.bOverride_DynamicGlobalIlluminationMethod = true;
	StudioSettings.DynamicGlobalIlluminationMethod = EDynamicGlobalIlluminationMethod::None;
	StudioSettings.bOverride_ReflectionMethod = true;
	StudioSettings.ReflectionMethod = EReflectionMethod::None;
	StudioSettings.bOverride_BloomIntensity = true;
	StudioSettings.BloomIntensity = 0.0f;
	StudioSettings.bOverride_VignetteIntensity = true;
	StudioSettings.VignetteIntensity = 0.0f;
	StudioSettings.bOverride_LocalExposureHighlightContrastScale = true;
	StudioSettings.LocalExposureHighlightContrastScale = 1.0f;
	StudioSettings.bOverride_LocalExposureShadowContrastScale = true;
	StudioSettings.LocalExposureShadowContrastScale = 1.0f;
	StudioSettings.bOverride_AutoExposureMethod = true;
	StudioSettings.AutoExposureMethod = AEM_Manual;
	StudioSettings.bOverride_AutoExposureBias = true;
	StudioSettings.AutoExposureBias = FMath::Clamp(Settings.ExposureBias, -8.0f, 8.0f);
	StudioSettings.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
	StudioSettings.AutoExposureApplyPhysicalCameraExposure = false;
	Scene->AddComponent(CaptureComponent, FTransform::Identity, false);
	Camera = CaptureComponent;

	// A single fixed-camera image from an authored dungeon is sufficient:
	// draw it as opaque scene geometry before glass/liquid refraction.
	if (Settings.BackdropMaterial && Settings.BackdropMaterial->GetBlendMode() == BLEND_Opaque &&
		Actor->GetStudioBackdropMesh())
	{
		UStaticMeshComponent* Plane = NewObject<UStaticMeshComponent>(GetTransientPackage(), NAME_None, RF_Transient);
		Plane->SetMobility(EComponentMobility::Movable);
		Plane->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Plane->SetCanEverAffectNavigation(false);
		Plane->SetCastShadow(false);
		Plane->SetStaticMesh(Actor->GetStudioBackdropMesh());
		Plane->SetMaterial(0, Settings.BackdropMaterial.Get());
		Scene->AddComponent(Plane, FTransform::Identity, false);
		Plane->SetTextureForceResidentFlag(true);
		Backdrop = Plane;
	}
	return true;
}

bool FGridItemRuntimePreview::OpenDungeon(APlayerController* Controller, const FGridItemInspectionView& View)
{
	Close();
	UWorld* World = IsValid(Controller) ? Controller->GetWorld() : nullptr;
	if (!World || !Controller->IsLocalController() || !IsValid(Controller->GetViewTarget()) ||
		(World->WorldType != EWorldType::Game && World->WorldType != EWorldType::PIE) || !View.HasMeshReference())
	{
		return false;
	}

	ACameraActor* RoomCamera = nullptr;
	for (TActorIterator<ACameraActor> It(World); It; ++It)
	{
		if (It->ActorHasTag(TEXT("InspectionStudioCamera")))
		{
			if (RoomCamera) return false;
			RoomCamera = *It;
		}
	}
	ATargetPoint* Target = nullptr;
	for (TActorIterator<ATargetPoint> It(World); It; ++It)
	{
		if (It->ActorHasTag(TEXT("InspectionStudioTarget")))
		{
			if (Target) return false;
			Target = *It;
		}
	}
	if (!RoomCamera || !Target || RoomCamera == Controller->GetViewTarget() ||
		RoomCamera->GetLevel() != Target->GetLevel() ||
		FVector::DotProduct(Target->GetActorLocation() - RoomCamera->GetActorLocation(), RoomCamera->GetActorForwardVector()) <= 0.0)
	{
		return false;
	}

	FActorSpawnParameters Params;
	Params.ObjectFlags = RF_Transient;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Actor = World->SpawnActor<AGridItemPreviewActor>(Target->GetActorLocation(), Target->GetActorRotation(), Params);
	if (!Actor.IsValid() || Actor->ApplyPreviewInternal(View, true) != EGridItemPreviewResult::Ready)
	{
		Close();
		return false;
	}
	// Target marks the visual centre, not the mesh's authored handle pivot.
	const FBoxSphereBounds Bounds = Actor->GetPresentationBounds();
	Actor->AddActorWorldOffset(Target->GetActorLocation() - Bounds.Origin);
	DungeonAnchor = FTransform(Target->GetActorRotation(), Target->GetActorLocation());
	DungeonLocalCenter = Actor->GetActorTransform().InverseTransformPosition(Target->GetActorLocation());
	DungeonRadius = Bounds.SphereRadius;
	DungeonRotation = DungeonAnchor.GetRotation();
	DungeonPan = FVector2D::ZeroVector;
	DungeonDistanceFactor = 1.0;
	OwnerWorld = World;
	DungeonController = Controller;
	DungeonCamera = RoomCamera;
	PreviousViewTarget = Controller->GetViewTarget();
	Controller->SetViewTarget(RoomCamera);
	return true;
}

void FGridItemRuntimePreview::Close()
{
	if (DungeonController.IsValid() && DungeonCamera.IsValid() && PreviousViewTarget.IsValid() &&
		DungeonController->GetViewTarget() == DungeonCamera.Get())
	{
		DungeonController->SetViewTarget(PreviousViewTarget.Get());
	}
	DungeonController.Reset();
	DungeonCamera.Reset();
	PreviousViewTarget.Reset();
	Clear();
	if (AGridItemPreviewActor* PreviewActor = Actor.Get())
	{
		PreviewActor->Destroy();
	}
	Actor.Reset();
	if (USceneCaptureComponent2D* CaptureComponent = Camera.Get())
	{
		CaptureComponent->TextureTarget = nullptr;
		if (Scene)
		{
			Scene->RemoveComponent(CaptureComponent);
		}
	}
	Camera.Reset();
	if (Backdrop.IsValid() && Scene)
	{
		Backdrop->SetTextureForceResidentFlag(false);
		Scene->RemoveComponent(Backdrop.Get());
	}
	Backdrop.Reset();
	FillLight.Reset();
	OwnerWorld.Reset();
	Scene.Reset();
	LastRenderedFrame = MAX_uint64;
}

bool FGridItemRuntimePreview::IsOpen() const
{
	return OwnerWorld.IsValid() && Actor.IsValid() &&
		((Scene && Camera.IsValid()) || (DungeonController.IsValid() && DungeonCamera.IsValid()));
}

bool FGridItemRuntimePreview::IsDungeonViewActive() const
{
	return IsOpen() && DungeonController.IsValid() && DungeonCamera.IsValid() &&
		DungeonController->GetViewTarget() == DungeonCamera.Get();
}

UWorld* FGridItemRuntimePreview::GetPreviewWorld() const
{
	return Scene ? Scene->GetWorld() : (DungeonCamera.IsValid() ? OwnerWorld.Get() : nullptr);
}

AGridItemPreviewActor* FGridItemRuntimePreview::GetPreviewActor() const
{
	return Actor.Get();
}

EGridItemPreviewResult FGridItemRuntimePreview::Present(const FGridItemInspectionView& View)
{
	Clear();
	if (!Scene || !IsOpen())
	{
		return EGridItemPreviewResult::InvalidHost;
	}
	const EGridItemPreviewResult Result = Actor->ApplyPreview(View);
	if (Result == EGridItemPreviewResult::Ready)
	{
		const UGridItemVisualEffectsComponent* Effects = Actor->GetPreviewEffects();
		bContinuousCapture = Effects->GetConfiguredEffectCount() > 0 ||
			HasPotentiallyAnimatedMaterial(*Actor->GetPreviewMesh()) ||
			HasPotentiallyAnimatedMaterial(*Actor->GetPreviewOrnament());
		for (int32 Index = 0; Index < Effects->GetConfiguredEffectCount(); ++Index)
		{
			if (Effects->GetEffectComponent(Index))
			{
				Camera->PostProcessSettings.BloomIntensity = 0.675f;
				break;
			}
		}
		Frame();
	}
	return Result;
}

void FGridItemRuntimePreview::Clear()
{
	bCaptureRequested = false;
	bContinuousCapture = true;
	SettleFramesRemaining = 0;
	if (Camera.IsValid())
	{
		Camera->PostProcessSettings.BloomIntensity = 0.0f;
	}
	Orbit.Clear();
	if (AGridItemPreviewActor* PreviewActor = Actor.Get())
	{
		PreviewActor->ClearPreview();
	}
}

void FGridItemRuntimePreview::UpdateCamera()
{
	if (Scene && IsOpen() && Orbit.bReady)
	{
		SettleFramesRemaining = StaticSettleFrames;
		Camera->SetWorldLocationAndRotation(Orbit.CameraLocation(), Orbit.ViewRotation());
		// Keep the two soft sources in the camera's hemisphere as it orbits.
		const FQuat View = Orbit.Orientation;
		Scene->DirectionalLight->SetWorldRotation((View * FRotator(-30.0, 35.0, 0.0).Quaternion()).Rotator());
		FillLight->SetWorldRotation((View * FRotator(10.0, -30.0, 0.0).Quaternion()).Rotator());
	}
}

EGridItemCaptureResult FGridItemRuntimePreview::RenderFrame(float DeltaSeconds, FIntPoint ImageSize)
{
	if (!Scene || !IsOpen() || !Orbit.bReady || !FApp::CanEverRender())
	{
		return EGridItemCaptureResult::Unavailable;
	}
	if (LastRenderedFrame == GFrameCounter)
	{
		return bCaptureRequested ? EGridItemCaptureResult::Ready : EGridItemCaptureResult::WaitingForAssets;
	}
	USceneCaptureComponent2D* CaptureComponent = Camera.Get();
	const FIntPoint Size(FMath::Clamp(ImageSize.X, 1, CaptureResolution), FMath::Clamp(ImageSize.Y, 1, CaptureResolution));
	const bool bSizeChanged = !CaptureComponent->TextureTarget ||
		CaptureComponent->TextureTarget->SizeX != Size.X || CaptureComponent->TextureTarget->SizeY != Size.Y;
	if (bSizeChanged) SettleFramesRemaining = StaticSettleFrames;
	if (bCaptureRequested && !bContinuousCapture && SettleFramesRemaining == 0)
	{
		return EGridItemCaptureResult::Ready; // Keep the last valid image; no world tick or capture.
	}
	USkyLightComponent* SkyLight = Scene->SkyLight;
	if (SkyLight->Cubemap && !SkyLight->GetProcessedSkyTexture())
	{
#if WITH_EDITOR
		if (SkyLight->Cubemap->IsCompiling())
		{
			return EGridItemCaptureResult::WaitingForAssets;
		}
#endif
		// This preview world has no editor viewport to process its HDR environment.
		Scene->UpdateCaptureContents();
	}
	const bool bFirstFrame = !bCaptureRequested;
	if (bFirstFrame && (IsPreparingRenderAssets(*Actor->GetPreviewMesh()) || IsPreparingRenderAssets(*Actor->GetPreviewOrnament()) ||
		(Backdrop.IsValid() && IsPreparingRenderAssets(*Backdrop.Get()))))
	{
		return EGridItemCaptureResult::WaitingForAssets;
	}
	const double Aspect = static_cast<double>(FMath::Max(Size.X, Size.Y)) / FMath::Min(Size.X, Size.Y);
	// SceneCapture's FOV describes its longer axis. Preserve framing on the short axis.
	CaptureComponent->FOVAngle = static_cast<float>(FMath::RadiansToDegrees(2.0 *
		FMath::Atan(FMath::Tan(FMath::DegreesToRadians(Orbit.ViewFov() * 0.5)) * Aspect)));
	if (UStaticMeshComponent* Plane = Backdrop.Get())
	{
		// A camera-facing square behind the entire item, including when
		// orbiting, panning or entering optical detail zoom.
		const double Distance = Orbit.GetDistance() + Orbit.Radius * 4.0;
		const double HalfSize = Distance * FMath::Tan(FMath::DegreesToRadians(CaptureComponent->FOVAngle * 0.5)) * 1.25;
		const FVector Forward = CaptureComponent->GetForwardVector();
		const FQuat Rotation = FRotationMatrix::MakeFromZX(-Forward, CaptureComponent->GetRightVector()).ToQuat();
		const FBoxSphereBounds Bounds = Plane->GetStaticMesh()->GetBounds();
		const FVector Scale(HalfSize / FMath::Max(Bounds.BoxExtent.X, 1.0), HalfSize / FMath::Max(Bounds.BoxExtent.Y, 1.0), 1.0);
		const FVector Center = CaptureComponent->GetComponentLocation() + Forward * Distance;
		Plane->SetWorldTransform(FTransform(Rotation, Center - Rotation.RotateVector(Bounds.Origin * Scale), Scale));
	}
	if (!CaptureComponent->TextureTarget)
	{
		UTextureRenderTarget2D* Target = NewObject<UTextureRenderTarget2D>(CaptureComponent, NAME_None, RF_Transient);
		Target->ClearColor = FLinearColor::Black;
		// Tone-curve output is linear; store in an sRGB texture for Slate.
		// Do not force a linear 8-bit surface or apply a second display gamma.
		Target->RenderTargetFormat = RTF_RGBA8_SRGB;
		Target->bForceLinearGamma = false;
		Target->bAutoGenerateMips = true;
		Target->Filter = TF_Trilinear;
		Target->MipsSamplerFilter = TF_Trilinear;
		Target->InitAutoFormat(Size.X, Size.Y);
		Target->UpdateResourceImmediate(true);
		CaptureComponent->TextureTarget = Target;
	}
	else if (CaptureComponent->TextureTarget->SizeX != Size.X || CaptureComponent->TextureTarget->SizeY != Size.Y)
	{
		CaptureComponent->TextureTarget->ResizeTarget(Size.X, Size.Y);
		CaptureComponent->bCameraCutThisFrame = true;
	}
	LastRenderedFrame = GFrameCounter;
	GetPreviewWorld()->Tick(LEVELTICK_All, DeltaSeconds);
	CaptureComponent->CaptureScene();
	if (!bContinuousCapture)
	{
		// Do not freeze a low-resolution texture or an unfinished sky capture.
		const bool bAssetsReady = (!SkyLight->Cubemap || SkyLight->GetProcessedSkyTexture()) &&
			AreTextureMipsResident(*Actor->GetPreviewMesh()) &&
			AreTextureMipsResident(*Actor->GetPreviewOrnament()) &&
			(!Backdrop.IsValid() || AreTextureMipsResident(*Backdrop.Get()));
		SettleFramesRemaining = bAssetsReady ? FMath::Max(0, SettleFramesRemaining - 1) : StaticSettleFrames;
	}
	bCaptureRequested = true;
	return EGridItemCaptureResult::Ready;
}

UTextureRenderTarget2D* FGridItemRuntimePreview::GetRenderTarget() const
{
	// Do not display a texture left over from another item while loading.
	return Scene && IsOpen() && Orbit.bReady && bCaptureRequested ? Camera->TextureTarget.Get() : nullptr;
}

void FGridItemRuntimePreview::UpdateDungeonObject()
{
	if (!IsDungeonViewActive()) return;
	const FVector Eye = DungeonCamera->GetActorLocation();
	const FVector Ray = DungeonAnchor.GetLocation() - Eye;
	const double InitialDepth = FVector::DotProduct(Ray, DungeonCamera->GetActorForwardVector());
	if (InitialDepth <= KINDA_SMALL_NUMBER) return;

	// Keep the camera and its FOV fixed. Use physical translation, never
	// scale the mesh. Reserve room for the full rotated bounding sphere.
	const double MinDepth = FMath::Min(InitialDepth, DungeonRadius + 15.0);
	const double Depth = FMath::Clamp(InitialDepth * DungeonDistanceFactor, MinDepth, InitialDepth * 1.5);
	DungeonDistanceFactor = Depth / InitialDepth;
	const double HalfFov = FMath::DegreesToRadians(DungeonCamera->GetCameraComponent()->FieldOfView * 0.5);
	const double Width = 2.0 * Depth * FMath::Tan(HalfFov);
	const FVector Center = Eye + Ray * DungeonDistanceFactor +
		DungeonCamera->GetActorRightVector() * (DungeonPan.X * Width) -
		DungeonCamera->GetActorUpVector() * (DungeonPan.Y * Width);
	Actor->SetActorLocationAndRotation(Center - DungeonRotation.RotateVector(DungeonLocalCenter), DungeonRotation);
}

void FGridItemRuntimePreview::Drag(const FVector2D& Delta)
{
	if (IsDungeonViewActive())
	{
		const FQuat Horizontal(FVector::UpVector, FMath::DegreesToRadians(-Delta.X * 0.35));
		const FQuat Vertical(DungeonCamera->GetActorRightVector(), FMath::DegreesToRadians(-Delta.Y * 0.35));
		DungeonRotation = (Horizontal * Vertical * DungeonRotation).GetNormalized();
		UpdateDungeonObject();
		return;
	}
	Orbit.Drag(Delta);
	UpdateCamera();
}

void FGridItemRuntimePreview::Zoom(double WheelDelta)
{
	if (IsDungeonViewActive())
	{
		DungeonDistanceFactor *= FMath::Pow(0.85, FMath::Clamp(WheelDelta, -20.0, 20.0));
		UpdateDungeonObject();
		return;
	}
	Orbit.Zoom(WheelDelta);
	UpdateCamera();
}

void FGridItemRuntimePreview::Pan(const FVector2D& Delta, double ProjectionAxisPixels)
{
	if (IsDungeonViewActive())
	{
		if (ProjectionAxisPixels > 0.0)
		{
			DungeonPan += Delta / ProjectionAxisPixels;
			DungeonPan.X = FMath::Clamp(DungeonPan.X, -0.5, 0.5);
			DungeonPan.Y = FMath::Clamp(DungeonPan.Y, -0.5, 0.5);
			UpdateDungeonObject();
		}
		return;
	}
	Orbit.Pan(Delta, ProjectionAxisPixels);
	UpdateCamera();
}

void FGridItemRuntimePreview::Frame(TOptional<FRotator> Rotation)
{
	if (IsDungeonViewActive())
	{
		DungeonRotation = (DungeonAnchor.GetRotation() * Rotation.Get(FRotator::ZeroRotator).Quaternion().Inverse()).GetNormalized();
		DungeonDistanceFactor = 1.0;
		DungeonPan = FVector2D::ZeroVector;
		UpdateDungeonObject();
		return;
	}
	if (Scene && IsOpen() && Actor->GetPreviewMesh()->GetStaticMesh())
	{
		const FBoxSphereBounds Bounds = Actor->GetPresentationBounds();
		// Favour the broader side of a thin item in the opening three-quarter view.
		const FRotator DefaultRotation(-12.0, Bounds.BoxExtent.X > Bounds.BoxExtent.Y ? 65.0 : 25.0, 0.0);
		Orbit.SetBounds(Bounds, true, Rotation.Get(DefaultRotation), 1.85);
		Camera->bCameraCutThisFrame = true;
		UpdateCamera();
	}
}

#if WITH_DEV_AUTOMATION_TESTS
const USceneCaptureComponent2D* FGridItemRuntimePreview::GetCaptureForTest() const
{
	return Camera.Get();
}

const UStaticMeshComponent* FGridItemRuntimePreview::GetBackdropForTest() const
{
	return Backdrop.Get();
}
#endif
