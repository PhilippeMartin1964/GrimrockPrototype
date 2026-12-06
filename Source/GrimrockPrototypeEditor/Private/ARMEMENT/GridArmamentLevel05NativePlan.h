#pragma once

#include "AssetRegistry/AssetData.h"
#include "AssetRegistry/ARFilter.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "Core/GridLevelAsset.h"
#include "Core/GridObjectPaletteAsset.h"
#include "Core/GridWorldObjectDefinitionAsset.h"
#include "Modules/ModuleManager.h"
#include "RPG/RPGClassAsset.h"
#include "Runtime/Items/GridItemCatalogues.h"
#include "Runtime/Monsters/GridMonsterDefinitionAsset.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"

// Shared traversal for the read-only automation and staging commandlet.
// Visitors may collect pointers but must not modify arrays or dirty packages
// during traversal. KeepAlive owns the assets until the plan is consumed.
namespace GridArmamentLevel05NativePlan
{
template<typename TItemVisitor, typename TThresholdVisitor>
bool Visit(UGridItemSystemAsset& Root, TItemVisitor CheckItem, TThresholdVisitor CheckThreshold,
    TArray<TStrongObjectPtr<UObject>>& KeepAlive, FString& Error)
{
    if (!Root.WeaponVisualCatalogue)
    {
        Error = TEXT("Missing source visual catalogue");
        return false;
    }
    IAssetRegistry& Assets = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();
    Assets.SearchAllAssets(true);
    FARFilter Filter;
    Filter.PackagePaths.Add(FName(TEXT("/Game")));
    Filter.bRecursivePaths = true;
    Filter.bRecursiveClasses = true;
    Filter.ClassPaths.Add(UGridLevelAsset::StaticClass()->GetClassPathName());
    Filter.ClassPaths.Add(UGridObjectPaletteAsset::StaticClass()->GetClassPathName());
    Filter.ClassPaths.Add(UGridWorldObjectDefinitionAsset::StaticClass()->GetClassPathName());
    Filter.ClassPaths.Add(UGridMonsterDefinitionAsset::StaticClass()->GetClassPathName());
    Filter.ClassPaths.Add(URPGClassAsset::StaticClass()->GetClassPathName());
    TArray<FAssetData> Found;
    Assets.GetAssets(Filter, Found);
    Found.Sort([](const FAssetData& A, const FAssetData& B)
    {
        return A.GetSoftObjectPath().ToString() < B.GetSoftObjectPath().ToString();
    });

    int32 Levels = 0, Palettes = 0, Definitions = 0, Monsters = 0, Classes = 0;
    for (const FAssetData& Data : Found)
    {
        UObject* Object = Data.GetAsset();
        if (!IsValid(Object))
        {
            Error = TEXT("Failed to load ") + Data.GetSoftObjectPath().ToString();
            return false;
        }
        KeepAlive.Emplace(Object);
        const bool bDirtyBefore = Object->GetOutermost()->IsDirty();
        if (auto* Level = Cast<UGridLevelAsset>(Object))
        {
            ++Levels;
            for (auto& Item : Level->LooseItemInstances)
                CheckItem(*Level, TEXT("Loose/") + Item.InstanceId.ToString(), Item.ItemId, Item.ItemLevel);
            for (auto& Item : Level->ItemSpawns)
                CheckItem(*Level, TEXT("Spawn/") + Item.SpawnId.ToString(), Item.ItemId, Item.ItemLevel);
            for (auto& Placement : Level->WorldObjectInstances)
            {
                auto& Content = Placement.InstanceConfig.ReceptacleInitialContent;
                for (int32 I = 0; I < Content.Num(); ++I)
                    CheckItem(*Level, FString::Printf(TEXT("Receptacle/%s/%d"), *Placement.InstanceId.ToString(), I),
                        Content[I].ItemId, Content[I].ItemLevel);
            }
        }
        else if (auto* Palette = Cast<UGridObjectPaletteAsset>(Object))
        {
            ++Palettes;
            for (auto& Entry : Palette->Entries)
            {
                if (!Entry.ItemId.IsNone())
                    CheckItem(*Palette, TEXT("Palette/") + Entry.EntryId.ToString(), Entry.ItemId, Entry.DefaultItemLevel);
                else if (Entry.DefaultItemLevel != 0)
                {
                    Error = TEXT("Non-collectible palette has an item level: ") + Palette->GetPathName();
                    return false;
                }
            }
        }
        else if (auto* Definition = Cast<UGridWorldObjectDefinitionAsset>(Object))
        {
            ++Definitions;
            auto& Content = Definition->DefaultBehavior.Receptacle.InitialContent;
            for (int32 I = 0; I < Content.Num(); ++I)
                CheckItem(*Definition, FString::Printf(TEXT("DefaultReceptacle/%d"), I), Content[I].ItemId, Content[I].ItemLevel);
        }
        else if (auto* Monster = Cast<UGridMonsterDefinitionAsset>(Object))
        {
            ++Monsters;
            for (int32 I = 0; I < Monster->LootTable.Num(); ++I)
            {
                auto& Loot = Monster->LootTable[I];
                CheckItem(*Monster, FString::Printf(TEXT("Loot/%d"), I), Loot.ItemDefinitionId, Loot.ItemLevel);
            }
        }
        else if (auto* Class = Cast<URPGClassAsset>(Object))
        {
            ++Classes;
            for (auto& Kit : Class->StartingEquipmentKits)
            {
                for (int32 I = 0; I < Kit.Items.Num(); ++I)
                    CheckItem(*Class, FString::Printf(TEXT("Kit/%s/%d"), *Kit.KitId.ToString(), I),
                        Kit.Items[I].ItemId, Kit.Items[I].ItemLevel);
            }
        }
        else
        {
            Error = TEXT("Unexpected asset class: ") + Object->GetPathName();
            return false;
        }
        if (Object->GetOutermost()->IsDirty() != bDirtyBefore)
        {
            Error = TEXT("Native traversal changed dirty state: ") + Object->GetPathName();
            return false;
        }
    }
    const bool bVisualDirtyBefore = Root.WeaponVisualCatalogue->GetOutermost()->IsDirty();
    for (FGridWeaponVisual& Visual : Root.WeaponVisualCatalogue->VisualProfiles)
    {
        CheckThreshold(*Root.WeaponVisualCatalogue, Visual.VisualId.ToString() + TEXT("/Ornament"), Visual.OrnamentMinimumItemLevel, true);
        CheckThreshold(*Root.WeaponVisualCatalogue, Visual.VisualId.ToString() + TEXT("/Effects"), Visual.VisualEffectsMinimumItemLevel, false);
    }
    if (Root.WeaponVisualCatalogue->GetOutermost()->IsDirty() != bVisualDirtyBefore)
    {
        Error = TEXT("Visual catalogue dirty state changed");
        return false;
    }
    if (Levels == 0 || Palettes == 0 || Definitions == 0 || Monsters == 0 || Classes < 6)
    {
        Error = TEXT("Native asset coverage incomplete");
        return false;
    }
    return true;
}
}
