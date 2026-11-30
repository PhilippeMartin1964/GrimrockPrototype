#include "Runtime/Inspection/GridItemRuntimePreview.h"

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
#include "Materials/MaterialInstanceDynamic.h"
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
	Scene->DirectionalLight->SetLightSourceAngle(FMath::Clamp(Settings.KeyLightSourceAngle, 0.0f, 180.0f));
	Scene->DirectionalLight->SetLightColor(Settings.KeyLightColor);
	Scene->SetSkyCubemap(Settings.EnvironmentCubemap ? Settings.EnvironmentCubemap.Get() : Actor->GetStudioCubemap());
	KeyLightRotation = Settings.KeyLightRotation;
	FillLightRotation = Settings.FillLightRotation;
	BloomIntensity = FMath::Max(0.0f, Settings.BloomIntensity);
	EffectsBloomIntensity = FMath::Max(0.0f, Settings.EffectsBloomIntensity);
	FramingMultiplier = FMath::Clamp(Settings.FramingMultiplier, 1.0f, 5.0f);

	UDirectionalLightComponent* Fill = NewObject<UDirectionalLightComponent>(GetTransientPackage(), NAME_None, RF_Transient);
	Fill->SetMobility(EComponentMobility::Movable);
	Fill->SetIntensity(FMath::Max(0.0f, Settings.FillLightIntensity));
	Fill->SetLightColor(Settings.FillLightColor);
	Fill->SetLightSourceAngle(FMath::Clamp(Settings.FillLightSourceAngle, 0.0f, 180.0f));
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
	StudioSettings.BloomIntensity = BloomIntensity;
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

	// Unlike RenderTarget.ClearColor, opaque geometry contributes to scene
	// color before the glass/liquid translucency and refraction passes.
	if (Settings.bShowBackdrop && Settings.BackdropMesh && Settings.BackdropMaterial &&
		Settings.BackdropMaterial->GetBlendMode() == BLEND_Opaque)
	{
		const FVector Extent = Settings.BackdropMesh->GetBounds().BoxExtent;
		if (Extent.X > KINDA_SMALL_NUMBER && Extent.Y > KINDA_SMALL_NUMBER)
		{
			UStaticMeshComponent* Plane = NewObject<UStaticMeshComponent>(GetTransientPackage(), NAME_None, RF_Transient);
			Plane->SetMobility(EComponentMobility::Movable);
			Plane->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Plane->SetCanEverAffectNavigation(false);
			Plane->SetCastShadow(false);
			Plane->SetStaticMesh(Settings.BackdropMesh);
			UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(Settings.BackdropMaterial.Get(), Plane);
			if (Material)
			{
				FLinearColor ExistingColor;
				if (Material->GetVectorParameterValue(FMaterialParameterInfo(TEXT("BackgroundColor")), ExistingColor))
				{
					Material->SetVectorParameterValue(TEXT("BackgroundColor"), Settings.BackgroundColor);
				}
				Plane->SetMaterial(0, Material);
				Scene->AddComponent(Plane, FTransform::Identity, false);
				Plane->SetTextureForceResidentFlag(true);
				Backdrop = Plane;
			}
		}
	}
	return true;
}

void FGridItemRuntimePreview::Close()
{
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
	return Scene && OwnerWorld.IsValid() && Actor.IsValid() && Camera.IsValid();
}

UWorld* FGridItemRuntimePreview::GetPreviewWorld() const
{
	return Scene ? Scene->GetWorld() : nullptr;
}

AGridItemPreviewActor* FGridItemRuntimePreview::GetPreviewActor() const
{
	return Actor.Get();
}

EGridItemPreviewResult FGridItemRuntimePreview::Present(const FGridItemInspectionView& View)
{
	Clear();
	if (!IsOpen())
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
				Camera->PostProcessSettings.BloomIntensity = EffectsBloomIntensity;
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
		Camera->PostProcessSettings.BloomIntensity = BloomIntensity;
	}
	Orbit.Clear();
	if (AGridItemPreviewActor* PreviewActor = Actor.Get())
	{
		PreviewActor->ClearPreview();
	}
}

void FGridItemRuntimePreview::UpdateCamera()
{
	if (IsOpen() && Orbit.bReady)
	{
		SettleFramesRemaining = StaticSettleFrames;
		Camera->SetWorldLocationAndRotation(Orbit.CameraLocation(), Orbit.ViewRotation());
		// Keep the two soft sources in the camera's hemisphere as it orbits.
		const FQuat View = Orbit.Orientation;
		Scene->DirectionalLight->SetWorldRotation((View * KeyLightRotation.Quaternion()).Rotator());
		FillLight->SetWorldRotation((View * FillLightRotation.Quaternion()).Rotator());
	}
}

EGridItemCaptureResult FGridItemRuntimePreview::RenderFrame(float DeltaSeconds, FIntPoint ImageSize)
{
	if (!IsOpen() || !Orbit.bReady || !FApp::CanEverRender())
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
		const FVector Scale(HalfSize / Bounds.BoxExtent.X, HalfSize / Bounds.BoxExtent.Y, 1.0);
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
	return IsOpen() && Orbit.bReady && bCaptureRequested ? Camera->TextureTarget.Get() : nullptr;
}

void FGridItemRuntimePreview::Drag(const FVector2D& Delta)
{
	Orbit.Drag(Delta);
	UpdateCamera();
}

void FGridItemRuntimePreview::Zoom(double WheelDelta)
{
	Orbit.Zoom(WheelDelta);
	UpdateCamera();
}

void FGridItemRuntimePreview::Pan(const FVector2D& Delta, double ProjectionAxisPixels)
{
	Orbit.Pan(Delta, ProjectionAxisPixels);
	UpdateCamera();
}

void FGridItemRuntimePreview::Frame(TOptional<FRotator> Rotation)
{
	if (IsOpen() && Actor->GetPreviewMesh()->GetStaticMesh())
	{
		const FBoxSphereBounds Bounds = Actor->GetPresentationBounds();
		// Favour the broader side of a thin item in the opening three-quarter view.
		const FRotator DefaultRotation(-12.0, Bounds.BoxExtent.X > Bounds.BoxExtent.Y ? 65.0 : 25.0, 0.0);
		Orbit.SetBounds(Bounds, true, Rotation.Get(DefaultRotation), FramingMultiplier);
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
