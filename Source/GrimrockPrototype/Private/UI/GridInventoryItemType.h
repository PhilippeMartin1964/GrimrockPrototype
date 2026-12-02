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

    inline FText DisplayName(EGridItemType ItemType)
    {
    	switch (ItemType)
    	{
    		case EGridItemType::Torch: return NSLOCTEXT("GridInventoryTooltip", "ItemTypeTorch", "Source de lumière");
    		case EGridItemType::Weapon: return NSLOCTEXT("GridInventoryTooltip", "ItemTypeWeapon", "Arme");
    		case EGridItemType::Shield: return NSLOCTEXT("GridInventoryTooltip", "ItemTypeShield", "Bouclier");
    		case EGridItemType::Armor: return NSLOCTEXT("GridInventoryTooltip", "ItemTypeArmor", "Armure");
    		case EGridItemType::Jewelry: return NSLOCTEXT("GridInventoryTooltip", "ItemTypeJewelry", "Bijou");
    		case EGridItemType::Key: return NSLOCTEXT("GridInventoryTooltip", "ItemTypeKey", "Clé");
    		case EGridItemType::Gem: return NSLOCTEXT("GridInventoryTooltip", "ItemTypeGem", "Gemme");
    		case EGridItemType::Potion: return NSLOCTEXT("GridInventoryTooltip", "ItemTypePotion", "Potion");
    		case EGridItemType::Scroll: return NSLOCTEXT("GridInventoryTooltip", "ItemTypeScroll", "Parchemin");
    		case EGridItemType::Book: return NSLOCTEXT("GridInventoryTooltip", "ItemTypeBook", "Livre");
    		case EGridItemType::Food: return NSLOCTEXT("GridInventoryTooltip", "ItemTypeFood", "Nourriture");
    		case EGridItemType::Component: return NSLOCTEXT("GridInventoryTooltip", "ItemTypeComponent", "Composant");
    		case EGridItemType::Quest: return NSLOCTEXT("GridInventoryTooltip", "ItemTypeQuest", "Objet de quête");
    		case EGridItemType::None:
    		case EGridItemType::Misc:
    		default: return NSLOCTEXT("GridInventoryTooltip", "ItemTypeGeneric", "Objet");
    	}
    }

    /** Convenience entry point when the caller has no resolved item yet. */
    inline EGridItemType Resolve(const UGridItemSubsystem* Registry, const FGridItemInstance& Item)
    {
        FGridResolvedItem Resolved;
        return Registry && Registry->ResolvePhysicalItem(Item, Resolved)
            ? Classify(&Resolved) : EGridItemType::None;
    }
}
