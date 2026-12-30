#include "SGridItemWorkshopViewport.h"

#include "Runtime/Combat/GridImpactContact.h"

#include "AdvancedPreviewScene.h"
#include "Components/StaticMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshSocket.h"
#include "CanvasItem.h"
#include "CanvasTypes.h"
#include "EditorViewportClient.h"
#include "SceneManagement.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "NiagaraWorldManager.h"
#include "Input/Events.h"
#include "Input/Reply.h"
#include "InputCoreTypes.h"
#include "Widgets/SNullWidget.h"
#include "Runtime/Inspection/GridItemPreviewActor.h"
#include "UI/UILocalizationText.h"
#include "UObject/UObjectIterator.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#endif

namespace
{
	class FGridWorkshopBlackScene : public FAdvancedPreviewScene
	{
	private:
		static TSet<const UStaticMeshComponent*> SnapshotMeshes()
		{
			TSet<const UStaticMeshComponent*> Existing;
			for (TObjectIterator<UStaticMeshComponent> It; It; ++It)
			{
				Existing.Add(*It);
			}
			return Existing;
		}

		explicit FGridWorkshopBlackScene(const TSet<const UStaticMeshComponent*>& Before)
			: FAdvancedPreviewScene(FPreviewScene::ConstructionValues(), 0.0f)
		{
			// The engine's component array is private in UE 5.5.
			// Use the public floor accessor as an anchor, and identify newly
			// constructed stock components only, before any authored geometry.
			UStaticMeshComponent* Floor = const_cast<UStaticMeshComponent*>(GetFloorMeshComponent());
			if (Floor)
			{
				StockBackdropMeshes.Add(Floor);
				for (TObjectIterator<UStaticMeshComponent> It; It; ++It)
				{
					UStaticMeshComponent* Mesh = *It;
					if (Mesh != Floor && !Before.Contains(Mesh) && !Mesh->IsTemplate() &&
						(Mesh->GetWorld() == GetWorld() || Mesh->GetOuter() == Floor->GetOuter()))
					{
						StockBackdropMeshes.Add(Mesh);
					}
				}
			}
			EnforceBlackBackdrop();
			StudioIntensity = DirectionalLight->Intensity;
			StudioSkyIntensity = SkyLight->Intensity;
			StudioColor = DirectionalLight->GetLightColor();
		}
	public:
		FGridWorkshopBlackScene() : FGridWorkshopBlackScene(SnapshotMeshes()) {}

		virtual FLinearColor GetBackgroundColor() const override { return FLinearColor::Black; }

		void EnforceBlackBackdrop()
		{
			// Asset Viewer refreshes may restore the shared profile's panorama/floor.
			// Direct visibility only: keep the cubemap lighting and the user's profile.
			SetFloorVisibility(false, true);
			SetEnvironmentVisibility(false, true);
			for (const TWeakObjectPtr<UStaticMeshComponent>& Entry : StockBackdropMeshes)
			{
				if (UStaticMeshComponent* Mesh = Entry.Get())
				{
					Mesh->SetVisibility(false);
					Mesh->SetHiddenInGame(true);
				}
			}
		}

#if WITH_DEV_AUTOMATION_TESTS
		const TArray<TWeakObjectPtr<UStaticMeshComponent>>& GetStockBackdropMeshesForTest() const
		{
			return StockBackdropMeshes;
		}
#endif

		void ApplyLighting(EGridWorkshopLighting Lighting)
		{
			// Fixed, identical authoring illumination. Never edit the shared
			// Asset Viewer profile or a production light.
			const bool bStudio = Lighting == EGridWorkshopLighting::Studio;
			const bool bTorch = Lighting == EGridWorkshopLighting::Torch;
			DirectionalLight->SetIntensity(StudioIntensity * (bStudio ? 1.0f : bTorch ? 0.65f : 0.18f));
			DirectionalLight->SetLightColor(bStudio ? StudioColor : bTorch ? FLinearColor(1.0f, 0.55f, 0.22f) : FLinearColor(0.65f, 0.76f, 1.0f), false);
			SkyLight->SetIntensity(StudioSkyIntensity * (bStudio ? 1.0f : bTorch ? 0.18f : 0.12f));
		}

	private:
		TArray<TWeakObjectPtr<UStaticMeshComponent>> StockBackdropMeshes;
		float StudioIntensity = 0.0f;
		float StudioSkyIntensity = 0.0f;
		FLinearColor StudioColor = FLinearColor::White;
	};

	// The event preview owns only its one-shot component, never persistent
	// item effects or other preview actors. Completion may auto-destroy it.
	void StopWorkshopEvent(TWeakObjectPtr<UNiagaraComponent>& Component)
	{
		const TWeakObjectPtr<UNiagaraComponent> Previous = Component;
		Component.Reset();
		if (UNiagaraComponent* Niagara = Previous.Get())
		{
			Niagara->DeactivateImmediate();
		}
		if (UNiagaraComponent* Niagara = Previous.Get())
		{
			Niagara->DestroyComponent();
		}
	}

	// Standalone audition uses the item centre as neutral impact point.
	// Only an authored attack attachment uses the mesh's socket space.
	FTransform WorkshopEventTransform(const FGridVFXVariants& VFX, const FVector& ImpactPoint)
	{
		return FTransform(VFX.RotationOffset, ImpactPoint + VFX.LocationOffset, VFX.Scale);
	}

	// Use the existing native-scale dungeon meshes; no packages are authored.
	UStaticMeshComponent* ShowStageMesh(FAdvancedPreviewScene& Scene, TWeakObjectPtr<UStaticMeshComponent>& Component, const TCHAR* AssetPath, bool bShow)
	{
		if (!bShow)
		{
			if (UStaticMeshComponent* Existing = Component.Get())
			{
				Scene.RemoveComponent(Existing);
				Component.Reset();
			}
			return nullptr;
		}
		if (!Component.IsValid())
		{
			UStaticMesh* Asset = LoadObject<UStaticMesh>(nullptr, AssetPath);
			if (!Asset)
			{
				return nullptr;
			}
			UStaticMeshComponent* NewMesh = NewObject<UStaticMeshComponent>(GetTransientPackage(), NAME_None, RF_Transient);
			NewMesh->SetStaticMesh(Asset);
			NewMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			NewMesh->SetGenerateOverlapEvents(false);
			NewMesh->SetCanEverAffectNavigation(false);
			NewMesh->SetMobility(EComponentMobility::Movable);
			Scene.AddComponent(NewMesh, FTransform::Identity, false);
			Component = NewMesh;
		}
		return Component.Get();
	}
}

