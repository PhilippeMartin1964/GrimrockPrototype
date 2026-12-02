#include "UI/GridItemExaminationActionWidget.h"

#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "Engine/AssetManager.h"
#include "Runtime/Combat/GridCombatTargetingResolver.h"
#include "Runtime/Items/GridItemSubsystem.h"
#include "RPG/RPGAuthoringIdentityResolver.h"
#include "RPG/RPGClassAsset.h"
#include "RPG/RPGSkillAsset.h"
#include "RPG/RPGSkillRequirementProjectionService.h"
#include "UI/RPGTalentPresentationAsset.h"
#include "RPG/StatusEffects/GridStatusEffectPresentation.h"
#include "RPG/StatusEffects/GridStatusEffectDefinitionAsset.h"
#include "RPG/StatusEffects/GridStatusEffectPersistence.h"
#include "UI/UILocalizationText.h"
#include "GridCombatActionText.h"

namespace
{
	void AddLine(TArray<FText>& Lines, const TCHAR* Key, const FText& Value)
	{
		if (!Value.IsEmpty())
		{
			const FText Label = FUILocalizationText::Get(Key);
			// Several shared labels already contain a colon; add it only when absent.
			Lines.Add(Label.ToString().TrimEnd().EndsWith(TEXT(":"))
				? FText::Format(FText::FromString(TEXT("{0} {1}")), Label, Value)
				: FText::FormatNamed(FUILocalizationText::Get(TEXT("Inventory.Tooltip.Fallback.WeaponFact")),
					TEXT("Label"), Label, TEXT("Value"), Value));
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

	FText SkillName(FName Id)
	{
		const URPGSkillAsset* Skill = FRPGSkillRequirementProjectionService::ResolveDefinitionBySkillId(Id);
		return IsValid(Skill) ? Skill->DisplayName : FText::GetEmpty();
	}

	FText ScaledAmount(int32 Base, int32 Scale, const FText& Skill)
	{
		return Scale > 0 && !Skill.IsEmpty()
			? FText::FormatNamed(FUILocalizationText::Get(TEXT("Item.Examination.Action.ScalePerRank")),
				TEXT("Base"), Base, TEXT("Scale"), Scale, TEXT("Skill"), Skill)
			: FText::AsNumber(Base);
	}

	const TCHAR* SurfaceKey(EGridCombatSurfaceType Type)
	{
		switch (Type)
		{
			case EGridCombatSurfaceType::Fire: return TEXT("Item.Examination.Action.Surface.Fire");
			case EGridCombatSurfaceType::Ice: return TEXT("Item.Examination.Action.Surface.Ice");
			case EGridCombatSurfaceType::Oil: return TEXT("Item.Examination.Action.Surface.Oil");
			case EGridCombatSurfaceType::Poison: return TEXT("Item.Examination.Action.Surface.Poison");
			case EGridCombatSurfaceType::PoisonCloud: return TEXT("Item.Examination.Action.Surface.PoisonCloud");
			default: return nullptr;
		}
	}

	const TCHAR* DamageKey(EGridDamageType Type)
	{
		switch (Type)
		{
			case EGridDamageType::Physical: return TEXT("Inventory.Tooltip.Weapon.Damage.Physical");
			case EGridDamageType::Fire: return TEXT("Inventory.Tooltip.Weapon.Damage.Fire");
			case EGridDamageType::Ice: return TEXT("Inventory.Tooltip.Weapon.Damage.Ice");
			case EGridDamageType::Lightning: return TEXT("Inventory.Tooltip.Weapon.Damage.Lightning");
			case EGridDamageType::Poison: return TEXT("Inventory.Tooltip.Weapon.Damage.Poison");
			case EGridDamageType::Holy: return TEXT("Inventory.Tooltip.Weapon.Damage.Holy");
			case EGridDamageType::Necrotic: return TEXT("Inventory.Tooltip.Weapon.Damage.Necrotic");
			case EGridDamageType::Arcane: return TEXT("Inventory.Tooltip.Weapon.Damage.Arcane");
			default: return nullptr;
		}
	}

	void AddStatusApplication(TArray<FText>& Lines, const FGridCombatStatusApplicationProfile& Profile)
	{
		const UGridStatusEffectDefinitionAsset* Status =
			FGridStatusEffectPersistence::ResolveDefinitionByEffectId(Profile.StatusEffectId);
		if (!IsValid(Status)) return;
		const TCHAR* Label = TEXT("Talent.Detail.Status");
		if (Profile.ArmorGate == EGridCombatStatusArmorGate::PhysicalArmorDepleted)
			Label = TEXT("Talent.Detail.Status.PhysicalArmorDepleted");
		else if (Profile.ArmorGate == EGridCombatStatusArmorGate::MagicalArmorDepleted)
			Label = TEXT("Talent.Detail.Status.MagicalArmorDepleted");
		else if (Profile.Trigger == EGridCombatStatusApplicationTrigger::AfterSuccessfulHit)
			Label = TEXT("Talent.Detail.Status.AfterSuccessfulHit");
		AddLine(Lines, Label, StatusApplicationText(Profile, *Status));
	}

	void AddRemoval(TArray<FText>& Lines, const FGridCombatStatusRemovalProfile& Profile)
	{
		if (!Profile.IsValid()) return;
		if (Profile.EffectIds.IsEmpty() && Profile.AnyStatusTags.IsEmpty() &&
			Profile.AllowedDispositions.Num() == 1 &&
			Profile.AllowedDispositions[0] == EGridStatusEffectDisposition::Debuff)
		{
			Lines.Add(FText::FormatNamed(FUILocalizationText::Get(TEXT("Item.Examination.Action.RemoveDebuffs")),
				TEXT("Count"), Profile.MaximumRemovals));
			return;
		}

		// Tags are alternatives to explicit identities, not additional AND gates.
		// Resolve the current native status definitions, without a second tag catalogue.
		TArray<FName> Candidates = Profile.EffectIds;
		if (!Profile.AnyStatusTags.IsEmpty() || Candidates.IsEmpty())
		{
			UAssetManager& Manager = UAssetManager::Get();
			const FPrimaryAssetType Type(TEXT("GridStatusEffect"));
			TArray<FPrimaryAssetId> AssetIds;
			Manager.GetPrimaryAssetIdList(Type, AssetIds);
			if (AssetIds.IsEmpty())
			{
				// Same primary-asset discovery used by the canonical status resolver.
				Manager.ScanPathsForPrimaryAssets(Type, { TEXT("/Game") },
					UGridStatusEffectDefinitionAsset::StaticClass(), false, false, true);
				Manager.GetPrimaryAssetIdList(Type, AssetIds);
			}
			for (const FPrimaryAssetId& Id : AssetIds)
				Candidates.AddUnique(Id.PrimaryAssetName);
		}
		Candidates.Sort(FNameLexicalLess());
		TArray<FText> Names;
		for (const FName Id : Candidates)
		{
			const UGridStatusEffectDefinitionAsset* Status = FGridStatusEffectPersistence::ResolveDefinitionByEffectId(Id);
			// A reserved identity with no native definition (e.g. Status_Silence)
			// cannot be active today. Preserve the authored filter, not a fictional name.
			if (!IsValid(Status) || Status->DisplayName.IsEmpty()) continue;
			if (FGridCombatTargetingResolver::MatchesStatusRemovalFilter(Id, *Status, Profile))
				Names.Add(Status->DisplayName);
		}
		if (!Names.IsEmpty())
		{
			Lines.Add(FText::FormatNamed(FUILocalizationText::Get(TEXT("Item.Examination.Action.RemoveStatus")),
				TEXT("Count"), Profile.MaximumRemovals,
				TEXT("Names"), FText::Join(FText::FromString(TEXT(", ")), Names)));
		}
	}

	void SetText(UTextBlock* Widget, const FText& Value)
	{
		Widget->SetText(Value);
		Widget->SetVisibility(Value.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
}

FText FGridItemExaminationActionText::BuildName(const FGridCombatActionDefinition& Action,
	const FGridResolvedItem& Item)
{
	if (!Action.DisplayName.IsEmpty() &&
		!Action.DisplayName.ToString().TrimStartAndEnd().Equals(Item.DisplayName.ToString().TrimStartAndEnd()))
	{
		return Action.DisplayName;
	}
	// Compact projections intentionally carry the source item's name. Examiner
	// alone presents a functional title, without changing the shared action.
	switch (Action.ActionType)
	{
		case EGridCombatActionType::MeleeAttack:
			return FUILocalizationText::Get(TEXT("Item.Examination.Action.Name.Melee"));
		case EGridCombatActionType::RangedAttack:
			return FUILocalizationText::Get(TEXT("Item.Examination.Action.Name.Ranged"));
		default:
			break;
	}
	if (Action.SourcePolicy == EGridCombatActionSourcePolicy::QuickItem &&
		Action.ResolutionProfile == EGridCombatActionResolutionProfile::Effect)
	{
		return FUILocalizationText::Get(TEXT("Item.Examination.Action.Name.Use"));
	}
	return FUILocalizationText::Get(TEXT("Item.Examination.Action.Name.Generic"));
}

FText FGridItemExaminationActionText::BuildDescription(const FGridCombatActionDefinition& Action,
	const FGridResolvedItem& Item)
{
	return Action.Description.ToString().TrimStartAndEnd().Equals(Item.Description.ToString().TrimStartAndEnd())
		? FText::GetEmpty() : Action.Description;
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
	Out.Cost = FText::FormatNamed(FUILocalizationText::Get(TEXT("Combat.Hotbar.Tooltip.Cost")),
		TEXT("Cost"), BuildCost(Action));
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
		const URPGTalentPresentationAsset* Catalog = URPGTalentPresentationAsset::ResolveCanonical();
		bool bUnresolved = false;
		for (const FName Requirement : Action.Requirements)
		{
			const FText Name = Catalog ? RequirementName(Requirement, *Catalog) : FText::GetEmpty();
			if (Name.IsEmpty()) bUnresolved = true;
			else AddLine(Conditions, TEXT("Talent.Detail.Prerequisite"), Name);
		}
		if (bUnresolved)
			Conditions.Add(FUILocalizationText::Get(TEXT("Item.Examination.Action.RequirementUnknown")));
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
	const bool bQuickItem = Action.SourcePolicy == EGridCombatActionSourcePolicy::QuickItem;
	const FText Skill = bQuickItem && Action.QuickItemScaling.HasAnyScaling()
		? SkillName(Action.QuickItemScaling.ScalingSkillId) : FText::GetEmpty();
	if (!Skill.IsEmpty() && Action.QuickItemScaling.DirectDamageSkillRankScale > 0)
	{
		Effects.Add(FText::FormatNamed(FUILocalizationText::Get(TEXT("Item.Examination.Action.DamagePerRank")),
			TEXT("Scale"), Action.QuickItemScaling.DirectDamageSkillRankScale, TEXT("Skill"), Skill));
	}
	const auto AddRecovery = [&](const TCHAR* Key, int32 Base, int32 Percent, int32 Scale)
	{
		if (!Skill.IsEmpty() && Scale > 0)
		{
			AddLine(Effects, Key, ScaledAmount(Base, Scale, Skill));
			AddRestore(Effects, Key, 0, Percent);
		}
		else
		{
			AddRestore(Effects, Key, Base, Percent);
		}
	};
	AddRecovery(TEXT("Combat.Tooltip.Label.Health"), Action.EffectProfile.RestoreHealth,
		Action.EffectProfile.RestoreHealthMaximumPercent, Action.QuickItemScaling.RestoreHealthSkillRankScale);
	AddRecovery(TEXT("Talent.Detail.ManaCost"), Action.EffectProfile.RestoreMana,
		Action.EffectProfile.RestoreManaMaximumPercent, Action.QuickItemScaling.RestoreManaSkillRankScale);

	for (const FGridCombatArmorEffectProfile& Armor : Action.ArmorEffects)
	{
		if (Armor.Magnitude != EGridCombatArmorEffectMagnitude::Flat ||
			Armor.Trigger != EGridCombatArmorEffectTrigger::AfterResolution || Armor.AttributeModifierScale != 0) continue;
		const FText ArmorSkill = Armor.SkillRankScale > 0 ? SkillName(Armor.ScalingSkillId) : FText::GetEmpty();
		if (Armor.SkillRankScale > 0 && ArmorSkill.IsEmpty()) continue;
		const TCHAR* Key = Armor.Pool == EGridCombatArmorPool::Physical
			? TEXT("Inventory.Tooltip.Weapon.Stat.ArmorPhysical")
			: TEXT("Inventory.Tooltip.Weapon.Stat.ArmorMagical");
		const FText Amount = ScaledAmount(Armor.Amount, Armor.SkillRankScale, ArmorSkill);
		if (Armor.Operation == EGridCombatArmorEffectOperation::Restore)
			AddLine(Effects, Key, FText::Format(FText::FromString(TEXT("+{0}")), Amount));
		else if (Armor.Operation == EGridCombatArmorEffectOperation::Damage)
			Effects.Add(FText::FormatNamed(FUILocalizationText::Get(TEXT("Item.Examination.Action.ArmorDamage")),
				TEXT("Armor"), FUILocalizationText::Get(Key), TEXT("Amount"), Amount));
	}
	for (const FGridCombatStatusApplicationProfile& Profile : Action.StatusApplications)
		AddStatusApplication(Effects, Profile);
	for (const FGridCombatStatusRemovalProfile& Profile : Action.StatusRemovals)
		AddRemoval(Effects, Profile);
	for (const FGridCombatSurfaceEffectProfile& Surface : Action.SurfaceEffects)
	{
		const TCHAR* Key = SurfaceKey(Surface.SurfaceType);
		if (!Key) continue;
		Effects.Add(FText::FormatNamed(FUILocalizationText::Get(TEXT("Item.Examination.Action.Surface")),
			TEXT("Surface"), FUILocalizationText::Get(Key)));
		AddLine(Effects, TEXT("Talent.Detail.StatusDuration"),
			FGridStatusEffectPresentationBuilder::FormatDuration(EGridStatusEffectDurationUnit::Rounds, Surface.DurationRounds));
		if (Surface.PeriodicDamagePerRound > 0)
		{
			if (const TCHAR* Type = DamageKey(Surface.PeriodicDamageType))
				Effects.Add(FText::FormatNamed(FUILocalizationText::Get(TEXT("Item.Examination.Action.SurfacePeriodicDamage")),
					TEXT("Amount"), Surface.PeriodicDamagePerRound, TEXT("DamageType"), FUILocalizationText::Get(Type)));
		}
		if (Surface.TraversalCostModifier > 0)
			Effects.Add(FText::FormatNamed(FUILocalizationText::Get(TEXT("Item.Examination.Action.SurfaceTraversal")),
				TEXT("Amount"), Surface.TraversalCostModifier));
		for (const FGridCombatStatusApplicationProfile& Profile : Surface.PeriodicStatusApplications)
			AddStatusApplication(Effects, Profile);
	}
	if (Action.SurfaceInteraction == EGridCombatSurfaceInteraction::AnyCanonical)
		Effects.Add(FUILocalizationText::Get(TEXT("Item.Examination.Action.SurfaceInteraction")));
	// Profiles without an exact localized representation retain their authored
	// description. Never imply a conditional effect is guaranteed.
	Out.Usage = JoinLines(Usage);
	Out.Effects = JoinLines(Effects);
	Out.Conditions = JoinLines(Conditions);
	return Out;
}

bool UGridItemExaminationActionWidget::PresentAction(const FGridCombatActionDefinition& Action, const FGridResolvedItem& Item)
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
	SetText(Text_ActionName, FGridItemExaminationActionText::BuildName(Action, Item));
	SetText(Text_ActionDescription, FGridItemExaminationActionText::BuildDescription(Action, Item));
	SetText(Text_ActionCost, Data.Cost);
	SetText(Text_ActionUsage, Data.Usage);
	SetText(Text_ActionEffects, Data.Effects);
	SetText(Text_ActionConditions, Data.Conditions);
	return true;
}
