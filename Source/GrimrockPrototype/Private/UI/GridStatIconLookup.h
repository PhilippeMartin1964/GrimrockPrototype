#pragma once

#include "CoreMinimal.h"
#include "Engine/Texture2D.h"

/** Shared presentation-only icon lookup. Each Designer owns its icon map. */
namespace GridStatIconLookup
{
    inline FName GetFallbackIconStatId(FName StatId)
    {
        // The global preview reports effective remaining armor rather than the
        // historical nominal Armor stat. Both use the same physical-armor icon.
        if (StatId == TEXT("CurrentPhysicalArmor") ||
            StatId == TEXT("WeaponPhysicalArmor") ||
            StatId == TEXT("WeaponPhysicalArmorRemaining"))
        {
            return TEXT("Armor");
        }
        return NAME_None;
    }

    inline UTexture2D* Find(const TMap<FName, TObjectPtr<UTexture2D>>& Icons, FName StatId)
    {
        const TObjectPtr<UTexture2D>* Texture = Icons.Find(StatId);
        if (!Texture || !IsValid(Texture->Get()))
        {
            const FName FallbackId = GetFallbackIconStatId(StatId);
            if (!FallbackId.IsNone())
            {
                Texture = Icons.Find(FallbackId);
            }
        }
        return Texture && IsValid(Texture->Get()) ? Texture->Get() : nullptr;
    }
}
