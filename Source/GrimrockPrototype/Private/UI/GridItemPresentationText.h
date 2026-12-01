#pragma once

#include "CoreMinimal.h"
#include "UI/UILocalizationText.h"

/** Shared absolute item presentation, independent of any UMG widget. */
namespace GridItemPresentationText
{
    inline FText FormatLevel(int32 Level)
    {
        if (Level < 1 || Level > 20)
        {
            return FText::GetEmpty();
        }
        FFormatNamedArguments Args;
        Args.Add(TEXT("Level"), FText::AsNumber(Level));
        return FText::Format(
            FUILocalizationText::Get(TEXT("Inventory.Tooltip.ItemLevelFormat")), Args);
    }
}
