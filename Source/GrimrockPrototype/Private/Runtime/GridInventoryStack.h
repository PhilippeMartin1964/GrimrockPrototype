#pragma once

#include "Runtime/Items/GridItemSubsystem.h"

namespace GridInventoryStack
{
    /** Zero means unresolved, one means non-stackable. No legacy fallback. */
    inline int32 Capacity(const FGridResolvedItem* Item)
    {
        return Item && Item->IsValid() ? FMath::Max(1, Item->MaxStack) : 0;
    }

    /** Capacity is a definition query, not a physical-instance validation.
     * Incoming quantities and GUIDs may still need normalization by the caller. */
    inline int32 ResolveCapacity(const UGridItemSubsystem* Registry, const FGridItemInstance& Item)
    {
        FGridResolvedItem Resolved;
        return Registry && Registry->ResolveItem(Item.ItemDefinitionId, Item.ItemLevel, Resolved)
            ? Capacity(&Resolved) : 0;
    }
}
