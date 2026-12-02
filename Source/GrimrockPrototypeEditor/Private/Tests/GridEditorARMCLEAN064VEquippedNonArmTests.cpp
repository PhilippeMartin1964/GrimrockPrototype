#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Tests/GridCanonicalLootRegistryTestUtils.h"
#include "Engine/GameInstance.h"
#include "Runtime/Items/GridItemCatalogues.h"
#include "Runtime/Items/GridItemDefinitionAsset.h"
#include "Runtime/Items/GridItemSubsystem.h"
#include "Runtime/Combat/GridAttackPresentationReadModel.h"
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
            Root->ActionCatalogue->DetailedActions.Num(), 3 + ExpectedEquipped + (OriginalCount == 48 ? 10 : 0)) ||
        !TestEqual(TEXT("Original full presentation is authored only after V"),
            Root->ActionPresentationCatalogue->DetailedPresentations.Num(), ExpectedEquipped))
    {
        return false;
    }
    // Read-only proof on a transient catalogue: preserve every reflected field
    // of the actual detailed profiles, including all ordered soft references.
    TStrongObjectPtr<UGridActionPresentationCatalogueAsset> Candidate(
        NewObject<UGridActionPresentationCatalogueAsset>());
    Candidate->Presentations = Root->ActionPresentationCatalogue->Presentations;
    Candidate->EquipmentDefensePresentations = Root->ActionPresentationCatalogue->EquipmentDefensePresentations;
    for (const FGridRuntimePresentation& Record : Root->ActionPresentationCatalogue->DetailedPresentations)
    {
        const FGridPlayerAttackPresentationProfile& P = Record.Profile;
        FGridActionPresentation Converted;
        Converted.PresentationId = Record.PresentationId;
        Converted.MotionStyle = P.MotionStyle;
        Converted.bAnimateHeldItem = P.bAnimateHeldItem;
        Converted.MotionDurationSeconds = P.MotionDurationSeconds;
        Converted.ImpactDelaySeconds = P.ImpactDelaySeconds;
        Converted.RecoveryDelaySeconds = P.RecoveryDelaySeconds;
        Converted.PeakLocationOffset = P.PeakLocationOffset;
        Converted.PeakRotationOffset = P.PeakRotationOffset;
        Converted.FeedbackDurationSeconds = P.FeedbackDurationSeconds;
        Converted.CriticalAudioSurface = P.CriticalAudioSurface;
        const auto CopyAudio = [](const FGridPlayerAttackAudioDefinition& From, FGridAudioVariants& To)
        {
            To.Sounds = From.Sounds;
            To.VolumeMultiplier = From.VolumeMultiplier;
            To.PitchMin = From.PitchMin;
            To.PitchMax = From.PitchMax;
        };
        const auto CopyVFX = [](const FGridPlayerAttackVFXDefinition& From, FGridVFXVariants& To)
        {
            To.Systems = From.Systems;
            To.bAttachToHeldItem = From.bAttachToHeldItem;
            To.SocketName = From.SocketName;
            To.LocationOffset = From.LocationOffset;
            To.RotationOffset = From.RotationOffset;
            To.Scale = From.Scale;
        };
        CopyAudio(P.AttackAudio, Converted.AttackAudio);
        CopyAudio(P.ImpactHitAudio, Converted.ImpactHitAudio);
        CopyAudio(P.ImpactMissAudio, Converted.ImpactMissAudio);
        CopyAudio(P.ImpactFleshAudio, Converted.ImpactFleshAudio);
        CopyAudio(P.ImpactMetalAudio, Converted.ImpactMetalAudio);
        CopyAudio(P.ImpactWoodAudio, Converted.ImpactWoodAudio);
        CopyAudio(P.CriticalAudio, Converted.CriticalAudio);
        CopyVFX(P.AttackVFX, Converted.AttackVFX);
        CopyVFX(P.ImpactHitVFX, Converted.ImpactHitVFX);
        CopyVFX(P.ImpactMissVFX, Converted.ImpactMissVFX);
        FGridPlayerAttackPresentationProfile RoundTrip;
        if (!TestTrue(TEXT("Converted native presentation validates"), Converted.IsValid()) ||
            !TestTrue(TEXT("Actual runtime projection accepts converted profile"),
                FGridAttackPresentationReadModel::ProjectProfile(Converted, RoundTrip)) ||
            !TestTrue(TEXT("Native presentation round trip preserves every reflected field"),
                FGridPlayerAttackPresentationProfile::StaticStruct()->CompareScriptStruct(&P, &RoundTrip, 0)))
        {
            return false;
        }
        Candidate->Presentations.Add(MoveTemp(Converted));
    }
    Errors.Reset();
    if (!TestTrue(TEXT("Single presentation collection validates in memory"), Candidate->Validate(Errors)) ||
        !TestEqual(TEXT("All presentation IDs retained"),
            Candidate->Presentations.Num(),
            Root->ActionPresentationCatalogue->Presentations.Num() + ExpectedEquipped))
    {
        for (const FString& Error : Errors) { AddError(Error); }
        return false;
    }
    for (const FGridRuntimePresentation& Record : Root->ActionPresentationCatalogue->DetailedPresentations)
    {
        if (!TestNotNull(TEXT("Original detailed ID resolves in the single collection"),
            Candidate->Find(Record.PresentationId))) return false;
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
            const FGridPlayerAttackPresentationProfile* SavedPresentation = Link ?
                Root->ActionPresentationCatalogue->FindDetailed(Link->PresentationId) : nullptr;
            if (!TestNotNull(TEXT("Full presentation is persisted globally"),
                    SavedPresentation) ||
                !TestTrue(TEXT("No authored presentation VFX/audio/motion lost"),
                    FGridPlayerAttackPresentationProfile::StaticStruct()->
                        CompareScriptStruct(&AuthoritativePresentation,
                            SavedPresentation, 0)))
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
    return TestEqual(TEXT("Native equipped action count"), Validated, ExpectedEquipped);
}
#endif
