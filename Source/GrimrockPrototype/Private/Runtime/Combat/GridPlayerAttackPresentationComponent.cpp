#include "Runtime/Combat/GridPlayerAttackPresentationComponent.h"

#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Runtime/Combat/GridTurnManagerComponent.h"
#include "Runtime/Combat/GridAttackPresentationReadModel.h"
#include "Runtime/Combat/GridImpactContact.h"
#include "Runtime/GridItemActor.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Runtime/Items/GridItemSubsystem.h"
#include "CoreGlobals.h"
#include "Runtime/GridLevelRuntimeActor.h"
#include "Runtime/GridPartyInventoryComponent.h"
#include "Runtime/GridThrownItemActor.h"
#include "Runtime/GrimrockPartyPawn.h"
#include "Runtime/Monsters/GridMonsterActor.h"
#include "Runtime/Monsters/GridMonsterDefinitionAsset.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundConcurrency.h"

DEFINE_LOG_CATEGORY_STATIC(LogGridPlayerAttackPresentation, Log, All);

namespace
{
	constexpr uint32 MON114PresentationSeedSalt = 0x4D313134u;
	constexpr uint32 MON114PitchSeedSalt = 0x50495443u;

	bool UsesSocketedAttackMotion(const FGridPlayerAttackPresentationProfile& Profile)
	{
		const FGridPlayerAttackVFXDefinition& Trail = Profile.AttackVFX;
		return Profile.bAnimateHeldItem && Trail.bAttachToHeldItem && !Trail.SocketName.IsNone() && !Trail.Systems.IsEmpty() && Trail.IsValid();
	}

	int32 GetEventIndex(EGridPlayerAttackPresentationEvent Event)
	{
		const int32 Index = static_cast<int32>(Event);
		return Index >= 0 && Index < 3 ? Index : INDEX_NONE;
	}

	int32 BuildPresentationSeed(const FGridPlayerAttackRequest& Request, EGridPlayerAttackPresentationEvent Event, int32 OccurrenceNumber)
	{
		uint32 Seed = MON114PresentationSeedSalt;
		Seed = HashCombine(Seed, GetTypeHash(Request.AttackerCharacterId));
		Seed = HashCombine(Seed, GetTypeHash(Request.AttackId));
		Seed = HashCombine(Seed, GetTypeHash(static_cast<uint8>(Event)));
		Seed = HashCombine(Seed, GetTypeHash(FMath::Max(0, OccurrenceNumber)));
		return static_cast<int32>(Seed);
	}

	template <typename ObjectType> ObjectType* ResolveVariation(const TArray<TSoftObjectPtr<ObjectType>>& Variations, int32 Seed)
	{
		if (Variations.Num() == 0)
		{
			return nullptr;
		}
		FRandomStream Stream(Seed);
		const int32 Index = Stream.RandRange(0, Variations.Num() - 1);
		return Variations.IsValidIndex(Index) ? Variations[Index].LoadSynchronous() : nullptr;
	}

	FGridPlayerAttackPresentationProfile MakeUnarmedProfile()
	{
		FGridPlayerAttackPresentationProfile Profile;
		Profile.MotionStyle = EGridPlayerAttackMotionStyle::Thrust;
		Profile.bAnimateHeldItem = false;
		Profile.MotionDurationSeconds = 0.15f;
		Profile.FeedbackDurationSeconds = 1.25f;
		return Profile;
	}
}

UGridPlayerAttackPresentationComponent::UGridPlayerAttackPresentationComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UGridPlayerAttackPresentationComponent::BeginPlay()
{
	Super::BeginPlay();
	InitializePresentation();
}

void UGridPlayerAttackPresentationComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (TurnManager)
	{
		TurnManager->OnPlayerAttackRequested.RemoveDynamic(this, &UGridPlayerAttackPresentationComponent::HandlePlayerAttackRequested);
		TurnManager->OnPlayerAttackResolved.RemoveDynamic(this, &UGridPlayerAttackPresentationComponent::HandlePlayerAttackResolved);
		TurnManager->OnPlayerAttackRejected.RemoveDynamic(this, &UGridPlayerAttackPresentationComponent::HandlePlayerAttackRejected);
		TurnManager->OnAttackResolved.RemoveDynamic(this, &UGridPlayerAttackPresentationComponent::HandleIncomingAttackResolved);
		TurnManager->OnCombatEnded.RemoveDynamic(this, &UGridPlayerAttackPresentationComponent::HandleCombatEnded);
	}
	ResetScheduledPresentation(false);
	RestoreHeldItemMotion();
	StopActiveVFX();
	PendingPresentations.Reset();
	Super::EndPlay(EndPlayReason);
}

void UGridPlayerAttackPresentationComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// Keep long/hitch frames from collapsing two individual hit sounds into
	// one rendered frame. The queue uses the same clock in PIE and automation.
	AdvanceSequencedPresentation(FMath::Min(FMath::Max(0.0f, DeltaTime), 0.10f));

	if (bMotionActive)
	{
		AGridItemActor* HeldItem = AnimatedHeldItemActor.Get();
		bool bStillHeld = PartyPawn && PartyPawn->HeldItemActor.Get() == HeldItem;
		if (PartyPawn && PartyPawn->PartyInventoryComponent && TransientMotionItemId.IsValid())
		{
			const UGridPartyInventoryComponent* Inventory = PartyPawn->PartyInventoryComponent;
			FGridItemInstance Equipped;
			bStillHeld = Inventory->GetEquippedItem(Inventory->GetSelectedCharacterIndex(), TransientMotionSlot, Equipped) &&
				Equipped.RuntimeObjectId == TransientMotionItemId;
		}
		if (!IsValid(HeldItem) || !bStillHeld)
		{
			RestoreHeldItemMotion();
		}
		else
		{
			MotionElapsedSeconds += FMath::Max(0.0f, DeltaTime);
			const float Alpha = FMath::Clamp(MotionElapsedSeconds / FMath::Max(0.01f, MotionDurationSeconds), 0.0f, 1.0f);
			HeldItem->SetActorRelativeTransform(GridAttackPresentationMotion::Evaluate(
				MotionInitialRelativeTransform, MotionPeakLocationOffset, MotionPeakRotationOffset, Alpha, MotionLocalPivot));
			if (Alpha >= 1.0f)
			{
				RestoreHeldItemMotion();
			}
		}
	}
	if (!bMotionActive && ScheduledStrikes.IsEmpty())
	{
		SetComponentTickEnabled(false);
	}
}

