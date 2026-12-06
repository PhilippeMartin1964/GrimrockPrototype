#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "GridCanonicalLootTestScope.h"
#include "../Runtime/GridPartyTransactionScope.h"
#include "Tests/GridCanonicalRegistryFixture.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/CanvasPanel.h"
#include "Components/HorizontalBox.h"
#include "Components/Image.h"
#include "Components/InputComponent.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Core/GridDirectionUtils.h"
#include "Core/GridLevelAsset.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "InputCoreTypes.h"
#include "RPG/RPGClassAsset.h"
#include "Runtime/Combat/GridPlayerAttackPresentationComponent.h"
#include "Runtime/Combat/GridCombatTargetingMarkers.h"
#include "Runtime/Combat/GridCombatModifierResolver.h"
#include "Runtime/Combat/GridDualWieldPolicy.h"
#include "Runtime/Combat/GridTurnManagerComponent.h"
#include "Sound/SoundWave.h"
#include "Runtime/GridLevelRuntimeActor.h"
#include "Runtime/GridEventFeedSubsystem.h"
#include "Runtime/GridPartyInventoryComponent.h"
#include "Runtime/GridThrownItemActor.h"
#include "Runtime/GrimrockPartyPawn.h"
#include "Runtime/GrimrockPlayerController.h"
#include "Runtime/Monsters/GridMonsterActor.h"
#include "Runtime/Monsters/GridMonsterBehaviorComponent.h"
#include "Runtime/Monsters/GridMonsterDefinitionAsset.h"
#include "Runtime/Monsters/GridMonsterMovementComponent.h"
#include "Runtime/Monsters/GridMonsterOccupancySubsystem.h"
#include "UI/GridCombatHudWidget.h"
#include "../Runtime/Combat/GridActionIconReadModel.h"
#include "UI/GridCombatHotbarDragDropOperation.h"
#include "UI/GridInventoryDragDropOperation.h"
#include "UObject/UObjectGlobals.h"

namespace
{
	struct FGridCombatHudTestWorld
	{
		UWorld* World = nullptr;

		FGridCombatHudTestWorld()
		{
			const UWorld::InitializationValues InitializationValues = UWorld::InitializationValues()
																		  .AllowAudioPlayback(false)
																		  .RequiresHitProxies(false)
																		  .CreatePhysicsScene(false)
																		  .CreateNavigation(false)
																		  .CreateAISystem(false)
																		  .ShouldSimulatePhysics(false)
																		  .SetTransactional(false);
			World = UWorld::CreateWorld(EWorldType::Game, false,
				FName(*FString::Printf(TEXT("MON12CombatHud_%s"), *FGuid::NewGuid().ToString(EGuidFormats::Digits))), nullptr, true, ERHIFeatureLevel::Num,
				&InitializationValues);
			if (World && GEngine)
			{
				FWorldContext& Context = GEngine->CreateNewWorldContext(EWorldType::Game);
				Context.SetCurrentWorld(World);
			}
		}

		~FGridCombatHudTestWorld()
		{
			if (!World)
			{
				return;
			}
			World->DestroyWorld(false);
			if (GEngine)
			{
				GEngine->DestroyWorldContext(World);
			}
		}
	};

	FGridCharacterInventoryState MakeHudCharacter(const FGuid& CharacterId, const TCHAR* Name)
	{
		FGridCharacterInventoryState Character;
		Character.CharacterId = CharacterId;
		Character.DisplayName = FText::FromString(Name);
		Character.Resources.CurrentHealth = 20;
		Character.DerivedStats.MaxHealth = 20;
		Character.Resources.CurrentMana = 8;
		Character.DerivedStats.MaxMana = 8;
		Character.InventorySlots.SetNum(4);
		return Character;
	}

	FGridCombatantInitiativeEntry MakeInitiativeEntry(
		const FGuid& Id, int32 CharacterIndex, EGridCombatantSide Side, EGridCombatantTurnState State, const TCHAR* Name)
	{
		FGridCombatantInitiativeEntry Entry;
		Entry.CombatantId = Id;
		Entry.CharacterIndex = CharacterIndex;
		Entry.Side = Side;
		Entry.State = State;
		Entry.DisplayName = FText::FromString(Name);
		Entry.CurrentHealth = 20;
		Entry.MaximumHealth = 20;
		Entry.InitiativeTotal = 30 - FMath::Max(0, CharacterIndex);
		return Entry;
	}

	bool AttachDetailedQuickItem(FGridCanonicalLootTestScope& Registry, UWorld* World,
		FName ItemId, const FGridCombatActionDefinition& Definition)
	{
		return Registry.AttachWithWeights(World, {}, [&](UGridItemSystemAsset& Root)
		{
			auto* Item = NewObject<UGridNonArmamentDefinitionAsset>(&Root);
			Item->ItemId = ItemId;
			Item->DisplayName = Definition.DisplayName;
			Item->MaxStack = 10;
			FGridCanonicalLootTestScope::BindDetailedAction(Root, Item->ActionBindings, Definition);
			Root.ItemDefinitions.Add(Item);
		});
	}

	FGridCombatActionDefinition MakeMON1285DirectSpell()
	{
		FGridCombatActionDefinition Spell;
		Spell.ActionId = TEXT("Spell_MON1285_ArcaneBolt");
		Spell.DisplayName = FText::FromString(TEXT("Trait arcanique"));
		Spell.Description = FText::FromString(TEXT("Un projectile magique contre la première cible axiale."));
		Spell.ActionType = EGridCombatActionType::RangedAttack;
		Spell.SourcePolicy = EGridCombatActionSourcePolicy::Spell;
		Spell.TargetingPolicy = EGridCombatTargetingPolicy::FirstAxialTarget;
		Spell.ResolutionProfile = EGridCombatActionResolutionProfile::Attack;
		Spell.ActionPointCost = 2;
		Spell.ResourceCosts.ManaCost = 3;
		Spell.RangeCells = 2;
		Spell.OffensiveProfile.AttackId = TEXT("Attack_MON1285_ArcaneBolt");
		Spell.OffensiveProfile.AttackDefinition.DamageType = EGridDamageType::Arcane;
		Spell.OffensiveProfile.AttackDefinition.MinDamage = 3;
		Spell.OffensiveProfile.AttackDefinition.MaxDamage = 3;
		Spell.OffensiveProfile.AttackDefinition.AccuracyBonus = 100;
		Spell.OffensiveProfile.DamageScalingAttribute = EGridAttackScalingAttribute::Intelligence;
		Spell.OffensiveProfile.RangeCells = 2;
		return Spell;
	}

	FGridCombatActionDefinition MakeMON1285SelfAbility()
	{
		FGridCombatActionDefinition Ability;
		Ability.ActionId = TEXT("Ability_MON1285_Recovery");
		Ability.DisplayName = FText::FromString(TEXT("Récupération"));
		Ability.Description = FText::FromString(TEXT("Restaure immédiatement une partie de la vitalité."));
		Ability.ActionType = EGridCombatActionType::Ability;
		Ability.SourcePolicy = EGridCombatActionSourcePolicy::Ability;
		Ability.TargetingPolicy = EGridCombatTargetingPolicy::Self;
		Ability.ResolutionProfile = EGridCombatActionResolutionProfile::Effect;
		Ability.ActionPointCost = 1;
		Ability.ResourceCosts.ManaCost = 2;
		Ability.EffectProfile.RestoreHealth = 6;
		return Ability;
	}

	FGridCombatActionDefinition MakeMON1286CellSpell()
	{
		FGridCombatActionDefinition Spell;
		Spell.ActionId = TEXT("Spell_MON1286_CellStrike");
		Spell.DisplayName = FText::FromString(TEXT("Frappe ciblée"));
		Spell.Description = FText::FromString(TEXT("Frappe l'ennemi qui occupe la cellule sélectionnée."));
		Spell.ActionType = EGridCombatActionType::RangedAttack;
		Spell.SourcePolicy = EGridCombatActionSourcePolicy::Spell;
		Spell.TargetingPolicy = EGridCombatTargetingPolicy::Cell;
		Spell.ResolutionProfile = EGridCombatActionResolutionProfile::Attack;
		Spell.ActionPointCost = 2;
		Spell.ResourceCosts.ManaCost = 3;
		Spell.RangeCells = 2;
		Spell.OffensiveProfile.AttackId = TEXT("Attack_MON1286_CellStrike");
		Spell.OffensiveProfile.AttackDefinition.DamageType = EGridDamageType::Arcane;
		Spell.OffensiveProfile.AttackDefinition.MinDamage = 3;
		Spell.OffensiveProfile.AttackDefinition.MaxDamage = 3;
		Spell.OffensiveProfile.AttackDefinition.AccuracyBonus = 100;
		Spell.OffensiveProfile.DamageScalingAttribute = EGridAttackScalingAttribute::Intelligence;
		Spell.OffensiveProfile.RangeCells = 2;
		return Spell;
	}

	FGridCombatActionDefinition MakeMON1286AreaSpell()
	{
		FGridCombatActionDefinition Spell = MakeMON1286CellSpell();
		Spell.ActionId = TEXT("Spell_MON1286_AreaBurst");
		Spell.DisplayName = FText::FromString(TEXT("Explosion arcanique"));
		Spell.TargetingPolicy = EGridCombatTargetingPolicy::Area;
		Spell.AreaRadiusCells = 1;
		Spell.OffensiveProfile.AttackId = TEXT("Attack_MON1286_AreaBurst");
		return Spell;
	}

	bool FindCatalogAction(const UGridTurnManagerComponent* TurnManager, int32 CharacterIndex, FName ActionId, FGridAvailableCombatAction& OutAction)
	{
		OutAction = FGridAvailableCombatAction();
		if (!IsValid(TurnManager))
		{
			return false;
		}
		TArray<FGridAvailableCombatAction> AvailableActions;
		TurnManager->GetAvailableCombatActions(CharacterIndex, AvailableActions);
		const FGridAvailableCombatAction* Match = AvailableActions.FindByPredicate(
			[ActionId](const FGridAvailableCombatAction& Candidate)
			{
				return Candidate.Definition.ActionId == ActionId;
			});
		if (!Match)
		{
			return false;
		}
		OutAction = *Match;
		return true;
	}

	struct FGridCombatHudFixture
	{
		FGridCombatHudTestWorld TestWorld;
		FGridCanonicalLootTestScope SwordRegistry;
		AGridLevelRuntimeActor* Runtime = nullptr;
		AGrimrockPartyPawn* Party = nullptr;
		AGridMonsterActor* Monster = nullptr;
		UGridTurnManagerComponent* TurnManager = nullptr;
		UGridCombatHudWidget* Hud = nullptr;
		FGuid CharacterIds[4] = { FGuid(12, 7, 1, 1), FGuid(12, 7, 1, 2), FGuid(12, 7, 1, 3), FGuid(12, 7, 1, 4) };

		explicit FGridCombatHudFixture(int32 SwordAP = 2)
		{
			if (!TestWorld.World)
			{
				return;
			}

			Runtime = TestWorld.World->SpawnActor<AGridLevelRuntimeActor>();
			UGridLevelAsset* LevelAsset = NewObject<UGridLevelAsset>(Runtime);
			LevelAsset->Width = 3;
			LevelAsset->Height = 3;
			LevelAsset->EnsureCellCount();
			for (FGridLevelCellData& Cell : LevelAsset->Cells)
			{
				Cell.CellType = EGridCellType::Floor;
				Cell.bBlocksOccupancy = false;
			}
			Runtime->LevelAsset = LevelAsset;
			Runtime->CurrentDungeonLevelId = TEXT("MON12_7_Test");

			Party = TestWorld.World->SpawnActor<AGrimrockPartyPawn>();
			Party->LevelRuntimeActor = Runtime;
			Party->CurrentCellX = 1;
			Party->CurrentCellY = 1;
			Party->Facing = EGridEdge::North;
			Party->SetActorLocation(Runtime->GetCellCenterWorld(1, 1, Party->EyeHeight));
			Party->SetActorRotation(FRotator(0.0f, GridDirectionUtils::ToYaw(Party->Facing), 0.0f));

			Party->PartyInventoryComponent->PartyInventoryState.ActiveCharacters = { MakeHudCharacter(CharacterIds[0], TEXT("Elias")),
				MakeHudCharacter(CharacterIds[1], TEXT("Mina")), MakeHudCharacter(CharacterIds[2], TEXT("Orin")),
				MakeHudCharacter(CharacterIds[3], TEXT("Sana")) };
			Party->PartyInventoryComponent->PartyInventoryState.ActiveEquipment.SetNum(4);
			Party->PartyInventoryComponent->InitializeDefaultPartyIfNeeded();

			if (SwordAP > 0)
			{
				if (!SwordRegistry.AttachWithWeights(TestWorld.World, {}, [SwordAP](UGridItemSystemAsset& Root)
				{
					FGridCanonicalLootTestScope::AddWeapon(Root, TEXT("MON12_7_Sword"), TEXT("Attack_MON12_7_Sword"),
						FText::FromString(TEXT("Épée de test")), EGridEquipmentSlot::MainHand,
						EGridPhysicalDamageSubtype::Slashing, EGridAttackScalingAttribute::None, 4, 1, SwordAP);
				})) return;
				FGridItemInstance Weapon;
				Weapon.RuntimeObjectId = FGuid(12, 7, 2, 1);
				Weapon.ItemDefinitionId = TEXT("MON12_7_Sword");
				Weapon.ItemLevel = 1;
				Weapon.Quantity = 1;
				Weapon.OwnerType = EGridItemOwnerType::EquipmentSlot;
				Weapon.OwnerGuid = CharacterIds[0];
				Weapon.OwnerCharacterIndex = 0;
				Weapon.EquipmentSlot = EGridEquipmentSlot::MainHand;
				Party->PartyInventoryComponent->PartyInventoryState.ActiveEquipment[0].MainHand = Weapon;
			}

			UGridMonsterDefinitionAsset* MonsterDefinition = NewObject<UGridMonsterDefinitionAsset>(Runtime);
			MonsterDefinition->MonsterId = TEXT("MON12_7_Rat");
			MonsterDefinition->DisplayName = FText::FromString(TEXT("Rat MON12.7"));
			MonsterDefinition->CategoryId = TEXT("Vermin");
			MonsterDefinition->MaxHealth = 1000;
			MonsterDefinition->Evasion = 0;
			MonsterDefinition->ActionPointsPerTurn = 2;
			Monster = TestWorld.World->SpawnActor<AGridMonsterActor>();
			UGridMonsterOccupancySubsystem* Occupancy = TestWorld.World->GetSubsystem<UGridMonsterOccupancySubsystem>();
			if (Monster && Occupancy)
			{
				Monster->InitializeMonster(MonsterDefinition, FGuid(12, 7, 3, 1), FIntPoint(1, 2), EGridEdge::South);
				Occupancy->RegisterMonster(Monster, FIntPoint(1, 2));

				UGridMonsterMovementComponent* Movement = NewObject<UGridMonsterMovementComponent>(Monster, TEXT("MON12_7_Movement"));
				Movement->bAutoInitialize = false;
				Movement->bInferCellFromActorLocation = false;
				Monster->AddInstanceComponent(Movement);
				Movement->RegisterComponent();

				UGridMonsterBehaviorComponent* Behavior = NewObject<UGridMonsterBehaviorComponent>(Monster, TEXT("MON12_7_Behavior"));
				Behavior->bAutoInitialize = false;
				Monster->AddInstanceComponent(Behavior);
				Behavior->RegisterComponent();
			}

			TurnManager = NewObject<UGridTurnManagerComponent>(Runtime, TEXT("MON12_7_TurnManager"));
			TurnManager->bAutoInitialize = false;
			Runtime->AddInstanceComponent(TurnManager);
			TurnManager->RegisterComponent();
			TurnManager->InitializeTurnManager(Runtime, Party);
			TurnManager->bCombatActive = true;
			TurnManager->CurrentPhase = EGridCombatPhase::PlayerPhase;
			TurnManager->RoundNumber = 1;
			TurnManager->CombatMonsters = { Monster };
			TurnManager->PartyMobilityState.RoundNumber = 1;
			TurnManager->PartyMobilityState.MaximumMobilityActionPoints = 2;
			TurnManager->PartyMobilityState.RemainingMobilityActionPoints = 2;

			for (int32 Index = 0; Index < 4; ++Index)
			{
				FGridPlayerCharacterTurnState State;
				State.CharacterIndex = Index;
				State.CharacterId = CharacterIds[Index];
				State.State = Index == 0 ? EGridCombatantTurnState::Active : EGridCombatantTurnState::Waiting;
				State.MaximumActionPoints = 4;
				State.RemainingActionPoints = Index == 0 ? 4 : 0;
				TurnManager->PlayerCharacterTurnStates.Add(State);
				TurnManager->InitiativeOrder.Add(MakeInitiativeEntry(CharacterIds[Index], Index, EGridCombatantSide::Party, State.State,
					*Party->PartyInventoryComponent->PartyInventoryState.ActiveCharacters[Index].DisplayName.ToString()));
			}
			TurnManager->InitiativeOrder.Add(MakeInitiativeEntry(
				Monster->ResolvePersistenceId(), INDEX_NONE, EGridCombatantSide::Monster, EGridCombatantTurnState::Waiting, TEXT("Rat MON12.7")));
			TurnManager->CurrentInitiativeIndex = 0;

			Hud = CreateWidget<UGridCombatHudWidget>(TestWorld.World, UGridCombatHudWidget::StaticClass());
			if (Hud)
			{
				Hud->InitializeCombatHud(Party, TurnManager);
			}
		}

