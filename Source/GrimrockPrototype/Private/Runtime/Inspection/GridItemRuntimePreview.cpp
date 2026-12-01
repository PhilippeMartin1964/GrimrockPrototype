#include "Runtime/Inspection/GridItemRuntimePreview.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/TargetPoint.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Runtime/Inspection/GridItemPreviewActor.h"

DEFINE_LOG_CATEGORY_STATIC(LogGridItemRuntimePreview, Log, All);

FGridItemRuntimePreview::FGridItemRuntimePreview() = default;

FGridItemRuntimePreview::~FGridItemRuntimePreview()
{
	Close();
}

bool FGridItemRuntimePreview::OpenDungeon(APlayerController* Controller, const FGridItemInspectionView& View)
{
	Close();
	const auto Refuse = [&View](const TCHAR* Reason)
	{
		UE_LOG(LogGridItemRuntimePreview, Warning, TEXT("[ItemExamination] Open refused: %s Item=%s Level=%d Mesh=%s"),
			Reason, *View.Item.ItemId.ToString(), View.Item.ItemLevel, *View.Item.WorldMesh.ToSoftObjectPath().ToString());
		return false;
	};
	UWorld* World = IsValid(Controller) ? Controller->GetWorld() : nullptr;
	if (!World || !Controller->IsLocalController() || !IsValid(Controller->GetViewTarget()) ||
		(World->WorldType != EWorldType::Game && World->WorldType != EWorldType::PIE))
	{
		return Refuse(TEXT("invalid local player or world"));
	}
	if (!View.HasMeshReference()) return Refuse(TEXT("no authored WorldMesh"));

	ACameraActor* RoomCamera = nullptr;
	for (TActorIterator<ACameraActor> It(World); It; ++It)
	{
		if (It->ActorHasTag(TEXT("InspectionStudioCamera")))
		{
			if (RoomCamera) return Refuse(TEXT("duplicate InspectionStudioCamera"));
			RoomCamera = *It;
		}
	}
	ATargetPoint* Target = nullptr;
	for (TActorIterator<ATargetPoint> It(World); It; ++It)
	{
		if (It->ActorHasTag(TEXT("InspectionStudioTarget")))
		{
			if (Target) return Refuse(TEXT("duplicate InspectionStudioTarget"));
			Target = *It;
		}
	}
	if (!RoomCamera || !Target) return Refuse(TEXT("missing InspectionStudioCamera or InspectionStudioTarget"));
	if (RoomCamera == Controller->GetViewTarget() ||
		RoomCamera->GetLevel() != Target->GetLevel() ||
		FVector::DotProduct(Target->GetActorLocation() - RoomCamera->GetActorLocation(), RoomCamera->GetActorForwardVector()) <= 0.0)
	{
		return Refuse(TEXT("invalid camera or target placement"));
	}

	FActorSpawnParameters Params;
	Params.ObjectFlags = RF_Transient;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Actor = World->SpawnActor<AGridItemPreviewActor>(Target->GetActorLocation(), Target->GetActorRotation(), Params);
	if (!Actor.IsValid()) return Refuse(TEXT("preview actor spawn failed"));
	const EGridItemPreviewResult Result = Actor->ApplyPreviewInternal(View, true);
	if (Result != EGridItemPreviewResult::Ready)
	{
		Close();
		if (Result == EGridItemPreviewResult::MissingMesh) return Refuse(TEXT("WorldMesh load failed"));
		if (Result == EGridItemPreviewResult::MissingOrnament) return Refuse(TEXT("OrnamentMesh load failed"));
		return Refuse(TEXT("invalid preview selection or host"));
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
	if (AGridItemPreviewActor* PreviewActor = Actor.Get())
	{
		PreviewActor->Destroy();
	}
	Actor.Reset();
	OwnerWorld.Reset();
}

bool FGridItemRuntimePreview::IsDungeonViewActive() const
{
	return OwnerWorld.IsValid() && Actor.IsValid() && DungeonController.IsValid() && DungeonCamera.IsValid() &&
		DungeonController->GetViewTarget() == DungeonCamera.Get();
}

AGridItemPreviewActor* FGridItemRuntimePreview::GetPreviewActor() const
{
	return Actor.Get();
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
	}
}

void FGridItemRuntimePreview::Zoom(double WheelDelta)
{
	if (IsDungeonViewActive())
	{
		DungeonDistanceFactor *= FMath::Pow(0.85, FMath::Clamp(WheelDelta, -20.0, 20.0));
		UpdateDungeonObject();
	}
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
	}
}

void FGridItemRuntimePreview::Frame(TOptional<FRotator> Rotation)
{
	if (IsDungeonViewActive())
	{
		DungeonRotation = (DungeonAnchor.GetRotation() * Rotation.Get(FRotator::ZeroRotator).Quaternion().Inverse()).GetNormalized();
		DungeonDistanceFactor = 1.0;
		DungeonPan = FVector2D::ZeroVector;
		UpdateDungeonObject();
	}
}
