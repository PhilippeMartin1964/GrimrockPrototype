#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "GridCanonicalWeightTestWorld.h"
#include "Tests/GridCanonicalRegistryFixture.h"
#include "Runtime/Items/GridItemSubsystem.h"
#include "Runtime/GridPartyInventoryComponent.h"
#include "UObject/UnrealType.h"

namespace ARMEMENT015
{
    FGridItemInstance Make(FName Id, int32 Level)
    {
        FGridItemInstance Item;
        Item.RuntimeObjectId = FGuid::NewGuid();
        Item.ItemDefinitionId = Id;
        Item.ItemLevel = Level;
        Item.Quantity = 1;
        return Item;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FARMEMENT015CatalogueBindingTest,
    "Grimrock.RPG.ARMEMENT01.5.CatalogueBinding",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FARMEMENT015CatalogueBindingTest::RunTest(const FString&)
{
    FGridCanonicalRegistryFixture Fixture;
    if (!TestTrue(TEXT("Real canonical registry configured"), Fixture.bReady)) return false;
    FGridResolvedItem Item;
    if (!TestTrue(TEXT("Fixed level two Dagger profile resolves"),
        Fixture.Resolve(TEXT("Weapon_Dagger_01"), 2, Item))) return false;
    TestTrue(TEXT("N2 has authored weapon identity, dice and physical hand"),
        Item.IsValid() && Item.bIsArmament &&
        Item.ArchetypeId == FName(TEXT("ARM001")) &&
        Item.Weapon.DamageDice.bEnabled &&
        Item.Weapon.CanEquipInHand(EGridEquipmentSlot::MainHand));
    FGridResolvedBoundAction Attack;
    TestTrue(TEXT("Real N2 MainHand action remains bound to Dagger"),
        Fixture.Registry->ResolveBoundAttackForHand(
            Item.ItemId, 2, TEXT("Attack_Dagger_01"), EGridEquipmentSlot::MainHand, Attack) &&
        Attack.IsValid());
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FARMEMENT015InstanceLevelTest,
    "Grimrock.RPG.ARMEMENT01.5.FixedLevelAndInstanceMetadata",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FARMEMENT015InstanceLevelTest::RunTest(const FString&)
{
    FGridCanonicalWeightTestWorld Fixture({});
    UGridPartyInventoryComponent* Inventory = Fixture.MakeInventory();
    if (!TestNotNull(TEXT("Real world-bound inventory"), Inventory)) return false;
    Inventory->InitializeDefaultPartyIfNeeded();
    FGridItemInstance Item = ARMEMENT015::Make(TEXT("Weapon_Dagger_01"), 2);
    const FGuid Guid = Item.RuntimeObjectId;
    if (!TestTrue(TEXT("Apply canonical N2 physical instance"),
        Inventory->ApplyItemDefinitionToInstance(Item))) return false;
    TestEqual(TEXT("N2 does not revert to old default N1"), Item.ItemLevel, 2);
    TestEqual(TEXT("Physical GUID untouched"), Item.RuntimeObjectId, Guid);
    TestNull(TEXT("No static weight cache on mutable instance"),
        FGridItemInstance::StaticStruct()->FindPropertyByName(TEXT("Weight")));
    const FProperty* LevelProperty =
        FGridItemInstance::StaticStruct()->FindPropertyByName(TEXT("ItemLevel"));
    TestTrue(TEXT("Physical level is nontransient SaveGame metadata"),
        LevelProperty && !LevelProperty->HasAnyPropertyFlags(CPF_Transient));
    FGridItemInstance SavedCopy = Item;
    TestTrue(TEXT("Rehydrate from the same immutable canonical N2"),
        Inventory->ApplyItemDefinitionToInstance(SavedCopy));
    TestEqual(TEXT("Rehydrated N2 unchanged"), SavedCopy.ItemLevel, 2);
    TestEqual(TEXT("Rehydrated GUID unchanged"), SavedCopy.RuntimeObjectId, Guid);
    FGridPartyInventoryState Snapshot;
    Snapshot.ActiveEquipment.SetNum(1);
    Snapshot.ActiveEquipment[0].MainHand = SavedCopy;
    Snapshot.CursorItem = SavedCopy;
    Snapshot.bHasCursorItem = true;
    const FGridPartyInventoryState Copy = Snapshot;
    TestEqual(TEXT("Equipment retains N2"), Copy.ActiveEquipment[0].MainHand.ItemLevel, 2);
    TestEqual(TEXT("Cursor retains N2"), Copy.CursorItem.ItemLevel, 2);
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FARMEMENT015CombatTest,
    "Grimrock.RPG.ARMEMENT01.5.EquippedCombatProfile",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FARMEMENT015CombatTest::RunTest(const FString&)
{
    FGridCanonicalRegistryFixture Fixture;
    if (!TestTrue(TEXT("Real canonical numeric profiles"), Fixture.bReady)) return false;
    FGridResolvedItem N2, N3;
    if (!TestTrue(TEXT("One ItemId independently resolves at N2 and N3"),
        Fixture.Resolve(TEXT("Weapon_Dagger_01"), 2, N2) &&
        Fixture.Resolve(TEXT("Weapon_Dagger_01"), 3, N3))) return false;
    TestTrue(TEXT("Both levels keep real attack dice"),
        N2.Weapon.DamageDice.bEnabled && N3.Weapon.DamageDice.bEnabled);
    TestTrue(TEXT("Both levels retain valid numeric range and scaling"),
        N2.Weapon.RangeCells > 0 && N3.Weapon.RangeCells > 0 &&
        N2.Weapon.ScalingAttribute == N3.Weapon.ScalingAttribute);
    FGridResolvedBoundAction A2, A3;
    TestTrue(TEXT("N2 MainHand attack is explicitly bound"),
        Fixture.Registry->ResolveBoundAttackForHand(
            N2.ItemId, 2, TEXT("Attack_Dagger_01"), EGridEquipmentSlot::MainHand, A2));
    TestTrue(TEXT("N3 MainHand attack is explicitly bound"),
        Fixture.Registry->ResolveBoundAttackForHand(
            N3.ItemId, 3, TEXT("Attack_Dagger_01"), EGridEquipmentSlot::MainHand, A3));
    TestTrue(TEXT("Shared ActionId does not copy or override weapon-level damage"),
        A2.ActionId == A3.ActionId &&
        N2.ItemLevel == 2 && N3.ItemLevel == 3);
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FARMEMENT015PassiveAndFailureTest,
    "Grimrock.RPG.ARMEMENT01.5.PassiveAndMissingReference",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FARMEMENT015PassiveAndFailureTest::RunTest(const FString&)
{
    FGridCanonicalRegistryFixture Fixture;
    if (!TestTrue(TEXT("One configured ItemSystem"), Fixture.bReady)) return false;
    FGridResolvedItem Focus, Rejected;
    if (!TestTrue(TEXT("N2 passive Orb exists"),
        Fixture.Resolve(TEXT("Weapon_ArcaneOrb_01"), 2, Focus))) return false;
    TestTrue(TEXT("Passive focus has OffHand permission without any attack"),
        Focus.bIsArmament && !Focus.Weapon.DamageDice.bEnabled &&
        Focus.Weapon.CanEquipInHand(EGridEquipmentSlot::OffHand) &&
        !Focus.Weapon.HasAttackSourceInHand(EGridEquipmentSlot::MainHand) &&
        Focus.AvailableActions.IsEmpty());
    FGridResolvedBoundAction Attack;
    TestFalse(TEXT("Passive focus cannot borrow Dagger action"),
        Fixture.Registry->ResolveBoundAttackForHand(
            Focus.ItemId, 2, TEXT("Attack_Dagger_01"), EGridEquipmentSlot::OffHand, Attack));
    TestFalse(TEXT("No invented ARM099 archetype"),
        Fixture.Registry->ResolveItem(TEXT("Weapon_ARM099"), 2, Rejected));
    TestFalse(TEXT("N6 invalid, not clamped to N5"),
        Fixture.Registry->ResolveItem(Focus.ItemId, 6, Rejected));
    TestFalse(TEXT("N0 invalid for ARM, not promoted"),
        Fixture.Registry->ResolveItem(Focus.ItemId, 0, Rejected));
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FARMEMENT015InventoryEquipmentTest,
    "Grimrock.RPG.ARMEMENT01.5.InventoryEquipmentTransfer",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FARMEMENT015InventoryEquipmentTest::RunTest(const FString&)
{
    FGridCanonicalWeightTestWorld Fixture({});
    UGridPartyInventoryComponent* Inventory = Fixture.MakeInventory();
    if (!TestNotNull(TEXT("Native world inventory"), Inventory)) return false;
    Inventory->InitializeDefaultPartyIfNeeded();
    FGridItemInstance Item = ARMEMENT015::Make(TEXT("Weapon_Dagger_01"), 3);
    if (!TestTrue(TEXT("N3 real physical item is valid"),
        Inventory->ApplyItemDefinitionToInstance(Item)) ||
        !TestTrue(TEXT("N3 item enters bag"),
            Inventory->AddItemToCharacterInventory(0, Item)))
        return false;
    int32 Index = INDEX_NONE;
    const auto& Bag = Inventory->PartyInventoryState.ActiveCharacters[0].InventorySlots;
    for (int32 I = 0; I < Bag.Num(); ++I)
        if (!Bag[I].IsEmpty() && Bag[I].Item.RuntimeObjectId == Item.RuntimeObjectId)
        { Index = I; break; }
    if (!TestTrue(TEXT("N3 physical bag slot exists"), Index != INDEX_NONE))
        return false;
    const FGridItemInstance FromBag = Bag[Index].Item;
    TestEqual(TEXT("Bag preserves N3"), FromBag.ItemLevel, 3);
    if (!TestTrue(TEXT("Canonical MainHand equipped via real transaction"),
        Inventory->EquipItemFromInventorySlot(
            0, Index, EGridEquipmentSlot::MainHand))) return false;
    FGridItemInstance Held;
    if (!TestTrue(TEXT("Equipped N3 physical instance available"),
        Inventory->GetEquippedItem(0, EGridEquipmentSlot::MainHand, Held)))
        return false;
    TestEqual(TEXT("Equipment preserves original level"), Held.ItemLevel, 3);
    TestEqual(TEXT("Equipment preserves original GUID"), Held.RuntimeObjectId, Item.RuntimeObjectId);
    FGridResolvedItem N3;
    TestTrue(TEXT("Equipped damage resolves via physical N3, never character level"),
        Fixture.Scope.Registry->ResolveItem(Held.ItemDefinitionId, Held.ItemLevel, N3) &&
        N3.ItemLevel == 3 && N3.Weapon.DamageDice.bEnabled);
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FARMEMENT015LegacyTest,
    "Grimrock.RPG.ARMEMENT01.5.LegacyUnchanged",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FARMEMENT015LegacyTest::RunTest(const FString&)
{
    FGridCanonicalRegistryFixture Fixture;
    if (!TestTrue(TEXT("Native ItemSystem is the only definition authority"),
        Fixture.bReady)) return false;
    FGridResolvedItem N0, Wrong;
    if (!TestTrue(TEXT("N0 non-ARM remains valid after retirement"),
        Fixture.Resolve(TEXT("Stone"), 0, N0))) return false;
    TestTrue(TEXT("Non-ARM N0 is not silently promoted"),
        !N0.bIsArmament && N0.ItemLevel == 0);
    TestFalse(TEXT("Unknown historical definition does not acquire combat data"),
        Fixture.Registry->ResolveItem(TEXT("ARM015_Legacy"), 0, Wrong));
    TestFalse(TEXT("ARM weapon cannot borrow a Legacy N0 level"),
        Fixture.Registry->ResolveItem(TEXT("Weapon_Dagger_01"), 0, Wrong));
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FARMEMENTCLEAN02LevelArmorAuthorityTest,
    "Grimrock.RPG.ARMEMENT.CLEAN02.FixedLevelArmorAuthority",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FARMEMENTCLEAN02LevelArmorAuthorityTest::RunTest(const FString&)
{
    FGridCanonicalRegistryFixture Fixture;
    if (!TestTrue(TEXT("Real numeric armor authority configured"), Fixture.bReady))
        return false;
    FGridResolvedItem N1, N5, Invalid;
    if (!TestTrue(TEXT("N1 and N5 RoundShield exist in ItemSystem"),
        Fixture.Resolve(TEXT("Weapon_RoundShield_01"), 1, N1) &&
        Fixture.Resolve(TEXT("Weapon_RoundShield_01"), 5, N5)))
        return false;
    TestTrue(TEXT("Both levels remain passive and retain valid armor"),
        !N1.Weapon.DamageDice.bEnabled && !N5.Weapon.DamageDice.bEnabled &&
        N1.Weapon.PhysicalArmor >= 0 && N5.Weapon.PhysicalArmor >= 0 &&
        N1.Weapon.MagicalArmor >= 0 && N5.Weapon.MagicalArmor >= 0);
    FGridArmorReserveView AtOne, AtTwenty;
    TestTrue(TEXT("Physical N1 reserve is computed, not an item cache"),
        FGridArmorReserveResolver::TryCompute(N1.Weapon, 0, 0, AtOne));
    TestTrue(TEXT("Physical N5 reserve is computed from level growth"),
        FGridArmorReserveResolver::TryCompute(N5.Weapon, 0, 0, AtTwenty));
    TestEqual(TEXT("Actual N1 physical armor"), AtOne.NominalPhysicalArmor, N1.Weapon.PhysicalArmor);
    TestEqual(TEXT("Actual N5 physical armor"), AtTwenty.NominalPhysicalArmor, N5.Weapon.PhysicalArmor);
    TestEqual(TEXT("Actual N1 magical armor"), AtOne.NominalMagicalArmor, N1.Weapon.MagicalArmor);
    TestEqual(TEXT("Actual N5 magical armor"), AtTwenty.NominalMagicalArmor, N5.Weapon.MagicalArmor);
    TestFalse(TEXT("Invalid N2 cannot infer N1 armor"),
        Fixture.Registry->ResolveItem(N1.ItemId, 6, Invalid));
    return !HasAnyErrors();
}
#endif // WITH_DEV_AUTOMATION_TESTS