		bool IsReady() const
		{
			return TestWorld.World && Runtime && Party && Monster && TurnManager && Hud;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridMonsterMON12CombatHudViewModelTest, "Grimrock.Monsters.MON12.CombatHUD.ViewModel",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridMonsterMON12CombatHudViewModelTest::RunTest(const FString& Parameters)
{
	(void)Parameters;

	TArray<FGridPlayerCharacterTurnState> TurnStates;
	for (int32 Index = 0; Index < 4; ++Index)
	{
		FGridPlayerCharacterTurnState& State = TurnStates.AddDefaulted_GetRef();
		State.CharacterIndex = Index;
		State.State = Index == 0 ? EGridCombatantTurnState::Active : EGridCombatantTurnState::Waiting;
		State.MaximumActionPoints = 4;
		State.RemainingActionPoints = 4;
	}
	TArray<FGridCombatHudPartyMemberView> Members;
	FGridCombatHudViewModelBuilder::BuildPartyMembers(4, TurnStates, Members);
	TestEqual(TEXT("Exactly four party panels are projected"), Members.Num(), 4);
	TestTrue(TEXT("The active member is identified"), Members[0].bActive);

	TArray<FGridAvailableCombatAction> Catalog;
	TArray<FGridCombatHotbarBinding> Bindings;
	Bindings.SetNum(FGridCombatHotbarBinding::MinimumSlotCount + 1);
	for (int32 SlotIndex = 0; SlotIndex < Bindings.Num(); ++SlotIndex)
	{
		Bindings[SlotIndex].Reset(SlotIndex);
	}
	for (int32 Index = 0; Index < 3; ++Index)
	{
		FGridAvailableCombatAction& Action = Catalog.AddDefaulted_GetRef();
		Action.Definition.ActionId = *FString::Printf(TEXT("Action_%d"), Index);
		Action.Definition.SourcePolicy = EGridCombatActionSourcePolicy::Universal;
		Action.CurrentActionPointCost = Index + 1;
		Action.bEnabled = Index != 2;
		Action.DisabledReason = Action.bEnabled ? FText::GetEmpty() : FText::FromString(TEXT("PA insuffisants"));
		Bindings[Index].ActionId = Action.Definition.ActionId;
		Bindings[Index].SourcePolicy = EGridCombatActionSourcePolicy::Universal;
	}
	TArray<FGridCombatHudActionView> Actions;
	FGridCombatHudViewModelBuilder::BuildHotbarActions(Bindings, Catalog, Actions);
	TestEqual(TEXT("The view preserves the supplied dynamic action-bar width"), Actions.Num(), FGridCombatHotbarBinding::MinimumSlotCount + 1);
	TestEqual(TEXT("The first slot displays key 1"), Actions[0].ShortcutText.ToString(), FString(TEXT("1")));
	TestEqual(TEXT("Slot 10 displays key 0"), Actions[9].ShortcutText.ToString(), FString(TEXT("0")));
	TestEqual(TEXT("Slot 11 displays apostrophe"), Actions[10].ShortcutText.ToString(), FString(TEXT("'")));
	TestEqual(TEXT("Slot 12 displays caret"), Actions[11].ShortcutText.ToString(), FString(TEXT("^")));
	TestTrue(TEXT("Mouse-only slots have no keyboard label"), Actions[12].ShortcutText.IsEmpty());
	TestTrue(TEXT("An assigned action is resolved from the catalog"), Actions[0].bResolved);
	TestFalse(TEXT("An unassigned slot stays empty"), Actions[9].bHasBinding);
	TestEqual(TEXT("A disabled action keeps its reason"), Actions[2].DisabledReason.ToString(), FString(TEXT("PA insuffisants")));

	FGridPartyMobilityState MobilityState;
	MobilityState.MaximumMobilityActionPoints = 2;
	MobilityState.RemainingMobilityActionPoints = 1;
	const FGridCombatHudMobilityView Mobility = FGridCombatHudViewModelBuilder::BuildMobility(MobilityState);
	TestEqual(TEXT("The shared PAM snapshot is copied"), Mobility.RemainingMobilityActionPoints, 1);

	TArray<FGridInitiativePreviewEntry> Upcoming;
	for (int32 Index = 0; Index < 10; ++Index)
	{
		FGridInitiativePreviewEntry& Preview = Upcoming.AddDefaulted_GetRef();
		Preview.Combatant = MakeInitiativeEntry(FGuid(12, 7, 10, Index + 1), Index, Index % 2 == 0 ? EGridCombatantSide::Party : EGridCombatantSide::Monster,
			Index == 0 ? EGridCombatantTurnState::Active : EGridCombatantTurnState::Waiting, TEXT("Participant"));
		Preview.RoundNumber = Index < 5 ? 1 : 2;
		Preview.ActivationIndex = Index % 5;
		Preview.bIsActive = Index == 0;
		Preview.bStartsNewRound = Index == 5;
		Preview.Combatant.CurrentHealth = Index == 0 ? 7 : 20;
		Preview.Combatant.MaximumHealth = 20;
	}
	TArray<FGridCombatHudInitiativeView> Initiative;
	FGridCombatHudViewModelBuilder::BuildInitiative(Upcoming, Initiative);
	TestEqual(TEXT("At most eight initiative entries are visible"), Initiative.Num(), 8);
	TestTrue(TEXT("The first active combatant is emphasized"), Initiative[0].bActive);
	TestEqual(TEXT("The runtime initiative order is preserved"), Initiative[3].Combatant.CombatantId, Upcoming[3].Combatant.CombatantId);
	TestTrue(TEXT("The projected round boundary is preserved"), Initiative[5].bStartsNewRound);
	TestEqual(TEXT("The projected round number is preserved"), Initiative[5].RoundNumber, 2);
	TestEqual(TEXT("Initiative health percent reflects current health"), Initiative[0].HealthPercent, 0.35f);
	TestEqual(TEXT("Initiative health percent clamps overhealing"), FGridCombatHudViewModelBuilder::CalculateHealthPercent(25, 20), 1.0f);
	TestEqual(TEXT("Initiative health percent rejects invalid maximum"), FGridCombatHudViewModelBuilder::CalculateHealthPercent(7, 0), 0.0f);
	TestEqual(TEXT("Initiative health percent clamps negative health"), FGridCombatHudViewModelBuilder::CalculateHealthPercent(-2, 20), 0.0f);

	UGridCombatHudInitiativeSlotWidget* InitiativeSlot = NewObject<UGridCombatHudInitiativeSlotWidget>();
	InitiativeSlot->ProgressBar_Health = NewObject<UProgressBar>(InitiativeSlot);
	InitiativeSlot->Text_State = NewObject<UTextBlock>(InitiativeSlot);
	InitiativeSlot->InitializeInitiativeSlot(Initiative[0]);
	TestEqual(TEXT("The initiative health bar receives the view percent"), InitiativeSlot->ProgressBar_Health->GetPercent(), 0.35f);
	TestTrue(TEXT("The default health bar fill is visibly red"),
		InitiativeSlot->HealthBarFillColor.R > InitiativeSlot->HealthBarFillColor.G &&
			InitiativeSlot->HealthBarFillColor.R > InitiativeSlot->HealthBarFillColor.B);
	TestEqual(TEXT("The active initiative scale stays compact"), InitiativeSlot->ActiveScale, 1.12f);
	TestEqual(TEXT("Only the active state remains visible"), InitiativeSlot->Text_State->GetText().ToString(), FString(TEXT("ACTIF")));
	InitiativeSlot->InitializeInitiativeSlot(Initiative[1]);
	TestEqual(TEXT("Waiting state labels are hidden"), InitiativeSlot->Text_State->GetVisibility(), ESlateVisibility::Collapsed);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridMonsterMON1271InitiativePreviewTest, "Grimrock.Monsters.MON12.CombatHUD.SlidingInitiative",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridMonsterMON1271InitiativePreviewTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	FGridCombatHudFixture Fixture;
	if (!TestTrue(TEXT("The MON12.7.1 preview fixture is ready"), Fixture.IsReady()))
	{
		return false;
	}

	TArray<FGridInitiativePreviewEntry> Preview;
	Fixture.TurnManager->GetInitiativePreview(Preview, 8);
	TestEqual(TEXT("The sliding timeline always predicts eight activations"), Preview.Num(), 8);
	TestEqual(TEXT("The active combatant remains the first activation"), Preview[0].Combatant.CombatantId, Fixture.CharacterIds[0]);
	TestTrue(TEXT("Only the first activation is active"), Preview[0].bIsActive);
	TestEqual(TEXT("Five current-round activations are retained"), Preview[4].RoundNumber, 1);
	TestTrue(TEXT("A separator precedes the first round-two activation"), Preview[5].bStartsNewRound);
	TestEqual(TEXT("The separator announces round two"), Preview[5].RoundNumber, 2);

	Fixture.Monster->CurrentHealth = 375;
	Fixture.TurnManager->GetInitiativePreview(Preview, 8);
	for (const FGridInitiativePreviewEntry& Entry : Preview)
	{
		if (Entry.Combatant.CombatantId == Fixture.Monster->ResolvePersistenceId())
		{
			TestEqual(TEXT("Every rat activation reads current runtime health"), Entry.Combatant.CurrentHealth, 375);
			TestEqual(TEXT("Every rat activation reads maximum definition health"), Entry.Combatant.MaximumHealth, 1000);
		}
	}

	Fixture.TurnManager->InitiativeOrder.Last().State = EGridCombatantTurnState::Defeated;
	Fixture.TurnManager->InitiativeOrder.Last().CurrentHealth = 0;
	Fixture.TurnManager->GetInitiativePreview(Preview, 8);
	TestEqual(TEXT("A defeated combatant does not reduce slot coverage"), Preview.Num(), 8);
	TestTrue(TEXT("Round two now starts after four living activations"), Preview[4].bStartsNewRound);
	TestEqual(TEXT("The updated separator still announces round two"), Preview[4].RoundNumber, 2);
	for (const FGridInitiativePreviewEntry& Entry : Preview)
	{
		TestNotEqual(TEXT("The defeated monster is absent from every projected round"), Entry.Combatant.CombatantId, Fixture.Monster->ResolvePersistenceId());
	}

	Fixture.TurnManager->GetInitiativePreview(Preview, 7);
	TestEqual(TEXT("Seven configured slots are supported"), Preview.Num(), 7);
	Fixture.TurnManager->GetInitiativePreview(Preview, 10);
	TestEqual(TEXT("Ten configured slots are supported"), Preview.Num(), 10);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridMonsterMON1271DynamicInitiativeTest, "Grimrock.Monsters.MON12.CombatHUD.DynamicInitiative",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridMonsterMON1271DynamicInitiativeTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	FGridCombatHudFixture Fixture;
	if (!TestTrue(TEXT("The MON12.7.1 dynamic fixture is ready"), Fixture.IsReady()))
	{
		return false;
	}

	Fixture.TurnManager->InitiativeOrder[0].InitiativeTotal = 40;
	Fixture.TurnManager->InitiativeOrder[1].InitiativeTotal = 30;
	Fixture.TurnManager->InitiativeOrder[2].InitiativeTotal = 20;
	Fixture.TurnManager->InitiativeOrder[3].InitiativeTotal = 10;
	Fixture.TurnManager->InitiativeOrder[4].InitiativeTotal = 15;

	const FGuid ActiveId = Fixture.TurnManager->InitiativeOrder[0].CombatantId;
	const FGuid HastedId = Fixture.TurnManager->InitiativeOrder[3].CombatantId;
	TestTrue(TEXT("A haste modifier is accepted for a known combatant"),
		Fixture.TurnManager->SetCombatantInitiativeModifier(EGridCombatantSide::Party, HastedId, 100));
	TestEqual(TEXT("The already active combatant never moves retroactively"), Fixture.TurnManager->InitiativeOrder[0].CombatantId, ActiveId);
	TestEqual(TEXT("The hasted combatant becomes the next future activation"), Fixture.TurnManager->InitiativeOrder[1].CombatantId, HastedId);

	TArray<FGridInitiativePreviewEntry> Preview;
	Fixture.TurnManager->GetInitiativePreview(Preview, 8);
	TestEqual(TEXT("The active activation stays first in the prediction"), Preview[0].Combatant.CombatantId, ActiveId);
	TestEqual(TEXT("The current-round future order updates immediately"), Preview[1].Combatant.CombatantId, HastedId);
	TestEqual(TEXT("The next round uses the complete modified order"), Preview[5].Combatant.CombatantId, HastedId);

	Fixture.TurnManager->ResetInitiativeRound();
	TestEqual(TEXT("A new round starts with the modified initiative leader"), Fixture.TurnManager->InitiativeOrder[0].CombatantId, HastedId);
	TestFalse(TEXT("An unknown combatant cannot change initiative"),
		Fixture.TurnManager->SetCombatantInitiativeModifier(EGridCombatantSide::Party, FGuid(99, 99, 99, 99), 10));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridMonsterMON12CombatHudLifecycleTest, "Grimrock.Monsters.MON12.CombatHUD.Lifecycle",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridMonsterMON12CombatHudLifecycleTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	FGridCombatHudFixture Fixture;
	if (!TestTrue(TEXT("The MON12.7 fixture is ready"), Fixture.IsReady()))
	{
		return false;
	}

	TestEqual(TEXT("The live HUD exposes four party panels"), Fixture.Hud->View.PartyMembers.Num(), 4);
	TestEqual(TEXT("The first runtime combatant is active"), Fixture.Hud->View.ActiveCharacterIndex, 0);
	TestEqual(TEXT("The HUD reads the shared PAM authority"), Fixture.Hud->View.Mobility.RemainingMobilityActionPoints, 2);
	TestEqual(TEXT("The HUD exposes the canonical action-bar slot count"), Fixture.Hud->View.Actions.Num(), FGridCombatHotbarBinding::MinimumSlotCount);
	TestTrue(TEXT("Slot 1 is the protected PrimaryAttack binding"), Fixture.Hud->View.Actions[0].Binding.IsPrimaryAttackBinding());
	TestTrue(TEXT("PrimaryAttack resolves automatically"), Fixture.Hud->View.Actions[0].bResolved);
	TestEqual(TEXT("PrimaryAttack follows the equipped sword"), Fixture.Hud->View.Actions[0].Action.SourceDefinitionId, FName(TEXT("MON12_7_Sword")));

	FGridItemInstance EquippedSword;
	TestTrue(TEXT("The fixture exposes the equipped sword"),
		Fixture.Party->PartyInventoryComponent->GetEquippedItem(0, EGridEquipmentSlot::MainHand, EquippedSword));
	UGridInventoryDragDropOperation* SwordDrag = NewObject<UGridInventoryDragDropOperation>(Fixture.Hud);
	SwordDrag->InitializeFromSlot(EGridInventoryUiSlotType::MainHand, 0, EquippedSword);
	TestFalse(TEXT("PrimaryAttack rejects manual item drops"), Fixture.Hud->HandleHotbarDrop(0, SwordDrag));

	const FGridCombatHudActionView* SwordAction = Fixture.Hud->View.Actions.FindByPredicate(
		[](const FGridCombatHudActionView& Candidate)
		{
			return Candidate.bHasBinding && Candidate.Action.SourceDefinitionId == FName(TEXT("MON12_7_Sword"));
		});
	if (!TestNotNull(TEXT("The equipped sword contributes an action"), SwordAction))
	{
		return false;
	}

	FGridCombatActionRequestResult AcceptedResult;
	TestTrue(TEXT("HUD action routes through RequestCharacterCombatAction"), Fixture.Hud->RequestCombatAction(*SwordAction, AcceptedResult));
	TestTrue(TEXT("The TurnManager accepted the generic request"), AcceptedResult.bAccepted);
	TestEqual(TEXT("The accepted action spent the MON12.5/12.6 AP cost"), Fixture.Hud->View.PartyMembers[0].RemainingActionPoints, 2);
	TestEqual(TEXT("The attack cost remains two AP"), Fixture.TurnManager->PlayerAttackActionPointCost, 2);
	TestEqual(TEXT("The translation cost remains one AP"), Fixture.TurnManager->PartyTranslationActionPointCost, 1);
	TestEqual(TEXT("The shared translation cost remains one PAM"), Fixture.TurnManager->PartyTranslationMobilityActionPointCost, 1);

	FGridCombatHudFixture ExpensiveFixture(3);
	if (!TestTrue(TEXT("The isolated three-AP sword fixture is ready"), ExpensiveFixture.IsReady())) return false;
	TestEqual(TEXT("The configured action costs three real AP"), ExpensiveFixture.Hud->View.Actions[0].Action.CurrentActionPointCost, 3);
	TestTrue(TEXT("A three-AP action is available with four AP"), ExpensiveFixture.Hud->View.Actions[0].Action.bEnabled);
	const FGridCombatHotbarBinding Before = ExpensiveFixture.Hud->View.Actions[0].Binding;
	TestTrue(TEXT("Two AP are spent before refreshing the same binding"),
		ExpensiveFixture.TurnManager->SpendPlayerCharacterActionPoints(0, 2));
	ExpensiveFixture.Hud->RefreshFromSources();
	const FGridCombatHudActionView& Disabled = ExpensiveFixture.Hud->View.Actions[0];
	TestTrue(TEXT("The unavailable action remains visible"), Disabled.bHasBinding && Disabled.bResolved);
	TestEqual(TEXT("PrimaryAttack identity survives refresh"), Disabled.Binding.ActionId, Before.ActionId);
	TestEqual(TEXT("The same sword remains resolved"), Disabled.Action.SourceDefinitionId, FName(TEXT("MON12_7_Sword")));
	TestFalse(TEXT("The unavailable action is disabled"), Disabled.Action.bEnabled);
	TestEqual(TEXT("The refusal reason is insufficient AP"), Disabled.Action.AvailabilityReason, EGridCombatActionAvailabilityReason::InsufficientActionPoints);
	TestFalse(TEXT("The unavailable action exposes a reason"), Disabled.DisabledReason.IsEmpty());
	FGridCombatActionRequestResult RejectedResult;
	TestFalse(TEXT("The authoritative retry is refused"), ExpensiveFixture.TurnManager->RequestCharacterCombatAction(
		0, Disabled.Action.Definition.ActionId, Disabled.Action.Definition.SourcePolicy,
		Disabled.Action.SourceDefinitionId, Disabled.Action.SourceEquipmentSlot, RejectedResult));
	TestEqual(TEXT("A refused action consumes no AP"), ExpensiveFixture.Hud->View.PartyMembers[0].RemainingActionPoints, 2);

	Fixture.TurnManager->PlayerCharacterTurnStates[0].State = EGridCombatantTurnState::Completed;
	Fixture.TurnManager->PlayerCharacterTurnStates[1].State = EGridCombatantTurnState::Active;
	Fixture.TurnManager->PlayerCharacterTurnStates[1].RemainingActionPoints = 4;
	Fixture.TurnManager->InitiativeOrder[0].State = EGridCombatantTurnState::Completed;
	Fixture.TurnManager->InitiativeOrder[1].State = EGridCombatantTurnState::Active;
	Fixture.TurnManager->CurrentInitiativeIndex = 1;
	Fixture.TurnManager->OnActiveCombatantChanged.Broadcast(Fixture.TurnManager->InitiativeOrder[1]);
	TestEqual(TEXT("The active-combatant event refreshes the HUD"), Fixture.Hud->View.ActiveCharacterIndex, 1);
	TestTrue(TEXT("The second member is marked active"), Fixture.Hud->View.PartyMembers[1].bActive);

	Fixture.TurnManager->PendingPartyMotionType = EGridPendingPartyMotionType::Translation;
	Fixture.Hud->RefreshFromSources();
	TestFalse(TEXT("End turn is disabled during movement"), Fixture.Hud->View.bCanEndTurn);
	TestFalse(TEXT("The TurnManager refuses end turn during movement"), Fixture.Hud->RequestEndTurn());
	TestEqual(TEXT("The refused end-turn keeps the active member AP"), Fixture.Hud->View.PartyMembers[1].RemainingActionPoints, 4);
	Fixture.TurnManager->PendingPartyMotionType = EGridPendingPartyMotionType::None;
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridMonsterMON1283HotbarClickExecutionTest, "Grimrock.Monsters.MON12.8.3.HotbarClickExecution",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridMonsterMON1283HotbarClickExecutionTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	FGridCombatHudFixture Fixture;
	if (!TestTrue(TEXT("The MON12.8.3 click fixture is ready"), Fixture.IsReady()))
	{
		return false;
	}

	FGridItemInstance EquippedSword;
	if (!TestTrue(TEXT("The click fixture exposes its sword"),
			Fixture.Party->PartyInventoryComponent->GetEquippedItem(0, EGridEquipmentSlot::MainHand, EquippedSword)))
	{
		return false;
	}
	FGridCombatHotbarBinding PrimaryBinding;
	TestTrue(TEXT("Slot 1 keeps the protected PrimaryAttack alias"),
		Fixture.Party->PartyInventoryComponent->GetCharacterCombatHotbarBinding(0, 0, PrimaryBinding) && PrimaryBinding.IsPrimaryAttackBinding());

	Fixture.Hud->RefreshFromSources();
	UGridCombatHudActionWidget* ActionWidget = NewObject<UGridCombatHudActionWidget>(Fixture.Hud);
	if (!TestNotNull(TEXT("A persistent action widget can bind to the combat execution backend"), ActionWidget))
	{
		return false;
	}
	ActionWidget->InitializeAction(Fixture.Hud, Fixture.Hud->View.Actions[0]);

	TestTrue(TEXT("A short click executes the configured attack"), ActionWidget->TryExecuteAction());
	TestEqual(TEXT("The click pays exactly two action points"), Fixture.Hud->View.PartyMembers[0].RemainingActionPoints, 2);

	FGridCombatActionRequestResult EmptyResult;
	TestFalse(TEXT("An empty shortcut cannot execute"), Fixture.Hud->RequestHotbarSlot(9, EmptyResult));
	TestEqual(TEXT("The empty shortcut consumes no action points"), Fixture.Hud->View.PartyMembers[0].RemainingActionPoints, 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridMonsterMON1283UnarmedHotbarExecutionTest, "Grimrock.Monsters.MON12.8.3.UnarmedHotbarExecution",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridMonsterMON1283UnarmedHotbarExecutionTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	FGridCombatHudFixture Fixture;
	if (!TestTrue(TEXT("The MON12.8.3 unarmed fixture is ready"), Fixture.IsReady()))
	{
		return false;
	}
	Fixture.Party->PartyInventoryComponent->PartyInventoryState.ActiveEquipment[0].MainHand = FGridItemInstance();
	FGridCombatHotbarBinding PrimaryBinding;
	TestTrue(TEXT("PrimaryAttack is readable"), Fixture.Party->PartyInventoryComponent->GetCharacterCombatHotbarBinding(0, 0, PrimaryBinding));
	TestTrue(TEXT("Slot 1 is the protected PrimaryAttack alias"), PrimaryBinding.IsPrimaryAttackBinding());
	FGridCombatActionRequestResult Result;
	TestTrue(TEXT("PrimaryAttack falls back to unarmed"), Fixture.Hud->RequestHotbarSlot(0, Result));
	TestTrue(TEXT("The generic result accepts the unarmed attack"), Result.bAccepted);
	TestEqual(TEXT("The unarmed fallback pays two action points"), Fixture.Hud->View.PartyMembers[0].RemainingActionPoints, 2);
	TestEqual(TEXT("The unarmed fallback uses no equipment slot"), Result.Action.SourceEquipmentSlot, EGridEquipmentSlot::None);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridMonsterMON1283HotbarKeyboardGuardTest, "Grimrock.Monsters.MON12.8.3.HotbarKeyboardAndModalGuard",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridMonsterMON1283HotbarKeyboardGuardTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	FGridCombatHudFixture Fixture;
	if (!TestTrue(TEXT("The MON12.8.3 keyboard fixture is ready"), Fixture.IsReady()))
	{
		return false;
	}

	UInputComponent* InputComponent = NewObject<UInputComponent>(Fixture.Party, TEXT("MON12_8_3_Input"));
	Fixture.Party->SetupPlayerInputComponent(InputComponent);
	const FKey ExpectedKeys[] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine,
		EKeys::Zero };
	for (const FKey& ExpectedKey : ExpectedKeys)
	{
		const FInputKeyBinding* Binding = InputComponent->KeyBindings.FindByPredicate(
			[&ExpectedKey](const FInputKeyBinding& Candidate)
			{
				return Candidate.Chord.Key == ExpectedKey && Candidate.KeyEvent == IE_Pressed;
			});
		TestTrue(*FString::Printf(TEXT("Key %s is bound to the combat hotbar"), *ExpectedKey.ToString()),
			Binding && Binding->bConsumeInput && !Binding->bExecuteWhenPaused);
	}

	FGridItemInstance EquippedSword;
	if (!TestTrue(TEXT("The keyboard fixture exposes its sword"),
			Fixture.Party->PartyInventoryComponent->GetEquippedItem(0, EGridEquipmentSlot::MainHand, EquippedSword)))
	{
		return false;
	}
	FGridCombatHotbarBinding PrimaryBinding;
	TestTrue(TEXT("The keyboard fixture keeps PrimaryAttack in slot 1"),
		Fixture.Party->PartyInventoryComponent->GetCharacterCombatHotbarBinding(0, 0, PrimaryBinding) && PrimaryBinding.IsPrimaryAttackBinding());
	Fixture.Party->CombatHudWidgetInstance = Fixture.Hud;

	Fixture.Party->bInventoryWidgetVisible = true;
	TestFalse(TEXT("The inventory intercepts the numeric shortcut"), Fixture.Party->TryExecuteCombatHotbarSlot(0));
	FGridCombatActionRequestResult BlockedClick;
	TestFalse(TEXT("The inventory also intercepts a direct slot click"), Fixture.Hud->RequestHotbarSlot(0, BlockedClick));
	Fixture.Party->bInventoryWidgetVisible = false;
	Fixture.Party->bCharacterCreationModalActive = true;
	TestFalse(TEXT("A modal screen intercepts the numeric shortcut"), Fixture.Party->TryExecuteCombatHotbarSlot(0));
	Fixture.Party->bCharacterCreationModalActive = false;

	FGridPlayerCharacterTurnState TurnState;
	TestTrue(TEXT("The guarded character state remains readable"), Fixture.TurnManager->GetPlayerCharacterTurnState(0, TurnState));
	TestEqual(TEXT("Blocked shortcuts consume no action points"), TurnState.RemainingActionPoints, 4);
	TestTrue(TEXT("The numeric shortcut executes after the modal closes"), Fixture.Party->TryExecuteCombatHotbarSlot(0));
	TestTrue(TEXT("The post-keyboard character state remains readable"), Fixture.TurnManager->GetPlayerCharacterTurnState(0, TurnState));
	TestEqual(TEXT("The accepted numeric shortcut pays two action points"), TurnState.RemainingActionPoints, 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridMonsterMON1284QuickItemEffectTest, "Grimrock.Monsters.MON12.8.4.QuickItemEffectAndUnassignment",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridMonsterMON1284QuickItemEffectTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	FGridCombatHudFixture Fixture(0);
	if (!TestTrue(TEXT("The MON12.8.4 effect fixture is ready"), Fixture.IsReady()))
	{
		return false;
	}

	UGridPartyInventoryComponent* Inventory = Fixture.Party->PartyInventoryComponent;
	FGridCharacterInventoryState& Character = Inventory->PartyInventoryState.ActiveCharacters[0];
	Character.Resources.CurrentHealth = 5;
	Character.Resources.CurrentMana = 4;

	const FName PotionId(TEXT("Potion_MON1284_Health"));
	FGridCombatActionDefinition PotionAction;
	PotionAction.ActionId = TEXT("Use_Potion_MON1284_Health");
	PotionAction.DisplayName = FText::FromString(TEXT("Potion de soins MON12.8.4"));
	PotionAction.SourcePolicy = EGridCombatActionSourcePolicy::QuickItem;
	PotionAction.ResourceCosts.SourceItemQuantityCost = 1;
	PotionAction.ActionType = EGridCombatActionType::Ability;
	PotionAction.TargetingPolicy = EGridCombatTargetingPolicy::Self;
	PotionAction.ResolutionProfile = EGridCombatActionResolutionProfile::Effect;
	PotionAction.ActionPointCost = 1;
	PotionAction.EffectProfile.RestoreHealth = 7;
	PotionAction.EffectProfile.RestoreMana = 3;
	FGridCanonicalLootTestScope Registry;
	if (!TestTrue(TEXT("Detailed combat potion registers in the isolated ItemSystem"),
		AttachDetailedQuickItem(Registry, Fixture.TestWorld.World, PotionId, PotionAction))) return false;

	FGridItemInstance Potion;
	Potion.RuntimeObjectId = FGuid(12, 8, 4, 1);
	Potion.ItemDefinitionId = PotionId;
	Potion.Quantity = 2;
	TestTrue(TEXT("Two potion units enter the inventory"), Inventory->AddItemToCharacterInventory(0, Potion));
	TestTrue(TEXT("The potion configures shortcut two"), Inventory->SetCharacterCombatHotbarBindingFromItem(0, 1, Potion, EGridEquipmentSlot::None));

	Fixture.Hud->RefreshFromSources();
	TestTrue(TEXT("The configured potion resolves from the catalogue"), Fixture.Hud->View.Actions[1].bResolved);
	TestTrue(TEXT("The potion is initially usable"), Fixture.Hud->View.Actions[1].Action.bEnabled);
	TestEqual(TEXT("The catalogue aggregates both potion units"), Fixture.Hud->View.Actions[1].Action.CurrentSourceItemQuantity, 2);

	FGridCombatActionRequestResult FirstUse;
	TestTrue(TEXT("The first potion use is accepted"), Fixture.Hud->RequestHotbarSlot(1, FirstUse));
	TestEqual(TEXT("The potion restores seven health"), Character.Resources.CurrentHealth, 12);
	TestEqual(TEXT("The same potion restores three mana"), Character.Resources.CurrentMana, 7);
	TestEqual(TEXT("The potion spends one action point"), Fixture.Hud->View.PartyMembers[0].RemainingActionPoints, 3);
	TestEqual(TEXT("Exactly one potion remains"), Inventory->CountItemDefinitionInCharacterInventory(0, PotionId), 1);
	TestEqual(TEXT("The result records the consumed unit"), FirstUse.QuickItemResult.SourceQuantityAfter, 1);
	FGridCombatHotbarBinding RemainingPotionBinding;
	TestTrue(TEXT("The partially consumed shortcut remains readable"), Inventory->GetCharacterCombatHotbarBinding(0, 1, RemainingPotionBinding));
	TestFalse(TEXT("A partial potion use keeps its shortcut"), RemainingPotionBinding.IsEmpty());
	TestTrue(TEXT("The remaining potion stays in the HUD slot"), Fixture.Hud->View.Actions[1].bHasBinding);
	TestEqual(TEXT("The HUD reports the remaining potion quantity"), Fixture.Hud->View.Actions[1].Action.CurrentSourceItemQuantity, 1);

	Character.Resources.CurrentHealth = 20;
	Character.Resources.CurrentMana = 8;
	Fixture.Hud->RefreshFromSources();
	TestFalse(TEXT("A full-health character cannot waste the potion"), Fixture.Hud->View.Actions[1].Action.bEnabled);
	TestEqual(TEXT("The disabled reason identifies a useless effect"), Fixture.Hud->View.Actions[1].Action.AvailabilityReason,
		EGridCombatActionAvailabilityReason::NoApplicableEffect);
	FGridCombatActionRequestResult RefusedUse;
	TestFalse(TEXT("The useless potion request is rejected"), Fixture.Hud->RequestHotbarSlot(1, RefusedUse));
	TestEqual(TEXT("A refused potion consumes no unit"), Inventory->CountItemDefinitionInCharacterInventory(0, PotionId), 1);
	TestEqual(TEXT("A refused potion consumes no action point"), Fixture.Hud->View.PartyMembers[0].RemainingActionPoints, 3);
	TestTrue(TEXT("A refused potion keeps its shortcut"), Fixture.Hud->View.Actions[1].bHasBinding);

	Character.Resources.CurrentHealth = 10;
	FGridCombatActionRequestResult LastUse;
	TestTrue(TEXT("The last potion unit can be consumed"), Fixture.Hud->RequestHotbarSlot(1, LastUse));
	TestEqual(TEXT("The inventory quantity reaches zero"), Inventory->CountItemDefinitionInCharacterInventory(0, PotionId), 0);
	FGridCombatHotbarBinding PersistentBinding;
	TestTrue(TEXT("The exhausted shortcut remains readable"), Inventory->GetCharacterCombatHotbarBinding(0, 1, PersistentBinding));
	TestTrue(TEXT("The last potion clears its shortcut"), PersistentBinding.IsEmpty());
	TestFalse(TEXT("The exhausted HUD slot has no binding"), Fixture.Hud->View.Actions[1].bHasBinding);
	TestFalse(TEXT("The exhausted HUD slot no longer resolves"), Fixture.Hud->View.Actions[1].bResolved);

	FGridItemInstance ReplacementPotion = Potion;
	ReplacementPotion.RuntimeObjectId = FGuid(12, 8, 4, 2);
	ReplacementPotion.Quantity = 3;
	TestTrue(TEXT("A replacement stack can be added"), Inventory->AddItemToCharacterInventory(0, ReplacementPotion));
	Fixture.Hud->RefreshFromSources();
	TestFalse(TEXT("A replacement stack does not restore the old shortcut"), Fixture.Hud->View.Actions[1].bHasBinding);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridMonsterMON1284QuickItemScrollAttackTest, "Grimrock.Monsters.MON12.8.4.ScrollAttackConsumption",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridMonsterMON1284QuickItemScrollAttackTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	FGridCombatHudFixture Fixture(0);
	if (!TestTrue(TEXT("The MON12.8.4 scroll fixture is ready"), Fixture.IsReady()))
	{
		return false;
	}

	UGridPartyInventoryComponent* Inventory = Fixture.Party->PartyInventoryComponent;
	const FName ScrollId(TEXT("Scroll_MON1284_Fire"));
	FGridCombatActionDefinition ScrollAction;
	ScrollAction.ActionId = FGridCombatHotbarBinding::MakeQuickItemActionId(ScrollId);
	ScrollAction.DisplayName = FText::FromString(TEXT("Parchemin de feu MON12.8.4"));
	ScrollAction.SourcePolicy = EGridCombatActionSourcePolicy::QuickItem;
	ScrollAction.ResourceCosts.SourceItemQuantityCost = 1;
	ScrollAction.ActionType = EGridCombatActionType::RangedAttack;
	ScrollAction.TargetingPolicy = EGridCombatTargetingPolicy::FirstAxialTarget;
	ScrollAction.ResolutionProfile = EGridCombatActionResolutionProfile::Attack;
	ScrollAction.ActionPointCost = 2;
	ScrollAction.RangeCells = 2;
	ScrollAction.OffensiveProfile.AttackId = TEXT("Attack_MON1284_FireScroll");
	ScrollAction.OffensiveProfile.AttackDefinition.DamageType = EGridDamageType::Fire;
	ScrollAction.OffensiveProfile.AttackDefinition.MinDamage = 2;
	ScrollAction.OffensiveProfile.AttackDefinition.MaxDamage = 2;
	ScrollAction.OffensiveProfile.AttackDefinition.AccuracyBonus = 100;
	ScrollAction.OffensiveProfile.DamageScalingAttribute = EGridAttackScalingAttribute::None;
	ScrollAction.OffensiveProfile.RangeCells = 2;
	FGridCanonicalLootTestScope Registry;
	if (!TestTrue(TEXT("The scroll is bound to a detailed action in the canonical registry"),
		AttachDetailedQuickItem(Registry, Fixture.TestWorld.World, ScrollId, ScrollAction))) return false;

	FGridItemInstance Scroll;
	Scroll.RuntimeObjectId = FGuid(12, 8, 4, 3);
	Scroll.ItemDefinitionId = ScrollId;
	Scroll.Quantity = 2;
	TestTrue(TEXT("Two scroll units enter the inventory"), Inventory->AddItemToCharacterInventory(0, Scroll));
	TestTrue(TEXT("The scroll configures shortcut two"), Inventory->SetCharacterCombatHotbarBindingFromItem(0, 1, Scroll, EGridEquipmentSlot::None));

	Fixture.Party->Facing = EGridEdge::South;
	Fixture.Hud->RefreshFromSources();
	FGridCombatActionRequestResult RejectedScroll;
	TestFalse(TEXT("A scroll attack without a target is rejected"), Fixture.Hud->RequestHotbarSlot(1, RejectedScroll));
	TestEqual(TEXT("A rejected scroll consumes no unit"), Inventory->CountItemDefinitionInCharacterInventory(0, ScrollId), 2);
	TestEqual(TEXT("A rejected scroll consumes no action point"), Fixture.Hud->View.PartyMembers[0].RemainingActionPoints, 4);

	FGridInventorySlot* Source = Inventory->PartyInventoryState.ActiveCharacters[0].InventorySlots.FindByPredicate(
		[&Scroll](const FGridInventorySlot& Slot) { return Slot.Item.RuntimeObjectId == Scroll.RuntimeObjectId; });
	if (!TestNotNull(TEXT("The owned scroll stack exists"), Source)) return false;
	const FGridItemInstance OwnedScroll = Source->Item;
	Fixture.Party->Facing = EGridEdge::North;
	Source->Item.OwnerGuid = FGuid::NewGuid();
	const FGridPartyInventoryState BeforeBadOwner = Inventory->PartyInventoryState;
	FGridCombatActionRequestResult RejectedOwner;
	TestFalse(TEXT("A scroll with a mismatched owner cannot attack"), Fixture.Hud->RequestHotbarSlot(1, RejectedOwner));
	TestTrue(TEXT("A source refusal leaves the inventory untouched"), FGridPartyInventoryState::StaticStruct()->CompareScriptStruct(
		&BeforeBadOwner, &Inventory->PartyInventoryState, 0));
	TestEqual(TEXT("A source refusal spends no AP"), Fixture.Hud->View.PartyMembers[0].RemainingActionPoints, 4);
	Source->Item = OwnedScroll;
	{
		FGridPartyTransactionScope ExistingTransfer(Inventory, {0});
		if (!TestTrue(TEXT("The existing transfer reserves the owner and stack"),
			ExistingTransfer.IsAcquired() && ExistingTransfer.ReserveItem(Scroll.RuntimeObjectId))) return false;
		const FGridPartyInventoryState BeforeConflict = Inventory->PartyInventoryState;
		FGridCombatActionRequestResult RejectedConflict;
		TestFalse(TEXT("An offensive scroll cannot use a source reserved by a transfer"),
			Fixture.Hud->RequestHotbarSlot(1, RejectedConflict));
		TestTrue(TEXT("The rejected request preserves the reserved source"), FGridPartyInventoryState::StaticStruct()->CompareScriptStruct(
			&BeforeConflict, &Inventory->PartyInventoryState, 0));
		TestEqual(TEXT("A reservation conflict spends no AP"), Fixture.Hud->View.PartyMembers[0].RemainingActionPoints, 4);
	}

	const int32 MonsterHealthBefore = Fixture.Monster->CurrentHealth;
	FGridCombatActionRequestResult AcceptedScroll;
	TestTrue(TEXT("The axial scroll attack is accepted"), Fixture.Hud->RequestHotbarSlot(1, AcceptedScroll));
	TestTrue(TEXT("The generic result records acceptance"), AcceptedScroll.bAccepted);
	TestTrue(TEXT("The quick-item attack request is structurally valid"), AcceptedScroll.AttackRequest.IsValid());
	TestEqual(TEXT("The authored fire profile identifies the attack"), AcceptedScroll.AttackRequest.AttackId, ScrollAction.OffensiveProfile.AttackId);
	TestEqual(TEXT("The offensive scroll deals fire damage"), AcceptedScroll.AttackResult.DamageType, EGridDamageType::Fire);
	TestTrue(TEXT("The scroll damages the target"), Fixture.Monster->CurrentHealth < MonsterHealthBefore);
	TestEqual(TEXT("The scroll source is recorded on the attack"), AcceptedScroll.AttackRequest.OffensiveItemDefinitionId, ScrollId);
	TestEqual(TEXT("A scroll never claims an equipment slot"), AcceptedScroll.AttackRequest.OffensiveEquipmentSlot, EGridEquipmentSlot::None);
	TestEqual(TEXT("Exactly one accepted scroll is consumed"), Inventory->CountItemDefinitionInCharacterInventory(0, ScrollId), 1);
	TestEqual(TEXT("The scroll result records the remaining unit"), AcceptedScroll.QuickItemResult.SourceQuantityAfter, 1);
	TestNull(TEXT("A scroll never prepares a weapon projectile"), AcceptedScroll.AttackRequest.PreparedThrownItemActor.Get());
	const FGridInventorySlot* Remaining = Inventory->PartyInventoryState.ActiveCharacters[0].InventorySlots.FindByPredicate(
		[&Scroll](const FGridInventorySlot& Slot) { return Slot.Item.RuntimeObjectId == Scroll.RuntimeObjectId; });
	if (TestNotNull(TEXT("The remaining scroll preserves the stack GUID"), Remaining))
	{
		TestEqual(TEXT("The remaining stack stays with its owner"), Remaining->Item.OwnerGuid, OwnedScroll.OwnerGuid);
		TestEqual(TEXT("The remaining stack stays in inventory"), Remaining->Item.OwnerType, EGridItemOwnerType::CharacterInventory);
	}
	TestEqual(TEXT("The accepted scroll spends two action points"), Fixture.Hud->View.PartyMembers[0].RemainingActionPoints, 2);
	FGridCombatHotbarBinding ConsumedScrollBinding;
	TestTrue(TEXT("The partially consumed scroll shortcut remains readable"), Inventory->GetCharacterCombatHotbarBinding(0, 1, ConsumedScrollBinding));
	TestFalse(TEXT("A partial scroll use keeps its shortcut"), ConsumedScrollBinding.IsEmpty());
	TestTrue(TEXT("The remaining scroll stays in the HUD slot"), Fixture.Hud->View.Actions[1].bHasBinding);
	TestEqual(TEXT("The HUD reports the remaining scroll quantity"), Fixture.Hud->View.Actions[1].Action.CurrentSourceItemQuantity, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridMonsterMON1285ActionPaletteBindingTest, "Grimrock.Monsters.MON12.8.5.ActionPaletteBinding",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridMonsterMON1285ActionPaletteBindingTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	FGridCombatHudFixture Fixture;
	if (!TestTrue(TEXT("The MON12.8.5 palette fixture is ready"), Fixture.IsReady()))
	{
		return false;
	}

	URPGClassAsset* MageClass = NewObject<URPGClassAsset>(Fixture.Party);
	MageClass->ClassId = TEXT("Mage_MON1285");
	MageClass->DisplayName = FText::FromString(TEXT("Mage"));
	MageClass->HealthAtLevelOne = 6;
	MageClass->CombatActions = { MakeMON1285DirectSpell(), MakeMON1285SelfAbility() };
	TestTrue(TEXT("The class action source is valid"), MageClass->IsValidDefinition());

	FGridCharacterInventoryState& Character = Fixture.Party->PartyInventoryComponent->PartyInventoryState.ActiveCharacters[0];
	Character.ClassId = MageClass->ClassId;
	Character.ClassDefinition = MageClass;
	Fixture.Hud->RefreshFromSources();

	FGridAvailableCombatAction SpellAction;
	if (!TestTrue(TEXT("The direct spell remains in the TurnManager catalogue"),
			FindCatalogAction(Fixture.TurnManager, 0, TEXT("Spell_MON1285_ArcaneBolt"), SpellAction)))
	{
		return false;
	}
	TestTrue(TEXT("A source UI can configure shortcut five directly from the catalogue"), Fixture.Hud->AssignCombatActionToHotbarSlot(4, SpellAction));

	FGridCombatHotbarBinding Binding;
	TestTrue(TEXT("The configured binding is persisted"), Fixture.Party->PartyInventoryComponent->GetCharacterCombatHotbarBinding(0, 4, Binding));
	TestEqual(TEXT("The binding keeps the spell identity"), Binding.ActionId, FName(TEXT("Spell_MON1285_ArcaneBolt")));
	TestEqual(TEXT("The binding keeps the Spell source policy"), Binding.SourcePolicy, EGridCombatActionSourcePolicy::Spell);
	TestEqual(TEXT("The binding identifies the contributing class"), Binding.SourceDefinitionId, MageClass->ClassId);
	TestFalse(TEXT("A class action never stores an item runtime id"), Binding.PreferredSourceRuntimeId.IsValid());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridMonsterMON1285DirectSpellManaTransactionTest, "Grimrock.Monsters.MON12.8.5.DirectSpellManaTransaction",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridMonsterMON1285DirectSpellManaTransactionTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	FGridCombatHudFixture Fixture;
	if (!TestTrue(TEXT("The MON12.8.5 spell fixture is ready"), Fixture.IsReady()))
	{
		return false;
	}

	URPGClassAsset* MageClass = NewObject<URPGClassAsset>(Fixture.Party);
	MageClass->ClassId = TEXT("Mage_MON1285_Spell");
	MageClass->HealthAtLevelOne = 6;
	MageClass->CombatActions = { MakeMON1285DirectSpell() };
	FGridCharacterInventoryState& Character = Fixture.Party->PartyInventoryComponent->PartyInventoryState.ActiveCharacters[0];
	Character.ClassId = MageClass->ClassId;
	Character.ClassDefinition = MageClass;
	Fixture.Hud->RefreshFromSources();
	FGridAvailableCombatAction SpellAction;
	if (!TestTrue(TEXT("The spell is catalogued for the active mage"),
			FindCatalogAction(Fixture.TurnManager, 0, TEXT("Spell_MON1285_ArcaneBolt"), SpellAction)))
	{
		return false;
	}
	TestTrue(TEXT("The spell can be assigned without an item source"), Fixture.Hud->AssignCombatActionToHotbarSlot(2, SpellAction));

	Fixture.Party->Facing = EGridEdge::South;
	FGridCombatActionRequestResult Rejected;
	TestFalse(TEXT("A spell without an axial target is rejected"), Fixture.Hud->RequestHotbarSlot(2, Rejected));
	TestEqual(TEXT("The rejected spell restores its reserved mana"), Character.Resources.CurrentMana, 8);
	TestEqual(TEXT("The rejected spell consumes no action points"), Fixture.Hud->View.PartyMembers[0].RemainingActionPoints, 4);

	Fixture.Party->Facing = EGridEdge::North;
	FGridCombatActionRequestResult Accepted;
	TestTrue(TEXT("The direct axial spell is accepted"), Fixture.Hud->RequestHotbarSlot(2, Accepted));
	TestTrue(TEXT("The generic result reports spell acceptance"), Accepted.bAccepted);
	TestEqual(TEXT("The spell pays exactly three mana"), Character.Resources.CurrentMana, 5);
	TestEqual(TEXT("The spell pays exactly two action points"), Fixture.Hud->View.PartyMembers[0].RemainingActionPoints, 2);
	TestEqual(TEXT("The spell attack uses its offensive profile"), Accepted.AttackRequest.AttackId, FName(TEXT("Attack_MON1285_ArcaneBolt")));
	TestTrue(TEXT("The spell attack has no fake item source"), Accepted.AttackRequest.OffensiveItemDefinitionId.IsNone());
	TestEqual(TEXT("The class result records the mana transaction"), Accepted.ClassActionResult.ManaAfter, 5);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridMonsterMON1285SelfAbilityEffectTest, "Grimrock.Monsters.MON12.8.5.SelfAbilityEffect",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridMonsterMON1285SelfAbilityEffectTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	FGridCombatHudFixture Fixture;
	if (!TestTrue(TEXT("The MON12.8.5 ability fixture is ready"), Fixture.IsReady()))
	{
		return false;
	}

	URPGClassAsset* PriestClass = NewObject<URPGClassAsset>(Fixture.Party);
	PriestClass->ClassId = TEXT("Priest_MON1285");
	PriestClass->HealthAtLevelOne = 8;
	PriestClass->CombatActions = { MakeMON1285SelfAbility() };
	FGridCharacterInventoryState& Character = Fixture.Party->PartyInventoryComponent->PartyInventoryState.ActiveCharacters[0];
	Character.ClassId = PriestClass->ClassId;
	Character.ClassDefinition = PriestClass;
	Character.Resources.CurrentHealth = 10;
	Character.Resources.CurrentMana = 8;
	Fixture.Hud->RefreshFromSources();
	FGridAvailableCombatAction AbilityAction;
	if (!TestTrue(TEXT("The ability is catalogued for the active priest"),
			FindCatalogAction(Fixture.TurnManager, 0, TEXT("Ability_MON1285_Recovery"), AbilityAction)))
	{
		return false;
	}
	TestTrue(TEXT("The recovery ability can configure shortcut four"), Fixture.Hud->AssignCombatActionToHotbarSlot(3, AbilityAction));

	FGridCombatActionRequestResult Accepted;
	TestTrue(TEXT("The self-targeted ability is accepted"), Fixture.Hud->RequestHotbarSlot(3, Accepted));
	TestEqual(TEXT("The ability restores six health"), Character.Resources.CurrentHealth, 16);
	TestEqual(TEXT("The ability pays two mana"), Character.Resources.CurrentMana, 6);
	TestEqual(TEXT("The ability pays one action point"), Fixture.Hud->View.PartyMembers[0].RemainingActionPoints, 3);
	TestEqual(TEXT("The class result records restored health"), Accepted.ClassActionResult.HealthAfter, 16);

	Character.Resources.CurrentHealth = 20;
	Fixture.Hud->RefreshFromSources();
	TestEqual(TEXT("A useless recovery is disabled"), Fixture.Hud->View.Actions[3].Action.AvailabilityReason,
		EGridCombatActionAvailabilityReason::NoApplicableEffect);
	FGridCombatActionRequestResult Rejected;
	TestFalse(TEXT("A useless recovery cannot be spent"), Fixture.Hud->RequestHotbarSlot(3, Rejected));
	TestEqual(TEXT("The refused ability consumes no mana"), Character.Resources.CurrentMana, 6);
	TestEqual(TEXT("The refused ability consumes no action point"), Fixture.Hud->View.PartyMembers[0].RemainingActionPoints, 3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridMonsterMON1286CellTargetingLifecycleTest, "Grimrock.Monsters.MON12.8.6.CellTargetingLifecycle",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridMonsterMON1286CellTargetingLifecycleTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	FGridCombatHudFixture Fixture;
	if (!TestTrue(TEXT("The MON12.8.6 cell fixture is ready"), Fixture.IsReady()))
	{
		return false;
	}

	URPGClassAsset* MageClass = NewObject<URPGClassAsset>(Fixture.Party);
	MageClass->ClassId = TEXT("Mage_MON1286_Cell");
	MageClass->HealthAtLevelOne = 6;
	MageClass->CombatActions = { MakeMON1286CellSpell() };
	FGridCharacterInventoryState& Character = Fixture.Party->PartyInventoryComponent->PartyInventoryState.ActiveCharacters[0];
	Character.ClassId = MageClass->ClassId;
	Character.ClassDefinition = MageClass;
	Fixture.Hud->RefreshFromSources();
	FGridAvailableCombatAction CellSpell;
	if (!TestTrue(TEXT("The cell spell is catalogued"),
			FindCatalogAction(Fixture.TurnManager, 0, TEXT("Spell_MON1286_CellStrike"), CellSpell)))
	{
		return false;
	}
	TestTrue(TEXT("The cell spell can configure shortcut six"), Fixture.Hud->AssignCombatActionToHotbarSlot(5, CellSpell));

	FGridCombatActionRequestResult Pending;
	TestTrue(TEXT("The shortcut opens explicit targeting"), Fixture.Hud->RequestHotbarSlot(5, Pending));
	TestTrue(TEXT("Targeting remains active until confirmation"), Fixture.Hud->IsCombatActionTargetingActive());
	TestFalse(TEXT("Opening targeting does not resolve the spell"), Pending.bAccepted);
	TestEqual(TEXT("Opening targeting spends no mana"), Character.Resources.CurrentMana, 8);
	TestEqual(TEXT("Opening targeting spends no action points"), Fixture.Hud->View.PartyMembers[0].RemainingActionPoints, 4);

	TestFalse(TEXT("An empty cell is not a valid attack target"), Fixture.Hud->UpdateCombatActionTargetingPreview(FIntPoint(0, 0)));
	TestTrue(TEXT("Invalid hover keeps targeting active"), Fixture.Hud->IsCombatActionTargetingActive());
	Fixture.Hud->CancelCombatActionTargeting();
	TestFalse(TEXT("Cancellation closes targeting"), Fixture.Hud->IsCombatActionTargetingActive());
	TestEqual(TEXT("Cancellation still spends no mana"), Character.Resources.CurrentMana, 8);

	TestTrue(TEXT("The shortcut can reopen targeting"), Fixture.Hud->RequestHotbarSlot(5, Pending));
	TestTrue(TEXT("The occupied monster cell previews as valid"), Fixture.Hud->UpdateCombatActionTargetingPreview(FIntPoint(1, 2)));
	TestEqual(TEXT("A cell spell covers exactly one cell"), Fixture.Hud->TargetingPreview.AffectedCells.Num(), 1);
	TestEqual(TEXT("A cell spell identifies exactly one monster"), Fixture.Hud->TargetingPreview.TargetMonsterIds.Num(), 1);

	FGridCombatActionRequestResult Accepted;
	TestTrue(TEXT("The selected monster cell is accepted"), Fixture.Hud->ConfirmCombatActionTarget(FIntPoint(1, 2), Accepted));
	TestFalse(TEXT("Accepted execution closes targeting"), Fixture.Hud->IsCombatActionTargetingActive());
	TestTrue(TEXT("The targeted result is accepted"), Accepted.bAccepted);
	TestEqual(TEXT("One targeted attack is resolved"), Accepted.TargetedActionResult.AttackResults.Num(), 1);
	TestEqual(TEXT("The cell spell pays exactly three mana"), Character.Resources.CurrentMana, 5);
	TestEqual(TEXT("The cell spell pays exactly two action points"), Fixture.Hud->View.PartyMembers[0].RemainingActionPoints, 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridCombatTargetingPresentationTest, "Grimrock.Monsters.MON12.8.6.TargetingPresentation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridCombatTargetingPresentationTest::RunTest(const FString&)
{
	FGridCombatHudFixture Fixture;
	if (!TestTrue(TEXT("Combat fixture ready"), Fixture.IsReady()))
	{
		return false;
	}

	auto* Controller = Fixture.TestWorld.World->SpawnActor<AGrimrockPlayerController>();
	if (!TestNotNull(TEXT("Player controller"), Controller))
	{
		return false;
	}
	auto* LocalPlayer = NewObject<ULocalPlayer>(GEngine);
	Controller->Player = LocalPlayer;
	LocalPlayer->PlayerController = Controller;
	Fixture.TestWorld.World->AddController(Controller);
	Fixture.Hud->SetOwningPlayer(Controller);
	if (!TestEqual(TEXT("HUD belongs to the local controller"), Fixture.Hud->GetOwningPlayer(), static_cast<APlayerController*>(Controller)))
	{
		return false;
	}
	Controller->SetPawn(Fixture.Party);
	Fixture.Party->CombatHudWidgetInstance = Fixture.Hud;

	auto* MageClass = NewObject<URPGClassAsset>(Fixture.Party);
	MageClass->ClassId = TEXT("Mage_TargetingPresentation");
	MageClass->HealthAtLevelOne = 6;
	MageClass->CombatActions = { MakeMON1286CellSpell() };
	FGridCharacterInventoryState& Character = Fixture.Party->PartyInventoryComponent->PartyInventoryState.ActiveCharacters[0];
	Character.ClassId = MageClass->ClassId;
	Character.ClassDefinition = MageClass;
	Fixture.Hud->RefreshFromSources();
	FGridAvailableCombatAction Spell;
	FGridCombatActionRequestResult Result;
	if (!TestTrue(TEXT("Targeting shortcut opens"),
			FindCatalogAction(Fixture.TurnManager, 0, TEXT("Spell_MON1286_CellStrike"), Spell) && Fixture.Hud->AssignCombatActionToHotbarSlot(5, Spell) &&
				Fixture.Hud->RequestHotbarSlot(5, Result)))
	{
		return false;
	}

	FGridCombatActionTargetingPreview& Preview = Fixture.Hud->TargetingPreview;
	Preview.bValid = true;
	Preview.TargetCell = FIntPoint(1, 2);
	Preview.AffectedCells = { Preview.TargetCell, FIntPoint(0, 1), FIntPoint(2, 0) };
	Controller->UpdateCombatTargetingPresentation(*Fixture.Party);
	AGridCombatTargetingMarkers* Markers = Controller->CombatTargetingMarkers;
	if (!TestNotNull(TEXT("Presenter spawned"), Markers))
	{
		return false;
	}
	auto* Center = FindObject<UInstancedStaticMeshComponent>(Markers, TEXT("Center"));
	auto* Area = FindObject<UInstancedStaticMeshComponent>(Markers, TEXT("Area"));
	auto* Invalid = FindObject<UInstancedStaticMeshComponent>(Markers, TEXT("Invalid"));
	if (!TestNotNull(TEXT("Center component"), Center) || !TestNotNull(TEXT("Area component"), Area) || !TestNotNull(TEXT("Invalid component"), Invalid))
	{
		return false;
	}
	TestEqual(TEXT("One central marker"), Center->GetInstanceCount(), 1);
	TestEqual(TEXT("Only the other projected cells are shown"), Area->GetInstanceCount(), 2);
	TestEqual(TEXT("Valid preview has no red markers"), Invalid->GetInstanceCount(), 0);
	TestEqual(TEXT("Markers do not intercept cursor traces"), Center->GetCollisionEnabled(), ECollisionEnabled::NoCollision);
	TestEqual(TEXT("Marker mesh"), GetPathNameSafe(Center->GetStaticMesh()), FString(TEXT("/Engine/BasicShapes/Plane.Plane")));
	TestNotNull(TEXT("Marker material override"), Center->GetMaterial(0));
	FTransform AreaTransform;
	TestTrue(TEXT("Area marker transform"), Area->GetInstanceTransform(1, AreaTransform, true));
	TestEqual(TEXT("Area shape follows the supplied coordinates"), AreaTransform.GetLocation(), Fixture.Runtime->GetCellCenterWorld(2, 0, 8.0f));

	Preview.bValid = false;
	Controller->UpdateCombatTargetingPresentation(*Fixture.Party);
	TestEqual(TEXT("Invalid area uses the same three cells"), Invalid->GetInstanceCount(), 3);
	TestEqual(TEXT("Previous valid area has been removed"), Center->GetInstanceCount() + Area->GetInstanceCount(), 0);
	Preview.AffectedCells.Reset();
	Controller->UpdateCombatTargetingPresentation(*Fixture.Party);
	TestEqual(TEXT("A rejected cell can stand alone"), Invalid->GetInstanceCount(), 1);
	Fixture.Hud->ClearCombatActionTargetingPreview();
	TestEqual(TEXT("Lost hover removes markers immediately"), Invalid->GetInstanceCount(), 0);

	Fixture.Hud->UpdateCombatActionTargetingPreview(FIntPoint(1, 2));
	Controller->UpdateCombatTargetingPresentation(*Fixture.Party);
	Controller->SetPawn(nullptr);
	TestEqual(TEXT("Losing the pawn removes markers"), Center->GetInstanceCount(), 0);
	Controller->SetPawn(Fixture.Party);
	Controller->UpdateCombatTargetingPresentation(*Fixture.Party);
	Fixture.Hud->CancelCombatActionTargeting();
	TestEqual(TEXT("Cancellation removes markers immediately"), Center->GetInstanceCount(), 0);

	TestTrue(TEXT("Targeting opens again"), Fixture.Hud->RequestHotbarSlot(5, Result));
	Fixture.Hud->UpdateCombatActionTargetingPreview(FIntPoint(1, 2));
	Controller->UpdateCombatTargetingPresentation(*Fixture.Party);
	TestEqual(TEXT("The presenter is reused across previews and targeting sessions"), Controller->CombatTargetingMarkers.Get(), Markers);
	TestEqual(TEXT("The new preview is visible"), Center->GetInstanceCount(), 1);
	TestTrue(TEXT("Valid target is accepted"), Fixture.Hud->ConfirmCombatActionTarget(FIntPoint(1, 2), Result));
	TestEqual(TEXT("Confirmation removes markers immediately"), Center->GetInstanceCount(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridMonsterMON1286AreaTargetingTransactionTest, "Grimrock.Monsters.MON12.8.6.AreaTargetingTransaction",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridMonsterMON1286AreaTargetingTransactionTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	FGridCombatHudFixture Fixture;
	if (!TestTrue(TEXT("The MON12.8.6 area fixture is ready"), Fixture.IsReady()))
	{
		return false;
	}

	UGridMonsterOccupancySubsystem* Occupancy = Fixture.TestWorld.World->GetSubsystem<UGridMonsterOccupancySubsystem>();
	AGridMonsterActor* SecondMonster = Fixture.TestWorld.World->SpawnActor<AGridMonsterActor>();
	if (!TestNotNull(TEXT("The second area target is spawned"), SecondMonster) || !TestNotNull(TEXT("The occupancy subsystem is available"), Occupancy))
	{
		return false;
	}
	SecondMonster->InitializeMonster(Fixture.Monster->MonsterDefinition, FGuid(12, 8, 6, 2), FIntPoint(2, 2), EGridEdge::South);
	TestTrue(TEXT("The second area target occupies its cell"), Occupancy->RegisterMonster(SecondMonster, FIntPoint(2, 2)));
	Fixture.TurnManager->CombatMonsters.Add(SecondMonster);

	URPGClassAsset* MageClass = NewObject<URPGClassAsset>(Fixture.Party);
	MageClass->ClassId = TEXT("Mage_MON1286_Area");
	MageClass->HealthAtLevelOne = 6;
	MageClass->CombatActions = { MakeMON1286AreaSpell() };
	FGridCharacterInventoryState& Character = Fixture.Party->PartyInventoryComponent->PartyInventoryState.ActiveCharacters[0];
	Character.ClassId = MageClass->ClassId;
	Character.ClassDefinition = MageClass;
	Fixture.Hud->RefreshFromSources();
	FGridAvailableCombatAction AreaSpell;
	if (!TestTrue(TEXT("The area spell is catalogued"),
			FindCatalogAction(Fixture.TurnManager, 0, TEXT("Spell_MON1286_AreaBurst"), AreaSpell)))
	{
		return false;
	}
	TestTrue(TEXT("The area spell can configure shortcut seven"), Fixture.Hud->AssignCombatActionToHotbarSlot(6, AreaSpell));

	FGridCombatActionRequestResult Pending;
	TestTrue(TEXT("The area shortcut opens targeting"), Fixture.Hud->RequestHotbarSlot(6, Pending));
	TestTrue(TEXT("The area centered on the first monster is valid"), Fixture.Hud->UpdateCombatActionTargetingPreview(FIntPoint(1, 2)));
	TestEqual(TEXT("The radius-one diamond contains four valid cells"), Fixture.Hud->TargetingPreview.AffectedCells.Num(), 4);
	TestEqual(TEXT("Both monsters are included in the preview"), Fixture.Hud->TargetingPreview.TargetMonsterIds.Num(), 2);

	FGridCombatActionRequestResult Accepted;
	TestTrue(TEXT("The area spell is accepted"), Fixture.Hud->ConfirmCombatActionTarget(FIntPoint(1, 2), Accepted));
	TestEqual(TEXT("Two attacks are resolved by one area action"), Accepted.TargetedActionResult.AttackResults.Num(), 2);
	TestEqual(TEXT("Both target identities are retained"), Accepted.TargetedActionResult.TargetMonsterIds.Num(), 2);
	TestEqual(TEXT("The area spell pays mana only once"), Character.Resources.CurrentMana, 5);
	TestEqual(TEXT("The area spell pays action points only once"), Fixture.Hud->View.PartyMembers[0].RemainingActionPoints, 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridMonsterMON1286TargetRequiredNoSpendTest, "Grimrock.Monsters.MON12.8.6.TargetRequiredNoSpend",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridMonsterMON1286TargetRequiredNoSpendTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	FGridCombatHudFixture Fixture;
	if (!TestTrue(TEXT("The MON12.8.6 rejection fixture is ready"), Fixture.IsReady()))
	{
		return false;
	}

	URPGClassAsset* MageClass = NewObject<URPGClassAsset>(Fixture.Party);
	MageClass->ClassId = TEXT("Mage_MON1286_Reject");
	MageClass->HealthAtLevelOne = 6;
	MageClass->CombatActions = { MakeMON1286AreaSpell() };
	FGridCharacterInventoryState& Character = Fixture.Party->PartyInventoryComponent->PartyInventoryState.ActiveCharacters[0];
	Character.ClassId = MageClass->ClassId;
	Character.ClassDefinition = MageClass;
	Fixture.Hud->RefreshFromSources();
	FGridAvailableCombatAction AreaSpell;
	if (!TestTrue(TEXT("The rejected area spell is catalogued"),
			FindCatalogAction(Fixture.TurnManager, 0, TEXT("Spell_MON1286_AreaBurst"), AreaSpell)))
	{
		return false;
	}
	const FGridAvailableCombatAction& Action = AreaSpell;

	FGridCombatActionRequestResult MissingTarget;
	TestFalse(TEXT("A targeted action cannot execute without a cell"),
		Fixture.TurnManager->RequestCharacterCombatAction(
			0, Action.Definition.ActionId, Action.Definition.SourcePolicy, Action.SourceDefinitionId, Action.SourceEquipmentSlot, MissingTarget));
	TestEqual(TEXT("The generic request reports TargetRequired"), MissingTarget.RejectReason, EGridCombatActionRequestRejectReason::TargetRequired);

	FGridCombatActionRequestResult EmptyArea;
	TestFalse(TEXT("An area without an enemy is rejected"),
		Fixture.TurnManager->RequestCharacterCombatActionAtCell(
			0, Action.Definition.ActionId, Action.Definition.SourcePolicy, Action.SourceDefinitionId, Action.SourceEquipmentSlot, FIntPoint(0, 0), EmptyArea));
	TestEqual(TEXT("The empty area reports InvalidTarget"), EmptyArea.RejectReason, EGridCombatActionRequestRejectReason::InvalidTarget);
	TestEqual(TEXT("Rejected targeting spends no mana"), Character.Resources.CurrentMana, 8);
	FGridPlayerCharacterTurnState TurnState;
	TestTrue(TEXT("The active turn state remains available"), Fixture.TurnManager->GetPlayerCharacterTurnState(0, TurnState));
	TestEqual(TEXT("Rejected targeting spends no action points"), TurnState.RemainingActionPoints, 4);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridMonsterMON1287PersistentHotbarTest, "Grimrock.Monsters.MON12.8.7.PersistentHotbarAndUnarmedPalette",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridMonsterMON1287PersistentHotbarTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	FGridCombatHudFixture Fixture;
	if (!TestTrue(TEXT("The MON12.8.7 HUD fixture is ready"), Fixture.IsReady()))
	{
		return false;
	}

	UCanvasPanel* RootPanel = NewObject<UCanvasPanel>(Fixture.Hud, TEXT("Panel_CombatHud_1287"));
	Fixture.Hud->Panel_CombatHud = RootPanel;
	Fixture.Hud->Panel_Initiative = NewObject<UHorizontalBox>(Fixture.Hud, TEXT("Panel_Initiative_1287"));
	Fixture.Hud->Button_EndTurn = NewObject<UButton>(Fixture.Hud, TEXT("Button_EndTurn_1287"));

	Fixture.TurnManager->bCombatActive = false;
	Fixture.TurnManager->CurrentPhase = EGridCombatPhase::Exploration;
	TestTrue(TEXT("The third character can be selected out of combat"), Fixture.Party->PartyInventoryComponent->SetSelectedCharacterIndex(2));
	Fixture.Hud->RefreshFromSources();

	TestFalse(TEXT("The encounter is inactive"), Fixture.Hud->View.bCombatActive);
	TestEqual(TEXT("The selected character owns the out-of-combat bar"), Fixture.Hud->View.ActiveCharacterIndex, 2);
	TestEqual(TEXT("The minimum persistent action-bar slots remain projected out of combat"), Fixture.Hud->View.Actions.Num(), FGridCombatHotbarBinding::MinimumSlotCount);
	TestEqual(TEXT("Combat-only chrome is hidden out of combat"), RootPanel->GetVisibility(), ESlateVisibility::Collapsed);
	TestEqual(TEXT("Combat-only initiative is hidden out of combat"), Fixture.Hud->Panel_Initiative->GetVisibility(), ESlateVisibility::Collapsed);
	TestEqual(TEXT("Combat-only end turn is hidden out of combat"), Fixture.Hud->Button_EndTurn->GetVisibility(), ESlateVisibility::Collapsed);
	TestTrue(TEXT("Out-of-combat slot 1 remains PrimaryAttack"), Fixture.Hud->View.Actions[0].Binding.IsPrimaryAttackBinding());
	TestTrue(TEXT("PrimaryAttack resolves out of combat"), Fixture.Hud->View.Actions[0].bResolved);
	TestEqual(TEXT("A character without a weapon falls back to unarmed"), Fixture.Hud->View.Actions[0].Action.Definition.ActionId, FName(TEXT("Attack_Unarmed")));
	TestFalse(TEXT("The resolved unarmed fallback cannot execute outside combat"), Fixture.Hud->View.Actions[0].Action.bEnabled);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridMonsterMON1287InventoryThrowableTest, "Grimrock.Monsters.MON12.8.7.InventoryThrowableHotbar",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridMonsterMON1287InventoryThrowableTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	FGridCombatHudFixture Fixture(0);
	if (!TestTrue(TEXT("The MON12.8.7 throwable fixture is ready"), Fixture.IsReady()))
	{
		return false;
	}

	UGridPartyInventoryComponent* Inventory = Fixture.Party->PartyInventoryComponent;
	const FName StoneId(TEXT("Stone_MON1287"));
	FGridCanonicalLootTestScope Scope;
	if (!TestTrue(TEXT("The registry includes a generic throwable"),
		Scope.AttachWithWeights(Fixture.TestWorld.World, {}, [StoneId](UGridItemSystemAsset& Root)
		{
			auto* Stone = NewObject<UGridOtherEquipmentDefinitionAsset>(&Root);
			Stone->ItemId = StoneId;
			Stone->DisplayName = FText::FromName(StoneId);
			Stone->WeightKg = 1.0f;
			Stone->HandPolicy = EGridNonArmamentHandPolicy::OneHanded;
			Stone->EquipmentSlots.Add(EGridEquipmentSlot::MainHand);
			Stone->GenericThrow.InitialSpeed = 800.0f;
			Root.ItemDefinitions.Add(Stone);
		}))) return false;

	FGridCharacterInventoryState& Owner = Inventory->PartyInventoryState.ActiveCharacters[0];
	Owner.Attributes.Strength = 20;
	FGridItemInstance Stone;
	Stone.RuntimeObjectId = FGuid::NewGuid();
	Stone.ItemDefinitionId = StoneId;
	Stone.Quantity = 1;
	Stone.OwnerType = EGridItemOwnerType::CharacterInventory;
	Stone.OwnerGuid = Owner.CharacterId;
	Stone.OwnerCharacterIndex = 0;
	FGridInventorySlot& InventorySlot = Owner.InventorySlots[0];
	InventorySlot.bOccupied = true;
	InventorySlot.Item = Stone;

	UGridInventoryDragDropOperation* StoneDrag = NewObject<UGridInventoryDragDropOperation>(Fixture.Hud);
	StoneDrag->InitializeFromSlot(EGridInventoryUiSlotType::Inventory, 0, Stone);
	TestTrue(TEXT("The generic throwable configures slot seven"), Fixture.Hud->HandleHotbarDrop(6, StoneDrag));

	FGridCombatHotbarBinding Binding;
	TestTrue(TEXT("The throw binding is persisted"), Inventory->GetCharacterCombatHotbarBinding(0, 6, Binding));
	TestEqual(TEXT("The inventory throw uses a quick-item source"), Binding.SourcePolicy, EGridCombatActionSourcePolicy::QuickItem);
	TestEqual(TEXT("The throw keeps the stable item definition"), Binding.SourceDefinitionId, StoneId);
	TestEqual(TEXT("The inventory source is not moved by assignment"),
		Inventory->CountItemDefinitionInCharacterInventory(0, StoneId), 1);
	TestTrue(TEXT("The generic throwable resolves immediately"), Fixture.Hud->View.Actions[6].bResolved);
	TestTrue(TEXT("The generic throwable is usable in combat"), Fixture.Hud->View.Actions[6].Action.bEnabled);

	const FVector Target = Fixture.Monster->GetActorLocation();
	const FIntPoint Cell(1, 1);
	TestNull(TEXT("A generic throwable cannot launch as a specialized projectile"),
		Fixture.Party->TryLaunchInventoryItemForAttack(0, StoneId, Target, Cell));
	TestEqual(TEXT("Specialized launch refusal preserves the generic throwable"),
		Inventory->CountItemDefinitionInCharacterInventory(0, StoneId), 1);

	// Model a save row and shortcut whose definition disappeared. An older
	// shortcut cannot grant either the generic or specialized attack.
	FGridItemInstance UnknownItem = Stone;
	UnknownItem.ItemDefinitionId = TEXT("Unknown_MON1287");
	InventorySlot.Item = UnknownItem;
	Binding.SourceDefinitionId = UnknownItem.ItemDefinitionId;
	Binding.ActionId = FGridCombatHotbarBinding::MakePhysicalThrowItemActionId(UnknownItem.ItemDefinitionId);
	Owner.CombatHotbarSlots[6] = Binding;
	TestFalse(TEXT("The saved row's ID is absent from the canonical registry"),
		Scope.Registry->ContainsItem(UnknownItem.ItemDefinitionId));
	FGridPlayerCharacterTurnState BeforeRefusal;
	if (!TestTrue(TEXT("Turn state before refusal"), Fixture.TurnManager->GetPlayerCharacterTurnState(0, BeforeRefusal))) return false;
	const FGridPartyInventoryState BeforeUnknown = Inventory->PartyInventoryState;
	TestFalse(TEXT("Unknown source cannot bind through the canonical inventory"),
		Inventory->SetCharacterCombatHotbarBindingFromItem(0, 7, UnknownItem, EGridEquipmentSlot::None));
	TestNull(TEXT("Unknown source cannot launch in a game with a configured registry"),
		Fixture.Party->TryLaunchInventoryItemForAttack(0, UnknownItem.ItemDefinitionId, Target, Cell));
	TestTrue(TEXT("Refusal preserves quantities, GUIDs, ownership and bindings"),
		FGridPartyInventoryState::StaticStruct()->CompareScriptStruct(
			&BeforeUnknown, &Inventory->PartyInventoryState, 0));
	FGridPlayerCharacterTurnState AfterRefusal;
	TestTrue(TEXT("Turn state after refusal"), Fixture.TurnManager->GetPlayerCharacterTurnState(0, AfterRefusal));
	TestEqual(TEXT("Canonical refusal consumes no AP"), AfterRefusal.RemainingActionPoints, BeforeRefusal.RemainingActionPoints);

	const FName KnifeId(TEXT("Weapon_ThrowingKnife_01"));
	FGridResolvedItem Knife;
	if (!TestTrue(TEXT("Physical N7 knife resolves a specialized policy"),
		Scope.Registry->ResolveItem(KnifeId, 2, Knife) && Knife.Weapon.Projectile.bEnabled))
		return false;

	auto& Source = Inventory->PartyInventoryState.ActiveCharacters[0].InventorySlots[0].Item;
	const FGuid BagGuid = FGuid::NewGuid();
	Source.ItemDefinitionId = KnifeId;
	Source.ItemLevel = 2;
	Source.RuntimeObjectId = BagGuid;
	Source.OwnerGuid = Inventory->PartyInventoryState.ActiveCharacters[0].CharacterId;
	Inventory->PartyInventoryState.ActiveCharacters[0].Attributes.Strength = 20;

	TestNull(TEXT("Invalid source cell refuses the inventory launch"),
		Fixture.Party->TryLaunchInventoryItemForAttack(0, KnifeId, Target, FIntPoint(-1, -1)));
	for (const int32 InvalidLevel : {0, 21})
	{
		Source.ItemLevel = InvalidLevel;
		TestNull(TEXT("Invalid bag item level refuses the projectile"),
			Fixture.Party->TryLaunchInventoryItemForAttack(0, KnifeId, Target, Cell));
		TestEqual(TEXT("Refused launch preserves the bag identity"), Source.RuntimeObjectId, BagGuid);
		TestEqual(TEXT("Refused launch preserves the bag quantity"), Source.Quantity, 1);
	}
	Source.ItemLevel = 2;

	AGridThrownItemActor* Projectile = Fixture.Party->TryLaunchInventoryItemForAttack(0, KnifeId, Target, Cell);
	if (!TestNotNull(TEXT("Registered bag item prepares a recoverable projectile"), Projectile))
		return false;
	TestEqual(TEXT("Projectile uses the source ItemId"), Projectile->ThrownItemInstance.ItemDefinitionId, KnifeId);
	TestEqual(TEXT("The physical level is retained"), Projectile->ThrownItemInstance.ItemLevel, 2);
	TestEqual(TEXT("One unit is prepared"), Projectile->ThrownItemInstance.Quantity, 1);
	TestEqual(TEXT("The prepared unit has world ownership"), Projectile->ThrownItemInstance.OwnerType, EGridItemOwnerType::World);
	TestNotEqual(TEXT("Prepared projectile identity differs from the bag item"), Projectile->ThrownItemInstance.RuntimeObjectId, BagGuid);
	TestEqual(TEXT("Preparation alone never consumes the source"), Inventory->CountItemDefinitionInCharacterInventory(0, KnifeId), 1);
	TestEqual(TEXT("Preparation preserves the bag identity"), Source.RuntimeObjectId, BagGuid);
	Projectile->Destroy();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridMonsterMON1289WeaponDragDropUniquenessTest, "Grimrock.Monsters.MON12.8.9.WeaponDragDropMovesBinding",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridMonsterMON1289WeaponDragDropUniquenessTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	FGridCombatHudFixture Fixture;
	if (!TestTrue(TEXT("The MON12.8.9 drag/drop fixture is ready"), Fixture.IsReady()))
	{
		return false;
	}

	UGridPartyInventoryComponent* Inventory = Fixture.Party->PartyInventoryComponent;
	FGridItemInstance EquippedSword;
	if (!TestTrue(TEXT("The fixture exposes the equipped sword"), Inventory->GetEquippedItem(0, EGridEquipmentSlot::MainHand, EquippedSword)))
	{
		return false;
	}

	UGridInventoryDragDropOperation* SwordDrag = NewObject<UGridInventoryDragDropOperation>(Fixture.Hud);
	SwordDrag->InitializeFromSlot(EGridInventoryUiSlotType::MainHand, 0, EquippedSword);
	TestTrue(TEXT("The first drag configures slot three"), Fixture.Hud->HandleHotbarDrop(2, SwordDrag));
	TestTrue(TEXT("The repeated drag moves the sword to slot nine"), Fixture.Hud->HandleHotbarDrop(8, SwordDrag));

	FGridCombatHotbarBinding PreviousBinding;
	FGridCombatHotbarBinding CurrentBinding;
	Inventory->GetCharacterCombatHotbarBinding(0, 2, PreviousBinding);
	Inventory->GetCharacterCombatHotbarBinding(0, 8, CurrentBinding);
	TestTrue(TEXT("The previous drag/drop slot is empty"), PreviousBinding.IsEmpty());
	TestTrue(TEXT("The target slot keeps the exact weapon instance"), CurrentBinding.PreferredSourceRuntimeId == EquippedSword.RuntimeObjectId);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FGridMonsterMON129ActionRolloverTest, "Grimrock.Monsters.MON12.9.ActionRollover", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridMonsterMON129ActionRolloverTest::RunTest(const FString& Parameters)
{
	(void)Parameters;

	FGridAvailableCombatAction AvailableAction;
	AvailableAction.Definition.ActionId = TEXT("Attack_MON129_Shuriken");
	AvailableAction.Definition.DisplayName = FText::FromString(TEXT("Shuriken"));
	AvailableAction.Definition.Description = FText::FromString(TEXT("Lance un shuriken sur la cible."));
	AvailableAction.Definition.SourcePolicy = EGridCombatActionSourcePolicy::QuickItem;
	AvailableAction.CurrentActionPointCost = 2;
	AvailableAction.CurrentSourceItemQuantityCost = 1;
	AvailableAction.CurrentSourceItemQuantity = 4;
	AvailableAction.bEnabled = true;

	FGridCombatHudActionView EmptyView;
	EmptyView.HotbarSlotIndex = 0;
	EmptyView.ShortcutText = FText::FromString(TEXT("1"));
	UGridCombatHudActionWidget* EmptyWidget = NewObject<UGridCombatHudActionWidget>();
	EmptyWidget->Button_Action = NewObject<UButton>(EmptyWidget);
	EmptyWidget->InitializeAction(nullptr, EmptyView);
	TestTrue(TEXT("The empty rollover explains assignment"), EmptyWidget->Button_Action->GetToolTipText().ToString().Contains(TEXT("Déposez ici un objet de l'inventaire")));

	FGridCombatHudActionView AssignedView;
	AssignedView.HotbarSlotIndex = 2;
	AssignedView.ShortcutText = FText::FromString(TEXT("3"));
	AssignedView.bHasBinding = true;
	AssignedView.bResolved = true;
	AssignedView.Action = AvailableAction;
	AssignedView.Binding.ActionId = AvailableAction.Definition.ActionId;
	AssignedView.Binding.SourcePolicy = AvailableAction.Definition.SourcePolicy;

	UGridCombatHudActionWidget* AssignedWidget = NewObject<UGridCombatHudActionWidget>();
	AssignedWidget->Button_Action = NewObject<UButton>(AssignedWidget);
	AssignedWidget->InitializeAction(nullptr, AssignedView);
	const FString AssignedToolTip = AssignedWidget->Button_Action->GetToolTipText().ToString();
	TestTrue(TEXT("The assigned rollover contains the action name"), AssignedToolTip.Contains(TEXT("Shuriken")));
	TestTrue(TEXT("The assigned rollover contains the complete cost"), AssignedToolTip.Contains(TEXT("Coût : 2 PA - quantité : 4")));
	TestTrue(TEXT("The assigned rollover contains the description"), AssignedToolTip.Contains(TEXT("Lance un shuriken sur la cible.")));
	TestTrue(TEXT("The assigned rollover explains removal"), AssignedToolTip.Contains(TEXT("Clic droit : retirer le raccourci.")));

	FGridCombatHudActionView DisabledView = AssignedView;
	DisabledView.Action.bEnabled = false;
	DisabledView.DisabledReason = FText::FromString(TEXT("aucun combat n’est actif."));
	UGridCombatHudActionWidget* DisabledWidget = NewObject<UGridCombatHudActionWidget>();
	DisabledWidget->Button_Action = NewObject<UButton>(DisabledWidget);
	DisabledWidget->InitializeAction(nullptr, DisabledView);
	const FString DisabledToolTip = DisabledWidget->Button_Action->GetToolTipText().ToString();
	TestTrue(TEXT("The disabled rollover keeps the description"), DisabledToolTip.Contains(TEXT("Lance un shuriken sur la cible.")));
	TestTrue(TEXT("The disabled rollover explains unavailability"), DisabledToolTip.Contains(TEXT("Indisponible : aucun combat n’est actif.")));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridMonsterMON1210HotbarTargetingTest, "Grimrock.Monsters.MON12.10.HotbarTargeting",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridMonsterMON1210HotbarTargetingTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	FGridCombatHudFixture Fixture;
	if (!TestTrue(TEXT("The MON12.10 fixture is ready"), Fixture.IsReady()))
	{
		return false;
	}

	URPGClassAsset* MageClass = NewObject<URPGClassAsset>(Fixture.Party);
	MageClass->ClassId = TEXT("Mage_MON1210");
	MageClass->HealthAtLevelOne = 6;
	MageClass->CombatActions = { MakeMON1286AreaSpell() };
	FGridCharacterInventoryState& Character = Fixture.Party->PartyInventoryComponent->PartyInventoryState.ActiveCharacters[0];
	Character.ClassId = MageClass->ClassId;
	Character.ClassDefinition = MageClass;
	Fixture.Hud->RefreshFromSources();

	FGridAvailableCombatAction AreaSpell;
	if (!TestTrue(TEXT("The synthetic area spell is catalogued"),
			FindCatalogAction(Fixture.TurnManager, 0, TEXT("Spell_MON1286_AreaBurst"), AreaSpell)))
	{
		return false;
	}
	TestTrue(TEXT("The area spell configures shortcut seven"), Fixture.Hud->AssignCombatActionToHotbarSlot(6, AreaSpell));
	TestFalse(TEXT("Targeting starts inactive"), Fixture.Hud->IsCombatActionTargetingActive());

	FGridCombatActionRequestResult Pending;
	TestTrue(TEXT("The shortcut opens area targeting"), Fixture.Hud->RequestHotbarSlot(6, Pending));
	TestTrue(TEXT("Targeting backend is active"), Fixture.Hud->IsCombatActionTargetingActive());
	TestEqual(TEXT("The pending preview keeps the selected action"), Fixture.Hud->TargetingPreview.Action.Definition.ActionId,
		FName(TEXT("Spell_MON1286_AreaBurst")));

	TestFalse(TEXT("An empty area is invalid"), Fixture.Hud->UpdateCombatActionTargetingPreview(FIntPoint(0, 0)));
	TestTrue(TEXT("Invalid preview keeps targeting active"), Fixture.Hud->IsCombatActionTargetingActive());

	TestTrue(TEXT("The monster area previews as valid"), Fixture.Hud->UpdateCombatActionTargetingPreview(FIntPoint(1, 2)));
	TestTrue(TEXT("Valid preview contains at least one monster"), Fixture.Hud->TargetingPreview.TargetMonsterIds.Num() > 0);

	Fixture.Hud->CancelCombatActionTargeting();
	TestFalse(TEXT("Cancellation closes targeting"), Fixture.Hud->IsCombatActionTargetingActive());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridMonsterMON1211HotbarValidationTest, "Grimrock.Monsters.MON12.11.HotbarValidation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridMonsterMON1211HotbarValidationTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	FGridCombatHudFixture Fixture;
	if (!TestTrue(TEXT("The MON12.11 fixture is ready"), Fixture.IsReady()))
	{
		return false;
	}
	TestTrue(TEXT("The MON12.11 phase state starts combat"), Fixture.TurnManager->PhaseState.StartCombat());
	TestTrue(TEXT("The MON12.11 phase state starts round one"), Fixture.TurnManager->PhaseState.BeginRound());
	Fixture.TurnManager->CurrentPhase = Fixture.TurnManager->PhaseState.GetPhase();
	Fixture.TurnManager->RoundNumber = Fixture.TurnManager->PhaseState.GetRoundNumber();

	UGridPartyInventoryComponent* Inventory = Fixture.Party->PartyInventoryComponent;
	FGridItemInstance EquippedSword;
	if (!TestTrue(TEXT("The validation fixture exposes its sword"), Inventory->GetEquippedItem(0, EGridEquipmentSlot::MainHand, EquippedSword)))
	{
		return false;
	}
	FGridCombatHotbarBinding PrimaryBinding;
	TestTrue(TEXT("Slot 1 remains PrimaryAttack"), Inventory->GetCharacterCombatHotbarBinding(0, 0, PrimaryBinding) && PrimaryBinding.IsPrimaryAttackBinding());

	TestTrue(TEXT("The sword configures slot two"), Inventory->SetCharacterCombatHotbarBindingFromItem(0, 1, EquippedSword, EGridEquipmentSlot::MainHand));
	FGridCombatHotbarBinding UnarmedBinding;
	UnarmedBinding.Reset(2);
	UnarmedBinding.ActionId = TEXT("Attack_Unarmed");
	UnarmedBinding.SourcePolicy = EGridCombatActionSourcePolicy::Universal;
	TestTrue(TEXT("Unarmed configures slot three"), Inventory->SetCharacterCombatHotbarBinding(0, 2, UnarmedBinding));

	FGridCombatHotbarBinding SwordBinding;
	TestTrue(TEXT("The sword binding is readable before the swap"), Inventory->GetCharacterCombatHotbarBinding(0, 1, SwordBinding));
	UGridCombatHotbarDragDropOperation* SwapOperation = NewObject<UGridCombatHotbarDragDropOperation>(Fixture.Hud);
	SwapOperation->InitializeFromHotbarSlot(0, 1, SwordBinding);
	TestTrue(TEXT("Dropping onto an occupied configurable slot swaps bindings"), Fixture.Hud->HandleHotbarDrop(2, SwapOperation));

	FGridCombatHotbarBinding FixedPrimary;
	FGridCombatHotbarBinding SwappedSecond;
	FGridCombatHotbarBinding SwappedThird;
	Inventory->GetCharacterCombatHotbarBinding(0, 0, FixedPrimary);
	Inventory->GetCharacterCombatHotbarBinding(0, 1, SwappedSecond);
	Inventory->GetCharacterCombatHotbarBinding(0, 2, SwappedThird);
	TestTrue(TEXT("PrimaryAttack is unaffected by configurable-slot swaps"), FixedPrimary.IsPrimaryAttackBinding());
	TestEqual(TEXT("Slot two now contains unarmed"), SwappedSecond.ActionId, FName(TEXT("Attack_Unarmed")));
	TestTrue(TEXT("Slot three keeps the exact sword instance"), SwappedThird.PreferredSourceRuntimeId == EquippedSword.RuntimeObjectId);

	TestTrue(TEXT("Spending three AP makes the two-AP shortcut unavailable"),
		Fixture.TurnManager->SpendPlayerCharacterActionPoints(0, 3));
	Fixture.Hud->RefreshFromSources();
	FGridPlayerCharacterTurnState TurnStateBeforeRefusal;
	Fixture.TurnManager->GetPlayerCharacterTurnState(0, TurnStateBeforeRefusal);
	FGridCombatActionRequestResult Rejected;
	TestFalse(TEXT("An unavailable sword shortcut is refused"), Fixture.Hud->RequestHotbarSlot(2, Rejected));
	FGridCombatHotbarBinding BindingAfterRefusal;
	Inventory->GetCharacterCombatHotbarBinding(0, 2, BindingAfterRefusal);
	TestTrue(TEXT("Refusal preserves the configured shortcut"), BindingAfterRefusal.PreferredSourceRuntimeId == EquippedSword.RuntimeObjectId);
	FGridPlayerCharacterTurnState TurnStateAfterRefusal;
	Fixture.TurnManager->GetPlayerCharacterTurnState(0, TurnStateAfterRefusal);
	TestEqual(TEXT("Refusal preserves action points"), TurnStateAfterRefusal.RemainingActionPoints, TurnStateBeforeRefusal.RemainingActionPoints);

	FGridPartyInventoryState SavedState = Inventory->PartyInventoryState;
	SavedState.bInitialCharacterCreationCompleted = true;
	UGridPartyInventoryComponent* RestoredInventory = NewObject<UGridPartyInventoryComponent>(Fixture.Party);
	FText RestoreError;
	TestTrue(TEXT("The saved hotbar state restores successfully"), RestoredInventory->RestorePartyInventoryState(SavedState, RestoreError));
	FGridCombatHotbarBinding RestoredSword;
	RestoredInventory->GetCharacterCombatHotbarBinding(0, 2, RestoredSword);
	TestTrue(TEXT("Restore keeps the exact sword identity"), RestoredSword.PreferredSourceRuntimeId == EquippedSword.RuntimeObjectId);

	TestTrue(TEXT("Right-click contract clears the configurable sword shortcut"), Fixture.Hud->ClearHotbarSlot(2));
	FGridCombatHotbarBinding ClearedBinding;
	Inventory->GetCharacterCombatHotbarBinding(0, 2, ClearedBinding);
	TestTrue(TEXT("The cleared configurable shortcut is empty"), ClearedBinding.IsEmpty());
	TestFalse(TEXT("PrimaryAttack cannot be cleared"), Fixture.Hud->ClearHotbarSlot(0));
	FGridItemInstance SwordAfterClear;
	TestTrue(TEXT("Clearing never removes the equipped source"), Inventory->GetEquippedItem(0, EGridEquipmentSlot::MainHand, SwordAfterClear));
	TestTrue(TEXT("The equipped source identity is unchanged"), SwordAfterClear.RuntimeObjectId == EquippedSword.RuntimeObjectId);

	TestTrue(TEXT("The real initiative flow ends character one's turn"), Fixture.TurnManager->EndActivePlayerTurn());
	TestEqual(TEXT("The HUD projects character two"), Fixture.Hud->View.ActiveCharacterIndex, 1);
	TestFalse(TEXT("Character two does not inherit character one's configurable slots"), Fixture.Hud->View.Actions[2].bHasBinding);
	TestTrue(TEXT("Character two still owns its own PrimaryAttack"), Fixture.Hud->View.Actions[0].Binding.IsPrimaryAttackBinding());

	Fixture.TurnManager->FinishCombat(EGridCombatPhase::Victory);
	Fixture.Hud->RefreshFromSources();
	FGridCombatHotbarBinding PersistentPrimary;
	Inventory->GetCharacterCombatHotbarBinding(0, 0, PersistentPrimary);
	TestTrue(TEXT("Combat finish preserves PrimaryAttack"), PersistentPrimary.IsPrimaryAttackBinding());
	TestFalse(TEXT("The primary action cannot execute after combat"), Fixture.Hud->View.Actions[0].Action.bEnabled);
	FGridCombatActionRequestResult AfterCombat;
	TestFalse(TEXT("The real action entry point refuses after combat"),
		Fixture.TurnManager->RequestCharacterCombatAction(
			0, TEXT("Attack_Unarmed"), EGridCombatActionSourcePolicy::Universal, NAME_None, EGridEquipmentSlot::None, AfterCombat));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridMonsterMON12ActionTransactionTest, "Grimrock.Monsters.MON12.Coherence.ActionTransactions",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridMonsterMON12ActionTransactionTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	FGridCombatHudFixture Fixture(0);
	if (!TestTrue(TEXT("The MON12 transaction fixture is ready"), Fixture.IsReady()))
	{
		return false;
	}

	UGridTurnManagerComponent* TurnManager = Fixture.TurnManager;
	UGridPartyInventoryComponent* Inventory = Fixture.Party->PartyInventoryComponent;
	TestTrue(TEXT("The real phase state enters combat"), TurnManager->PhaseState.StartCombat());
	TestTrue(TEXT("The real phase state enters round one"), TurnManager->PhaseState.BeginRound());
	TurnManager->CurrentPhase = TurnManager->PhaseState.GetPhase();
	TurnManager->RoundNumber = TurnManager->PhaseState.GetRoundNumber();

	const FName ShurikenId(TEXT("Shuriken_MON12_Transaction"));

	FGridCombatActionDefinition ShurikenAction;
	ShurikenAction.ActionId = TEXT("Attack_MON12_Transaction");
	ShurikenAction.DisplayName = FText::FromString(TEXT("Shuriken transactionnel"));
	ShurikenAction.ActionType = EGridCombatActionType::MeleeAttack;
	ShurikenAction.SourcePolicy = EGridCombatActionSourcePolicy::Equipment;
	ShurikenAction.TargetingPolicy = EGridCombatTargetingPolicy::FirstAxialTarget;
	ShurikenAction.ResolutionProfile = EGridCombatActionResolutionProfile::Attack;
	ShurikenAction.ActionPointCost = 1;
	ShurikenAction.ResourceCosts.ManaCost = 2;
	// A regular equipment action covers AP, mana and cooldown independently of projectile materialization.
	ShurikenAction.ResourceCosts.SourceItemQuantityCost = 1;
	ShurikenAction.CooldownRounds = 1;
	ShurikenAction.RangeCells = 1;
	ShurikenAction.OffensiveProfile.AttackId = ShurikenAction.ActionId;
	ShurikenAction.OffensiveProfile.AttackDefinition.DamageType = EGridDamageType::Physical;
	ShurikenAction.OffensiveProfile.AttackDefinition.PhysicalSubtype = EGridPhysicalDamageSubtype::Piercing;
	ShurikenAction.OffensiveProfile.AttackDefinition.MinDamage = 2;
	ShurikenAction.OffensiveProfile.AttackDefinition.MaxDamage = 2;
	ShurikenAction.OffensiveProfile.AttackDefinition.AccuracyBonus = 100;
	ShurikenAction.OffensiveProfile.DamageScalingAttribute = EGridAttackScalingAttribute::None;
	ShurikenAction.OffensiveProfile.RangeCells = 1;
	FGridCanonicalLootTestScope Registry;
	if (!TestTrue(TEXT("The transactional equipment and its action are registered"),
		Registry.AttachWithWeights(Fixture.TestWorld.World, {}, [&](UGridItemSystemAsset& Root)
		{
			auto* Item = NewObject<UGridOtherEquipmentDefinitionAsset>(&Root);
			Item->ItemId = ShurikenId;
			Item->DisplayName = ShurikenAction.DisplayName;
			Item->MaxStack = 10;
			Item->EquipmentSlots.Add(EGridEquipmentSlot::MainHand);
			FGridCanonicalLootTestScope::BindDetailedAction(Root, Item->ActionBindings, ShurikenAction);
			Root.ItemDefinitions.Add(Item);
		}))) return false;

	FGridItemInstance EquippedShuriken;
	EquippedShuriken.RuntimeObjectId = FGuid(12, 12, 1, 1);
	EquippedShuriken.ItemDefinitionId = ShurikenId;
	EquippedShuriken.Quantity = 2;
	EquippedShuriken.OwnerType = EGridItemOwnerType::EquipmentSlot;
	EquippedShuriken.OwnerGuid = Fixture.CharacterIds[0];
	EquippedShuriken.OwnerCharacterIndex = 0;
	EquippedShuriken.EquipmentSlot = EGridEquipmentSlot::MainHand;
	Inventory->PartyInventoryState.ActiveEquipment[0].MainHand = EquippedShuriken;

	UGridPlayerAttackPresentationComponent* Presentation = Fixture.Runtime->GetPlayerAttackPresentationComponent();
	if (!TestNotNull(TEXT("The presentation component exists"), Presentation))
	{
		return false;
	}
	Presentation->bNativeThrownItemLaunchEnabled = false;
	Presentation->bNativeAudioPlaybackEnabled = false;
	Presentation->bNativeVFXSpawnEnabled = false;
	Presentation->bNativeFeedbackEnabled = false;
	TestTrue(TEXT("The presentation observes the authoritative manager"), Presentation->InitializePresentation(TurnManager));

	FGridCombatActionRequestResult Accepted;
	TestTrue(TEXT("The equipment action is accepted"),
		TurnManager->RequestCharacterCombatAction(0, ShurikenAction.ActionId, EGridCombatActionSourcePolicy::Equipment, ShurikenId,
			EGridEquipmentSlot::MainHand, Accepted));
	TestEqual(TEXT("The action commits one equipment unit"), Accepted.Action.CurrentSourceItemQuantityCost, 1);
	TestTrue(TEXT("The accepted attack is structurally valid"), Accepted.AttackRequest.IsValid());
	TestNull(TEXT("A non-projectile action does not prepare a world actor"), Accepted.AttackRequest.PreparedThrownItemActor.Get());
	TestEqual(TEXT("Exactly one equipped source unit is paid"), Inventory->PartyInventoryState.ActiveEquipment[0].MainHand.Quantity, 1);
	TestEqual(TEXT("The equipment mana cost is paid"), Inventory->PartyInventoryState.ActiveCharacters[0].Resources.CurrentMana, 6);
	FGridPlayerCharacterTurnState TurnState;
	TurnManager->GetPlayerCharacterTurnState(0, TurnState);
	TestEqual(TEXT("The equipment AP cost is paid"), TurnState.RemainingActionPoints, 3);
	TestEqual(TEXT("Presentation does not perform a second extraction"), Inventory->PartyInventoryState.ActiveEquipment[0].MainHand.Quantity, 1);
	TestEqual(TEXT("Presentation requests no projectile for a regular attack"), Presentation->ThrownItemLaunchRequestCount, 0);

	TArray<FGridAvailableCombatAction> Actions;
	TurnManager->GetAvailableCombatActions(0, Actions);
	const FGridAvailableCombatAction* CoolingAction = Actions.FindByPredicate(
		[&ShurikenAction](const FGridAvailableCombatAction& Candidate)
		{
			return Candidate.Definition.ActionId == ShurikenAction.ActionId;
		});
	TestTrue(TEXT("The used action remains in the catalogue"), CoolingAction != nullptr);
	TestTrue(
		TEXT("The used action enters cooldown"), CoolingAction && CoolingAction->AvailabilityReason == EGridCombatActionAvailabilityReason::CooldownActive);
	TestEqual(TEXT("Cooldown belongs only to the acting character"),
		TurnManager->GetRemainingCombatActionCooldown(Fixture.CharacterIds[1], ShurikenAction.ActionId), 0);

	TurnManager->RoundNumber = 2;
	TurnManager->GetAvailableCombatActions(0, Actions);
	CoolingAction = Actions.FindByPredicate(
		[&ShurikenAction](const FGridAvailableCombatAction& Candidate)
		{
			return Candidate.Definition.ActionId == ShurikenAction.ActionId;
		});
	TestTrue(TEXT("One complete following round remains blocked"),
		CoolingAction && !CoolingAction->bEnabled && CoolingAction->AvailabilityReason == EGridCombatActionAvailabilityReason::CooldownActive);

	TurnManager->RoundNumber = 3;
	TurnManager->GetAvailableCombatActions(0, Actions);
	CoolingAction = Actions.FindByPredicate(
		[&ShurikenAction](const FGridAvailableCombatAction& Candidate)
		{
			return Candidate.Definition.ActionId == ShurikenAction.ActionId;
		});
	TestTrue(TEXT("The action returns after one complete round"), CoolingAction && CoolingAction->bEnabled);
	Inventory->PartyInventoryState.ActiveCharacters[0].Resources.CurrentMana = 0;
	const int32 ManaBeforeRefusal = Inventory->PartyInventoryState.ActiveCharacters[0].Resources.CurrentMana;
	const int32 QuantityBeforeRefusal = Inventory->PartyInventoryState.ActiveEquipment[0].MainHand.Quantity;
	TurnManager->GetPlayerCharacterTurnState(0, TurnState);
	const int32 ActionPointsBeforeRefusal = TurnState.RemainingActionPoints;
	const int32 MonsterHealthBeforeRefusal = Fixture.Monster->CurrentHealth;
	FGridCombatActionRequestResult Rejected;
	TestFalse(TEXT("An action without enough mana is rejected"),
		TurnManager->RequestCharacterCombatAction(0, ShurikenAction.ActionId, EGridCombatActionSourcePolicy::Equipment, ShurikenId,
			EGridEquipmentSlot::MainHand, Rejected));
	TurnManager->GetPlayerCharacterTurnState(0, TurnState);
	TestEqual(TEXT("A rejected action keeps AP"), TurnState.RemainingActionPoints, ActionPointsBeforeRefusal);
	TestEqual(TEXT("A rejected action keeps mana"), Inventory->PartyInventoryState.ActiveCharacters[0].Resources.CurrentMana, ManaBeforeRefusal);
	TestEqual(TEXT("A rejected action keeps its equipment source"), Inventory->PartyInventoryState.ActiveEquipment[0].MainHand.Quantity, QuantityBeforeRefusal);
	TestEqual(TEXT("A rejected action cannot damage its target"), Fixture.Monster->CurrentHealth, MonsterHealthBeforeRefusal);

	TurnManager->FinishCombat(EGridCombatPhase::Victory);
	TestFalse(TEXT("The real combat finish deactivates combat"), TurnManager->bCombatActive);
	TestEqual(
		TEXT("Combat finish clears transient cooldowns"), TurnManager->GetRemainingCombatActionCooldown(Fixture.CharacterIds[0], ShurikenAction.ActionId), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridHOTBAR011ShortcutQuantityBadgeTest, "Grimrock.Hotbar.HOTBAR01_1.ShortcutQuantityBadge",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridHOTBAR011ShortcutQuantityBadgeTest::RunTest(const FString& Parameters)
{
	(void)Parameters;

	UGridCombatHudActionWidget* Widget = NewObject<UGridCombatHudActionWidget>();
	if (!TestNotNull(TEXT("The quantity-badge widget is created"), Widget))
	{
		return false;
	}
	Widget->Text_Quantity = NewObject<UTextBlock>(Widget);
	if (!TestNotNull(TEXT("The quantity text exists"), Widget->Text_Quantity.Get()))
	{
		return false;
	}

	FGridCombatHudActionView View;
	View.HotbarSlotIndex = 2;
	View.bHasBinding = true;
	View.bResolved = true;
	View.Binding.SlotIndex = 2;
	View.Binding.ActionId = TEXT("ThrowItem_Stone_HOTBAR011");
	View.Binding.SourcePolicy = EGridCombatActionSourcePolicy::QuickItem;
	View.Binding.SourceDefinitionId = TEXT("Stone_HOTBAR011");
	View.Action.Definition.ActionId = View.Binding.ActionId;
	View.Action.Definition.SourcePolicy = EGridCombatActionSourcePolicy::QuickItem;
	View.Action.SourceDefinitionId = View.Binding.SourceDefinitionId;
	View.Action.CurrentSourceItemQuantityCost = 1;
	View.Action.CurrentSourceItemQuantity = 7;
	View.Action.bEnabled = true;

	Widget->InitializeAction(nullptr, View);
	TestEqual(TEXT("A seven-unit inventory shortcut displays x7"), Widget->Text_Quantity->GetText().ToString(), FString(TEXT("x7")));
	TestEqual(TEXT("The quantity badge is visible"), Widget->Text_Quantity->GetVisibility(), ESlateVisibility::HitTestInvisible);

	View.Action.CurrentSourceItemQuantity = 1;
	Widget->InitializeAction(nullptr, View);
	TestEqual(TEXT("The last inventory unit is explicitly displayed as x1"), Widget->Text_Quantity->GetText().ToString(), FString(TEXT("x1")));

	View.Action.CurrentSourceItemQuantity = 0;
	Widget->InitializeAction(nullptr, View);
	TestEqual(TEXT("Zero inventory quantity hides the badge"), Widget->Text_Quantity->GetVisibility(), ESlateVisibility::Collapsed);

	View.Action.Definition.SourcePolicy = EGridCombatActionSourcePolicy::Equipment;
	View.Action.CurrentSourceItemQuantity = 9;
	Widget->InitializeAction(nullptr, View);
	TestEqual(TEXT("Equipment-backed actions do not display a quantity"), Widget->Text_Quantity->GetVisibility(), ESlateVisibility::Collapsed);

	View.Action.Definition.SourcePolicy = EGridCombatActionSourcePolicy::QuickItem;
	View.Action.CurrentSourceItemQuantity = 4;
	View.Action.CurrentSourceItemQuantityCost = 0;
	Widget->InitializeAction(nullptr, View);
	TestEqual(TEXT("Non-consumable sources do not display a stock badge"), Widget->Text_Quantity->GetVisibility(), ESlateVisibility::Collapsed);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FARMEMENT011714OilQuickItemRealPipeline,
	"Grimrock.RPG.ARMEMENT01.17.1.4.QuickItemToWorldProjection",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FARMEMENT011714OilQuickItemRealPipeline::RunTest(const FString&)
{
	// Réutiliser la vraie fixture de combat avec action ciblée, personnage,
	// inventaire, hotbar, occupant du donjon et TurnManager initialisé.
	FGridCombatHudFixture Fixture(0);
	if (!TestTrue(TEXT("La scène de combat et son gestionnaire sont prêts"), Fixture.IsReady()))
	{
		return false;
	}

	FGridCanonicalLootTestScope RegistryScope;
	if (!TestTrue(TEXT("Real canonical surface registry"), RegistryScope.Attach(Fixture.TestWorld.World))) return false;
	UGridPartyInventoryComponent* Inventory = Fixture.Party->PartyInventoryComponent.Get();
	// This surface test does not exercise the unrelated synthetic sword.
	Inventory->PartyInventoryState.ActiveEquipment[0].MainHand = FGridItemInstance();
	const FName ItemId(TEXT("Item_Flask_Oil"));
	FGridResolvedItem Resolved;
	if (!TestTrue(TEXT("Canonical N0 consumable resolves"), RegistryScope.Registry->ResolveItem(ItemId, 0, Resolved))) return false;
	FGridCombatActionDefinition RealAction;
	if (!TestTrue(TEXT("Canonical detailed QuickItem action"), RegistryScope.Registry->ResolveDetailedNonArmAction(ItemId, 0, TEXT("Action_Alchemist_OilSlick"), RealAction))) return false;
	FGridItemInstance Flask;
	Flask.RuntimeObjectId = FGuid::NewGuid();
	Flask.ItemDefinitionId = ItemId;
	Flask.Quantity = 2;
	Flask.OwnerType = EGridItemOwnerType::World;
	if (!TestTrue(TEXT("Deux flasques ajoutées au sac du personnage"),
			Inventory->AddItemToCharacterInventory(0, Flask))) return false;
	TestEqual(TEXT("Stock avant utilisation"),
		Inventory->CountItemDefinitionInCharacterInventory(0, Flask.ItemDefinitionId), 2);

	// Tester le vrai raccourci utilisateur, et pas seulement le TurnManager :
	// une flasque utilitaire ne doit pas être redirigée vers le jet physique.
	if (!TestTrue(TEXT("La flasque s'assigne au raccourci 2"),
			Inventory->SetCharacterCombatHotbarBindingFromItem(0, 1, Flask, EGridEquipmentSlot::None)))
	{
		return false;
	}
	FGridCombatHotbarBinding Binding;
	if (!TestTrue(TEXT("Le raccourci d'huile peut être relu"),
			Inventory->GetCharacterCombatHotbarBinding(0, 1, Binding)))
	{
		return false;
	}
	TestFalse(TEXT("La flasque utilise une action de surface, pas le jet physique"),
		Binding.IsPhysicalThrowItemBinding());
	TestEqual(TEXT("L'identité de l'action reste celle du DataAsset"),
		Binding.ActionId, RealAction.ActionId);
	Fixture.Hud->RefreshFromSources();
	if (!TestTrue(TEXT("Le raccourci HUD est visible et activé"),
			Fixture.Hud->View.Actions.IsValidIndex(1) &&
			Fixture.Hud->View.Actions[1].bResolved &&
			Fixture.Hud->View.Actions[1].Action.bEnabled))
	{
		return false;
	}

	FGridAvailableCombatAction Catalogued;
	if (!TestTrue(TEXT("La vraie action d'huile apparaît dans le catalogue de combat"),
			FindCatalogAction(Fixture.TurnManager, 0, RealAction.ActionId, Catalogued)))
	{
		return false;
	}
	if (!TestTrue(TEXT("L'action de flasque est autorisée durant ce tour"), Catalogued.bEnabled))
	{
		return false;
	}
	TestTrue(TEXT("Action de surface et non attaque physique"),
		!Catalogued.Definition.SurfaceEffects.IsEmpty() &&
		Catalogued.Definition.TargetingPolicy == EGridCombatTargetingPolicy::Area);

	const FIntPoint TargetCell(1, 2);
	FGridCombatActionRequestResult AimResult;
	UGridEventFeedSubsystem* FeedBefore = Fixture.TestWorld.World
		? Fixture.TestWorld.World->GetSubsystem<UGridEventFeedSubsystem>() : nullptr;
	if (!TestNotNull(TEXT("Flux d'événements disponible avant ciblage"), FeedBefore)) return false;
	if (!TestTrue(TEXT("Le clic sur le raccourci active le ciblage"),
			Fixture.Hud->RequestHotbarSlot(1, AimResult)))
	{
		return false;
	}
	TestEqual(TEXT("Aucun splash pendant le ciblage"), Fixture.Runtime->GetOilSplashPresentationCount(), 0);
	TestFalse(TEXT("Aucun événement d'huile pendant le ciblage"),
		FeedBefore->GetEntries().ContainsByPredicate([](const FGridHudEventEntry& Entry)
		{
			return Entry.EventCode == FName(TEXT("Combat.Surface.OilSpread"));
		}));
	TestTrue(TEXT("L'étalement du splash est compris entre son rayon initial et final"),
		AGridLevelRuntimeActor::GetOilSplashSpreadScale(.5f) > .18f &&
		AGridLevelRuntimeActor::GetOilSplashSpreadScale(.5f) < 1.f);
	FGridCombatActionRequestResult Result;
	if (!TestTrue(TEXT("Le clic de confirmation déclenche la vraie action de flasque"),
			Fixture.Hud->ConfirmCombatActionTarget(TargetCell, Result)))
	{
		return false;
	}
	const FGridCombatSurfaceState* Oil = Fixture.Runtime->FindCombatSurfaceAtCell(TargetCell.X, TargetCell.Y);
	TestTrue(TEXT("L'effet d'huile RPG03.6 est présent sur la cellule visée"),
		Oil && Oil->IsValid() && Oil->SurfaceType == EGridCombatSurfaceType::Oil);
	TestEqual(TEXT("No visible oil puddle before the bottle lands"),
		Fixture.Runtime->GetActiveOilDecalCount(), 0);
	TestEqual(TEXT("Une flasque a été consommée"),
		Inventory->CountItemDefinitionInCharacterInventory(0, Flask.ItemDefinitionId), 1);
	// FLASK01: in-flight bottle defers the transient splash until physical impact.
	TestEqual(TEXT("A real oil bottle must fly before the splash"),
		Fixture.Runtime->GetActiveOilFlaskProjectileCount(), 1);
	if (Fixture.Runtime->GetActiveOilFlaskProjectileCount() > 0)
	{
		TestEqual(TEXT("Pas de splash avant impact"), Fixture.Runtime->GetOilSplashPresentationCount(), 0);
		for (int32 Step = 0; Step < 180 && Fixture.Runtime->GetActiveOilFlaskProjectileCount() > 0; ++Step)
		{
			Fixture.Runtime->UpdateOilFlaskFlight();
		}
	}
	TestEqual(TEXT("Une seule animation splash après impact"),
		Fixture.Runtime->GetOilSplashPresentationCount(), 1);
	TestEqual(TEXT("Splash temporaire actif après impact"),
		Fixture.Runtime->GetActiveOilSplashCount(), 1);
	TestTrue(TEXT("Persistent oil decals appear with the impact"),
		Fixture.Runtime->GetActiveOilDecalCount() > 0 &&
		Fixture.Runtime->GetActiveOilDecal(0) != nullptr);

	UGridEventFeedSubsystem* Feed = Fixture.TestWorld.World
		? Fixture.TestWorld.World->GetSubsystem<UGridEventFeedSubsystem>() : nullptr;
	if (!TestNotNull(TEXT("Flux d'événements du monde"), Feed)) return false;
	int32 OilEntries = 0;
	for (const FGridHudEventEntry& Event : Feed->GetEntries())
	{
		if (Event.EventCode == FName(TEXT("Combat.Surface.OilSpread")))
		{
			++OilEntries;
			TestEqual(TEXT("Une entrée dans le filtre Combat"), Event.Category, EGridHudEventCategory::Combat);
			TestFalse(TEXT("Message d'huile non vide"), Event.Message.IsEmpty());
		}
	}
	TestEqual(TEXT("Une seule entrée par flasque, non une entrée par cellule"), OilEntries, 1);
	Fixture.Runtime->ClearCombatOilSplash();
	TestEqual(TEXT("Splash nettoyé sans supprimer la flaque persistante"),
		Fixture.Runtime->GetActiveOilSplashCount(), 0);
	TestTrue(TEXT("Le décalque durable reste présent après le splash"),
		Fixture.Runtime->GetActiveOilDecalCount() > 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FARMEMENT011717OilExplorationRealPipeline,
	"Grimrock.RPG.ARMEMENT01.17.1.7.ExplorationOilHotbar",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FARMEMENT011717OilExplorationRealPipeline::RunTest(const FString&)
{
	FGridCombatHudFixture Fixture(0);
	if (!TestTrue(TEXT("Real dungeon, party, inventory, HUD and TurnManager"), Fixture.IsReady()))
	{
		return false;
	}
	FGridCanonicalLootTestScope RegistryScope;
	if (!TestTrue(TEXT("Real canonical surface registry"), RegistryScope.Attach(Fixture.TestWorld.World))) return false;
	UGridPartyInventoryComponent* Inventory = Fixture.Party->PartyInventoryComponent.Get();
	// This surface test does not exercise the unrelated synthetic sword.
	Inventory->PartyInventoryState.ActiveEquipment[0].MainHand = FGridItemInstance();
	const FName ItemId(TEXT("Item_Flask_Oil"));
	FGridResolvedItem Resolved;
	if (!TestTrue(TEXT("Canonical N0 consumable resolves"), RegistryScope.Registry->ResolveItem(ItemId, 0, Resolved))) return false;
	FGridCombatActionDefinition Definition;
	if (!TestTrue(TEXT("Canonical detailed QuickItem action"), RegistryScope.Registry->ResolveDetailedNonArmAction(ItemId, 0, TEXT("Action_Alchemist_OilSlick"), Definition))) return false;
	TestTrue(TEXT("Only the authored oil action is admitted"), UGridTurnManagerComponent::IsExplorationOilSlickAction(Definition));
	FGridCombatActionDefinition Altered = Definition;
	Altered.SurfaceEffects.Reset();
	TestFalse(TEXT("A different surface payload is never admitted"),
		UGridTurnManagerComponent::IsExplorationOilSlickAction(Altered));

	FGridItemInstance Flask;
	Flask.RuntimeObjectId = FGuid::NewGuid();
	Flask.ItemDefinitionId = ItemId;
	Flask.Quantity = 2;
	Flask.OwnerType = EGridItemOwnerType::World;
	if (!TestTrue(TEXT("Add two flasks"), Inventory->AddItemToCharacterInventory(0, Flask))) return false;
	if (!TestTrue(TEXT("Bind oil to hotbar"), Inventory->SetCharacterCombatHotbarBindingFromItem(
		0, 1, Flask, EGridEquipmentSlot::None))) return false;

	Fixture.TurnManager->bCombatActive = false;
	Fixture.TurnManager->CurrentPhase = EGridCombatPhase::Exploration;
	const int32 RoundBefore = Fixture.TurnManager->RoundNumber;
	const int32 ActionPointsBefore = Fixture.TurnManager->PlayerCharacterTurnStates[0].RemainingActionPoints;
	Fixture.Hud->RefreshFromSources();
	if (!TestTrue(TEXT("Oil hotbar resolves and enables outside combat"),
		Fixture.Hud->View.Actions.IsValidIndex(1) && Fixture.Hud->View.Actions[1].bResolved &&
		Fixture.Hud->View.Actions[1].Action.bEnabled)) return false;
	TestEqual(TEXT("No exploration AP cost"), Fixture.Hud->View.Actions[1].Action.CurrentActionPointCost, 0);
	TestEqual(TEXT("Correct authored action identity"), Fixture.Hud->View.Actions[1].Action.Definition.ActionId,
		FName(TEXT("Action_Alchemist_OilSlick")));
	FGridCombatActionRequestResult Aim;
	if (!TestTrue(TEXT("Enter existing cursor targeting"), Fixture.Hud->RequestHotbarSlot(1, Aim))) return false;
	TestTrue(TEXT("Targeting pending"), Fixture.Hud->IsCombatActionTargetingActive());
	TestEqual(TEXT("Aiming does not consume"), Inventory->CountItemDefinitionInCharacterInventory(0, Flask.ItemDefinitionId), 2);
	TestEqual(TEXT("Aiming does not play splash"), Fixture.Runtime->GetOilSplashPresentationCount(), 0);

	FGridCombatActionRequestResult Invalid;
	TestFalse(TEXT("Out-of-grid target rejected"), Fixture.Hud->ConfirmCombatActionTarget(FIntPoint(100, 100), Invalid));
	TestEqual(TEXT("Invalid target is free"), Inventory->CountItemDefinitionInCharacterInventory(0, Flask.ItemDefinitionId), 2);
	TestTrue(TEXT("Invalid target keeps targeting"), Fixture.Hud->IsCombatActionTargetingActive());

	const FIntPoint Target(1, 2);
	if (!TestTrue(TEXT("Preview for existing area succeeds"),
		Fixture.Hud->UpdateCombatActionTargetingPreview(Target))) return false;
	TestTrue(TEXT("Preview marked valid"), Fixture.Hud->TargetingPreview.bValid);
	TestEqual(TEXT("Three walkable cells in radius-one area"), Fixture.Hud->TargetingPreview.AffectedCells.Num(), 4);
	FGridCombatActionRequestResult Confirmed;
	if (!TestTrue(TEXT("Oil use resolves outside combat"),
		Fixture.Hud->ConfirmCombatActionTarget(Target, Confirmed))) return false;
	TestTrue(TEXT("Accepted result"), Confirmed.bAccepted);
	TestFalse(TEXT("Cursor targeting closes"), Fixture.Hud->IsCombatActionTargetingActive());
	TestEqual(TEXT("Exactly one flask spent"),
		Inventory->CountItemDefinitionInCharacterInventory(0, Flask.ItemDefinitionId), 1);
	TestEqual(TEXT("No combat turn started"), Fixture.TurnManager->bCombatActive, false);
	TestEqual(TEXT("Round unaffected"), Fixture.TurnManager->RoundNumber, RoundBefore);
	TestEqual(TEXT("AP unaffected"),
		Fixture.TurnManager->PlayerCharacterTurnStates[0].RemainingActionPoints, ActionPointsBefore);
	const FGridCombatSurfaceState* Applied = Fixture.Runtime->FindCombatSurfaceAtCell(Target.X, Target.Y);
	TestTrue(TEXT("RPG03.6 authoritative oil surface present"),
		Applied && Applied->SurfaceType == EGridCombatSurfaceType::Oil && Applied->RemainingRounds == 4);
	TestEqual(TEXT("Exploration oil flask must be visible in flight"),
		Fixture.Runtime->GetActiveOilFlaskProjectileCount(), 1);
	if (Fixture.Runtime->GetActiveOilFlaskProjectileCount() > 0)
	{
		TestEqual(TEXT("No splash in flight"), Fixture.Runtime->GetOilSplashPresentationCount(), 0);
		for (int32 Step = 0; Step < 180 && Fixture.Runtime->GetActiveOilFlaskProjectileCount() > 0; ++Step)
		{
			Fixture.Runtime->UpdateOilFlaskFlight();
		}
	}
	TestEqual(TEXT("One visible splash after impact"), Fixture.Runtime->GetOilSplashPresentationCount(), 1);
	TestTrue(TEXT("Oil decals on ground"), Fixture.Runtime->GetActiveOilDecalCount() > 0);

	UGridEventFeedSubsystem* Feed = Fixture.TestWorld.World->GetSubsystem<UGridEventFeedSubsystem>();
	if (!TestNotNull(TEXT("Event feed"), Feed)) return false;
	int32 Events = 0;
	for (const FGridHudEventEntry& Entry : Feed->GetEntries())
	{
		if (Entry.EventCode == FName(TEXT("Combat.Surface.OilSpread"))) ++Events;
	}
	TestEqual(TEXT("One event on confirmation"), Events, 1);
	FString OwnershipError;
	TestTrue(TEXT("Item ownership invariant"), Inventory->ValidateInventoryOwnership(OwnershipError));

	// Cancellation and a second target prove that no hidden combat turn is needed.
	FGridCombatActionRequestResult SecondAim;
	TestTrue(TEXT("Second flask can be aimed"), Fixture.Hud->RequestHotbarSlot(1, SecondAim));
	Fixture.Hud->CancelCombatActionTargeting();
	TestEqual(TEXT("Cancellation consumes nothing"),
		Inventory->CountItemDefinitionInCharacterInventory(0, Flask.ItemDefinitionId), 1);
	Fixture.Hud->RequestHotbarSlot(1, SecondAim);
	FGridCombatActionRequestResult SecondUse;
	TestTrue(TEXT("Second flask can be used"), Fixture.Hud->ConfirmCombatActionTarget(FIntPoint(1, 2), SecondUse));
	TestEqual(TEXT("Last flask spent"),
		Inventory->CountItemDefinitionInCharacterInventory(0, Flask.ItemDefinitionId), 0);
	TestFalse(TEXT("Empty stack removes its hotbar shortcut"),
		Fixture.Hud->View.Actions[1].bHasBinding);
	return true;
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FARMEMENT01172BCombatCatalyst,
	"Grimrock.RPG.ARMEMENT01.17.2B.CatalystCombatHotbar",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FARMEMENT01172BCombatCatalyst::RunTest(const FString&)
{
	FGridCombatHudFixture Fixture(0);
	if (!TestTrue(TEXT("Real combat fixture ready"), Fixture.IsReady())) return false;
	FGridCanonicalLootTestScope RegistryScope;
	if (!TestTrue(TEXT("Real canonical surface registry"), RegistryScope.Attach(Fixture.TestWorld.World))) return false;
	UGridPartyInventoryComponent* Inventory = Fixture.Party->PartyInventoryComponent.Get();
	// This surface test does not exercise the unrelated synthetic sword.
	Inventory->PartyInventoryState.ActiveEquipment[0].MainHand = FGridItemInstance();
	const FName ItemId(TEXT("Item_SurfaceCatalyst_01"));
	FGridResolvedItem Resolved;
	if (!TestTrue(TEXT("Canonical N0 consumable resolves"), RegistryScope.Registry->ResolveItem(ItemId, 0, Resolved))) return false;
	FGridCombatActionDefinition Definition;
	if (!TestTrue(TEXT("Canonical detailed QuickItem action"), RegistryScope.Registry->ResolveDetailedNonArmAction(ItemId, 0, TEXT("Action_Mage_SurfaceCatalyst_01"), Definition))) return false;
	TestEqual(TEXT("Fire reaction action"), Definition.SurfaceInteraction, EGridCombatSurfaceInteraction::Fire);
	TestEqual(TEXT("Square-area targeting"), Definition.TargetingPolicy, EGridCombatTargetingPolicy::Area);
	TestEqual(TEXT("Square radius one"), Definition.AreaRadiusCells, 1);
	TestTrue(TEXT("No-reaction targeting is an approved outcome"), Definition.bAllowNoSurfaceReaction);

	FGridItemInstance Item;
	Item.RuntimeObjectId = FGuid::NewGuid();
	Item.ItemDefinitionId = ItemId;
	Item.OwnerType = EGridItemOwnerType::World;
	Item.Quantity = 2;
	if (!TestTrue(TEXT("Two catalyst units in inventory"), Inventory->AddItemToCharacterInventory(0, Item))) return false;
	if (!TestTrue(TEXT("Bind catalyst to hotbar"), Inventory->SetCharacterCombatHotbarBindingFromItem(
		0, 1, Item, EGridEquipmentSlot::None))) return false;
	Fixture.Hud->RefreshFromSources();

	const FIntPoint Target(1, 2);
	FGridCombatSurfaceEffectProfile Oil;
	Oil.SurfaceType = EGridCombatSurfaceType::Oil;
	Oil.DurationRounds = 4;
	Oil.TraversalCostModifier = 1;
	const FGridResolvedCombatModifiers Modifiers;
	if (!TestTrue(TEXT("Prepare existing RPG03.6 oil for catalyst"),
		Fixture.Runtime->ApplyCombatSurfaceAtCell(Target.X, Target.Y, Oil, Fixture.CharacterIds[0],
			FName(TEXT("Action_Alchemist_OilSlick")), Modifiers))) return false;
	FGridCombatSurfaceEffectProfile Poison;
	Poison.SurfaceType = EGridCombatSurfaceType::Poison;
	Poison.DurationRounds = 4;
	if (!TestTrue(TEXT("Prepare poison inside catalyst area"),
		Fixture.Runtime->ApplyCombatSurfaceAtCell(2, 2, Poison, Fixture.CharacterIds[0],
			FName(TEXT("PoisonTest")), Modifiers))) return false;
	FGridCombatSurfaceEffectProfile Ice;
	Ice.SurfaceType = EGridCombatSurfaceType::Ice;
	Ice.DurationRounds = 3;
	if (!TestTrue(TEXT("Prepare ice inside catalyst area"),
		Fixture.Runtime->ApplyCombatSurfaceAtCell(0, 2, Ice, Fixture.CharacterIds[0],
			FName(TEXT("IceTest")), Modifiers))) return false;

	if (!TestTrue(TEXT("Combat hotbar catalyst action resolves"), Fixture.Hud->View.Actions.IsValidIndex(1) &&
		Fixture.Hud->View.Actions[1].bResolved && Fixture.Hud->View.Actions[1].Action.bEnabled))
		return false;
	TestEqual(TEXT("Combat catalyst costs two AP"), Fixture.Hud->View.Actions[1].Action.CurrentActionPointCost, 2);
	const int32 ActionPointsBefore = Fixture.TurnManager->PlayerCharacterTurnStates[0].RemainingActionPoints;
	FGridCombatActionRequestResult Aim;
	if (!TestTrue(TEXT("Click enters canonical targeting"), Fixture.Hud->RequestHotbarSlot(1, Aim))) return false;
	TestEqual(TEXT("Aiming does not spend item"),
		Inventory->CountItemDefinitionInCharacterInventory(0, ItemId), 2);
	FGridCombatActionRequestResult Invalid;
	TestFalse(TEXT("Invalid target rejected"), Fixture.Hud->ConfirmCombatActionTarget(FIntPoint(100,100), Invalid));
	TestEqual(TEXT("Rejection spends nothing"),
		Inventory->CountItemDefinitionInCharacterInventory(0, ItemId), 2);

	FGridCombatActionTargetingPreview ZonePreview;
	if (!TestTrue(TEXT("Preview area around edge cell"),
		Fixture.TurnManager->BuildCombatActionTargetingPreview(0, Definition.ActionId,
			EGridCombatActionSourcePolicy::QuickItem, ItemId, EGridEquipmentSlot::None,
			Target, ZonePreview))) return false;
	TestEqual(TEXT("Edge-clipped 3x3 has six traversable cells"), ZonePreview.AffectedCells.Num(), 6);
	FGridCombatActionRequestResult Confirmed;
	if (!TestTrue(TEXT("Apply canonical Fire reaction at valid cell"),
		Fixture.Hud->ConfirmCombatActionTarget(Target, Confirmed))) return false;
	TestTrue(TEXT("Combat action accepted"), Confirmed.bAccepted);
	const FGridCombatSurfaceState* Surface = Fixture.Runtime->FindCombatSurfaceAtCell(Target.X, Target.Y);
	TestTrue(TEXT("Oil changed to canonical Fire, no new surface type invented"),
		Surface && Surface->SurfaceType == EGridCombatSurfaceType::Fire);
	const FGridCombatSurfaceState* PoisonOutput = Fixture.Runtime->FindCombatSurfaceAtCell(2, 2);
	TestTrue(TEXT("Poison reacted within same catalyst throw"),
		PoisonOutput && PoisonOutput->SurfaceType == EGridCombatSurfaceType::Fire);
	const FGridCombatSurfaceState* IceOutput = Fixture.Runtime->FindCombatSurfaceAtCell(0, 2);
	TestTrue(TEXT("Ice melted within same catalyst throw"),
		IceOutput && IceOutput->SurfaceType == EGridCombatSurfaceType::Water);
	TestNull(TEXT("Dry part of catalyst area stays dry"),
		Fixture.Runtime->FindCombatSurfaceAtCell(0, 1));
	TestEqual(TEXT("Catalysed Fire has two periodic Fire damage per round"),
		Surface ? Surface->PeriodicDamagePerRound : -1, 2);
	const int32 MonsterHealthBeforeFireTick = Fixture.Monster->CurrentHealth;
	Fixture.TurnManager->ResolveCombatSurfaceRound();
	TestTrue(TEXT("Monster standing in ignited oil takes real periodic damage"),
		Fixture.Monster->CurrentHealth < MonsterHealthBeforeFireTick);
	TestEqual(TEXT("Exactly one catalyst spent"),
		Inventory->CountItemDefinitionInCharacterInventory(0, ItemId), 1);
	TestEqual(TEXT("Exactly two AP spent"),
		Fixture.TurnManager->PlayerCharacterTurnStates[0].RemainingActionPoints, ActionPointsBefore - 2);
	TestEqual(TEXT("No oil flask splash for catalyst"), Fixture.Runtime->GetOilSplashPresentationCount(), 0);
	TestFalse(TEXT("Catalyst doesn't grant N2+ talent"), Definition.Requirements.Num() > 0);

	// No eligible reaction remains in the second clipped area: valid Fizzle, still paid.
	FGridCombatSurfaceEffectProfile Water;
	Water.SurfaceType = EGridCombatSurfaceType::Water;
	Water.DurationRounds = 3;
	if (!TestTrue(TEXT("Prepare non-reactive water"),
		Fixture.Runtime->ApplyCombatSurfaceAtCell(Target.X, Target.Y, Water, Fixture.CharacterIds[0],
			FName(TEXT("WaterTest")), Modifiers))) return false;
	FGridCombatActionRequestResult Aim2;
	if (TestTrue(TEXT("Remaining unit can enter targeting"), Fixture.Hud->RequestHotbarSlot(1, Aim2)))
	{
		FGridCombatActionRequestResult WaterResult;
		TestTrue(TEXT("Non-reactive water and dry ground still accept catalyst"), Fixture.Hud->ConfirmCombatActionTarget(Target, WaterResult));
		TestEqual(TEXT("One catalyst consumed even when no cell reacts"),
			Inventory->CountItemDefinitionInCharacterInventory(0, ItemId), 0);
		TestEqual(TEXT("Two AP consumed for valid Fizzle"),
			Fixture.TurnManager->PlayerCharacterTurnStates[0].RemainingActionPoints, ActionPointsBefore - 4);
		TestTrue(TEXT("Water remains Water"),
			Fixture.Runtime->FindCombatSurfaceAtCell(Target.X, Target.Y) &&
			Fixture.Runtime->FindCombatSurfaceAtCell(Target.X, Target.Y)->SurfaceType == EGridCombatSurfaceType::Water);
		Fixture.Hud->CancelCombatActionTargeting();
	}
	FString Ownership;
	TestTrue(TEXT("No orphan inventory item"), Inventory->ValidateInventoryOwnership(Ownership));
	return true;
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FARMEMENT01173BExplorationCatalyst,
	"Grimrock.RPG.ARMEMENT01.17.3B.ExplorationCatalyst",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FARMEMENT01173BExplorationCatalyst::RunTest(const FString&)
{
	FGridCombatHudFixture Fixture(0);
	if (!TestTrue(TEXT("Real-world exploration fixture"), Fixture.IsReady())) return false;
	FGridCanonicalLootTestScope RegistryScope;
	if (!TestTrue(TEXT("Real canonical surface registry"), RegistryScope.Attach(Fixture.TestWorld.World))) return false;
	UGridPartyInventoryComponent* Inventory = Fixture.Party->PartyInventoryComponent.Get();
	// This surface test does not exercise the unrelated synthetic sword.
	Inventory->PartyInventoryState.ActiveEquipment[0].MainHand = FGridItemInstance();
	const FName ItemId(TEXT("Item_SurfaceCatalyst_01"));
	FGridResolvedItem Resolved;
	if (!TestTrue(TEXT("Canonical N0 consumable resolves"), RegistryScope.Registry->ResolveItem(ItemId, 0, Resolved))) return false;
	FGridItemInstance Item;
	Item.RuntimeObjectId = FGuid::NewGuid();
	Item.ItemDefinitionId = ItemId;
	Item.OwnerType = EGridItemOwnerType::World;
	Item.Quantity = 2;
	if (!TestTrue(TEXT("Own exactly two bottles"), Inventory->AddItemToCharacterInventory(0, Item)) ||
		!TestTrue(TEXT("Bind exploration catalyst"), Inventory->SetCharacterCombatHotbarBindingFromItem(
			0, 1, Item, EGridEquipmentSlot::None))) return false;

	// All authority executes without combat rounds or action points.
	Fixture.TurnManager->bCombatActive = false;
	FGridCombatSurfaceEffectProfile Poison;
	Poison.SurfaceType = EGridCombatSurfaceType::Poison;
	Poison.DurationRounds = 4;
	FGridCombatSurfaceEffectProfile Ice;
	Ice.SurfaceType = EGridCombatSurfaceType::Ice;
	Ice.DurationRounds = 3;
	const FGridResolvedCombatModifiers NoModifiers;
	if (!TestTrue(TEXT("Poison under monster"), Fixture.Runtime->ApplyCombatSurfaceAtCell(
			1, 2, Poison, Fixture.CharacterIds[0], TEXT("PoisonTest"), NoModifiers)) ||
		!TestTrue(TEXT("Ice inside catalyst area"), Fixture.Runtime->ApplyCombatSurfaceAtCell(
			2, 2, Ice, Fixture.CharacterIds[0], TEXT("IceTest"), NoModifiers))) return false;
	Fixture.Hud->RefreshFromSources();
	if (!TestTrue(TEXT("Exploration action available"), Fixture.Hud->View.Actions.IsValidIndex(1) &&
			Fixture.Hud->View.Actions[1].bResolved && Fixture.Hud->View.Actions[1].Action.bEnabled)) return false;
	TestEqual(TEXT("No AP exploration cost"), Fixture.Hud->View.Actions[1].Action.CurrentActionPointCost, 0);
	const int32 BeforeAP = Fixture.TurnManager->PlayerCharacterTurnStates[0].RemainingActionPoints;
	const int32 MonsterBefore = Fixture.Monster->CurrentHealth;
	FGridCombatActionRequestResult Begin;
	if (!TestTrue(TEXT("Click begins exploration targeting"), Fixture.Hud->RequestHotbarSlot(1, Begin))) return false;
	FGridCombatActionRequestResult Rejected;
	TestFalse(TEXT("Out of bounds rejected"), Fixture.Hud->ConfirmCombatActionTarget(FIntPoint(80, 80), Rejected));
	TestEqual(TEXT("Invalid preview does not consume bottle"),
		Inventory->CountItemDefinitionInCharacterInventory(0, ItemId), 2);

	FGridCombatActionRequestResult Applied;
	if (!TestTrue(TEXT("Catalyst reacts outside combat"), Fixture.Hud->ConfirmCombatActionTarget(FIntPoint(1, 2), Applied))) return false;
	TestTrue(TEXT("Exploration result accepted"), Applied.bAccepted);
	TestEqual(TEXT("Exactly one bottle consumed"),
		Inventory->CountItemDefinitionInCharacterInventory(0, ItemId), 1);
	TestEqual(TEXT("Exploration spends no AP"),
		Fixture.TurnManager->PlayerCharacterTurnStates[0].RemainingActionPoints, BeforeAP);
	const FGridCombatSurfaceState* Fire = Fixture.Runtime->FindCombatSurfaceAtCell(1, 2);
	const FGridCombatSurfaceState* Water = Fixture.Runtime->FindCombatSurfaceAtCell(2, 2);
	TestTrue(TEXT("Poison became damaging Fire"), Fire &&
		Fire->SurfaceType == EGridCombatSurfaceType::Fire && Fire->PeriodicDamagePerRound == 2);
	TestTrue(TEXT("Ice melted into Water"), Water && Water->SurfaceType == EGridCombatSurfaceType::Water);
	TestTrue(TEXT("Monster took immediate poisonous explosion damage"),
		Fixture.Monster->CurrentHealth < MonsterBefore);
	TestTrue(TEXT("Fire has exploration seconds"), Fire && FMath::IsNearlyEqual(Fire->RemainingSurfaceSeconds, 24.f));

	// A six-second exploration interval advances Fire and Water, without AP.
	TestEqual(TEXT("No surface expired after six seconds"), Fixture.Runtime->AdvanceExplorationOilTime(6.f), 0);
	Fire = Fixture.Runtime->FindCombatSurfaceAtCell(1, 2);
	TestTrue(TEXT("Fire has three rounds and 18 seconds"), Fire &&
		Fire->RemainingRounds == 3 && FMath::IsNearlyEqual(Fire->RemainingSurfaceSeconds, 18.f));
	Water = Fixture.Runtime->FindCombatSurfaceAtCell(2, 2);
	TestTrue(TEXT("Water also ages out of combat"), Water && Water->RemainingRounds == 2);

	Fixture.Hud->RefreshFromSources();
	FGridCombatActionRequestResult BeginFizzle;
	if (!TestTrue(TEXT("Second bottle can be aimed at nonreactive terrain"),
		Fixture.Hud->RequestHotbarSlot(1, BeginFizzle))) return false;
	FGridCombatActionRequestResult Fizzle;
	if (!TestTrue(TEXT("Fizzle is still a successful use"),
		Fixture.Hud->ConfirmCombatActionTarget(FIntPoint(1, 2), Fizzle))) return false;
	TestTrue(TEXT("Second result accepted"), Fizzle.bAccepted);
	TestEqual(TEXT("Fizzle consumes final bottle"),
		Inventory->CountItemDefinitionInCharacterInventory(0, ItemId), 0);
	TestEqual(TEXT("Fizzle consumes zero exploration AP"),
		Fixture.TurnManager->PlayerCharacterTurnStates[0].RemainingActionPoints, BeforeAP);
	FString Ownership;
	TestTrue(TEXT("No orphan after exploration uses"), Inventory->ValidateInventoryOwnership(Ownership));
	return true;
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FARMEMENTLOT02191HandProjection,
	"Grimrock.RPG.ARMEMENT.LOT02.19.1.HandAttackProjection",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FARMEMENTLOT02191HandProjection::RunTest(const FString&)
{
	const FGuid MainGuid(19,1,1,1), OffGuid(19,1,1,2);
	auto MakeAction = [](FName Id, FName SourceId, const FGuid& RuntimeId, EGridEquipmentSlot Hand)
	{
		FGridAvailableCombatAction Action;
		Action.Definition.ActionId = Id;
		Action.Definition.SourcePolicy = EGridCombatActionSourcePolicy::Equipment;
		Action.Definition.ResolutionProfile = EGridCombatActionResolutionProfile::Attack;
		Action.SourceDefinitionId = SourceId;
		Action.SourceRuntimeId = RuntimeId;
		Action.SourceEquipmentSlot = Hand;
		Action.bEnabled = true;
		return Action;
	};
	TArray<FGridAvailableCombatAction> Catalog;
	Catalog.Add(MakeAction(TEXT("Attack_One"), TEXT("Weapon_One"), MainGuid, EGridEquipmentSlot::MainHand));
	Catalog.Add(MakeAction(TEXT("Attack_Two"), TEXT("Weapon_Two"), OffGuid, EGridEquipmentSlot::OffHand));
	FGridAvailableCombatAction Unarmed;
	Unarmed.Definition.ActionId = TEXT("Attack_Unarmed");
	Unarmed.Definition.SourcePolicy = EGridCombatActionSourcePolicy::Universal;
	Catalog.Add(Unarmed);

	TArray<FGridCombatHotbarBinding> Bindings;
	Bindings.SetNum(4);
	for (int32 Index = 0; Index < Bindings.Num(); ++Index) Bindings[Index].Reset(Index);
	Bindings[0].ActionId = FGridCombatHotbarBinding::MakePrimaryAttackActionId();
	Bindings[0].SourcePolicy = EGridCombatActionSourcePolicy::Universal;
	auto Project = [&Catalog](const TArray<FGridCombatHotbarBinding>& Source)
	{
		TArray<FGridCombatHudActionView> Views;
		FGridCombatHudViewModelBuilder::BuildHotbarActions(Source, Catalog, Views);
		FGridCombatHudViewModelBuilder::ProjectPrimaryEquippedAttack(Catalog, Views);
		return Views;
	};

	TArray<FGridCombatHudActionView> Views = Project(Bindings);
	if (!TestEqual(TEXT("MainHand alone is the one normal attack"), Views[0].Action.SourceEquipmentSlot, EGridEquipmentSlot::MainHand) ||
		!TestFalse(TEXT("No automatic OffHand button next to primary"), Views[1].bHasBinding) ||
		!TestFalse(TEXT("All other unused shortcuts stay empty"), Views[2].bHasBinding || Views[3].bHasBinding))
		return false;

	// A separate equipped OffHand source exists internally, but the normal
	// combat bar always projects just one basic attack: dual > main > off.
	Catalog.Add(MakeAction(FGridDualWieldPolicy::ActionId(), TEXT("Weapon_One"), MainGuid, EGridEquipmentSlot::MainHand));
	Views = Project(Bindings);
	if (!TestEqual(TEXT("Two weapons make one combined primary shortcut"),
			Views[0].Action.Definition.ActionId, FGridDualWieldPolicy::ActionId()) ||
		!TestFalse(TEXT("No automatic independent MainHand icon"), Views[1].bHasBinding) ||
		!TestFalse(TEXT("No automatic independent OffHand icon"), Views[2].bHasBinding) ||
		!TestTrue(TEXT("No saved binding was synthesized"), Bindings[1].IsEmpty() && Bindings[2].IsEmpty()))
		return false;

	FGridCombatHotbarBinding User;
	User.Reset(1);
	User.ActionId = TEXT("Attack_Unarmed");
	User.SourcePolicy = EGridCombatActionSourcePolicy::Universal;
	Bindings[1] = User;
	Views = Project(Bindings);
	if (!TestTrue(TEXT("An explicitly saved action remains in shortcut 2"), Views[1].bResolved &&
			Views[1].Action.Definition.ActionId == User.ActionId) ||
		!TestFalse(TEXT("A user binding does not generate a substitute OffHand"), Views[2].bHasBinding))
		return false;

	// Existing manually saved weapon bindings are a deliberate customization,
	// not a projected duplicate. They are preserved for SaveGame compatibility.
	Bindings[3].ActionId = Catalog[1].Definition.ActionId;
	Bindings[3].SourcePolicy = EGridCombatActionSourcePolicy::Equipment;
	Bindings[3].SourceDefinitionId = Catalog[1].SourceDefinitionId;
	Bindings[3].PreferredSourceRuntimeId = OffGuid;
	Bindings[3].PreferredEquipmentSlot = EGridEquipmentSlot::OffHand;
	Views = Project(Bindings);
	if (!TestTrue(TEXT("Explicit old OffHand binding is preserved"), Views[3].bResolved &&
			Views[3].Action.SourceRuntimeId == OffGuid) ||
		!TestFalse(TEXT("No automatic extra attack in free slot 3"), Views[2].bHasBinding))
		return false;

	Bindings[1].Reset(1);
	Bindings[3].Reset(3);
	Catalog.RemoveAt(3); // Remove the combined attack.
	Views = Project(Bindings);
	TestEqual(TEXT("Without dual mode the only normal action is MainHand"),
		Views[0].Action.SourceEquipmentSlot, EGridEquipmentSlot::MainHand);
	TestFalse(TEXT("OffHand is not automatically duplicated while MainHand is active"), Views[1].bHasBinding);
	Catalog.RemoveAt(0);
	Views = Project(Bindings);
	TestEqual(TEXT("Without MainHand, OffHand becomes the only normal attack"),
		Views[0].Action.SourceEquipmentSlot, EGridEquipmentSlot::OffHand);
	TestFalse(TEXT("OffHand primary is never duplicated"), Views[1].bHasBinding);
	Catalog.RemoveAt(0);
	Views = Project(Bindings);
	TestEqual(TEXT("Without weapons, the primary action falls back to unarmed"),
		Views[0].Action.Definition.ActionId, FName(TEXT("Attack_Unarmed")));
	TestFalse(TEXT("All other unassigned slots remain empty without weapons"), Views[1].bHasBinding);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FARMEMENTLOT02191ShadowCombat,
	"Grimrock.RPG.ARMEMENT.LOT02.19.1.ShadowN1OffHandCombat",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FARMEMENTLOT02191ShadowCombat::RunTest(const FString&)
{
	FGridCombatHudFixture Fixture(0);
	if (!TestTrue(TEXT("Combat world and HUD are ready"), Fixture.IsReady())) return false;
	FGridCanonicalLootTestScope RegistryScope;
	if (!TestTrue(TEXT("Production ItemSystem attached to MON12 world"),
		RegistryScope.Attach(Fixture.TestWorld.World))) return false;
	FGridResolvedItem Dagger, MainGauche;
	if (!TestTrue(TEXT("Real ARM001 Dagger N1 resolves canonically"),
		RegistryScope.Registry->ResolveItem(TEXT("Weapon_Dagger_01"), 1, Dagger)) ||
		!TestTrue(TEXT("Real ARM013 Main-gauche N1 resolves canonically"),
			RegistryScope.Registry->ResolveItem(TEXT("Weapon_MainGauche_01"), 1, MainGauche)) ||
		!TestTrue(TEXT("Main-gauche is canonical ARM with an actual OffHand attack"),
			Dagger.bIsArmament && MainGauche.bIsArmament &&
			MainGauche.Weapon.HasAttackSourceInHand(EGridEquipmentSlot::OffHand)))
		return false;

	UGridPartyInventoryComponent* Inventory = Fixture.Party->PartyInventoryComponent;
	auto ItemFor = [&Fixture](const FGridResolvedItem& Definition, const FGuid& Id, EGridEquipmentSlot Slot)
	{
		FGridItemInstance Item;
		Item.RuntimeObjectId = Id;
		Item.ItemDefinitionId = Definition.ItemId;
		Item.ItemLevel = 1;
		Item.Quantity = 1;
		Item.OwnerType = EGridItemOwnerType::EquipmentSlot;
		Item.OwnerGuid = Fixture.CharacterIds[0];
		Item.OwnerCharacterIndex = 0;
		Item.EquipmentSlot = Slot;
		return Item;
	};
	const FGridItemInstance Main = ItemFor(Dagger, FGuid(19, 1, 2, 1), EGridEquipmentSlot::MainHand);
	const FGridItemInstance Off = ItemFor(MainGauche, FGuid(19, 1, 2, 2), EGridEquipmentSlot::OffHand);
	Inventory->PartyInventoryState.ActiveEquipment[0].MainHand = Main;
	Inventory->PartyInventoryState.ActiveEquipment[0].OffHand = Off;

	Fixture.Hud->RefreshFromSources();
	TArray<FGridAvailableCombatAction> Available;
	Fixture.TurnManager->GetAvailableCombatActions(0, Available);
	const FGridAvailableCombatAction* Secondary = Available.FindByPredicate(
		[&Off](const FGridAvailableCombatAction& A)
		{
			return A.Definition.SourcePolicy == EGridCombatActionSourcePolicy::Equipment &&
				A.Definition.ResolutionProfile == EGridCombatActionResolutionProfile::Attack &&
				A.SourceEquipmentSlot == EGridEquipmentSlot::OffHand &&
				A.SourceRuntimeId == Off.RuntimeObjectId;
		});
	if (!TestNotNull(TEXT("TurnManager retains the actual physical OffHand profile"), Secondary) ||
		!TestEqual(TEXT("Independent underlying Main-gauche attack still costs 2 AP"),
			Secondary->CurrentActionPointCost, 2) ||
		!TestTrue(TEXT("Both equipped weapons select one combined basic attack in slot 1"),
			Fixture.Hud->View.Actions[0].Action.Definition.ActionId == FGridDualWieldPolicy::ActionId() &&
			Fixture.Hud->View.Actions[0].Action.SourceDefinitionId == Main.ItemDefinitionId) ||
		!TestFalse(TEXT("No automatically projected MainHand shortcut"), Fixture.Hud->View.Actions[1].bHasBinding) ||
		!TestFalse(TEXT("No automatically projected OffHand shortcut"), Fixture.Hud->View.Actions[2].bHasBinding) ||
		!TestTrue(TEXT("Empty customizable slots remain unmodified in SaveGame"),
			Inventory->PartyInventoryState.ActiveCharacters[0].CombatHotbarSlots[1].IsEmpty() &&
			Inventory->PartyInventoryState.ActiveCharacters[0].CombatHotbarSlots[2].IsEmpty()))
		return false;

	FGridCombatActionRequestResult Result;
	if (!TestTrue(TEXT("The one combined primary action executes"), Fixture.Hud->RequestHotbarSlot(0, Result)))
		return false;
	TestEqual(TEXT("The final physical strike is the OffHand weapon"),
		Result.AttackRequest.OffensiveEquipmentSlot, EGridEquipmentSlot::OffHand);
	TestEqual(TEXT("The second physical source is Main-gauche"),
		Result.AttackRequest.OffensiveItemDefinitionId, Off.ItemDefinitionId);
	TestEqual(TEXT("Only three AP spent for the entire two-weapon action"),
		Fixture.Hud->View.PartyMembers[0].RemainingActionPoints, 1);

	FGridCombatHotbarBinding User;
	User.Reset(1); User.ActionId = TEXT("Attack_Unarmed");
	User.SourcePolicy = EGridCombatActionSourcePolicy::Universal;
	if (!TestTrue(TEXT("User customizes shortcut 2"), Inventory->SetCharacterCombatHotbarBinding(0, 1, User))) return false;
	Fixture.Hud->RefreshFromSources();
	TestTrue(TEXT("Saved custom shortcut remains assigned"),
		Fixture.Hud->View.Actions[1].bResolved &&
		Fixture.Hud->View.Actions[1].Action.Definition.ActionId == FName(TEXT("Attack_Unarmed")));
	TestFalse(TEXT("No auto hand attacks appear in otherwise free slots"),
		Fixture.Hud->View.Actions[2].bHasBinding || Fixture.Hud->View.Actions[3].bHasBinding);
	// Preserve an old intentionally pinned weapon action. This is not an
	// automatic shortcut and is not deleted from the player's SaveGame.
	if (!TestTrue(TEXT("Legacy explicit weapon shortcut remains save-compatible"),
		Inventory->SetCharacterCombatHotbarBindingFromItem(0, 4, Off, EGridEquipmentSlot::OffHand))) return false;
	Fixture.Hud->RefreshFromSources();
	TestTrue(TEXT("Only explicitly pinned OffHand remains in shortcut 5"),
		Fixture.Hud->View.Actions[4].bResolved &&
		Fixture.Hud->View.Actions[4].Action.SourceRuntimeId == Off.RuntimeObjectId);
	TestFalse(TEXT("Pinning equipment never generates automatic duplicates"),
		Fixture.Hud->View.Actions[2].bHasBinding || Fixture.Hud->View.Actions[3].bHasBinding);

	FGridCombatHotbarBinding Saved;
	Inventory->GetCharacterCombatHotbarBinding(0, 4, Saved);
	TestEqual(TEXT("Pinned item keeps its runtime GUID"), Saved.PreferredSourceRuntimeId, Off.RuntimeObjectId);

	Inventory->ClearCharacterCombatHotbarBinding(0, 4);
	Inventory->PartyInventoryState.ActiveEquipment[0].MainHand = FGridItemInstance();
	Fixture.Hud->RefreshFromSources();
	TestEqual(TEXT("Empty MainHand makes OffHand the primary attack"),
		Fixture.Hud->View.Actions[0].Action.SourceEquipmentSlot, EGridEquipmentSlot::OffHand);
	TestFalse(TEXT("No extra basic attack when OffHand is primary"),
		Fixture.Hud->View.Actions[2].bHasBinding);

	// Passive shield, incompatible MainHand-only dagger and a two-handed
	// weapon must never create a fabricated secondary strike.
	FGridResolvedItem Shield, Assassin, GreatAxe;
	if (!TestTrue(TEXT("Canonical passive shield N1"),
		RegistryScope.Registry->ResolveItem(TEXT("Weapon_RoundShield_01"), 1, Shield)) ||
		!TestTrue(TEXT("Canonical MainHand Assassin Dagger N1"),
			RegistryScope.Registry->ResolveItem(TEXT("Weapon_AssassinDagger_01"), 1, Assassin)) ||
		!TestTrue(TEXT("Canonical two-handed Great Axe N1"),
			RegistryScope.Registry->ResolveItem(TEXT("Weapon_GreatAxe_01"), 1, GreatAxe)) ||
		!TestTrue(TEXT("Shield is a passive canonical ARM"),
			Shield.bIsArmament && Shield.Weapon.Kind == EGridArmamentKind::Shield) ||
		!TestTrue(TEXT("Great Axe retains a two-handed policy"),
			GreatAxe.bIsArmament && GreatAxe.Weapon.HandPolicy == EGridHandPolicy::TwoHanded) ||
		!TestFalse(TEXT("Shield is not an offensive OffHand source"),
			Shield.Weapon.HasAttackSourceInHand(EGridEquipmentSlot::OffHand)) ||
		!TestFalse(TEXT("Assassin Dagger is not an authorized OffHand attack"),
			Assassin.Weapon.HasAttackSourceInHand(EGridEquipmentSlot::OffHand)))
		return false;
	Inventory->PartyInventoryState.ActiveEquipment[0].MainHand = Main;
	Inventory->PartyInventoryState.ActiveEquipment[0].OffHand =
		ItemFor(Shield, FGuid(19, 1, 2, 3), EGridEquipmentSlot::OffHand);
	Fixture.Hud->RefreshFromSources();
	TestFalse(TEXT("Passive shield never projects an extra basic attack"),
		Fixture.Hud->View.Actions[2].bHasBinding);

	Inventory->PartyInventoryState.ActiveEquipment[0].OffHand =
		ItemFor(Assassin, FGuid(19, 1, 2, 4), EGridEquipmentSlot::OffHand);
	Fixture.TurnManager->GetAvailableCombatActions(0, Available);
	TestFalse(TEXT("Catalogue rejects unauthorized OffHand attack"),
		Available.ContainsByPredicate(
			[](const FGridAvailableCombatAction& A)
			{
				return A.SourceEquipmentSlot == EGridEquipmentSlot::OffHand &&
					A.Definition.ResolutionProfile == EGridCombatActionResolutionProfile::Attack;
			}));
	Inventory->PartyInventoryState.ActiveEquipment[0].MainHand =
		ItemFor(GreatAxe, FGuid(19, 1, 2, 5), EGridEquipmentSlot::MainHand);
	Inventory->PartyInventoryState.ActiveEquipment[0].OffHand = FGridItemInstance();
	Fixture.Hud->RefreshFromSources();
	TestFalse(TEXT("Two-handed weapon never adds a second shortcut"),
		Fixture.Hud->View.Actions[2].bHasBinding);
	TestEqual(TEXT("Great axe is the only physical primary attack"),
		Fixture.Hud->View.Actions[0].Action.SourceDefinitionId, GreatAxe.ItemId);
	return true;
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FARMEMENTLOT02192DualWield,
	"Grimrock.RPG.ARMEMENT.LOT02.19.2.N1DualWieldTwoProfilesOneCost",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FARMEMENTLOT02192DualWield::RunTest(const FString&)
{
	FGridCombatHudFixture Fixture(0);
	if (!TestTrue(TEXT("N1 dual strike has a live combat world"), Fixture.IsReady())) return false;
	// Each real attack has a distinct presentation in the canonical catalogue.
	// Audio variants are injected ONLY into a detached transient registry copy.
	// Never mutate the production ActionPresentationCatalogue .uasset.
	USoundWave* MainAttackSound = NewObject<USoundWave>(Fixture.Runtime, TEXT("Test_Dual_MainAttackSound"));
	USoundWave* OffAttackSound = NewObject<USoundWave>(Fixture.Runtime, TEXT("Test_Dual_OffAttackSound"));
	USoundWave* MainImpactSound = NewObject<USoundWave>(Fixture.Runtime, TEXT("Test_Dual_MainImpactSound"));
	USoundWave* OffImpactSound = NewObject<USoundWave>(Fixture.Runtime, TEXT("Test_Dual_OffImpactSound"));
	bool bTwoDistinctPresentationsConfigured = false;
	FGridCanonicalLootTestScope RegistryScope;
	const TMap<FName, float> NoSyntheticWeights;
	if (!TestTrue(TEXT("Private ItemSystem with independent dual audio"),
		RegistryScope.AttachWithWeights(Fixture.TestWorld.World, NoSyntheticWeights,
		[&](UGridItemSystemAsset& Root)
		{
			if (!Root.WeaponCatalogue || !Root.ActionCatalogue || !Root.ActionPresentationCatalogue)
				return;
			UGridActionPresentationCatalogueAsset* PrivatePresentations =
				DuplicateObject<UGridActionPresentationCatalogueAsset>(
					Root.ActionPresentationCatalogue.Get(), &Root);
			if (!PrivatePresentations) return;
			Root.ActionPresentationCatalogue = PrivatePresentations;
			const auto FindAttackPresentation = [&Root](FName ArchetypeId) -> FName
			{
				const FGridWeaponArchetype* Weapon = Root.WeaponCatalogue->Find(ArchetypeId);
				if (!Weapon) return NAME_None;
				FName PresentationId = NAME_None;
				for (const FGridItemActionBinding& Binding : Weapon->Actions)
				{
					const FGridAction* Action = Root.ActionCatalogue->Find(Binding.ActionId);
					if (Action && Action->Kind == EGridActionKind::Attack)
					{
						if (!PresentationId.IsNone()) return NAME_None;
						PresentationId = Binding.PresentationId;
					}
				}
				return PresentationId;
			};
			const FName MainPresentationId = FindAttackPresentation(TEXT("ARM001"));
			const FName OffPresentationId = FindAttackPresentation(TEXT("ARM013"));
			if (MainPresentationId.IsNone() || OffPresentationId.IsNone() ||
				MainPresentationId == OffPresentationId) return;
			const auto ConfigureAudio = [PrivatePresentations](FName PresentationId,
				USoundWave* AttackSound, USoundWave* ImpactSound) -> bool
			{
				FGridActionPresentation* P =
					PrivatePresentations->Presentations.FindByPredicate(
						[PresentationId](const FGridActionPresentation& Candidate)
						{
							return Candidate.PresentationId == PresentationId;
						});
				if (!P) return false;
				P->MotionStyle = EGridPlayerAttackMotionStyle::Swing;
				P->bAnimateHeldItem = false;
				P->AttackAudio.Sounds.Reset();
				P->AttackAudio.Sounds.Add(AttackSound);
				P->ImpactHitAudio.Sounds.Reset();
				P->ImpactHitAudio.Sounds.Add(ImpactSound);
				P->ImpactMissAudio.Sounds.Reset();
				P->ImpactMissAudio.Sounds.Add(ImpactSound);
				P->AttackAudio.VolumeMultiplier = 1.0f;
				P->ImpactHitAudio.VolumeMultiplier = 1.0f;
				P->ImpactMissAudio.VolumeMultiplier = 1.0f;
				P->ImpactDelaySeconds = 0.16f;
				P->RecoveryDelaySeconds = 0.18f;
				return P->IsValid();
			};
			bTwoDistinctPresentationsConfigured =
				ConfigureAudio(MainPresentationId, MainAttackSound, MainImpactSound) &&
				ConfigureAudio(OffPresentationId, OffAttackSound, OffImpactSound);
		})))
		return false;
	if (!TestTrue(TEXT("Two transient canonical presentations have separate sounds"),
		bTwoDistinctPresentationsConfigured))
		return false;

	FGridResolvedItem Dagger, MainGauche, Shield, GreatAxe;
	if (!TestTrue(TEXT("ARM001 Dagger N1 canonical"), RegistryScope.Registry->ResolveItem(
		TEXT("Weapon_Dagger_01"), 1, Dagger)) ||
		!TestTrue(TEXT("ARM013 Main-gauche N1 canonical"), RegistryScope.Registry->ResolveItem(
			TEXT("Weapon_MainGauche_01"), 1, MainGauche)) ||
		!TestTrue(TEXT("ARM075 Shield N1 canonical"), RegistryScope.Registry->ResolveItem(
			TEXT("Weapon_RoundShield_01"), 1, Shield)) ||
		!TestTrue(TEXT("ARM031 Great Axe N1 canonical"), RegistryScope.Registry->ResolveItem(
			TEXT("Weapon_GreatAxe_01"), 1, GreatAxe)) ||
		!TestTrue(TEXT("Canonical dual weapons have independent attack hands"),
			Dagger.Weapon.HasAttackSourceInHand(EGridEquipmentSlot::MainHand) &&
			MainGauche.Weapon.HasAttackSourceInHand(EGridEquipmentSlot::OffHand) &&
			Shield.Weapon.Kind == EGridArmamentKind::Shield &&
			GreatAxe.Weapon.HandPolicy == EGridHandPolicy::TwoHanded))
		return false;
	UGridPartyInventoryComponent* Inventory = Fixture.Party->PartyInventoryComponent;
	const auto MakeEquipped = [&Fixture](FName ItemId, FGuid Id, EGridEquipmentSlot Hand)
	{
		FGridItemInstance Item;
		Item.RuntimeObjectId = Id;
		Item.ItemDefinitionId = ItemId;
		Item.ItemLevel = 1;
		Item.Quantity = 1;
		Item.OwnerType = EGridItemOwnerType::EquipmentSlot;
		Item.OwnerCharacterIndex = 0;
		Item.OwnerGuid = Fixture.CharacterIds[0];
		Item.EquipmentSlot = Hand;
		return Item;
	};
	const FGridItemInstance Main = MakeEquipped(Dagger.ItemId, FGuid(19,2,1,1), EGridEquipmentSlot::MainHand);
	const FGridItemInstance Off = MakeEquipped(MainGauche.ItemId, FGuid(19,2,1,2), EGridEquipmentSlot::OffHand);
	Inventory->PartyInventoryState.ActiveEquipment[0].MainHand = Main;
	Inventory->PartyInventoryState.ActiveEquipment[0].OffHand = Off;
	FGridDualWieldPair Pair;
	if (!TestTrue(TEXT("Two different physical one-handed weapons are eligible"),
			FGridDualWieldPolicy::TryResolve(Inventory, 0, Pair)) ||
		!TestTrue(TEXT("Primary and secondary attack use distinct IDs"),
			Pair.Main.Profile.AttackId != Pair.Off.Profile.AttackId) ||
		!TestEqual(TEXT("Secondary damage coefficient is 50 percent"),
			FGridDualWieldPolicy::OffHandDamagePercent, 50))
		return false;

	TArray<FGridAvailableCombatAction> Available;
	Fixture.TurnManager->GetAvailableCombatActions(0, Available);
	const FGridAvailableCombatAction* Dual = Available.FindByPredicate(
		[](const FGridAvailableCombatAction& A) { return A.Definition.ActionId == FGridDualWieldPolicy::ActionId(); });
	if (!TestNotNull(TEXT("Dual action belongs to the authoritative catalogue"), Dual) ||
		!TestEqual(TEXT("Dual action costs 3 AP"), Dual->CurrentActionPointCost, 3) ||
		!TestEqual(TEXT("Dual action declares two attack resolutions"), Dual->Definition.ResolutionCount, 2) ||
		!TestTrue(TEXT("Dual action is sourced from the physical MainHand"),
			Dual->SourceEquipmentSlot == EGridEquipmentSlot::MainHand && Dual->SourceRuntimeId == Main.RuntimeObjectId))
		return false;

	Fixture.Hud->RefreshFromSources();
	if (!TestEqual(TEXT("Contextual slot 1 uses dual strike"), Fixture.Hud->View.Actions[0].Action.Definition.ActionId,
			FGridDualWieldPolicy::ActionId()) ||
		!TestFalse(TEXT("Slot 2 has no automatic MainHand action"), Fixture.Hud->View.Actions[1].bHasBinding) ||
		!TestFalse(TEXT("Slot 3 has no automatic OffHand action"), Fixture.Hud->View.Actions[2].bHasBinding) ||
		!TestTrue(TEXT("No spare action was written into the SaveGame"),
			Inventory->PartyInventoryState.ActiveCharacters[0].CombatHotbarSlots[1].IsEmpty() &&
			Inventory->PartyInventoryState.ActiveCharacters[0].CombatHotbarSlots[2].IsEmpty()))
		return false;

	// Bind the actual presentation component to the real TurnManager: this
	// asserts event-feed gating without changing the authoritative hit tests.
	// Use the registered runtime component, not an unregistered NewObject
	// that advances only when a test calls AdvanceSequencedPresentation.
	UGridPlayerAttackPresentationComponent* Presentation =
		Fixture.Runtime->GetPlayerAttackPresentationComponent();
	if (!TestNotNull(TEXT("Actual runtime presentation component"), Presentation))
		return false;
	Presentation->bAudioEnabled = true;
	Presentation->bNativeAudioPlaybackEnabled = false;
	Presentation->bNativeVFXSpawnEnabled = false;
	Presentation->bNativeFeedbackEnabled = false;
	if (!TestTrue(TEXT("Physical dual strike has a presentation subscriber"),
			Presentation->InitializePresentation(Fixture.TurnManager)))
		return false;

	const int32 CombatLogBefore = Fixture.TurnManager->GetCombatLogEntries().Num();
	const int32 HealthBefore = Fixture.Monster->CurrentHealth;
	FGridCombatActionRequestResult Result;
	if (!TestTrue(TEXT("Double strike executes as one accepted combat action"),
		Fixture.Hud->RequestHotbarSlot(0, Result))) return false;
	TestTrue(TEXT("Dual action is accepted"), Result.bAccepted);
	TestEqual(TEXT("Only three action points paid: 4 -> 1"),
		Fixture.Hud->View.PartyMembers[0].RemainingActionPoints, 1);
	TestEqual(TEXT("Two physical attack outcomes logged after a single action"),
		Fixture.TurnManager->GetCombatLogEntries().Num() - CombatLogBefore, 2);
	TestEqual(TEXT("Second resolved request uses OffHand"),
		Result.AttackRequest.OffensiveEquipmentSlot, EGridEquipmentSlot::OffHand);
	TestEqual(TEXT("Second resolved request identifies the physical Main-gauche"),
		Result.AttackRequest.OffensiveItemDefinitionId, Off.ItemDefinitionId);
	TestEqual(TEXT("Second hit uses the Main-gauche attack profile"),
		Result.AttackRequest.AttackId, Pair.Off.Profile.AttackId);
	TestEqual(TEXT("Second hit applies 50 percent raw damage BEFORE armor"),
		Result.AttackResult.Trace.Damage.RawDamagePercent, 50);
	const TArray<FGridCombatLogEntry>& LogEntries = Fixture.TurnManager->GetCombatLogEntries();
	TArray<const FGridCombatLogEntry*> DualStrikeEntries;
	for (const FGridCombatLogEntry& Entry : LogEntries)
	{
		if (Entry.AttackId == Pair.Main.Profile.AttackId || Entry.AttackId == Pair.Off.Profile.AttackId)
		{
			DualStrikeEntries.Add(&Entry);
		}
	}
	if (TestEqual(TEXT("Two distinct combat log attack lines"), DualStrikeEntries.Num(), 2))
	{
		TestEqual(TEXT("First log line names physical MainHand attack"),
			DualStrikeEntries[0]->AttackId, Pair.Main.Profile.AttackId);
		TestEqual(TEXT("First log line identifies MainHand"), DualStrikeEntries[0]->OffensiveEquipmentSlot,
			EGridEquipmentSlot::MainHand);
		TestEqual(TEXT("Second log line names physical OffHand attack"),
			DualStrikeEntries[1]->AttackId, Pair.Off.Profile.AttackId);
		TestEqual(TEXT("Second log line identifies OffHand"), DualStrikeEntries[1]->OffensiveEquipmentSlot,
			EGridEquipmentSlot::OffHand);
	}
	TestTrue(TEXT("Combat did not heal the monster"), Fixture.Monster->CurrentHealth <= HealthBefore);
	TestTrue(TEXT("The visual sequence gates a second player action"),
		Fixture.TurnManager->IsSequencedAttackFeedPending());
	TestEqual(TEXT("First strike presentation starts at the action request"), Presentation->PresentationAttackCount, 1);
	TestTrue(TEXT("Live component stays ticking until the second weapon is heard"), Presentation->IsComponentTickEnabled());
	TestEqual(TEXT("MainHand sound is requested in slot 1"), Presentation->AudioAttackRequestCount, 1);
	TestTrue(TEXT("MainHand plays its own configured whoosh"), Presentation->LastPresentationRequest.ResolvedSound.Get() == MainAttackSound);
	TestEqual(TEXT("Impacts wait for their own audible frame"), Presentation->PresentationImpactHitCount +
		Presentation->PresentationImpactMissCount, 0);
	Presentation->AdvanceSequencedPresentation(0.17f);
	TestEqual(TEXT("Only one combat impact is presented after first windup"),
		Presentation->PresentationImpactHitCount + Presentation->PresentationImpactMissCount, 1);
	TestTrue(TEXT("First impact plays its own contact sound"), Presentation->LastPresentationRequest.ResolvedSound.Get() == MainImpactSound);
	TestEqual(TEXT("OffHand still waits behind recovery"), Presentation->PresentationAttackCount, 1);
	Presentation->AdvanceSequencedPresentation(0.36f);
	TestEqual(TEXT("Second physical weapon starts after audible separation"), Presentation->PresentationAttackCount, 2);
	TestEqual(TEXT("Exactly TWO configured weapon whoosh sounds requested"), Presentation->AudioAttackRequestCount, 2);
	TestTrue(TEXT("OffHand must use its own sound, not the MainHand sample"),
		Presentation->LastPresentationRequest.ResolvedSound.Get() == OffAttackSound);
	Presentation->AdvanceSequencedPresentation(0.17f);
	TestEqual(TEXT("Second impact has its own presentation slot"),
		Presentation->PresentationImpactHitCount + Presentation->PresentationImpactMissCount, 2);
	TestTrue(TEXT("Second impact uses the OffHand contact sample"),
		Presentation->LastPresentationRequest.ResolvedSound.Get() == OffImpactSound);
	TestEqual(TEXT("Both separate impacts requested their sounds"),
		Presentation->AudioImpactHitRequestCount + Presentation->AudioImpactMissRequestCount, 2);
	TestEqual(TEXT("Two whooshes plus two impact audio requests, one per weapon"),
		Presentation->AudioPlaybackRequestCount, 4);
	Presentation->AdvanceSequencedPresentation(0.18f);
	TestFalse(TEXT("End of the dual sequence releases further combat actions"),
		Fixture.TurnManager->IsSequencedAttackFeedPending());

	const int32 LogBeforeRefusal = Fixture.TurnManager->GetCombatLogEntries().Num();
	FGridCombatActionRequestResult Refused;
	TestFalse(TEXT("Second double strike with only 1 AP is refused"), Fixture.Hud->RequestHotbarSlot(0, Refused));
	TestEqual(TEXT("Insufficient AP leaves remaining AP at one"),
		Fixture.Hud->View.PartyMembers[0].RemainingActionPoints, 1);
	TestEqual(TEXT("Refused attack records no additional hit"),
		Fixture.TurnManager->GetCombatLogEntries().Num(), LogBeforeRefusal);

	Inventory->PartyInventoryState.ActiveEquipment[0].OffHand =
		MakeEquipped(Shield.ItemId, FGuid(19,2,1,3), EGridEquipmentSlot::OffHand);
	Fixture.Hud->RefreshFromSources();
	TestEqual(TEXT("Equipping shield falls back to standalone MainHand"),
		Fixture.Hud->View.Actions[0].Action.SourceDefinitionId, Main.ItemDefinitionId);
	TestTrue(TEXT("Dual action disappears when OffHand is passive"),
		Fixture.Hud->View.Actions[0].Action.Definition.ActionId != FGridDualWieldPolicy::ActionId());
	Inventory->PartyInventoryState.ActiveEquipment[0].MainHand =
		MakeEquipped(GreatAxe.ItemId, FGuid(19,2,1,4), EGridEquipmentSlot::MainHand);
	Inventory->PartyInventoryState.ActiveEquipment[0].OffHand = FGridItemInstance();
	Fixture.Hud->RefreshFromSources();
	TestTrue(TEXT("Two-handed weapon never creates dual attack"),
		Fixture.Hud->View.Actions[0].Action.Definition.ActionId != FGridDualWieldPolicy::ActionId());
	return true;
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FARMEMENTLOT021921DualAttackIconViewTest,
	"Grimrock.RPG.ARMEMENT.LOT02.19.2.1.ContextualDualAttackIcons",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FARMEMENTLOT021921DualAttackIconViewTest::RunTest(const FString&)
{
	FGridCombatHudFixture Fixture(0);
	if (!TestTrue(TEXT("HUD and combat fixture are ready"), Fixture.IsReady())) return false;

	FGridCanonicalLootTestScope RegistryScope;
	if (!TestTrue(TEXT("ItemSystem attached to contextual icon combat world"),
		RegistryScope.Attach(Fixture.TestWorld.World))) return false;
	FGridResolvedItem Dagger, MainGauche, Shield;
	if (!TestTrue(TEXT("Real ARM001 Dagger N1 canonically resolved"),
		RegistryScope.Registry->ResolveItem(TEXT("Weapon_Dagger_01"), 1, Dagger)) ||
		!TestTrue(TEXT("Real ARM013 Main-gauche N1 canonically resolved"),
			RegistryScope.Registry->ResolveItem(TEXT("Weapon_MainGauche_01"), 1, MainGauche)) ||
		!TestTrue(TEXT("Real ARM075 Shield N1 canonically resolved"),
			RegistryScope.Registry->ResolveItem(TEXT("Weapon_RoundShield_01"), 1, Shield)) ||
		!TestTrue(TEXT("Dual weapon sources and passive shield are authoritative"),
			Dagger.bIsArmament && MainGauche.bIsArmament && Shield.bIsArmament &&
			Dagger.Weapon.HasAttackSourceInHand(EGridEquipmentSlot::MainHand) &&
			MainGauche.Weapon.HasAttackSourceInHand(EGridEquipmentSlot::OffHand) &&
			Shield.Weapon.Kind == EGridArmamentKind::Shield &&
			!Shield.Weapon.HasAttackSourceInHand(EGridEquipmentSlot::OffHand)))
		return false;

	UGridPartyInventoryComponent* Inventory = Fixture.Party->PartyInventoryComponent;
	auto MakeEquipped = [&Fixture](const FGridResolvedItem& Definition, const FGuid& Id, EGridEquipmentSlot Slot)
	{
		FGridItemInstance Item;
		Item.RuntimeObjectId = Id;
		Item.ItemDefinitionId = Definition.ItemId;
		Item.ItemLevel = 1;
		Item.Quantity = 1;
		Item.OwnerType = EGridItemOwnerType::EquipmentSlot;
		Item.OwnerGuid = Fixture.CharacterIds[0];
		Item.OwnerCharacterIndex = 0;
		Item.EquipmentSlot = Slot;
		return Item;
	};
	Inventory->PartyInventoryState.ActiveEquipment[0].MainHand =
		MakeEquipped(Dagger, FGuid(19, 2, 11, 1), EGridEquipmentSlot::MainHand);
	Inventory->PartyInventoryState.ActiveEquipment[0].OffHand =
		MakeEquipped(MainGauche, FGuid(19, 2, 11, 2), EGridEquipmentSlot::OffHand);

	Fixture.Hud->RefreshFromSources();
	const FGridCombatHudActionView DualView = Fixture.Hud->View.Actions[0];
	if (!TestEqual(TEXT("Primary action remains the authoritative double strike"),
			DualView.Action.Definition.ActionId, FGridDualWieldPolicy::ActionId()) ||
		!TestTrue(TEXT("Composite retains an authored fallback icon"),
			!DualView.Action.Definition.Icon.IsNull()) ||
		!TestTrue(TEXT("PrimaryAttack binding remains unchanged"),
			Inventory->PartyInventoryState.ActiveCharacters[0].CombatHotbarSlots[0].IsPrimaryAttackBinding())) return false;

	// A real alternative texture verifies that a single Designer Image
	// can show the system action icon without modifying the WBP hierarchy.
	const TSoftObjectPtr<UTexture2D> DedicatedIcon = MainGauche.ItemIcon;
	if (!TestTrue(TEXT("Test has a real alternate Texture2D"), !DedicatedIcon.IsNull())) return false;
	TestEqual(TEXT("Configured dual icon overrides the dagger-only image"),
		UGridCombatHudActionWidget::ResolveDisplayedIcon(DualView, DedicatedIcon).ToSoftObjectPath(),
		DedicatedIcon.ToSoftObjectPath());
	TestEqual(TEXT("No configured dual icon falls back to the existing action icon"),
		UGridCombatHudActionWidget::ResolveDisplayedIcon(DualView, TSoftObjectPtr<UTexture2D>()).ToSoftObjectPath(),
		DualView.Action.Definition.Icon.ToSoftObjectPath());

	UGridCombatHudActionWidget* Slot = CreateWidget<UGridCombatHudActionWidget>(
		Fixture.TestWorld.World, UGridCombatHudActionWidget::StaticClass());
	if (!TestNotNull(TEXT("One-icon action widget can be constructed"), Slot)) return false;
	Slot->Image_ActionIcon = NewObject<UImage>(Slot);
	Slot->Text_Quantity = NewObject<UTextBlock>(Slot);
	Slot->DualAttackIcon = DedicatedIcon;
	Slot->InitializeAction(Fixture.Hud, DualView);
	TestEqual(TEXT("The existing Image_ActionIcon remains the only visible action image"),
		Slot->Image_ActionIcon->GetVisibility(), ESlateVisibility::HitTestInvisible);
	TestTrue(TEXT("No strike-count x2 text is displayed"), Slot->Text_Quantity->GetText().IsEmpty());
	TestEqual(TEXT("Quantity badge is hidden for a dual action"),
		Slot->Text_Quantity->GetVisibility(), ESlateVisibility::Collapsed);

	Inventory->PartyInventoryState.ActiveEquipment[0].OffHand =
		MakeEquipped(Shield, FGuid(19, 2, 11, 3), EGridEquipmentSlot::OffHand);
	Fixture.Hud->RefreshFromSources();
	const FGridCombatHudActionView SimpleView = Fixture.Hud->View.Actions[0];
	TestTrue(TEXT("Shield changes primary attack back to simple"),
		SimpleView.Action.Definition.ActionId != FGridDualWieldPolicy::ActionId());
	TestEqual(TEXT("Dedicated dual icon never leaks onto normal attacks"),
		UGridCombatHudActionWidget::ResolveDisplayedIcon(SimpleView, DedicatedIcon).ToSoftObjectPath(),
		SimpleView.Action.Definition.Icon.ToSoftObjectPath());
	Slot->InitializeAction(Fixture.Hud, SimpleView);
	TestEqual(TEXT("Normal action still uses the same Image_ActionIcon"),
		Slot->Image_ActionIcon->GetVisibility(), ESlateVisibility::HitTestInvisible);
	TestTrue(TEXT("Single strike has no x2 indicator"), Slot->Text_Quantity->GetText().IsEmpty());
	return true;
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FARMEMENTLOT0220EquippedIconCategories,
	"Grimrock.RPG.ARMEMENT.LOT02.20.EquippedActionIconCategories",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FARMEMENTLOT0220EquippedIconCategories::RunTest(const FString&)
{
	using Kind = EGridEquippedWeaponActionIconKind;
	FGridResolvedItem Item;
	Item.Error = EGridItemResolveError::None;
	Item.ItemId = TEXT("IconFamilyFixture");
	Item.ItemLevel = 1;
	Item.bIsArmament = true;
	Item.Weapon.Kind = EGridArmamentKind::Weapon;

	FGridAvailableCombatAction Action;
	Action.Definition.ActionId = FName(TEXT("Attack_Test"));
	Action.Definition.SourcePolicy = EGridCombatActionSourcePolicy::Equipment;
	Action.Definition.ResolutionProfile = EGridCombatActionResolutionProfile::Attack;
	Action.Definition.ActionType = EGridCombatActionType::MeleeAttack;
	Action.SourceEquipmentSlot = EGridEquipmentSlot::MainHand;
	Action.SourceRuntimeId = FGuid(20,1,1,1);
	Action.bEnabled = true;
	Item.AvailableActions.AddDefaulted_GetRef().ActionId = Action.Definition.ActionId;

	struct FExpectedIconFamily
	{
		int32 First;
		int32 Last;
		Kind Expected;
		EGridCombatActionType Type;
	};
	const FExpectedIconFamily Families[] = {
		{1,26,Kind::MeleeOneHand,EGridCombatActionType::MeleeAttack},
		{27,37,Kind::MeleeTwoHanded,EGridCombatActionType::MeleeAttack},
		{38,44,Kind::MeleePolearm,EGridCombatActionType::MeleeAttack},
		{45,48,Kind::RangedBow,EGridCombatActionType::RangedAttack},
		{49,51,Kind::RangedCrossbow,EGridCombatActionType::RangedAttack},
		{52,53,Kind::RangedOther,EGridCombatActionType::RangedAttack},
		{54,60,Kind::ThrownWeapon,EGridCombatActionType::RangedAttack},
		{61,65,Kind::MagicOneHand,EGridCombatActionType::RangedAttack},
		{66,68,Kind::MagicTwoHanded,EGridCombatActionType::RangedAttack},
		{69,69,Kind::MagicOneHand,EGridCombatActionType::RangedAttack}
	};
	for (const FExpectedIconFamily& Family : Families)
	{
		for (int32 Id = Family.First; Id <= Family.Last; ++Id)
		{
			Item.ArchetypeId = FName(*FString::Printf(TEXT("ARM%03d"), Id));
			Action.Definition.ActionType = Family.Type;
			TestEqual(FString::Printf(TEXT("Visual family of %s"), *Item.ArchetypeId.ToString()),
				FGridActionIconReadModel::Classify(Item, Action.Definition), Family.Expected);
		}
	}
	// Complete the 82-archtype audit: passive focus objects (70-71)
	// and passive shields (72-82) MUST NOT manufacture offensive icons.
	Action.Definition.ActionType = EGridCombatActionType::RangedAttack;
	for (int32 Id = 70; Id <= 82; ++Id)
	{
		Item.Weapon.Kind = Id <= 71 ? EGridArmamentKind::Focus : EGridArmamentKind::Shield;
		Item.AvailableActions.Reset();
		Item.ArchetypeId = FName(*FString::Printf(TEXT("ARM%03d"), Id));
		TestEqual(FString::Printf(TEXT("Passive ARM%03d has no offensive icon"), Id),
			FGridActionIconReadModel::Classify(Item, Action.Definition), Kind::None);
	}
	Item.Weapon.Kind = EGridArmamentKind::Weapon;
	// A thrown weapon switched to an actually authored melee action takes
	// the one-handed melee icon, not its default thrown classification.
	Item.AvailableActions.AddDefaulted_GetRef().ActionId = Action.Definition.ActionId;
	Item.ArchetypeId = TEXT("ARM054");
	Action.Definition.ActionType = EGridCombatActionType::MeleeAttack;
	TestEqual(TEXT("Thrown knife melee mode has an individual melee icon"),
		FGridActionIconReadModel::Classify(Item, Action.Definition), Kind::MeleeOneHand);
	Item.ArchetypeId = TEXT("ARM010");
	Action.Definition.ActionType = EGridCombatActionType::RangedAttack;
	TestEqual(TEXT("Combat throwable hatchet uses throw icon for throw mode"),
		FGridActionIconReadModel::Classify(Item, Action.Definition), Kind::ThrownWeapon);
	Action.Definition.ActionType = EGridCombatActionType::MeleeAttack;
	Action.Definition.ActionId = FGridDualWieldPolicy::ActionId();
	TestEqual(TEXT("Two physical one-handed attacks share one dual icon"),
		FGridActionIconReadModel::Classify(Item, Action.Definition), Kind::MeleeDualWield);

	Action.Definition.ActionId = TEXT("Action_Test");
	Item.AvailableActions.Reset();
	Item.Weapon.Kind = EGridArmamentKind::Shield;
	Action.Definition.ResolutionProfile = EGridCombatActionResolutionProfile::Attack;
	Item.ArchetypeId = TEXT("ARM075");
	TestEqual(TEXT("A passive shield must never manufacture an offensive icon"),
		FGridActionIconReadModel::Classify(Item, Action.Definition), Kind::None);
	Action.Definition.ResolutionProfile = EGridCombatActionResolutionProfile::Defense;
	Action.Definition.ActionType = EGridCombatActionType::Defend;
	TestEqual(TEXT("Unbound passive shield has no defensive shortcut"),
		FGridActionIconReadModel::Classify(Item, Action.Definition), Kind::None);
	Item.AvailableActions.AddDefaulted_GetRef().ActionId = Action.Definition.ActionId;
	TestEqual(TEXT("Only a real shield defense action receives a block icon"),
		FGridActionIconReadModel::Classify(Item, Action.Definition), Kind::DefenseBlock);
	Item.Weapon.Kind = EGridArmamentKind::Weapon;
	Item.ArchetypeId = TEXT("ARM013");
	TestEqual(TEXT("Future authored Main-gauche defense uses the parry icon"),
		FGridActionIconReadModel::Classify(Item, Action.Definition), Kind::DefenseParry);

	Action.Definition.SourcePolicy = EGridCombatActionSourcePolicy::Spell;
	TestEqual(TEXT("Spellbook actions are entirely outside ARMEMENT icon palette"),
		FGridActionIconReadModel::Classify(Item, Action.Definition), Kind::None);
	Action.Definition.SourcePolicy = EGridCombatActionSourcePolicy::QuickItem;
	TestEqual(TEXT("Consumables are entirely outside ARMEMENT icon palette"),
		FGridActionIconReadModel::Classify(Item, Action.Definition), Kind::None);
	Action.Definition.SourcePolicy = EGridCombatActionSourcePolicy::Equipment;
	Item.bIsArmament = false;
	TestEqual(TEXT("Non-ARM equipment retains its own action icon"),
		FGridActionIconReadModel::Classify(Item, Action.Definition), Kind::None);

	// Outside the canonical equipment path the explicit action icon is
	// preserved. Even a colliding composite ActionId cannot repaint spells.
	const TSoftObjectPtr<UTexture2D> ActionIcon(FSoftObjectPath(TEXT("/Game/Tests/IconAction.IconAction")));
	const TSoftObjectPtr<UTexture2D> DualIcon(FSoftObjectPath(TEXT("/Game/Tests/IconDual.IconDual")));
	FGridCombatHudActionView View;
	View.bResolved = true;
	View.bHasBinding = true;
	View.Action = Action;
	View.Action.Definition.ActionId = FGridDualWieldPolicy::ActionId();
	View.Action.Definition.Icon = ActionIcon;
	for (const auto Policy : {EGridCombatActionSourcePolicy::Spell, EGridCombatActionSourcePolicy::QuickItem})
	{
		View.Action.Definition.SourcePolicy = Policy;
		TestEqual(TEXT("Non-equipment never receives old dual fallback"),
			UGridCombatHudActionWidget::ResolveDisplayedIcon(View, DualIcon).ToSoftObjectPath(),
			ActionIcon.ToSoftObjectPath());
	}
	View.Action.Definition.SourcePolicy = EGridCombatActionSourcePolicy::Equipment;
	TestEqual(TEXT("No-registry equipment dual fallback remains compatible"),
		UGridCombatHudActionWidget::ResolveDisplayedIcon(View, DualIcon).ToSoftObjectPath(),
		DualIcon.ToSoftObjectPath());
	TestEqual(TEXT("Empty no-registry fallback preserves explicit action"),
		UGridCombatHudActionWidget::ResolveDisplayedIcon(View, TSoftObjectPtr<UTexture2D>()).ToSoftObjectPath(),
		ActionIcon.ToSoftObjectPath());
	return !HasAnyErrors();
}


/**
 * ARMEMENT-LOT02.16.1: run every N1 melee weapon through the genuine
 * combat TurnManager/monster pipeline. Asset catalogue-only audits do not
 * prove that an attack can be requested, paid and resolved in combat.
 * The original DataAssets and the player's saves are never mutated.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FARMEMENTLOT02161MeleeN1Execution,
	"Grimrock.RPG.ARMEMENT.LOT02.16.1.MeleeN1Execution",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FARMEMENTLOT02161MeleeN1Execution::RunTest(const FString& Parameters)
{
	(void)Parameters;
	struct FMeleeN1Case
	{
		const TCHAR* ArchetypeId;
		const TCHAR* AssetName;
		EGridEquipmentSlot Slot;
		bool bTwoHanded;
	};
	const FMeleeN1Case Cases[] = {
		{ TEXT("ARM001"), TEXT("Dagger"), EGridEquipmentSlot::MainHand, false },
		{ TEXT("ARM002"), TEXT("AssassinDagger"), EGridEquipmentSlot::MainHand, false },
		{ TEXT("ARM003"), TEXT("Stiletto"), EGridEquipmentSlot::MainHand, false },
		{ TEXT("ARM013"), TEXT("MainGauche"), EGridEquipmentSlot::OffHand, false },
		{ TEXT("ARM014"), TEXT("StraightSword"), EGridEquipmentSlot::MainHand, false },
		{ TEXT("ARM015"), TEXT("LongSword"), EGridEquipmentSlot::MainHand, false },
		{ TEXT("ARM020"), TEXT("Mace"), EGridEquipmentSlot::MainHand, false },
		{ TEXT("ARM025"), TEXT("WarPick"), EGridEquipmentSlot::MainHand, false },
		{ TEXT("ARM031"), TEXT("GreatAxe"), EGridEquipmentSlot::MainHand, true },
		{ TEXT("ARM038"), TEXT("ShortSpear"), EGridEquipmentSlot::MainHand, true }
	};

	int32 Executed = 0;
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Cases); ++Index)
	{
		const FMeleeN1Case& Case = Cases[Index];
		const FString Context = FString::Printf(TEXT("N1 %s"), Case.ArchetypeId);
		FGridCombatHudFixture Fixture(0);
		if (!TestTrue(*FString::Printf(TEXT("%s: live combat fixture"), *Context), Fixture.IsReady()))
			return false;
		FGridCanonicalLootTestScope RegistryScope;
		if (!TestTrue(*FString::Printf(TEXT("%s: canonical ItemSystem attached"), *Context),
			RegistryScope.Attach(Fixture.TestWorld.World))) return false;
		const FName ItemId(*FString::Printf(TEXT("Weapon_%s_01"), Case.AssetName));
		FGridResolvedItem Definition;
		if (!TestTrue(*FString::Printf(TEXT("%s: N1 ARM resolves"), *Context),
			RegistryScope.Registry->ResolveItem(ItemId, 1, Definition))) return false;
		if (!TestTrue(*FString::Printf(TEXT("%s: matching canonical ARM identity"), *Context),
				Definition.IsValid() && Definition.bIsArmament &&
				Definition.ItemId == ItemId && Definition.ItemLevel == 1 &&
				Definition.ArchetypeId == FName(Case.ArchetypeId)) ||
			!TestTrue(*FString::Printf(TEXT("%s: authorized physical attack slot"), *Context),
				Definition.Weapon.HasAttackSourceInHand(Case.Slot)) ||
			!TestEqual(*FString::Printf(TEXT("%s: physical two-hand contract"), *Context),
				Definition.Weapon.HandPolicy == EGridHandPolicy::TwoHanded, Case.bTwoHanded))
			return false;

		UGridPartyInventoryComponent* Inventory = Fixture.Party->PartyInventoryComponent;
		FGridItemInstance Equipped;
		Equipped.RuntimeObjectId = FGuid(16, 1, 1, Index + 1);
		Equipped.ItemDefinitionId = Definition.ItemId;
		Equipped.ItemLevel = 1;
		Equipped.Quantity = 1;
		Equipped.OwnerType = EGridItemOwnerType::EquipmentSlot;
		Equipped.OwnerCharacterIndex = 0;
		Equipped.OwnerGuid = Fixture.CharacterIds[0];
		Equipped.EquipmentSlot = Case.Slot;
		Inventory->PartyInventoryState.ActiveEquipment[0].MainHand = FGridItemInstance();
		Inventory->PartyInventoryState.ActiveEquipment[0].OffHand = FGridItemInstance();
		if (Case.Slot == EGridEquipmentSlot::MainHand)
			Inventory->PartyInventoryState.ActiveEquipment[0].MainHand = Equipped;
		else
			Inventory->PartyInventoryState.ActiveEquipment[0].OffHand = Equipped;

		TArray<FGridAvailableCombatAction> Available;
		Fixture.TurnManager->GetAvailableCombatActions(0, Available);
		const FGridAvailableCombatAction* PhysicalAction = Available.FindByPredicate(
			[&Equipped, &Case](const FGridAvailableCombatAction& Action)
			{
				return Action.Definition.SourcePolicy == EGridCombatActionSourcePolicy::Equipment &&
					Action.Definition.ResolutionProfile == EGridCombatActionResolutionProfile::Attack &&
					Action.SourceEquipmentSlot == Case.Slot &&
					Action.SourceRuntimeId == Equipped.RuntimeObjectId;
			});
		if (!TestNotNull(*FString::Printf(TEXT("%s: authoritative attack in catalogue"), *Context), PhysicalAction))
			return false;
		if (!TestTrue(*FString::Printf(TEXT("%s: N1 AP cost fits the active turn"), *Context),
				PhysicalAction->CurrentActionPointCost > 0 &&
				PhysicalAction->CurrentActionPointCost <= 4) ||
			!TestTrue(*FString::Printf(TEXT("%s: action enabled at adjacent monster"), *Context),
				PhysicalAction->bEnabled))
			return false;

		const int32 ExpectedCost = PhysicalAction->CurrentActionPointCost;
		const int32 LogBefore = Fixture.TurnManager->GetCombatLogEntries().Num();
		const int32 HealthBefore = Fixture.Monster->CurrentHealth;
		Fixture.Hud->RefreshFromSources();
		if (!TestTrue(*FString::Printf(TEXT("%s: primary hotbar uses equipped weapon"), *Context),
				Fixture.Hud->View.Actions[0].bResolved &&
				Fixture.Hud->View.Actions[0].Action.SourceRuntimeId == Equipped.RuntimeObjectId))
			return false;
		FGridCombatActionRequestResult Attack;
		if (!TestTrue(*FString::Printf(TEXT("%s: real N1 melee action accepted"), *Context),
				Fixture.Hud->RequestHotbarSlot(0, Attack)) ||
			!TestTrue(*FString::Printf(TEXT("%s: action result accepted"), *Context), Attack.bAccepted))
			return false;

		TestEqual(*FString::Printf(TEXT("%s: AP charged once"), *Context),
			Fixture.Hud->View.PartyMembers[0].RemainingActionPoints, 4 - ExpectedCost);
		TestEqual(*FString::Printf(TEXT("%s: one physical attack logged"), *Context),
			Fixture.TurnManager->GetCombatLogEntries().Num() - LogBefore, 1);
		TestEqual(*FString::Printf(TEXT("%s: correct weapon dealt the attack"), *Context),
			Attack.AttackRequest.OffensiveItemDefinitionId, Equipped.ItemDefinitionId);
		TestEqual(*FString::Printf(TEXT("%s: correct equipment hand used"), *Context),
			Attack.AttackRequest.OffensiveEquipmentSlot, Case.Slot);
		TestTrue(*FString::Printf(TEXT("%s: real attack roll preserved"), *Context),
			Attack.AttackResult.Trace.bValid && Attack.AttackResult.Trace.Attack.Roll.bUsed);
		TestTrue(*FString::Printf(TEXT("%s: no phantom healing"), *Context),
			Fixture.Monster->CurrentHealth <= HealthBefore);

		// Insufficient AP must not generate another hit or spend resources.
		Fixture.TurnManager->PlayerCharacterTurnStates[0].RemainingActionPoints = 0;
		Fixture.Hud->RefreshFromSources();
		const int32 LogsBeforeReject = Fixture.TurnManager->GetCombatLogEntries().Num();
		FGridCombatActionRequestResult Refused;
		TestFalse(*FString::Printf(TEXT("%s: action refused without AP"), *Context),
			Fixture.Hud->RequestHotbarSlot(0, Refused));
		TestEqual(*FString::Printf(TEXT("%s: no combat log entry on refusal"), *Context),
			Fixture.TurnManager->GetCombatLogEntries().Num(), LogsBeforeReject);
		++Executed;
	}
	TestEqual(TEXT("All ten real N1 melee profiles executed"), Executed, static_cast<int32>(UE_ARRAY_COUNT(Cases)));
	AddInfo(TEXT("[ARMEMENT-LOT02.16.1] N1 melee=10 actual monster attack transactions; PIE/GPU and Save/Continue remain separate."));
	return true;
}


/**
 * ARMEMENT-LOT02.16.2: production bows, real arrows, live TurnManager and
 * physical arrow projectile. Rejected targeting must never charge AP/ammo.
 * GPU/PIE projectile visuals and real Save/Continue remain a separate gate.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FARMEMENTLOT02162BowN1Execution,
	"Grimrock.RPG.ARMEMENT.LOT02.16.2.BowN1Execution",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FARMEMENTLOT02162BowN1Execution::RunTest(const FString& Parameters)
{
	(void)Parameters;
	struct FBowCase
	{
		const TCHAR* Archetype;
		const TCHAR* Asset;
	};
	const FBowCase Cases[] = {
		{ TEXT("ARM045"), TEXT("ShortBow") },
		{ TEXT("ARM048"), TEXT("RecurveBow") }
	};
	FGridCanonicalRegistryFixture Canonical;
	FGridResolvedItem Arrows;
	if (!TestTrue(TEXT("Production arrows resolve at physical N0"),
		Canonical.Resolve(TEXT("Item_Arrows_01"), 0, Arrows)) ||
		!TestTrue(TEXT("Canonical arrows are stackable non-ARM ammunition"),
			!Arrows.bIsArmament && Arrows.MaxStack >= 2 && !Arrows.AmmoKindId.IsNone()))
		return false;

	auto EquipBowAndArrows = [this, &Arrows](
		FGridCombatHudFixture& Fixture, const FGridResolvedItem& Bow,
		int32 CaseIndex, int32 ArrowCount) -> bool
	{
		UGridPartyInventoryComponent* Inventory = Fixture.Party->PartyInventoryComponent;
		FGridItemInstance Weapon;
		Weapon.RuntimeObjectId = FGuid(16, 2, CaseIndex + 1, 1);
		Weapon.ItemDefinitionId = Bow.ItemId;
		Weapon.ItemLevel = 1;
		Weapon.Quantity = 1;
		Weapon.OwnerType = EGridItemOwnerType::EquipmentSlot;
		Weapon.OwnerCharacterIndex = 0;
		Weapon.OwnerGuid = Fixture.CharacterIds[0];
		Weapon.EquipmentSlot = EGridEquipmentSlot::MainHand;
		Inventory->PartyInventoryState.ActiveEquipment[0].MainHand = Weapon;
		Inventory->PartyInventoryState.ActiveEquipment[0].OffHand = FGridItemInstance();

		FGridItemInstance ArrowStack;
		ArrowStack.RuntimeObjectId = FGuid(16, 2, CaseIndex + 1, 2);
		ArrowStack.ItemDefinitionId = Arrows.ItemId;
		ArrowStack.Quantity = ArrowCount;
		if (!TestTrue(TEXT("Resolve physical arrow stack"), Inventory->ApplyItemDefinitionToInstance(ArrowStack)) ||
			!TestTrue(TEXT("Place arrows in character bag"), Inventory->AddItemToCharacterInventory(0, ArrowStack)) ||
			!TestEqual(TEXT("Exact starting arrow count"),
				Inventory->CountItemDefinitionInCharacterInventory(0, Arrows.ItemId), ArrowCount))
			return false;
		Fixture.Hud->RefreshFromSources();
		return true;
	};

	for (int32 Index = 0; Index < static_cast<int32>(UE_ARRAY_COUNT(Cases)); ++Index)
	{
		const FBowCase& Case = Cases[Index];
		const FString Context(Case.Archetype);
		const FName BowId(*FString::Printf(TEXT("Weapon_%s_01"), Case.Asset));
		FGridResolvedItem Bow;
		if (!TestTrue(*FString::Printf(TEXT("%s canonical N1 bow"), *Context),
			Canonical.Resolve(BowId, 1, Bow))) return false;
		if (!TestTrue(*FString::Printf(TEXT("%s canonical archetype identity"), *Context),
				Bow.bIsArmament && Bow.ItemId == BowId && Bow.ItemLevel == 1 &&
				Bow.ArchetypeId == FName(Case.Archetype)) ||
			!TestEqual(*FString::Printf(TEXT("%s requires the actual arrow kind"), *Context),
				Bow.Weapon.RequiredAmmoKindId, Arrows.AmmoKindId) ||
			!TestTrue(*FString::Printf(TEXT("%s uses two hands"), *Context),
				Bow.Weapon.HandPolicy == EGridHandPolicy::TwoHanded) ||
			!TestTrue(*FString::Printf(TEXT("%s attacks from MainHand"), *Context),
				Bow.Weapon.HasAttackSourceInHand(EGridEquipmentSlot::MainHand)))
			return false;

		// Accepted shot: real projectile created, exactly one physical arrow
		// removed, the original bag stack GUID preserved and AP spent once.
		{
			FGridCombatHudFixture Fixture(0);
			FGridCanonicalLootTestScope RegistryScope;
			if (!TestTrue(TEXT("Live ranged combat fixture"), Fixture.IsReady()) ||
				!TestTrue(TEXT("Live ItemSystem attached to ranged world"),
					RegistryScope.Attach(Fixture.TestWorld.World)) ||
				!EquipBowAndArrows(Fixture, Bow, Index, 2))
				return false;
			UGridPartyInventoryComponent* Inventory = Fixture.Party->PartyInventoryComponent;
			TArray<FGridAvailableCombatAction> Catalog;
			Fixture.TurnManager->GetAvailableCombatActions(0, Catalog);
			const FGridAvailableCombatAction* Action = Catalog.FindByPredicate(
				[BowId](const FGridAvailableCombatAction& A)
				{
					return A.Definition.SourcePolicy == EGridCombatActionSourcePolicy::Equipment &&
						A.Definition.ActionType == EGridCombatActionType::RangedAttack &&
						A.Definition.ResolutionProfile == EGridCombatActionResolutionProfile::Attack &&
						A.SourceDefinitionId == BowId &&
						A.SourceEquipmentSlot == EGridEquipmentSlot::MainHand;
				});
			if (!TestNotNull(*FString::Printf(TEXT("%s real ranged attack catalogue action"), *Context), Action))
				return false;
			const int32 Range = Action->Definition.RangeCells;
			const int32 Cost = Action->CurrentActionPointCost;
			if (!TestTrue(*FString::Printf(TEXT("%s physical ranged action enabled"), *Context), Action->bEnabled) ||
				!TestTrue(*FString::Printf(TEXT("%s authoring requires line of sight"), *Context),
					Action->Definition.bRequiresLineOfSight) ||
				!TestTrue(*FString::Printf(TEXT("%s N1 range supports adjacent monster"), *Context), Range >= 2) ||
				!TestTrue(*FString::Printf(TEXT("%s N1 AP cost fits turn"), *Context), Cost >= 1 && Cost <= 4) ||
				!TestTrue(*FString::Printf(TEXT("%s primary shortcut is physical bow"), *Context),
					Fixture.Hud->View.Actions[0].bResolved &&
					Fixture.Hud->View.Actions[0].Action.SourceDefinitionId == Bow.ItemId))
				return false;

			const int32 LogBefore = Fixture.TurnManager->GetCombatLogEntries().Num();
			const int32 HealthBefore = Fixture.Monster->CurrentHealth;
			FGridCombatActionRequestResult Shot;
			if (!TestTrue(*FString::Printf(TEXT("%s successful real combat shot"), *Context),
					Fixture.Hud->RequestHotbarSlot(0, Shot)) ||
				!TestTrue(*FString::Printf(TEXT("%s accepted combat transaction"), *Context), Shot.bAccepted))
				return false;
			TestEqual(*FString::Printf(TEXT("%s exactly one arrow consumed"), *Context),
				Inventory->CountItemDefinitionInCharacterInventory(0, Arrows.ItemId), 1);
			TestEqual(*FString::Printf(TEXT("%s AP cost paid once"), *Context),
				Fixture.Hud->View.PartyMembers[0].RemainingActionPoints, 4 - Cost);
			TestEqual(*FString::Printf(TEXT("%s one combat resolution logged"), *Context),
				Fixture.TurnManager->GetCombatLogEntries().Num() - LogBefore, 1);
			TestEqual(*FString::Printf(TEXT("%s actual weapon source"), *Context),
				Shot.AttackRequest.OffensiveItemDefinitionId, Bow.ItemId);
			TestTrue(*FString::Printf(TEXT("%s attack preserves real d20 trace"), *Context),
				Shot.AttackResult.Trace.bValid && Shot.AttackResult.Trace.Attack.Roll.bUsed);
			TestTrue(*FString::Printf(TEXT("%s target is never healed"), *Context),
				Fixture.Monster->CurrentHealth <= HealthBefore);
			const FGridInventorySlot* RemainingStack =
				Inventory->PartyInventoryState.ActiveCharacters[0].InventorySlots.FindByPredicate(
					[&Arrows](const FGridInventorySlot& Slot)
					{
						return !Slot.IsEmpty() && Slot.Item.ItemDefinitionId == Arrows.ItemId;
					});
			TestTrue(*FString::Printf(TEXT("%s remaining arrows preserve stack GUID"), *Context),
				RemainingStack && RemainingStack->Item.RuntimeObjectId == FGuid(16, 2, Index + 1, 2) &&
				RemainingStack->Item.Quantity == 1);
			int32 ArrowProjectiles = 0;
			for (TActorIterator<AGridThrownItemActor> It(Fixture.TestWorld.World); It; ++It)
			{
				if (IsValid(*It) && It->ThrownItemInstance.ItemDefinitionId == Arrows.ItemId)
					++ArrowProjectiles;
			}
			TestEqual(*FString::Printf(TEXT("%s one recoverable arrow projectile launched"), *Context),
				ArrowProjectiles, 1);

			// Empty ammunition gate: no second attack, AP or log change.
			if (!TestTrue(TEXT("Clear remaining single test arrow"),
					Inventory->RemoveItemDefinitionFromCharacterInventory(0, Arrows.ItemId, 1)))
				return false;
			Fixture.Hud->RefreshFromSources();
			const int32 APBeforeReject = Fixture.TurnManager->PlayerCharacterTurnStates[0].RemainingActionPoints;
			const int32 LogsBeforeReject = Fixture.TurnManager->GetCombatLogEntries().Num();
			FGridCombatActionRequestResult Empty;
			TestFalse(*FString::Printf(TEXT("%s no-ammo attack rejected"), *Context),
				Fixture.Hud->RequestHotbarSlot(0, Empty));
			TestEqual(*FString::Printf(TEXT("%s no-ammo refusal cannot spend AP"), *Context),
				Fixture.TurnManager->PlayerCharacterTurnStates[0].RemainingActionPoints, APBeforeReject);
			TestEqual(*FString::Printf(TEXT("%s no-ammo refusal cannot create log entry"), *Context),
				Fixture.TurnManager->GetCombatLogEntries().Num(), LogsBeforeReject);
		}

		// A solid wall is a refusal BEFORE projectile spawn and ammo/AP charge.
		{
			FGridCombatHudFixture Fixture(0);
			FGridCanonicalLootTestScope RegistryScope;
			if (!TestTrue(TEXT("Wall refusal uses live combat world"), Fixture.IsReady()) ||
				!TestTrue(TEXT("ItemSystem attached before wall-refusal test"),
					RegistryScope.Attach(Fixture.TestWorld.World)) ||
				!EquipBowAndArrows(Fixture, Bow, Index + 10, 2))
				return false;
			Fixture.Runtime->LevelAsset->GetCellMutable(1, 1).NorthWall = EGridWallType::Solid;
			const int32 LogBefore = Fixture.TurnManager->GetCombatLogEntries().Num();
			FGridCombatActionRequestResult Rejected;
			TestFalse(*FString::Printf(TEXT("%s wall blocks ranged hotbar shot"), *Context),
				Fixture.Hud->RequestHotbarSlot(0, Rejected));
			TestEqual(*FString::Printf(TEXT("%s wall preserves two arrows"), *Context),
				Fixture.Party->PartyInventoryComponent->CountItemDefinitionInCharacterInventory(0, Arrows.ItemId), 2);
			TestEqual(*FString::Printf(TEXT("%s wall refusal spends no AP"), *Context),
				Fixture.TurnManager->PlayerCharacterTurnStates[0].RemainingActionPoints, 4);
			TestEqual(*FString::Printf(TEXT("%s wall creates no attack log"), *Context),
				Fixture.TurnManager->GetCombatLogEntries().Num(), LogBefore);
			FGridPlayerAttackRequest Request;
			FGridAttackResult CombatResult;
			EGridPlayerAttackRejectReason Reason = EGridPlayerAttackRejectReason::None;
			TestFalse(*FString::Printf(TEXT("%s direct wall attack refused"), *Context),
				Fixture.TurnManager->RequestCharacterAttackFromSlot(
					0, EGridEquipmentSlot::MainHand, Request, CombatResult, Reason));
			TestEqual(*FString::Printf(TEXT("%s reason is blocked passage"), *Context),
				Reason, EGridPlayerAttackRejectReason::PassageBlocked);
		}

		// A monster one cell beyond the REAL N1 range is rejected, even
		// with line of sight and arrows. No fake range modifier is authored.
		{
			FGridCombatHudFixture Fixture(0);
			FGridCanonicalLootTestScope RegistryScope;
			if (!TestTrue(TEXT("Range refusal uses live combat world"), Fixture.IsReady()) ||
				!TestTrue(TEXT("ItemSystem attached before range-refusal test"),
					RegistryScope.Attach(Fixture.TestWorld.World)) ||
				!EquipBowAndArrows(Fixture, Bow, Index + 20, 2))
				return false;
			TArray<FGridAvailableCombatAction> Catalog;
			Fixture.TurnManager->GetAvailableCombatActions(0, Catalog);
			const FGridAvailableCombatAction* Action = Catalog.FindByPredicate(
				[BowId](const FGridAvailableCombatAction& A)
				{
					return A.SourceDefinitionId == BowId &&
						A.Definition.ResolutionProfile == EGridCombatActionResolutionProfile::Attack &&
						A.SourceEquipmentSlot == EGridEquipmentSlot::MainHand;
				});
			if (!TestNotNull(TEXT("N1 range from equipped action"), Action))
				return false;
			const int32 Range = Action->Definition.RangeCells;
			if (!TestTrue(TEXT("N1 catalogue range is usable"), Range >= 2 && Range <= 32))
				return false;
			const FIntPoint FarCell(1, 1 + Range + 1);
			UGridLevelAsset* Level = Fixture.Runtime->LevelAsset;
			Level->Width = 3;
			Level->Height = FarCell.Y + 2;
			Level->EnsureCellCount();
			for (FGridLevelCellData& Cell : Level->Cells)
			{
				Cell.CellType = EGridCellType::Floor;
				Cell.bBlocksOccupancy = false;
				Cell.NorthWall = EGridWallType::None;
				Cell.EastWall = EGridWallType::None;
				Cell.SouthWall = EGridWallType::None;
				Cell.WestWall = EGridWallType::None;
			}
			UGridMonsterOccupancySubsystem* Occupancy =
				Fixture.TestWorld.World->GetSubsystem<UGridMonsterOccupancySubsystem>();
			if (!TestNotNull(TEXT("Live monster occupancy"), Occupancy))
				return false;
			Occupancy->UnregisterMonster(Fixture.Monster);
			Fixture.Monster->CurrentCell = FarCell;
			Fixture.Monster->SetActorLocation(Fixture.Runtime->GetCellCenterWorld(FarCell.X, FarCell.Y, 0.0f));
			if (!TestTrue(TEXT("Register monster just outside actual N1 range"),
					Occupancy->RegisterMonster(Fixture.Monster, FarCell)))
				return false;
			const int32 LogsBefore = Fixture.TurnManager->GetCombatLogEntries().Num();
			FGridPlayerAttackRequest Request;
			FGridAttackResult CombatResult;
			EGridPlayerAttackRejectReason Reason = EGridPlayerAttackRejectReason::None;
			TestFalse(*FString::Printf(TEXT("%s target beyond range is refused"), *Context),
				Fixture.TurnManager->RequestCharacterAttackFromSlot(
					0, EGridEquipmentSlot::MainHand, Request, CombatResult, Reason));
			TestEqual(*FString::Printf(TEXT("%s out-of-range rejection reason"), *Context),
				Reason, EGridPlayerAttackRejectReason::TargetOutOfRange);
			TestEqual(*FString::Printf(TEXT("%s out-of-range cannot consume arrows"), *Context),
				Fixture.Party->PartyInventoryComponent->CountItemDefinitionInCharacterInventory(0, Arrows.ItemId), 2);
			TestEqual(*FString::Printf(TEXT("%s out-of-range costs zero AP"), *Context),
				Fixture.TurnManager->PlayerCharacterTurnStates[0].RemainingActionPoints, 4);
			TestEqual(*FString::Printf(TEXT("%s out-of-range produces no attack log"), *Context),
				Fixture.TurnManager->GetCombatLogEntries().Num(), LogsBefore);
		}
	}
	AddInfo(TEXT("[ARMEMENT-LOT02.16.2] ARM045/048 real combat shots, arrow projectiles, ammo and AP atomicity, wall and N1 range refusals. PIE/GPU/Continue still separate."));
	return true;
}


/** ARMEMENT-LOT02.16.3: real N1 one-unit throwing weapons. Production
 * definitions are non-stackable: do not simulate a fake equipment stack. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FARMEMENTLOT02163RealThrowingN1,
	"Grimrock.RPG.ARMEMENT.LOT02.16.3.RealThrowingN1",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FARMEMENTLOT02163RealThrowingN1::RunTest(const FString&)
{
	struct FCase { const TCHAR* Id; const TCHAR* Name; };
	const FCase Cases[] = {
		{ TEXT("ARM054"), TEXT("ThrowingKnife") },
		{ TEXT("ARM057"), TEXT("Javelin") },
		{ TEXT("ARM058"), TEXT("Dart") }
	};
	FGridCanonicalRegistryFixture Canonical;
	for (int32 Index = 0; Index < static_cast<int32>(UE_ARRAY_COUNT(Cases)); ++Index)
	{
		const FCase& Case = Cases[Index];
		const FString Context(Case.Id);
		const FName ItemId(*FString::Printf(TEXT("Weapon_%s_01"), Case.Name));
		FGridResolvedItem Physical;
		if (!TestTrue(*FString::Printf(TEXT("%s canonical N1 projectile ARM"), *Context),
			Canonical.Resolve(ItemId, 1, Physical)) ||
			!TestTrue(*FString::Printf(TEXT("%s non-stackable physical attack N1"), *Context),
				Physical.IsValid() && Physical.bIsArmament &&
				Physical.ItemId == ItemId && Physical.ItemLevel == 1 &&
				Physical.ArchetypeId == FName(Case.Id) &&
				Physical.MaxStack == 1 && Physical.Weapon.Projectile.bEnabled &&
				Physical.Weapon.HasAttackSourceInHand(EGridEquipmentSlot::MainHand)))
			return false;

		// The equipped attack transfers its one physical item to a real
		// projectile and never leaves an inventory duplicate.
		{
			FGridCombatHudFixture Fixture(0);
			FGridCanonicalLootTestScope RegistryScope;
			if (!TestTrue(TEXT("Throwing test combat world"), Fixture.IsReady()) ||
				!TestTrue(TEXT("ItemSystem attached to equipped throw world"),
					RegistryScope.Attach(Fixture.TestWorld.World)))
				return false;
			UGridPartyInventoryComponent* Inventory = Fixture.Party->PartyInventoryComponent;
			FGridItemInstance Equipped;
			Equipped.RuntimeObjectId = FGuid(16, 3, Index + 1, 1);
			Equipped.ItemDefinitionId = ItemId;
			Equipped.ItemLevel = 1;
			Equipped.Quantity = 1;
			Equipped.OwnerType = EGridItemOwnerType::EquipmentSlot;
			Equipped.OwnerGuid = Fixture.CharacterIds[0];
			Equipped.OwnerCharacterIndex = 0;
			Equipped.EquipmentSlot = EGridEquipmentSlot::MainHand;
			Inventory->PartyInventoryState.ActiveEquipment[0].MainHand = Equipped;
			Inventory->PartyInventoryState.ActiveEquipment[0].OffHand = FGridItemInstance();

			TArray<FGridAvailableCombatAction> Catalog;
			Fixture.TurnManager->GetAvailableCombatActions(0, Catalog);
			const FGridAvailableCombatAction* Action = Catalog.FindByPredicate(
				[&Equipped](const FGridAvailableCombatAction& A)
				{
					return A.SourceRuntimeId == Equipped.RuntimeObjectId &&
						A.Definition.SourcePolicy == EGridCombatActionSourcePolicy::Equipment &&
						A.Definition.ResolutionProfile == EGridCombatActionResolutionProfile::Attack;
				});
			if (!TestNotNull(*FString::Printf(TEXT("%s executable equipment attack"), *Context), Action) ||
				!TestTrue(*FString::Printf(TEXT("%s one item cost and action enabled"), *Context),
					Action->bEnabled && Action->CurrentSourceItemQuantityCost == 1))
				return false;
			const int32 Cost = Action->CurrentActionPointCost;
			if (!TestTrue(TEXT("Throw action fits N1 four-AP turn"), Cost > 0 && Cost <= 4))
				return false;

			FGridPlayerAttackRequest Request;
			FGridAttackResult Result;
			EGridPlayerAttackRejectReason RejectReason = EGridPlayerAttackRejectReason::None;
			const int32 LogsBefore = Fixture.TurnManager->GetCombatLogEntries().Num();
			if (!TestTrue(*FString::Printf(TEXT("%s real equipped throw accepted"), *Context),
					Fixture.TurnManager->RequestCharacterAttackFromSlot(
						0, EGridEquipmentSlot::MainHand, Request, Result, RejectReason)))
				return false;
			TestEqual(*FString::Printf(TEXT("%s AP charged exactly once"), *Context),
				Fixture.TurnManager->PlayerCharacterTurnStates[0].RemainingActionPoints, 4 - Cost);
			TestEqual(*FString::Printf(TEXT("%s combat resolved once"), *Context),
				Fixture.TurnManager->GetCombatLogEntries().Num() - LogsBefore, 1);
			TestEqual(*FString::Printf(TEXT("%s attack identifies thrown item"), *Context),
				Request.OffensiveItemDefinitionId, ItemId);
			FGridItemInstance StillEquipped;
			TestFalse(*FString::Printf(TEXT("%s spent hand is empty"), *Context),
				Inventory->GetEquippedItem(0, EGridEquipmentSlot::MainHand, StillEquipped));
			TestEqual(*FString::Printf(TEXT("%s source does not appear in bag"), *Context),
				Inventory->CountItemDefinitionInCharacterInventory(0, ItemId), 0);

			int32 Count = 0;
			for (TActorIterator<AGridThrownItemActor> It(Fixture.TestWorld.World); It; ++It)
			{
				if (IsValid(*It) && It->ThrownItemInstance.ItemDefinitionId == ItemId)
				{
					++Count;
					TestEqual(*FString::Printf(TEXT("%s physical throw preserves GUID"), *Context),
						It->ThrownItemInstance.RuntimeObjectId, Equipped.RuntimeObjectId);
					TestEqual(*FString::Printf(TEXT("%s physical projectile quantity"), *Context),
						It->ThrownItemInstance.Quantity, 1);
				}
			}
			TestEqual(*FString::Printf(TEXT("%s exactly one world projectile"), *Context), Count, 1);
		}

		// A physical inventory transfer is NOT a synchronous combat QuickItem.
		// Exercise the real native launcher here; cursor/HUD aiming is covered
		// independently by Grimrock.TechnicalDebt.TD02_1.WorldItemsContract.
		{
			FGridCombatHudFixture Fixture(0);
			FGridCanonicalLootTestScope RegistryScope;
			if (!TestTrue(TEXT("Canonical inventory throw combat world"), Fixture.IsReady()) ||
				!TestTrue(TEXT("ItemSystem attached to inventory throw world"),
					RegistryScope.Attach(Fixture.TestWorld.World)))
				return false;
			UGridPartyInventoryComponent* Inventory = Fixture.Party->PartyInventoryComponent;
			Inventory->PartyInventoryState.ActiveCharacters[0].Attributes.Strength = 20;
			FGridItemInstance BagItem;
			BagItem.RuntimeObjectId = FGuid(16, 3, Index + 1, 2);
			BagItem.ItemDefinitionId = ItemId;
			BagItem.ItemLevel = 1;
			BagItem.Quantity = 1;
			if (!TestTrue(TEXT("Canonical N1 throwable materializes"),
					Inventory->ApplyItemDefinitionToInstance(BagItem)) ||
				!TestTrue(TEXT("Physical N1 throwable placed into bag"),
					Inventory->AddItemToCharacterInventory(0, BagItem)))
				return false;
			const int32 APBefore = Fixture.TurnManager->PlayerCharacterTurnStates[0].RemainingActionPoints;
			const int32 LogsBefore = Fixture.TurnManager->GetCombatLogEntries().Num();
			if (!TestTrue(*FString::Printf(TEXT("%s real native inventory projectile launched"), *Context),
				Fixture.Party->TryThrowSelectedCharacterInventoryItem(ItemId, FVector(0.0f, 240.0f, 0.0f))))
				return false;
			TestEqual(TEXT("Exactly one N1 throwing item consumed from bag"),
				Inventory->CountItemDefinitionInCharacterInventory(0, ItemId), 0);
			TestFalse(TEXT("Physical native throw does not use ordinary cursor"),
				Fixture.Party->HasCursorItem());
			TestEqual(TEXT("Physical throw bypasses combat AP transaction"),
				Fixture.TurnManager->PlayerCharacterTurnStates[0].RemainingActionPoints, APBefore);
			TestEqual(TEXT("Physical throw does not fabricate a combat attack log"),
				Fixture.TurnManager->GetCombatLogEntries().Num(), LogsBefore);
			int32 Projectiles = 0;
			for (TActorIterator<AGridThrownItemActor> It(Fixture.TestWorld.World); It; ++It)
			{
				if (IsValid(*It) && It->ThrownItemInstance.ItemDefinitionId == ItemId)
				{
					++Projectiles;
					TestNotEqual(*FString::Printf(TEXT("%s projectile gets a fresh GUID"), *Context),
						It->ThrownItemInstance.RuntimeObjectId, BagItem.RuntimeObjectId);
					TestEqual(TEXT("Projectile carries one physical unit"),
						It->ThrownItemInstance.Quantity, 1);
					TestEqual(TEXT("Projectile retains N1"),
						It->ThrownItemInstance.ItemLevel, 1);
				}
			}
			TestEqual(*FString::Printf(TEXT("%s one native inventory projectile"), *Context),
				Projectiles, 1);
		}

	}
	return true;
}

/** ARMEMENT-LOT02.16.4: actual magic weapons use their N1 attack
 * profiles, do not demand arrows and respect wall/PA rejections. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FARMEMENTLOT02164MagicN1Execution,
	"Grimrock.RPG.ARMEMENT.LOT02.16.4.MagicN1Execution",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FARMEMENTLOT02164MagicN1Execution::RunTest(const FString&)
{
	struct FCase { const TCHAR* Id; const TCHAR* Asset; bool bTwoHanded; };
	const FCase Cases[] = {
		{ TEXT("ARM061"), TEXT("ArcaneWand"), false },
		{ TEXT("ARM062"), TEXT("FireWand"), false },
		{ TEXT("ARM067"), TEXT("ElementalStaff"), true },
		{ TEXT("ARM069"), TEXT("HolyScepter"), false }
	};
	FGridCanonicalRegistryFixture Canonical;
	for (int32 Index = 0; Index < static_cast<int32>(UE_ARRAY_COUNT(Cases)); ++Index)
	{
		const FString Context(Cases[Index].Id);
		const FName ItemId(*FString::Printf(TEXT("Weapon_%s_01"), Cases[Index].Asset));
		FGridResolvedItem Definition;
		if (!TestTrue(*FString::Printf(TEXT("%s real N1 canonical magic weapon"), *Context),
			Canonical.Resolve(ItemId, 1, Definition)) ||
			!TestTrue(TEXT("Magic item is valid and matches the N1 ARM archetype"),
				Definition.IsValid() && Definition.bIsArmament &&
				Definition.ItemId == ItemId && Definition.ItemLevel == 1 &&
				Definition.ArchetypeId == FName(Cases[Index].Id)) ||
			!TestEqual(TEXT("Magic item has canonical two-hand policy"),
				Definition.Weapon.HandPolicy == EGridHandPolicy::TwoHanded,
				Cases[Index].bTwoHanded) ||
			!TestTrue(TEXT("Magic item does not require arrows"),
				Definition.Weapon.RequiredAmmoKindId.IsNone()))
			return false;

		auto Configure = [this, &Definition, Index](FGridCombatHudFixture& F,
			FGridCanonicalLootTestScope& RegistryScope) -> bool
		{
			if (!TestTrue(TEXT("Magic test combat fixture is ready"), F.IsReady()) ||
				!TestTrue(TEXT("Production ItemSystem attached for magic combat"),
					RegistryScope.Attach(F.TestWorld.World)))
				return false;
			FGridItemInstance Weapon;
			Weapon.RuntimeObjectId = FGuid(16, 4, Index + 1, 1);
			Weapon.ItemDefinitionId = Definition.ItemId;
			Weapon.ItemLevel = 1;
			Weapon.Quantity = 1;
			Weapon.OwnerType = EGridItemOwnerType::EquipmentSlot;
			Weapon.OwnerCharacterIndex = 0;
			Weapon.OwnerGuid = F.CharacterIds[0];
			Weapon.EquipmentSlot = EGridEquipmentSlot::MainHand;
			F.Party->PartyInventoryComponent->PartyInventoryState.ActiveEquipment[0].MainHand = Weapon;
			F.Party->PartyInventoryComponent->PartyInventoryState.ActiveEquipment[0].OffHand = FGridItemInstance();
			F.Hud->RefreshFromSources();
			return true;
		};

		{
			FGridCombatHudFixture F(0);
			FGridCanonicalLootTestScope RegistryScope;
			if (!Configure(F, RegistryScope))
				return false;
			TArray<FGridAvailableCombatAction> Actions;
			F.TurnManager->GetAvailableCombatActions(0, Actions);
			const FGridAvailableCombatAction* Action = Actions.FindByPredicate(
				[ItemId](const FGridAvailableCombatAction& A)
				{
					return A.SourceDefinitionId == ItemId &&
						A.Definition.SourcePolicy == EGridCombatActionSourcePolicy::Equipment &&
						A.Definition.ResolutionProfile == EGridCombatActionResolutionProfile::Attack;
				});
			if (!TestNotNull(*FString::Printf(TEXT("%s real ranged magic attack"), *Context), Action) ||
				!TestTrue(TEXT("Ranged direct magic action and LOS"),
					Action->Definition.ActionType == EGridCombatActionType::RangedAttack &&
					Action->Definition.bRequiresLineOfSight && Action->bEnabled) ||
				!TestTrue(TEXT("No arbitrary ammunition or mana consumable"),
					Action->CurrentSourceItemQuantityCost == 0 &&
					Action->CurrentActionPointCost > 0 &&
					Action->CurrentActionPointCost <= 4))
				return false;
			const int32 Cost = Action->CurrentActionPointCost;
			const int32 ManaCost = Action->CurrentManaCost;
			const int32 ManaBefore = F.Party->PartyInventoryComponent->PartyInventoryState.ActiveCharacters[0].Resources.CurrentMana;
			const int32 LogsBefore = F.TurnManager->GetCombatLogEntries().Num();
			FGridCombatActionRequestResult Out;
			if (!TestTrue(*FString::Printf(TEXT("%s real magic attack accepted"), *Context),
					F.Hud->RequestHotbarSlot(0, Out)) ||
				!TestTrue(TEXT("Magic attack action accepted"), Out.bAccepted))
				return false;
			TestEqual(TEXT("Magic action charged correct AP once"),
				F.TurnManager->PlayerCharacterTurnStates[0].RemainingActionPoints, 4 - Cost);
			TestEqual(TEXT("Magic action used only its authored mana cost"),
				F.Party->PartyInventoryComponent->PartyInventoryState.ActiveCharacters[0].Resources.CurrentMana,
				ManaBefore - ManaCost);
			TestEqual(TEXT("Magic attack logged exactly once"),
				F.TurnManager->GetCombatLogEntries().Num() - LogsBefore, 1);
			TestEqual(TEXT("Magic weapon remains held after attacking"),
				F.Party->PartyInventoryComponent->PartyInventoryState.ActiveEquipment[0].MainHand.ItemDefinitionId,
				Definition.ItemId);
			TestEqual(TEXT("Correct N1 magic source resolved"),
				Out.AttackRequest.OffensiveItemDefinitionId, Definition.ItemId);
			TestTrue(TEXT("Magic hit result has a real combat trace"),
				Out.AttackResult.Trace.bValid && Out.AttackResult.Trace.Attack.Roll.bUsed);
		}

		{
			FGridCombatHudFixture F(0);
			FGridCanonicalLootTestScope RegistryScope;
			if (!Configure(F, RegistryScope))
				return false;
			F.Runtime->LevelAsset->GetCellMutable(1, 1).NorthWall = EGridWallType::Solid;
			const int32 ManaBefore = F.Party->PartyInventoryComponent->PartyInventoryState.ActiveCharacters[0].Resources.CurrentMana;
			FGridPlayerAttackRequest Request;
			FGridAttackResult Result;
			EGridPlayerAttackRejectReason Reject = EGridPlayerAttackRejectReason::None;
			TestFalse(*FString::Printf(TEXT("%s wall rejects direct magic attack"), *Context),
				F.TurnManager->RequestCharacterAttackFromSlot(0, EGridEquipmentSlot::MainHand,
					Request, Result, Reject));
			TestEqual(TEXT("Magic ranged refusal has blocked passage reason"),
				Reject, EGridPlayerAttackRejectReason::PassageBlocked);
			TestEqual(TEXT("Magic wall refusal has no AP cost"),
				F.TurnManager->PlayerCharacterTurnStates[0].RemainingActionPoints, 4);
			TestEqual(TEXT("Magic wall refusal has no mana cost"),
				F.Party->PartyInventoryComponent->PartyInventoryState.ActiveCharacters[0].Resources.CurrentMana, ManaBefore);
			TestEqual(TEXT("Magic wall refusal creates no combat resolution"),
				F.TurnManager->GetCombatLogEntries().Num(), 0);
		}
	}
	return true;
}

/** ARMEMENT-LOT02.16.5: real passive equipment adds only the remaining,
 * type-specific armor charge; moving the same GUID must never refill it. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FARMEMENTLOT02165PassiveN1Execution,
	"Grimrock.RPG.ARMEMENT.LOT02.16.5.PassiveN1Execution",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FARMEMENTLOT02165PassiveN1Execution::RunTest(const FString&)
{
	struct FCase { const TCHAR* Id; const TCHAR* Asset; };
	const FCase Cases[] = {
		{ TEXT("ARM070"), TEXT("ArcaneOrb") },
		{ TEXT("ARM075"), TEXT("RoundShield") },
		{ TEXT("ARM081"), TEXT("HolyAegis") }
	};
	for (int32 Index = 0; Index < static_cast<int32>(UE_ARRAY_COUNT(Cases)); ++Index)
	{
		const FString Context(Cases[Index].Id);
		const FName ItemId(*FString::Printf(TEXT("Weapon_%s_01"), Cases[Index].Asset));
		FGridCombatHudFixture F(0);
		FGridCanonicalLootTestScope RegistryScope;
		if (!TestTrue(TEXT("Passive combat fixture"), F.IsReady()) ||
			!TestTrue(TEXT("Real ItemSystem attached for passive equipment"),
				RegistryScope.Attach(F.TestWorld.World)))
			return false;
		FGridResolvedItem Definition;
		if (!TestTrue(*FString::Printf(TEXT("%s real canonical N1 passive"), *Context),
				RegistryScope.Registry->ResolveItem(ItemId, 1, Definition)) ||
			!TestTrue(TEXT("Canonical passive identity and OffHand permission"),
				Definition.IsValid() && Definition.bIsArmament &&
				Definition.ItemId == ItemId && Definition.ItemLevel == 1 &&
				Definition.ArchetypeId == FName(Cases[Index].Id) &&
				Definition.Weapon.Kind != EGridArmamentKind::Weapon &&
				Definition.Weapon.CanEquipInHand(EGridEquipmentSlot::OffHand) &&
				!Definition.Weapon.HasAttackSourceInHand(EGridEquipmentSlot::OffHand)))
			return false;
		UGridPartyInventoryComponent* Inventory = F.Party->PartyInventoryComponent;
		Inventory->PartyInventoryState.ActiveEquipment[0].MainHand = FGridItemInstance();
		Inventory->PartyInventoryState.ActiveEquipment[0].OffHand = FGridItemInstance();
		const int32 PhysicalBefore = Inventory->GetEffectiveCurrentPhysicalArmor(0);
		const int32 MagicalBefore = Inventory->GetEffectiveCurrentMagicalArmor(0);

		FGridItemInstance Item;
		Item.RuntimeObjectId = FGuid(16, 5, Index + 1, 1);
		Item.ItemDefinitionId = Definition.ItemId;
		Item.ItemLevel = 1;
		Item.Quantity = 1;
		if (!TestTrue(TEXT("Real passive instance resolved"), Inventory->ApplyItemDefinitionToInstance(Item)) ||
			!TestTrue(TEXT("Real passive item added to bag"), Inventory->AddItemToCharacterInventory(0, Item)))
			return false;
		const TArray<FGridInventorySlot>& Bag = Inventory->PartyInventoryState.ActiveCharacters[0].InventorySlots;
		int32 BagIndex = INDEX_NONE;
		for (int32 I = 0; I < Bag.Num(); ++I)
		{
			if (!Bag[I].IsEmpty() && Bag[I].Item.RuntimeObjectId == Item.RuntimeObjectId)
			{
				BagIndex = I;
				break;
			}
		}
		if (!TestTrue(TEXT("Physical passive found in bag"), BagIndex != INDEX_NONE) ||
			!TestTrue(TEXT("Equip actual passive to OffHand"),
				Inventory->EquipItemFromInventorySlot(0, BagIndex, EGridEquipmentSlot::OffHand)))
			return false;
		// Canonical ARM N1 is the only source of nominal armor;
		// spent amounts are bound exclusively to the physical GUID.
		const int32 NominalPhysical = Definition.Weapon.PhysicalArmor;
		const int32 NominalMagical = Definition.Weapon.MagicalArmor;
		TestEqual(TEXT("No duplicate physical armor reserve"),
			Inventory->GetEffectiveCurrentPhysicalArmor(0), PhysicalBefore + NominalPhysical);
		TestEqual(TEXT("No duplicate magical armor reserve"),
			Inventory->GetEffectiveCurrentMagicalArmor(0), MagicalBefore + NominalMagical);
		F.Hud->RefreshFromSources();
		TestEqual(TEXT("A passive does not create an attack button"),
			F.Hud->View.Actions[0].Action.Definition.ActionId, FName(TEXT("Attack_Unarmed")));
		TArray<FGridAvailableCombatAction> Catalog;
		F.TurnManager->GetAvailableCombatActions(0, Catalog);
		TestFalse(TEXT("Passive adds no offensive combat source"),
			Catalog.ContainsByPredicate(
				[ItemId](const FGridAvailableCombatAction& A)
				{
					return A.SourceDefinitionId == ItemId &&
						A.Definition.ResolutionProfile == EGridCombatActionResolutionProfile::Attack;
				}));
		const int32 PhysicalDebit = NominalPhysical > 0 ? 1 : 0;
		const int32 MagicalDebit = NominalMagical > 0 ? 1 : 0;
		if (PhysicalDebit)
		{
			TArray<FGridArmorAbsorptionSourceTrace> Sources;
			TestEqual(TEXT("Physical equipment takes one real point"),
				Inventory->ApplyPhysicalArmorDamage(0, PhysicalDebit, &Sources), PhysicalDebit);
		}
		if (MagicalDebit)
		{
			TestEqual(TEXT("Magical equipment takes one real point"),
				Inventory->ApplyMagicalArmorDamage(0, MagicalDebit), MagicalDebit);
		}
		FGridItemInstance Spent;
		if (!TestTrue(TEXT("Equipped passive still exists"), Inventory->GetEquippedItem(0, EGridEquipmentSlot::OffHand, Spent)))
			return false;
		TestEqual(TEXT("Physical spent charge recorded on instance"),
			Spent.AbsorbedEquipmentPhysicalArmor, PhysicalDebit);
		TestEqual(TEXT("Magical spent charge recorded on instance"),
			Spent.AbsorbedEquipmentMagicalArmor, MagicalDebit);
		const int32 PhysicalAfter = Inventory->GetEffectiveCurrentPhysicalArmor(0);
		const int32 MagicalAfter = Inventory->GetEffectiveCurrentMagicalArmor(0);
		if (!TestTrue(TEXT("Unequip the same passive physical GUID"),
				Inventory->UnequipItemToInventory(0, EGridEquipmentSlot::OffHand)))
			return false;
		const TArray<FGridInventorySlot>& BagAfter = Inventory->PartyInventoryState.ActiveCharacters[0].InventorySlots;
		int32 RestoredIndex = INDEX_NONE;
		for (int32 I = 0; I < BagAfter.Num(); ++I)
		{
			if (!BagAfter[I].IsEmpty() && BagAfter[I].Item.RuntimeObjectId == Item.RuntimeObjectId)
			{
				RestoredIndex = I;
				TestEqual(TEXT("Physical charge survives move to bag"),
					BagAfter[I].Item.AbsorbedEquipmentPhysicalArmor, PhysicalDebit);
				TestEqual(TEXT("Magical charge survives move to bag"),
					BagAfter[I].Item.AbsorbedEquipmentMagicalArmor, MagicalDebit);
				break;
			}
		}
		if (!TestTrue(TEXT("Same GUID found for re-equip"), RestoredIndex != INDEX_NONE) ||
			!TestTrue(TEXT("Re-equip without recharge"),
				Inventory->EquipItemFromInventorySlot(0, RestoredIndex, EGridEquipmentSlot::OffHand)))
			return false;
		FGridItemInstance Restored;
		TestTrue(TEXT("Original passive GUID still equipped"),
			Inventory->GetEquippedItem(0, EGridEquipmentSlot::OffHand, Restored) &&
			Restored.RuntimeObjectId == Item.RuntimeObjectId);
		TestEqual(TEXT("Re-equipping cannot restore spent physical armor"),
			Inventory->GetEffectiveCurrentPhysicalArmor(0), PhysicalAfter);
		TestEqual(TEXT("Re-equipping cannot restore spent magical armor"),
			Inventory->GetEffectiveCurrentMagicalArmor(0), MagicalAfter);
	}
	return true;
}


#endif
