#pragma once

#include "GridItemWeight.h"

/** Opt-in Chaos world mass is a unit mass, never the total stack weight. */
struct FGridWorldPhysicsMassReadModel
{
	static bool TryResolve(const UGridItemSubsystem* Registry,
		const FGridItemInstance& Instance, FGridResolvedItem& OutItem)
	{
		return Registry && Registry->ResolvePhysicalItem(Instance, OutItem);
	}

	static bool TryResolveProjected(const FGridResolvedItem& Item, float& OutMassKg)
	{
		OutMassKg = 0.0f;
		if (!Item.IsValid() || !Item.bUseItemWeightAsWorldPhysicsMass ||
			!GridItemWeight::IsValidUnitWeight(Item.WeightKg) || Item.WeightKg <= KINDA_SMALL_NUMBER)
		{
			return false;
		}
		OutMassKg = Item.WeightKg;
		return true;
	}

	static bool TryResolve(const UGridItemSubsystem* Registry,
		const FGridItemInstance& Instance, float& OutMassKg)
	{
		OutMassKg = 0.0f;
		if (Registry)
		{
			FGridResolvedItem Item;
			return TryResolve(Registry, Instance, Item) &&
				TryResolveProjected(Item, OutMassKg);
		}
		return false;
	}
};
