#pragma once

#include "GridItemWeight.h"

namespace GridInventoryItemPresentation
{
	/** Metadata is display-only. Never recover static fields from an invalid
	 * physical instance or an unresolved definition, including invalid mass. */
	inline const FGridResolvedItem* MetadataSource(const FGridItemInstance& Instance,
		const FGridResolvedItem* Item)
	{
		float UnitWeight = 0.0f;
		return GridItemWeight::TryProjectUnitWeight(Instance, Item, UnitWeight) ? Item : nullptr;
	}

	inline FText GetDisplayName(const FGridItemInstance& Instance, const FGridResolvedItem* Item)
	{
		if (!Instance.IsValid())
		{
			return FText::GetEmpty();
		}
		const FGridResolvedItem* Source = MetadataSource(Instance, Item);
		return Source && !Source->DisplayName.IsEmpty()
			? Source->DisplayName : FText::FromName(Instance.ItemDefinitionId);
	}

	/** Populate the actual sort entry once, without an intermediate DTO. */
	inline void GetSortKeys(const FGridItemInstance& Instance, const FGridResolvedItem* Item,
		FString& OutName, float& OutTotalWeight)
	{
		OutName.Reset();
		OutTotalWeight = 0.0f;
		if (!Instance.IsValid()) return;
		OutName = GetDisplayName(Instance, Item).ToString();
		if (OutName.IsEmpty()) OutName = Instance.ItemDefinitionId.ToString();
		OutTotalWeight = GridItemWeight::GetProjectedTotalWeight(Instance, Item);
	}

	/** Convenience for readers without a resolved snapshot. The returned
	 * value is canonical, never a second metadata projection. On failure it
	 * is invalid, with no name, description or mass borrowed from old data. */
	inline FGridResolvedItem Resolve(const UGridItemSubsystem* Registry, const FGridItemInstance& Instance)
	{
		FGridResolvedItem Item;
		if (Registry && Registry->ResolvePhysicalItem(Instance, Item) && MetadataSource(Instance, &Item))
		{
			return Item;
		}
		return FGridResolvedItem();
	}
}