bool UGridPlayerAttackPresentationComponent::InitializePresentation(UGridTurnManagerComponent* InTurnManager)
{
	RuntimeActor = Cast<AGridLevelRuntimeActor>(GetOwner());
	TurnManager = InTurnManager ? InTurnManager : GetOwner() ? GetOwner()->FindComponentByClass<UGridTurnManagerComponent>() : nullptr;
	PartyPawn = TurnManager ? TurnManager->PartyPawn : nullptr;
	if (!TurnManager)
	{
		return false;
	}

	TurnManager->OnPlayerAttackRequested.AddUniqueDynamic(this, &UGridPlayerAttackPresentationComponent::HandlePlayerAttackRequested);
	TurnManager->OnPlayerAttackResolved.AddUniqueDynamic(this, &UGridPlayerAttackPresentationComponent::HandlePlayerAttackResolved);
	TurnManager->OnPlayerAttackRejected.AddUniqueDynamic(this, &UGridPlayerAttackPresentationComponent::HandlePlayerAttackRejected);
	TurnManager->OnAttackResolved.AddUniqueDynamic(this, &UGridPlayerAttackPresentationComponent::HandleIncomingAttackResolved);
	TurnManager->OnCombatEnded.AddUniqueDynamic(this, &UGridPlayerAttackPresentationComponent::HandleCombatEnded);
	return true;
}

void UGridPlayerAttackPresentationComponent::ResetTransientPresentationState()
{
	RestoreHeldItemMotion();
	StopActiveVFX();
	ResetScheduledPresentation(false);
	PendingPresentations.Reset();
	NextPresentationSequenceNumber = 1;
	NextFeedbackSequenceNumber = 1;
	EventOccurrenceCounts[0] = 0;
	EventOccurrenceCounts[1] = 0;
	EventOccurrenceCounts[2] = 0;
	PresentationAttackCount = 0;
	PresentationImpactHitCount = 0;
	PresentationImpactMissCount = 0;
	FeedbackCount = 0;
	AudioPlaybackRequestCount = 0;
	MultiStrikeAudioVoicesStartedCount = 0;
	AudioAttackRequestCount = 0;
	AudioImpactHitRequestCount = 0;
	AudioImpactMissRequestCount = 0;
	VFXSpawnRequestCount = 0;
	bHeldItemMotionStarted = false;
	ThrownItemLaunchRequestCount = 0;
	ThrownItemLaunchStartedCount = 0;
	bThrownItemLaunchStarted = false;
	LastPresentationRequest = FGridPlayerAttackPresentationRequest();
	LastFeedbackRequest = FGridPlayerAttackFeedbackRequest();
}

int32 UGridPlayerAttackPresentationComponent::GetAudioPlaybackRequestCountForEvent(EGridPlayerAttackPresentationEvent Event) const
{
	switch (Event)
	{
		case EGridPlayerAttackPresentationEvent::Attack:
			return AudioAttackRequestCount;
		case EGridPlayerAttackPresentationEvent::ImpactHit:
			return AudioImpactHitRequestCount;
		case EGridPlayerAttackPresentationEvent::ImpactMiss:
			return AudioImpactMissRequestCount;
		default:
			return 0;
	}
}

int32 UGridPlayerAttackPresentationComponent::GetPresentationRequestCountForEvent(EGridPlayerAttackPresentationEvent Event) const
{
	switch (Event)
	{
		case EGridPlayerAttackPresentationEvent::Attack:
			return PresentationAttackCount;
		case EGridPlayerAttackPresentationEvent::ImpactHit:
			return PresentationImpactHitCount;
		case EGridPlayerAttackPresentationEvent::ImpactMiss:
			return PresentationImpactMissCount;
		default:
			return 0;
	}
}

void UGridPlayerAttackPresentationComponent::ResetScheduledPresentation(bool bPublishRemainingFeed)
{
	ScheduledStrikes.Reset();
	SequenceClockSeconds = 0.0f;
	SequenceTailSeconds = 0.0f;
	SequenceCombatEnd.Reset();
	if (TurnManager && TurnManager->IsSequencedAttackFeedPending())
	{
		TurnManager->FinishSequencedAttackFeed(bPublishRemainingFeed);
	}
}

void UGridPlayerAttackPresentationComponent::StartStrikePresentation(FScheduledStrike& Strike)
{
	Strike.bAttackStarted = true;
	const bool bLaunch = Strike.Profile.MotionStyle == EGridPlayerAttackMotionStyle::Throw ||
		IsValid(Strike.Request.PreparedThrownItemActor.Get());
	const bool bStartMotionBeforeCue = !bLaunch && UsesSocketedAttackMotion(Strike.Profile);
	if (bStartMotionBeforeCue)
	{
		StartHeldItemMotion(Strike.Request, Strike.Profile);
	}
	EmitPresentation(EGridPlayerAttackPresentationEvent::Attack, Strike.Request, nullptr, Strike.TargetMonster.Get(), Strike.Profile);
	if (bLaunch)
	{
		Strike.ThrownItemActor = StartThrownItemLaunch(Strike.Request, Strike.TargetMonster.Get(), Strike.Profile);
	}
	else if (!bStartMotionBeforeCue)
	{
		StartHeldItemMotion(Strike.Request, Strike.Profile);
	}
}

void UGridPlayerAttackPresentationComponent::DeliverStrikeImpact(FScheduledStrike& Strike)
{
	Strike.bImpactPresented = true;
	AGridMonsterActor* Target = Strike.TargetMonster.Get();
	ConfigureThrownItemOutcome(Strike.ThrownItemActor.Get(), Target, Strike.Result);
	EmitPresentation(Strike.Result.bHit ? EGridPlayerAttackPresentationEvent::ImpactHit : EGridPlayerAttackPresentationEvent::ImpactMiss, Strike.Request,
		&Strike.Result, Target, Strike.Profile, Strike.ContactImpactWorld);
	const FGridPlayerAttackFeedbackRequest Feedback = FGridPlayerAttackFeedbackFormatter::FormatResolved(
		Strike.Request, Strike.Result, ResolveCharacterDisplayName(Strike.Request.AttackerCharacterIndex),
		ResolveMonsterDisplayName(Target), Strike.Profile.FeedbackDurationSeconds);
	EmitFeedback(Feedback);
	if (TurnManager)
	{
		TurnManager->PublishSequencedAttackFeedThroughNextImpact();
	}
}