// The scene owner is constructed before, and destroyed after, the viewport
// client base. The base must never outlive the preview world it references.
class FGridWorkshopSceneOwner
{
protected:
	explicit FGridWorkshopSceneOwner(TSharedRef<FAdvancedPreviewScene> InScene)
		: SceneOwner(MoveTemp(InScene))
	{
	}

	TSharedRef<FAdvancedPreviewScene> SceneOwner;
};

class FGridItemWorkshopViewportClient : private FGridWorkshopSceneOwner, public FEditorViewportClient
{
public:
	FGridItemWorkshopViewportClient(TSharedRef<FAdvancedPreviewScene> InScene, const TSharedRef<SEditorViewport>& InViewport)
		: FGridWorkshopSceneOwner(InScene)
		, FEditorViewportClient(nullptr, &InScene.Get(), InViewport)
	{
		SetViewportType(LVT_Perspective);
		SetViewMode(VMI_Lit);
		DrawHelper.bDrawGrid = false;
		EngineShowFlags.SetGrid(false);
		EngineShowFlags.SetSelectionOutline(false);
		ExposureSettings.bFixed = true;
		ExposureSettings.FixedEV100 = 0;
		SetRealtime(true);
		// Match the native Niagara editor: the preview view must use its simulation time.
		SetIsSimulateInEditorViewport(true);
		SetViewRotation(FRotator(-12.0, 35.0, 0.0));
		ToggleOrbitCamera(false);
		OverrideNearClipPlane(static_cast<float>(FGridItemInspectionOrbit::NearClipCm));
	}

	virtual FLinearColor GetBackgroundColor() const override { return FLinearColor::Black; }

	void SetInspectionFov(double Degrees)
	{
		ViewFOV = static_cast<float>(Degrees);
	}

	virtual void Draw(FViewport* InViewport, FCanvas* Canvas) override
	{
		// Reassert the local backdrop after any profile refresh, before rendering.
		static_cast<FGridWorkshopBlackScene&>(*SceneOwner).EnforceBlackBackdrop();
		FEditorViewportClient::Draw(InViewport, Canvas);
	}

	void SetContactMarker(const FTransform& Pose, double Size, bool bShow = true)
	{
		ContactMarker = Pose;
		MarkerSize = Size;
		bShowContact = bShow;
		Invalidate();
	}

	void ClearContactMarker()
	{
		ContactMarker.Reset();
		LastNiagara.Reset();
		LastNiagaraOrigin.Reset();
		NiagaraTarget.Reset();
		NiagaraContact.Reset();
		Invalidate();
	}

	void SetTechnicalView(bool bEnabled, UStaticMeshComponent* Mesh)
	{
		bTechnical = bEnabled;
		TechnicalMesh = Mesh;
		Invalidate();
	}

	void RecordNiagara(UNiagaraComponent* Component, const FTransform* Target, const TOptional<FTransform>& Contact, const FVector& LocalOffset)
	{
		LastNiagara = Component;
		LastNiagaraOrigin = Component->GetComponentLocation();
		NiagaraTarget = Target ? TOptional<FVector>(Target->GetLocation()) : TOptional<FVector>();
		NiagaraContact = Contact;
		NiagaraLocalOffset = LocalOffset;
	}

	virtual void Draw(const FSceneView* View, FPrimitiveDrawInterface* PDI) override
	{
		FEditorViewportClient::Draw(View, PDI);
		if (bTechnical && View && PDI)
			DrawTechnical(*View, PDI, nullptr);
		if (!bShowContact || !ContactMarker.IsSet() || !PDI)
			return;
		const FTransform& Pose = ContactMarker.GetValue();
		const FVector Point = Pose.GetLocation();
		const FVector Y = Pose.GetRotation().RotateVector(FVector::RightVector) * MarkerSize;
		const FVector Z = Pose.GetRotation().RotateVector(FVector::UpVector) * MarkerSize;
		const FVector Normal = Pose.GetRotation().GetForwardVector() * MarkerSize;
		const FLinearColor Outline(.25f, .85f, .95f);
		const FLinearColor NormalColor(1.f, .65f, .2f);
		// Wire target, centre cross and normal. No mesh asset or hit geometry.
		PDI->DrawLine(Point - Y - Z, Point + Y - Z, Outline, SDPG_Foreground);
		PDI->DrawLine(Point + Y - Z, Point + Y + Z, Outline, SDPG_Foreground);
		PDI->DrawLine(Point + Y + Z, Point - Y + Z, Outline, SDPG_Foreground);
		PDI->DrawLine(Point - Y + Z, Point - Y - Z, Outline, SDPG_Foreground);
		PDI->DrawLine(Point - Y * .25, Point + Y * .25, Outline, SDPG_Foreground);
		PDI->DrawLine(Point - Z * .25, Point + Z * .25, Outline, SDPG_Foreground);
		PDI->DrawLine(Point, Point + Normal, NormalColor, SDPG_Foreground);
		PDI->DrawLine(Point + Normal, Point + Normal * .7 + Y * .15, NormalColor, SDPG_Foreground);
		PDI->DrawLine(Point + Normal, Point + Normal * .7 - Y * .15, NormalColor, SDPG_Foreground);
	}

	virtual void DrawCanvas(FViewport& InViewport, FSceneView& View, FCanvas& Canvas) override
	{
		FEditorViewportClient::DrawCanvas(InViewport, View, Canvas);
		if (bTechnical)
			DrawTechnical(View, nullptr, &Canvas);
	}

