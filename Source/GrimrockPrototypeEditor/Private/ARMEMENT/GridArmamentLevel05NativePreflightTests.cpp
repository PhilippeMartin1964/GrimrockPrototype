#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "GridArmamentLevel05Conversion.h"
#include "AssetRegistry/AssetData.h"
#include "AssetRegistry/ARFilter.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "Core/GridLevelAsset.h"
#include "Core/GridObjectPaletteAsset.h"
#include "Core/GridWorldObjectDefinitionAsset.h"
#include "Engine/GameInstance.h"
#include "Modules/ModuleManager.h"
#include "RPG/RPGClassAsset.h"
#include "Runtime/Items/GridItemSubsystem.h"
#include "Runtime/Monsters/GridMonsterDefinitionAsset.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridArmamentLevel05SourceLevelMapping,
    "Grimrock.RPG.ARMEMENT.LEVEL05.SourceLevelMapping",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridArmamentLevel05SourceLevelMapping::RunTest(const FString&)
{
    using namespace GridArmamentLevel05Conversion;
    constexpr int32 Expected[] = {1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5};
    for (int32 Old = 1; Old <= 20; ++Old)
    {
        int32 Target = -1;
        TestTrue(TEXT("Historical armament level accepted"), TryMapSourceLevel(true, Old, Target));
        TestEqual(TEXT("Historical level maps to its band"), Target, Expected[Old - 1]);
    }
    int32 Target = -1;
    TestTrue(TEXT("Non-armament N0 accepted"), TryMapSourceLevel(false, 0, Target));
    TestEqual(TEXT("Non-armament N0 unchanged"), Target, 0);
    for (int32 Old : {-1, 0, 21, MAX_int32})
    {
        Target = -1;
        TestFalse(TEXT("Invalid armament level refused"), TryMapSourceLevel(true, Old, Target));
        TestEqual(TEXT("Failed conversion does not write output"), Target, -1);
    }
    for (int32 Old : {-1, 1, 5, 20, 21})
    {
        Target = -1;
        TestFalse(TEXT("Levelled non-armament refused"), TryMapSourceLevel(false, Old, Target));
        TestEqual(TEXT("Failed conversion does not write output"), Target, -1);
    }
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridArmamentLevel05NativePlacementPreflight,
    "Grimrock.RPG.ARMEMENT.LEVEL05.NativePlacementPreflight",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridArmamentLevel05NativePlacementPreflight::RunTest(const FString&)
{
    using namespace GridArmamentLevel05Conversion;
    static_assert(GridItemLevel::MaxArmament == 20, "Preflight reads historical format; retire at cutover.");
    UGridItemSystemAsset* Root = GetDefault<UGridItemSubsystem>()->LoadConfiguredItemSystemForPreview();
    TStrongObjectPtr<UGameInstance> GI(NewObject<UGameInstance>(GetTransientPackage()));
    TStrongObjectPtr<UGridItemSubsystem> Registry(NewObject<UGridItemSubsystem>(GI.Get()));
    TArray<FString> Errors;
    if (!TestNotNull(TEXT("Native item root"), Root) ||
        !TestNotNull(TEXT("Native visual catalogue"), Root->WeaponVisualCatalogue.Get()) ||
        !TestTrue(TEXT("Historical item registry"), Registry->RegisterItemSystem(Root, Errors)))
    {
        return false;
    }

    int32 Checked = 0, Changed = 0, Armaments = 0;
    TSet<FName> ChangedPackages;
    // Resolve source identities with the still-active authority, then project
    // a target level. Do not mark dirty, write fields or save any packages.
    const auto CheckItem = [&](const UObject& Owner, const FString& Field, FName Id, int32 Old)
    {
        FGridResolvedItem Item;
        int32 New = -1;
        const FString Label = FString::Printf(TEXT("%s %s %s N%d"), *Owner.GetPathName(), *Field, *Id.ToString(), Old);
        if (!TestTrue(*(Label + TEXT(" source resolves")), Registry->ResolveItem(Id, Old, Item) &&
                Item.IsValid() && Item.ItemId == Id && Item.ItemLevel == Old) ||
            !TestTrue(*(Label + TEXT(" maps")), TryMapSourceLevel(Item.bIsArmament, Old, New)))
        {
            return;
        }
        ++Checked;
        Armaments += Item.bIsArmament ? 1 : 0;
        if (Old != New)
        {
            ++Changed;
            ChangedPackages.Add(Owner.GetOutermost()->GetFName());
            AddInfo(FString::Printf(TEXT("[LEVEL05] %s -> N%d"), *Label, New));
        }
    };
    const auto CheckThreshold = [&](const UObject& Owner, const FString& Field, int32 Old, bool bAllowZero)
    {
        int32 New = -1;
        const FString Label = Owner.GetPathName() + TEXT(" ") + Field;
        if (!TestTrue(*(Label + TEXT(" threshold maps")),
                TryMapSourceLevel(!(bAllowZero && Old == 0), Old, New)))
        {
            return;
        }
        ++Checked;
        if (Old != New)
        {
            ++Changed;
            ChangedPackages.Add(Owner.GetOutermost()->GetFName());
            AddInfo(FString::Printf(TEXT("[LEVEL05] %s N%d -> N%d"), *Label, Old, New));
        }
    };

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
        const UObject* Object = Data.GetAsset();
        if (!TestNotNull(*Data.GetSoftObjectPath().ToString(), Object))
        {
            continue;
        }
        const bool bDirtyBefore = Object->GetOutermost()->IsDirty();
        if (const auto* Level = Cast<UGridLevelAsset>(Object))
        {
            ++Levels;
            for (const auto& Item : Level->LooseItemInstances)
                CheckItem(*Level, TEXT("Loose/") + Item.InstanceId.ToString(), Item.ItemId, Item.ItemLevel);
            for (const auto& Item : Level->ItemSpawns)
                CheckItem(*Level, TEXT("Spawn/") + Item.SpawnId.ToString(), Item.ItemId, Item.ItemLevel);
            for (const auto& Placement : Level->WorldObjectInstances)
            {
                const auto& Content = Placement.InstanceConfig.ReceptacleInitialContent;
                for (int32 I = 0; I < Content.Num(); ++I)
                    CheckItem(*Level, FString::Printf(TEXT("Receptacle/%s/%d"), *Placement.InstanceId.ToString(), I),
                        Content[I].ItemId, Content[I].ItemLevel);
            }
        }
        else if (const auto* Palette = Cast<UGridObjectPaletteAsset>(Object))
        {
            ++Palettes;
            for (const auto& Entry : Palette->Entries)
            {
                if (!Entry.ItemId.IsNone())
                    CheckItem(*Palette, TEXT("Palette/") + Entry.EntryId.ToString(), Entry.ItemId, Entry.DefaultItemLevel);
                else
                    TestEqual(TEXT("Non-collectible palette default is zero"), Entry.DefaultItemLevel, 0);
            }
        }
        else if (const auto* Definition = Cast<UGridWorldObjectDefinitionAsset>(Object))
        {
            ++Definitions;
            const auto& Content = Definition->DefaultBehavior.Receptacle.InitialContent;
            for (int32 I = 0; I < Content.Num(); ++I)
                CheckItem(*Definition, FString::Printf(TEXT("DefaultReceptacle/%d"), I), Content[I].ItemId, Content[I].ItemLevel);
        }
        else if (const auto* Monster = Cast<UGridMonsterDefinitionAsset>(Object))
        {
            ++Monsters;
            for (int32 I = 0; I < Monster->LootTable.Num(); ++I)
            {
                const auto& Loot = Monster->LootTable[I];
                CheckItem(*Monster, FString::Printf(TEXT("Loot/%d"), I), Loot.ItemDefinitionId, Loot.ItemLevel);
            }
        }
        else if (const auto* Class = Cast<URPGClassAsset>(Object))
        {
            ++Classes;
            for (const auto& Kit : Class->StartingEquipmentKits)
            {
                for (int32 I = 0; I < Kit.Items.Num(); ++I)
                    CheckItem(*Class, FString::Printf(TEXT("Kit/%s/%d"), *Kit.KitId.ToString(), I),
                        Kit.Items[I].ItemId, Kit.Items[I].ItemLevel);
            }
        }
        else
        {
            AddError(TEXT("Unexpected asset class: ") + Object->GetPathName());
        }
        TestEqual(TEXT("Package dirty state unchanged"), Object->GetOutermost()->IsDirty(), bDirtyBefore);
    }
    const bool bVisualDirtyBefore = Root->WeaponVisualCatalogue->GetOutermost()->IsDirty();
    for (const FGridWeaponVisual& Visual : Root->WeaponVisualCatalogue->VisualProfiles)
    {
        CheckThreshold(*Root->WeaponVisualCatalogue, Visual.VisualId.ToString() + TEXT("/Ornament"), Visual.OrnamentMinimumItemLevel, true);
        CheckThreshold(*Root->WeaponVisualCatalogue, Visual.VisualId.ToString() + TEXT("/Effects"), Visual.VisualEffectsMinimumItemLevel, false);
    }
    TestEqual(TEXT("Visual catalogue dirty state unchanged"), Root->WeaponVisualCatalogue->GetOutermost()->IsDirty(), bVisualDirtyBefore);
    TestTrue(TEXT("Native level assets inspected"), Levels > 0);
    TestTrue(TEXT("Native palettes inspected"), Palettes > 0);
    TestTrue(TEXT("World definitions inspected"), Definitions > 0);
    TestTrue(TEXT("Monster assets inspected"), Monsters > 0);
    TestTrue(TEXT("Six playable classes included"), Classes >= 6);
    TestTrue(TEXT("Armament references inspected"), Armaments > 0);
    AddInfo(FString::Printf(TEXT("[LEVEL05] NativePlacementPreflight Levels=%d Palettes=%d Definitions=%d Monsters=%d Classes=%d Fields=%d Armaments=%d Changes=%d Packages=%d"),
        Levels, Palettes, Definitions, Monsters, Classes, Checked, Armaments, Changed, ChangedPackages.Num()));
    return !HasAnyErrors();
}
#endif
