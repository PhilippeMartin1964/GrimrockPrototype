#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "GridArmamentLevel05SaveProjection.h"
#include "GridArmamentLevel05SaveExport.h"
#include "GridEditorInstanceSchemaProjection.h"
#include "Engine/GameInstance.h"
#include "UObject/StrongObjectPtr.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridArmamentLevel05SaveProjectionTest,
    "Grimrock.RPG.ARMEMENT.LEVEL05.SaveProjection",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridArmamentLevel05SaveProjectionTest::RunTest(const FString&)
{
    using namespace GridArmamentLevel05SaveProjection;
    TestEqual(TEXT("Higher maximum cannot refill depleted reserve"), ProjectSpent(4, 8, 4), 8);
    TestEqual(TEXT("Higher maximum preserves remaining points"), ProjectSpent(4, 8, 1), 5);
    TestEqual(TEXT("Lower maximum caps remaining reserve"), ProjectSpent(8, 3, 2), 0);
    TestEqual(TEXT("Lower maximum preserves depletion"), ProjectSpent(8, 3, 8), 3);
    TestEqual(TEXT("Unchanged maximum preserves spent history"), ProjectSpent(4, 4, 6), 6);
    TestEqual(TEXT("Zero source reserve cannot acquire free points"), ProjectSpent(0, 4, 0), 4);

    TStrongObjectPtr<UGameInstance> GI(NewObject<UGameInstance>(GetTransientPackage()));
    TStrongObjectPtr<UGridItemSubsystem> Registry(NewObject<UGridItemSubsystem>(GI.Get()));
    UGridItemSystemAsset* Root = GetDefault<UGridItemSubsystem>()->LoadConfiguredItemSystemForPreview();
    TArray<FString> Errors;
    if (!TestNotNull(TEXT("Source item system"), Root) ||
        !TestTrue(TEXT("Source registry"), Registry->RegisterItemSystem(Root, Errors))) return false;

    TStrongObjectPtr<UGrimrockPartySaveGame> Source(NewObject<UGrimrockPartySaveGame>(GetTransientPackage()));
    const FName Sword(TEXT("Weapon_StraightSword_01"));
    const FName Shield(TEXT("Weapon_RoundShield_01"));
    auto MakeInstance = [](FName Id, int32 Level)
    {
        FGridItemInstance Item;
        Item.RuntimeObjectId = FGuid::NewGuid();
        Item.ItemDefinitionId = Id;
        Item.ItemLevel = Level;
        return Item;
    };
    auto AddBag = [&](FGridCharacterInventoryState& Character, int32 Level)
    {
        auto& Slot = Character.InventorySlots.AddDefaulted_GetRef();
        Slot.bOccupied = true;
        Slot.Item = MakeInstance(Sword, Level);
        return Slot.Item.RuntimeObjectId;
    };
    auto& Party = Source->PartyInventoryState;
    auto& Active = Party.ActiveCharacters.AddDefaulted_GetRef();
    Active.CharacterId = FGuid::NewGuid();
    Active.Experience = 123;
    const FGuid BagId = AddBag(Active, 20);
    auto& Reserve = Party.CharacterPool.AddDefaulted_GetRef();
    Reserve.CharacterId = FGuid::NewGuid();
    const FGuid PoolId = AddBag(Reserve, 8);
    auto& Equipment = Party.ActiveEquipment.AddDefaulted_GetRef();
    Equipment.OffHand = MakeInstance(Shield, 17);
    FGridResolvedItem OldShield, NewShield;
    if (!TestTrue(TEXT("Native old shield"), Registry->ResolveItem(Shield, 17, OldShield)) ||
        !TestTrue(TEXT("Native anchor shield"), Registry->ResolveItem(Shield, 20, NewShield))) return false;
    Equipment.OffHand.AbsorbedEquipmentPhysicalArmor = OldShield.Weapon.PhysicalArmor;
    Equipment.OffHand.AbsorbedEquipmentMagicalArmor = OldShield.Weapon.MagicalArmor;
    Party.bHasCursorItem = true;
    Party.CursorItem = MakeInstance(Sword, 5);

    auto MakeWorld = [&](int32 Level)
    {
        FGridRuntimeItemState Item;
        Item.ObjectId = FGuid::NewGuid();
        Item.ItemDefinitionId = Sword;
        Item.ItemLevel = Level;
        Item.CellX = 1;
        Item.CellY = 2;
        return Item;
    };
    const FName LevelA(TEXT("Level05A")), LevelB(TEXT("Level05B"));
    auto& A = Source->DungeonRuntimeState.LevelStates.FindOrAdd(LevelA);
    A.LevelId = LevelA;
    auto World = MakeWorld(13);
    const FGuid WorldId = World.ObjectId;
    A.Items.Add(WorldId, World);
    const FGuid ReceptacleId = FGuid::NewGuid();
    auto& Receptacle = A.Receptacles.FindOrAdd(ReceptacleId);
    Receptacle.ObjectId = ReceptacleId;
    auto Contained = MakeWorld(9);
    Contained.bIsContainedInReceptacle = true;
    Contained.ReceptacleObjectId = ReceptacleId;
    Receptacle.ContainedItems.Add(Contained);
    auto& B = Source->DungeonRuntimeState.LevelStates.FindOrAdd(LevelB);
    B.LevelId = LevelB;
    auto Inbound = MakeWorld(16);
    const FGuid InboundId = Inbound.ObjectId;
    B.PendingInboundItems.FindOrAdd(InboundId).ItemState = Inbound;

    const auto Before = GridEditorInstanceSchemaProjection::Build(*Source.Get());
    FProjection Projected;
    FString Error;
    if (!TryProject(*Source.Get(), *Registry.Get(), Projected, Error))
    {
        AddError(Error);
        return false;
    }
    TestEqual(TEXT("Seven physical items"), Projected.Items, 7);
    TestEqual(TEXT("Seven level changes"), Projected.LevelChanges, 7);
    TestEqual(TEXT("Projected format marked v28"), Projected.Version, 28);
    TestEqual(TEXT("Historical source still v27"), Source->SaveVersion, 27);
    TestTrue(TEXT("Entire source durable projection unchanged"),
        Before == GridEditorInstanceSchemaProjection::Build(*Source.Get()));
    TestEqual(TEXT("Active bag level"), Projected.Party.ActiveCharacters[0].InventorySlots[0].Item.ItemLevel, 5);
    TestEqual(TEXT("Active bag GUID"), Projected.Party.ActiveCharacters[0].InventorySlots[0].Item.RuntimeObjectId, BagId);
    TestEqual(TEXT("Character XP unchanged"), Projected.Party.ActiveCharacters[0].Experience, 123);
    TestEqual(TEXT("Pool level"), Projected.Party.CharacterPool[0].InventorySlots[0].Item.ItemLevel, 2);
    TestEqual(TEXT("Pool GUID"), Projected.Party.CharacterPool[0].InventorySlots[0].Item.RuntimeObjectId, PoolId);
    const auto& TargetShield = Projected.Party.ActiveEquipment[0].OffHand;
    TestEqual(TEXT("Shield level"), TargetShield.ItemLevel, 5);
    TestEqual(TEXT("Shield physical armor remains depleted"), TargetShield.AbsorbedEquipmentPhysicalArmor, NewShield.Weapon.PhysicalArmor);
    TestEqual(TEXT("Shield magical armor remains depleted"), TargetShield.AbsorbedEquipmentMagicalArmor, NewShield.Weapon.MagicalArmor);
    TestEqual(TEXT("Cursor level"), Projected.Party.CursorItem.ItemLevel, 2);
    TestEqual(TEXT("World level"), Projected.Dungeon.LevelStates[LevelA].Items[WorldId].ItemLevel, 4);
    TestEqual(TEXT("Contained level"), Projected.Dungeon.LevelStates[LevelA].Receptacles[ReceptacleId].ContainedItems[0].ItemLevel, 3);
    TestEqual(TEXT("Pending level"), Projected.Dungeon.LevelStates[LevelB].PendingInboundItems[InboundId].ItemState.ItemLevel, 4);

    // Transport must keep all root and nested durable properties, but
    // must never serialize a converted snapshot through the v27 override.
    // The synthetic projection is not a complete playable v27 save.
    // Allocate a new object rather than invoking its save-time serializer
    // through DuplicateObject.
    TStrongObjectPtr<UGrimrockPartySaveGame> Handoff(NewObject<UGrimrockPartySaveGame>(GetTransientPackage()));
    Handoff->SaveVersion = Projected.Version;
    Handoff->PartyInventoryState = Projected.Party;
    Handoff->DungeonRuntimeState = Projected.Dungeon;
    Handoff->PartyCellX = 12;
    Handoff->GameplayElapsedSeconds = 247.5;
    TArray<uint8> Bytes;
    if (!TestTrue(TEXT("Neutral tagged property handoff encodes"),
        GridArmamentLevel05SaveHandoff::Encode(*Handoff.Get(), Bytes, Error)))
    {
        AddError(Error);
        return false;
    }
    TStrongObjectPtr<UGrimrockPartySaveGame> Reloaded(NewObject<UGrimrockPartySaveGame>(GetTransientPackage()));
    if (!TestTrue(TEXT("Neutral handoff decodes"),
        GridArmamentLevel05SaveHandoff::DecodeProperties(Bytes, *Reloaded.Get(), Error)))
    {
        AddError(Error);
        return false;
    }
    TestEqual(TEXT("Handoff target version"), Reloaded->SaveVersion, 28);
    TestTrue(TEXT("Every durable root property retains its projection"),
        GridEditorInstanceSchemaProjection::Build(*Handoff.Get()) == GridEditorInstanceSchemaProjection::Build(*Reloaded.Get()));
    TestTrue(TEXT("Original source remains untouched"), Before == GridEditorInstanceSchemaProjection::Build(*Source.Get()));
    TArray<uint8> Corrupt = Bytes;
    Corrupt.Last() ^= 1;
    TestFalse(TEXT("Corrupt handoff refused"), GridArmamentLevel05SaveHandoff::DecodeProperties(Corrupt, *Reloaded.Get(), Error));
    TestFalse(TEXT("v27 cannot be transported as target"), GridArmamentLevel05SaveHandoff::Encode(*Source.Get(), Corrupt, Error));
    TestTrue(TEXT("Failed transport leaves no output"), Corrupt.IsEmpty());

    // Also exercise actual UE v27 archive -> exporter -> target properties.
    TStrongObjectPtr<UGrimrockPartySaveGame> Minimal(NewObject<UGrimrockPartySaveGame>(GetTransientPackage()));
    Minimal->PartyCellX = 3;
    Minimal->GameplayElapsedSeconds = 17.5;
    TArray<uint8> SaveBytes, Transport;
    if (!TestTrue(TEXT("Empty-party v27 native serialization"), GridEditorAlchemySaveCopy::EncodeChecked(*Minimal.Get(), SaveBytes, Error)))
    {
        AddError(Error);
        return false;
    }
    const TArray<uint8> OriginalBytes = SaveBytes;
    int32 TransportItems = INDEX_NONE;
    if (!TestTrue(TEXT("Actual v27 bytes project to neutral handoff"),
        GridArmamentLevel05SaveExport::Convert(SaveBytes, *Registry.Get(), Transport, TransportItems, Error)))
    {
        AddError(Error);
        return false;
    }
    TestTrue(TEXT("Source bytes unchanged"), SaveBytes == OriginalBytes);
    TestEqual(TEXT("No items in minimal archive"), TransportItems, 0);
    TStrongObjectPtr<UGrimrockPartySaveGame> MinimalReloaded(NewObject<UGrimrockPartySaveGame>(GetTransientPackage()));
    if (!TestTrue(TEXT("Actual v27 transport reloads"),
        GridArmamentLevel05SaveHandoff::DecodeProperties(Transport, *MinimalReloaded.Get(), Error)))
    {
        AddError(Error);
        return false;
    }
    TestEqual(TEXT("Native archive target version"), MinimalReloaded->SaveVersion, 28);
    TestEqual(TEXT("Position retained"), MinimalReloaded->PartyCellX, 3);
    TestEqual(TEXT("Clock retained"), MinimalReloaded->GameplayElapsedSeconds, 17.5);

    // Reject a second owner and an already migrated source without assigning output.
    Party.CursorItem.RuntimeObjectId = BagId;
    TestFalse(TEXT("Duplicate physical owner refused"), TryProject(*Source.Get(), *Registry.Get(), Projected, Error));
    TestEqual(TEXT("Previous successful projection retained"), Projected.Items, 7);
    Source->SaveVersion = 28;
    TestFalse(TEXT("Already converted source refused"), TryProject(*Source.Get(), *Registry.Get(), Projected, Error));
    return !HasAnyErrors();
}
#endif