	virtual void Tick(float DeltaSeconds) override
	{
		FEditorViewportClient::Tick(DeltaSeconds);
		if (!GIntraFrameDebuggingGameThread && IsRealtime())
		{
			if (UWorld* World = SceneOwner->GetWorld())
			{
				World->Tick(LEVELTICK_All, DeltaSeconds);
			}
		}
	}

private:
	void DrawTechnical(const FSceneView& View, FPrimitiveDrawInterface* PDI, FCanvas* Canvas) const;
	TOptional<FTransform> ContactMarker;
	TOptional<FVector> NiagaraTarget;
	TOptional<FVector> LastNiagaraOrigin;
	TOptional<FTransform> NiagaraContact;
	FVector NiagaraLocalOffset = FVector::ZeroVector;
	TWeakObjectPtr<UStaticMeshComponent> TechnicalMesh;
	TWeakObjectPtr<UNiagaraComponent> LastNiagara;
	bool bTechnical = false;
	bool bShowContact = false;
	double MarkerSize = 10.;
};

void FGridItemWorkshopViewportClient::DrawTechnical(const FSceneView& View, FPrimitiveDrawInterface* PDI, FCanvas* Canvas) const
{
	const UStaticMeshComponent* Mesh = TechnicalMesh.Get();
	const UStaticMesh* Asset = Mesh ? Mesh->GetStaticMesh() : nullptr;
	if (!Asset)
		return;

	const auto Line = [PDI](const FVector& A, const FVector& B, const FLinearColor& Color, uint8 Depth = SDPG_Foreground)
	{
		if (PDI)
			PDI->DrawLine(A, B, Color, Depth);
	};
	TArray<FVector2D, TInlineAllocator<32>> Labels;
	const auto Label = [&View, Canvas, &Labels](const FVector& Location, const FString& Text, const FLinearColor& Color)
	{
		FVector2D Pixel;
		if (Canvas && GEngine && View.WorldToPixel(Location, Pixel) && View.UnscaledViewRect.Contains(FIntPoint(Pixel.X, Pixel.Y)))
		{
			Pixel += FVector2D(6., -14.);
			while (Labels.ContainsByPredicate(
				[Pixel](const FVector2D& Other)
				{
					return FMath::Abs(Pixel.X - Other.X) < 130. && FMath::Abs(Pixel.Y - Other.Y) < 13.;
				}))
			{
				Pixel.Y += 14.;
			}
			Labels.Add(Pixel);
			FCanvasTextItem Item(Pixel, FText::FromString(Text), GEngine->GetSmallFont(), Color);
			Item.EnableShadow(FLinearColor::Black);
			Canvas->DrawItem(Item);
		}
	};
	const auto Coordinates = [](const FVector& V)
	{
		return FString::Printf(TEXT("X %.2f   Y %.2f   Z %.2f cm"), V.X, V.Y, V.Z);
	};
	const auto Mark = [&Line, &Label, &Coordinates](const FVector& Location, const FString& Name, const FLinearColor& Color)
	{
		for (int32 Axis = 0; Axis < 3; ++Axis)
		{
			FVector Cross = FVector::ZeroVector;
			Cross[Axis] = 2.;
			Line(Location - Cross, Location + Cross, Color);
		}
		Label(Location, Name + TEXT("  ") + Coordinates(Location), Color);
	};

	const FVector Origin = Mesh->GetComponentLocation();
	const FVector Dimensions = Asset->GetBoundingBox().GetSize() * Mesh->GetComponentTransform().GetScale3D().GetAbs();
	const double Step = Dimensions.GetMax() > 240. ? 50. : Dimensions.GetMax() > 24. ? 10. : 1.;
	const double Edge = Step * 6.;
	const FVector Grid(FMath::GridSnap(Origin.X, Step), FMath::GridSnap(Origin.Y, Step), Mesh->Bounds.GetBox().Min.Z);
	const FLinearColor GridColor(.12f, .17f, .21f);
	for (int32 I = -6; I <= 6; ++I)
	{
		const double Offset = I * Step;
		Line(Grid + FVector(Offset, -Edge, 0.), Grid + FVector(Offset, Edge, 0.), GridColor, SDPG_World);
		Line(Grid + FVector(-Edge, Offset, 0.), Grid + FVector(Edge, Offset, 0.), GridColor, SDPG_World);
	}
	const FVector Axes[] = { FVector::ForwardVector, FVector::RightVector, FVector::UpVector };
	const FLinearColor Colors[] = { FLinearColor::Red, FLinearColor::Green, FLinearColor(.35f, .65f, 1.f) };
	const TCHAR* Names[] = { TEXT("X"), TEXT("Y"), TEXT("Z") };
	for (int32 I = 0; I < 3; ++I)
	{
		Line(Grid, Grid + Axes[I] * Edge, Colors[I]);
		for (int32 Tick = 1; Tick <= 6; ++Tick)
		{
			const FVector Point = Grid + Axes[I] * Step * Tick;
			const FVector Cross = Axes[(I + 1) % 3] * Step * .1;
			Line(Point - Cross, Point + Cross, Colors[I]);
			if (Tick % 2 == 0)
				Label(Point, FString::Printf(TEXT("%s %.0f cm"), Names[I], Point[I]), Colors[I]);
		}
	}
	const auto Text = [](const TCHAR* Key)
	{
		return FUILocalizationText::Get(Key).ToString();
	};
	Label(Mesh->Bounds.Origin + FVector(0., 0., Mesh->Bounds.BoxExtent.Z + Step),
		Text(TEXT("Workshop.Authoring.Dimensions")) + TEXT("  ") + Coordinates(Dimensions), FLinearColor::White);
	Mark(Origin, Text(TEXT("Workshop.Authoring.Origin")), FLinearColor::White);
	for (const UStaticMeshSocket* Socket : Asset->Sockets)
	{
		if (Socket)
			Mark(Mesh->GetSocketLocation(Socket->SocketName), Socket->SocketName.ToString(), FLinearColor(.95f, .8f, .4f));
	}
	if (const AActor* Owner = Mesh->GetOwner())
	{
		const FVector Pivot = Owner->GetActorTransform().TransformPosition(GridAttackPresentationMotion::ResolveLocalPivot(Mesh));
		Mark(Pivot, Text(TEXT("Workshop.Authoring.Pivot")), FLinearColor(.7f, .5f, 1.f));
	}
	const FLinearColor TargetColor(.3f, .85f, 1.f);
	if (ContactMarker)
		Mark(ContactMarker->GetLocation(), Text(TEXT("Workshop.Authoring.Target")), TargetColor);
	if (LastNiagaraOrigin)
	{
		const UNiagaraComponent* Niagara = LastNiagara.Get();
		const FVector Location = Niagara ? Niagara->GetComponentLocation() : LastNiagaraOrigin.GetValue();
		const FLinearColor NiagaraColor(.4f, 1.f, .55f);
		Mark(Location, Text(TEXT("Workshop.Authoring.Niagara")), NiagaraColor);
		Label(Location, Text(TEXT("Workshop.Authoring.ReferenceFrame")) + (NiagaraContact ? TEXT("  CONTACT") : TEXT("  NATIVE")), NiagaraColor);
		if (NiagaraTarget)
		{
			const FVector Target = NiagaraTarget.GetValue();
			if (!ContactMarker || !ContactMarker->GetLocation().Equals(Target))
				Mark(Target, Text(TEXT("Workshop.Authoring.Target")), TargetColor);
			Line(Target, Location, TargetColor);
			if (!NiagaraContact)
				Label((Target + Location) * .5, TEXT("Δ ") + Coordinates(Location - Target), TargetColor);
		}
		if (NiagaraContact)
		{
			const FVector Point = NiagaraContact->GetLocation();
			Mark(Point, Text(TEXT("Workshop.Authoring.SyntheticContact")), TargetColor);
			Label(Location, Text(TEXT("Workshop.Authoring.LocalOffset")) + TEXT("  ") + Coordinates(NiagaraLocalOffset), NiagaraColor);
			for (int32 I = 0; I < 3; ++I)
			{
				const FVector End = NiagaraContact->TransformPositionNoScale(Axes[I] * MarkerSize);
				Line(Point, End, Colors[I]);
				Label(End, FString(Names[I]) + TEXT("+"), Colors[I]);
			}
		}
	}
}

