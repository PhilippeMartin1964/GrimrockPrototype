#include "UI/GridItemExaminationActionWidget.h"

#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "RPG/RPGAuthoringIdentityResolver.h"
#include "RPG/RPGClassAsset.h"
#include "UI/RPGTalentPresentationAsset.h"
#include "RPG/StatusEffects/GridStatusEffectPresentation.h"
#include "RPG/StatusEffects/GridStatusEffectDefinitionAsset.h"
#include "RPG/StatusEffects/GridStatusEffectPersistence.h"
#include "UI/GridQuickItemSurfaceTooltipText.h"
#include "UI/UILocalizationText.h"
#include "GridCombatActionText.h"

namespace
{
	void AddLine(TArray<FText>& Lines, const TCHAR* Key, const FText& Value)
	{
		if (!Value.IsEmpty())
		{
			Lines.Add(FText::Format(FText::FromString(TEXT("{0} {1}")), FUILocalizationText::Get(Key), Value));
		}
	}

	void AddPositive(TArray<FText>& Lines, const TCHAR* Key, int32 Value)
	{
		if (Value > 0) AddLine(Lines, Key, FText::AsNumber(Value));
	}

	void AddRestore(TArray<FText>& Lines, const TCHAR* Key, int32 Value, int32 Percent)
	{
		if (Value > 0)
		{
			AddLine(Lines, Key, FText::Format(FText::FromString(TEXT("+{0}")), FText::AsNumber(Value)));
		}
		if (Percent > 0)
		{
			AddLine(Lines, Key, FText::Format(FText::FromString(TEXT("+{0}%")), FText::AsNumber(Percent)));
		}
	}

	FText JoinLines(const TArray<FText>& Lines)
	{
		return FText::Join(FText::FromString(TEXT("\n")), Lines);
	}

	// Use the same status duration formatter as the live status presentation.
	FText StatusApplicationText(const FGridCombatStatusApplicationProfile& Profile,
		const UGridStatusEffectDefinitionAsset& Status)
	{
		const int32 Duration = Profile.DurationOverride == INDEX_NONE
			? Status.DefaultDuration : Profile.DurationOverride;
		const FText DurationText = FGridStatusEffectPresentationBuilder::FormatDuration(Status.DurationUnit, Duration);
		if (Profile.InitialStackCount > 1)
		{
			return FText::FormatNamed(FUILocalizationText::Get(TEXT("Status.Label.StackedTimed")),
				TEXT("Name"), Status.DisplayName, TEXT("Stacks"), Profile.InitialStackCount,
				TEXT("Duration"), DurationText);
		}
		return FText::FormatNamed(FUILocalizationText::Get(TEXT("Status.Label.Timed")),
			TEXT("Name"), Status.DisplayName, TEXT("Duration"), DurationText);
	}

	FText RequirementName(FName Id, const URPGTalentPresentationAsset& Catalog)
	{
		// The class and talent presentation assets own their names. Do not
		// display an internal requirement token or guess a character's class.
		for (const FRPGClassPresentationDefinition& Entry : Catalog.Classes)
		{
			for (const FRPGTalentBranchPresentationDefinition& Branch : Entry.Branches)
			{
				if (const FRPGTalentNodePresentationDefinition* Node = Branch.FindNodeOverride(Id))
				{
					if (!Node->DisplayName.IsEmpty()) return Node->DisplayName;
				}
			}
			const URPGClassAsset* Class = FRPGAuthoringIdentityResolver::ResolveClassById(Entry.ClassId);
			if (!IsValid(Class)) continue;
			for (const FRPGClassProgressionChoiceDefinition& Choice : Class->ProgressionChoices)
			{
				if (Choice.ChoiceId == Id && !Choice.DisplayName.IsEmpty()) return Choice.DisplayName;
			}
			const FRPGClassProgressionChoiceDefinition* Match = nullptr;
			for (const FRPGClassProgressionChoiceDefinition& Choice : Class->ProgressionChoices)
			{
				if (Choice.TalentNodeId != Id && !Choice.GrantedRequirementIds.Contains(Id)) continue;
				// Grouped variants require their own conceptual presentation,
				// not an arbitrary first variant.
				if (Match) { Match = nullptr; break; }
				Match = &Choice;
			}
			if (Match && !Match->DisplayName.IsEmpty()) return Match->DisplayName;
		}
		return FText::GetEmpty();
	}

