#pragma once
#include "GridArmamentLevel05SaveHandoff.h"
#include "GridArmamentLevel05SaveProjection.h"
#include "GridEditorAlchemySaveCopy.h"
#include "GridEditorInstanceSchemaProjection.h"

namespace GridArmamentLevel05SaveExport
{
    inline bool Convert(const TArray<uint8>& Input, const UGridItemSubsystem& Registry,
        TArray<uint8>& Output, int32& Items, FString& Error)
    {
        Items = 0;
        if (&Input == &Output)
        {
            Error = TEXT("Source and destination must not alias");
            return false;
        }
        Output.Reset();
        TStrongObjectPtr<UGrimrockPartySaveGame> Source(GridEditorAlchemySaveCopy::LoadExact(Input, Error));
        if (!Source.IsValid()) return false;
        GridArmamentLevel05SaveProjection::FProjection Projection;
        if (!GridArmamentLevel05SaveProjection::TryProject(*Source.Get(), Registry, Projection, Error)) return false;

        // Preserve all other durable root fields without a second schema.
        TStrongObjectPtr<UGrimrockPartySaveGame> Working(DuplicateObject<UGrimrockPartySaveGame>(Source.Get(), GetTransientPackage()));
        if (!Working.IsValid()) return false;
        Working->PartyInventoryState = MoveTemp(Projection.Party);
        Working->DungeonRuntimeState = MoveTemp(Projection.Dungeon);
        Working->SaveVersion = Projection.Version;
        TArray<uint8> Candidate;
        if (!GridArmamentLevel05SaveHandoff::Encode(*Working.Get(), Candidate, Error)) return false;
        TStrongObjectPtr<UGrimrockPartySaveGame> Reloaded(NewObject<UGrimrockPartySaveGame>(GetTransientPackage()));
        if (!GridArmamentLevel05SaveHandoff::DecodeProperties(Candidate, *Reloaded.Get(), Error)) return false;
        if (GridEditorInstanceSchemaProjection::Build(*Working.Get()) !=
            GridEditorInstanceSchemaProjection::Build(*Reloaded.Get()))
        {
            Error = TEXT("Handoff changed durable properties during readback");
            return false;
        }
        Output = MoveTemp(Candidate);
        Items = Projection.Items;
        return true;
    }
}
