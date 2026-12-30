#pragma once

#include "CoreMinimal.h"
#include "GridWorkshopNativeFocus.h"
#include "GridWorkshopTransfer.h"
#include "GridWorkshopArtProgress.h"
#include "Runtime/Items/GridItemLevel.h"
#include "GridItemWorkshopSession.h"
#include "GridItemWorkshopContext.h"
#include "Components/AudioComponent.h"
#include "Widgets/Input/SComboBox.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Views/SListView.h"

class SGridItemWorkshopViewport;
class SBox;
class SSplitter;
class SSearchBox;
class SExpandableArea;
class STableViewBase;
class ITableRow;
struct FPropertyChangedEvent;
class FTransactionObjectEvent;
struct FGridWorkshopReport;

struct FGridWorkshopAssetLink
{
	FSoftObjectPath Path;
	TArray<FString> Roles;
};

/** Editor-only Slate UI; no WBP or runtime author controls. */
class SGridItemWorkshop : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SGridItemWorkshop) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	virtual ~SGridItemWorkshop() override;
	virtual void Tick(const FGeometry& AllottedGeometry, double InCurrentTime, float InDeltaTime) override;

private:
	void RefreshRegistry(bool bInitial = false);
	void SaveWorkspace() const;
	void RestoreWorkspace(bool bUseSaved);
	FReply ResetWorkspace();
	TSharedRef<SWidget> MakeWorkshopSection(FName Id, const FText& Title, const FLinearColor& Color,
		const TSharedRef<SWidget>& Content, bool bCollapsed = true);
	void RefreshList();
	TSharedRef<SWidget> MakeSortControls();
	void RefreshSelection(bool bRecenter);
	void UpdateAssets();
	TSharedRef<SWidget> MakeReportControls();
	bool CanExportReport() const;
	FGridWorkshopReport BuildReport() const;
	FReply ExportReport();
	FString ReportNotes;
	TSharedRef<SWidget> MakeNativeOpenRow(const FText& Label, TFunction<FSoftObjectPath()> ReadPath, TFunction<FText()> ReadDetail = {}, TFunction<FGridWorkshopNativeFocus()> ReadFocus = {});
	TSharedRef<SWidget> MakePresentationOpenRow(bool bVFX, bool bMotion);
	void RefreshDetailsNativeControls();
	TSharedRef<SWidget> MakeArtProgressControls();
	void RefreshArtProgressControls();
	FReply SaveArtProgress();
	FReply ReloadArtProgress();
	FName ArtDisplayedId;
	FGridWorkshopArtProgress ArtProgress;
	FText ArtStatus;
	TSharedPtr<SBox> ArtProgressHost;
	FSoftObjectPath NativeVisualCataloguePath() const;
	FText NativeVisualProfileLabel() const;
	FGridWorkshopNativeFocus NativeVisualFocus(bool bFinish) const;
	FReply OpenNativeAsset(const FSoftObjectPath& Path, const FGridWorkshopNativeFocus& Focus = {});
	TSharedRef<SWidget> MakeMediaControls();
	TSharedRef<SWidget> MakeVariantSelector(int32& Index, TFunction<TArray<FSoftObjectPath>()> ReadPaths, bool bShowAssetName = false);
	TArray<FSoftObjectPath> GetStrikeVariantPaths(bool bOffHand, bool bImpact, bool bVFX) const;
	TArray<FSoftObjectPath> GetProjectileVariantPaths(int32 FGridWorkshopProjectileVariants::* Member) const;
	TSharedRef<SWidget> MakeFinishTrialControls();
	TSharedRef<SWidget> MakePrestigeControls();
	bool CanTryPrestige() const;
	FGridItemInspectionView ProjectPrestige(const FGridItemInspectionView& View, bool bComparison) const;
	void SetPrestigeTrial(float Value);
	void RefreshPrestigeTrial();
	TSharedRef<SWidget> MakeMediaTrialControls();
	TSharedRef<SWidget> MakeAudioTrialControls();
	TSharedRef<SWidget> MakeTransferControls(EGridWorkshopTransfer Kind);
	bool CanTransfer(EGridWorkshopTransfer Kind) const;
	FReply TransferProposal(EGridWorkshopTransfer Kind);
	FText TransferStatus;
	TSharedRef<SWidget> MakeNativeValue(const TCHAR* Property, TFunction<double()> Source, TFunction<double()> Proposed, TFunction<void(double)> Write,
		TFunction<bool()> Enabled, TOptional<double> Min = {}, TOptional<double> Max = {});
	FText NativePropertyPath(bool bVFX, bool bMotion = false, FSoftObjectPath* OutAssetPath = nullptr) const;
	void UpdateContactPreview();
	TSharedRef<SWidget> MakeMotionTrialControls();
	void ResetMotionTrial();
	bool CanTryMotion(bool bNeedsAnimation) const;
	bool CanTryMediaVFX() const;
	bool CanTryFinish(EGridWorkshopFinishField Field) const;
	FText FinishTrialDetails(EGridWorkshopFinishField Field) const;
	void SetFinishTrial(EGridWorkshopFinishField Field, float Value);
	void ApplyFinishTrial();
	TSharedRef<SWidget> MakeContactControls();
	TSharedRef<SWidget> MakeDualControls();
	TSharedRef<SWidget> MakePlaybackControls();
	TSharedRef<SWidget> MakeProjectileVariantControls();
	void AdvanceRepeat(float RealDelta);
	void RecordMedia(const TCHAR* Stage, const TCHAR* Channel, int32 Index, int32 Count, const FSoftObjectPath& Path, bool bStarted);
	TSharedRef<SWidget> MakeStrikeVFXControls(bool bOffHand);
	TOptional<float> PlaybackProgress() const;
	FText PlaybackTime() const;
	void RefreshDualCandidates();
	FReply PlayDual();
	void AdvanceDual(float Delta);
	bool PrepareStrikeMedia(const FGridWorkshopStrikePlan& Plan, int32 AttackVariant, int32 ImpactVariant, bool bOffHand = false);
	void EmitStrike(const FGridWorkshopStrikePlan& Plan, bool bImpact, int32 Variant,
		TStrongObjectPtr<UAudioComponent>& Voice, bool bOffHand = false);
	void RefreshMedia();
	void SelectMedia(TSharedPtr<FGridWorkshopMediaChannel> Channel);
	void StopMedia();
	FReply PlayMedia();
	FReply PlayVFX();
	FReply PlayStrike();
	FReply PlayDefense();
	FReply PlayProjectile();
	void AdvanceProjectile(float Delta);
	void EmitCue(const FGridAudioVariants& Audio, const FGridVFXVariants& VFX, int32 AudioIndex,
		int32 SystemIndex, TStrongObjectPtr<UAudioComponent>& Voice, const TCHAR* Stage, const FTransform* CuePose = nullptr);
	void PreloadCue(const FGridAudioVariants& Audio, const FGridVFXVariants& VFX, int32 AudioIndex, int32 SystemIndex);
	void AdvanceStrike(float Delta);
	bool StartAudioVoice(TSoftObjectPtr<USoundBase> Reference, float Volume, float Pitch, TStrongObjectPtr<UAudioComponent>& Voice);
	void EmitStrikeMedia(bool bImpact);
	FText StrikeDetails() const;
	FText MediaLabel(const TSharedPtr<FGridWorkshopMediaChannel>& Channel) const;
	FText MediaDetails() const;
	void OnBeginPIE(bool bSimulating);
	void OnAssetChanged(UObject* Object, FPropertyChangedEvent& Event);
	void OnAssetTransacted(UObject* Object, const FTransactionObjectEvent& Event);
	void OnSelection(TSharedPtr<FGridWorkshopEntry> Entry, ESelectInfo::Type SelectInfo);
	TSharedRef<ITableRow> MakeItemRow(TSharedPtr<FGridWorkshopEntry> Entry, const TSharedRef<STableViewBase>& Owner);
	void QueueLevel(int32 Level);
	FText BuildDetails(const FGridItemInspectionView& View, const SGridItemWorkshopViewport& Viewport, EGridItemPreviewResult Result) const;
	TSharedRef<SWidget> MakePreviewPane(const TSharedRef<SGridItemWorkshopViewport>& Viewport, bool bComparison);
	void ToggleComparison();
	void LinkViews();
	void RefreshComparison(bool bRecenter);
	void QueueComparisonLevel(int32 Level);
	TSharedRef<SWidget> MakeContextControls();
	void SetContext(EGridWorkshopContext NewContext);
	void SetLighting(EGridWorkshopLighting NewLighting);

	FGridItemWorkshopSession Session;
	FGridWorkshopFinishTrial FinishTrial;
	FName PrestigeTrialItemId;
	float PrestigeTrialN5 = 1.f;
	bool bShowPrestigeA = true;
	bool bShowPrestigeB = true;
	TArray<TSharedPtr<FGridWorkshopMediaChannel>> MediaChannels;
	FName MediaItemId;
	TArray<FName> UnresolvedMediaBindings;
	TSharedPtr<FGridWorkshopMediaChannel> SelectedMedia;
	TSharedPtr<SComboBox<TSharedPtr<FGridWorkshopMediaChannel>>> MediaCombo;
	TStrongObjectPtr<UAudioComponent> MediaAudio;
	TStrongObjectPtr<UAudioComponent> ImpactVoice;
	FGridWorkshopStrikePlan StrikePlan;
	FGridWorkshopStrikeClock StrikeClock;
	FGridWorkshopDualPlan DualPlan;
	FGridWorkshopDualClock DualClock;
	TArray<TSharedPtr<FGridWorkshopEntry>> DualCandidates;
	TSharedPtr<SComboBox<TSharedPtr<FGridWorkshopEntry>>> DualCombo;
	FName OffId = NAME_None;
	int32 OffLevel = 1;
	int32 OffAttackVariant = 1;
	int32 OffImpactVariant = 1;
	int32 OffAttackVFX = 1;
	int32 OffImpactVFX = 1;
	bool bOffHit = true;
	bool bOffCritical = false;
	bool bFirstDefeatsTarget = false;
	TStrongObjectPtr<UAudioComponent> OffAttackVoice;
	TStrongObjectPtr<UAudioComponent> OffImpactVoice;
	FGridWorkshopProjectilePlan ProjectilePlan;
	FGridWorkshopProjectileClock ProjectileClock;
	FGridWorkshopProjectileVariants ProjectileVariants;
	FGridWorkshopContactSettings ContactSettings;
	FTransform StrikeContactPose = FTransform::Identity;
	float ProjectileContactSeconds = .5f;
	bool bProjectileCollision = true;
	TArray<TStrongObjectPtr<UObject>> StrikeAssets;
	FString StrikeWarnings;
	bool bStrikeHit = true;
	bool bStrikeCritical = false;
	bool bDelayedStrike = true;
	EGridAttackImpactSurface StrikeSurface = EGridAttackImpactSurface::Flesh;
	int32 StrikeAttackVariant = 1;
	int32 StrikeImpactVariant = 1;
	int32 StrikeAttackVFX = 1;
	int32 StrikeImpactVFX = 1;
	FGridWorkshopPlaybackSettings Playback;
	FGridWorkshopRepeatClock RepeatClock;
	bool bRepeat = false;
	float RepeatInterval = 1.f;
	FString MediaTrace;
	enum class ETimedPlayback : uint8 { None, Strike, Dual, Projectile };
	ETimedPlayback TimedPlayback = ETimedPlayback::None;
	int32 MediaVariant = 1;
	int32 VFXVariant = 1;
	bool bLinkScale = false;
	bool bTechnicalView = false;
	FGridWorkshopMotionTrial MotionTrial;
	float SourceStrikeInterval = .52f;
	float ProposedStrikeInterval = .52f;
	FText MediaStatus;
	FDelegateHandle BeginPIEHandle;
	TArray<TSharedPtr<FGridWorkshopEntry>> Filtered;
	TArray<TSharedPtr<FGridWorkshopAssetLink>> Assets;
	TSharedPtr<SListView<TSharedPtr<FGridWorkshopEntry>>> ItemList;
	TSharedPtr<SBox> DetailsNativeHost;
	TSharedPtr<SSplitter> WorkspaceSplitter;
	TSharedPtr<SSearchBox> WorkspaceSearch;
	TMap<FName, TSharedPtr<SExpandableArea>> WorkspaceAreas;
	TMap<FName, bool> WorkspaceAreaDefaults;
	TSharedPtr<SGridItemWorkshopViewport> PreviewViewport;
	TSharedPtr<SGridItemWorkshopViewport> ComparisonViewport;
	TSharedPtr<SBox> ComparisonHost;
	int32 ComparisonLevel = GridItemLevel::MaxArmament;
	int32 PendingComparisonLevel = INDEX_NONE;
	bool bSynchronizeViews = true;
	bool bShowComparison = false;
	EGridWorkshopContext Context = EGridWorkshopContext::Examination;
	EGridWorkshopLighting Lighting = EGridWorkshopLighting::Studio;
	FText ComparisonDetails;
	FText DetailsText;
	FString Search;
	EGridWorkshopFilter Filter = EGridWorkshopFilter::All;
	EGridWorkshopSort SortMode = EGridWorkshopSort::DisplayName;
	bool bSortAscending = true;
	EGridItemPreviewResult PreviewResult = EGridItemPreviewResult::InvalidSelection;
	int32 PendingLevel = INDEX_NONE;
	bool bRefreshPending = false;
	FDelegateHandle ChangedHandle;
	FDelegateHandle TransactedHandle;
};
