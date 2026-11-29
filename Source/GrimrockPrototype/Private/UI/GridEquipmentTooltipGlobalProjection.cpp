#include "UI/GridEquipmentTooltipGlobalProjection.h"

#include "Runtime/GridEquipmentPreviewTypes.h"
#include "Runtime/GridPartyInventoryComponent.h"
#include "Runtime/Items/GridItemSubsystem.h"
#include "CoreGlobals.h"
#include "../Runtime/GridEquipmentSlots.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "UI/GridWeaponTooltipProjection.h"
#include "GridEquipmentTooltipStats.h"
#include "UI/UILocalizationText.h"

namespace
{
    FText FormatGlobal(const TCHAR* Key, const FFormatNamedArguments& Args)
    {
        return FText::Format(FUILocalizationText::Get(Key), Args);
    }

    void AddNumericChanges(const FGridEquipmentPreviewResult& Preview,
        TArray<FGridItemTooltipStatLine>& Out)
    {
        Out.Reset();
        struct FStatDisplay
        {
            const TCHAR* Key;
            bool bRelevant;
        };
        TMap<FName, FStatDisplay> Stats;
        GridEquipmentTooltipStats::Visit(Preview.BeforeBonuses, Preview.BeforeResistances,
            Preview.AfterBonuses, Preview.AfterResistances,
            [&](FName Id, const FText&, const TCHAR* Key, float Before, float After, bool bInteger)
            {
                const bool bRelevant = bInteger ? Before != 0.f || After != 0.f :
                    !FMath::IsNearlyZero(Before) || !FMath::IsNearlyZero(After);
                Stats.Add(Id == TEXT("Armor") ? FName(TEXT("CurrentPhysicalArmor")) : Id, FStatDisplay{Key, bRelevant});
            });
        for (const FGridEquipmentPreviewDelta& Numeric : Preview.NumericDeltas)
        {
            // EffectiveCurrentPhysicalArmor is the armor authority: never also
            // display ArmorBonus (nominal), which would count the same shield twice.
            const FStatDisplay* Stat = Stats.Find(Numeric.StatId);
            if (!Stat || (FMath::IsNearlyZero(Numeric.Delta) && !Stat->bRelevant))
            {
                continue;
            }

            FGridItemTooltipStatLine& Line = Out.AddDefaulted_GetRef();
            Line.StatId = Numeric.StatId;
            Line.Label = FUILocalizationText::Get(Stat->Key);
            Line.ItemValue = Numeric.After;
            Line.EquippedValue = Numeric.Before;
            Line.Delta = Numeric.Delta;
            Line.bHasComparison = true;
            const bool bNeutral = FMath::IsNearlyZero(Numeric.Delta);
            Line.DeltaState = bNeutral ? EGridItemTooltipDeltaState::Neutral :
                (Numeric.Delta > 0.f ? EGridItemTooltipDeltaState::Positive :
                    EGridItemTooltipDeltaState::Negative);
            Line.ValueText = FText::AsNumber(Numeric.After);
            if (bNeutral)
            {
                Line.DeltaDisplayText = FUILocalizationText::Get(TEXT("Inventory.Tooltip.Global.NeutralDelta"));
            }
            else
            {
                FFormatNamedArguments Args;
                Args.Add(TEXT("Value"), FText::AsNumber(FMath::Abs(Numeric.Delta)));
                Line.DeltaDisplayText = FormatGlobal(Numeric.Delta > 0.f
                    ? TEXT("Inventory.Tooltip.Global.PositiveDelta")
                    : TEXT("Inventory.Tooltip.Global.NegativeDelta"), Args);
            }
        }
    }

