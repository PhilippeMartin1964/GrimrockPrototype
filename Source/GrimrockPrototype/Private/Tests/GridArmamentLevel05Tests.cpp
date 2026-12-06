#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Runtime/Items/GridItemLevel.h"
#include "Tests/GridCanonicalRegistryFixture.h"
#include "GridArmamentLevel05Oracle.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridArmamentLevel05CatalogueProfiles, "Grimrock.RPG.ARMEMENT.LEVEL05.CatalogueProfiles",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridArmamentLevel05CatalogueProfiles::RunTest(const FString&)
{
	const UGridItemSystemAsset* Root = GetDefault<UGridItemSubsystem>()->LoadConfiguredItemSystemForPreview();
	if (!TestNotNull(TEXT("Configured item system"), Root) || !TestNotNull(TEXT("Canonical weapon catalogue"), Root->WeaponCatalogue.Get()))
	{
		return false;
	}
	const UGridWeaponCatalogueAsset* Catalogue = Root->WeaponCatalogue.Get();
	TestEqual(TEXT("Canonical archetype count"), Catalogue->Archetypes.Num(), 82);
	static_assert(UE_ARRAY_COUNT(GridLevel05Oracle::Profiles[0]) == GridItemLevel::MaxArmament);
	int32 Checked = 0;
	int32 Passive = 0;
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(GridLevel05Oracle::Profiles); ++Index)
	{
		const FName Id(*FString::Printf(TEXT("ARM%03d"), Index + 1));
		const FGridWeaponArchetype* Archetype = Catalogue->Find(Id);
		if (!TestNotNull(*Id.ToString(), Archetype))
		{
			continue;
		}
		FGridResolvedWeapon Rejected;
		TestFalse(*(Id.ToString() + TEXT(" rejects N0")), Archetype->TryResolve(0, Rejected));
		TestFalse(*(Id.ToString() + TEXT(" rejects N6")), Archetype->TryResolve(6, Rejected));
		for (int32 Level = 1; Level <= GridItemLevel::MaxArmament; ++Level)
		{
			const FString Label = FString::Printf(TEXT("%s N%d"), *Id.ToString(), Level);
			FGridResolvedWeapon Actual;
			if (!TestTrue(*(Label + TEXT(" resolves")), Archetype->TryResolve(Level, Actual)))
			{
				continue;
			}
			const auto& Expected = GridLevel05Oracle::Profiles[Index][Level - 1];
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
	TestEqual(TEXT("All N1-N5 profiles checked"), Checked, 410);
	TestEqual(TEXT("Passive profiles"), Passive, 65);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FGridArmamentLevel05RangePolicyTest, "Grimrock.RPG.ARMEMENT.LEVEL05.RangePolicy", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridArmamentLevel05RangePolicyTest::RunTest(const FString&)
{
	using namespace GridItemLevel;
	TestEqual(TEXT("Armament has five physical levels"), MaxArmament, 5);
	TestFalse(TEXT("Negative physical level"), IsPhysical(-1));
	TestTrue(TEXT("N0 is a valid numeric physical level"), IsPhysical(0));
	TestFalse(TEXT("N0 is not an armament level"), IsArmament(0));
	for (int32 Level = 1; Level <= MaxArmament; ++Level)
	{
		TestTrue(TEXT("Valid physical armament range"), IsArmament(Level) && IsPhysical(Level));
		TestEqual(TEXT("Progress matches current normalization"), Progress(Level), static_cast<float>(Level - 1) / 4.f);
	}
	TestFalse(TEXT("Above maximum is rejected"), IsPhysical(MaxArmament + 1));
	TestFalse(TEXT("Above maximum is not an armament"), IsArmament(MaxArmament + 1));
	TestEqual(TEXT("First level neutral"), Progress(1), 0.f);
	TestEqual(TEXT("Last level full"), Progress(MaxArmament), 1.f);
	return !HasAnyErrors();
}
#endif
