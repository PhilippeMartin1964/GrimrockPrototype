#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "Sound/SoundBase.h"
#include "NiagaraSystem.h"
#include "Runtime/Inspection/GridItemInspectionReadModel.h"
#include "UObject/StrongObjectPtr.h"

enum class EGridWorkshopFilter : uint8
{
	All, Armaments, Equipment, Other
};

struct FGridWorkshopEntry
{
	FName Id;
	FText Name;
	FName ArchetypeId;
	bool bArmament = false;
	bool bEquipment = false;
	bool bResolved = false;
};

enum class EGridWorkshopFinishField : uint8 { BladeRoughness, Engraving, Gold, Count };

/** Copy of a resolved local finish, bound to one canonical item and exact level.
 * Only supported scalar channels may be changed. No asset writes. */
struct FGridWorkshopFinishTrial
{
	void Begin(const FGridItemInspectionView& View);
	bool Set(EGridWorkshopFinishField Field, float Value);
	void Reset(EGridWorkshopFinishField Field);
	void ResetAll() { Proposed = Original; }
	bool Supports(EGridWorkshopFinishField Field) const;
	bool IsActive() const { return !(Original == Proposed); }
	bool Matches(const FGridItemInspectionView& View) const;
	FGridItemInspectionView Project(const FGridItemInspectionView& View) const;
	float OriginalValue(EGridWorkshopFinishField Field) const;
	float ProposedValue(EGridWorkshopFinishField Field) const;
	static FName Parameter(EGridWorkshopFinishField Field);
	static float Min(EGridWorkshopFinishField Field);
	static float Max(EGridWorkshopFinishField Field);

private:
	FName ItemId = NAME_None;
	int32 Level = INDEX_NONE;
	FGridWeaponFinish Original;
	FGridWeaponFinish Proposed;
	bool Supported[static_cast<int32>(EGridWorkshopFinishField::Count)] = {};
};

/** Audition-only options. Native audio pitch and Niagara age are not time-dilated. */
struct FGridWorkshopPlaybackSettings
{
	float Rate = 1.f;
	bool bAudio = true;
	bool bVFX = true;
	bool bMotion = true;

	bool HasChannel() const { return bAudio || bVFX || bMotion; }
	float Step(float RealDelta) const
	{
		return FMath::Clamp(FMath::Clamp(RealDelta, 0.f, .10f) * FMath::Clamp(Rate, .25f, 2.f), 0.f, .10f);
	}
	static bool AcceptVariant(int32 Count, int32 OneBasedIndex)
	{
		return Count == 0 || (OneBasedIndex >= 1 && OneBasedIndex <= Count);
	}
};

/** Real-time gap after a timed sequence. Restart is always through the normal Play/Stop path. */
struct FGridWorkshopRepeatClock
{
	float WaitingSeconds = 0.f;

	void Reset() { WaitingSeconds = 0.f; }
	bool Advance(bool bEnabled, bool bFinished, float RealDelta, float Interval)
	{
		if (!bEnabled || !bFinished)
		{
			Reset();
			return false;
		}
		WaitingSeconds += FMath::Clamp(RealDelta, 0.f, .10f);
		if (WaitingSeconds < FMath::Clamp(Interval, .25f, 10.f)) return false;
		Reset();
		return true;
	}
};

/** One authored channel, including empty media arrays. No execution permission. */
struct FGridWorkshopMediaChannel
{
	FName ActionId;
	FName PresentationId;
	FName Event;
	FGridAudioVariants Audio;
	FGridVFXVariants VFX;
	// A passive magical cue can be auditioned even when production has no reserve.
	bool bPreviewOnlyWithoutReserve = false;

	bool TrySelectAudio(int32 VariantIndex, TSoftObjectPtr<USoundBase>& Out) const
	{
		Out.Reset();
		if (!Audio.IsValid() || !Audio.Sounds.IsValidIndex(VariantIndex) || Audio.Sounds[VariantIndex].IsNull())
		{
			return false;
		}
		Out = Audio.Sounds[VariantIndex];
		return true;
	}