    FText SlotLabel(EGridEquipmentSlot Slot)
    {
        if (Slot == EGridEquipmentSlot::MainHand)
            return FUILocalizationText::Get(TEXT("Inventory.Tooltip.Global.MainHand"));
        if (Slot == EGridEquipmentSlot::OffHand)
            return FUILocalizationText::Get(TEXT("Inventory.Tooltip.Global.OffHand"));
        // For non-hand gear, use the requested slot name from the source-of-truth
        // localization mapping; no code-authored label fallbacks.
        const TCHAR* Key = nullptr;
        switch (Slot)
        {
            case EGridEquipmentSlot::Head: Key = TEXT("Inventory.Tooltip.Global.Slot.Head"); break;
            case EGridEquipmentSlot::Chest: Key = TEXT("Inventory.Tooltip.Global.Slot.Chest"); break;
            case EGridEquipmentSlot::Legs: Key = TEXT("Inventory.Tooltip.Global.Slot.Legs"); break;
            case EGridEquipmentSlot::Feet: Key = TEXT("Inventory.Tooltip.Global.Slot.Feet"); break;
            case EGridEquipmentSlot::Amulet: Key = TEXT("Inventory.Tooltip.Global.Slot.Amulet"); break;
            case EGridEquipmentSlot::Ring1: Key = TEXT("Inventory.Tooltip.Global.Slot.Ring1"); break;
            case EGridEquipmentSlot::Ring2: Key = TEXT("Inventory.Tooltip.Global.Slot.Ring2"); break;
            case EGridEquipmentSlot::Shoulders: Key = TEXT("Inventory.Tooltip.Global.Slot.Shoulders"); break;
            case EGridEquipmentSlot::Gloves: Key = TEXT("Inventory.Tooltip.Global.Slot.Gloves"); break;
            case EGridEquipmentSlot::Belt: Key = TEXT("Inventory.Tooltip.Global.Slot.Belt"); break;
            case EGridEquipmentSlot::Cloak: Key = TEXT("Inventory.Tooltip.Global.Slot.Cloak"); break;
            case EGridEquipmentSlot::Talisman: Key = TEXT("Inventory.Tooltip.Global.Slot.Talisman"); break;
            case EGridEquipmentSlot::QuickSlot1: Key = TEXT("Inventory.Tooltip.Global.Slot.QuickSlot1"); break;
            case EGridEquipmentSlot::QuickSlot2: Key = TEXT("Inventory.Tooltip.Global.Slot.QuickSlot2"); break;
            case EGridEquipmentSlot::Shirt: Key = TEXT("Inventory.Tooltip.Global.Slot.Shirt"); break;
            case EGridEquipmentSlot::Bracers: Key = TEXT("Inventory.Tooltip.Global.Slot.Bracers"); break;
            default: break;
        }
        return Key ? FUILocalizationText::Get(Key) : FText::GetEmpty();
    }
}

void FGridEquipmentTooltipGlobalProjection::GatherAllowedSlots(
    const UGridItemSubsystem* Registry,
    const FGridItemInstance& Candidate,
    TArray<EGridEquipmentSlot>& OutSlots)
{
    OutSlots = FGridEquipmentSlots::Resolve(
        Registry, Candidate).AllowedSlots;
}

