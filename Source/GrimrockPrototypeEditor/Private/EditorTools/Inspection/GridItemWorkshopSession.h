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

/** Session-only registry projection; no world, physical instance or asset writes. */
class FGridItemWorkshopSession
{
public:
	bool Rebuild();
	bool Select(FName Id);
	bool SelectLevel(int32 Level);
	bool ResolveComparison(int32 Level, FGridItemInspectionView& Out) const;
	void ClearSelection();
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