void UGridPlayerAttackPresentationComponent::AdvanceSequencedPresentation(float DeltaSeconds)
{
	if (ScheduledStrikes.IsEmpty())
	{
		return;
	}
	SequenceClockSeconds += FMath::Max(0.0f, DeltaSeconds);
	for (FScheduledStrike& Strike : ScheduledStrikes)
	{
		if (!Strike.bAttackStarted && SequenceClockSeconds >= Strike.AttackAtSeconds)
		{
			StartStrikePresentation(Strike);
		}
		if (Strike.bAttackStarted && Strike.bHasResult && !Strike.bImpactPresented &&
			SequenceClockSeconds >= Strike.ImpactAtSeconds)
		{
			DeliverStrikeImpact(Strike);
		}
	}
	// Do not discard a result before its recovery, nor a requested strike
	// until its authoritative result arrives. Never synthesize missing hits.
	while (!ScheduledStrikes.IsEmpty() && ScheduledStrikes[0].bImpactPresented &&
		SequenceClockSeconds >= ScheduledStrikes[0].CompleteAtSeconds)
	{
		ScheduledStrikes.RemoveAt(0);
	}
	if (ScheduledStrikes.IsEmpty())
	{
		const TOptional<EGridCombatPhase> CombatEnd = SequenceCombatEnd;
		ResetScheduledPresentation(true);
		if (CombatEnd)
		{
			RestoreHeldItemMotion();
			StopActiveVFX(CombatEnd.GetValue() == EGridCombatPhase::Victory);
			PendingPresentations.Reset();
		}
	}
}

void UGridPlayerAttackPresentationComponent::HandlePlayerAttackRequested(FGridPlayerAttackRequest Request)
{
	bHeldItemMotionStarted = false;
	bThrownItemLaunchStarted = false;
	if (!PartyPawn && TurnManager)
	{
		PartyPawn = TurnManager->PartyPawn;
	}
	const FGridPlayerAttackPresentationProfile Profile = ResolveProfile(Request);
	AGridMonsterActor* TargetMonster = ResolveTargetMonster(Request);
	if (Request.ActionInstanceId.IsValid() && Request.ResolutionCount > 1)
	{
		// A multi-resolution action is one accepted gameplay transaction but
		// several audible/visual strikes with different physical weapon profiles.
		if (ScheduledStrikes.IsEmpty())
		{
			SequenceClockSeconds = 0.0f;
			SequenceTailSeconds = 0.0f;
		}
		FScheduledStrike& Strike = ScheduledStrikes.AddDefaulted_GetRef();
		Strike.Request = Request;
		Strike.Profile = Profile;
		Strike.TargetMonster = TargetMonster;
		const TOptional<float> PreviousStart = ScheduledStrikes.Num() > 1
			? TOptional<float>(ScheduledStrikes[ScheduledStrikes.Num() - 2].AttackAtSeconds) : TOptional<float>();
		const FGridStrikePresentationTiming Timing = FGridStrikePresentationTiming::Schedule(
			Profile, SequenceClockSeconds, SequenceTailSeconds, MinimumStrikeStartIntervalSeconds, PreviousStart);
		Strike.AttackAtSeconds = Timing.AttackAtSeconds;
		Strike.ImpactAtSeconds = Timing.ImpactAtSeconds;
		Strike.CompleteAtSeconds = Timing.CompleteAtSeconds;
		SequenceTailSeconds = Strike.CompleteAtSeconds;
		if (TurnManager)
		{
			TurnManager->BeginSequencedAttackFeed();
		}
		SetComponentTickEnabled(true);
		AdvanceSequencedPresentation(0.0f);
		return;
	}
	FPendingPresentation Pending;
	Pending.Profile = Profile;
	Pending.TargetMonster = TargetMonster;
	PendingPresentations.Add(Request.RequestId, Pending);
	const bool bLaunch = Profile.MotionStyle == EGridPlayerAttackMotionStyle::Throw || IsValid(Request.PreparedThrownItemActor.Get());
	const bool bStartMotionBeforeCue = !bLaunch && UsesSocketedAttackMotion(Profile);
	if (bStartMotionBeforeCue)
	{
		StartHeldItemMotion(Request, Profile);
	}
	EmitPresentation(EGridPlayerAttackPresentationEvent::Attack, Request, nullptr, TargetMonster, Profile);
	if (bLaunch)
	{
		if (FPendingPresentation* StoredPending = PendingPresentations.Find(Request.RequestId))
		{
			StoredPending->ThrownItemActor = StartThrownItemLaunch(Request, TargetMonster, Profile);
		}
	}
	else if (!bStartMotionBeforeCue)
	{
		StartHeldItemMotion(Request, Profile);
	}
}

void UGridPlayerAttackPresentationComponent::HandlePlayerAttackResolved(
	FGridPlayerAttackRequest Request, AGridMonsterActor* TargetMonster, FGridAttackResult Result)
{
	if (Request.ActionInstanceId.IsValid() && Request.ResolutionCount > 1)
	{
		FScheduledStrike* Strike = ScheduledStrikes.FindByPredicate(
			[&Request](const FScheduledStrike& Candidate) { return Candidate.Request.RequestId == Request.RequestId; });
		if (Strike)
		{
			Strike->Result = Result;
			Strike->bHasResult = true;
			Strike->TargetMonster = TargetMonster;
			Strike->ContactImpactWorld = ResolveContactImpact(Request, Result, TargetMonster, Strike->Profile.ImpactHitVFX);
			SetComponentTickEnabled(true);
		}
		return;
	}
	FGridPlayerAttackPresentationProfile Profile = MakeUnarmedProfile();
	AGridThrownItemActor* ThrownItem = nullptr;
	if (const FPendingPresentation* Pending = PendingPresentations.Find(Request.RequestId))
	{
		Profile = Pending->Profile;
		ThrownItem = Pending->ThrownItemActor.Get();
	}
	else
	{
		Profile = ResolveProfile(Request);
	}

	ConfigureThrownItemOutcome(ThrownItem, TargetMonster, Result);
	const TOptional<FTransform> ContactImpactWorld = ResolveContactImpact(Request, Result, TargetMonster, Profile.ImpactHitVFX);
	EmitPresentation(Result.bHit ? EGridPlayerAttackPresentationEvent::ImpactHit : EGridPlayerAttackPresentationEvent::ImpactMiss, Request, &Result,
		TargetMonster, Profile, ContactImpactWorld);

	FGridPlayerAttackFeedbackRequest Feedback = FGridPlayerAttackFeedbackFormatter::FormatResolved(Request, Result,
		ResolveCharacterDisplayName(Request.AttackerCharacterIndex), ResolveMonsterDisplayName(TargetMonster), Profile.FeedbackDurationSeconds);
	EmitFeedback(Feedback);
	PendingPresentations.Remove(Request.RequestId);
}

