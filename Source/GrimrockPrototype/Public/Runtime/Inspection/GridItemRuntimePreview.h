#pragma once

#include "CoreMinimal.h"
#include "Runtime/Inspection/GridItemInspectionTypes.h"

class ACameraActor;
class APlayerController;
class AGridItemPreviewActor;
class UWorld;

/** Examination session in the real dungeon, using the normal player viewport.
 * Game thread only; the widget closes the session on world teardown.
 */
class GRIMROCKPROTOTYPE_API FGridItemRuntimePreview
{
public:
	FGridItemRuntimePreview();
	~FGridItemRuntimePreview();
	FGridItemRuntimePreview(const FGridItemRuntimePreview&) = delete;
	FGridItemRuntimePreview& operator=(const FGridItemRuntimePreview&) = delete;

	/** Requires exactly one CameraActor tagged InspectionStudioCamera and one TargetPoint tagged InspectionStudioTarget. */
	bool OpenDungeon(APlayerController* Controller, const FGridItemInspectionView& View);
	void Close();
	void Drag(const FVector2D& Delta);
	void Zoom(double WheelDelta);
	void Pan(const FVector2D& Delta, double ProjectionAxisPixels);
	void Frame(TOptional<FRotator> Rotation = {});
	bool IsDungeonViewActive() const;
	AGridItemPreviewActor* GetPreviewActor() const;

private:
	void UpdateDungeonObject();

	TWeakObjectPtr<UWorld> OwnerWorld;
	TWeakObjectPtr<APlayerController> DungeonController;
	TWeakObjectPtr<ACameraActor> DungeonCamera;
	TWeakObjectPtr<AActor> PreviousViewTarget;
	TWeakObjectPtr<AGridItemPreviewActor> Actor;
	FTransform DungeonAnchor;
	FVector DungeonLocalCenter = FVector::ZeroVector;
	FQuat DungeonRotation = FQuat::Identity;
	FVector2D DungeonPan = FVector2D::ZeroVector;
	double DungeonDistanceFactor = 1.0;
	double DungeonRadius = 0.0;
};
