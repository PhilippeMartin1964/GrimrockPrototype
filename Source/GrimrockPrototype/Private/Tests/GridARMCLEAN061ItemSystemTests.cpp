#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Engine/GameInstance.h"
#include "Runtime/Items/GridItemSubsystem.h"
#include "UObject/UnrealType.h"
#include "UObject/StrongObjectPtr.h"

namespace Clean061
{
	struct FFixture
	{
		// Automation tests may trigger GC between fixtures or validation passes.
		// Keep the entire transient catalogue object graph strongly referenced.
		TStrongObjectPtr<UGridItemSystemAsset> Owner;
		TStrongObjectPtr<UGameInstance> GameInstance;
		UGridItemSystemAsset* System = nullptr;
		UGridArmamentDefinitionAsset* Sword = nullptr;
		UGridArmamentDefinitionAsset* Shield = nullptr;
		UGridNonArmamentDefinitionAsset* Potion = nullptr;
		UGridAmmoDefinitionAsset* Ammo = nullptr;
	};

	FFixture Make()
	{
		FFixture F;
		F.System = NewObject<UGridItemSystemAsset>();
		F.Owner.Reset(F.System);
		// UGameInstanceSubsystem is Within=GameInstance in UE 5.5.4.
		// Keep a real owner rooted for the lifetime of each isolated fixture.
		F.GameInstance.Reset(NewObject<UGameInstance>());
		F.System->WeaponCatalogue = NewObject<UGridWeaponCatalogueAsset>(F.System);
		F.System->WeaponVisualCatalogue = NewObject<UGridWeaponVisualCatalogueAsset>(F.System);
		F.System->ActionCatalogue = NewObject<UGridActionCatalogueAsset>(F.System);
		F.System->ActionPresentationCatalogue = NewObject<UGridActionPresentationCatalogueAsset>(F.System);

		FGridAction AttackAction;
		AttackAction.ActionId = TEXT("BasicStrike");
		AttackAction.Kind = EGridActionKind::Attack;
		F.System->ActionCatalogue->Actions.Add(AttackAction);

		FGridActionPresentation Presentation;
		Presentation.PresentationId = TEXT("BasicMotion");
		F.System->ActionPresentationCatalogue->Presentations.Add(Presentation);

		FGridWeaponVisual Visual;
		Visual.VisualId = TEXT("CommonSilhouette");
		F.System->WeaponVisualCatalogue->VisualProfiles.Add(Visual);
		for (int32 Index = 1; Index <= 82; ++Index)
		{
			FGridWeaponArchetype Weapon;
			Weapon.ArchetypeId = FName(*FString::Printf(TEXT("ARM%03d"), Index));
			// Every synthetic row has its hand and kind explicitly authored in
			// this fixture; real unmaterialized source rows remain unproven.
			Weapon.bHandAndKindProven = true;
			const bool bPassive = Index >= 70; // 13 x 20 = 260
			Weapon.Kind = bPassive ? EGridArmamentKind::Shield :
				EGridArmamentKind::Weapon;
			Weapon.ActionPointCost = bPassive ? 0 : 2;
			Weapon.RangeCells = bPassive ? 0 : 1;
			Weapon.DamageDiceN1.bEnabled = !bPassive;
			Weapon.DamageDiceN1.DiceCount = bPassive ? 0 : 2;
			Weapon.DamageDiceN1.DiceSides = bPassive ? 0 : 8;
			Weapon.DamageDiceN1.FlatBonus = bPassive ? 0 : 1;
			Weapon.PhysicalArmorN1 = bPassive ? 3 : 0;
			Weapon.FlatBonusGrowth.StepEveryLevels = 1;
			Weapon.FlatBonusGrowth.StepAmount = bPassive ? 0 : 1;
			if (Index == 14)
			{
				FGridItemActionBinding Binding;
				Binding.ActionId = TEXT("BasicStrike");
				Binding.PresentationId = TEXT("BasicMotion");
				Weapon.Actions.Add(Binding);
				Weapon.AttackSourceSlots.Add(EGridEquipmentSlot::MainHand);
			}
			if (Index == 33)
			{
				Weapon.RequiredAmmoKindId = TEXT("Arrow");
			}
			F.System->WeaponCatalogue->Archetypes.Add(Weapon);

			FGridWeaponVisualBinding Binding;
			Binding.ArchetypeId = Weapon.ArchetypeId;
			Binding.VisualId = Visual.VisualId;
			F.System->WeaponVisualCatalogue->ArchetypeBindings.Add(Binding);
		}

		F.Sword = NewObject<UGridArmamentDefinitionAsset>(F.System);
		F.Sword->ItemId = TEXT("TestSword");
		F.Sword->ArchetypeId = TEXT("ARM014");
		F.Sword->DisplayName = FText::FromString(TEXT("Sword"));
		F.Sword->WeightKg = 2.75f;
		F.System->ItemDefinitions.Add(F.Sword);

		F.Shield = NewObject<UGridArmamentDefinitionAsset>(F.System);
		F.Shield->ItemId = TEXT("TestShield");
		F.Shield->ArchetypeId = TEXT("ARM075");
		F.Shield->WeightKg = 3.5f;
		F.System->ItemDefinitions.Add(F.Shield);

		F.Potion = NewObject<UGridNonArmamentDefinitionAsset>(F.System);
		F.Potion->ItemId = TEXT("TestPotion");
		F.Potion->WeightKg = 0.3f;
		F.Potion->MaxStack = 12;
		FGridItemActionBinding UseBinding;
		UseBinding.ActionId = TEXT("BasicStrike");
		UseBinding.PresentationId = TEXT("BasicMotion");
		F.Potion->ActionBindings.Add(UseBinding);
		F.System->ItemDefinitions.Add(F.Potion);

		F.Ammo = NewObject<UGridAmmoDefinitionAsset>(F.System);
		F.Ammo->ItemId = TEXT("TestArrow");
		F.Ammo->AmmoKindId = TEXT("Arrow");
		F.Ammo->MaxStack = 50;
		F.System->ItemDefinitions.Add(F.Ammo);
		return F;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridClean061CanonicalSchemaTest,
	"Grimrock.RPG.ARM.CLEAN06_1.CanonicalSchema",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridClean061CanonicalSchemaTest::RunTest(const FString&)
{
	int32 BaseFields = 0;
	for (TFieldIterator<FProperty> Property(UGridItemDefinitionAsset::StaticClass(),
		EFieldIteratorFlags::ExcludeSuper); Property; ++Property)
	{
		++BaseFields;
	}
	int32 ArmFields = 0;
	for (TFieldIterator<FProperty> Property(UGridArmamentDefinitionAsset::StaticClass(),
		EFieldIteratorFlags::ExcludeSuper); Property; ++Property)
	{
		++ArmFields;
	}
	TestEqual(TEXT("Canonical item exactly five editable fields"), BaseFields, 5);
	TestEqual(TEXT("Armament adds only ArchetypeId"), ArmFields, 1);
	const Clean061::FFixture F = Clean061::Make();
	TArray<FString> Errors;
	TestTrue(TEXT("82/20 and 260 passives valid"), F.System->Validate(Errors));
	TestEqual(TEXT("No referential errors"), Errors.Num(), 0);
	TestEqual(TEXT("No catalogue pointers on weapon"), ArmFields, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridClean061CanonicalResolutionTest,
	"Grimrock.RPG.ARM.CLEAN06_1.SingleResolver.Registry",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridClean061CanonicalResolutionTest::RunTest(const FString&)
{
	const Clean061::FFixture F = Clean061::Make();
	TStrongObjectPtr<UGridItemSubsystem> Subsystem(NewObject<UGridItemSubsystem>(F.GameInstance.Get()));
	FGridResolvedItem Result;
	TestTrue(TEXT("Subsystem belongs to its GameInstance"),
		Subsystem->GetGameInstance() == F.GameInstance.Get());
	TestFalse(TEXT("Resolver fails closed without registry"),
		Subsystem->ResolveItem(TEXT("TestSword"), 1, Result));
	TestEqual(TEXT("Explicit configuration failure reason"), Result.Error,
		EGridItemResolveError::RegistryNotConfigured);
	TArray<FString> Errors;
	if (!TestTrue(TEXT("Register exactly one canonical asset"), Subsystem->RegisterItemSystem(F.System, Errors)))
	{
		return false;
	}
	TestFalse(TEXT("Second registry registration rejected"),
		Subsystem->RegisterItemSystem(F.System, Errors));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridClean061SwordResolutionTest,
	"Grimrock.RPG.ARM.CLEAN06_1.SingleResolver.SwordN20",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridClean061SwordResolutionTest::RunTest(const FString&)
{
	const Clean061::FFixture F = Clean061::Make();
	const FString WorldPath(TEXT("/Game/Tests/ARM062/TestSwordWorld.TestSwordWorld"));
	F.System->WeaponVisualCatalogue->VisualProfiles[0].WorldMesh =
		TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(WorldPath));
	F.System->WeaponVisualCatalogue->VisualProfiles[0].EquippedMesh.Reset();
	TStrongObjectPtr<UGridItemSubsystem> Subsystem(NewObject<UGridItemSubsystem>(F.GameInstance.Get()));
	TArray<FString> Errors;
	if (!TestTrue(TEXT("Register fixture"), Subsystem->RegisterItemSystem(F.System, Errors))) return false;
	FGridResolvedItem Result;
	if (!TestTrue(TEXT("Sword level 20 resolved"),
		Subsystem->ResolveItem(TEXT("TestSword"), 20, Result))) return false;
	TestEqual(TEXT("Item owns weight, not N1"), Result.WeightKg, 2.75f);
	TestEqual(TEXT("Archetype one ID"), Result.ArchetypeId, FName(TEXT("ARM014")));
	TestTrue(TEXT("Sword has dice"), Result.Weapon.DamageDice.bEnabled);
	TestEqual(TEXT("N20 growth is resolved"), Result.Weapon.DamageDice.FlatBonus, 20);
	TestEqual(TEXT("Attack cost stays in archetype"), Result.Weapon.ActionPointCost, 2);
	TestEqual(TEXT("Equipped mesh resolves from WorldMesh without duplicating an asset field"),
		Result.EquippedMesh.ToSoftObjectPath().ToString(), WorldPath);
	TestEqual(TEXT("Authored action exists"), Result.AvailableActions.Num(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridClean061PassiveResolutionTest,
	"Grimrock.RPG.ARM.CLEAN06_1.SingleResolver.Shield",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridClean061PassiveResolutionTest::RunTest(const FString&)
{
	const Clean061::FFixture F = Clean061::Make();
	TStrongObjectPtr<UGridItemSubsystem> Subsystem(NewObject<UGridItemSubsystem>(F.GameInstance.Get()));
	TArray<FString> Errors;
	if (!TestTrue(TEXT("Register fixture"), Subsystem->RegisterItemSystem(F.System, Errors))) return false;
	FGridResolvedItem Result;
	if (!TestTrue(TEXT("Shield level 20 resolves"),
		Subsystem->ResolveItem(TEXT("TestShield"), 20, Result))) return false;
	TestFalse(TEXT("Shield has no fake attack dice"), Result.Weapon.DamageDice.bEnabled);
	TestEqual(TEXT("No shield damage dice"), Result.Weapon.DamageDice.DiceCount, 0);
	TestEqual(TEXT("Shield passive armor"), Result.Weapon.PhysicalArmor, 3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridClean061ConsumableResolutionTest,
	"Grimrock.RPG.ARM.CLEAN06_1.SingleResolver.Consumable",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridClean061ConsumableResolutionTest::RunTest(const FString&)
{
	const Clean061::FFixture F = Clean061::Make();
	TStrongObjectPtr<UGridItemSubsystem> Subsystem(NewObject<UGridItemSubsystem>(F.GameInstance.Get()));
	TArray<FString> Errors;
	if (!TestTrue(TEXT("Register fixture"), Subsystem->RegisterItemSystem(F.System, Errors))) return false;
	FGridResolvedItem Result;
	if (!TestTrue(TEXT("Consumable resolves"), Subsystem->ResolveItem(TEXT("TestPotion"), 0, Result)))
	{
		return false;
	}
	TestEqual(TEXT("Consumable stack"), Result.MaxStack, 12);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridClean061AmmoResolutionTest,
	"Grimrock.RPG.ARM.CLEAN06_1.SingleResolver.AmmoResolve",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridClean061AmmoResolutionTest::RunTest(const FString&)
{
	const Clean061::FFixture F = Clean061::Make();
	TStrongObjectPtr<UGridItemSubsystem> Subsystem(NewObject<UGridItemSubsystem>(F.GameInstance.Get()));
	TArray<FString> Errors;
	if (!TestTrue(TEXT("Register fixture"), Subsystem->RegisterItemSystem(F.System, Errors))) return false;
	FGridResolvedItem Result;
	return TestTrue(TEXT("Ammo resolves"), Subsystem->ResolveItem(TEXT("TestArrow"), 0, Result));
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridClean061AmmoIdentityTest,
	"Grimrock.RPG.ARM.CLEAN06_1.SingleResolver.AmmoKind",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridClean061AmmoIdentityTest::RunTest(const FString&)
{
	const Clean061::FFixture F = Clean061::Make();
	TStrongObjectPtr<UGridItemSubsystem> Subsystem(NewObject<UGridItemSubsystem>(F.GameInstance.Get()));
	TArray<FString> Errors;
	if (!TestTrue(TEXT("Register fixture"), Subsystem->RegisterItemSystem(F.System, Errors))) return false;
	FGridResolvedItem Result;
	if (!TestTrue(TEXT("Ammo resolves"), Subsystem->ResolveItem(TEXT("TestArrow"), 0, Result)))
	{
		return false;
	}
	TestEqual(TEXT("Resolved ammo kind equals its single source"), Result.AmmoKindId, F.Ammo->AmmoKindId);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridClean061AmmoSourceTest,
	"Grimrock.RPG.ARM.CLEAN06_1.SingleResolver.AmmoSource",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridClean061AmmoSourceTest::RunTest(const FString&)
{
	const Clean061::FFixture F = Clean061::Make();
	TestEqual(TEXT("Authored source ammo kind"), F.Ammo->AmmoKindId, FName(TEXT("Arrow")));
	TestEqual(TEXT("Authored source item id"), F.Ammo->ItemId, FName(TEXT("TestArrow")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridClean061AmmoTypeTest,
	"Grimrock.RPG.ARM.CLEAN06_1.SingleResolver.AmmoType",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridClean061AmmoTypeTest::RunTest(const FString&)
{
	const Clean061::FFixture F = Clean061::Make();
	const UGridItemDefinitionAsset* Last =
		F.System->ItemDefinitions.IsEmpty() ? nullptr : F.System->ItemDefinitions.Last();
	TestNotNull(TEXT("Last registry item exists"), Last);
	TestNotNull(TEXT("Registered ammo retains subclass"), Cast<UGridAmmoDefinitionAsset>(Last));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridClean061AmmoOutTypeTest,
	"Grimrock.RPG.ARM.CLEAN06_1.SingleResolver.AmmoOutType",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridClean061AmmoOutTypeTest::RunTest(const FString&)
{
	const Clean061::FFixture F = Clean061::Make();
	TStrongObjectPtr<UGridItemSubsystem> Subsystem(NewObject<UGridItemSubsystem>(F.GameInstance.Get()));
	TArray<FString> Errors;
	if (!TestTrue(TEXT("Register fixture"), Subsystem->RegisterItemSystem(F.System, Errors))) return false;
	FGridResolvedItem Result;
	if (!TestTrue(TEXT("Ammo resolves"), Subsystem->ResolveItem(TEXT("TestArrow"), 0, Result))) return false;
	TestEqual(TEXT("Resolved item id"), Result.ItemId, FName(TEXT("TestArrow")));
	TestFalse(TEXT("Ammo must not resolve as armament"), Result.bIsArmament);
	TestEqual(TEXT("MaxStack from ammo definition"), Result.MaxStack, 50);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridClean061AmmoAfterRegisterTest,
	"Grimrock.RPG.ARM.CLEAN06_1.SingleResolver.AmmoAfterRegister",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridClean061AmmoAfterRegisterTest::RunTest(const FString&)
{
	const Clean061::FFixture F = Clean061::Make();
	TStrongObjectPtr<UGridItemSubsystem> Subsystem(NewObject<UGridItemSubsystem>(F.GameInstance.Get()));
	TArray<FString> Errors;
	if (!TestTrue(TEXT("Register fixture"), Subsystem->RegisterItemSystem(F.System, Errors))) return false;
	
	// A subsystem created without a GameInstance outer is transient in this
	// isolation test: keep it alive explicitly during registry validation.
	TestTrue(TEXT("Canonical subsystem remains rooted while registered"), Subsystem.IsValid());
	TestEqual(TEXT("Authored ammo kind after registration"), F.Ammo->AmmoKindId, FName(TEXT("Arrow")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridClean061AmmoNonemptyTest,
	"Grimrock.RPG.ARM.CLEAN06_1.SingleResolver.AmmoNonempty",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridClean061AmmoNonemptyTest::RunTest(const FString&)
{
	const Clean061::FFixture F = Clean061::Make();
	TStrongObjectPtr<UGridItemSubsystem> Subsystem(NewObject<UGridItemSubsystem>(F.GameInstance.Get()));
	TArray<FString> Errors;
	if (!TestTrue(TEXT("Register fixture"), Subsystem->RegisterItemSystem(F.System, Errors))) return false;
	FGridResolvedItem Result;
	if (!TestTrue(TEXT("Resolve test ammo"), Subsystem->ResolveItem(TEXT("TestArrow"), 0, Result))) return false;
	TestFalse(TEXT("Resolved ammo kind nonempty"), Result.AmmoKindId.IsNone());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridClean061AmmoTextTest,
	"Grimrock.RPG.ARM.CLEAN06_1.SingleResolver.AmmoText",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridClean061AmmoTextTest::RunTest(const FString&)
{
	const Clean061::FFixture F = Clean061::Make();
	TStrongObjectPtr<UGridItemSubsystem> Subsystem(NewObject<UGridItemSubsystem>(F.GameInstance.Get()));
	TArray<FString> Errors;
	if (!TestTrue(TEXT("Register fixture"), Subsystem->RegisterItemSystem(F.System, Errors))) return false;
	FGridResolvedItem Result;
	if (!TestTrue(TEXT("Resolve test ammo"), Subsystem->ResolveItem(TEXT("TestArrow"), 0, Result))) return false;
	TestEqual(TEXT("Resolved AmmoKindId spelling"), Result.AmmoKindId.ToString(), FString(TEXT("Arrow")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridClean061RejectionTest,
	"Grimrock.RPG.ARM.CLEAN06_1.SingleResolver.Rejections",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridClean061RejectionTest::RunTest(const FString&)
{
	const Clean061::FFixture F = Clean061::Make();
	TStrongObjectPtr<UGridItemSubsystem> Subsystem(NewObject<UGridItemSubsystem>(F.GameInstance.Get()));
	TArray<FString> Errors;
	if (!TestTrue(TEXT("Register fixture"), Subsystem->RegisterItemSystem(F.System, Errors))) return false;
	FGridResolvedItem Result;
	TestFalse(TEXT("Missing ItemId rejected"), Subsystem->ResolveItem(TEXT("NeverExists"), 1, Result));
	TestEqual(TEXT("No fallback on unknown ID"), Result.Error,
		EGridItemResolveError::UnknownItemId);
	TestFalse(TEXT("Level 0 rejected, no legacy alias"),
		Subsystem->ResolveItem(TEXT("TestSword"), 0, Result));
	TestEqual(TEXT("Invalid level diagnostic"), Result.Error,
		EGridItemResolveError::InvalidItemLevel);
	for (const FName Id : {FName(TEXT("TestArrow")), FName(TEXT("TestPotion"))})
	{
		for (const int32 Level : {1, 20})
		{
			TestFalse(TEXT("Unlevelled family has no synthetic physical level"),
				Subsystem->ResolveItem(Id, Level, Result));
			TestEqual(TEXT("Exact invalid level reason"), Result.Error,
				EGridItemResolveError::InvalidItemLevel);
			TestTrue(TEXT("Rejected output contains no item identity"), Result.ItemId.IsNone());
		}
	}
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridClean061ReferentialIntegrityTest,
	"Grimrock.RPG.ARM.CLEAN06_1.ReferentialIntegrity",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridClean061ReferentialIntegrityTest::RunTest(const FString&)
{
	Clean061::FFixture F = Clean061::Make();
	TArray<FString> Errors;
	F.System->ItemDefinitions.Add(F.Sword);
	TestFalse(TEXT("Duplicate ItemId rejected"), F.System->Validate(Errors));
	F.System->ItemDefinitions.Pop();

	Errors.Reset();
	F.Shield->ArchetypeId = TEXT("ARM999");
	TestFalse(TEXT("Unknown ARM rejected"), F.System->Validate(Errors));
	F.Shield->ArchetypeId = TEXT("ARM075");

	Errors.Reset();
	F.System->WeaponCatalogue->Archetypes[0].ArchetypeId = TEXT("ARM014");
	TestFalse(TEXT("Duplicate ARM rejected"), F.System->Validate(Errors));
	F.System->WeaponCatalogue->Archetypes[0].ArchetypeId = TEXT("ARM001");

	Errors.Reset();
	F.System->WeaponVisualCatalogue->ArchetypeBindings[0].VisualId = TEXT("MissingVisual");
	TestFalse(TEXT("Unknown visual reference rejected"), F.System->Validate(Errors));
	F.System->WeaponVisualCatalogue->ArchetypeBindings[0].VisualId = TEXT("CommonSilhouette");

	Errors.Reset();
	F.System->WeaponCatalogue->Archetypes[13].Actions[0].ActionId = TEXT("NotInCatalogue");
	TestFalse(TEXT("Action foreign key rejected"), F.System->Validate(Errors));
	F.System->WeaponCatalogue->Archetypes[13].Actions[0].ActionId = TEXT("BasicStrike");

	Errors.Reset();
	F.System->WeaponCatalogue->Archetypes[74].DamageDiceN1.bEnabled = true;
	TestFalse(TEXT("Fake shield offensive profile rejected"), F.System->Validate(Errors));
	F.System->WeaponCatalogue->Archetypes[74].DamageDiceN1.bEnabled = false;
	Errors.Reset();
	TestTrue(TEXT("Restored fixture remains consistent"), F.System->Validate(Errors));
	return true;
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridClean062IBoundActionResolutionTest,
	"Grimrock.RPG.ARM.CLEAN06_2.Canonical.SingleBoundActionResolver",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridClean062IBoundActionResolutionTest::RunTest(const FString&)
{
	const Clean061::FFixture F = Clean061::Make();
	TStrongObjectPtr<UGridItemSubsystem> Subsystem(
		NewObject<UGridItemSubsystem>(F.GameInstance.Get()));
	FGridResolvedBoundAction Out;
	TestFalse(TEXT("Unconfigured subsystem refuses actions"),
		Subsystem->ResolveBoundAction(TEXT("TestSword"), 20, TEXT("BasicStrike"), Out));
	TestEqual(TEXT("Unconfigured error is explicit"), Out.Error,
		EGridBoundActionError::RegistryNotConfigured);

	TArray<FString> Errors;
	if (!TestTrue(TEXT("Canonical registry is installed exactly once"),
		Subsystem->RegisterItemSystem(F.System, Errors)))
	{
		return false;
	}
	if (!TestTrue(TEXT("Sword N20 bound action resolved"),
		Subsystem->ResolveBoundAction(TEXT("TestSword"), 20, TEXT("BasicStrike"), Out)))
	{
		return false;
	}
	TestEqual(TEXT("ItemId stays with source"), Out.ItemId, FName(TEXT("TestSword")));
	TestEqual(TEXT("Level stays with source"), Out.ItemLevel, 20);
	TestEqual(TEXT("ActionId is exact"), Out.Action.ActionId, FName(TEXT("BasicStrike")));
	TestEqual(TEXT("Presentation ID is authored"), Out.Presentation.PresentationId,
		FName(TEXT("BasicMotion")));
	TestEqual(TEXT("No action-side duplicate of Sword action points"),
		Out.Action.ManaCost, 0);
	TestTrue(TEXT("Bound action is valid"), Out.IsValid());

	TestFalse(TEXT("Shield does not inherit Sword attack"),
		Subsystem->ResolveBoundAction(TEXT("TestShield"), 20, TEXT("BasicStrike"), Out));
	TestEqual(TEXT("Shield has no action binding"), Out.Error,
		EGridBoundActionError::ActionNotBound);
	TestTrue(TEXT("Failure clears previous output action identity"), Out.ActionId.IsNone());
	TestTrue(TEXT("Failure clears previous output presentation identity"), Out.PresentationId.IsNone());

	TestFalse(TEXT("Ammo cannot borrow any action"),
		Subsystem->ResolveBoundAction(TEXT("TestArrow"), 0, TEXT("BasicStrike"), Out));
	TestEqual(TEXT("Ammo has no bound actions"), Out.Error,
		EGridBoundActionError::ActionNotBound);

	TestFalse(TEXT("Unknown action ID does not fall back"),
		Subsystem->ResolveBoundAction(TEXT("TestSword"), 1, TEXT("UnknownAction"), Out));
	TestEqual(TEXT("No unknown ActionId lookup"), Out.Error,
		EGridBoundActionError::ActionNotBound);

	TestFalse(TEXT("Invalid ItemLevel is rejected"),
		Subsystem->ResolveBoundAction(TEXT("TestSword"), 21, TEXT("BasicStrike"), Out));
	TestEqual(TEXT("Bad level fails at item resolver"), Out.Error,
		EGridBoundActionError::ItemResolutionFailed);
	TestEqual(TEXT("Specific item error survives"), Out.ItemError,
		EGridItemResolveError::InvalidItemLevel);

	TestFalse(TEXT("Unknown ItemId is rejected"),
		Subsystem->ResolveBoundAction(TEXT("MissingSword"), 1, TEXT("BasicStrike"), Out));
	TestEqual(TEXT("Unknown ItemId is explicit"), Out.ItemError,
		EGridItemResolveError::UnknownItemId);

	TestTrue(TEXT("Potion usage has its own explicitly bound action"),
		Subsystem->ResolveBoundAction(TEXT("TestPotion"), 0, TEXT("BasicStrike"), Out));
	TestEqual(TEXT("Potion is the source"), Out.ItemId, FName(TEXT("TestPotion")));
	TestEqual(TEXT("Potion presentation is shared by ID only"), Out.PresentationId,
		FName(TEXT("BasicMotion")));
	return true;
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridClean062NLiveVisualReferencesTest,
	"Grimrock.RPG.ARM.CLEAN06_2.Canonical.LiveArmamentVisualReferences",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridClean062NLiveVisualReferencesTest::RunTest(const FString&)
{
	const Clean061::FFixture F = Clean061::Make();
	const int32 UnusedRemoved = F.System->WeaponVisualCatalogue->ArchetypeBindings.RemoveAll(
		[](const FGridWeaponVisualBinding& Binding)
		{
			return Binding.ArchetypeId != FName(TEXT("ARM014")) &&
				Binding.ArchetypeId != FName(TEXT("ARM075"));
		});
	TestEqual(TEXT("Fixture removes exactly 80 unreferenced ARM visual bindings"),
		UnusedRemoved, 80);
	TArray<FString> Errors;
	TestTrue(TEXT("82 valid numeric ARM with only two concrete visuals are allowed"),
		F.System->Validate(Errors));

	const int32 LiveRemoved = F.System->WeaponVisualCatalogue->ArchetypeBindings.RemoveAll(
		[](const FGridWeaponVisualBinding& Binding)
		{
			return Binding.ArchetypeId == FName(TEXT("ARM075"));
		});
	TestEqual(TEXT("One active shield binding removed"), LiveRemoved, 1);
	Errors.Reset();
	TestFalse(TEXT("A concrete shield with no visual is still invalid"),
		F.System->Validate(Errors));
	TestTrue(TEXT("Missing live visual reports an error"), Errors.Num() > 0);
	return UnusedRemoved == 80 && LiveRemoved == 1;
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridClean062RArmSemanticGateTest,
	"Grimrock.RPG.ARM.CLEAN06_2.Canonical.ActiveArmamentSemanticGate",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridClean062RArmSemanticGateTest::RunTest(const FString&)
{
	Clean061::FFixture F = Clean061::Make();
	const FGridWeaponArchetype* Source =
		F.System->WeaponCatalogue->Find(TEXT("ARM014"));
	if (!TestNotNull(TEXT("ARM014 real linked slot of fixture"), Source))
	{
		return false;
	}
	FGridWeaponArchetype* Active = F.System->WeaponCatalogue->Archetypes.FindByPredicate(
		[](const FGridWeaponArchetype& Row) { return Row.ArchetypeId == TEXT("ARM014"); });
	FGridWeaponArchetype* Unused = F.System->WeaponCatalogue->Archetypes.FindByPredicate(
		[](const FGridWeaponArchetype& Row) { return Row.ArchetypeId == TEXT("ARM060"); });
	if (!TestNotNull(TEXT("ARM014 mutable fixture"), Active) ||
		!TestNotNull(TEXT("ARM060 numeric-only archetype"), Unused))
	{
		return false;
	}
	TArray<FString> Errors;
	TestTrue(TEXT("Fully authoried fixture has a valid registry"), F.System->Validate(Errors));

	Unused->bHandAndKindProven = false;
	Errors.Reset();
	TestTrue(TEXT("Unreferenced 60th numeric ARM needs no guessed hands"),
		F.System->Validate(Errors));

	Active->bHandAndKindProven = false;
	Errors.Reset();
	TestFalse(TEXT("Concrete ARM014 cannot enter registry with unproven hand policy"),
		F.System->Validate(Errors));
	TestTrue(TEXT("Unproven active item returns a rejection reason"), Errors.Num() > 0);

	Active->bHandAndKindProven = true;
	Errors.Reset();
	TestTrue(TEXT("Restored active semantics are valid"), F.System->Validate(Errors));
	return true;
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridClean062TAttackReadinessGate,
	"Grimrock.RPG.ARM.CLEAN06_2.Canonical.ActiveWeaponAttackReadinessGate",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridClean062TAttackReadinessGate::RunTest(const FString&)
{
	const Clean061::FFixture F = Clean061::Make();
	FGridWeaponArchetype* Sword = F.System->WeaponCatalogue->Archetypes.FindByPredicate(
		[](const FGridWeaponArchetype& Row) { return Row.ArchetypeId == TEXT("ARM014"); });
	if (!TestNotNull(TEXT("Concrete ARM014 candidate"), Sword))
	{
		return false;
	}
	TArray<FString> Errors;
	TestTrue(TEXT("Complete source-hand/action fixture is valid"), F.System->Validate(Errors));

	TStrongObjectPtr<UGridItemSubsystem> Resolver(
		NewObject<UGridItemSubsystem>(F.GameInstance.Get()));
	if (!TestTrue(TEXT("Ready registry can be installed"),
		Resolver->RegisterItemSystem(F.System, Errors)))
	{
		return false;
	}
	FGridResolvedItem Resolved;
	TestTrue(TEXT("Sword with real action resolves"),
		Resolver->ResolveItem(TEXT("TestSword"), 1, Resolved));

	const TArray<EGridEquipmentSlot> RealAttackSlots = Sword->AttackSourceSlots;
	Sword->AttackSourceSlots.Reset();
	Errors.Reset();
	TestFalse(TEXT("A live offensive ARM cannot have zero attack-source hands"),
		F.System->Validate(Errors));
	TestFalse(TEXT("Runtime resolver fails closed after losing source hands"),
		Resolver->ResolveItem(TEXT("TestSword"), 1, Resolved));
	TestEqual(TEXT("Missing attack source has a precise item error"),
		Resolved.Error, EGridItemResolveError::InvalidArchetype);
	Sword->AttackSourceSlots = RealAttackSlots;

	const TArray<FGridItemActionBinding> RealActions = Sword->Actions;
	Sword->Actions.Reset();
	Errors.Reset();
	TestFalse(TEXT("A live offensive ARM cannot have an unbound attack"),
		F.System->Validate(Errors));
	TestFalse(TEXT("Resolver cannot invent an action when bindings are missing"),
		Resolver->ResolveItem(TEXT("TestSword"), 1, Resolved));
	Sword->Actions = RealActions;

	const EGridActionKind RealKind = F.System->ActionCatalogue->Actions[0].Kind;
	F.System->ActionCatalogue->Actions[0].Kind = EGridActionKind::Defend;
	Errors.Reset();
	TestFalse(TEXT("An action classified Defend cannot satisfy attack readiness"),
		F.System->Validate(Errors));
	TestFalse(TEXT("Resolver cannot use a non-attack as a weapon attack"),
		Resolver->ResolveItem(TEXT("TestSword"), 1, Resolved));
	F.System->ActionCatalogue->Actions[0].Kind = RealKind;

	Errors.Reset();
	TestTrue(TEXT("Restored real attack, source hand and binding validate"),
		F.System->Validate(Errors));
	TestTrue(TEXT("Restored weapon resolves again"),
		Resolver->ResolveItem(TEXT("TestSword"), 1, Resolved));
	TestTrue(TEXT("A passive shield still needs no attack action"),
		Resolver->ResolveItem(TEXT("TestShield"), 1, Resolved));
	return true;
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridClean062ABBoundHandAttackTest,
	"Grimrock.RPG.ARM.CLEAN06_2.Canonical.AuthorizedAttackSourceHandResolver",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridClean062ABBoundHandAttackTest::RunTest(const FString&)
{
	const Clean061::FFixture F = Clean061::Make();
	TStrongObjectPtr<UGridItemSubsystem> Resolver(
		NewObject<UGridItemSubsystem>(F.GameInstance.Get()));
	FGridResolvedBoundAction Out;
	TestFalse(TEXT("Unconfigured item system cannot authorize hand attacks"),
		Resolver->ResolveBoundAttackForHand(
			TEXT("TestSword"), 20, TEXT("BasicStrike"), EGridEquipmentSlot::MainHand, Out));
	TestEqual(TEXT("Explicit unconfigured guard"), Out.Error,
		EGridBoundActionError::RegistryNotConfigured);

	TArray<FString> Errors;
	if (!TestTrue(TEXT("Valid canonical fixture registered"),
		Resolver->RegisterItemSystem(F.System, Errors)))
	{
		return false;
	}
	TestTrue(TEXT("Sword ARM014 attacks from authored MainHand source"),
		Resolver->ResolveBoundAttackForHand(
			TEXT("TestSword"), 20, TEXT("BasicStrike"), EGridEquipmentSlot::MainHand, Out));
	TestEqual(TEXT("Actual attack name"), Out.ActionId, FName(TEXT("BasicStrike")));
	TestEqual(TEXT("Real authored presentation link"), Out.PresentationId,
		FName(TEXT("BasicMotion")));
	TestEqual(TEXT("Attack resolves at item N20"), Out.ItemLevel, 20);
	TestEqual(TEXT("Only Attack kind accepted"), Out.Action.Kind,
		EGridActionKind::Attack);

	TestFalse(TEXT("MainHand sword cannot attack from OffHand"),
		Resolver->ResolveBoundAttackForHand(
			TEXT("TestSword"), 20, TEXT("BasicStrike"), EGridEquipmentSlot::OffHand, Out));
	TestEqual(TEXT("OffHand missing source is not a fallback"),
		Out.Error, EGridBoundActionError::AttackSourceNotAuthorized);
	TestTrue(TEXT("Failed action clears previous identity"), Out.ActionId.IsNone());

	FGridWeaponArchetype* Sword = F.System->WeaponCatalogue->Archetypes.FindByPredicate(
		[](const FGridWeaponArchetype& Arm)
		{
			return Arm.ArchetypeId == FName(TEXT("ARM014"));
		});
	if (!TestNotNull(TEXT("ARM014 fixture entry"), Sword)) { return false; }
	Sword->HandPolicy = EGridHandPolicy::EitherHand;
	FGridResolvedItem SwordView;
	TestTrue(TEXT("Wide equip policy resolves without implicit attacks"),
		Resolver->ResolveItem(TEXT("TestSword"), 20, SwordView));
	TestTrue(TEXT("Widened equip actually permits OffHand"),
		SwordView.Weapon.CanEquipInHand(EGridEquipmentSlot::OffHand));
	TestFalse(TEXT("An equippable OffHand cannot gain an unlisted attack source"),
		Resolver->ResolveBoundAttackForHand(
			TEXT("TestSword"), 20, TEXT("BasicStrike"), EGridEquipmentSlot::OffHand, Out));
	TestEqual(TEXT("Widened equip still has no OffHand attack"),
		Out.Error, EGridBoundActionError::AttackSourceNotAuthorized);
	Sword->HandPolicy = EGridHandPolicy::MainHand;

	TestFalse(TEXT("Passive shield does not acquire an offensive attack"),
		Resolver->ResolveBoundAttackForHand(
			TEXT("TestShield"), 20, TEXT("BasicStrike"), EGridEquipmentSlot::OffHand, Out));
	TestEqual(TEXT("Passive equipment has no attack source"),
		Out.Error, EGridBoundActionError::AttackSourceNotAuthorized);
	TestFalse(TEXT("Consumable cannot borrow equipment-hand attack source"),
		Resolver->ResolveBoundAttackForHand(
			TEXT("TestPotion"), 0, TEXT("BasicStrike"), EGridEquipmentSlot::MainHand, Out));
	TestEqual(TEXT("Non-armament has no attack source"), Out.Error,
		EGridBoundActionError::AttackSourceNotAuthorized);

	TestFalse(TEXT("Unknown ActionId does not fall back to another attack"),
		Resolver->ResolveBoundAttackForHand(
			TEXT("TestSword"), 1, TEXT("UnknownAttack"), EGridEquipmentSlot::MainHand, Out));
	TestEqual(TEXT("Unknown action remains unbound"), Out.Error,
		EGridBoundActionError::ActionNotBound);

	TestFalse(TEXT("Out-of-range level cannot authorize an attack"),
		Resolver->ResolveBoundAttackForHand(
			TEXT("TestSword"), 21, TEXT("BasicStrike"), EGridEquipmentSlot::MainHand, Out));
	TestEqual(TEXT("Item-level check is preserved"), Out.Error,
		EGridBoundActionError::ItemResolutionFailed);
	TestEqual(TEXT("Actual item-level error is available"), Out.ItemError,
		EGridItemResolveError::InvalidItemLevel);

	FGridAction Defense;
	Defense.ActionId = TEXT("TestGuard");
	Defense.Kind = EGridActionKind::Defend;
	F.System->ActionCatalogue->Actions.Add(Defense);
	FGridItemActionBinding DefenseBinding;
	DefenseBinding.ActionId = Defense.ActionId;
	DefenseBinding.PresentationId = TEXT("BasicMotion");
	Sword->Actions.Add(DefenseBinding);
	TestFalse(TEXT("A bound Defend action is never executable as Attack"),
		Resolver->ResolveBoundAttackForHand(
			TEXT("TestSword"), 1, TEXT("TestGuard"), EGridEquipmentSlot::MainHand, Out));
	TestEqual(TEXT("Wrong kind has a distinct rejection reason"), Out.Error,
		EGridBoundActionError::ActionIsNotAttack);
	TestTrue(TEXT("Rejected wrong action kind clears its identity"), Out.ActionId.IsNone());

	F.System->ActionPresentationCatalogue->Presentations.Reset();
	TestFalse(TEXT("Missing presentation is never invented"),
		Resolver->ResolveBoundAttackForHand(
			TEXT("TestSword"), 1, TEXT("BasicStrike"), EGridEquipmentSlot::MainHand, Out));
	TestEqual(TEXT("Missing presentation is reported verbatim"), Out.Error,
		EGridBoundActionError::PresentationDefinitionMissing);
	return true;
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridClean062ACProjectileReadModelTest,
	"Grimrock.RPG.ARM.CLEAN06_2.Canonical.SingleProjectilePhysicsVisualResolver",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridClean062ACProjectileReadModelTest::RunTest(const FString&)
{
	const Clean061::FFixture F = Clean061::Make();
	FGridWeaponArchetype* Sword = F.System->WeaponCatalogue->Archetypes.FindByPredicate(
		[](const FGridWeaponArchetype& Entry)
		{
			return Entry.ArchetypeId == FName(TEXT("ARM014"));
		});
	if (!TestNotNull(TEXT("Live ARM014 fixture archetype"), Sword))
	{
		return false;
	}
	Sword->Projectile.bEnabled = true;
	Sword->Projectile.InitialSpeed = 1800.0f;
	Sword->Projectile.Arc = 0.08f;
	Sword->Projectile.FlightLifetime = 5.0f;
	Sword->Projectile.ImpactDropOffset = 12.0f;

	FGridWeaponVisual Visual;
	Visual.VisualId = TEXT("SwordFlightVisual");
	const FString ProjectilePath(TEXT("/Game/Tests/ARM062/TestSwordProjectile.TestSwordProjectile"));
	Visual.ProjectileMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(ProjectilePath));
	Visual.ProjectileAppearance.bEnabled = true;
	Visual.ProjectileAppearance.Mode = EGridProjectileVisualMode::Spin;
	Visual.ProjectileAppearance.SpinDegreesPerSecond = 720.0f;
	F.System->WeaponVisualCatalogue->VisualProfiles.Add(Visual);
	for (FGridWeaponVisualBinding& Binding :
		F.System->WeaponVisualCatalogue->ArchetypeBindings)
	{
		if (Binding.ArchetypeId == FName(TEXT("ARM014")))
		{
			Binding.VisualId = Visual.VisualId;
		}
	}
	TArray<FString> Errors;
	if (!TestTrue(TEXT("A dedicated visible flying sword is a complete canonical registry"),
		F.System->Validate(Errors)))
	{
		return false;
	}
	TStrongObjectPtr<UGridItemSubsystem> Resolver(
		NewObject<UGridItemSubsystem>(F.GameInstance.Get()));
	if (!TestTrue(TEXT("Register fully configured synthetic projectile item"),
		Resolver->RegisterItemSystem(F.System, Errors)))
	{
		return false;
	}
	FGridResolvedItem Out;
	if (!TestTrue(TEXT("One item lookup resolves numeric AND visual projectile data"),
		Resolver->ResolveItem(TEXT("TestSword"), 20, Out)))
	{
		return false;
	}
	TestTrue(TEXT("Projectile presentation is enabled"), Out.ProjectileAppearance.bEnabled);
	TestTrue(TEXT("Projectile physics is enabled"), Out.Weapon.Projectile.bEnabled);
	TestEqual(TEXT("Physics speed from numeric catalogue"), Out.Weapon.Projectile.InitialSpeed, 1800.0f);
	TestEqual(TEXT("Physics impact drop offset"), Out.Weapon.Projectile.ImpactDropOffset, 12.0f);
	TestEqual(TEXT("Visual projectile soft path is identical"), Out.ProjectileMesh.ToSoftObjectPath().ToString(), ProjectilePath);
	TestEqual(TEXT("Visual spin remains independent of launch speed"),
		Out.ProjectileAppearance.SpinDegreesPerSecond, 720.0f);
	TestEqual(TEXT("Visual mode from authored catalogue"),
		Out.ProjectileAppearance.Mode, EGridProjectileVisualMode::Spin);

	FGridWeaponVisual* MutableVisual =
		F.System->WeaponVisualCatalogue->VisualProfiles.FindByPredicate(
			[](const FGridWeaponVisual& Entry)
			{
				return Entry.VisualId == FName(TEXT("SwordFlightVisual"));
			});
	if (!TestNotNull(TEXT("Unique projectile visual"), MutableVisual))
	{
		return false;
	}
	MutableVisual->ProjectileAppearance.bEnabled = false;
	Errors.Reset();
	TestFalse(TEXT("A real projectile with absent visual fails root validation"),
		F.System->Validate(Errors));
	TestFalse(TEXT("Resolver cannot return incomplete projectile visual"),
		Resolver->ResolveItem(TEXT("TestSword"), 20, Out));
	TestEqual(TEXT("Exact projectile consistency rejection"), Out.Error,
		EGridItemResolveError::IncompleteProjectileVisual);
	TestTrue(TEXT("Failed resolution clears former item identity"), Out.ItemId.IsNone());
	MutableVisual->ProjectileAppearance.bEnabled = true;

	MutableVisual->ProjectileMesh.Reset();
	Errors.Reset();
	TestFalse(TEXT("Enabled projectile without mesh fails root validation"),
		F.System->Validate(Errors));
	TestFalse(TEXT("Resolver cannot show missing projectile mesh"),
		Resolver->ResolveItem(TEXT("TestSword"), 20, Out));
	TestEqual(TEXT("Mesh mismatch is explicit"), Out.Error,
		EGridItemResolveError::IncompleteProjectileVisual);
	MutableVisual->ProjectileMesh =
		TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(ProjectilePath));

	Sword->Projectile.bEnabled = false;
	Errors.Reset();
	TestFalse(TEXT("Visual projectile without physical policy is not ready"),
		F.System->Validate(Errors));
	TestFalse(TEXT("Resolver refuses visual-only fake projectile"),
		Resolver->ResolveItem(TEXT("TestSword"), 20, Out));
	TestEqual(TEXT("Physical/visual mismatch is explicit"), Out.Error,
		EGridItemResolveError::IncompleteProjectileVisual);
	Sword->Projectile.bEnabled = true;

	Errors.Reset();
	TestTrue(TEXT("Restored physics/visual registry is valid"), F.System->Validate(Errors));
	TestTrue(TEXT("Restored projectile resolves"),
		Resolver->ResolveItem(TEXT("TestSword"), 20, Out));
	TestTrue(TEXT("Passive shield still resolves without projectile"),
		Resolver->ResolveItem(TEXT("TestShield"), 1, Out));
	TestFalse(TEXT("Shield has no fake projectile"), Out.ProjectileAppearance.bEnabled);
	TestTrue(TEXT("Shield has no projectile mesh"), Out.ProjectileMesh.IsNull());
	return true;
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridClean062AFInstanceArmorReserve,
	"Grimrock.RPG.ARM.CLEAN06_2.Canonical.InstancedArmorReserveSingleRegistry",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridClean062AFInstanceArmorReserve::RunTest(const FString&)
{
	const Clean061::FFixture F = Clean061::Make();
	TStrongObjectPtr<UGridItemSubsystem> Resolver(
		NewObject<UGridItemSubsystem>(F.GameInstance.Get()));

	FGridItemInstance Shield;
	Shield.RuntimeObjectId = FGuid(6, 2, 1, 99);
	Shield.ItemDefinitionId = TEXT("TestShield");
	Shield.ItemLevel = 20;
	Shield.Quantity = 1;
	Shield.OwnerType = EGridItemOwnerType::EquipmentSlot;
	Shield.EquipmentSlot = EGridEquipmentSlot::OffHand;
	Shield.AbsorbedEquipmentPhysicalArmor = 2;
	Shield.AbsorbedEquipmentMagicalArmor = 1;

	FGridArmorReserveView View;
	TestFalse(TEXT("No registry: armor is not guessed from saved snapshots"),
		Resolver->ResolveArmorReserveForInstance(Shield, View));
	TestEqual(TEXT("Unconfigured output must be empty"), View.RemainingPhysicalArmor, 0);

	TArray<FString> Errors;
	if (!TestTrue(TEXT("One canonical source registry registered"),
		Resolver->RegisterItemSystem(F.System, Errors)))
	{
		return false;
	}
	if (!TestTrue(TEXT("Resolve true N20 shield with its own armor depletion"),
		Resolver->ResolveArmorReserveForInstance(Shield, View)))
	{
		return false;
	}
	TestEqual(TEXT("Catalog nominal physical shield"), View.NominalPhysicalArmor, 3);
	TestEqual(TEXT("Saved spent physical shield"), View.SpentPhysicalArmor, 2);
	TestEqual(TEXT("No refill: one physical point remains"), View.RemainingPhysicalArmor, 1);
	TestEqual(TEXT("No fabricated magical protection"), View.NominalMagicalArmor, 0);
	TestEqual(TEXT("Historical magical depletion stays recorded"), View.SpentMagicalArmor, 1);
	TestEqual(TEXT("Magical reserve is already exhausted"), View.RemainingMagicalArmor, 0);

	// This is a pure read: changing the persisted owner/hand must not recharge.
	Shield.OwnerType = EGridItemOwnerType::CharacterInventory;
	Shield.EquipmentSlot = EGridEquipmentSlot::None;
	TestTrue(TEXT("Moving shield to bag preserves armor debt"),
		Resolver->ResolveArmorReserveForInstance(Shield, View));
	TestEqual(TEXT("Shield reserve is unchanged in bag"), View.RemainingPhysicalArmor, 1);
	TestEqual(TEXT("Shield debt is unchanged in bag"), View.SpentPhysicalArmor, 2);

	Shield.AbsorbedEquipmentPhysicalArmor = 7;
	TestTrue(TEXT("Overdepletion does not rewrite a saved instance"),
		Resolver->ResolveArmorReserveForInstance(Shield, View));
	TestEqual(TEXT("Overdepleted shield cannot regain any armor"), View.RemainingPhysicalArmor, 0);
	TestEqual(TEXT("Spent value is not silently truncated"), View.SpentPhysicalArmor, 7);
	TestEqual(TEXT("Original persisted item is untouched"), Shield.AbsorbedEquipmentPhysicalArmor, 7);

	Shield.ItemLevel = 0;
	TestFalse(TEXT("Legacy level zero cannot become N1"),
		Resolver->ResolveArmorReserveForInstance(Shield, View));
	TestEqual(TEXT("Failure clears previous physical debt"), View.SpentPhysicalArmor, 0);
	Shield.ItemLevel = 20;

	Shield.AbsorbedEquipmentMagicalArmor = -1;
	TestFalse(TEXT("Invalid negative magical debt rejected"),
		Resolver->ResolveArmorReserveForInstance(Shield, View));
	TestEqual(TEXT("Invalid state has no remaining armor"), View.RemainingPhysicalArmor, 0);
	Shield.AbsorbedEquipmentMagicalArmor = 0;

	Shield.ItemDefinitionId = TEXT("TestArrow");
	TestFalse(TEXT("Ammo never has armor resolved as a weapon"),
		Resolver->ResolveArmorReserveForInstance(Shield, View));
	Shield.ItemDefinitionId = TEXT("TestPotion");
	TestFalse(TEXT("Consumable never has an armament reserve"),
		Resolver->ResolveArmorReserveForInstance(Shield, View));
	Shield.ItemDefinitionId = TEXT("UnknownARM");
	TestFalse(TEXT("Unknown ARM never falls back to a legacy catalogue"),
		Resolver->ResolveArmorReserveForInstance(Shield, View));
	Shield.ItemDefinitionId = TEXT("TestShield");

	Shield.RuntimeObjectId.Invalidate();
	TestFalse(TEXT("Item with missing runtime GUID cannot claim reserve"),
		Resolver->ResolveArmorReserveForInstance(Shield, View));
	Shield.RuntimeObjectId = FGuid(6, 2, 1, 99);
	Shield.AbsorbedEquipmentPhysicalArmor = 2;
	TestTrue(TEXT("Recovered instance resolves after rejected reads"),
		Resolver->ResolveArmorReserveForInstance(Shield, View));
	TestEqual(TEXT("Recovery preserves spent reserve"), View.SpentPhysicalArmor, 2);
	TestEqual(TEXT("Recovery returns precisely one armor point"), View.RemainingPhysicalArmor, 1);
	return true;
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridClean062AGEquippedInstanceAttack,
	"Grimrock.RPG.ARM.CLEAN06_2.Canonical.EquippedInstanceAttackIdentity",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridClean062AGEquippedInstanceAttack::RunTest(const FString&)
{
	const Clean061::FFixture F = Clean061::Make();
	TStrongObjectPtr<UGridItemSubsystem> Resolver(
		NewObject<UGridItemSubsystem>(F.GameInstance.Get()));

	FGridItemInstance Instance;
	Instance.RuntimeObjectId = FGuid(2026, 11, 13, 1);
	Instance.ItemDefinitionId = TEXT("TestSword");
	Instance.ItemLevel = 20;
	Instance.Quantity = 1;
	Instance.OwnerType = EGridItemOwnerType::EquipmentSlot;
	Instance.EquipmentSlot = EGridEquipmentSlot::MainHand;
	Instance.OwnerGuid = FGuid(2026, 11, 13, 7);
	Instance.OwnerCharacterIndex = 2;
	const FGuid LiveItemId = Instance.RuntimeObjectId;
	const FGuid LiveCharacterId = Instance.OwnerGuid;
	const int32 LiveCharacterIndex = Instance.OwnerCharacterIndex;
	FGridResolvedBoundAction Out;

	auto Resolve = [&](FName Id, EGridEquipmentSlot Hand,
		FGuid SlotObjectId, FGuid CharacterId, int32 CharacterIndex)
	{
		return Resolver->ResolveAttackFromEquippedInstance(
			Instance, Id, Hand, SlotObjectId, CharacterId, CharacterIndex, Out);
	};

	TestFalse(TEXT("Registry must be configured first"),
		Resolve(TEXT("BasicStrike"), EGridEquipmentSlot::MainHand,
			LiveItemId, LiveCharacterId, LiveCharacterIndex));
	TestEqual(TEXT("Missing registry error"), Out.Error,
		EGridBoundActionError::RegistryNotConfigured);

	TArray<FString> Errors;
	if (!TestTrue(TEXT("Canonical fixture registers successfully"),
		Resolver->RegisterItemSystem(F.System, Errors)))
	{
		return false;
	}
	if (!TestTrue(TEXT("Actual equipped sword N20 can attack from MainHand"),
		Resolve(TEXT("BasicStrike"), EGridEquipmentSlot::MainHand,
			LiveItemId, LiveCharacterId, LiveCharacterIndex)))
	{
		return false;
	}
	TestEqual(TEXT("Real authored action"), Out.ActionId,
		FName(TEXT("BasicStrike")));
	TestEqual(TEXT("Real authored presentation"), Out.PresentationId,
		FName(TEXT("BasicMotion")));
	TestEqual(TEXT("Source item level, not character level"), Out.ItemLevel, 20);

	TestFalse(TEXT("Stale hotbar GUID cannot borrow another equipped sword"),
		Resolve(TEXT("BasicStrike"), EGridEquipmentSlot::MainHand,
			FGuid(2026, 11, 13, 99), LiveCharacterId, LiveCharacterIndex));
	TestEqual(TEXT("Stale GUID rejection is explicit"), Out.Error,
		EGridBoundActionError::EquipmentSourceMismatch);
	TestTrue(TEXT("Failed action clears preceding successful identity"),
		Out.ActionId.IsNone());

	TestFalse(TEXT("Wrong character GUID cannot execute another character's sword"),
		Resolve(TEXT("BasicStrike"), EGridEquipmentSlot::MainHand,
			LiveItemId, FGuid(2026, 11, 13, 8), LiveCharacterIndex));
	TestEqual(TEXT("Wrong owner GUID rejected"), Out.Error,
		EGridBoundActionError::EquipmentSourceMismatch);

	TestFalse(TEXT("Wrong party character index cannot authorize attack"),
		Resolve(TEXT("BasicStrike"), EGridEquipmentSlot::MainHand,
			LiveItemId, LiveCharacterId, 1));
	TestEqual(TEXT("Wrong owner index rejected"), Out.Error,
		EGridBoundActionError::EquipmentSourceMismatch);

	Instance.OwnerType = EGridItemOwnerType::CharacterInventory;
	TestFalse(TEXT("Bag sword may not attack as if equipped"),
		Resolve(TEXT("BasicStrike"), EGridEquipmentSlot::MainHand,
			LiveItemId, LiveCharacterId, LiveCharacterIndex));
	TestEqual(TEXT("Bag owner explicitly rejected"), Out.Error,
		EGridBoundActionError::EquipmentSourceMismatch);

	Instance.OwnerType = EGridItemOwnerType::Cursor;
	TestFalse(TEXT("Cursor-held sword cannot be used from a slot"),
		Resolve(TEXT("BasicStrike"), EGridEquipmentSlot::MainHand,
			LiveItemId, LiveCharacterId, LiveCharacterIndex));
	Instance.OwnerType = EGridItemOwnerType::EquipmentSlot;

	TestFalse(TEXT("OffHand cannot consume MainHand instance action"),
		Resolve(TEXT("BasicStrike"), EGridEquipmentSlot::OffHand,
			LiveItemId, LiveCharacterId, LiveCharacterIndex));
	TestEqual(TEXT("Requested hand differs from occupied slot"), Out.Error,
		EGridBoundActionError::EquipmentSourceMismatch);

	Instance.EquipmentSlot = EGridEquipmentSlot::OffHand;
	TestFalse(TEXT("True OffHand instance still obeys authored attack-source hands"),
		Resolve(TEXT("BasicStrike"), EGridEquipmentSlot::OffHand,
			LiveItemId, LiveCharacterId, LiveCharacterIndex));
	TestEqual(TEXT("OffHand attack source not invented"), Out.Error,
		EGridBoundActionError::AttackSourceNotAuthorized);
	Instance.EquipmentSlot = EGridEquipmentSlot::MainHand;

	Instance.ItemLevel = 0;
	TestFalse(TEXT("Saved Legacy level 0 cannot become N1"),
		Resolve(TEXT("BasicStrike"), EGridEquipmentSlot::MainHand,
			LiveItemId, LiveCharacterId, LiveCharacterIndex));
	TestEqual(TEXT("Invalid source level is explicit"), Out.Error,
		EGridBoundActionError::InvalidSourceInstance);
	Instance.ItemLevel = 20;

	Instance.RuntimeObjectId.Invalidate();
	TestFalse(TEXT("Missing instance GUID rejected"),
		Resolve(TEXT("BasicStrike"), EGridEquipmentSlot::MainHand,
			LiveItemId, LiveCharacterId, LiveCharacterIndex));
	TestEqual(TEXT("Missing instance identity rejected"), Out.Error,
		EGridBoundActionError::InvalidSourceInstance);
	Instance.RuntimeObjectId = LiveItemId;

	Instance.AbsorbedEquipmentPhysicalArmor = -1;
	TestFalse(TEXT("Invalid persisted negative armor debt rejected"),
		Resolve(TEXT("BasicStrike"), EGridEquipmentSlot::MainHand,
			LiveItemId, LiveCharacterId, LiveCharacterIndex));
	Instance.AbsorbedEquipmentPhysicalArmor = 0;

	TestFalse(TEXT("Unbound action cannot borrow a replacement attack"),
		Resolve(TEXT("UnknownAttack"), EGridEquipmentSlot::MainHand,
			LiveItemId, LiveCharacterId, LiveCharacterIndex));
	TestEqual(TEXT("Unknown ActionId remains unknown"), Out.Error,
		EGridBoundActionError::ActionNotBound);

	Instance.ItemDefinitionId = TEXT("TestShield");
	TestFalse(TEXT("Passive shield cannot borrow offensive binding"),
		Resolve(TEXT("BasicStrike"), EGridEquipmentSlot::MainHand,
			LiveItemId, LiveCharacterId, LiveCharacterIndex));
	TestEqual(TEXT("Shield has no attack source"), Out.Error,
		EGridBoundActionError::AttackSourceNotAuthorized);

	Instance.ItemDefinitionId = TEXT("TestSword");
	TestTrue(TEXT("Restored equipped sword resolves after every refusal"),
		Resolve(TEXT("BasicStrike"), EGridEquipmentSlot::MainHand,
			LiveItemId, LiveCharacterId, LiveCharacterIndex));
	TestEqual(TEXT("Restored action preserved"), Out.ActionId,
		FName(TEXT("BasicStrike")));

	FGridResolvedItem Resolved;
	FGridResolvedBoundAction Shared;
	if (TestTrue(TEXT("Single lookup returns both equipped projections"),
		Resolver->ResolveEquippedAttack(Instance, TEXT("BasicStrike"), EGridEquipmentSlot::MainHand,
			LiveItemId, LiveCharacterId, LiveCharacterIndex, Resolved, Shared)))
	{
		TestTrue(TEXT("Resolved item matches physical identity and level"),
			Resolved.IsValid() && Resolved.ItemId == Instance.ItemDefinitionId && Resolved.ItemLevel == 20);
		TestTrue(TEXT("Action projection equals existing public API"),
			FGridResolvedBoundAction::StaticStruct()->CompareScriptStruct(&Out, &Shared, 0));
		FGridResolvedItem Expected;
		if (TestTrue(TEXT("Canonical physical read succeeds"), Resolver->ResolvePhysicalItem(Instance, Expected)))
		{
			TestTrue(TEXT("Item projection equals canonical physical read"),
				FGridResolvedItem::StaticStruct()->CompareScriptStruct(&Expected, &Resolved, 0));
		}
	}
	TestFalse(TEXT("Both-output API rejects stale equipped GUID"),
		Resolver->ResolveEquippedAttack(Instance, TEXT("BasicStrike"), EGridEquipmentSlot::MainHand,
			FGuid(2026, 11, 13, 99), LiveCharacterId, LiveCharacterIndex, Resolved, Shared));
	TestEqual(TEXT("Both-output API retains exact rejection"), Shared.Error, EGridBoundActionError::EquipmentSourceMismatch);
	TestFalse(TEXT("Rejected source clears resolved item"), Resolved.IsValid());
	TestFalse(TEXT("Rejected source clears bound action"), Shared.IsValid());
	TestTrue(TEXT("Both-output API recovers"),
		Resolver->ResolveEquippedAttack(Instance, TEXT("BasicStrike"), EGridEquipmentSlot::MainHand,
			LiveItemId, LiveCharacterId, LiveCharacterIndex, Resolved, Shared));
	TestFalse(TEXT("Unbound action clears both outputs"),
		Resolver->ResolveEquippedAttack(Instance, TEXT("UnknownAttack"), EGridEquipmentSlot::MainHand,
			LiveItemId, LiveCharacterId, LiveCharacterIndex, Resolved, Shared));
	TestEqual(TEXT("Unbound error preserved"), Shared.Error, EGridBoundActionError::ActionNotBound);
	TestFalse(TEXT("Unbound action does not expose stale item"), Resolved.IsValid());

	if (!TestTrue(TEXT("Canonical item resolves for same-operation projection"),
		Resolver->ResolvePhysicalItem(Instance, Resolved)))
	{
		return false;
	}
	const auto Project = [&](const FGridResolvedItem& Item, FGuid SlotId, FName ActionId)
	{
		return Resolver->ProjectEquippedAttack(Instance, Item, ActionId,
			EGridEquipmentSlot::MainHand, SlotId, LiveCharacterId, LiveCharacterIndex, Shared);
	};
	if (TestTrue(TEXT("Existing canonical snapshot projects equipped attack"),
		Project(Resolved, LiveItemId, TEXT("BasicStrike"))))
	{
		TestTrue(TEXT("Projected attack equals direct attack"),
			FGridResolvedBoundAction::StaticStruct()->CompareScriptStruct(&Out, &Shared, 0));
	}
	FGridResolvedItem Wrong = Resolved;
	Wrong.ItemLevel = 19;
	TestFalse(TEXT("Snapshot at a different level is refused"), Project(Wrong, LiveItemId, TEXT("BasicStrike")));
	TestEqual(TEXT("Mismatched snapshot error"), Shared.Error, EGridBoundActionError::ItemResolutionFailed);
	Wrong = Resolved;
	Wrong.ItemId = TEXT("TestShield");
	TestFalse(TEXT("Snapshot for another definition is refused"), Project(Wrong, LiveItemId, TEXT("BasicStrike")));
	TestFalse(TEXT("Mismatched snapshot clears action"), Shared.IsValid());
	TestFalse(TEXT("Snapshot cannot bypass physical GUID gate"),
		Project(Resolved, FGuid(2026, 11, 13, 99), TEXT("BasicStrike")));
	TestEqual(TEXT("Projection retains physical source error"), Shared.Error, EGridBoundActionError::EquipmentSourceMismatch);
	TestFalse(TEXT("Snapshot cannot invent action"), Project(Resolved, LiveItemId, TEXT("UnknownAttack")));
	TestEqual(TEXT("Projection retains unbound error"), Shared.Error, EGridBoundActionError::ActionNotBound);
	TestTrue(TEXT("Valid snapshot recovers"), Project(Resolved, LiveItemId, TEXT("BasicStrike")));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