void UGridPlayerAttackPresentationComponent::HandlePlayerAttackRejected(int32 AttackerCharacterIndex, EGridPlayerAttackRejectReason RejectReason)
{
	bHeldItemMotionStarted = false;
	bThrownItemLaunchStarted = false;
	FGridPlayerAttackFeedbackRequest Feedback;
	Feedback.bAccepted = false;
	Feedback.RejectReason = RejectReason;
	Feedback.Outcome = EGridPlayerAttackFeedbackOutcome::Rejected;
	Feedback.AttackRequest.AttackerCharacterIndex = AttackerCharacterIndex;
	Feedback.SourceDisplayName = ResolveCharacterDisplayName(AttackerCharacterIndex);
	Feedback.PrimaryText = FGridPlayerAttackFeedbackFormatter::FormatRejectReason(RejectReason);
	Feedback.SuggestedColor = FLinearColor(0.9f, 0.25f, 0.15f);
	Feedback.DurationSeconds = 1.25f;
	EmitFeedback(Feedback);
}

void UGridPlayerAttackPresentationComponent::HandleIncomingAttackResolved(AGridMonsterActor* Monster, int32 TargetCharacterIndex, FGridAttackResult Result)
{
	const AGrimrockPartyPawn* DefendingParty = TurnManager ? TurnManager->PartyPawn.Get() : nullptr;
	if (!IsValid(DefendingParty) || !GetWorld() || Result.EquipmentDefenseEvents.IsEmpty())
	{
		return;
	}
	const UGridItemSubsystem* Registry = FGridAttackPresentationReadModel::RegistryFor(DefendingParty->PartyInventoryComponent);
	if (!Registry)
	{
		return;
	}
	const USceneComponent* View = DefendingParty->Camera ? static_cast<const USceneComponent*>(DefendingParty->Camera) : DefendingParty->GetRootComponent();
	if (!View)
	{
		return;
	}
	const FRotator Facing = View->GetComponentRotation();
	const FVector Location = View->GetComponentLocation() + Facing.Vector() * 65.0f;
	for (const FGridEquipmentDefenseEvent& Event : Result.EquipmentDefenseEvents)
	{
		if (Event.Cue == EGridEquipmentDefenseCue::Parry ? !Result.bEquipmentParried : !Result.bHit)
		{
			continue;
		}
		const FGridActionPresentation* Profile = Registry->FindEquipmentDefensePresentation(Event);
		if (!Profile)
		{
			continue;
		}
		const FGridAudioVariants* Audio = nullptr;
		const FGridVFXVariants* VFX = nullptr;
		switch (Event.Cue)
		{
			case EGridEquipmentDefenseCue::Parry:
				Audio = &Profile->ParryAudio;
				VFX = &Profile->ParryVFX;
				break;
			case EGridEquipmentDefenseCue::PhysicalAbsorption:
				Audio = &Profile->BlockAudio;
				VFX = &Profile->BlockVFX;
				break;
			case EGridEquipmentDefenseCue::MagicalAbsorption:
				Audio = &Profile->MagicalBlockAudio;
				VFX = &Profile->MagicalBlockVFX;
				break;
		}
		const uint32 Seed = HashCombine(GetTypeHash(Event.RuntimeObjectId), GetTypeHash(Result.NaturalAttackRoll));
		USoundBase* Sound = bAudioEnabled && Audio ? ResolveVariation(Audio->Sounds, static_cast<int32>(Seed)) : nullptr;
		if (Sound && bNativeAudioPlaybackEnabled)
		{
			FRandomStream Pitch(static_cast<int32>(HashCombine(Seed, MON114PitchSeedSalt)));
			UGameplayStatics::PlaySoundAtLocation(this, Sound, Location, Audio->VolumeMultiplier, Pitch.FRandRange(Audio->PitchMin, Audio->PitchMax));
		}
		UNiagaraSystem* System = bVFXEnabled && VFX ? ResolveVariation(VFX->Systems, static_cast<int32>(Seed)) : nullptr;
		if (System && bNativeVFXSpawnEnabled)
		{
			if (UNiagaraComponent* Spawned = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
					this, System, Location + Facing.RotateVector(VFX->LocationOffset), Facing + VFX->RotationOffset, VFX->Scale))
			{
				ActiveNiagaraComponents.Add(Spawned);
			}
		}
		UE_LOG(LogGridPlayerAttackPresentation, Verbose,
			TEXT("[EquipmentDefensePresentation] Target=%d Monster=%s Item=%s Guid=%s Level=%d Slot=%d Points=%d Sound=%s Niagara=%s"), TargetCharacterIndex,
			*GetNameSafe(Monster), *Event.ItemDefinitionId.ToString(), *Event.RuntimeObjectId.ToString(), Event.ItemLevel, static_cast<int32>(Event.Slot),
			Event.Absorbed, *GetNameSafe(Sound), *GetNameSafe(System));
	}
}

void UGridPlayerAttackPresentationComponent::HandleCombatEnded(EGridCombatPhase ResultPhase)
{
	if (!ScheduledStrikes.IsEmpty())
	{
		// Victory from a first-strike kill must not swallow its impact, nor
		// the related combat-feed line and audio. EndPlay/abort cancels instead.
		SequenceCombatEnd = ResultPhase;
		return;
	}
	RestoreHeldItemMotion();
	StopActiveVFX(ResultPhase == EGridCombatPhase::Victory);
	PendingPresentations.Reset();
}

FGridPlayerAttackPresentationProfile UGridPlayerAttackPresentationComponent::ResolveProfile(const FGridPlayerAttackRequest& Request) const
{
	if (Request.OffensiveItemDefinitionId.IsNone())
	{
		return MakeUnarmedProfile();
	}
	UGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	const UGridItemSubsystem* Canonical = GameInstance ?
		GameInstance->GetSubsystem<UGridItemSubsystem>() : nullptr;
	if (IsValid(Canonical) && Canonical->ContainsItem(Request.OffensiveItemDefinitionId))
	{
		FGridPlayerAttackPresentationProfile ArmProfile;
		if (FGridAttackPresentationReadModel::TryResolve(Canonical, Request, ArmProfile))
		{
			return ArmProfile;
		}
		FGridResolvedItem Resolved;
		if (Canonical->ResolveItem(Request.OffensiveItemDefinitionId, 0, Resolved) &&
			!Resolved.bIsArmament && Resolved.AmmoKindId.IsNone())
		{
			FGridPlayerAttackPresentationProfile Native;
			if (Canonical->ResolveDetailedNonArmEquippedPresentation(
				Request.OffensiveItemDefinitionId, Request.OffensiveEquipmentSlot, Native))
			{
				return Native;
			}
			// A registered non-ARM item never falls back to its historical
			// PlayerAttackPresentationProfile even when the binding is invalid.
			return FGridPlayerAttackPresentationProfile();
		}
		// Known identities with an invalid/missing presentation source are
		// never allowed to resurrect old weapon data. This is presentation
		// only; damage and the committed projectile remain authoritative.
		return FGridPlayerAttackPresentationProfile();
	}
	return FGridPlayerAttackPresentationProfile();
}

