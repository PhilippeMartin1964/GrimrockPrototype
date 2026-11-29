#pragma once

#include "Runtime/GridInventoryTypes.h"

namespace GridEquipmentTooltipStats
{
	// Shared list of equipment contributions. Preserve each consumer's
	// existing localization identity and numeric presentation.
	template<typename Visitor>
	void Visit(const FGridEquipmentStatBonus& A, const FGridDamageResistanceSet& AR,
		const FGridEquipmentStatBonus& B, const FGridDamageResistanceSet& BR, Visitor&& Add)
	{
		Add(TEXT("Strength"), NSLOCTEXT("GridInventoryTooltip", "StatStrength", "Force"),
			TEXT("Inventory.Tooltip.Global.Stat.Strength"), A.StrengthBonus, B.StrengthBonus, true);
		Add(TEXT("Dexterity"), NSLOCTEXT("GridInventoryTooltip", "StatDexterity", "Dextérité"),
			TEXT("Inventory.Tooltip.Global.Stat.Dexterity"), A.DexterityBonus, B.DexterityBonus, true);
		Add(TEXT("Constitution"), NSLOCTEXT("GridInventoryTooltip", "StatConstitution", "Constitution"),
			TEXT("Inventory.Tooltip.Global.Stat.Constitution"), A.ConstitutionBonus, B.ConstitutionBonus, true);
		Add(TEXT("Intelligence"), NSLOCTEXT("GridInventoryTooltip", "StatIntelligence", "Intelligence"),
			TEXT("Inventory.Tooltip.Global.Stat.Intelligence"), A.IntelligenceBonus, B.IntelligenceBonus, true);
		Add(TEXT("Wisdom"), NSLOCTEXT("GridInventoryTooltip", "StatWisdom", "Sagesse"),
			TEXT("Inventory.Tooltip.Global.Stat.Wisdom"), A.WisdomBonus, B.WisdomBonus, true);
		Add(TEXT("Charisma"), NSLOCTEXT("GridInventoryTooltip", "StatCharisma", "Charisme"),
			TEXT("Inventory.Tooltip.Global.Stat.Charisma"), A.CharismaBonus, B.CharismaBonus, true);
		Add(TEXT("MaxHealth"), NSLOCTEXT("GridInventoryTooltip", "StatHealth", "PV max"),
			TEXT("Inventory.Tooltip.Global.Stat.MaxHealth"), A.MaxHealthBonus, B.MaxHealthBonus, true);
		Add(TEXT("MaxMana"), NSLOCTEXT("GridInventoryTooltip", "StatMana", "Mana max"),
			TEXT("Inventory.Tooltip.Global.Stat.MaxMana"), A.MaxManaBonus, B.MaxManaBonus, true);
		Add(TEXT("CarryWeight"), NSLOCTEXT("GridInventoryTooltip", "StatCarry", "Charge max"),
			TEXT("Inventory.Tooltip.Global.Stat.CarryWeight"), A.CarryWeightBonus, B.CarryWeightBonus, false);
		Add(TEXT("Armor"), NSLOCTEXT("GridInventoryTooltip", "StatArmor", "Armure physique"),
			TEXT("Inventory.Tooltip.Global.Stat.CurrentPhysicalArmor"), A.ArmorBonus, B.ArmorBonus, true);
		Add(TEXT("PhysicalResistance"), NSLOCTEXT("GridInventoryTooltip", "ResPhysical", "Résistance physique"),
			TEXT("Inventory.Tooltip.Global.Stat.PhysicalResistance"), AR.PhysicalResistance, BR.PhysicalResistance, true);
		Add(TEXT("FireResistance"), NSLOCTEXT("GridInventoryTooltip", "ResFire", "Résistance feu"),
			TEXT("Inventory.Tooltip.Global.Stat.FireResistance"), AR.FireResistance, BR.FireResistance, true);
		Add(TEXT("IceResistance"), NSLOCTEXT("GridInventoryTooltip", "ResIce", "Résistance glace"),
			TEXT("Inventory.Tooltip.Global.Stat.IceResistance"), AR.IceResistance, BR.IceResistance, true);
		Add(TEXT("LightningResistance"), NSLOCTEXT("GridInventoryTooltip", "ResLightning", "Résistance foudre"),
			TEXT("Inventory.Tooltip.Global.Stat.LightningResistance"), AR.LightningResistance, BR.LightningResistance, true);
		Add(TEXT("PoisonResistance"), NSLOCTEXT("GridInventoryTooltip", "ResPoison", "Résistance poison"),
			TEXT("Inventory.Tooltip.Global.Stat.PoisonResistance"), AR.PoisonResistance, BR.PoisonResistance, true);
		Add(TEXT("HolyResistance"), NSLOCTEXT("GridInventoryTooltip", "ResHoly", "Résistance sacrée"),
			TEXT("Inventory.Tooltip.Global.Stat.HolyResistance"), AR.HolyResistance, BR.HolyResistance, true);
		Add(TEXT("NecroticResistance"), NSLOCTEXT("GridInventoryTooltip", "ResNecrotic", "Résistance nécrotique"),
			TEXT("Inventory.Tooltip.Global.Stat.NecroticResistance"), AR.NecroticResistance, BR.NecroticResistance, true);
		Add(TEXT("ArcaneResistance"), NSLOCTEXT("GridInventoryTooltip", "ResArcane", "Résistance arcanique"),
			TEXT("Inventory.Tooltip.Global.Stat.ArcaneResistance"), AR.ArcaneResistance, BR.ArcaneResistance, true);
	}
}