	bool TrySelectVFX(int32 VariantIndex, TSoftObjectPtr<UNiagaraSystem>& Out) const
	{
		Out.Reset();
		if (!VFX.IsValid() || !VFX.Systems.IsValidIndex(VariantIndex))
		{
			return false;
		}
		Out = VFX.Systems[VariantIndex];
		return true;
	}
};

/** Relative changes to a selected native VFX channel; the source and its asset references stay intact. */
struct FGridWorkshopVFXTrial
{
	FVector Offset = FVector::ZeroVector;
	FRotator Rotation = FRotator::ZeroRotator;
	float Scale = 1.f;
	TOptional<FName> Socket;

	bool IsActive() const
	{
		return Offset != FVector::ZeroVector || Rotation != FRotator::ZeroRotator || Scale != 1.f || Socket.IsSet();
	}
	FGridVFXVariants Project(const FGridVFXVariants& Source) const
	{
		FGridVFXVariants Result = Source;
		if (!Source.Systems.IsEmpty())
		{
			Result.LocationOffset += Offset;
			Result.RotationOffset += Rotation;
			Result.Scale *= Scale;
			if (Socket.IsSet()) Result.SocketName = Socket.GetValue();
		}
		return Result;
	}
};

/** One scripted strike: no combat transaction, damage or invented media. */
struct FGridWorkshopStrikePlan
{
	FGridPlayerAttackPresentationProfile Profile;
	FGridVFXVariants AttackVFX;
	FGridVFXVariants ImpactVFX;
	FGridAttackResult Result;
	EGridAttackImpactSurface Surface = EGridAttackImpactSurface::Unknown;
	float ImpactSeconds = 0.f;
	float EndSeconds = 0.f;

	const FGridPlayerAttackAudioDefinition& ImpactAudio() const { return Profile.SelectImpactAudio(Result, Surface); }
};

/** Definition-only sequence; distinct slots, never a fabricated physical GUID. */
struct FGridWorkshopDualStrike
{
	FGridItemInspectionView View;
	FName ActionId = NAME_None;
	EGridEquipmentSlot Hand = EGridEquipmentSlot::None;
	FGridWorkshopStrikePlan Strike;
	FGridStrikePresentationTiming Timing;
};

struct FGridWorkshopDualPlan
{
	TArray<FGridWorkshopDualStrike> Strikes;
	bool bFirstDefeatsTarget = false;
};

struct FGridWorkshopDualEvent
{
	int32 StrikeIndex = INDEX_NONE;
	bool bImpact = false;
};

/** Clock emits each authored event once; Stop invalidates the entire sequence. */
struct FGridWorkshopDualClock
{
	float Elapsed = 0.f;
	bool bRunning = false;
	int32 NextEvent = 0;

	void Stop() { *this = FGridWorkshopDualClock(); }
	void Start(const FGridWorkshopDualPlan& Plan) { Stop(); bRunning = !Plan.Strikes.IsEmpty(); }
	void Advance(const FGridWorkshopDualPlan& Plan, float Delta, TArray<FGridWorkshopDualEvent>& Out)
	{
		Out.Reset();
		if (!bRunning || Plan.Strikes.IsEmpty()) return;
		const float End = Plan.Strikes.Last().Timing.CompleteAtSeconds;
		Elapsed = FMath::Min(End, Elapsed + FMath::Clamp(Delta, 0.f, .10f));
		while (NextEvent < Plan.Strikes.Num() * 2)
		{
			const int32 Index = NextEvent / 2;
			const bool bImpact = NextEvent % 2 != 0;
			const auto& Timing = Plan.Strikes[Index].Timing;
			if (Elapsed < (bImpact ? Timing.ImpactAtSeconds : Timing.AttackAtSeconds)) break;
			Out.Add({Index, bImpact});
			++NextEvent;
		}
		bRunning = Elapsed < End;
	}
};

