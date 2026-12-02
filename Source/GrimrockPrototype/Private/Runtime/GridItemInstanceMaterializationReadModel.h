#pragma once

#include "GridItemWeight.h"

/**
 * ARM-CLEAN06.5G.94: validate physical identity against ItemSystem.
 * Physical instances do not carry cached name or mass.
 */
struct FGridItemInstanceMaterializationReadModel
{
    static bool TryApply(const UGridItemSubsystem* Registry, const FGridItemInstance& Instance,
        FGridResolvedItem* OutItem = nullptr)
    {
        if (OutItem) *OutItem = FGridResolvedItem();
        FGridResolvedItem Resolved;
        if (!Registry || Instance.ItemDefinitionId.IsNone() ||
            !Registry->ResolveItem(Instance.ItemDefinitionId, Instance.ItemLevel, Resolved) ||
            (!Resolved.bIsArmament && Instance.ItemLevel != 0) ||
            !GridItemWeight::IsValidUnitWeight(Resolved.WeightKg))
        {
            return false;
        }
        if (OutItem) *OutItem = MoveTemp(Resolved);
        return true;
    }
};