void SGridItemWorkshopViewport::Construct(const FArguments&)
{
	Scene = MakeShared<FGridWorkshopBlackScene>();
	SEditorViewport::Construct(SEditorViewport::FArguments());
}

SGridItemWorkshopViewport::~SGridItemWorkshopViewport()
{
	StopEventMotion();
	StopEventVFX();
	if (AGridItemPreviewActor* Actor = Preview.Get())
	{
		Actor->Destroy();
	}
	if (WorkshopClient.IsValid())
	{
		WorkshopClient->Viewport = nullptr;
	}
}

TSharedRef<FEditorViewportClient> SGridItemWorkshopViewport::MakeEditorViewportClient()
{
	WorkshopClient = MakeShared<FGridItemWorkshopViewportClient>(Scene.ToSharedRef(), SharedThis(this));
	return WorkshopClient.ToSharedRef();
}

EGridItemPreviewResult SGridItemWorkshopViewport::Display(const FGridItemInspectionView& View, bool bRecenter, EGridWorkshopContext Context)
{
	StopEventMotion();
	StopEventVFX();
	if (!Preview.IsValid())
	{
		UWorld* World = Scene.IsValid() ? Scene->GetWorld() : nullptr;
		if (!World)
		{
			return EGridItemPreviewResult::InvalidHost;
		}
		FActorSpawnParameters Params;
		Params.ObjectFlags = RF_Transient;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Preview = World->SpawnActor<AGridItemPreviewActor>(FVector::ZeroVector, FRotator::ZeroRotator, Params);
	}
	AGridItemPreviewActor* Actor = Preview.Get();
	if (!Actor)
	{
		return EGridItemPreviewResult::InvalidHost;
	}
	UStaticMeshComponent* Mesh = Actor->GetPreviewMesh();
	const UStaticMesh* PreviousMesh = Mesh->GetStaticMesh();
	const EGridItemPreviewResult Result = Actor->ApplyPreview(FGridWorkshopContext::Project(View, Context));
	if (Result == EGridItemPreviewResult::Ready)
	{
		const FBoxSphereBounds ItemBounds = Actor->GetPresentationBounds();
		UpdateStage(Context, &ItemBounds);
		Orbit.SetBounds(ItemBounds, bRecenter || PreviousMesh != Mesh->GetStaticMesh());
		ApplyOrbit();
	}
	else
	{
		Orbit.Clear();
		UpdateStage(Context, nullptr);
		if (WorkshopClient.IsValid())
		{
			WorkshopClient->Invalidate();
		}
	}
	return Result;
}

bool SGridItemWorkshopViewport::PlayEventVFX(
	const FGridVFXVariants& VFX, int32 VariantIndex, bool bAttackEvent, bool bReplace, const FTransform* CuePose, bool bOffHand, bool bWorldOffset)
{
	if (bReplace) StopEventVFX();
	EventVFX.RemoveAll([](const TWeakObjectPtr<UNiagaraComponent>& Entry) { return !Entry.IsValid(); });
	AGridItemPreviewActor* Actor = bOffHand ? OffPreview.Get() : Preview.Get();
	UStaticMeshComponent* Mesh = Actor ? Actor->GetPreviewMesh() : nullptr;
	UWorld* World = Scene.IsValid() ? Scene->GetWorld() : nullptr;
	if (!Actor || !Mesh || !Mesh->GetStaticMesh() || !World ||
		World->WorldType != EWorldType::EditorPreview || Actor->GetWorld() != World ||
		!VFX.IsValid() || !VFX.Systems.IsValidIndex(VariantIndex))
	{
		return false;
	}
	UNiagaraSystem* System = VFX.Systems[VariantIndex].LoadSynchronous();
	if (!System)
	{
		return false;
	}
	UNiagaraComponent* Spawned = nullptr;
	TOptional<FTransform> Contact;
	if (VFX.ReferenceFrame == EGridVFXReferenceFrame::Contact)
	{
		FTransform ContactToWorld;
		if (bAttackEvent || !CuePose || !GridImpactContact::MakeFrame(CuePose->GetLocation(), CuePose->GetRotation().GetForwardVector(), ContactToWorld))
			return false;
		Contact = ContactToWorld;
	}
	if (bAttackEvent && VFX.bAttachToHeldItem)
	{
		if (!VFX.SocketName.IsNone() && !Mesh->DoesSocketExist(VFX.SocketName))
		{
			return false;
		}
		Spawned = UNiagaraFunctionLibrary::SpawnSystemAttached(System, Mesh, VFX.SocketName,
			VFX.LocationOffset, VFX.RotationOffset, VFX.Scale, EAttachLocation::KeepRelativeOffset,
			true, ENCPoolMethod::None, true, true);
	}
	else
	{
		const FTransform Transform = Contact ? GridImpactContact::Compose(*Contact, VFX.LocationOffset, VFX.RotationOffset, VFX.Scale)
			: CuePose                        ? FTransform(CuePose->Rotator() + VFX.RotationOffset,
                            bWorldOffset ? CuePose->GetLocation() + VFX.LocationOffset : CuePose->TransformPositionNoScale(VFX.LocationOffset), VFX.Scale)
											 : WorkshopEventTransform(VFX, Actor->GetPresentationBounds().Origin);
		if (!FNiagaraWorldManager::Get(World)->ShouldPreCull(System, Transform.GetLocation()))
		{
			// SpawnSystemAtLocation uses WorldSettings, which is hidden in the editor preview.
			// Give the cue the visible preview actor as owner, then keep it fixed in world space.
			Spawned = UNiagaraFunctionLibrary::SpawnSystemAttached(System, Mesh, NAME_None, Transform.GetLocation(), Transform.Rotator(),
				Transform.GetScale3D(), EAttachLocation::KeepWorldPosition, true, ENCPoolMethod::None, false, false);
			if (Spawned)
			{
				Spawned->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
				if (Contact)
					Spawned->SetWorldTransform(Transform);
				Spawned->Activate(true);
			}
		}
	}
	if (WorkshopClient.IsValid())
	{
		WorkshopClient->Invalidate();
	}
	if (IsValid(Spawned))
	{
		EventVFX.Add(Spawned);
		if (WorkshopClient.IsValid())
			WorkshopClient->RecordNiagara(Spawned, CuePose, Contact, VFX.LocationOffset);
		return true;
	}
	return false;
}