struct FGridWorkshopStrikeClock
{
	float Elapsed = 0.f;
	bool bRunning = false;
	bool bImpactEmitted = false;

	void Start() { *this = FGridWorkshopStrikeClock(); bRunning = true; }
	void Stop() { *this = FGridWorkshopStrikeClock(); }
	bool Advance(const FGridWorkshopStrikePlan& Plan, float Delta)
	{
		if (!bRunning) return false;
		Elapsed = FMath::Min(Plan.EndSeconds, Elapsed + FMath::Clamp(Delta, 0.f, .10f));
		const bool bEmit = !bImpactEmitted && Elapsed >= Plan.ImpactSeconds;
		bImpactEmitted |= bEmit;
		bRunning = Elapsed < Plan.EndSeconds;
		return bEmit;
	}
};

/** Scripted visual flight; no physical instance, ballistics or gameplay transaction. */
struct FGridWorkshopProjectilePlan
{
	FGridProjectileActionPresentation Cues;
	FGridItemInspectionView FlightView;
	FGridVFXVariants FlightVFX;
	FVector AngularVelocity = FVector::ZeroVector;
	FName ProjectileItemId = NAME_None;
	int32 ProjectileItemLevel = INDEX_NONE;
	float ContactSeconds = 0.f;
	bool bCollision = true;
};

/** One-based choices for real authored phases; flight and stop have no audio channel. */
struct FGridWorkshopProjectileVariants
{
	int32 ReleaseAudio = 1;
	int32 ReleaseVFX = 1;
	int32 FlightVFX = 1;
	int32 CollisionAudio = 1;
	int32 CollisionVFX = 1;
	int32 StopVFX = 1;

	bool Accept(const FGridWorkshopProjectilePlan& Plan, const FGridWorkshopPlaybackSettings& Settings) const
	{
		const auto& C = Plan.Cues;
		const auto Valid = FGridWorkshopPlaybackSettings::AcceptVariant;
		return (!Settings.bAudio || (Valid(C.ReleaseAudio.Sounds.Num(), ReleaseAudio) &&
			(!Plan.bCollision || Valid(C.CollisionAudio.Sounds.Num(), CollisionAudio)))) &&
			(!Settings.bVFX || (Valid(C.ReleaseVFX.Systems.Num(), ReleaseVFX) &&
				Valid(Plan.FlightVFX.Systems.Num(), FlightVFX) && Valid(C.StopVFX.Systems.Num(), StopVFX) &&
				(!Plan.bCollision || Valid(C.CollisionVFX.Systems.Num(), CollisionVFX))));
	}
};

/** Session-only target settings; offsets are in preview-world centimetres. */
struct FGridWorkshopContactSettings
{
	float FlightDistanceCm = 0.f; // Zero keeps the automatic framing-relative distance.
	float OffsetX = 0.f;
	float OffsetY = 0.f;
	float OffsetZ = 0.f;
	float NormalYaw = 0.f;
	float NormalPitch = 0.f;
	bool bShowTarget = true;

	FVector Offset() const { return FVector(OffsetX, OffsetY, OffsetZ); }
	FRotator NormalOffset() const { return FRotator(NormalPitch, NormalYaw, 0.); }
	FTransform Pose(const FVector& BasePoint, const FVector& BaseNormal) const
	{
		return FTransform(BaseNormal.Rotation().Quaternion() * NormalOffset().Quaternion(), BasePoint + Offset());
	}
};

/** Preview-only segment; the same endpoints drive the mesh and event cues. */
struct FGridWorkshopFlightPath
{
	FVector Start = FVector::ZeroVector;
	FVector End = FVector::ForwardVector;
	FRotator ContactNormalOffset = FRotator::ZeroRotator;

