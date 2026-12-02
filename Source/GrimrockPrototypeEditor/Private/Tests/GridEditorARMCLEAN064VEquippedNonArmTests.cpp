#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Tests/GridAutomationSaveIsolation.h"
#include "Tests/GridCanonicalLootRegistryTestUtils.h"
#include "ARMEMENT/GridItemArchitectureMigrationCommandlet.h"
#include "Engine/GameInstance.h"
#include "Internationalization/Internationalization.h"
#include "Runtime/Combat/GridAttackPresentationReadModel.h"
#include "Runtime/Items/GridItemCatalogues.h"
#include "Runtime/Items/GridItemDefinitionAsset.h"
#include "Runtime/Items/GridItemSubsystem.h"
#include "../ARMEMENT/GridEditorItemArchitectureSnapshot.h"
#include "UObject/StrongObjectPtr.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridClean064VEquippedNonArm,
    "Grimrock.RPG.ARM.CLEAN06_4.NativeEquippedNonArm",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridClean064VEquippedNonArm::RunTest(const FString&)
{
    TStrongObjectPtr<UGridItemSystemAsset> Root(LoadObject<UGridItemSystemAsset>(
        nullptr, TEXT("/Game/GrimrockPrototype/Core/DataAssets/Items/DA_ItemSystem.DA_ItemSystem")));
    if (!TestNotNull(TEXT("Native registry"), Root.Get()) ||
        !TestNotNull(TEXT("Single action catalogue"), Root->ActionCatalogue.Get()) ||
        !TestNotNull(TEXT("Single presentation catalogue"), Root->ActionPresentationCatalogue.Get()))
    {
        return false;
    }
    TArray<FString> Errors;
    if (!TestTrue(TEXT("Real registry validates"), Root->Validate(Errors)))
    {
        for (const FString& Error : Errors) { AddError(Error); }
        return false;
    }
    const int32 OriginalCount = Root->ItemDefinitions.Num();
    if (!TestTrue(TEXT("Native source: V baseline or exact X.61 extension"),
        OriginalCount == 32 || GridCanonicalLootRegistryTestUtils::HasExactRegistryShape(*Root.Get())))
    {
        return false;
    }
    const int32 ExpectedEquipped = OriginalCount == 32 ? 0 : 1;
    if (!TestEqual(TEXT("Exactly 3 QuickItems plus equipped detail"),
            Root->ActionCatalogue->DetailedActions.Num(), 3 + ExpectedEquipped + (OriginalCount == 48 ? 10 : 0)))
    {
        return false;
    }
    // Compare repeated native reads without modifying the production packages.
    if (OriginalCount == 48)
    {
        FString Manifest, Repeated, Error;
        if (!TestTrue(TEXT("Native authoring witness builds"), GridEditorItemArchitectureSnapshot::Build(*Root.Get(), Manifest, Error)))
        {
            AddError(Error);
            return false;
        }
        if (!TestTrue(TEXT("Native authoring witness is repeatable"), GridEditorItemArchitectureSnapshot::Build(*Root.Get(), Repeated, Error)) ||
            !TestTrue(TEXT("Repeated read-only witnesses match exactly"), Manifest.Equals(Repeated, ESearchCase::CaseSensitive)) ||
            !TestTrue(TEXT("Witness covers 466 physical level projections"), Manifest.Contains(TEXT("ResolvedCount=3:466"))))
            return false;
    }
    Errors.Reset();

    TStrongObjectPtr<UGameInstance> GameInstance(NewObject<UGameInstance>());
    TStrongObjectPtr<UGridItemSubsystem> Registry(
        NewObject<UGridItemSubsystem>(GameInstance.Get()));
    if (!TestTrue(TEXT("Canonical registry accepted"), Registry->RegisterItemSystem(Root.Get(), Errors)))
    {
        return false;
    }
    int32 Validated = 0;
    for (const FGridRuntimeAction& Record : Root->ActionCatalogue->DetailedActions)
    {
        const FGridCombatActionDefinition& Source = Record.Definition;
        if (Source.SourcePolicy != EGridCombatActionSourcePolicy::Equipment) { continue; }
        if (!TestTrue(TEXT("Source equipped action valid"), Source.IsValid()))
        {
            return false;
        }
        int32 Owners = 0;
        for (const UGridItemDefinitionAsset* Definition : Root->ItemDefinitions)
        {
            const UGridOtherEquipmentDefinitionAsset* Equipment =
                Cast<UGridOtherEquipmentDefinitionAsset>(Definition);
            if (!IsValid(Equipment)) { continue; }
            if (!Equipment->ActionBindings.ContainsByPredicate(
                [&Source](const FGridItemActionBinding& Link) {
                    return Link.ActionId == Source.ActionId;
                }))
            {
                continue;
            }
            ++Owners;
            if (!TestTrue(TEXT("Non-ARM equipped stack capacity valid"),
                Equipment->MaxStack >= 1))
            {
                return false;
            }
            EGridEquipmentSlot AttackHand = EGridEquipmentSlot::None;
            for (const EGridEquipmentSlot Hand : {
                EGridEquipmentSlot::MainHand, EGridEquipmentSlot::OffHand })
            {
                if (Equipment->EquipmentSlots.Contains(Hand))
                {
                    AttackHand = Hand;
                    break;
                }
            }
            if (!TestTrue(TEXT("Only a physical authored equipment hand may attack"),
                AttackHand != EGridEquipmentSlot::None))
            {
                return false;
            }
            FGridItemInstance Item;
            Item.RuntimeObjectId = FGuid::NewGuid();
            Item.ItemDefinitionId = Equipment->ItemId;
            Item.ItemLevel = 0;
            Item.Quantity = 1;
            Item.EquipmentSlot = AttackHand;
            FGridCombatActionDefinition Actual;
            if (!TestTrue(TEXT("Native N0 detailed equipped action resolves"),
                    Registry->ResolveDetailedNonArmEquippedAction(
                        Item, AttackHand, Source.ActionId, Actual)) ||
                !TestTrue(TEXT("No PA/target/effect/cooldown loss"),
                    FGridCombatActionDefinition::StaticStruct()->
                        CompareScriptStruct(&Source, &Actual, 0)))
            {
                return false;
            }
            Item.ItemLevel = 21;
            TestFalse(TEXT("N21 equipped action rejected"),
                Registry->ResolveDetailedNonArmEquippedAction(
                    Item, AttackHand, Source.ActionId, Actual));
            Item.ItemLevel = 0;
            const EGridEquipmentSlot WrongHand =
                AttackHand == EGridEquipmentSlot::MainHand
                    ? EGridEquipmentSlot::OffHand
                    : EGridEquipmentSlot::MainHand;
            TestFalse(TEXT("A virtual or wrong physical hand never borrows the action"),
                Registry->ResolveDetailedNonArmEquippedAction(
                    Item, WrongHand, Source.ActionId, Actual));
            TestFalse(TEXT("Unknown action never borrows an equipped binding"),
                Registry->ResolveDetailedNonArmEquippedAction(
                    Item, AttackHand, FName(TEXT("UnknownActionId")), Actual));
            FGridPlayerAttackPresentationProfile AuthoritativePresentation;
            if (!TestTrue(TEXT("Native detailed equipped presentation resolves"),
                    Registry->ResolveDetailedNonArmEquippedPresentation(
                        Equipment->ItemId, AttackHand, AuthoritativePresentation)))
            {
                return false;
            }
            const FGridItemActionBinding* Link =
                Equipment->ActionBindings.FindByPredicate(
                    [&Source](const FGridItemActionBinding& Binding) {
                        return Binding.ActionId == Source.ActionId;
                    });
            const FGridActionPresentation* SavedPresentation = Link ?
                Root->ActionPresentationCatalogue->Find(Link->PresentationId) : nullptr;
            FGridPlayerAttackPresentationProfile ExpectedPresentation;
            if (!TestNotNull(TEXT("Presentation is persisted in the global catalogue"),
                    SavedPresentation) ||
                !TestTrue(TEXT("The persisted presentation projects a complete attack profile"),
                    FGridAttackPresentationReadModel::ProjectProfile(*SavedPresentation, ExpectedPresentation)) ||
                !TestTrue(TEXT("No authored presentation VFX/audio/motion lost"),
                    FGridPlayerAttackPresentationProfile::StaticStruct()->
                        CompareScriptStruct(&AuthoritativePresentation, &ExpectedPresentation, 0)))
            {
                return false;
            }
            ++Validated;
        }
        if (!TestEqual(TEXT("Only one concrete owner for the equipped action"), Owners, 1))
        {
            return false;
        }
    }
    if (!TestEqual(TEXT("Native equipped action count"), Validated, ExpectedEquipped))
    {
        return false;
    }

    FString IsolationRoot;
    if (!GridAutomationSaveIsolation::ReadRoot(IsolationRoot))
    {
        return true;
    }
    IsolationRoot = GridAutomationSaveIsolation::FullDirectory(IsolationRoot);
    const FString ReportRoot = FPaths::GetPath(IsolationRoot);
    const FString AutomationRoot = FPaths::GetPath(ReportRoot);
    const FString RunsRoot = FPaths::GetPath(FPaths::GetPath(AutomationRoot));
    if (FPaths::GetCleanFilename(RunsRoot) != TEXT("Runs") ||
        FPaths::GetCleanFilename(AutomationRoot) != TEXT("Automation") ||
        FPaths::IsUnderDirectory(RunsRoot, FPaths::ConvertRelativePathToFull(FPaths::ProjectDir())))
    {
        return true;
    }
    if (!GridAutomationSaveIsolation::Require(*this) ||
        !TestEqual(TEXT("Native parity checks the 48-definition production registry"), OriginalCount, 48))
    {
        return false;
    }

    // Read only the archived report of the pre-migration revision, in the
    // same private validation directory as the current report.
    TArray<FString> CaptureRuns;
    IFileManager::Get().FindFiles(CaptureRuns, *(RunsRoot / TEXT("b1d852b8ff4d-*")), false, true);
    TArray<FString> WitnessFiles;
    for (const FString& CaptureRun : CaptureRuns)
    {
        IFileManager::Get().FindFilesRecursive(
            WitnessFiles, *(RunsRoot / CaptureRun / TEXT("Automation")), TEXT("Before.txt"), true, false);
    }
    if (!TestEqual(TEXT("An archived pre-migration native witness is available"), WitnessFiles.Num(), 1))
    {
        return false;
    }

    FInternationalization& Internationalization = FInternationalization::Get();
    FInternationalization::FCultureStateSnapshot PreviousCulture;
    Internationalization.BackupCultureState(PreviousCulture);
    bool bWitnessVerified = false;
    if (TestTrue(TEXT("Native parity uses the archived English culture"),
        Internationalization.SetCurrentCulture(TEXT("en"))))
    {
        TStrongObjectPtr<UGridItemArchitectureMigrationCommandlet> Migration(
            NewObject<UGridItemArchitectureMigrationCommandlet>());
        bWitnessVerified = TestEqual(TEXT("Migrated native reads match the archived reference"),
            Migration->Main(FString::Printf(TEXT("-Verify=\"%s\""), *WitnessFiles[0])), 0);
    }
    Internationalization.RestoreCultureState(PreviousCulture);
    return bWitnessVerified;
}
#endif
