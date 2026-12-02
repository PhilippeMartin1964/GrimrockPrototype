#pragma once

#include "Runtime/Items/GridItemSubsystem.h"

namespace GridItemWeight
{
	inline bool IsValidUnitWeight(float WeightKg)
	{
		return FMath::IsFinite(WeightKg) && WeightKg >= 0.0f;
	}

	/** Read the canonical unit weight of the same physical instance. */
	inline bool TryProjectUnitWeight(const FGridItemInstance& Instance,
		const FGridResolvedItem* Item, float& OutUnitWeight)
	{
		OutUnitWeight = 0.0f;
		if (!Instance.IsValid() || !Item || !Item->IsValid() ||
			Item->ItemId != Instance.ItemDefinitionId || Item->ItemLevel != Instance.ItemLevel ||
			!IsValidUnitWeight(Item->WeightKg))
		{
			return false;
		}
		OutUnitWeight = Item->WeightKg;
		return true;
	}

	inline float GetProjectedTotalWeight(const FGridItemInstance& Instance, const FGridResolvedItem* Item)
	{
		float UnitWeight = 0.0f;
		return TryProjectUnitWeight(Instance, Item, UnitWeight)
			? UnitWeight * FMath::Max(1, Instance.Quantity) : 0.0f;
	}

	inline bool TryResolveUnitWeight(const UGridItemSubsystem* Registry,
		const FGridItemInstance& Instance, float& OutUnitWeight)
	{
		OutUnitWeight = 0.0f;
		FGridResolvedItem Item;
		return Registry && Registry->ResolvePhysicalItem(Instance, Item) &&
			TryProjectUnitWeight(Instance, &Item, OutUnitWeight);
	}

	inline float GetTotalWeight(const UGridItemSubsystem* Registry, const FGridItemInstance& Instance)
	{
		FGridResolvedItem Item;
		return Registry && Registry->ResolvePhysicalItem(Instance, Item)
			? GetProjectedTotalWeight(Instance, &Item) : 0.0f;
	}
}
