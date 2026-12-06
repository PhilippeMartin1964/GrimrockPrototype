#pragma once

#include "GridArmamentLevel05Conversion.h"
#include "Runtime/Items/GridWorldSnapshotReadModel.h"
#include "Save/GrimrockPartySaveGame.h"
#include "UObject/UnrealType.h"

// Pre-cutover projection only. Never serialize the result as v27 or feed it
// back into the historical resolver. Actual v28 encoding belongs to cutover.
namespace GridArmamentLevel05SaveProjection
{
    inline constexpr int32 SourceVersion = 27;
    inline constexpr int32 TargetVersion = 28;

    struct FProjection
    {
        int32 Version = 0;
        int32 Items = 0;
        int32 LevelChanges = 0;
        int32 ReserveChanges = 0;
        FGridPartyInventoryState Party;
        FGridDungeonRuntimeState Dungeon;
    };

    // Keep the absolute remaining reserve, capped by the new maximum.
    // A higher nominal protection must not implicitly heal a depleted item.
    inline int32 ProjectSpent(int32 OldNominal, int32 NewNominal, int32 OldSpent)
    {
        check(OldNominal >= 0 && NewNominal >= 0 && OldSpent >= 0);
        if (OldNominal == NewNominal)
            return OldSpent;
        const int32 Remaining = FMath::Max(0, OldNominal - OldSpent);
        return NewNominal - FMath::Min(Remaining, NewNominal);
    }

    inline bool TryProject(const UGrimrockPartySaveGame& Source,
        const UGridItemSubsystem& Registry, FProjection& Out, FString& Error)
    {
        static_assert(UGrimrockPartySaveGame::CurrentSaveVersion == SourceVersion,
            "Historical projection must be adapted or retired at cutover.");
        static_assert(GridItemLevel::MaxArmament == 20,
            "Projection needs the historical numeric authority.");
        using namespace GridArmamentLevel05Conversion;
        Error.Reset();
        if (Source.SaveVersion != SourceVersion || !Source.IsCompatible() || !Registry.IsConfigured())
        {
            Error = TEXT("Expected compatible historical v27 and configured source registry");
            return false;
        }
        if (!FGridWorldSnapshotReadModel::ValidateDungeon(&Registry, Source.DungeonRuntimeState, Error))
            return false;

        FProjection Candidate;
        Candidate.Party = Source.PartyInventoryState;
        Candidate.Dungeon = Source.DungeonRuntimeState;
        TSet<FGuid> Seen;
        const auto Resolve = [&](const FGuid& Guid, FName Id, int32 Old, int32 Quantity,
            FGridResolvedItem& Item, int32& New)
        {
            if (!Guid.IsValid() || Seen.Contains(Guid) || Quantity < 1 ||
                !Registry.ResolveItem(Id, Old, Item) || !Item.IsValid() ||
                Item.ItemId != Id || Item.ItemLevel != Old ||
                Quantity > FMath::Max(1, Item.MaxStack) ||
                !TryMapSourceLevel(Item.bIsArmament, Old, New))
            {
                Error = FString::Printf(TEXT("Invalid or duplicate source item %s (%s N%d)"),
                    *Guid.ToString(), *Id.ToString(), Old);
                return false;
            }
            Seen.Add(Guid);
            ++Candidate.Items;
            Candidate.LevelChanges += Old != New ? 1 : 0;
            return true;
        };
        const auto IsEmpty = [](const FGridItemInstance& Item)
        {
            return !Item.RuntimeObjectId.IsValid() && Item.ItemDefinitionId.IsNone() &&
                Item.ItemLevel == 0 && !Item.ReadableContentAsset && Item.ReadableContentId.IsNone();
        };
        const auto Instance = [&](FGridItemInstance& Item)
        {
            FGridResolvedItem Old;
            int32 New = -1;
            if (!Resolve(Item.RuntimeObjectId, Item.ItemDefinitionId, Item.ItemLevel, Item.Quantity, Old, New))
                return false;
            if (Item.AbsorbedEquipmentPhysicalArmor < 0 || Item.AbsorbedEquipmentMagicalArmor < 0)
            {
                Error = TEXT("Negative spent equipment armor");
                return false;
            }
            if (Old.bIsArmament)
            {
                FGridResolvedItem Anchor;
                if (!Registry.ResolveItem(Item.ItemDefinitionId, SourceLevels[New - 1], Anchor) ||
                    !Anchor.IsValid() || !Anchor.bIsArmament || Anchor.ItemId != Old.ItemId)
                {
                    Error = TEXT("Cannot resolve destination armor anchor");
                    return false;
                }
                const int32 Physical = ProjectSpent(Old.Weapon.PhysicalArmor,
                    Anchor.Weapon.PhysicalArmor, Item.AbsorbedEquipmentPhysicalArmor);
                const int32 Magical = ProjectSpent(Old.Weapon.MagicalArmor,
                    Anchor.Weapon.MagicalArmor, Item.AbsorbedEquipmentMagicalArmor);
                Candidate.ReserveChanges += (Physical != Item.AbsorbedEquipmentPhysicalArmor ||
                    Magical != Item.AbsorbedEquipmentMagicalArmor) ? 1 : 0;
                Item.AbsorbedEquipmentPhysicalArmor = Physical;
                Item.AbsorbedEquipmentMagicalArmor = Magical;
            }
            Item.ItemLevel = New;
            return true;
        };

        for (auto* Group : {&Candidate.Party.ActiveCharacters, &Candidate.Party.CharacterPool})
            for (auto& Character : *Group)
                for (auto& Slot : Character.InventorySlots)
                {
                    if (Slot.bOccupied)
                    {
                        if (!Instance(Slot.Item)) return false;
                    }
                    else if (!IsEmpty(Slot.Item))
                    {
                        Error = TEXT("Unoccupied inventory slot contains a persisted identity");
                        return false;
                    }
                }

        for (auto& Equipment : Candidate.Party.ActiveEquipment)
            for (TFieldIterator<FStructProperty> Field(FGridCharacterEquipmentState::StaticStruct()); Field; ++Field)
                if (Field->Struct == FGridItemInstance::StaticStruct())
                {
                    auto& Item = *Field->ContainerPtrToValuePtr<FGridItemInstance>(&Equipment);
                    if (!IsEmpty(Item) && !Instance(Item)) return false;
                }

        if (Candidate.Party.bHasCursorItem)
        {
            if (!Instance(Candidate.Party.CursorItem)) return false;
        }
        else if (!IsEmpty(Candidate.Party.CursorItem))
        {
            Error = TEXT("Unoccupied cursor contains a persisted identity");
            return false;
        }

        const auto World = [&](FGridRuntimeItemState& Item)
        {
            FGridResolvedItem Old;
            int32 New = -1;
            if (!Resolve(Item.ObjectId, Item.ItemDefinitionId, Item.ItemLevel, Item.Quantity, Old, New))
                return false;
            Item.ItemLevel = New;
            return true;
        };
        for (auto& Level : Candidate.Dungeon.LevelStates)
        {
            for (auto& Pair : Level.Value.Items)
                if (!World(Pair.Value)) return false;
            for (auto& Pair : Level.Value.PendingInboundItems)
                if (!World(Pair.Value.ItemState)) return false;
            for (auto& Pair : Level.Value.Receptacles)
                for (auto& Item : Pair.Value.ContainedItems)
                    if (!World(Item)) return false;
        }
        Candidate.Version = TargetVersion;
        Out = MoveTemp(Candidate);
        return true;
    }
}
