#pragma once

#include "Runtime/Items/GridItemSubsystem.h"

namespace GridInventoryItemPresentation
{
	/** Metadata is display-only. Never recover static fields from an invalid
	 * physical instance or an unresolved definition, including invalid mass. */
	inline const FGridResolvedItem* MetadataSource(const FGridItemInstance& Instance,
		const FGridResolvedItem* Item)
	{
		return Instance.IsValid() && Item && Item->IsValid() &&
			FMath::IsFinite(Item->WeightKg) && Item->WeightKg >= 0.0f ? Item : nullptr;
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
