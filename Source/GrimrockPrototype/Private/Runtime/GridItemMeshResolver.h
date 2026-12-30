#pragma once

#include "Runtime/Items/GridItemSubsystem.h"

/** Soft references for an actual canonical item instance, not a synthetic N1. */
struct FGridItemMeshView
{
	bool bRegisteredIdentity = false;
	bool bResolved = false;
	FName VisualId = NAME_None;
	TSoftObjectPtr<UStaticMesh> WorldMesh;
	FTransform WorldTransform = FTransform::Identity;
	TSoftObjectPtr<UStaticMesh> EquippedMesh;
	FGridWeaponFinish WeaponFinish;
	FGridItemVisualEffectsConfig VisualEffects;
};

/** Never consults legacy copies; noncanonical callers keep their original path. */
struct FGridItemMeshResolver
{
	static FGridItemMeshView Resolve(const UGridItemSubsystem* Registry,
		const FGridItemInstance& Instance)
	{
		FGridItemMeshView Result;
		if (!Instance.IsValid() || !Registry ||
			!Registry->ContainsItem(Instance.ItemDefinitionId))
		{
			return Result;
		}
		Result.bRegisteredIdentity = true;
		FGridResolvedItem Item;
		if (!Registry->ResolveItem(Instance.ItemDefinitionId, Instance.ItemLevel, Item))
		{
			return Result;
		}
		Result.bResolved = true;
		Result.VisualId = Item.VisualId;
		Result.WorldMesh = Item.WorldMesh;
		Result.WorldTransform = Item.WorldVisualTransform;
		// UGridItemSubsystem already authoritatively maps absent EquippedMesh
		// onto WorldMesh. Never copy an old DA_Weapon's mesh here.
		Result.EquippedMesh = Item.EquippedMesh;
		Result.WeaponFinish = Item.WeaponFinish;
		Result.VisualEffects = Item.VisualEffects;
		return Result;
	}
};
