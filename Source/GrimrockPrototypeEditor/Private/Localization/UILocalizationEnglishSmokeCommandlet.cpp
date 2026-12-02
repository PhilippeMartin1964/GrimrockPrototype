#include "Localization/UILocalizationEnglishSmokeCommandlet.h"

#include "HAL/IConsoleManager.h"
#include "Internationalization/Internationalization.h"
#include "Internationalization/TextLocalizationManager.h"
#include "RPG/StatusEffects/GridStatusEffectPresentation.h"
#include "UI/UILocalizationText.h"

UUILocalizationEnglishSmokeCommandlet::UUILocalizationEnglishSmokeCommandlet()
{
	IsClient = false;
	IsServer = false;
	IsEditor = true;
	LogToConsole = true;
}

int32 UUILocalizationEnglishSmokeCommandlet::Main(const FString& Params)
{
	(void)Params;

	FInternationalization& Internationalization = FInternationalization::Get();
	FTextLocalizationManager& LocalizationManager = FTextLocalizationManager::Get();

	IConsoleVariable* ForceGameLocalizationCVar =
		IConsoleManager::Get().FindConsoleVariable(TEXT("Localization.ForceLoadGameLocalizationInEditor"));
	if (!ForceGameLocalizationCVar)
	{
		UE_LOG(LogTemp, Error, TEXT("[UI-LOCALIZATION01.6] Missing Localization.ForceLoadGameLocalizationInEditor CVar."));
		return 1;
	}

	ForceGameLocalizationCVar->Set(1, ECVF_SetByCode);
	if (!LocalizationManager.ShouldForceLoadGameLocalization())
	{
		UE_LOG(LogTemp, Error, TEXT("[UI-LOCALIZATION01.6] Game localization is still disabled in editor context."));
		return 1;
	}

	FInternationalization::FCultureStateSnapshot Snapshot;
	Internationalization.BackupCultureState(Snapshot);

	bool bSucceeded = true;
	auto CheckText =
		[&](const TCHAR* Culture, const TCHAR* Key, const TCHAR* Expected)
		{
			if (!Internationalization.SetCurrentCulture(Culture))
			{
				UE_LOG(LogTemp, Error, TEXT("[UI-LOCALIZATION01.6] Unable to activate culture '%s'."), Culture);
				bSucceeded = false;
				return;
			}

			// Commandlets run in editor context. Explicitly reload and wait for
			// project localization resources after changing culture so the
			// String Table display strings are evaluated against the new LocRes.
			LocalizationManager.RefreshResources();
			LocalizationManager.WaitForAsyncTasks();

			const FString Actual = FUILocalizationText::Get(Key).ToString();
			if (Actual != Expected)
			{
				UE_LOG(LogTemp, Error, TEXT("[UI-LOCALIZATION01.6] Culture='%s' Key='%s' Expected='%s' Actual='%s'."), Culture, Key, Expected, *Actual);
				bSucceeded = false;
			}
			else
			{
				UE_LOG(LogTemp, Display, TEXT("[UI-LOCALIZATION01.6] PASS Culture='%s' Key='%s' Text='%s'."), Culture, Key, *Actual);
			}
		};

	CheckText(TEXT("fr"), TEXT("CharacterCreation.Attribute.Dexterity"), TEXT("Dextérité"));
	CheckText(TEXT("en"), TEXT("CharacterCreation.Attribute.Dexterity"), TEXT("Dexterity"));
	CheckText(TEXT("fr"), TEXT("CharacterCreation.Gender.Female"), TEXT("Féminin"));
	CheckText(TEXT("fr"), TEXT("CharacterCreation.Identity.Title"), TEXT("Identité du personnage"));
	CheckText(TEXT("en"), TEXT("CharacterCreation.Gender.Female"), TEXT("Female"));
	CheckText(TEXT("en"), TEXT("CharacterCreation.Gender.Male"), TEXT("Male"));
	CheckText(TEXT("en"), TEXT("CharacterCreation.Identity.Title"), TEXT("Character Identity"));
	CheckText(TEXT("en"), TEXT("CharacterCreation.Wizard.Step.Summary"), TEXT("Summary"));
	CheckText(TEXT("en"), TEXT("CharacterCreation.Summary.State.Ready.Create"), TEXT("Ready to create character."));
	CheckText(TEXT("fr"), TEXT("Status.Tooltip.Duration"), TEXT("Durée : {Duration}"));
	CheckText(TEXT("en"), TEXT("Status.Tooltip.Duration"), TEXT("Duration: {Duration}"));
	CheckText(TEXT("en"), TEXT("Status.Control.BlockTranslation"), TEXT("Grid movement is blocked."));
	CheckText(TEXT("en"), TEXT("Status.Tooltip.PeriodicDamage"), TEXT("Periodic damage active."));

	auto CheckDuration =
		[&](const TCHAR* Culture, EGridStatusEffectDurationUnit Unit, int32 Count, const TCHAR* Expected)
		{
			if (!Internationalization.SetCurrentCulture(Culture))
			{
				UE_LOG(LogTemp, Error, TEXT("[UI-LOCALIZATION01.7] Unable to activate culture '%s'."), Culture);
				bSucceeded = false;
				return;
			}

			LocalizationManager.RefreshResources();
			LocalizationManager.WaitForAsyncTasks();

			const FString Actual = FGridStatusEffectPresentationBuilder::FormatDuration(Unit, Count).ToString();
			if (Actual != Expected)
			{
				UE_LOG(
					LogTemp,
					Error,
					TEXT("[UI-LOCALIZATION01.7] Culture='%s' StatusDuration Expected='%s' Actual='%s'."),
					Culture,
					Expected,
					*Actual);
				bSucceeded = false;
			}
			else
			{
				UE_LOG(
					LogTemp,
					Display,
					TEXT("[UI-LOCALIZATION01.7] PASS Culture='%s' StatusDuration Text='%s'."),
					Culture,
					*Actual);
			}
		};

	CheckDuration(TEXT("fr"), EGridStatusEffectDurationUnit::Rounds, 2, TEXT("2 manches"));
	CheckDuration(TEXT("en"), EGridStatusEffectDurationUnit::Rounds, 2, TEXT("2 rounds"));

	CheckText(TEXT("fr"), TEXT("Interaction.Door.Open"), TEXT("Ouvrir la porte"));
	CheckText(TEXT("en"), TEXT("Interaction.Door.Open"), TEXT("Open door"));
	CheckText(TEXT("en"), TEXT("Interaction.Button.Push"), TEXT("Push button"));
	CheckText(TEXT("en"), TEXT("Interaction.Item.Take"), TEXT("Take"));
	CheckText(TEXT("en"), TEXT("Interaction.Readable.Read"), TEXT("Read"));
	CheckText(TEXT("en"), TEXT("Interaction.Receptacle.PlaceItem"), TEXT("Place item"));
	CheckText(TEXT("en"), TEXT("Interaction.Lock.Locked"), TEXT("The lock is locked."));

	CheckText(TEXT("fr"), TEXT("Combat.State.Active"), TEXT("ACTIF"));
	CheckText(TEXT("en"), TEXT("Combat.State.Active"), TEXT("ACTIVE"));
	CheckText(TEXT("en"), TEXT("Combat.EndTurn.EnemyTurn"), TEXT("Enemy turn"));
	CheckText(TEXT("en"), TEXT("Combat.Hotbar.EmptyTooltip"), TEXT("Drop an inventory item, spell, or ability here."));
	CheckText(TEXT("en"), TEXT("Combat.Hotbar.Tooltip.Cost"), TEXT("Cost: {Cost}"));
	CheckText(TEXT("fr"), TEXT("Combat.Initiative.Round"), TEXT("MANCHE {Round}"));
	CheckText(TEXT("en"), TEXT("Combat.Initiative.Round"), TEXT("ROUND {Round}"));
	CheckText(TEXT("en"), TEXT("Combat.Resource.ActionPoints"), TEXT("AP {Current} / {Maximum}"));
	CheckText(TEXT("en"), TEXT("Combat.Targeting.Invalid.OutOfRange"), TEXT("This cell is out of range."));
	CheckText(TEXT("en"), TEXT("Combat.Action.Unavailable.StatusBlocksSpells"), TEXT("A status effect prevents spell use."));

	CheckText(TEXT("fr"), TEXT("Inventory.Bag.Weight"), TEXT("Poids : {Current} / {Maximum}"));
	CheckText(TEXT("en"), TEXT("Inventory.Bag.Weight"), TEXT("Weight: {Current} / {Maximum}"));
	CheckText(TEXT("en"), TEXT("SaveLoad.Slot.Primary"), TEXT("Primary save"));
	CheckText(TEXT("en"), TEXT("SaveLoad.Slot.Numbered"), TEXT("Save {Index}"));
	CheckText(TEXT("en"), TEXT("SaveLoad.Slot.Available"), TEXT("Available"));
	CheckText(TEXT("en"), TEXT("SaveLoad.Slot.Unavailable"), TEXT("Unavailable"));
	CheckText(TEXT("en"), TEXT("Spellbook.Fallback.DefinitionUnavailable"), TEXT("Spell definition unavailable."));
	CheckText(TEXT("fr"), TEXT("Spellbook.School.Fire"), TEXT("Feu"));
	CheckText(TEXT("en"), TEXT("Spellbook.School.Fire"), TEXT("Fire"));
	CheckText(TEXT("en"), TEXT("Progression.Skill.AllocationFailed"), TEXT("Skill allocation failed."));
	CheckText(TEXT("en"), TEXT("Progression.Skill.CancellationFailed"), TEXT("Skill allocation cancellation failed."));

	CheckText(TEXT("fr"), TEXT("Recruitment.Registration.IdentityCollision"), TEXT("Ce compagnon entre en conflit avec un personnage déjà enregistré."));
	CheckText(TEXT("en"), TEXT("Recruitment.Registration.IdentityCollision"), TEXT("This companion conflicts with a character already registered."));
	CheckText(TEXT("en"), TEXT("Recruitment.Registration.InvalidDefinition"), TEXT("This companion's data is invalid."));
	CheckText(TEXT("en"), TEXT("Recruitment.Registration.InvalidInventory"), TEXT("The party is not available to prepare this companion."));
	CheckText(TEXT("en"), TEXT("Recruitment.Activation.CandidateNotFound"), TEXT("This companion is no longer available in the reserve."));
	CheckText(TEXT("en"), TEXT("Recruitment.Activation.InvalidCandidate"), TEXT("This companion cannot be recruited because its data is invalid."));
	CheckText(TEXT("en"), TEXT("Recruitment.Activation.PartyFull"), TEXT("The party is full. This companion remains available in the reserve."));

	CheckText(TEXT("fr"), TEXT("Interaction.Throw.NoActiveLevel"), TEXT("Aucun niveau actif."));
	CheckText(TEXT("en"), TEXT("Interaction.Throw.NoActiveLevel"), TEXT("No active level."));
	CheckText(TEXT("en"), TEXT("Interaction.Throw.NoTargetUnderCursor"), TEXT("No throw target under the cursor."));
	CheckText(TEXT("en"), TEXT("Interaction.Throw.Failed"), TEXT("Throw failed."));
	CheckText(TEXT("en"), TEXT("Interaction.Throw.TooHeavy"), TEXT("Too heavy: {Weight} kg (maximum {MaximumWeight} kg with Strength {Strength})."));
	CheckText(TEXT("en"), TEXT("Combat.Targeting.SelectDungeonCell"), TEXT("Select a dungeon cell."));
	CheckText(TEXT("en"), TEXT("Progression.LevelUp.CharacterFallback"), TEXT("Character {Index}"));

	// ARMEMENT-INSPECTION02.5B.9A: exercise compiled resources, not just the PO.
	CheckText(TEXT("fr"), TEXT("Item.Examination.GeneralInformation"), TEXT("Informations générales"));
	CheckText(TEXT("en"), TEXT("Item.Examination.GeneralInformation"), TEXT("General information"));
	CheckText(TEXT("fr"), TEXT("Item.Examination.TypeLabel"), TEXT("Type\u00a0:"));
	CheckText(TEXT("en"), TEXT("Item.Examination.TypeLabel"), TEXT("Type:"));
	CheckText(TEXT("fr"), TEXT("Item.Examination.WeightLabel"), TEXT("Poids unitaire (kg)\u00a0:"));
	CheckText(TEXT("en"), TEXT("Item.Examination.WeightLabel"), TEXT("Unit weight (kg):"));
	CheckText(TEXT("fr"), TEXT("Item.Examination.QuantityLabel"), TEXT("Quantité\u00a0:"));
	CheckText(TEXT("en"), TEXT("Item.Examination.QuantityLabel"), TEXT("Quantity:"));
	CheckText(TEXT("fr"), TEXT("Item.Examination.TotalWeightLabel"), TEXT("Poids total (kg)\u00a0:"));
	CheckText(TEXT("en"), TEXT("Item.Examination.TotalWeightLabel"), TEXT("Total weight (kg):"));
	CheckText(TEXT("fr"), TEXT("Item.Examination.NoActions"), TEXT("Aucune action associée."));
	CheckText(TEXT("en"), TEXT("Item.Examination.NoActions"), TEXT("No bound actions."));
	CheckText(TEXT("fr"), TEXT("Item.Examination.Action.Name.Melee"), TEXT("Attaque de mêlée"));
	CheckText(TEXT("en"), TEXT("Item.Examination.Action.Name.Melee"), TEXT("Melee attack"));
	CheckText(TEXT("fr"), TEXT("Item.Examination.Action.Name.Ranged"), TEXT("Attaque à distance"));
	CheckText(TEXT("en"), TEXT("Item.Examination.Action.Name.Ranged"), TEXT("Ranged attack"));
	CheckText(TEXT("fr"), TEXT("Item.Examination.Action.Name.Use"), TEXT("Utiliser"));
	CheckText(TEXT("en"), TEXT("Item.Examination.Action.Name.Use"), TEXT("Use"));
	CheckText(TEXT("fr"), TEXT("Item.Examination.Action.Name.Generic"), TEXT("Action"));
	CheckText(TEXT("en"), TEXT("Item.Examination.Action.Name.Generic"), TEXT("Action"));
	CheckText(TEXT("fr"), TEXT("Item.Examination.Title"), TEXT("Examiner"));
	CheckText(TEXT("en"), TEXT("Item.Examination.Title"), TEXT("Examine"));
	CheckText(TEXT("en"), TEXT("Item.Examination.Action.RemoveStatus"), TEXT("Removes up to {Count} status effect(s) from: {Names}"));
	CheckText(TEXT("en"), TEXT("Item.Examination.Action.ScalePerRank"), TEXT("{Base} + {Scale} x {Skill} rank"));
	CheckText(TEXT("en"), TEXT("Item.Examination.Action.SurfaceInteraction"), TEXT("Triggers a compatible reaction with the existing surface"));
	CheckText(TEXT("en"), TEXT("Talent.Detail.Target"), TEXT("Target:"));
	CheckText(TEXT("en"), TEXT("Talent.Detail.ItemCost"), TEXT("Items consumed:"));
	CheckText(TEXT("en"), TEXT("Talent.Detail.CooldownRounds"), TEXT("Cooldown:"));
	CheckText(TEXT("en"), TEXT("Talent.Target.Hostile"), TEXT("One enemy"));
	CheckText(TEXT("en"), TEXT("Talent.Value.Required"), TEXT("Required"));
	CheckText(TEXT("en"), TEXT("Combat.Tooltip.Label.Health"), TEXT("Health:"));
	CheckText(TEXT("en"), TEXT("Combat.Cost.ActionPoints"), TEXT("{ActionPoints} AP"));
	CheckText(TEXT("fr"), TEXT("Item.Examination.View.Front"), TEXT("Face"));
	CheckText(TEXT("en"), TEXT("Item.Examination.View.Front"), TEXT("Front"));
	CheckText(TEXT("fr"), TEXT("Item.Examination.View.Side"), TEXT("Profil"));
	CheckText(TEXT("en"), TEXT("Item.Examination.View.Side"), TEXT("Side"));
	CheckText(TEXT("fr"), TEXT("Item.Examination.View.Back"), TEXT("Dos"));
	CheckText(TEXT("en"), TEXT("Item.Examination.View.Back"), TEXT("Back"));
	CheckText(TEXT("fr"), TEXT("Item.Examination.View.Reset"), TEXT("Recentrer"));
	CheckText(TEXT("en"), TEXT("Item.Examination.View.Reset"), TEXT("Reset view"));
	CheckText(TEXT("fr"), TEXT("Item.Examination.Weight"), TEXT("Poids unitaire (kg)"));
	CheckText(TEXT("en"), TEXT("Item.Examination.Weight"), TEXT("Unit weight (kg)"));
	CheckText(TEXT("fr"), TEXT("Item.Examination.Quantity"), TEXT("Quantité"));
	CheckText(TEXT("en"), TEXT("Item.Examination.Quantity"), TEXT("Quantity"));
	CheckText(TEXT("fr"), TEXT("Item.Examination.Stats"), TEXT("Caractéristiques"));
	CheckText(TEXT("en"), TEXT("Item.Examination.Stats"), TEXT("Item attributes"));
	CheckText(TEXT("fr"), TEXT("Item.Examination.Actions"), TEXT("Actions associées"));
	CheckText(TEXT("en"), TEXT("Item.Examination.Actions"), TEXT("Bound actions"));
	CheckText(TEXT("fr"), TEXT("Item.Examination.Close"), TEXT("Fermer"));
	CheckText(TEXT("en"), TEXT("Item.Examination.Close"), TEXT("Close"));
	CheckText(TEXT("fr"), TEXT("Inventory.Tooltip.ItemLevelFormat"), TEXT("Niveau {Level}"));
	CheckText(TEXT("en"), TEXT("Inventory.Tooltip.ItemLevelFormat"), TEXT("Level {Level}"));
	CheckText(TEXT("fr"), TEXT("Inventory.Tooltip.Weapon.Stat.DamageType"), TEXT("Type de dégâts"));
	CheckText(TEXT("en"), TEXT("Inventory.Tooltip.Weapon.Stat.DamageType"), TEXT("Damage type"));
	CheckText(TEXT("fr"), TEXT("Inventory.Tooltip.Global.Stat.CurrentPhysicalArmor"), TEXT("Armure restante"));
	CheckText(TEXT("en"), TEXT("Inventory.Tooltip.Global.Stat.CurrentPhysicalArmor"), TEXT("Remaining armor"));
	CheckText(TEXT("fr"), TEXT("Combat.Cost.ActionPointsMana"), TEXT("{ActionPoints} PA | {Mana} mana"));
	CheckText(TEXT("en"), TEXT("Combat.Cost.ActionPointsMana"), TEXT("{ActionPoints} AP | {Mana} mana"));
	CheckText(TEXT("fr"), TEXT("CharacterCreation.Attribute.Strength"), TEXT("Force"));
	CheckText(TEXT("en"), TEXT("CharacterCreation.Attribute.Strength"), TEXT("Strength"));

	Internationalization.RestoreCultureState(Snapshot);
	LocalizationManager.RefreshResources();
	LocalizationManager.WaitForAsyncTasks();

	if (!bSucceeded)
	{
		UE_LOG(LogTemp, Error, TEXT("[UI-LOCALIZATION01.6] English smoke test failed."));
		return 1;
	}

	UE_LOG(LogTemp, Display, TEXT("[UI-LOCALIZATION01.6] English smoke test passed."));
	return 0;
}
