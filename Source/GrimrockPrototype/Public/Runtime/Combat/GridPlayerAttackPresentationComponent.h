#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Runtime/Combat/GridPlayerAttackPresentationTypes.h"
#include "GridPlayerAttackPresentationComponent.generated.h"

class AGridItemActor;
class AGridLevelRuntimeActor;
class AGridMonsterActor;
class AGridThrownItemActor;
class AGrimrockPartyPawn;
class UNiagaraComponent;
class USoundConcurrency;
class UGridTurnManagerComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FGridPlayerAttackPresentationRequestedSignature, FGridPlayerAttackPresentationRequest, Request);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FGridPlayerAttackFeedbackRequestedSignature, FGridPlayerAttackFeedbackRequest, Request);

UCLASS(ClassGroup = (Grid), meta = (BlueprintSpawnableComponent))
class GRIMROCKPROTOTYPE_API UGridPlayerAttackPresentationComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UGridPlayerAttackPresentationComponent();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Player Attack|Audio")
	bool bAudioEnabled = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Player Attack|Audio")
	bool bNativeAudioPlaybackEnabled = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Player Attack|VFX")
	bool bVFXEnabled = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Player Attack|VFX")
	bool bNativeVFXSpawnEnabled = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Player Attack|Feedback")
	bool bNativeFeedbackEnabled = true;

	/** Enables presentation-only fallback launches; committed throws ignore it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Player Attack|Throw")
	bool bNativeThrownItemLaunchEnabled = true;

	UPROPERTY(BlueprintReadOnly, Transient, Category = "Combat|Player Attack|Presentation")
	FGridPlayerAttackPresentationRequest LastPresentationRequest;

	UPROPERTY(BlueprintReadOnly, Transient, Category = "Combat|Player Attack|Feedback")
	FGridPlayerAttackFeedbackRequest LastFeedbackRequest;

	UPROPERTY(BlueprintReadOnly, Transient, Category = "Combat|Player Attack|Audio")
	int32 AudioPlaybackRequestCount = 0;

	/** Native audio components successfully spawned for multi-strike
	 * requests (PIE diagnostic; not a substitute for an audible check). */
	UPROPERTY(BlueprintReadOnly, Transient, Category = "Combat|Player Attack|Audio")
	int32 MultiStrikeAudioVoicesStartedCount = 0;

	/** Lower bound between the starts of consecutive weapon sounds. Prevents
	 * two otherwise valid audio requests from becoming one perceptual burst.
	 * Independent from impact/windup/recovery authored per weapon. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Player Attack|Sequence",
		meta = (ClampMin = "0.25", ClampMax = "2.0"))
	float MinimumStrikeStartIntervalSeconds = 0.52f;

	UPROPERTY(BlueprintReadOnly, Transient, Category = "Combat|Player Attack|Audio")
	int32 AudioAttackRequestCount = 0;

	UPROPERTY(BlueprintReadOnly, Transient, Category = "Combat|Player Attack|Audio")
	int32 AudioImpactHitRequestCount = 0;

	UPROPERTY(BlueprintReadOnly, Transient, Category = "Combat|Player Attack|Audio")
	int32 AudioImpactMissRequestCount = 0;

	UPROPERTY(BlueprintReadOnly, Transient, Category = "Combat|Player Attack|VFX")
	int32 VFXSpawnRequestCount = 0;

	UPROPERTY(BlueprintReadOnly, Transient, Category = "Combat|Player Attack|Presentation")
	int32 PresentationAttackCount = 0;

	UPROPERTY(BlueprintReadOnly, Transient, Category = "Combat|Player Attack|Presentation")
	int32 PresentationImpactHitCount = 0;

	UPROPERTY(BlueprintReadOnly, Transient, Category = "Combat|Player Attack|Presentation")
	int32 PresentationImpactMissCount = 0;

	UPROPERTY(BlueprintReadOnly, Transient, Category = "Combat|Player Attack|Feedback")
	int32 FeedbackCount = 0;

	UPROPERTY(BlueprintReadOnly, Transient, Category = "Combat|Player Attack|Motion")
	bool bHeldItemMotionStarted = false;

	UPROPERTY(BlueprintReadOnly, Transient, Category = "Combat|Player Attack|Throw")
	int32 ThrownItemLaunchRequestCount = 0;

	UPROPERTY(BlueprintReadOnly, Transient, Category = "Combat|Player Attack|Throw")
	int32 ThrownItemLaunchStartedCount = 0;

	UPROPERTY(BlueprintReadOnly, Transient, Category = "Combat|Player Attack|Throw")
	bool bThrownItemLaunchStarted = false;

	UPROPERTY(BlueprintAssignable, Category = "Combat|Player Attack|Presentation")
	FGridPlayerAttackPresentationRequestedSignature OnPresentationRequested;

	UPROPERTY(BlueprintAssignable, Category = "Combat|Player Attack|Feedback")
	FGridPlayerAttackFeedbackRequestedSignature OnFeedbackRequested;

	UFUNCTION(BlueprintCallable, Category = "Combat|Player Attack|Presentation")
	bool InitializePresentation(UGridTurnManagerComponent* InTurnManager = nullptr);

	UFUNCTION(BlueprintCallable, Category = "Combat|Player Attack|Presentation")
	void ResetTransientPresentationState();

	UFUNCTION(BlueprintPure, Category = "Combat|Player Attack|Presentation")
	int32 GetPresentationRequestCountForEvent(EGridPlayerAttackPresentationEvent Event) const;

	UFUNCTION(BlueprintPure, Category = "Combat|Player Attack|Audio")
	int32 GetAudioPlaybackRequestCountForEvent(EGridPlayerAttackPresentationEvent Event) const;

	/** True while a multi-hit attack is playing across distinct frames. */
	UFUNCTION(BlueprintPure, Category = "Combat|Player Attack|Sequence")
	int32 GetQueuedStrikeCount() const
	{
		return ScheduledStrikes.Num();
	}

	/** Deterministic frame clock, shared by runtime Tick and automation. */
	void AdvanceSequencedPresentation(float DeltaSeconds);

	UFUNCTION(BlueprintPure, Category = "Combat|Player Attack|Motion")
	bool IsHeldItemMotionActive() const
	{
		return bMotionActive;
	}

