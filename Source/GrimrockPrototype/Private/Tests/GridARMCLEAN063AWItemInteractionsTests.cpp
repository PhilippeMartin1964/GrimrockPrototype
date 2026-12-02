#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Runtime/GridItemContextActionLibrary.h"
#include "Runtime/GridPartyInventoryComponent.h"
#include "Runtime/GridReadableContentAsset.h"
#include "Runtime/GrimrockPartyPawn.h"
#include "Runtime/Items/GridItemSubsystem.h"
#include "../Runtime/GridItemInteraction.h"

namespace ARMCLEAN063AW
{
    struct FFixture
    {
        UWorld* World = nullptr;
        UGameInstance* GI = nullptr;
        AGrimrockPartyPawn* Pawn = nullptr;
        UGridPartyInventoryComponent* Inventory = nullptr;
        const UGridItemSubsystem* Registry = nullptr;

        FFixture()
        {
            const UWorld::InitializationValues Values = UWorld::InitializationValues()
                .AllowAudioPlayback(false).RequiresHitProxies(false)
                .CreatePhysicsScene(false).CreateNavigation(false)
                .CreateAISystem(false).ShouldSimulatePhysics(false)
                .SetTransactional(false);
            World = UWorld::CreateWorld(EWorldType::Game, false,
                FName(*FString::Printf(TEXT("ARM063AW_%s"),
                    *FGuid::NewGuid().ToString(EGuidFormats::Digits))),
                nullptr, true, ERHIFeatureLevel::Num, &Values);
            if (!World || !GEngine) return;
            FWorldContext& Context = GEngine->CreateNewWorldContext(EWorldType::Game);
            Context.SetCurrentWorld(World);
            GI = NewObject<UGameInstance>(GetTransientPackage());
            if (!GI) return;
            GI->Init();
            World->SetGameInstance(GI);
            Registry = GI->GetSubsystem<UGridItemSubsystem>();
            Pawn = World->SpawnActor<AGrimrockPartyPawn>();
            if (!Pawn) return;
            Inventory = Pawn->PartyInventoryComponent.Get();
            if (!Inventory) return;
            Inventory->InitializeDefaultPartyIfNeeded();
            Inventory->PartyInventoryState.ActiveCharacters[0].InventorySlots.SetNum(5);
        }

        ~FFixture()
        {
            if (World) World->SetGameInstance(nullptr);
            if (GI) GI->Shutdown();
            if (World)
            {
                World->DestroyWorld(false);
                if (GEngine) GEngine->DestroyWorldContext(World);
            }
        }

        bool Ready() const
        {
            return Registry && Pawn && Inventory && Inventory->IsValidCharacterIndex(0) &&
                Registry->ContainsItem(TEXT("Weapon_ThrowingKnife_01")) &&
                Registry->ContainsItem(TEXT("Item_Arrows_01"));
        }

        FGridItemInstance Make(FName Id, int32 Level) const
        {
            FGridItemInstance I;
            I.RuntimeObjectId = FGuid::NewGuid();
            I.ItemDefinitionId = Id;
            I.ItemLevel = Level;
            I.Quantity = 1;
            I.OwnerType = EGridItemOwnerType::World;
            return I;
        }

