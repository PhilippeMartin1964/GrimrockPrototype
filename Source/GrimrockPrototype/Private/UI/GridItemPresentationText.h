#pragma once

#include "CoreMinimal.h"
#include "Runtime/Items/GridItemLevel.h"
#include "UI/UILocalizationText.h"

/** Shared absolute item presentation, independent of any UMG widget. */
namespace GridItemPresentationText
{
    inline FText FormatLevel(int32 Level)
    {
        if (!GridItemLevel::IsArmament(Level))
        {
            return FText::GetEmpty();
        }
        FFormatNamedArguments Args;
        Args.Add(TEXT("Level"), FText::AsNumber(Level));
        return FText::Format(
            FUILocalizationText::Get(TEXT("Inventory.Tooltip.ItemLevelFormat")), Args);
    }
}
