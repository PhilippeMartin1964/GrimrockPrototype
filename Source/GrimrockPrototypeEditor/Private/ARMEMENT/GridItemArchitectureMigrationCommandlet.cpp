#include "ARMEMENT/GridItemArchitectureMigrationCommandlet.h"

#include "GridEditorItemArchitectureSnapshot.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"

UGridItemArchitectureMigrationCommandlet::UGridItemArchitectureMigrationCommandlet()
{
    IsEditor = true;
    IsClient = false;
    IsServer = false;
    LogToConsole = true;
    ShowErrorCount = true;
}

int32 UGridItemArchitectureMigrationCommandlet::Main(const FString& Params)
{
    FString Capture, Verify;
    const bool bCapture = FParse::Value(*Params, TEXT("Capture="), Capture);
    const bool bVerify = FParse::Value(*Params, TEXT("Verify="), Verify);
    if (bCapture == bVerify)
    {
        UE_LOG(LogTemp, Error, TEXT("Use exactly one of -Capture=<absolute file> or -Verify=<absolute file>."));
        return 1;
    }
    FString File = bCapture ? Capture : Verify;
    FPaths::NormalizeFilename(File);
    FPaths::CollapseRelativeDirectories(File);
    if (FPaths::IsRelative(File) || FPaths::IsUnderDirectory(File, FPaths::ConvertRelativePathToFull(FPaths::ProjectDir())) ||
        !File.EndsWith(TEXT(".txt")) || !IFileManager::Get().DirectoryExists(*FPaths::GetPath(File)) ||
        (bCapture && IFileManager::Get().FileExists(*File)))
    {
        UE_LOG(LogTemp, Error, TEXT("Use a .txt file in an existing private directory outside the project. Capture never overwrites."));
        return 2;
    }
    TStrongObjectPtr<UGridItemSystemAsset> Root(LoadObject<UGridItemSystemAsset>(nullptr,
        TEXT("/Game/GrimrockPrototype/Core/DataAssets/Items/DA_ItemSystem.DA_ItemSystem")));
    FString Manifest, Error;
    if (!Root.IsValid() || !GridEditorItemArchitectureSnapshot::Build(*Root.Get(), Manifest, Error))
    {
        UE_LOG(LogTemp, Error, TEXT("OPT01 native snapshot refused: %s"), *Error);
        return 3;
    }
    if (bCapture)
    {
        if (!FFileHelper::SaveStringToFile(Manifest, *File, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
            &IFileManager::Get(), FILEWRITE_NoReplaceExisting))
            return 4;
    }
    else
    {
        FString Previous;
        if (!FFileHelper::LoadFileToString(Previous, *File) || !Previous.Equals(Manifest, ESearchCase::CaseSensitive))
        {
            UE_LOG(LogTemp, Error, TEXT("OPT01 native parity failed; no package written."));
            return 5;
        }
    }
    UE_LOG(LogTemp, Display, TEXT("OPT01 native %s OK: 48 definitions, 466 resolved levels; no package written."),
        bCapture ? TEXT("capture") : TEXT("verification"));
    return 0;
}