bool SGridItemWorkshopViewport::PrepareDualPreview(const FGridItemInspectionView& OffView)
{
	ClearDualPreview();
	UWorld* World = Scene.IsValid() ? Scene->GetWorld() : nullptr;
	AGridItemPreviewActor* Main = Preview.Get();
	if (!World || World->WorldType != EWorldType::EditorPreview || !Main || Main->GetWorld() != World ||
		!WorkshopClient.IsValid() || !OffView.IsValid()) return false;
	FActorSpawnParameters Params;
	Params.ObjectFlags = RF_Transient;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	OffPreview = World->SpawnActor<AGridItemPreviewActor>(FVector::ZeroVector, FRotator::ZeroRotator, Params);
	AGridItemPreviewActor* Off = OffPreview.Get();
	if (!Off || Off->ApplyPreview(OffView) != EGridItemPreviewResult::Ready)
	{
		ClearDualPreview();
		return false;
	}
	const FBoxSphereBounds A = Main->GetPresentationBounds();
	const FBoxSphereBounds B = Off->GetPresentationBounds();
	const FVector Right = FRotator(0., WorkshopClient->GetViewRotation().Yaw, 0.).RotateVector(FVector::RightVector);
	const double Separation = A.SphereRadius + B.SphereRadius + 10.;
	Off->SetActorLocation(A.Origin + Right * Separation - B.Origin);
	WorkshopClient->Invalidate();
	return true;
}

void SGridItemWorkshopViewport::ClearDualPreview()
{
	StopHandMotion(true);
	const TWeakObjectPtr<AGridItemPreviewActor> Previous = OffPreview;
	OffPreview.Reset();
	if (AGridItemPreviewActor* Actor = Previous.Get()) Actor->Destroy();
	if (WorkshopClient.IsValid()) WorkshopClient->Invalidate();
}

FTransform SGridItemWorkshopViewport::PrepareStrikeContact(const FGridWorkshopContactSettings& Settings)
{
	const AGridItemPreviewActor* Actor = Preview.Get();
	if (!Actor || !WorkshopClient.IsValid()) return FTransform::Identity;
	const FBoxSphereBounds Bounds = Actor->GetPresentationBounds();
	// Zero settings keep the previous neutral centre and world orientation.
	const FTransform Pose = Settings.Pose(Bounds.Origin, FVector::ForwardVector);
	WorkshopClient->SetContactMarker(Pose, FMath::Clamp(Bounds.SphereRadius * .15, 5., 25.), Settings.bShowTarget);
	return Pose;
}

bool SGridItemWorkshopViewport::StartProjectileFlight(const FGridWorkshopProjectilePlan& Plan,
	const FGridWorkshopContactSettings& Settings, bool& bTrailStarted, bool bShowMotion, bool bShowVFX, int32 FlightVariantIndex)
{
	StopProjectileFlight();
	bTrailStarted = false;
	UWorld* World = Scene.IsValid() ? Scene->GetWorld() : nullptr;
	AGridItemPreviewActor* Source = Preview.Get();
	if (!World || World->WorldType != EWorldType::EditorPreview || !Source || Source->GetWorld() != World ||
		!WorkshopClient.IsValid() || !Plan.FlightView.IsValid())
	{
		return false;
	}

	// A bounded segment across the current framing, not dungeon distance
	// or muzzle calibration. Freeze the direction for the whole audition.
	const FBoxSphereBounds Bounds = Source->GetPresentationBounds();
	const FRotator Camera = WorkshopClient->GetViewRotation();
	const FVector Right = FRotator(0., Camera.Yaw, 0.).RotateVector(FVector::RightVector);
	const double Radius = FMath::Max(10., Bounds.SphereRadius);
	const FVector Centre = Bounds.Origin - Camera.Vector() * (Radius * .35) + FVector::UpVector * (Radius * .25);
	if (!FlightPath.Configure(Centre, Right, Radius * 1.3, Settings)) return false;
	if (Plan.bCollision && Settings.bShowTarget)
	{
		WorkshopClient->SetContactMarker(FlightPath.Cue(true, true), FMath::Clamp(Radius * .15, 5., 25.));
	}
	// Audio-only retains the authored contact path without spawning a mesh or trail.
	if (!bShowMotion && !bShowVFX) return true;
	const FTransform Launch = FlightPath.Cue(false);
	FActorSpawnParameters Params;
	Params.ObjectFlags = RF_Transient;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	FlightPreview = World->SpawnActor<AGridItemPreviewActor>(Launch.GetLocation(), Launch.Rotator(), Params);
	AGridItemPreviewActor* Actor = FlightPreview.Get();
	if (!Actor || Actor->ApplyPreview(Plan.FlightView) != EGridItemPreviewResult::Ready)
	{
		StopProjectileFlight();
		return false;
	}

	if (!bShowMotion)
	{
		Actor->GetPreviewMesh()->SetVisibility(false);
		Actor->GetPreviewOrnament()->SetVisibility(false);
	}
	const FGridVFXVariants& VFX = Plan.FlightVFX;
	USceneComponent* Root = Actor->GetRootComponent();
	if (bShowVFX && Root && VFX.IsValid() && VFX.Systems.IsValidIndex(FlightVariantIndex) &&
		(VFX.SocketName.IsNone() || Root->DoesSocketExist(VFX.SocketName)))
	{
		if (UNiagaraSystem* System = VFX.Systems[FlightVariantIndex].LoadSynchronous())
		{
			FlightTrail = UNiagaraFunctionLibrary::SpawnSystemAttached(System, Root, VFX.SocketName,
				VFX.LocationOffset, VFX.RotationOffset, VFX.Scale, EAttachLocation::KeepRelativeOffset,
				true, ENCPoolMethod::None, true, true);
			bTrailStarted = FlightTrail.IsValid();
		}
	}
	WorkshopClient->Invalidate();
	return true;
}