private:
	struct FPendingPresentation
	{
		FGridPlayerAttackPresentationProfile Profile;
		TWeakObjectPtr<AGridMonsterActor> TargetMonster;
		TWeakObjectPtr<AGridThrownItemActor> ThrownItemActor;
	};

	/** Pre-resolved authoritative strikes are REPLAYED visually in order.
	 * No gameplay damage/rolls occur here and no unreal timers are saved. */
	struct FScheduledStrike
	{
		FGridPlayerAttackRequest Request;
		FGridPlayerAttackPresentationProfile Profile;
		FGridAttackResult Result;
		TOptional<FTransform> ContactImpactWorld;
		TWeakObjectPtr<AGridMonsterActor> TargetMonster;
		TWeakObjectPtr<AGridThrownItemActor> ThrownItemActor;
		float AttackAtSeconds = 0.0f;
		float ImpactAtSeconds = 0.0f;
		float CompleteAtSeconds = 0.0f;
		bool bHasResult = false;
		bool bAttackStarted = false;
		bool bImpactPresented = false;
	};

	UPROPERTY(Transient)
	TObjectPtr<AGridLevelRuntimeActor> RuntimeActor = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UGridTurnManagerComponent> TurnManager = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<AGrimrockPartyPawn> PartyPawn = nullptr;

	UPROPERTY(Transient)
	TArray<TWeakObjectPtr<UNiagaraComponent>> ActiveNiagaraComponents;
	TWeakObjectPtr<UNiagaraComponent> LethalImpactVFX;

	/** Dedicated 2D audio concurrency policy for short player multi-hit
	 * gestures. Do not let a shared one-voice asset silence the OffHand. */
	UPROPERTY(Transient)
	TObjectPtr<USoundConcurrency> SequencedAttackConcurrency = nullptr;

	TMap<FGuid, FPendingPresentation> PendingPresentations;
	TArray<FScheduledStrike> ScheduledStrikes;
	float SequenceClockSeconds = 0.0f;
	float SequenceTailSeconds = 0.0f;
	TOptional<EGridCombatPhase> SequenceCombatEnd;
	int32 NextPresentationSequenceNumber = 1;
	int32 NextFeedbackSequenceNumber = 1;
	int32 EventOccurrenceCounts[3] = { 0, 0, 0 };

	bool bMotionActive = false;
	float MotionElapsedSeconds = 0.0f;
	float MotionDurationSeconds = 0.0f;
	FVector MotionPeakLocationOffset = FVector::ZeroVector;
	FVector MotionLocalPivot = FVector::ZeroVector;
	FRotator MotionPeakRotationOffset = FRotator::ZeroRotator;
	FTransform MotionInitialRelativeTransform = FTransform::Identity;
	TWeakObjectPtr<AGridItemActor> AnimatedHeldItemActor;
	FGuid TransientMotionItemId;
	EGridEquipmentSlot TransientMotionSlot = EGridEquipmentSlot::None;

	UFUNCTION()
	void HandlePlayerAttackRequested(FGridPlayerAttackRequest Request);

	UFUNCTION()
	void HandlePlayerAttackResolved(FGridPlayerAttackRequest Request, AGridMonsterActor* TargetMonster, FGridAttackResult Result);

	UFUNCTION()
	void HandlePlayerAttackRejected(int32 AttackerCharacterIndex, EGridPlayerAttackRejectReason RejectReason);

	UFUNCTION()
	void HandleIncomingAttackResolved(AGridMonsterActor* Monster, int32 TargetCharacterIndex, FGridAttackResult Result);

	UFUNCTION()
	void HandleCombatEnded(EGridCombatPhase ResultPhase);

	FGridPlayerAttackPresentationProfile ResolveProfile(const FGridPlayerAttackRequest& Request) const;
	AGridMonsterActor* ResolveTargetMonster(const FGridPlayerAttackRequest& Request) const;
	TOptional<FTransform> ResolveContactImpact(const FGridPlayerAttackRequest& Request, const FGridAttackResult& Result, const AGridMonsterActor* Target,
		const FGridPlayerAttackVFXDefinition& VFX) const;
	void EmitPresentation(EGridPlayerAttackPresentationEvent Event, const FGridPlayerAttackRequest& Request, const FGridAttackResult* Result,
		AGridMonsterActor* TargetMonster, const FGridPlayerAttackPresentationProfile& Profile, const TOptional<FTransform>& ContactImpactWorld = {});
	void EmitFeedback(const FGridPlayerAttackFeedbackRequest& Feedback);
	void StartStrikePresentation(FScheduledStrike& Strike);
	void DeliverStrikeImpact(FScheduledStrike& Strike);
	void ResetScheduledPresentation(bool bPublishRemainingFeed);
	void StartHeldItemMotion(const FGridPlayerAttackRequest& Request, const FGridPlayerAttackPresentationProfile& Profile);
	AGridThrownItemActor* StartThrownItemLaunch(
		const FGridPlayerAttackRequest& Request, AGridMonsterActor* TargetMonster, const FGridPlayerAttackPresentationProfile& Profile);
	void ConfigureThrownItemOutcome(AGridThrownItemActor* ThrownItem, AGridMonsterActor* TargetMonster, const FGridAttackResult& Result);
	void RestoreHeldItemMotion();
	void StopActiveVFX(bool bFinishLethalImpact = false);
	friend class FGridArmamentFXCombatEndCleanupTest;
	FText ResolveCharacterDisplayName(int32 CharacterIndex) const;
	FText ResolveMonsterDisplayName(const AGridMonsterActor* Monster) const;
};