        bool HasAction(const FGridItemInstance& Item,
            EGridItemActionType Type, bool* OutEnabled = nullptr) const
        {
            FGridItemActionContext Source;
            Source.PartyPawn = Pawn;
            Source.Item = Item;
            Source.CharacterIndex = 0;
            Source.InventorySlotIndex = 0;
            FGridFacingTargetContext Facing;
            TArray<FGridItemContextAction> Actions;
            UGridItemContextActionLibrary::BuildItemContextActions(Source, Facing, Actions);
            const FGridItemContextAction* Found = Actions.FindByPredicate(
                [Type](const FGridItemContextAction& A) { return A.ActionType == Type; });
            if (OutEnabled) *OutEnabled = Found && Found->bEnabled;
            return Found != nullptr;
        }
    };
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridARMCLEAN063AWInteractionIdentityTest,
    "Grimrock.RPG.ARM.CLEAN06_3.CanonicalItemInteractionCapabilities",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridARMCLEAN063AWInteractionIdentityTest::RunTest(const FString&)
{
    ARMCLEAN063AW::FFixture F;
    if (!TestTrue(TEXT("Production canonical ItemSystem and party"), F.Ready())) return false;

    const FName KnifeId(TEXT("Weapon_ThrowingKnife_01"));
    for (int32 Level : {1, 20})
    {
        const FGridItemInstance Knife = F.Make(KnifeId, Level);
        FGridResolvedItem Canonical;
        const bool bResolved = F.Registry->ResolvePhysicalItem(Knife, Canonical);
        const auto Use = FGridQuickItemUseReadModel::Project(F.Registry, bResolved ? &Canonical : nullptr, F.Registry->ContainsItem(KnifeId));
        TestTrue(TEXT("Actual N1/N20 armament has canonical identity"),
            F.Registry->ContainsItem(KnifeId) && bResolved);
        TestTrue(TEXT("Specialized throwing ARM supports physical utility hotbar"),
            GridItemInteraction::CanBindHotbar(Knife, Canonical, Use) &&
            FGridPhysicalThrowPreflightReadModel::CanBind(Canonical, Knife));
        TestFalse(TEXT("Registered armament has no default read capability"), GridItemInteraction::CanRead(Knife, Canonical));
        TestFalse(TEXT("Context menu never adds Consume for registered ARM"),
            F.HasAction(Knife, EGridItemActionType::Consume));
        TestFalse(TEXT("Context menu never reads old registered ARM ReadText"),
            F.HasAction(Knife, EGridItemActionType::Read));
        bool Enabled = false;
        TestTrue(TEXT("Context menu offers physical throw shortcut without legacy"),
            F.HasAction(Knife, EGridItemActionType::AddToHotbar, &Enabled) && Enabled);
    }

    for (int32 InvalidLevel : {0, 21})
    {
        const FGridItemInstance BadItem = F.Make(KnifeId, InvalidLevel);
        FGridResolvedItem Bad;
        const bool bResolved = F.Registry->ResolvePhysicalItem(BadItem, Bad);
        const auto Use = FGridQuickItemUseReadModel::Project(F.Registry, bResolved ? &Bad : nullptr, true);
        TestTrue(TEXT("Known N0/N21 is classified before instance validation"), F.Registry->ContainsItem(KnifeId));
        TestFalse(TEXT("Invalid registered level refuses legacy capabilities"), bResolved ||
            GridItemInteraction::CanRead(BadItem, Bad) || GridItemInteraction::CanBindHotbar(BadItem, Bad, Use));
    }

    FGridItemInstance Arrow = F.Make(TEXT("Item_Arrows_01"), 0);
    FGridResolvedItem Ammo;
    const bool bAmmoResolved = F.Registry->ResolvePhysicalItem(Arrow, Ammo);
    const auto AmmoUse = FGridQuickItemUseReadModel::Project(F.Registry, bAmmoResolved ? &Ammo : nullptr, F.Registry->ContainsItem(Arrow.ItemDefinitionId));
    TestTrue(TEXT("Canonical N0 ammo resolves"), F.Registry->ContainsItem(Arrow.ItemDefinitionId) && bAmmoResolved);
    TestFalse(TEXT("Ammo receives no fabricated physical throw shortcut"), GridItemInteraction::CanBindHotbar(Arrow, Ammo, AmmoUse));

    FGridItemInstance WithText = F.Make(KnifeId, 1);
    WithText.ReadTextOverride = FText::FromString(TEXT("Genuine instance text"));
    FGridResolvedItem GenuineRead;
    TestTrue(TEXT("Canonical readable instance resolves"), F.Registry->ResolvePhysicalItem(WithText, GenuineRead));
    TestTrue(TEXT("Canonical item retains truly authored instance text"), GridItemInteraction::CanRead(WithText, GenuineRead));
    TestTrue(TEXT("Context offers Read only for genuine canonical instance content"),
        F.HasAction(WithText, EGridItemActionType::Read));

    const FName UnknownBook(TEXT("ARM063AW_UnregisteredBook"));
    const FGridItemInstance Unknown = F.Make(UnknownBook, 0);
    FGridResolvedItem Legacy;
    const bool bLegacyResolved = F.Registry->ResolvePhysicalItem(Unknown, Legacy);
    const auto LegacyUse = FGridQuickItemUseReadModel::Project(F.Registry, bLegacyResolved ? &Legacy : nullptr, F.Registry->ContainsItem(UnknownBook));
    TestFalse(TEXT("Unregistered reading is not canonical"), F.Registry->ContainsItem(UnknownBook));
    TestFalse(TEXT("Configured registry refuses unknown readable source"),
        bLegacyResolved || GridItemInteraction::CanRead(Unknown, Legacy) ||
        GridItemInteraction::CanConsume(LegacyUse) || GridItemInteraction::CanBindHotbar(Unknown, Legacy, LegacyUse) ||
        FGridPhysicalThrowPreflightReadModel::CanBind(Legacy, Unknown));
    TestTrue(TEXT("Unknown reader exposes no historical presentation"),
        Legacy.DisplayName.IsEmpty() && Legacy.ReadText.IsEmpty());
    FGridItemInstance UnknownWithText = F.Make(UnknownBook, 0);
    UnknownWithText.ReadTextOverride = FText::FromString(TEXT("Unknown source text"));
    FGridResolvedItem UnknownResolved;
    TestFalse(TEXT("Unknown instance with text does not resolve"), F.Registry->ResolvePhysicalItem(UnknownWithText, UnknownResolved));
    TestFalse(TEXT("Instance text cannot authorize an unknown identity"),
        GridItemInteraction::CanRead(UnknownWithText, UnknownResolved));
    TestFalse(TEXT("Real menu refuses unknown Read"),
        F.HasAction(UnknownWithText, EGridItemActionType::Read));
    TestFalse(TEXT("Historical potion cannot grant unknown Consume"),
        GridItemInteraction::CanConsume(FGridQuickItemUseReadModel::Resolve(F.Registry, UnknownWithText)));
    TestFalse(TEXT("Real menu refuses unknown Consume"),
        F.HasAction(UnknownWithText, EGridItemActionType::Consume));
    TestFalse(TEXT("Registry-less item cannot authorize Read"),
        GridItemInteraction::CanRead(UnknownWithText, FGridResolvedItem()));
    TestFalse(TEXT("Resolved snapshot for another identity cannot authorize Read"),
        GridItemInteraction::CanRead(UnknownWithText, GenuineRead));

    const FGridItemInstance Incoming = F.Make(KnifeId, 20);
    if (!TestTrue(TEXT("Real canonical knife enters inventory without old DA"),
        F.Inventory->AddItemToCharacterInventory(0, Incoming))) return false;
    const FGridCharacterInventoryState& Character = F.Inventory->PartyInventoryState.ActiveCharacters[0];
    const FGridInventorySlot* Slot = Character.InventorySlots.FindByPredicate(
        [KnifeId](const FGridInventorySlot& S)
        {
            return !S.IsEmpty() && S.Item.ItemDefinitionId == KnifeId;
        });
    if (!TestNotNull(TEXT("N20 physical inventory slot"), Slot)) return false;
    if (!TestTrue(TEXT("Context menu can bind the real inventory item"),
        F.HasAction(Slot->Item, EGridItemActionType::AddToHotbar))) return false;
    FGridItemInstance Stale = Slot->Item;
    Stale.ItemLevel = 1;
    TestFalse(TEXT("Same GUID and ID cannot bind a stale N1 drag of an N20 knife"),
        F.Inventory->SetCharacterCombatHotbarBindingFromItem(
            0, 2, Stale, EGridEquipmentSlot::None));
    FGridCombatHotbarBinding Before;
    TestTrue(TEXT("Rejected stale drag retains empty hotbar slot"),
        F.Inventory->GetCharacterCombatHotbarBinding(0, 2, Before) && Before.IsEmpty());
    auto* MutableSlot = F.Inventory->PartyInventoryState.ActiveCharacters[0].InventorySlots.FindByPredicate(
        [KnifeId](const FGridInventorySlot& S)
        { return !S.IsEmpty() && S.Item.ItemDefinitionId == KnifeId; });
    if (!TestNotNull(TEXT("Owned knife slot is mutable"), MutableSlot)) return false;
    MutableSlot->Item.Quantity = MAX_int32;
    TestFalse(TEXT("Over-capacity owned stack cannot bind from a plausible snapshot"),
        F.Inventory->SetCharacterCombatHotbarBindingFromItem(
            0, 2, Incoming, EGridEquipmentSlot::None));
    MutableSlot->Item.Quantity = 1;

    TestTrue(TEXT("Real hotbar binding requires no obsolete DA_Weapon"),
        F.Inventory->SetCharacterCombatHotbarBindingFromItem(
            0, 2, Slot->Item, EGridEquipmentSlot::None));
    FGridCombatHotbarBinding Binding;
    if (TestTrue(TEXT("Hotbar slot is readable"), F.Inventory->GetCharacterCombatHotbarBinding(0, 2, Binding)))
    {
        TestTrue(TEXT("Canonical shortcut is physical throw, not old Use_ action"),
            Binding.IsPhysicalThrowItemBinding());
        TestEqual(TEXT("Shortcut points to original ItemId"), Binding.SourceDefinitionId, KnifeId);
    }
    bool CanBindAgain = true;
    TestTrue(TEXT("Menu detects already-bound canonical physical throw"),
        F.HasAction(Slot->Item, EGridItemActionType::AddToHotbar, &CanBindAgain));
    TestFalse(TEXT("Duplicate shortcut is disabled"), CanBindAgain);

    FText ConsumeError;
    TestFalse(TEXT("Legacy self-consume executor rejects registered ARM"),
        F.Inventory->TryConsumeSelfRestorativeQuickItem(0, Slot->Item.RuntimeObjectId, ConsumeError));
    TestTrue(TEXT("Failed self-consumption retains source item"),
        F.Inventory->CountItemDefinitionInCharacterInventory(0, KnifeId) == 1);
    // The same contract applies to equipped weapon shortcuts.
    FGridItemInstance Sword = F.Make(TEXT("Weapon_StraightSword_01"), 20);
    Sword.OwnerGuid = Character.CharacterId;
    Sword.OwnerCharacterIndex = 0;
    Sword.OwnerType = EGridItemOwnerType::EquipmentSlot;
    Sword.EquipmentSlot = EGridEquipmentSlot::MainHand;
    if (!TestTrue(TEXT("Equipment row available"), F.Inventory->PartyInventoryState.ActiveEquipment.IsValidIndex(0)))
        return false;
    auto& Main = F.Inventory->PartyInventoryState.ActiveEquipment[0].MainHand;
    Main = Sword;
    FGridItemInstance StaleSword = Sword;
    StaleSword.ItemLevel = 1;
    TestFalse(TEXT("Stale N1 equipped snapshot cannot authorize an N20 shortcut"),
        F.Inventory->SetCharacterCombatHotbarBindingFromItem(0, 3, StaleSword, EGridEquipmentSlot::MainHand));
    Main.Quantity = 2;
    TestFalse(TEXT("Malformed equipped quantity cannot authorize a shortcut"),
        F.Inventory->SetCharacterCombatHotbarBindingFromItem(0, 3, Sword, EGridEquipmentSlot::MainHand));
    Main.Quantity = 1;
    Main.OwnerGuid = FGuid::NewGuid();
    TestFalse(TEXT("Actual equipped source must belong to selected character"),
        F.Inventory->SetCharacterCombatHotbarBindingFromItem(0, 3, Sword, EGridEquipmentSlot::MainHand));
    Main.OwnerGuid = Sword.OwnerGuid;
    TestTrue(TEXT("Actual N20 equipped item binds a canonical attack"),
        F.Inventory->SetCharacterCombatHotbarBindingFromItem(0, 3, Sword, EGridEquipmentSlot::MainHand));
    return !HasAnyErrors();
}
#endif