void SGridItemWorkshopViewport::UpdateProjectileFlight(const FGridWorkshopProjectilePlan& Plan, float Elapsed, float Step)
{
	if (AGridItemPreviewActor* Actor = FlightPreview.Get())
	{
		Actor->SetActorLocation(FlightPath.At(Elapsed / Plan.ContactSeconds));
		if (UStaticMeshComponent* Mesh = Actor->GetPreviewMesh())
		{
			const FVector Angular = Plan.AngularVelocity * Step;
			Mesh->AddLocalRotation(FRotator(Angular.X, Angular.Y, Angular.Z));
		}
		if (WorkshopClient.IsValid()) WorkshopClient->Invalidate();
	}
}

void SGridItemWorkshopViewport::StopProjectileFlight()
{
	StopWorkshopEvent(FlightTrail);
	const TWeakObjectPtr<AGridItemPreviewActor> Previous = FlightPreview;
	FlightPreview.Reset();
	if (AGridItemPreviewActor* Actor = Previous.Get()) Actor->Destroy();
	if (WorkshopClient.IsValid()) WorkshopClient->Invalidate();
}

void SGridItemWorkshopViewport::StopEventVFX()
{
	StopProjectileFlight();
	if (WorkshopClient.IsValid()) WorkshopClient->ClearContactMarker();
	auto Components = MoveTemp(EventVFX);
	EventVFX.Reset();
	for (auto& Component : Components)
	{
		StopWorkshopEvent(Component);
	}
	ClearDualPreview();
}

void SGridItemWorkshopViewport::UpdateEventMotion(const FGridPlayerAttackPresentationProfile& Profile, float Elapsed, bool bOffHand)
{
	AGridItemPreviewActor* Actor = bOffHand ? OffPreview.Get() : Preview.Get();
	TOptional<FTransform>& Initial = bOffHand ? OffMotionInitial : MotionInitial;
	if (!Actor || !Actor->GetRootComponent() || !Profile.bAnimateHeldItem || Elapsed >= Profile.MotionDurationSeconds)
	{
		StopHandMotion(bOffHand);
		return;
	}
	if (!Initial.IsSet())
	{
		Initial = Actor->GetRootComponent()->GetRelativeTransform();
	}
	Actor->SetActorRelativeTransform(GridAttackPresentationMotion::Evaluate(Initial.GetValue(),
		Profile.PeakLocationOffset, Profile.PeakRotationOffset, Elapsed / Profile.MotionDurationSeconds,
		GridAttackPresentationMotion::ResolveLocalPivot(Actor->GetPreviewMesh())));
}

void SGridItemWorkshopViewport::StopEventMotion()
{
	StopHandMotion(false);
	StopHandMotion(true);
}

void SGridItemWorkshopViewport::StopHandMotion(bool bOffHand)
{
	TOptional<FTransform>& Initial = bOffHand ? OffMotionInitial : MotionInitial;
	if (Initial.IsSet())
	{
		if (AGridItemPreviewActor* Actor = bOffHand ? OffPreview.Get() : Preview.Get())
		{
			Actor->SetActorRelativeTransform(Initial.GetValue());
		}
		Initial.Reset();
	}
}

void SGridItemWorkshopViewport::SetLighting(EGridWorkshopLighting Lighting)
{
	static_cast<FGridWorkshopBlackScene&>(*Scene).ApplyLighting(Lighting);
	WorkshopClient->Invalidate();
}

void SGridItemWorkshopViewport::UpdateStage(EGridWorkshopContext Context, const FBoxSphereBounds* ItemBounds)
{
	bStageError = false;
	const bool bFloor = ItemBounds && FGridWorkshopContext::HasFloor(Context);
	const bool bWall = ItemBounds && Context == EGridWorkshopContext::Decor;
	UStaticMeshComponent* Floor = ShowStageMesh(*Scene, StageFloor,
		TEXT("/Game/GrimrockPrototype/Meshes/Floor/SM_Floor_Stone_01.SM_Floor_Stone_01"), bFloor);
	UStaticMeshComponent* Wall = ShowStageMesh(*Scene, StageWall,
		TEXT("/Game/GrimrockPrototype/Meshes/Wall/SM_Wall_Stone_05.SM_Wall_Stone_05"), bWall);
	bStageError = (bFloor && !Floor) || (bWall && !Wall);
	if (!ItemBounds || !bFloor)
	{
		return;
	}
	const FVector Center = ItemBounds->Origin;
	const FVector Extent = ItemBounds->BoxExtent;
	const double GroundZ = Center.Z - Extent.Z;
	if (Floor)
	{
		const FBoxSphereBounds Bounds = Floor->GetStaticMesh()->GetBounds();
		Floor->SetWorldLocation(FVector(Center.X - Bounds.Origin.X, Center.Y - Bounds.Origin.Y,
			GroundZ - Bounds.Origin.Z - Bounds.BoxExtent.Z));
	}
	if (Wall)
	{
		// Technical backdrop behind the item; keep actual scale and turn
		// only to align the thinner horizontal axis with world X.
		const FBoxSphereBounds Bounds = Wall->GetStaticMesh()->GetBounds();
		const FRotator Rotation(0.0, Bounds.BoxExtent.X <= Bounds.BoxExtent.Y ? 0.0 : 90.0, 0.0);
		Wall->SetWorldRotation(Rotation);
		Wall->SetWorldLocation(FVector::ZeroVector);
		Wall->UpdateBounds();
		const FBoxSphereBounds WorldBounds = Wall->Bounds;
		Wall->SetWorldLocation(FVector(Center.X + Extent.X + 100.0 + WorldBounds.BoxExtent.X,
			Center.Y, GroundZ + WorldBounds.BoxExtent.Z) - WorldBounds.Origin);
	}
}

