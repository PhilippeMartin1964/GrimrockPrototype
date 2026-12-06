#pragma once

#include "Runtime/Items/GridItemCatalogues.h"

// One-shot conversion of the still-active N1-20 authoring format.
// Never call from runtime resolution or on already converted data.
namespace GridArmamentLevel05Conversion
{
    inline constexpr int32 SourceLevels[] = {1, 6, 10, 15, 20};
    inline constexpr int32 TargetLevelCount = UE_ARRAY_COUNT(SourceLevels);

    // Explicit migration from the historical authoring format only.
    // Zero is reserved for non-armaments (or disabled optional thresholds).
    // Failed conversions leave the destination unchanged.
    inline bool TryMapSourceLevel(bool bArmament, int32 OldLevel, int32& OutLevel)
    {
        if (!bArmament)
        {
            if (OldLevel != 0)
            {
                return false;
            }
            OutLevel = 0;
            return true;
        }
        if (OldLevel < 1 || OldLevel > 20)
        {
            return false;
        }
        OutLevel = 1 + (OldLevel - 1) / 4;
        return true;
    }

    // Preserve exact integer values, choosing the existing rule representation
    // with the fewest absolute exceptions. Ties retain the first candidate.
    inline FGridWeaponIntegerGrowthRule FitGrowth(const int32 (&Values)[TargetLevelCount])
    {
        FGridWeaponIntegerGrowthRule Best;
        auto Consider = [&](int32 Every, int32 Step)
        {
            FGridWeaponIntegerGrowthRule Candidate;
            Candidate.StepEveryLevels = Every;
            Candidate.StepAmount = Step;
            for (int32 Index = 1; Index < TargetLevelCount; ++Index)
            {
                if (Candidate.Resolve(Index + 1, Values[0]) != Values[Index])
                {
                    FGridWeaponGrowthException& Exception = Candidate.Exceptions.AddDefaulted_GetRef();
                    Exception.ItemLevel = Index + 1;
                    Exception.Value = Values[Index];
                }
            }
            if (Candidate.Exceptions.Num() < Best.Exceptions.Num())
            {
                Best = MoveTemp(Candidate);
            }
        };

        // A constant base with absolute exceptions is always representable.
        for (int32 Index = 1; Index < TargetLevelCount; ++Index)
        {
            if (Values[Index] != Values[0])
            {
                FGridWeaponGrowthException& Exception = Best.Exceptions.AddDefaulted_GetRef();
                Exception.ItemLevel = Index + 1;
                Exception.Value = Values[Index];
            }
        }

        for (int32 Every = 1; Every < TargetLevelCount; ++Every)
        {
            for (int32 Index = 1; Index < TargetLevelCount; ++Index)
            {
                const int32 Steps = Index / Every;
                const int64 Delta = static_cast<int64>(Values[Index]) - Values[0];
                if (Steps == 0 || Delta % Steps != 0)
                {
                    continue;
                }
                const int64 Step = Delta / Steps;
                if (Step >= MIN_int32 && Step <= MAX_int32)
                {
                    Consider(Every, static_cast<int32>(Step));
                }
            }
        }
        return Best;
    }

    // Read the old catalogue only. All non-growth fields and N1 values are copied.
    // Output is assigned only if every old anchor resolves and every new one agrees.
    inline bool TryConvertArchetype(const FGridWeaponArchetype& Source, FGridWeaponArchetype& Out)
    {
        FGridResolvedWeapon Anchors[TargetLevelCount];
        int32 Count[TargetLevelCount], Sides[TargetLevelCount], Bonus[TargetLevelCount];
        int32 Physical[TargetLevelCount], Magical[TargetLevelCount];
        for (int32 Index = 0; Index < TargetLevelCount; ++Index)
        {
            FGridResolvedWeapon& Anchor = Anchors[Index];
            if (!Source.TryResolve(SourceLevels[Index], Anchor))
            {
                return false;
            }
            Count[Index] = Anchor.DamageDice.DiceCount;
            Sides[Index] = Anchor.DamageDice.DiceSides;
            Bonus[Index] = Anchor.DamageDice.FlatBonus;
            Physical[Index] = Anchor.PhysicalArmor;
            Magical[Index] = Anchor.MagicalArmor;
        }
        FGridWeaponArchetype Candidate = Source;
        Candidate.DiceCountGrowth = FitGrowth(Count);
        Candidate.DiceSidesGrowth = FitGrowth(Sides);
        Candidate.FlatBonusGrowth = FitGrowth(Bonus);
        Candidate.PhysicalArmorGrowth = FitGrowth(Physical);
        Candidate.MagicalArmorGrowth = FitGrowth(Magical);
        for (int32 Index = 0; Index < TargetLevelCount; ++Index)
        {
            FGridResolvedWeapon Actual;
            if (!Candidate.TryResolve(Index + 1, Actual) ||
                Actual.DamageDice.bEnabled != Anchors[Index].DamageDice.bEnabled ||
                Actual.DamageDice.DiceCount != Count[Index] ||
                Actual.DamageDice.DiceSides != Sides[Index] ||
                Actual.DamageDice.FlatBonus != Bonus[Index] ||
                Actual.PhysicalArmor != Physical[Index] || Actual.MagicalArmor != Magical[Index])
            {
                return false;
            }
        }
        Out = MoveTemp(Candidate);
        return true;
    }
}
