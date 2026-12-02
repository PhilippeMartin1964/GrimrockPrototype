#pragma once

#include "../Runtime/GridInventoryItemPresentation.h"

/** Single item-level projection for sorting, independent of slot display order. */
struct FGridInventorySortReadView
{
	FString DisplayName;
	float TotalWeight = 0.0f;
};

struct FGridInventorySortReadModel
{
	static FGridInventorySortReadView Resolve(
		const UGridItemSubsystem* Registry,
		const FGridItemInstance& Instance)
	{
		const FGridResolvedItem Item = GridInventoryItemPresentation::Resolve(Registry, Instance);
		return Project(Instance, &Item);
	}

	static FGridInventorySortReadView Project(const FGridItemInstance& Instance,
		const FGridResolvedItem* Item)
	{
		FGridInventorySortReadView Result;
		if (!Instance.IsValid()) return Result;
		const FGridResolvedItem* Source = GridInventoryItemPresentation::MetadataSource(Instance, Item);
		Result.DisplayName = GridInventoryItemPresentation::GetDisplayName(Instance, Source).ToString();
		if (Result.DisplayName.IsEmpty()) Result.DisplayName = Instance.ItemDefinitionId.ToString();
		Result.TotalWeight = (Source ? Source->WeightKg : 0.0f) *
			static_cast<float>(FMath::Max(1, Instance.Quantity));
		return Result;
	}
};