AGridMonsterActor* UGridPlayerAttackPresentationComponent::ResolveTargetMonster(const FGridPlayerAttackRequest& Request) const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}
	for (TActorIterator<AGridMonsterActor> It(World); It; ++It)
	{
		if (It->ResolvePersistenceId() == Request.TargetMonsterId)
		{
			return *It;
		}
	}
	return nullptr;
}

TOptional<FTransform> UGridPlayerAttackPresentationComponent::ResolveContactImpact(
	const FGridPlayerAttackRequest& Request, const FGridAttackResult& Result, const AGridMonsterActor* Target, const FGridPlayerAttackVFXDefinition& VFX) const
{
	if (!Result.bHit || !bVFXEnabled || VFX.ReferenceFrame != EGridVFXReferenceFrame::Contact || !VFX.HasConfiguredSystem() || !VFX.IsValid() ||
		Request.PreparedThrownItemActor)
	{
		return {};
	}
	FTransform ContactToWorld;
	const USkeletalMeshComponent* Mesh = IsValid(Target) ? Target->SkeletalMeshComponent.Get() : nullptr;
	if (IsValid(PartyPawn) && IsValid(Mesh))
	{
		const FVector SourceWorld = PartyPawn->Camera ? PartyPawn->Camera->GetComponentLocation() : PartyPawn->GetActorLocation();
		const GridImpactContact::ESurface Quality = GridImpactContact::ResolveMelee(*Mesh, SourceWorld, ContactToWorld);
		if (Quality != GridImpactContact::ESurface::Unavailable)
		{
			const FTransform VFXWorld = GridImpactContact::Compose(ContactToWorld, VFX.LocationOffset, VFX.RotationOffset, VFX.Scale);
			UE_LOG(LogGridPlayerAttackPresentation, Verbose, TEXT("[ImpactContact] Target=%s Quality=%s Source=%s Contact=%s Normal=%s Niagara=%s"),
				*GetNameSafe(Target), Quality == GridImpactContact::ESurface::PhysicsAsset ? TEXT("PhysicsAsset") : TEXT("VisualBounds"),
				*SourceWorld.ToCompactString(), *ContactToWorld.GetLocation().ToCompactString(),
				*ContactToWorld.GetRotation().GetForwardVector().ToCompactString(), *VFXWorld.GetLocation().ToCompactString());
			return VFXWorld;
		}
	}
	UE_LOG(LogGridPlayerAttackPresentation, Verbose, TEXT("[ImpactContact] Target=%s Quality=Unavailable"), *GetNameSafe(Target));
	return {};
}