	void SetText(UTextBlock* Widget, const FText& Value)
	{
		Widget->SetText(Value);
		Widget->SetVisibility(Value.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
}

FText FGridItemExaminationActionText::BuildCost(const FGridCombatActionDefinition& Action)
{
	return Action.ResourceCosts.ManaCost > 0
		? FText::FormatNamed(FUILocalizationText::Get(TEXT("Combat.Cost.ActionPointsMana")),
			TEXT("ActionPoints"), Action.ActionPointCost, TEXT("Mana"), Action.ResourceCosts.ManaCost)
		: FText::FormatNamed(FUILocalizationText::Get(TEXT("Combat.Cost.ActionPoints")),
			TEXT("ActionPoints"), Action.ActionPointCost);
}

FGridItemExaminationActionText FGridItemExaminationActionText::Build(const FGridCombatActionDefinition& Action)
{
	FGridItemExaminationActionText Out;
	Out.Cost = BuildCost(Action);
	TArray<FText> Usage, Effects, Conditions;
	AddLine(Usage, TEXT("Talent.Detail.Target"), FUILocalizationText::GetOptional(
		GridCombatActionText::TargetingPolicyTextId(Action.TargetingPolicy)));
	AddPositive(Usage, TEXT("Talent.Detail.ItemCost"), Action.ResourceCosts.SourceItemQuantityCost);
	AddPositive(Usage, TEXT("Inventory.Tooltip.Weapon.Stat.Range"), Action.RangeCells);
	AddPositive(Usage, TEXT("Talent.Detail.AreaRadiusCells"), Action.AreaRadiusCells);
	if (Action.CooldownRounds > 0)
	{
		AddLine(Usage, TEXT("Talent.Detail.CooldownRounds"), FText::FormatNamed(
			FUILocalizationText::Get(TEXT("Status.Duration.Rounds")), TEXT("Count"), Action.CooldownRounds));
	}
	if (Action.ResolutionCount > 1)
	{
		AddPositive(Usage, TEXT("Talent.Detail.ResolutionCount"), Action.ResolutionCount);
	}
	if (Action.bRequiresLineOfSight)
	{
		AddLine(Conditions, TEXT("Talent.Detail.LineOfSight"), FUILocalizationText::Get(TEXT("Talent.Value.Required")));
	}

	if (!Action.Requirements.IsEmpty())
	{
		if (const URPGTalentPresentationAsset* Catalog = URPGTalentPresentationAsset::ResolveCanonical())
		{
			for (const FName Requirement : Action.Requirements)
			{
				AddLine(Conditions, TEXT("Talent.Detail.Prerequisite"), RequirementName(Requirement, *Catalog));
			}
		}
	}
	for (const FName RequiredStatus : Action.TargetFilter.RequiredStatusEffectIds)
	{
		// A source-specific requirement needs a more precise label; retain
		// the authored description until that vocabulary is materialized.
		if (Action.TargetFilter.bRequiredStatusesFromSource) break;
		const UGridStatusEffectDefinitionAsset* Status =
			FGridStatusEffectPersistence::ResolveDefinitionByEffectId(RequiredStatus);
		if (IsValid(Status))
		{
			AddLine(Conditions, TEXT("Talent.Context.TargetStatus"), Status->DisplayName);
		}
	}
	if (Action.bAffectsAlliesInArea)
	{
		AddLine(Conditions, TEXT("Talent.Detail.Area"), FUILocalizationText::Get(TEXT("Talent.Value.AreaCanAffectAllies")));
	}

	if (Action.ResolutionProfile == EGridCombatActionResolutionProfile::Attack &&
		Action.OffensiveProfile.IsValid())
	{
		const FGridAttackDefinition& Attack = Action.OffensiveProfile.AttackDefinition;
		AddLine(Effects, TEXT("Combat.Tooltip.Label.Damage"), FText::Format(
			FText::FromString(TEXT("{0} – {1}")), FText::AsNumber(Attack.MinDamage), FText::AsNumber(Attack.MaxDamage)));
	}
	AddRestore(Effects, TEXT("Combat.Tooltip.Label.Health"), Action.EffectProfile.RestoreHealth,
		Action.EffectProfile.RestoreHealthMaximumPercent);
	AddRestore(Effects, TEXT("Talent.Detail.ManaCost"), Action.EffectProfile.RestoreMana,
		Action.EffectProfile.RestoreManaMaximumPercent);

	for (const FGridCombatArmorEffectProfile& Armor : Action.ArmorEffects)
	{
		// Only unconditional flat restoration is expressible without losing trigger or scaling semantics.
		if (Armor.Operation == EGridCombatArmorEffectOperation::Restore &&
			Armor.Magnitude == EGridCombatArmorEffectMagnitude::Flat &&
			Armor.Trigger == EGridCombatArmorEffectTrigger::AfterResolution &&
			Armor.AttributeModifierScale == 0 && Armor.SkillRankScale == 0)
		{
			AddRestore(Effects, Armor.Pool == EGridCombatArmorPool::Physical
				? TEXT("Inventory.Tooltip.Weapon.Stat.ArmorPhysical")
				: TEXT("Inventory.Tooltip.Weapon.Stat.ArmorMagical"), Armor.Amount, 0);
		}
	}
	for (const FGridCombatStatusApplicationProfile& Profile : Action.StatusApplications)
	{
		const UGridStatusEffectDefinitionAsset* Status =
			FGridStatusEffectPersistence::ResolveDefinitionByEffectId(Profile.StatusEffectId);
		if (!IsValid(Status)) continue;
		const TCHAR* Label = TEXT("Talent.Detail.Status");
		if (Profile.ArmorGate == EGridCombatStatusArmorGate::PhysicalArmorDepleted)
			Label = TEXT("Talent.Detail.Status.PhysicalArmorDepleted");
		else if (Profile.ArmorGate == EGridCombatStatusArmorGate::MagicalArmorDepleted)
			Label = TEXT("Talent.Detail.Status.MagicalArmorDepleted");
		else if (Profile.Trigger == EGridCombatStatusApplicationTrigger::AfterSuccessfulHit)
			Label = TEXT("Talent.Detail.Status.AfterSuccessfulHit");
		AddLine(Effects, Label, StatusApplicationText(Profile, *Status));
	}
	const FText Surface = FGridQuickItemSurfaceTooltipText::Build(Action);
	if (!Surface.IsEmpty()) Effects.Add(Surface);
	// Remaining removal, scaling and surface vocabulary is staged in UI.csv.
	// Do not read new keys until the native String Table is materialized.
	// The authored description remains visible for unsupported details.
	Out.Usage = JoinLines(Usage);
	Out.Effects = JoinLines(Effects);
	Out.Conditions = JoinLines(Conditions);
	return Out;
}

bool UGridItemExaminationActionWidget::PresentAction(const FGridCombatActionDefinition& Action)
{
	if (Action.ActionId.IsNone() || !Image_ActionIcon || !Text_ActionName ||
		!Text_ActionDescription || !Text_ActionCost || !Text_ActionUsage ||
		!Text_ActionEffects || !Text_ActionConditions)
	{
		return false;
	}
	const FGridItemExaminationActionText Data = FGridItemExaminationActionText::Build(Action);
	UTexture2D* Icon = Action.Icon.LoadSynchronous();
	Image_ActionIcon->SetBrushFromTexture(Icon, false);
	Image_ActionIcon->SetVisibility(Icon ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	SetText(Text_ActionName, Action.DisplayName);
	SetText(Text_ActionDescription, Action.Description);
	SetText(Text_ActionCost, Data.Cost);
	SetText(Text_ActionUsage, Data.Usage);
	SetText(Text_ActionEffects, Data.Effects);
	SetText(Text_ActionConditions, Data.Conditions);
	return true;
}