bool FGridEquipmentTooltipGlobalProjection::BuildScenario(
    const UGridPartyInventoryComponent* Inventory,
    int32 CharacterIndex, int32 InventorySlotIndex,
    EGridEquipmentSlot RequestedSlot,
    const FGridItemInstance& Candidate,
    const FGridResolvedItem& ResolvedCandidate, const UGridItemSubsystem* CandidateRegistry,
    FGridItemTooltipEquipmentComparison& OutScenario)
{
    OutScenario = FGridItemTooltipEquipmentComparison();
    if (!IsValid(Inventory) || !Candidate.IsValid())
    {
        return false;
    }
    const UWorld* World = Inventory->GetWorld();
    UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
    const UGridItemSubsystem* Registry = GameInstance
        ? GameInstance->GetSubsystem<UGridItemSubsystem>() : nullptr;
    FGridResolvedItem InventoryCandidate;
    const FGridResolvedItem* Definition = &ResolvedCandidate;
    if (Registry != CandidateRegistry)
    {
        if (!Registry || !Registry->ResolvePhysicalItem(Candidate, InventoryCandidate))
        {
            return false;
        }
        Definition = &InventoryCandidate;
    }
    const auto Slots = FGridEquipmentSlots::Project(Definition, true);
    if (!Slots.bResolved || !Slots.AllowedSlots.Contains(RequestedSlot))
    {
        return false;
    }
    FGridEquipmentPreviewResult Preview;
    if (!Inventory->PreviewEquipFromInventorySlot(CharacterIndex,
        InventorySlotIndex, RequestedSlot, Preview) || !Preview.bValidPreview)
    {
        return false;
    }

    OutScenario.bGlobalEquipmentScenario = true;
    OutScenario.EquipmentSlot = Preview.ActualTargetSlot;

    if (Preview.bCandidateUsesTwoHands)
    {
        OutScenario.SlotLabel = FUILocalizationText::Get(
            TEXT("Inventory.Tooltip.Global.TwoHandScenario"));
    }
    else
    {
        FFormatNamedArguments ScenarioArgs;
        ScenarioArgs.Add(TEXT("Slot"), SlotLabel(Preview.ActualTargetSlot));
        const bool bHand = Preview.ActualTargetSlot == EGridEquipmentSlot::MainHand ||
            Preview.ActualTargetSlot == EGridEquipmentSlot::OffHand;
        OutScenario.SlotLabel = FormatGlobal(bHand
            ? TEXT("Inventory.Tooltip.Global.OneHandScenario")
            : TEXT("Inventory.Tooltip.Global.OneSlotScenario"), ScenarioArgs);
    }

    TArray<FString> DisplacedNames;
    for (const FGridEquipmentPreviewDisplacedItem& Item : Preview.DisplacedItems)
    {
        DisplacedNames.Add(Item.DisplayName.ToString());
    }
    const FText Items = DisplacedNames.IsEmpty()
        ? FUILocalizationText::Get(TEXT("Inventory.Tooltip.Global.NoDisplaced"))
        : FText::FromString(FString::Join(DisplacedNames, TEXT(", ")));
    FFormatNamedArguments DescriptionArgs;
    DescriptionArgs.Add(TEXT("Items"), Items);
    OutScenario.EquippedItemDisplayText = FormatGlobal(
        TEXT("Inventory.Tooltip.Global.Displaced"), DescriptionArgs);

    if (!Preview.bCanEquipNow)
    {
        FFormatNamedArguments CapacityArgs;
        CapacityArgs.Add(TEXT("Required"), FText::AsNumber(Preview.RequiredSlotsForDisplacedItems));
        CapacityArgs.Add(TEXT("Available"), FText::AsNumber(Preview.FreeInventorySlotsAfterSourceRemoval));
        const FText CapacityWarning = FormatGlobal(
            TEXT("Inventory.Tooltip.Global.InventoryFull"), CapacityArgs);
        FFormatNamedArguments CombinedArgs;
        CombinedArgs.Add(TEXT("Displaced"), OutScenario.EquippedItemDisplayText);
        CombinedArgs.Add(TEXT("Warning"), CapacityWarning);
        OutScenario.EquippedItemDisplayText = FormatGlobal(
            TEXT("Inventory.Tooltip.Global.DisplacedAndWarning"), CombinedArgs);
    }

    AddNumericChanges(Preview, OutScenario.StatLines);

    // The same GameInstance registry used by the inventory tooltip provides
    // both candidate and equipped weapon levels, never the old N1 copy.


    // Compare offensive catalogues only with the actual weapon displaced
    // from the candidate's target hand. Shield losses are represented by
    // effective-armor rows, never via an attack-versus-shield comparison.
    FGridItemInstance EquippedItem;
    if (Inventory->GetEquippedItem(CharacterIndex,
        Preview.ActualTargetSlot, EquippedItem) &&
        EquippedItem.RuntimeObjectId != Candidate.RuntimeObjectId)
    {
        FGridResolvedItem EquippedDefinition;
        if (Definition->bIsArmament && Registry && Registry->ResolvePhysicalItem(EquippedItem, EquippedDefinition))
        {
            FGridWeaponTooltipProjection::Compare(*Definition, EquippedDefinition, OutScenario.WeaponFacts);
        }
    }
    return true;
}