void UGridPlayerAttackPresentationComponent::EmitPresentation(EGridPlayerAttackPresentationEvent Event, const FGridPlayerAttackRequest& Request,
	const FGridAttackResult* Result, AGridMonsterActor* TargetMonster, const FGridPlayerAttackPresentationProfile& Profile,
	const TOptional<FTransform>& ContactImpactWorld)
{
	const int32 EventIndex = GetEventIndex(Event);
	if (EventIndex == INDEX_NONE)
	{
		return;
	}
	const int32 Occurrence = ++EventOccurrenceCounts[EventIndex];
	const int32 Seed = BuildPresentationSeed(Request, Event, Occurrence);
	const FGridPlayerAttackAudioDefinition* Audio = nullptr;
	const FGridPlayerAttackVFXDefinition* VFX = nullptr;
	switch (Event)
	{
		case EGridPlayerAttackPresentationEvent::Attack:
			Audio = &Profile.AttackAudio;
			VFX = &Profile.AttackVFX;
			++PresentationAttackCount;
			break;
		case EGridPlayerAttackPresentationEvent::ImpactHit:
			Audio = &Profile.ImpactHitAudio;
			if (Result)
			{
				const UGridMonsterDefinitionAsset* Definition = TargetMonster ? TargetMonster->MonsterDefinition.Get() : nullptr;
				const bool bBodyHit = Result->HealthDamage > 0 && Result->PhysicalArmorDamage == 0 && Result->MagicalArmorDamage == 0;
				Audio = &Profile.SelectImpactAudio(*Result, bBodyHit && Definition ? Definition->BodyImpactSurface : EGridAttackImpactSurface::Unknown);
			}
			VFX = &Profile.ImpactHitVFX;
			++PresentationImpactHitCount;
			break;
		case EGridPlayerAttackPresentationEvent::ImpactMiss:
			Audio = &Profile.ImpactMissAudio;
			VFX = &Profile.ImpactMissVFX;
			++PresentationImpactMissCount;
			break;
	}

	FGridPlayerAttackPresentationRequest Presentation;
	Presentation.SequenceNumber = NextPresentationSequenceNumber++;
	Presentation.Event = Event;
	Presentation.AttackRequest = Request;
	Presentation.TargetMonster = TargetMonster;
	if (Result)
	{
		Presentation.AttackResult = *Result;
		Presentation.bHasAttackResult = true;
	}

	if (Request.ResolutionCount > 1 && Event == EGridPlayerAttackPresentationEvent::Attack && bAudioEnabled &&
		(!Audio || !Audio->HasConfiguredSound()))
	{
		UE_LOG(LogGridPlayerAttackPresentation, Warning,
			TEXT("[ARMEMENT-LOT02.19.2.2] MultiHitAttackSoundMissing Item=%s Hand=%s Strike=%d/%d"),
			*Request.OffensiveItemDefinitionId.ToString(), *UEnum::GetValueAsString(Request.OffensiveEquipmentSlot),
			Request.ResolutionIndex + 1, Request.ResolutionCount);
	}

	const FVector SourceLocation = PartyPawn && PartyPawn->Camera ? PartyPawn->Camera->GetComponentLocation()
		: PartyPawn                                               ? PartyPawn->GetActorLocation()
																  : FVector::ZeroVector;
	const FVector EventLocation = Event == EGridPlayerAttackPresentationEvent::Attack ? SourceLocation
		: TargetMonster                                                               ? TargetMonster->GetActorLocation()
																					  : SourceLocation;

	if (bAudioEnabled && Audio && Audio->IsValid())
	{
		Presentation.ResolvedSound = ResolveVariation(Audio->Sounds, static_cast<int32>(Seed));
		Presentation.VolumeMultiplier = Audio->VolumeMultiplier;
		FRandomStream PitchStream(static_cast<int32>(HashCombine(static_cast<uint32>(Seed), MON114PitchSeedSalt)));
		Presentation.PitchMultiplier =
			FMath::IsNearlyEqual(Audio->PitchMin, Audio->PitchMax) ? Audio->PitchMin : PitchStream.FRandRange(Audio->PitchMin, Audio->PitchMax);
		if (Presentation.ResolvedSound)
		{
			++AudioPlaybackRequestCount;
			switch (Event)
			{
				case EGridPlayerAttackPresentationEvent::Attack:
					++AudioAttackRequestCount;
					break;
				case EGridPlayerAttackPresentationEvent::ImpactHit:
					++AudioImpactHitRequestCount;
					break;
				case EGridPlayerAttackPresentationEvent::ImpactMiss:
					++AudioImpactMissRequestCount;
					break;
			}
			if (bNativeAudioPlaybackEnabled && GetWorld())
			{
				if (Request.ActionInstanceId.IsValid() && Request.ResolutionCount > 1)
				{
					// Weapon sounds belong to the first-person listener. A
					// 3D attenuation/concurrency rule on a shared SoundCue
					// could make the second physical weapon inaudible even
					// when its Attack delegate was successfully dispatched.
					if (!SequencedAttackConcurrency)
					{
						SequencedAttackConcurrency = NewObject<USoundConcurrency>(this);
						SequencedAttackConcurrency->Concurrency.MaxCount = 8;
						SequencedAttackConcurrency->Concurrency.RetriggerTime = 0.0f;
						SequencedAttackConcurrency->Concurrency.ResolutionRule = EMaxConcurrentResolutionRule::StopOldest;
					}
					if (UAudioComponent* Voice = UGameplayStatics::SpawnSound2D(
						this, Presentation.ResolvedSound, Presentation.VolumeMultiplier,
						Presentation.PitchMultiplier, 0.0f, SequencedAttackConcurrency))
					{
						++MultiStrikeAudioVoicesStartedCount;
					}
					else
					{
						UE_LOG(LogGridPlayerAttackPresentation, Warning,
							TEXT("[ARMEMENT-LOT02.19.2.2] MultiHitAudioSpawnFailed Item=%s Hand=%s Strike=%d/%d Event=%s Sound=%s"),
							*Request.OffensiveItemDefinitionId.ToString(),
							*UEnum::GetValueAsString(Request.OffensiveEquipmentSlot),
							Request.ResolutionIndex + 1, Request.ResolutionCount,
							*UEnum::GetValueAsString(Event), *GetNameSafe(Presentation.ResolvedSound));
					}
				}
				else
				{
					// Existing spatial audio behavior is unchanged for every
					// single-strike attack and thrown projectile.
					UGameplayStatics::PlaySoundAtLocation(
						this, Presentation.ResolvedSound, EventLocation, Presentation.VolumeMultiplier, Presentation.PitchMultiplier);
				}
			}
		}
	}

	USceneComponent* AttachComponent = nullptr;
	if (Event == EGridPlayerAttackPresentationEvent::Attack)
	{
		if (VFX && VFX->bAttachToHeldItem && PartyPawn)
		{
			AGridItemActor* HeldItem = PartyPawn->IsHoldingItem(Request.OffensiveItemDefinitionId) ? PartyPawn->HeldItemActor.Get() : nullptr;
			if (TransientMotionItemId.IsValid() && TransientMotionItemId == Request.PresentationSource.RuntimeObjectId)
			{
				HeldItem = AnimatedHeldItemActor.Get();
			}
			if (HeldItem)
			{
				UStaticMeshComponent* HeldMesh = HeldItem->MeshComponent;
				AttachComponent = HeldMesh && !VFX->SocketName.IsNone() && HeldMesh->DoesSocketExist(VFX->SocketName) &&
					HeldMesh->DoesSocketExist(GridAttackPresentationMotion::GripSocketName())
					? static_cast<USceneComponent*>(HeldMesh) : HeldItem->GetRootComponent();
				Presentation.bAttachVFXToHeldItem = AttachComponent != nullptr;
			}
		}
		if (!AttachComponent && PartyPawn)
		{
			AttachComponent = PartyPawn->Camera ? static_cast<USceneComponent*>(PartyPawn->Camera) : PartyPawn->GetRootComponent();
		}
	}

	if (VFX && VFX->IsValid())
	{
		const bool bContact = VFX->ReferenceFrame == EGridVFXReferenceFrame::Contact;
		Presentation.ResolvedSystem = bVFXEnabled && (!bContact || ContactImpactWorld) ? ResolveVariation(VFX->Systems, static_cast<int32>(Seed)) : nullptr;
		Presentation.VFXAttachComponent = AttachComponent;
		Presentation.SocketName = VFX->SocketName;
		if (bContact)
		{
			if (ContactImpactWorld)
				Presentation.VFXWorldTransform = ContactImpactWorld.GetValue();
		}
		else if (Event == EGridPlayerAttackPresentationEvent::Attack && AttachComponent)
		{
			Presentation.VFXWorldTransform =
				FTransform(VFX->RotationOffset, VFX->LocationOffset, VFX->Scale) * AttachComponent->GetSocketTransform(VFX->SocketName, RTS_World);
		}
		else
		{
			const FRotator FacingRotation =
				PartyPawn && TargetMonster ? (TargetMonster->GetActorLocation() - PartyPawn->GetActorLocation()).Rotation() : FRotator::ZeroRotator;
			Presentation.VFXWorldTransform =
				FTransform((FacingRotation + VFX->RotationOffset).GetNormalized(), EventLocation + VFX->LocationOffset, VFX->Scale);
		}

		if (Presentation.ResolvedSystem)
		{
			++VFXSpawnRequestCount;
			if (bNativeVFXSpawnEnabled && GetWorld())
			{
				UNiagaraComponent* Spawned = nullptr;
				if (Event == EGridPlayerAttackPresentationEvent::Attack && AttachComponent)
				{
					Spawned = UNiagaraFunctionLibrary::SpawnSystemAttached(Presentation.ResolvedSystem, AttachComponent, VFX->SocketName, VFX->LocationOffset,
						VFX->RotationOffset, VFX->Scale, EAttachLocation::KeepRelativeOffset, true, ENCPoolMethod::None, true, true);
				}
				else
				{
					Spawned = UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, Presentation.ResolvedSystem, Presentation.VFXWorldTransform.GetLocation(),
						Presentation.VFXWorldTransform.Rotator(), Presentation.VFXWorldTransform.GetScale3D(), true, true, ENCPoolMethod::None, true);
				}
				if (Spawned)
				{
					ActiveNiagaraComponents.RemoveAll(
						[](const auto& Component)
						{
							return !Component.IsValid();
						});
					ActiveNiagaraComponents.Add(Spawned);
					if (Event == EGridPlayerAttackPresentationEvent::ImpactHit && Result && Result->TargetHealthBefore > 0 && Result->TargetHealthAfter <= 0)
					{
						LethalImpactVFX = Spawned;
					}
				}
			}
		}
	}

	LastPresentationRequest = Presentation;
	OnPresentationRequested.Broadcast(Presentation);
	UE_LOG(LogGridPlayerAttackPresentation, Log,
		TEXT("[GridPlayerAttackPresentation] Seq=%d Event=%s Attack=%s Item=%s Hand=%s Strike=%d/%d Sound=%s AudioConfigured=%s AudioEnabled=%s NativeEnabled=%s NativeVoices=%d Niagara=%s"),
		Presentation.SequenceNumber, *UEnum::GetValueAsString(Event), *Request.AttackId.ToString(),
		*Request.OffensiveItemDefinitionId.ToString(), *UEnum::GetValueAsString(Request.OffensiveEquipmentSlot),
		Request.ResolutionIndex + 1, Request.ResolutionCount,
		*GetNameSafe(Presentation.ResolvedSound),
		Audio && Audio->HasConfiguredSound() ? TEXT("true") : TEXT("false"),
		bAudioEnabled ? TEXT("true") : TEXT("false"),
		bNativeAudioPlaybackEnabled ? TEXT("true") : TEXT("false"),
		MultiStrikeAudioVoicesStartedCount, *GetNameSafe(Presentation.ResolvedSystem));
}

