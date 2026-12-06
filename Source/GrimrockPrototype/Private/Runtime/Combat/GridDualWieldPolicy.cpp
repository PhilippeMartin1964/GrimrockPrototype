#include "Runtime/Combat/GridDualWieldPolicy.h"
#include "Runtime/GridPartyInventoryComponent.h"
#include "Runtime/Items/GridItemSubsystem.h"
#include "GridEquippedAttackReadModel.h"
#include "CoreGlobals.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

namespace
{
	const UGridItemSubsystem* ResolveInventoryRegistry(const UGridPartyInventoryComponent* Inventory)
	{
		const UWorld* World = IsValid(Inventory) ? Inventory->GetWorld() : nullptr;
		UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
		return GameInstance ? GameInstance->GetSubsystem<UGridItemSubsystem>() : nullptr;
	}

	// Both definition-only audition and physical combat use the same action
	// projection and simple-melee predicates. Only the latter validates ownership.
	bool ResolveHandAction(const UGridItemSubsystem* Registry, const FGridResolvedItem& Canonical,
		EGridEquipmentSlot Slot, const FGridItemInstance* Physical, FGridCombatActionDefinition& OutAction)
	{
		OutAction = FGridCombatActionDefinition();
		if (!Registry || !Canonical.IsValid() || !Canonical.bIsArmament ||
			(Slot != EGridEquipmentSlot::MainHand && Slot != EGridEquipmentSlot::OffHand) ||
			Canonical.Weapon.Kind != EGridArmamentKind::Weapon ||
			Canonical.Weapon.HandPolicy == EGridHandPolicy::TwoHanded ||
			!Canonical.Weapon.HasAttackSourceInHand(Slot) ||
			Canonical.Weapon.RangeCells != 1 || !Canonical.Weapon.RequiredAmmoKindId.IsNone())
		{
			return false;
		}
		for (const FGridItemActionBinding& Binding : Canonical.AvailableActions)
		{
			FGridResolvedBoundAction Bound;
			const bool bResolved = Physical
				? Registry->ProjectEquippedAttack(*Physical, Canonical, Binding.ActionId, Slot,
					Physical->RuntimeObjectId, Physical->OwnerGuid, Physical->OwnerCharacterIndex, Bound)
				: Registry->ResolveBoundAttackForHand(Canonical.ItemId, Canonical.ItemLevel, Binding.ActionId, Slot, Bound);
			FGridCombatActionDefinition Candidate;
			if (!bResolved || !FGridEquippedAttackReadModel::ProjectBoundAction(Registry, Canonical, Bound, Candidate))
			{
				continue;
			}
			if (Candidate.ActionType != EGridCombatActionType::MeleeAttack ||
				Candidate.TargetingPolicy != EGridCombatTargetingPolicy::FirstAxialTarget ||
				Candidate.ResolutionProfile != EGridCombatActionResolutionProfile::Attack ||
				Candidate.RangeCells != 1 || Candidate.ResolutionCount != 1 ||
				Candidate.ResourceCosts.ManaCost != 0 ||
				Candidate.ResourceCosts.SourceItemQuantityCost != 0 ||
				Candidate.CooldownRounds != 0)
			{
				continue;
			}
			OutAction = MoveTemp(Candidate);
			return true;
		}
		return false;
	}

	bool ResolveHandSource(const UGridPartyInventoryComponent* Inventory, int32 CharacterIndex,
		EGridEquipmentSlot Slot, const UGridItemSubsystem* Registry, FGridDualWieldSource& OutSource)
	{
		OutSource = FGridDualWieldSource();
		if (!IsValid(Inventory) ||
			!Inventory->GetEquippedItem(CharacterIndex, Slot, OutSource.Item) ||
			!OutSource.Item.IsValid() || OutSource.Item.EquipmentSlot != Slot)
		{
			return false; // A two-handed item's virtual OffHand is not a second physical weapon.
		}
		if (!Registry || !Registry->ContainsItem(OutSource.Item.ItemDefinitionId)) return false;
		OutSource.bRegisteredIdentity = true;
		FGridResolvedItem Canonical;
		if (!Registry->ResolveItem(OutSource.Item.ItemDefinitionId, OutSource.Item.ItemLevel, Canonical) ||
			!ResolveHandAction(Registry, Canonical, Slot, &OutSource.Item, OutSource.Action))
		{
			return false;
		}
		OutSource.Profile = OutSource.Action.OffensiveProfile;
		OutSource.SourceTags = OutSource.Action.SourceTags;
		return true;
	}
}

FName FGridDualWieldPolicy::ActionId()
{
	static const FName DualWieldId(TEXT("Attack_DualWield"));
	return DualWieldId;
}

bool FGridDualWieldPolicy::TryResolveDefinition(const UGridItemSubsystem* Registry, FName ItemId, int32 ItemLevel,
	EGridEquipmentSlot Hand, FName& OutActionId)
{
	OutActionId = NAME_None;
	FGridResolvedItem Canonical;
	FGridCombatActionDefinition Action;
	if (!IsValid(Registry) || !Registry->ResolveItem(ItemId, ItemLevel, Canonical) ||
		!ResolveHandAction(Registry, Canonical, Hand, nullptr, Action))
	{
		return false;
	}
	OutActionId = Action.ActionId;
	return true;
}

bool FGridDualWieldPolicy::TryResolve(const UGridPartyInventoryComponent* Inventory,
	int32 CharacterIndex, FGridDualWieldPair& OutPair,
	const UGridItemSubsystem* RegistryOverride)
{
	OutPair = FGridDualWieldPair();
	const UGridItemSubsystem* Registry =
		RegistryOverride ? RegistryOverride : ResolveInventoryRegistry(Inventory);
	if (!ResolveHandSource(Inventory, CharacterIndex, EGridEquipmentSlot::MainHand, Registry, OutPair.Main) ||
		!ResolveHandSource(Inventory, CharacterIndex, EGridEquipmentSlot::OffHand, Registry, OutPair.Off))
		return false;
	return OutPair.Main.Item.RuntimeObjectId.IsValid() && OutPair.Off.Item.RuntimeObjectId.IsValid() &&
		OutPair.Main.Item.RuntimeObjectId != OutPair.Off.Item.RuntimeObjectId;
}
