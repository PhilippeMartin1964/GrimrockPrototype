#pragma once

#include "Runtime/GridItemCategory.h"
#include "Runtime/Items/GridItemSubsystem.h"
#include "Runtime/Items/GridInventoryCategoryTags.h"

namespace GridInventoryItemType
{
    /** Presentation only. None denotes a failed or ambiguous classification;
     * Misc denotes a valid item with no more specific category. */
    inline EGridItemType Classify(const FGridResolvedItem* Item)
    {
        if (!Item || !Item->IsValid())
        {
            return EGridItemType::None;
        }
        if (Item->bIsArmament)
        {
            return Item->Weapon.Kind == EGridArmamentKind::Shield
                ? EGridItemType::Shield : EGridItemType::Weapon;
        }

        // Category tags do not authorize combat, equipment or consumption.
        using namespace GridInventoryCategoryTags;
        if (Count(Item->Tags) > 1)
        {
            return EGridItemType::None;
        }
        return Item->Tags.Contains(Weapon()) ? EGridItemType::Weapon :
            Item->Tags.Contains(Food()) ? EGridItemType::Food :
            Item->Tags.Contains(Component()) ? EGridItemType::Component :
            Item->Tags.Contains(Potion()) ? EGridItemType::Potion :
            Item->Tags.Contains(Torch()) ? EGridItemType::Torch :
            Item->Tags.Contains(Book()) ? EGridItemType::Book :
            Item->Tags.Contains(Jewelry()) ? EGridItemType::Jewelry : EGridItemType::Misc;
    }

    /** Convenience entry point when the caller has no resolved item yet. */
    inline EGridItemType Resolve(const UGridItemSubsystem* Registry, const FGridItemInstance& Item)
    {
        FGridResolvedItem Resolved;
        return Registry && Registry->ResolvePhysicalItem(Item, Resolved)
            ? Classify(&Resolved) : EGridItemType::None;
    }
}