void UGridPlayerAttackPresentationComponent::EmitFeedback(const FGridPlayerAttackFeedbackRequest& InFeedback)
{
	FGridPlayerAttackFeedbackRequest Feedback = InFeedback;
	Feedback.SequenceNumber = NextFeedbackSequenceNumber++;
	LastFeedbackRequest = Feedback;
	++FeedbackCount;
	OnFeedbackRequested.Broadcast(Feedback);
	if (bNativeFeedbackEnabled && RuntimeActor)
	{
		RuntimeActor->ShowCombatFeedback(Feedback);
	}
}

void UGridPlayerAttackPresentationComponent::StartHeldItemMotion(const FGridPlayerAttackRequest& Request, const FGridPlayerAttackPresentationProfile& Profile)
{
	RestoreHeldItemMotion();
	if (Profile.MotionStyle == EGridPlayerAttackMotionStyle::Throw || !Profile.bAnimateHeldItem || Request.OffensiveItemDefinitionId.IsNone() || !PartyPawn ||
		!PartyPawn->PartyInventoryComponent ||
		PartyPawn->PartyInventoryComponent->GetSelectedCharacterIndex() != Request.AttackerCharacterIndex)
	{
		return;
	}

	AGridItemActor* HeldItem = PartyPawn->IsHoldingItem(Request.OffensiveItemDefinitionId) ? PartyPawn->HeldItemActor.Get() : nullptr;
	const FGridPlayerAttackVFXDefinition& Trail = Profile.AttackVFX;
	if (!HeldItem && UsesSocketedAttackMotion(Profile))
	{
		FGridItemInstance Equipped;
		if (PartyPawn->PartyInventoryComponent->GetEquippedItem(Request.AttackerCharacterIndex, Request.OffensiveEquipmentSlot, Equipped) &&
			Equipped.RuntimeObjectId == Request.PresentationSource.RuntimeObjectId && Equipped.ItemDefinitionId == Request.OffensiveItemDefinitionId)
		{
			HeldItem = PartyPawn->SpawnHeldItemAttackVisual(Equipped, Trail.SocketName);
			if (HeldItem)
			{
				TransientMotionItemId = Equipped.RuntimeObjectId;
				TransientMotionSlot = Request.OffensiveEquipmentSlot;
			}
		}
	}
	if (!HeldItem)
	{
		return;
	}

	AnimatedHeldItemActor = HeldItem;
	const USceneComponent* Root = HeldItem->GetRootComponent();
	MotionInitialRelativeTransform = Root ? Root->GetRelativeTransform() : FTransform::Identity;
	MotionDurationSeconds = Profile.MotionDurationSeconds;
	MotionPeakLocationOffset = Profile.PeakLocationOffset;
	MotionPeakRotationOffset = Profile.PeakRotationOffset;
	MotionLocalPivot = GridAttackPresentationMotion::ResolveLocalPivot(HeldItem->MeshComponent);
	MotionElapsedSeconds = 0.0f;
	bMotionActive = true;
	bHeldItemMotionStarted = true;
	SetComponentTickEnabled(true);
}

AGridThrownItemActor* UGridPlayerAttackPresentationComponent::StartThrownItemLaunch(
	const FGridPlayerAttackRequest& Request, AGridMonsterActor* TargetMonster, const FGridPlayerAttackPresentationProfile& Profile)
{
	RestoreHeldItemMotion();
	const bool bEquippedSource =
		Request.OffensiveEquipmentSlot == EGridEquipmentSlot::MainHand || Request.OffensiveEquipmentSlot == EGridEquipmentSlot::OffHand;
	const bool bInventorySource = Request.OffensiveEquipmentSlot == EGridEquipmentSlot::None;
	if (Request.OffensiveItemDefinitionId.IsNone() || (!bEquippedSource && !bInventorySource))
	{
		return nullptr;
	}
	if (Profile.MotionStyle != EGridPlayerAttackMotionStyle::Throw && !IsValid(Request.PreparedThrownItemActor.Get()))
	{
		return nullptr;
	}

	++ThrownItemLaunchRequestCount;
	if (IsValid(Request.PreparedThrownItemActor.Get()))
	{
		++ThrownItemLaunchStartedCount;
		bThrownItemLaunchStarted = true;
		AGridThrownItemActor* ThrownItem = Request.PreparedThrownItemActor.Get();
		const UGridItemSubsystem* Registry = FGridAttackPresentationReadModel::RegistryFor(PartyPawn ? PartyPawn->PartyInventoryComponent.Get() : nullptr);
		if (Registry)
		{
			ThrownItem->StartCombatFlightPresentation(Request, *Registry, bAudioEnabled && bNativeAudioPlaybackEnabled, bVFXEnabled && bNativeVFXSpawnEnabled);
		}
		return ThrownItem;
	}

	// Equipped projectiles are gameplay state committed by the TurnManager.
	// Presentation must never extract or consume an equipped item as a
	// side-effect of receiving a visual event.
	if (bEquippedSource)
	{
		UE_LOG(LogGridPlayerAttackPresentation, Warning, TEXT("[GridPlayerAttackPresentation] MissingPreparedThrow Attack=%s Item=%s Character=%d Slot=%s"),
			*Request.AttackId.ToString(), *Request.OffensiveItemDefinitionId.ToString(), Request.AttackerCharacterIndex,
			*UEnum::GetValueAsString(Request.OffensiveEquipmentSlot));
		return nullptr;
	}

	if (!bNativeThrownItemLaunchEnabled || !Profile.bAnimateHeldItem || !PartyPawn || !IsValid(TargetMonster))
	{
		return nullptr;
	}

	const FVector TargetLocation = TargetMonster->CollisionComponent ? TargetMonster->CollisionComponent->Bounds.Origin : TargetMonster->GetActorLocation();
	AGridThrownItemActor* ThrownItem =
		PartyPawn->TryLaunchInventoryItemForAttack(Request.AttackerCharacterIndex, Request.OffensiveItemDefinitionId, TargetLocation, Request.PartyCell);
	if (!ThrownItem)
	{
		UE_LOG(LogGridPlayerAttackPresentation, Warning, TEXT("[GridPlayerAttackPresentation] ThrownLaunch=false Attack=%s Item=%s Character=%d Slot=%s"),
			*Request.AttackId.ToString(), *Request.OffensiveItemDefinitionId.ToString(), Request.AttackerCharacterIndex,
			*UEnum::GetValueAsString(Request.OffensiveEquipmentSlot));
		return nullptr;
	}

	++ThrownItemLaunchStartedCount;
	bThrownItemLaunchStarted = true;
	UE_LOG(LogGridPlayerAttackPresentation, Log, TEXT("[GridPlayerAttackPresentation] ThrownLaunch=true Attack=%s Item=%s RuntimeId=%s"),
		*Request.AttackId.ToString(), *Request.OffensiveItemDefinitionId.ToString(), *ThrownItem->ThrownItemInstance.RuntimeObjectId.ToString());
	return ThrownItem;
}

