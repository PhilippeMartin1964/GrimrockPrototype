#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "GridCanonicalWeightTestWorld.h"
#include "../UI/GridInventoryItemType.h"

#include "Runtime/GridPartyInventoryComponent.h"
#include "Runtime/Items/GridInventoryCategoryTags.h"
#include "UI/GridInventoryBagWidget.h"
#include "UI/GridInventoryUiTypes.h"
#include "UI/GridInventoryWidget.h"
#include "UObject/UnrealType.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridUIFilter01CategoryMappingTest, "Grimrock.UI.Filter01.CategoryMapping",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridUIFilter01CategoryMappingTest::RunTest(const FString& Parameters)
{
	(void)Parameters;

	auto ExpectCategory = [this](EGridItemType ItemType, EGridInventoryFilterCategory ExpectedCategory, const TCHAR* Label)
	{
		TestEqual(Label, static_cast<uint8>(ResolveGridInventoryFilterCategory(ItemType)), static_cast<uint8>(ExpectedCategory));
		TestTrue(*FString::Printf(TEXT("%s matches All"), Label),
			DoesGridItemTypeMatchInventoryFilter(ItemType, EGridInventoryFilterCategory::All));
		TestTrue(*FString::Printf(TEXT("%s matches its category"), Label),
			DoesGridItemTypeMatchInventoryFilter(ItemType, ExpectedCategory));
	};

	ExpectCategory(EGridItemType::Torch, EGridInventoryFilterCategory::Equipment, TEXT("Torch"));
	ExpectCategory(EGridItemType::Weapon, EGridInventoryFilterCategory::Equipment, TEXT("Weapon"));
	ExpectCategory(EGridItemType::Shield, EGridInventoryFilterCategory::Equipment, TEXT("Shield"));
	ExpectCategory(EGridItemType::Armor, EGridInventoryFilterCategory::Equipment, TEXT("Armor"));
	ExpectCategory(EGridItemType::Jewelry, EGridInventoryFilterCategory::Equipment, TEXT("Jewelry"));
	ExpectCategory(EGridItemType::Potion, EGridInventoryFilterCategory::Consumables, TEXT("Potion"));
	ExpectCategory(EGridItemType::Food, EGridInventoryFilterCategory::Consumables, TEXT("Food"));
	ExpectCategory(EGridItemType::Scroll, EGridInventoryFilterCategory::Magic, TEXT("Scroll"));
	ExpectCategory(EGridItemType::Gem, EGridInventoryFilterCategory::Magic, TEXT("Gem"));
	ExpectCategory(EGridItemType::Component, EGridInventoryFilterCategory::Ingredients, TEXT("Component"));
	ExpectCategory(EGridItemType::Key, EGridInventoryFilterCategory::BooksAndKeys, TEXT("Key"));
	ExpectCategory(EGridItemType::Book, EGridInventoryFilterCategory::BooksAndKeys, TEXT("Book"));
	ExpectCategory(EGridItemType::Quest, EGridInventoryFilterCategory::Misc, TEXT("Quest"));
	ExpectCategory(EGridItemType::Misc, EGridInventoryFilterCategory::Misc, TEXT("Misc"));
	ExpectCategory(EGridItemType::None, EGridInventoryFilterCategory::Misc, TEXT("None"));

	TestFalse(TEXT("Weapon does not match Consumables"),
		DoesGridItemTypeMatchInventoryFilter(EGridItemType::Weapon, EGridInventoryFilterCategory::Consumables));
	TestFalse(TEXT("Potion does not match Equipment"),
		DoesGridItemTypeMatchInventoryFilter(EGridItemType::Potion, EGridInventoryFilterCategory::Equipment));
	TestFalse(TEXT("Book does not match Magic"),
		DoesGridItemTypeMatchInventoryFilter(EGridItemType::Book, EGridInventoryFilterCategory::Magic));

	// Registered items follow the active category projection, independently of readability or slots.
	const FName BookId(TEXT("FilterCanonicalBook"));
	const FName BeltId(TEXT("FilterCanonicalBelt"));
	const FName PotionId(TEXT("FilterCanonicalPotion"));
	FGridCanonicalWeightTestWorld World({}, [BookId, BeltId, PotionId](UGridItemSystemAsset& Root)
	{
		auto* Book = NewObject<UGridNonArmamentDefinitionAsset>(&Root);
		Book->ItemId = BookId;
		Book->DisplayName = FText::FromName(BookId);
		Book->bReadable = true;
		Root.ItemDefinitions.Add(Book);

		auto* Belt = NewObject<UGridOtherEquipmentDefinitionAsset>(&Root);
		Belt->ItemId = BeltId;
		Belt->DisplayName = FText::FromName(BeltId);
		Belt->EquipmentSlots.Add(EGridEquipmentSlot::Belt);
		Root.ItemDefinitions.Add(Belt);

		auto* Potion = NewObject<UGridNonArmamentDefinitionAsset>(&Root);
		Potion->ItemId = PotionId;
		Potion->DisplayName = FText::FromName(PotionId);
		Potion->Tags.Add(GridInventoryCategoryTags::Potion());
		Root.ItemDefinitions.Add(Potion);
	});
	if (!TestNotNull(TEXT("The category fixtures use the registered item system"), World.Scope.Registry)) return false;

	const auto ExpectRegisteredType = [this, &World](FName Id, int32 Level, EGridItemType ExpectedType)
	{
		FGridItemInstance Item;
		Item.RuntimeObjectId = FGuid::NewGuid();
		Item.ItemDefinitionId = Id;
		Item.ItemLevel = Level;
		Item.Quantity = 1;
		const EGridItemType Type = GridInventoryItemType::Resolve(World.Scope.Registry, Item);
		TestTrue(FString::Printf(TEXT("%s resolves at its physical level"), *Id.ToString()), Type != EGridItemType::None);
		TestEqual(FString::Printf(TEXT("%s projects its current inventory type"), *Id.ToString()), Type, ExpectedType);
	};
	ExpectRegisteredType(TEXT("Weapon_Dagger_01"), 1, EGridItemType::Weapon);
	ExpectRegisteredType(PotionId, 0, EGridItemType::Potion);
	ExpectRegisteredType(BookId, 0, EGridItemType::Misc);
	ExpectRegisteredType(BeltId, 0, EGridItemType::Misc);

	TestEqual(TEXT("Null projection has no category"), GridInventoryItemType::Classify(nullptr), EGridItemType::None);
	FGridResolvedItem Resolved;
	TestEqual(TEXT("Invalid projection has no category"), GridInventoryItemType::Classify(&Resolved), EGridItemType::None);
	if (TestTrue(TEXT("Canonical potion resolves for classification"), World.Scope.Registry->ResolveItem(PotionId, 0, Resolved)))
	{
		TestEqual(TEXT("Resolved potion classifies directly"), GridInventoryItemType::Classify(&Resolved), EGridItemType::Potion);
		Resolved.Tags.Add(GridInventoryCategoryTags::Food());
		TestEqual(TEXT("Conflicting categories are refused"), GridInventoryItemType::Classify(&Resolved), EGridItemType::None);
		Resolved.Tags.Reset();
		TestEqual(TEXT("Valid untagged item is Misc, not None"), GridInventoryItemType::Classify(&Resolved), EGridItemType::Misc);
	}

	return true;
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridUIFilter01GridProjectionTest, "Grimrock.UI.Filter01.GridProjection",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridUIFilter01GridProjectionTest::RunTest(const FString& Parameters)
{
	(void)Parameters;

	FGridCanonicalWeightTestWorld World({}, [](UGridItemSystemAsset& Root)
	{
		auto* Potion = NewObject<UGridNonArmamentDefinitionAsset>(&Root);
		Potion->ItemId = TEXT("FilterPotion");
		Potion->DisplayName = FText::FromName(Potion->ItemId);
		Potion->Tags.Add(GridInventoryCategoryTags::Potion());
		Root.ItemDefinitions.Add(Potion);

		auto* Book = NewObject<UGridNonArmamentDefinitionAsset>(&Root);
		Book->ItemId = TEXT("FilterBook");
		Book->DisplayName = FText::FromName(Book->ItemId);
		Book->bReadable = true;
		Book->Tags.Add(GridInventoryCategoryTags::Book());
		Root.ItemDefinitions.Add(Book);
	});
	UGridPartyInventoryComponent* Inventory = World.MakeInventory();
	UGridInventoryWidget* Widget = NewObject<UGridInventoryWidget>();
	if (!TestNotNull(TEXT("Party inventory exists"), Inventory) || !TestNotNull(TEXT("Inventory widget exists"), Widget))
	{
		return false;
	}

	Inventory->PartyInventoryState.ActiveCharacters.SetNum(1);
	Inventory->PartyInventoryState.SelectedCharacterIndex = 0;
	FGridCharacterInventoryState& Character = Inventory->PartyInventoryState.ActiveCharacters[0];
	Character.InventorySlots.SetNum(6);

	auto PutItem = [&Character](int32 SlotIndex, FName Id, int32 Level = 0)
	{
		FGridInventorySlot& Slot = Character.InventorySlots[SlotIndex];
		Slot.bOccupied = true;
		Slot.Item.RuntimeObjectId = FGuid::NewGuid();
		Slot.Item.ItemDefinitionId = Id;
		Slot.Item.ItemLevel = Level;
		Slot.Item.Quantity = 1;
	};

	PutItem(0, TEXT("Weapon_Dagger_01"), 1);
	PutItem(2, TEXT("FilterPotion"));
	PutItem(4, TEXT("FilterBook"));
	PutItem(5, TEXT("FilterMissingDefinition"));

	const FGuid WeaponRuntimeId = Character.InventorySlots[0].Item.RuntimeObjectId;
	const FGuid PotionRuntimeId = Character.InventorySlots[2].Item.RuntimeObjectId;
	const FGuid BookRuntimeId = Character.InventorySlots[4].Item.RuntimeObjectId;
	const FGuid MissingRuntimeId = Character.InventorySlots[5].Item.RuntimeObjectId;

	Widget->InventoryComponent = Inventory;

	TestEqual(TEXT("All keeps the full physical grid capacity"), Widget->ResolveInventorySlotWidgetCount(), 6);
	TestEqual(TEXT("All reports four visible items"), Widget->GetVisibleInventoryItemCount(), 4);

	Widget->SetInventoryFilterCategory(EGridInventoryFilterCategory::Equipment);
	TestEqual(TEXT("Equipment keeps fixed grid capacity"), Widget->ResolveInventorySlotWidgetCount(), 6);
	TestEqual(TEXT("Equipment projects only the weapon"), Widget->GetVisibleInventoryItemCount(), 1);

	Widget->SetInventoryFilterCategory(EGridInventoryFilterCategory::Consumables);
	TestEqual(TEXT("Consumables keeps fixed grid capacity"), Widget->ResolveInventorySlotWidgetCount(), 6);
	TestEqual(TEXT("Consumables projects only the potion"), Widget->GetVisibleInventoryItemCount(), 1);

	Widget->SetInventoryFilterCategory(EGridInventoryFilterCategory::BooksAndKeys);
	TestEqual(TEXT("Books and keys keeps fixed grid capacity"), Widget->ResolveInventorySlotWidgetCount(), 6);
	TestEqual(TEXT("Books and keys projects only the book"), Widget->GetVisibleInventoryItemCount(), 1);

	Widget->SetInventoryFilterCategory(EGridInventoryFilterCategory::Misc);
	TestEqual(TEXT("Misc keeps fixed grid capacity"), Widget->ResolveInventorySlotWidgetCount(), 6);
	TestEqual(TEXT("Missing definition falls back to Misc"), Widget->GetVisibleInventoryItemCount(), 1);

	Widget->SetInventoryFilterCategory(EGridInventoryFilterCategory::Magic);
	TestEqual(TEXT("Magic keeps fixed grid capacity"), Widget->ResolveInventorySlotWidgetCount(), 6);
	TestEqual(TEXT("No magic item yields zero visible items"), Widget->GetVisibleInventoryItemCount(), 0);

	Widget->SetInventoryFilterCategory(EGridInventoryFilterCategory::All);
	TestEqual(TEXT("Returning to All keeps the full grid"), Widget->ResolveInventorySlotWidgetCount(), 6);
	TestEqual(TEXT("Returning to All restores all visible items"), Widget->GetVisibleInventoryItemCount(), 4);

	TestEqual(TEXT("Weapon remains in physical slot 0"), Character.InventorySlots[0].Item.RuntimeObjectId, WeaponRuntimeId);
	TestTrue(TEXT("Physical slot 1 remains empty"), Character.InventorySlots[1].IsEmpty());
	TestEqual(TEXT("Potion remains in physical slot 2"), Character.InventorySlots[2].Item.RuntimeObjectId, PotionRuntimeId);
	TestTrue(TEXT("Physical slot 3 remains empty"), Character.InventorySlots[3].IsEmpty());
	TestEqual(TEXT("Book remains in physical slot 4"), Character.InventorySlots[4].Item.RuntimeObjectId, BookRuntimeId);
	TestEqual(TEXT("Unresolved item remains in physical slot 5"), Character.InventorySlots[5].Item.RuntimeObjectId, MissingRuntimeId);

	return true;
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridUIFilter01BagControlsContractTest, "Grimrock.UI.Filter01.BagControlsContract",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridUIFilter01BagControlsContractTest::RunTest(const FString& Parameters)
{
	(void)Parameters;

	UClass* BagClass = UGridInventoryBagWidget::StaticClass();
	if (!TestNotNull(TEXT("Inventory bag class exists"), BagClass))
	{
		return false;
	}

	const FName ButtonNames[] = {
		TEXT("Button_FilterAll"),
		TEXT("Button_FilterEquipment"),
		TEXT("Button_FilterConsumables"),
		TEXT("Button_FilterMagic"),
		TEXT("Button_FilterIngredients"),
		TEXT("Button_FilterBooksAndKeys"),
		TEXT("Button_FilterMisc")
	};

	for (const FName ButtonName : ButtonNames)
	{
		TestNotNull(*FString::Printf(TEXT("%s is part of the native bag contract"), *ButtonName.ToString()),
			FindFProperty<FProperty>(BagClass, ButtonName));
	}

	const FName SelectionFrameNames[] = {
		TEXT("Image_FilterAllSelectionFrame"),
		TEXT("Image_FilterEquipmentSelectionFrame"),
		TEXT("Image_FilterConsumablesSelectionFrame"),
		TEXT("Image_FilterMagicSelectionFrame"),
		TEXT("Image_FilterIngredientsSelectionFrame"),
		TEXT("Image_FilterBooksAndKeysSelectionFrame"),
		TEXT("Image_FilterMiscSelectionFrame")
	};

	for (const FName FrameName : SelectionFrameNames)
	{
		TestNotNull(*FString::Printf(TEXT("%s is part of the native selection-frame contract"), *FrameName.ToString()),
			FindFProperty<FProperty>(BagClass, FrameName));
	}

	const FName HandlerNames[] = {
		TEXT("HandleFilterAllClicked"),
		TEXT("HandleFilterEquipmentClicked"),
		TEXT("HandleFilterConsumablesClicked"),
		TEXT("HandleFilterMagicClicked"),
		TEXT("HandleFilterIngredientsClicked"),
		TEXT("HandleFilterBooksAndKeysClicked"),
		TEXT("HandleFilterMiscClicked")
	};

	for (const FName HandlerName : HandlerNames)
	{
		TestNotNull(*FString::Printf(TEXT("%s is reflected for native button routing"), *HandlerName.ToString()),
			BagClass->FindFunctionByName(HandlerName));
	}

	return true;
}


#endif // WITH_DEV_AUTOMATION_TESTS
