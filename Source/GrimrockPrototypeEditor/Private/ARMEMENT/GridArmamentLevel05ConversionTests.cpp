#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Runtime/Items/GridItemSubsystem.h"
#include "GridArmamentLevel05Conversion.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridArmamentLevel05GrowthConversionTest,
    "Grimrock.RPG.ARMEMENT.LEVEL05.GrowthConversion",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridArmamentLevel05GrowthConversionTest::RunTest(const FString&)
{
    using namespace GridArmamentLevel05Conversion;
    const UGridItemSystemAsset* Root = GetDefault<UGridItemSubsystem>()->LoadConfiguredItemSystemForPreview();
    if (!TestNotNull(TEXT("Configured item system"), Root) ||
        !TestNotNull(TEXT("Canonical weapon catalogue"), Root->WeaponCatalogue.Get()))
    {
        return false;
    }
    int32 Checked = 0;
    int32 Passive = 0;
    int32 Exceptions = 0;
    for (const FGridWeaponArchetype& Source : Root->WeaponCatalogue->Archetypes)
    {
        FGridWeaponArchetype Target;
        if (!TestTrue(*FString::Printf(TEXT("%s conversion"), *Source.ArchetypeId.ToString()),
                TryConvertArchetype(Source, Target)))
        {
            continue;
        }
        TestEqual(TEXT("Identity unchanged"), Target.ArchetypeId, Source.ArchetypeId);
        TestEqual(TEXT("Action points unchanged"), Target.ActionPointCost, Source.ActionPointCost);
        TestEqual(TEXT("Range unchanged"), Target.RangeCells, Source.RangeCells);
        TestEqual(TEXT("Accuracy unchanged"), Target.AccuracyBonus, Source.AccuracyBonus);
        TestTrue(TEXT("Hand and kind unchanged"), Target.HandPolicy == Source.HandPolicy && Target.Kind == Source.Kind);
        TestTrue(TEXT("Action source slots unchanged"), Target.AttackSourceSlots == Source.AttackSourceSlots);
        const FGridWeaponIntegerGrowthRule* Rules[] = {&Target.DiceCountGrowth, &Target.DiceSidesGrowth,
            &Target.FlatBonusGrowth, &Target.PhysicalArmorGrowth, &Target.MagicalArmorGrowth};
        for (const FGridWeaponIntegerGrowthRule* Rule : Rules)
        {
            TestTrue(TEXT("Compact interval within target range"), Rule->StepEveryLevels >= 1 && Rule->StepEveryLevels < TargetLevelCount);
            Exceptions += Rule->Exceptions.Num();
            for (const FGridWeaponGrowthException& Exception : Rule->Exceptions)
            {
                TestTrue(TEXT("Exception within target range"), Exception.ItemLevel >= 2 && Exception.ItemLevel <= TargetLevelCount);
            }
        }
        for (int32 Level = 1; Level <= TargetLevelCount; ++Level)
        {
            FGridResolvedWeapon Expected, Actual;
            const FString Label = FString::Printf(TEXT("%s N%d"), *Source.ArchetypeId.ToString(), Level);
            if (!TestTrue(*(Label + TEXT(" source resolves")), Source.TryResolve(SourceLevels[Level - 1], Expected)) ||
                !TestTrue(*(Label + TEXT(" target resolves")), Target.TryResolve(Level, Actual)))
            {
                continue;
            }
            TestEqual(*(Label + TEXT(" dice count")), Actual.DamageDice.DiceCount, Expected.DamageDice.DiceCount);
            TestEqual(*(Label + TEXT(" dice sides")), Actual.DamageDice.DiceSides, Expected.DamageDice.DiceSides);
            TestEqual(*(Label + TEXT(" flat bonus")), Actual.DamageDice.FlatBonus, Expected.DamageDice.FlatBonus);
            TestEqual(*(Label + TEXT(" physical armor")), Actual.PhysicalArmor, Expected.PhysicalArmor);
            TestEqual(*(Label + TEXT(" magical armor")), Actual.MagicalArmor, Expected.MagicalArmor);
            TestEqual(*(Label + TEXT(" passive")), Actual.DamageDice.bEnabled, Expected.DamageDice.bEnabled);
            if (!Actual.DamageDice.bEnabled)
            {
                ++Passive;
            }
            ++Checked;
        }
    }
    TestEqual(TEXT("All target profiles"), Checked, 410);
    TestEqual(TEXT("All passive profiles"), Passive, 65);
    TestEqual(TEXT("Expected minimal absolute exceptions"), Exceptions, 385);

    const int32 Constant[TargetLevelCount] = {4, 4, 4, 4, 4};
    const int32 Linear[TargetLevelCount] = {0, 2, 4, 6, 8};
    const int32 Decreasing[TargetLevelCount] = {8, 6, 4, 2, 0};
    const int32 Plateau[TargetLevelCount] = {1, 1, 2, 2, 3};
    const int32 Irregular[TargetLevelCount] = {2, 7, 8, 15, 31};
    for (const auto* Values : {&Constant, &Linear, &Decreasing, &Plateau, &Irregular})
    {
        const auto Rule = FitGrowth(*Values);
        for (int32 Index = 0; Index < TargetLevelCount; ++Index)
        {
            TestEqual(TEXT("Exact fitted integer"), Rule.Resolve(Index + 1, (*Values)[0]), (*Values)[Index]);
        }
    }
    TestEqual(TEXT("Constant has no exceptions"), FitGrowth(Constant).Exceptions.Num(), 0);
    TestEqual(TEXT("Linear has no exceptions"), FitGrowth(Linear).Exceptions.Num(), 0);
    TestEqual(TEXT("Decreasing has no exceptions"), FitGrowth(Decreasing).Exceptions.Num(), 0);
    TestEqual(TEXT("Plateau has no exceptions"), FitGrowth(Plateau).Exceptions.Num(), 0);

    FGridWeaponArchetype Invalid, Unchanged;
    Unchanged.ArchetypeId = TEXT("ARM014");
    TestFalse(TEXT("Invalid source refused"), TryConvertArchetype(Invalid, Unchanged));
    TestEqual(TEXT("Failed conversion leaves output unchanged"), Unchanged.ArchetypeId, FName(TEXT("ARM014")));
    return !HasAnyErrors();
}
#endif