void UGridPlayerAttackPresentationComponent::ConfigureThrownItemOutcome(
	AGridThrownItemActor* ThrownItem, AGridMonsterActor* TargetMonster, const FGridAttackResult& Result)
{
	if (!IsValid(ThrownItem))
	{
		return;
	}

	FVector TargetLocation = ThrownItem->GetActorLocation();
	float AcceptanceRadius = 24.0f;
	if (TargetMonster)
	{
		TargetLocation = TargetMonster->CollisionComponent ? TargetMonster->CollisionComponent->Bounds.Origin : TargetMonster->GetActorLocation();
		if (TargetMonster->CollisionComponent)
		{
			AcceptanceRadius = FMath::Clamp(TargetMonster->CollisionComponent->GetScaledBoxExtent().GetMin() * 0.75f, 12.0f, 75.0f);
		}
	}
	// A combat miss must not leave an arrow sticking in a monster that was missed.
	if (ThrownItem->bRangedAmmunitionProjectile && !Result.bHit && IsValid(TargetMonster) && IsValid(ThrownItem->CollisionComponent))
	{
		ThrownItem->CollisionComponent->IgnoreActorWhenMoving(TargetMonster, true);
	}
	ThrownItem->ConfigureCombatPresentationTarget(Result.bHit && IsValid(TargetMonster), TargetLocation, AcceptanceRadius,
		IsValid(TargetMonster) ? TargetMonster->CurrentCell : FIntPoint(INDEX_NONE, INDEX_NONE));
	if (ThrownItem->bRangedAmmunitionProjectile)
	{
		// Damage/hit has already been committed; this is presentation only.
		ThrownItem->ConfigureRangedHitEmbedding(Result.bHit ? TargetMonster : nullptr);
		if (!Result.bHit && IsValid(TargetMonster))
		{
			const FVector TargetExtent = IsValid(TargetMonster->CollisionComponent)
				? TargetMonster->CollisionComponent->Bounds.BoxExtent : FVector(45.0f);
			ThrownItem->ConfigureRangedMissDeflection(TargetLocation, TargetExtent);
		}
	}
}

void UGridPlayerAttackPresentationComponent::RestoreHeldItemMotion()
{
	if (AGridItemActor* Item = AnimatedHeldItemActor.Get())
	{
		if (TransientMotionItemId.IsValid())
		{
			Item->OnRemovedFromWorld();
			Item->Destroy();
		}
		else
		{
			Item->SetActorRelativeTransform(MotionInitialRelativeTransform);
		}
	}
	TransientMotionItemId.Invalidate();
	TransientMotionSlot = EGridEquipmentSlot::None;
	AnimatedHeldItemActor.Reset();
	bMotionActive = false;
	MotionElapsedSeconds = 0.0f;
	// A second strike must keep the scheduler ticking even when no weapon
	// model is held in front of the camera.
	SetComponentTickEnabled(!ScheduledStrikes.IsEmpty());
}

void UGridPlayerAttackPresentationComponent::StopActiveVFX(bool bFinishLethalImpact)
{
	// Completion can synchronously auto-destroy Niagara and invoke callbacks.
	// Detach the list before calling into the component lifecycle.
	TArray<TWeakObjectPtr<UNiagaraComponent>> Components = MoveTemp(ActiveNiagaraComponents);
	ActiveNiagaraComponents.Reset();

	for (const TWeakObjectPtr<UNiagaraComponent>& Component : Components)
	{
		// A final hit is spawned before Victory is broadcast, often within
		// the same frame. Let that detached one-shot play and auto-destroy.
		if (bFinishLethalImpact && Component.IsValid() && Component == LethalImpactVFX)
		{
			ActiveNiagaraComponents.AddUnique(Component);
			continue;
		}
		if (UNiagaraComponent* Niagara = Component.Get())
		{
			Niagara->DeactivateImmediate();
		}
		// Never dereference the old pointer after immediate deactivation.
		if (UNiagaraComponent* Niagara = Component.Get())
		{
			Niagara->DestroyComponent();
		}
	}
	if (!bFinishLethalImpact)
		LethalImpactVFX.Reset();
}

FText UGridPlayerAttackPresentationComponent::ResolveCharacterDisplayName(int32 CharacterIndex) const
{
	FGridInventoryCharacterSummary Summary;
	if (PartyPawn && PartyPawn->PartyInventoryComponent && PartyPawn->PartyInventoryComponent->GetCharacterSummary(CharacterIndex, Summary) &&
		!Summary.DisplayName.IsEmpty())
	{
		return Summary.DisplayName;
	}
	return NSLOCTEXT("GridPlayerAttackPresentation", "UnknownCharacter", "Le personnage");
}

FText UGridPlayerAttackPresentationComponent::ResolveMonsterDisplayName(const AGridMonsterActor* Monster) const
{
	return Monster && Monster->MonsterDefinition && !Monster->MonsterDefinition->DisplayName.IsEmpty()
		? Monster->MonsterDefinition->DisplayName
		: NSLOCTEXT("GridPlayerAttackPresentation", "UnknownMonster", "le monstre");
}