void SGridItemWorkshopViewport::Frame(const FRotator& Rotation)
{
	UStaticMeshComponent* Mesh = GetMesh();
	if (!Mesh || !Mesh->GetStaticMesh() || !WorkshopClient.IsValid())
	{
		return;
	}
	Orbit.SetBounds(Preview->GetPresentationBounds(), true, Rotation);
	ApplyOrbit(true);
}

UStaticMeshComponent* SGridItemWorkshopViewport::GetMesh() const
{
	const AGridItemPreviewActor* Actor = Preview.Get();
	return Actor ? Actor->GetPreviewMesh() : nullptr;
}

void SGridItemWorkshopViewport::SetTechnicalView(bool bEnabled)
{
	if (WorkshopClient.IsValid())
		WorkshopClient->SetTechnicalView(bEnabled, GetMesh());
}

void SGridItemWorkshopViewport::SetLinkedViewport(const TSharedPtr<SGridItemWorkshopViewport>& Other)
{
	LinkedViewport = Other;
}

void SGridItemWorkshopViewport::MatchFraming(const SGridItemWorkshopViewport& Other)
{
	if (Orbit.bReady && Other.Orbit.bReady)
	{
		Orbit.MatchFraming(Other.Orbit);
		ApplyOrbit();
	}
}

void SGridItemWorkshopViewport::RestoreInspectionFraming(const FGridItemInspectionOrbit& Framing)
{
	if (!Orbit.bReady || !Framing.bReady) return;
	// Only navigation is restored. Bounds, target and minimum distance stay authoritative.
	Orbit.MatchFraming(Framing);
	ApplyOrbit();
}

void SGridItemWorkshopViewport::ApplyOrbit(bool bPropagate)
{
	if (!WorkshopClient.IsValid() || !Orbit.bReady)
	{
		return;
	}
	WorkshopClient->SetViewLocation(Orbit.CameraLocation());
	WorkshopClient->SetViewRotation(Orbit.ViewRotation());
	WorkshopClient->SetLookAtLocation(Orbit.AimLocation(), false);
	WorkshopClient->SetInspectionFov(Orbit.ViewFov());
	WorkshopClient->Invalidate();
	if (bPropagate)
	{
		if (const TSharedPtr<SGridItemWorkshopViewport> Other = LinkedViewport.Pin())
		{
			Other->MatchFraming(*this);
		}
	}
}

void SGridItemWorkshopViewport::OrbitDrag(const FVector2D& Delta)
{
	Orbit.Drag(Delta);
	ApplyOrbit(true);
}

void SGridItemWorkshopViewport::OrbitZoom(double WheelDelta)
{
	Orbit.Zoom(WheelDelta);
	ApplyOrbit(true);
}

void SGridItemWorkshopViewport::OrbitPan(const FVector2D& Delta, double ProjectionAxisPixels)
{
	Orbit.Pan(Delta, ProjectionAxisPixels);
	ApplyOrbit(true);
}

void SGridItemWorkshopOrbitInput::Construct(const FArguments& InArgs)
{
	PreviewViewport = InArgs._PreviewViewport;
	ChildSlot[SNullWidget::NullWidget];
}

FReply SGridItemWorkshopOrbitInput::OnMouseButtonDown(const FGeometry&, const FPointerEvent& Event)
{
	const TSharedPtr<SGridItemWorkshopViewport> Preview = PreviewViewport.Pin();
	const FKey Button = Event.GetEffectingButton();
	if (!HasMouseCapture() && Preview.IsValid() && Preview->HasOrbitTarget() &&
		(Button == EKeys::LeftMouseButton || Button == EKeys::RightMouseButton || Button == EKeys::MiddleMouseButton))
	{
		ActiveDragButton = Button;
		return FReply::Handled().SetUserFocus(SharedThis(this), EFocusCause::Mouse)
			.CaptureMouse(SharedThis(this)).UseHighPrecisionMouseMovement(SharedThis(this));
	}
	return FReply::Handled();
}

FReply SGridItemWorkshopOrbitInput::OnMouseButtonUp(const FGeometry&, const FPointerEvent& Event)
{
	if (Event.GetEffectingButton() == ActiveDragButton && HasMouseCapture())
	{
		ActiveDragButton = FKey();
		return FReply::Handled().ReleaseMouseCapture();
	}
	return FReply::Handled();
}

FReply SGridItemWorkshopOrbitInput::OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (HasMouseCapture())
	{
		if (!ActiveDragButton.IsValid() || !Event.IsMouseButtonDown(ActiveDragButton))
		{
			ActiveDragButton = FKey();
			return FReply::Handled().ReleaseMouseCapture();
		}
		if (const TSharedPtr<SGridItemWorkshopViewport> Preview = PreviewViewport.Pin())
		{
			if (ActiveDragButton == EKeys::LeftMouseButton)
			{
				Preview->OrbitDrag(Event.GetCursorDelta());
			}
			else
			{
				const FVector2D Size = Geometry.GetAbsoluteSize();
				Preview->OrbitPan(Event.GetCursorDelta(), FMath::Max(Size.X, Size.Y));
			}
		}
	}
	return FReply::Handled();
}

void SGridItemWorkshopOrbitInput::OnMouseCaptureLost(const FCaptureLostEvent& CaptureLostEvent)
{
	ActiveDragButton = FKey();
	SCompoundWidget::OnMouseCaptureLost(CaptureLostEvent);
}

FReply SGridItemWorkshopOrbitInput::OnMouseWheel(const FGeometry&, const FPointerEvent& Event)
{
	if (const TSharedPtr<SGridItemWorkshopViewport> Preview = PreviewViewport.Pin())
	{
		Preview->OrbitZoom(Event.GetWheelDelta());
	}
	return FReply::Handled();
}

