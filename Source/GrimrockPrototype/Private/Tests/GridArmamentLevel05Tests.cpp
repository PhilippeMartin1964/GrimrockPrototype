#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Tests/GridCanonicalRegistryFixture.h"
#include "GridArmamentLevel05Oracle.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridArmamentLevel05AnchorPreflight,
    "Grimrock.RPG.ARMEMENT.LEVEL05.AnchorPreflight",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridArmamentLevel05AnchorPreflight::RunTest(const FString&)
{
    const UGridItemSystemAsset* Root = GetDefault<UGridItemSubsystem>()->LoadConfiguredItemSystemForPreview();
    if (!TestNotNull(TEXT("Configured item system"), Root) ||
        !TestNotNull(TEXT("Canonical weapon catalogue"), Root->WeaponCatalogue.Get()))
    {
        return false;
    }
    const UGridWeaponCatalogueAsset* Catalogue = Root->WeaponCatalogue.Get();
    TestEqual(TEXT("Canonical archetype count"), Catalogue->Archetypes.Num(), 82);
    int32 Checked = 0;
    int32 Passive = 0;
    for (int32 Index = 0; Index < 82; ++Index)
    {
        const FName Id(*FString::Printf(TEXT("ARM%03d"), Index + 1));
        const FGridWeaponArchetype* Archetype = Catalogue->Find(Id);
        if (!TestNotNull(*Id.ToString(), Archetype))
        {
            continue;
        }
        for (int32 Tier = 0; Tier < 5; ++Tier)
        {
            const int32 OldLevel = GridLevel05Oracle::SourceLevels[Tier];
            const FString Label = FString::Printf(TEXT("%s old N%d -> new N%d"), *Id.ToString(), OldLevel, Tier + 1);
            FGridResolvedWeapon Actual;
            if (!TestTrue(*(Label + TEXT(" resolves")), Archetype->TryResolve(OldLevel, Actual)))
            {
                continue;
            }
            const auto& Expected = GridLevel05Oracle::Profiles[Index][Tier];
            TestEqual(*(Label + TEXT(" attack enabled")), Actual.DamageDice.bEnabled, Expected.DiceCount > 0);
            TestEqual(*(Label + TEXT(" dice count")), Actual.DamageDice.DiceCount, Expected.DiceCount);
            TestEqual(*(Label + TEXT(" dice sides")), Actual.DamageDice.DiceSides, Expected.DiceSides);
            TestEqual(*(Label + TEXT(" flat bonus")), Actual.DamageDice.FlatBonus, Expected.FlatBonus);
            TestEqual(*(Label + TEXT(" physical armor")), Actual.PhysicalArmor, Expected.PhysicalArmor);
            TestEqual(*(Label + TEXT(" magical armor")), Actual.MagicalArmor, Expected.MagicalArmor);
            if (!Actual.DamageDice.bEnabled)
            {
                ++Passive;
            }
            ++Checked;
        }
    }
    TestEqual(TEXT("All selected source profiles checked"), Checked, 410);
    TestEqual(TEXT("Passive profiles"), Passive, 65);
    return !HasAnyErrors();
}
#endif