	bool Configure(const FVector& Centre, const FVector& Direction, double AutomaticDistance,
		const FGridWorkshopContactSettings& Settings)
	{
		const double Distance = Settings.FlightDistanceCm > 0.f ? Settings.FlightDistanceCm : AutomaticDistance;
		const FVector Half = Direction.GetSafeNormal() * (Distance * .5);
		Start = Centre - Half;
		End = Centre + Half + Settings.Offset();
		ContactNormalOffset = Settings.NormalOffset();
		return !Start.ContainsNaN() && !End.ContainsNaN() && !ContactNormalOffset.ContainsNaN() &&
			FVector::DistSquared(Start, End) > .01;
	}

	FVector At(float Alpha) const { return FMath::Lerp(Start, End, FMath::Clamp(Alpha, 0.f, 1.f)); }
	FTransform Cue(bool bEnd, bool bContactNormal = false) const
	{
		const FVector Direction = (End - Start).GetSafeNormal(SMALL_NUMBER, FVector::ForwardVector);
		const FQuat Rotation = bContactNormal
			? (-Direction).Rotation().Quaternion() * ContactNormalOffset.Quaternion()
			: Direction.Rotation().Quaternion();
		return FTransform(Rotation, bEnd ? End : Start);
	}
};

struct FGridWorkshopProjectileClock
{
	float Elapsed = 0.f;
	bool bRunning = false;

	void Start() { Elapsed = 0.f; bRunning = true; }
	void Stop() { Elapsed = 0.f; bRunning = false; }
	bool Advance(const FGridWorkshopProjectilePlan& Plan, float Delta)
	{
		if (!bRunning) return false;
		Elapsed = FMath::Min(Plan.ContactSeconds, Elapsed + FMath::Clamp(Delta, 0.f, .10f));
		if (Elapsed < Plan.ContactSeconds) return false;
		bRunning = false;
		return true;
	}
};

/** Session-only registry projection; no world, physical instance or asset writes. */
class FGridItemWorkshopSession
{
public:
	bool Rebuild();
	bool Select(FName Id);
	bool SelectLevel(int32 Level);
	bool ResolveComparison(int32 Level, FGridItemInspectionView& Out) const;
	void ClearSelection();
	bool ResolveStrike(FName ActionId, bool bHit, bool bCritical, EGridAttackImpactSurface Surface,
		bool bDelayed, FGridWorkshopStrikePlan& Out) const;
	bool ResolveDual(FName OffId, int32 OffLevel, const FGridAttackResult& MainResult,
		const FGridAttackResult& OffResult, EGridAttackImpactSurface Surface, bool bFirstDefeatsTarget,
		FGridWorkshopDualPlan& Out) const;
	void GetDualCandidates(int32 OffLevel, TArray<TSharedPtr<FGridWorkshopEntry>>& Out) const;
	bool ResolveDefense(FName Event, FGridWorkshopMediaChannel& Out) const;
	bool ResolveProjectile(FName ActionId, float ContactSeconds, bool bCollision, FGridWorkshopProjectilePlan& Out) const;
	void GetMediaChannels(TArray<TSharedPtr<FGridWorkshopMediaChannel>>& Out, TArray<FName>& UnresolvedBindings) const;
	void Filter(const FString& Search, EGridWorkshopFilter Mode, TArray<TSharedPtr<FGridWorkshopEntry>>& Out) const;

	const FGridItemInspectionView& GetView() const { return View; }
	FName GetSelectedId() const { return SelectedId; }
	int32 GetSelectedLevel() const { return SelectedLevel; }
	const TArray<TSharedPtr<FGridWorkshopEntry>>& GetEntries() const { return Entries; }
	const FString& GetError() const { return Error; }

private:
	TStrongObjectPtr<UGameInstance> GameInstance;
	TStrongObjectPtr<UGridItemSubsystem> Registry;
	TArray<TSharedPtr<FGridWorkshopEntry>> Entries;
	FGridItemInspectionView View;
	FName SelectedId = NAME_None;
	int32 SelectedLevel = INDEX_NONE;
	FString Error;
};
