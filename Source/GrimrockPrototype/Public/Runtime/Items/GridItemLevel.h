#pragma once

#include "CoreMinimal.h"

/** Physical item levels only. Character progression and dice are independent. */
namespace GridItemLevel
{
    inline constexpr int32 MaxArmament = 20;

    // Numeric range only; the canonical registry must still validate identity/kind.
    constexpr bool IsArmament(int32 Level) { return Level >= 1 && Level <= MaxArmament; }
    constexpr bool IsPhysical(int32 Level) { return Level >= 0 && Level <= MaxArmament; }

    // Caller supplies an already validated armament level.
    constexpr float Progress(int32 Level)
    {
        return static_cast<float>(Level - 1) / static_cast<float>(MaxArmament - 1);
    }
}
