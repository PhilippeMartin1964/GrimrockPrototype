#pragma once

#include "CoreMinimal.h"
#include "SEditorViewport.h"
#include "Widgets/SCompoundWidget.h"
#include "Runtime/Inspection/GridItemInspectionOrbit.h"
#include "GridItemWorkshopContext.h"
#include "GridItemWorkshopSession.h"
#include "InputCoreTypes.h"
#include "Runtime/Inspection/GridItemInspectionTypes.h"

class FAdvancedPreviewScene;
class AGridItemPreviewActor;
class FGridItemWorkshopViewportClient;
class UStaticMeshComponent;
class UNiagaraComponent;
class UNiagaraSystem;

class SGridItemWorkshopViewport : public SEditorViewport
{
public:
	SLATE_BEGIN_ARGS(SGridItemWorkshopViewport) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	virtual ~SGridItemWorkshopViewport() override;

	EGridItemPreviewResult Display(const FGridItemInspectionView& View, bool bRecenter, EGridWorkshopContext Context = EGridWorkshopContext::Examination);
	void SetLighting(EGridWorkshopLighting Lighting);
	bool HasStageError() const { return bStageError; }
	void Frame(const FRotator& Rotation = FRotator(-12.0, 35.0, 0.0));
	void OrbitDrag(const FVector2D& Delta);
	void OrbitZoom(double WheelDelta);
	void OrbitPan(const FVector2D& Delta, double ProjectionAxisPixels);
	void SetLinkedViewport(const TSharedPtr<SGridItemWorkshopViewport>& Other);
	void MatchFraming(const SGridItemWorkshopViewport& Other);
	bool HasOrbitTarget() const { return Orbit.bReady; }
	const FGridItemInspectionOrbit& GetInspectionOrbit() const { return Orbit; }
	void RestoreInspectionFraming(const FGridItemInspectionOrbit& Framing);
	UStaticMeshComponent* GetMesh() const;
	void SetTechnicalView(bool bEnabled);
	bool PlayEventVFX(const FGridVFXVariants& VFX, int32 VariantIndex, bool bAttackEvent, bool bReplace = true, const FTransform* CuePose = nullptr,
		bool bOffHand = false, bool bWorldOffset = false);
	bool PrepareDualPreview(const FGridItemInspectionView& OffView);
	void ClearDualPreview();
	FTransform PrepareStrikeContact(const FGridWorkshopContactSettings& Settings);
	bool StartProjectileFlight(const FGridWorkshopProjectilePlan& Plan, const FGridWorkshopContactSettings& Settings,
		bool& bTrailStarted, bool bShowMotion = true, bool bShowVFX = true, int32 FlightVariantIndex = 0);
	double GetProjectileDistanceCm() const { return FVector::Distance(FlightPath.Start, FlightPath.End); }
	void UpdateProjectileFlight(const FGridWorkshopProjectilePlan& Plan, float Elapsed, float Step);
	void StopProjectileFlight();
	FTransform ProjectileCuePose(bool bEnd, bool bContactNormal = false) const { return FlightPath.Cue(bEnd, bContactNormal); }
	void UpdateEventMotion(const FGridPlayerAttackPresentationProfile& Profile, float Elapsed, bool bOffHand = false);
	void StopEventMotion();
	void StopHandMotion(bool bOffHand);
	void StopEventVFX();

protected:
	virtual TSharedRef<FEditorViewportClient> MakeEditorViewportClient() override;
	virtual TSharedPtr<SWidget> MakeViewportToolbar() override { return nullptr; }

private:
	void ApplyOrbit(bool bPropagate = false);
	void UpdateStage(EGridWorkshopContext Context, const FBoxSphereBounds* ItemBounds);
	TWeakObjectPtr<UStaticMeshComponent> StageFloor;
	TWeakObjectPtr<UStaticMeshComponent> StageWall;
	bool bStageError = false;
	TWeakPtr<SGridItemWorkshopViewport> LinkedViewport;
	FGridItemInspectionOrbit Orbit;
	TSharedPtr<FAdvancedPreviewScene> Scene;
	TSharedPtr<FGridItemWorkshopViewportClient> WorkshopClient;
	TWeakObjectPtr<AGridItemPreviewActor> Preview;
	TArray<TWeakObjectPtr<UNiagaraComponent>> EventVFX;
	TOptional<FTransform> MotionInitial;
	TWeakObjectPtr<AGridItemPreviewActor> OffPreview;
	TOptional<FTransform> OffMotionInitial;
	TWeakObjectPtr<AGridItemPreviewActor> FlightPreview;
	TWeakObjectPtr<UNiagaraComponent> FlightTrail;
	FGridWorkshopFlightPath FlightPath;
};

/** Hit-testable overlay exclusively owning pointer navigation. Native
 * SViewport remains the renderer, not the input surface. */
class SGridItemWorkshopOrbitInput : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SGridItemWorkshopOrbitInput) {}
		SLATE_ARGUMENT(TSharedPtr<SGridItemWorkshopViewport>, PreviewViewport)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnMouseWheel(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnMouseButtonDoubleClick(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
	virtual void OnMouseCaptureLost(const FCaptureLostEvent& CaptureLostEvent) override;

private:
	TWeakPtr<SGridItemWorkshopViewport> PreviewViewport;
	FKey ActiveDragButton;
};
