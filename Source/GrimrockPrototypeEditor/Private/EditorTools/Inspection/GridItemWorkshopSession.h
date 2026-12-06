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

/** Preview-only segment; the same endpoints drive the mesh and event cues. */
struct FGridWorkshopFlightPath
{
	FVector Start = FVector::ZeroVector;
	FVector End = FVector::ForwardVector;

	FVector At(float Alpha) const { return FMath::Lerp(Start, End, FMath::Clamp(Alpha, 0.f, 1.f)); }
	FTransform Cue(bool bEnd, bool bContactNormal = false) const
	{
		const FVector Direction = (End - Start).GetSafeNormal(SMALL_NUMBER, FVector::ForwardVector);
		return FTransform((bContactNormal ? -Direction : Direction).Rotation(), bEnd ? End : Start);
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
