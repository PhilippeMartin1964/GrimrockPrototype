#pragma once

#include "CoreMinimal.h"
#include "Runtime/Inspection/GridItemInspectionTypes.h"
#include "Runtime/Inspection/GridItemInspectionOrbit.h"
#include "GridItemRuntimePreview.generated.h"

class FPreviewScene;
class AGridItemPreviewActor;
class UDirectionalLightComponent;
class USceneCaptureComponent2D;
class UTextureRenderTarget2D;
class UWorld;
class UStaticMesh;
class UStaticMeshComponent;
class UMaterialInterface;
class UTextureCube;

/** Artist-authored settings for the isolated examination studio only. */
USTRUCT(BlueprintType)
struct GRIMROCKPROTOTYPE_API FGridItemStudioSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Backdrop")
	bool bShowBackdrop = false;

	/** Centered flat XY plane, e.g. /Engine/BasicShapes/Plane. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Backdrop")
	TObjectPtr<UStaticMesh> BackdropMesh = nullptr;

	/** Opaque, preferably unlit surface. Optional vector parameter BackgroundColor. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Backdrop")
	TObjectPtr<UMaterialInterface> BackdropMaterial = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Backdrop")
	FLinearColor BackgroundColor = FLinearColor(0.15f, 0.15f, 0.15f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Lighting", meta=(ClampMin="0.0", UIMax="20.0"))
	float KeyLightIntensity = 4.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Lighting")
	FLinearColor KeyLightColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Lighting", meta=(ClampMin="0.0", ClampMax="180.0"))
	float KeyLightSourceAngle = 12.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Lighting")
	FRotator KeyLightRotation = FRotator(-30.0, 35.0, 0.0);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Lighting", meta=(ClampMin="0.0", UIMax="20.0"))
	float FillLightIntensity = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Lighting")
	FLinearColor FillLightColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Lighting", meta=(ClampMin="0.0", ClampMax="180.0"))
	float FillLightSourceAngle = 30.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Lighting")
	FRotator FillLightRotation = FRotator(10.0, -30.0, 0.0);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Lighting", meta=(ClampMin="0.0", UIMax="20.0"))
	float SkyLightIntensity = 6.0f;

	/** None keeps the existing DaylightAmbientCubemap. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Lighting")
	TObjectPtr<UTextureCube> EnvironmentCubemap = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Image", meta=(ClampMin="-8.0", ClampMax="8.0"))
	float ExposureBias = -0.75f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Image", meta=(ClampMin="0.0", UIMax="2.0"))
	float BloomIntensity = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Image", meta=(ClampMin="0.0", UIMax="2.0"))
	float EffectsBloomIntensity = 0.675f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Image", meta=(ClampMin="512", ClampMax="2048"))
	int32 MaxResolution = 2048;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Camera", meta=(ClampMin="1.0", ClampMax="5.0"))
	float FramingMultiplier = 1.85f;
};

enum class EGridItemCaptureResult : uint8
{
	Unavailable,
	WaitingForAssets,
	Ready
};

/** Non-UMG runtime preview session. Owns a private GamePreview scene, never
 * inserts a pickup, light or capture into the player's dungeon world.
 * Game thread only. The eventual widget must close it on world teardown.
 */
class GRIMROCKPROTOTYPE_API FGridItemRuntimePreview
{
public:
	FGridItemRuntimePreview();
	~FGridItemRuntimePreview();
	FGridItemRuntimePreview(const FGridItemRuntimePreview&) = delete;
	FGridItemRuntimePreview& operator=(const FGridItemRuntimePreview&) = delete;

	bool Open(UWorld* PlayerWorld, const FGridItemStudioSettings& Settings = FGridItemStudioSettings());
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

	TUniquePtr<FPreviewScene> Scene;
	TWeakObjectPtr<UWorld> OwnerWorld;
	TWeakObjectPtr<AGridItemPreviewActor> Actor;
	TWeakObjectPtr<USceneCaptureComponent2D> Camera;
	TWeakObjectPtr<UDirectionalLightComponent> FillLight;
	TWeakObjectPtr<UStaticMeshComponent> Backdrop;
	FRotator KeyLightRotation = FRotator::ZeroRotator;
	FRotator FillLightRotation = FRotator::ZeroRotator;
	float BloomIntensity = 0.0f;
	float EffectsBloomIntensity = 0.675f;
	float FramingMultiplier = 1.85f;
	FGridItemInspectionOrbit Orbit;
	uint64 LastRenderedFrame = MAX_uint64;
	bool bCaptureRequested = false;
	bool bContinuousCapture = true;
	int32 SettleFramesRemaining = 0;
};
