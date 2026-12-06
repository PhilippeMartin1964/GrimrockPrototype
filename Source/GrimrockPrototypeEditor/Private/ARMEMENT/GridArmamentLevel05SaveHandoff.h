#pragma once

#include "Save/GrimrockPartySaveGame.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "Serialization/ObjectAndNameAsStringProxyArchive.h"
#include "Misc/SecureHash.h"

// Temporary cross-version transport, NOT a UE SaveGame file.
// Only reflected properties are transported; the v28 runtime must rehydrate,
// validate and write an ordinary SaveGame before use. Same UE5.5.4 only.
namespace GridArmamentLevel05SaveHandoff
{
    inline constexpr uint32 Magic = 0x354C5247; // GRL5
    inline constexpr int32 TransportVersion = 1;
    inline constexpr int32 TargetVersion = 28;

    inline FSHAHash Hash(const TArray<uint8>& Bytes)
    {
        FSHAHash Result;
        FSHA1::HashBuffer(Bytes.GetData(), Bytes.Num(), Result.Hash);
        return Result;
    }

    inline bool Encode(UGrimrockPartySaveGame& Projected, TArray<uint8>& Out, FString& Error)
    {
        Error.Reset();
        Out.Reset();
        if (Projected.SaveVersion != TargetVersion)
        {
            Error = TEXT("Handoff requires explicit target version");
            return false;
        }
        TArray<uint8> Payload;
        FMemoryWriter Writer(Payload, true);
        FObjectAndNameAsStringProxyArchive Archive(Writer, false);
        Archive.ArNoDelta = true;
        // Do not call the v27 override: it would rewrite SaveVersion.
        Projected.USaveGame::Serialize(Archive);
        if (Archive.IsError() || Writer.IsError() || Payload.IsEmpty())
        {
            Error = TEXT("Handoff property serialization failed");
            return false;
        }
        FMemoryWriter Envelope(Out, true);
        uint32 Tag = Magic;
        int32 Version = TransportVersion;
        int32 Length = Payload.Num();
        FSHAHash Digest = Hash(Payload);
        Envelope << Tag << Version << Length;
        Envelope.Serialize(Digest.Hash, sizeof(Digest.Hash));
        Envelope.Serialize(Payload.GetData(), Length);
        if (Envelope.IsError())
        {
            Out.Reset();
            Error = TEXT("Handoff envelope failed");
            return false;
        }
        return true;
    }

    inline bool DecodeProperties(const TArray<uint8>& Input, UGrimrockPartySaveGame& Out, FString& Error)
    {
        Error.Reset();
        constexpr int32 HeaderSize = sizeof(uint32) + 2 * sizeof(int32) + sizeof(FSHAHash::Hash);
        if (Input.Num() <= HeaderSize)
        {
            Error = TEXT("Incomplete LEVEL05 handoff");
            return false;
        }
        FMemoryReader Envelope(Input, true);
        uint32 Tag = 0;
        int32 Version = 0, Length = 0;
        FSHAHash Expected;
        Envelope << Tag << Version << Length;
        Envelope.Serialize(Expected.Hash, sizeof(Expected.Hash));
        if (Envelope.IsError() || Tag != Magic || Version != TransportVersion ||
            Length <= 0 || Length != Input.Num() - Envelope.Tell())
        {
            Error = TEXT("Invalid LEVEL05 handoff envelope");
            return false;
        }
        TArray<uint8> Payload;
        Payload.Append(Input.GetData() + Envelope.Tell(), Length);
        if (Hash(Payload) != Expected)
        {
            Error = TEXT("LEVEL05 handoff checksum mismatch");
            return false;
        }
        FMemoryReader Reader(Payload, true);
        FObjectAndNameAsStringProxyArchive Archive(Reader, true);
        Archive.ArNoDelta = true;
        Out.USaveGame::Serialize(Archive);
        if (Archive.IsError() || Reader.IsError() || Reader.Tell() != Payload.Num() ||
            Out.SaveVersion != TargetVersion)
        {
            Error = TEXT("Invalid LEVEL05 target properties");
            return false;
        }
        return true;
    }
}