FReply SGridItemWorkshopOrbitInput::OnMouseButtonDoubleClick(const FGeometry& Geometry, const FPointerEvent& Event)
{
	return OnMouseButtonDown(Geometry, Event);
}

FReply SGridItemWorkshopOrbitInput::OnKeyDown(const FGeometry&, const FKeyEvent& Event)
{
	// Let the editor keep its normal Tab navigation; do not forward camera keys.
	if (Event.GetKey() == EKeys::Tab)
	{
		return FReply::Unhandled();
	}
	if (Event.GetKey() == EKeys::Escape && HasMouseCapture())
	{
		ActiveDragButton = FKey();
		return FReply::Handled().ReleaseMouseCapture();
	}
	return FReply::Handled();
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridWorkshopEventVFXCleanupTest,
	"Grimrock.Editor.Items.Inspection.Playback.VFXCleanup",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridWorkshopEventVFXCleanupTest::RunTest(const FString&)
{
	FGridWorkshopBlackScene Scene;
	UWorld* World = Scene.GetWorld();
	if (!TestNotNull(TEXT("Isolated preview world"), World))
	{
		return false;
	}
	AGridItemPreviewActor* Actor = World->SpawnActor<AGridItemPreviewActor>();
	if (!TestNotNull(TEXT("Presentation actor"), Actor))
	{
		return false;
	}
	// Exercise owned-component teardown, including already-destroyed refs,
	// without requiring a render device or activating Niagara in NullRHI.
	const auto MakeComponent = [Actor]()
	{
		UNiagaraComponent* Component = NewObject<UNiagaraComponent>(Actor, NAME_None, RF_Transient);
		Component->SetAutoActivate(false);
		Component->SetAutoDestroy(false);
		Component->SetupAttachment(Actor->GetPreviewMesh());
		Component->RegisterComponent();
		return Component;
	};
	UNiagaraComponent* Component = MakeComponent();
	UNiagaraComponent* Unrelated = MakeComponent();
	TWeakObjectPtr<UNiagaraComponent> Owned(Component);
	const TWeakObjectPtr<UNiagaraComponent> Observed(Component);
	TestTrue(TEXT("Component belongs only to preview world"), Component->GetWorld() == World);
	StopWorkshopEvent(Owned);
	TestFalse(TEXT("Reference detached on stop"), Owned.IsValid());
	TestFalse(TEXT("Owned component unregistered"), Observed.IsValid() && Observed->IsRegistered());
	TestTrue(TEXT("Unrelated effect untouched"), Unrelated->IsRegistered());
	StopWorkshopEvent(Owned);
	Component = MakeComponent();
	Owned = Component;
	Component->DestroyComponent();
	StopWorkshopEvent(Owned);
	TestFalse(TEXT("Stale reference cleared"), Owned.IsValid());
	FGridVFXVariants VFX;
	VFX.LocationOffset = FVector(10, 20, 30);
	VFX.RotationOffset = FRotator(0, 45, 0);
	VFX.Scale = FVector(2, 3, 4);
	const FVector Centre(100, 200, 300);
	const FTransform Transform = WorkshopEventTransform(VFX, Centre);
	TestTrue(TEXT("Authored impact offset"), Transform.GetLocation().Equals(Centre + VFX.LocationOffset));
	TestTrue(TEXT("Authored impact rotation"), Transform.GetRotation().Equals(VFX.RotationOffset.Quaternion()));
	TestTrue(TEXT("Authored impact scale"), Transform.GetScale3D().Equals(VFX.Scale));
	Unrelated->DestroyComponent();
	Actor->Destroy();
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridWorkshopBlackBackdropTest, "Grimrock.Editor.Items.Inspection.BlackBackdrop",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridWorkshopBlackBackdropTest::RunTest(const FString&)
{
	FGridWorkshopBlackScene Scene;
	const auto& Stock = Scene.GetStockBackdropMeshesForTest();
	if (!TestTrue(TEXT("Stock floor identified through public API"), Scene.GetFloorMeshComponent() != nullptr) ||
		!TestTrue(TEXT("Stock scene components explicitly captured"), Stock.Num() > 0))
	{
		return false;
	}
	// Test the scene's own components, not a global UObject/world search.
	// Directly set the raw visibility flag; the test does not require a GPU
	// or a profile capable of showing both engine meshes under NullRHI.
	for (const TWeakObjectPtr<UStaticMeshComponent>& Entry : Stock)
	{
		UStaticMeshComponent* Mesh = Entry.Get();
		if (!TestTrue(TEXT("Stock component exists"), Mesh != nullptr))
		{
			return false;
		}
		TestFalse(TEXT("Initially hidden"), Mesh->GetVisibleFlag());
		Mesh->SetVisibility(true);
		Mesh->SetHiddenInGame(false);
		TestTrue(TEXT("Visibility flag deliberately restored"), Mesh->GetVisibleFlag());
	}

	// A later authored stage component must remain visible.
	UStaticMeshComponent* Stage = NewObject<UStaticMeshComponent>(GetTransientPackage(), NAME_None, RF_Transient);
	Stage->SetVisibility(true);
	Scene.AddComponent(Stage, FTransform::Identity, false);
	const float SkyIntensity = Scene.SkyLight->Intensity;
	const float DirectionalIntensity = Scene.DirectionalLight->Intensity;
	Scene.EnforceBlackBackdrop();
	for (const TWeakObjectPtr<UStaticMeshComponent>& Entry : Stock)
	{
		TestFalse(TEXT("Stock geometry hidden again"), Entry->GetVisibleFlag());
	}
	TestTrue(TEXT("Authored stage visibility preserved"), Stage->GetVisibleFlag());
	TestTrue(TEXT("Clear color stays black"), Scene.GetBackgroundColor().Equals(FLinearColor::Black));
	TestEqual(TEXT("Sky illumination unchanged"), Scene.SkyLight->Intensity, SkyIntensity);
	TestEqual(TEXT("Directional illumination unchanged"), Scene.DirectionalLight->Intensity, DirectionalIntensity);
	Scene.RemoveComponent(Stage);
	return !HasAnyErrors();
}
#endif
