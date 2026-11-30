#pragma once

#include "CoreMinimal.h"
#include "Runtime/Inspection/GridItemInspectionTypes.h"
#include "Runtime/Inspection/GridItemInspectionOrbit.h"
#include "GridItemRuntimePreview.generated.h"

class FPreviewScene;
class ACameraActor;
class APlayerController;
class AGridItemPreviewActor;
class UDirectionalLightComponent;
class USceneCaptureComponent2D;
class UTextureRenderTarget2D;
class UWorld;
class UStaticMeshComponent;
class UMaterialInterface;

/** Artist-authored settings for the isolated examination studio only. */
USTRUCT(BlueprintType)
struct GRIMROCKPROTOTYPE_API FGridItemStudioSettings
{
	GENERATED_BODY()

	/** None = black. Otherwise an opaque unlit material showing a fixed-camera dungeon image. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Studio")
	TObjectPtr<UMaterialInterface> BackdropMaterial = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Studio", meta=(ClampMin="0.0", UIMax="20.0"))
	float KeyLightIntensity = 4.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Studio", meta=(ClampMin="0.0", UIMax="20.0"))
	float FillLightIntensity = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Studio", meta=(ClampMin="0.0", UIMax="20.0"))
	float SkyLightIntensity = 6.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Studio", meta=(ClampMin="-8.0", ClampMax="8.0"))
	float ExposureBias = -0.75f;
};

enum class EGridItemCaptureResult : uint8
{
	Unavailable,
	WaitingForAssets,
	Ready
};

/** Non-UMG examination session. The authored dungeon path uses the normal
 * player viewport and a non-interactive transient presentation actor.
 * The private GamePreview path remains until native room migration is validated.
 * Game thread only; the widget must close it on world teardown.
 */
class GRIMROCKPROTOTYPE_API FGridItemRuntimePreview
{
public:
	FGridItemRuntimePreview();
	~FGridItemRuntimePreview();
	FGridItemRuntimePreview(const FGridItemRuntimePreview&) = delete;
	FGridItemRuntimePreview& operator=(const FGridItemRuntimePreview&) = delete;

	bool Open(UWorld* PlayerWorld, const FGridItemStudioSettings& Settings = FGridItemStudioSettings());
	/** Requires exactly one CameraActor tagged InspectionStudioCamera and one TargetPoint tagged InspectionStudioTarget. */
	bool OpenDungeon(APlayerController* Controller, const FGridItemInspectionView& View);
	void Close();
	EGridItemPreviewResult Present(const FGridItemInspectionView& View);
	void Clear();
	static constexpr int32 CaptureResolution = 2048;
	EGridItemCaptureResult RenderFrame(float DeltaSeconds, FIntPoint ImageSize = FIntPoint(CaptureResolution));
	void Drag(const FVector2D& Delta);
	void Zoom(double WheelDelta);
	void Pan(const FVector2D& Delta, double ProjectionAxisPixels);
	void Frame(TOptional<FRotator> Rotation = {});

	bool IsOpen() const;
	bool IsDungeonViewActive() const;
	UWorld* GetPreviewWorld() const;
	AGridItemPreviewActor* GetPreviewActor() const;
	UTextureRenderTarget2D* GetRenderTarget() const;
	const FGridItemInspectionOrbit& GetOrbit() const { return Orbit; }
#if WITH_DEV_AUTOMATION_TESTS
	const USceneCaptureComponent2D* GetCaptureForTest() const;
	const UStaticMeshComponent* GetBackdropForTest() const;
#endif

private:
	void UpdateCamera();
	void UpdateDungeonObject();

	TUniquePtr<FPreviewScene> Scene;
	TWeakObjectPtr<UWorld> OwnerWorld;
	TWeakObjectPtr<APlayerController> DungeonController;
	TWeakObjectPtr<ACameraActor> DungeonCamera;
	TWeakObjectPtr<AActor> PreviousViewTarget;
	FTransform DungeonAnchor;
	FVector DungeonLocalCenter = FVector::ZeroVector;
	FQuat DungeonRotation = FQuat::Identity;
	FVector2D DungeonPan = FVector2D::ZeroVector;
	double DungeonDistanceFactor = 1.0;
	double DungeonRadius = 0.0;
	TWeakObjectPtr<AGridItemPreviewActor> Actor;
	TWeakObjectPtr<USceneCaptureComponent2D> Camera;
	TWeakObjectPtr<UDirectionalLightComponent> FillLight;
	TWeakObjectPtr<UStaticMeshComponent> Backdrop;
	FGridItemInspectionOrbit Orbit;
	uint64 LastRenderedFrame = MAX_uint64;
	bool bCaptureRequested = false;
	bool bContinuousCapture = true;
	int32 SettleFramesRemaining = 0;
};
