#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "GridArmamentLevel05Conversion.h"
#include "GridArmamentLevel05NativePlan.h"
#include "Engine/GameInstance.h"
#include "Runtime/Items/GridItemSubsystem.h"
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

    TArray<TStrongObjectPtr<UObject>> KeepAlive;
    FString Error;
    if (!GridArmamentLevel05NativePlan::Visit(*Root, CheckItem, CheckThreshold, KeepAlive, Error))
    {
        AddError(Error);
        return false;
    }
    TestTrue(TEXT("Armament references inspected"), Armaments > 0);
    AddInfo(FString::Printf(TEXT("[LEVEL05] NativePlacementPreflight Fields=%d Armaments=%d Changes=%d Packages=%d"),
        Checked, Armaments, Changed, ChangedPackages.Num()));
    return !HasAnyErrors();
}
#endif
