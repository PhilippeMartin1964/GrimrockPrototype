#include "ARMEMENT/GridArmamentLevel05StageCommandlet.h"
#include "GridArmamentLevel05Conversion.h"
#include "GridArmamentLevel05SaveExport.h"
#include "GridArmamentLevel05NativePlan.h"
#include "GridEditorInstanceCacheEvidence.h"
#include "../../../GrimrockPrototype/Private/Tests/GridArmamentLevel05Oracle.h"
#include "Engine/Blueprint.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EdGraph/EdGraphNode.h"
#include "EdGraph/EdGraphPin.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Runtime/GridReceptacleActor.h"
#include "Runtime/GridPartyInventoryComponent.h"
#include "Runtime/Items/GridItemSubsystem.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/SecureHash.h"
#include "UObject/SavePackage.h"
#include "UObject/UObjectHash.h"

namespace
{
    FString Normalize(FString Path)
    {
        Path = FPaths::ConvertRelativePathToFull(Path);
        FPaths::NormalizeDirectoryName(Path);
        FPaths::CollapseRelativeDirectories(Path);
        return Path;
    }

    bool Digest(const FString& Path, FString& Out)
    {
        TArray<uint8> Bytes;
        if (!FFileHelper::LoadFileToArray(Bytes, *Path) || Bytes.IsEmpty()) return false;
        FSHAHash Hash;
        FSHA1::HashBuffer(Bytes.GetData(), Bytes.Num(), Hash.Hash);
        Out = Hash.ToString();
        return true;
    }

    bool IsUnder(const FString& Path, const FString& Root)
    {
        return Path.Equals(Root, ESearchCase::IgnoreCase) ||
            Path.StartsWith(Root + TEXT("/"), ESearchCase::IgnoreCase);
    }

    int32 ExportSave(const FString& Params)
    {
        FString RootPath, Name, Error;
        if (FParse::Param(*Params, TEXT("Stage")) ||
            !FParse::Value(*Params, TEXT("SnapshotRoot="), RootPath) || FPaths::IsRelative(RootPath) ||
            !FParse::Value(*Params, TEXT("File="), Name) || !Name.EndsWith(TEXT(".sav"), ESearchCase::IgnoreCase))
            return 1;
        const FString Stem = Name.LeftChop(4);
        if (Stem.IsEmpty()) return 1;
        for (TCHAR Ch : Stem)
            if (!FChar::IsAlnum(Ch) && Ch != TEXT('_') && Ch != TEXT('-')) return 1;
        RootPath = Normalize(RootPath);
        const FString Project = Normalize(FPaths::ProjectDir());
        const FString Engine = Normalize(FPaths::EngineDir());
        if (IsUnder(RootPath, Project) || IsUnder(Project, RootPath) ||
            IsUnder(RootPath, Engine) || IsUnder(Engine, RootPath)) return 1;
        const FString Input = RootPath / TEXT("Original") / Name;
        const FString Output = RootPath / TEXT("Handoff") / (Stem + TEXT(".level05"));
        if (!FPaths::DirectoryExists(RootPath / TEXT("Original")) ||
            !FPaths::DirectoryExists(RootPath / TEXT("Handoff")) ||
            !FPaths::FileExists(Input) || FPaths::FileExists(Output)) return 2;

        TStrongObjectPtr<UGridItemSystemAsset> Root(GetDefault<UGridItemSubsystem>()->LoadConfiguredItemSystemForPreview());
        TStrongObjectPtr<UGameInstance> GI(NewObject<UGameInstance>(GetTransientPackage()));
        TStrongObjectPtr<UGridItemSubsystem> Registry(NewObject<UGridItemSubsystem>(GI.Get()));
        TArray<FString> Errors;
        if (!Root.IsValid() || !Registry->RegisterItemSystem(Root.Get(), Errors)) return 2;
        TArray<uint8> Original, Transport, Current;
        int32 Items = 0;
        if (!FFileHelper::LoadFileToArray(Original, *Input) ||
            !GridArmamentLevel05SaveExport::Convert(Original, *Registry.Get(), Transport, Items, Error))
        {
            UE_LOG(LogTemp, Error, TEXT("[LEVEL05] Save export refused: %s"), *Error);
            return 3;
        }
        if (!FFileHelper::LoadFileToArray(Current, *Input) || Current != Original) return 3;
        TUniquePtr<FArchive> Writer(IFileManager::Get().CreateFileWriter(*Output, FILEWRITE_NoReplaceExisting));
        if (!Writer) return 4;
        Writer->Serialize(Transport.GetData(), Transport.Num());
        const bool bClosed = Writer->Close();
        const bool bError = Writer->IsError();
        Writer.Reset();
        TArray<uint8> Readback;
        if (!bClosed || bError || !FFileHelper::LoadFileToArray(Readback, *Output) ||
            Readback != Transport || !FFileHelper::LoadFileToArray(Current, *Input) || Current != Original) return 4;
        UE_LOG(LogTemp, Display, TEXT("[LEVEL05] SAVE HANDOFF VERIFIED items=%d bytes=%d"), Items, Transport.Num());
        return 0;
    }

    // Direct native actor/component defaults in maps and Blueprint packages
    // are not part of the DataAsset traversal. Refuse to silently skip a
    // level change here; a separate native edit would then be required.
    bool CheckDirectAuthoring(const UGridItemSubsystem& Registry, FString& Error)
    {
        using namespace GridArmamentLevel05Conversion;
        auto Unchanged = [&](const UObject& Owner, FName Id, int32 Old, int32 Quantity)
        {
            FGridResolvedItem Item;
            int32 New = -1;
            if (Quantity < 1 || !Registry.ResolveItem(Id, Old, Item) || !Item.IsValid() ||
                Item.ItemId != Id || Item.ItemLevel != Old ||
                !TryMapSourceLevel(Item.bIsArmament, Old, New) || Old != New)
            {
                Error = FString::Printf(TEXT("Direct authored item needs review: %s %s N%d"),
                    *Owner.GetPathName(), *Id.ToString(), Old);
                return false;
            }
            return true;
        };
        IAssetRegistry& Assets = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();
        FARFilter Filter;
        Filter.PackagePaths.Add(FName(TEXT("/Game")));
        Filter.bRecursivePaths = true;
        Filter.bRecursiveClasses = true;
        Filter.ClassPaths.Add(UWorld::StaticClass()->GetClassPathName());
        Filter.ClassPaths.Add(UBlueprint::StaticClass()->GetClassPathName());
        TArray<FAssetData> Found;
        Assets.GetAssets(Filter, Found);
        Found.Sort([](const FAssetData& A, const FAssetData& B)
            { return A.GetSoftObjectPath().ToString() < B.GetSoftObjectPath().ToString(); });
        TSet<FName> Inspected;
        int32 Maps = 0, Blueprints = 0;
        for (const auto& Data : Found)
        {
            UObject* Asset = Data.GetAsset();
            if (!IsValid(Asset))
            {
                Error = TEXT("Cannot inspect ") + Data.GetSoftObjectPath().ToString();
                return false;
            }
            TStrongObjectPtr<UObject> Hold(Asset);
            if (Asset->IsA<UWorld>()) ++Maps;
            if (auto* BP = Cast<UBlueprint>(Asset))
            {
                ++Blueprints;
                TArray<UEdGraphNode*> Nodes;
                FBlueprintEditorUtils::GetAllNodesOfClass<UEdGraphNode>(BP, Nodes);
                for (const UEdGraphNode* Node : Nodes)
                {
                    if (!Node) continue;
                    for (const UEdGraphPin* Pin : Node->Pins)
                    {
                        if (!Pin || Pin->Direction != EGPD_Input || !Pin->LinkedTo.IsEmpty()) continue;
                        const FString Name = Pin->PinName.ToString();
                        if ((Name == TEXT("ItemLevel") || Name.EndsWith(TEXT("_ItemLevel"))) &&
                            Pin->DefaultValue.IsNumeric() && FCString::Atoi(*Pin->DefaultValue) > 1)
                        {
                            Error = FString::Printf(TEXT("Blueprint level literal needs review: %s %s %s=%s"),
                                *BP->GetPathName(), *GetNameSafe(Node), *Name, *Pin->DefaultValue);
                            return false;
                        }
                    }
                }
            }
            UPackage* Package = Asset->GetOutermost();
            if (Inspected.Contains(Package->GetFName())) continue;
            Inspected.Add(Package->GetFName());
            TArray<UObject*> Objects;
            GetObjectsWithOuter(Package, Objects, true);
            for (const UObject* Object : Objects)
            {
                if (const auto* Receptacle = Cast<AGridReceptacleActor>(Object))
                {
                    if (!Receptacle->ContainedItems.IsEmpty())
                    {
                        Error = TEXT("Authored runtime receptacle content needs review: ") + Object->GetPathName();
                        return false;
                    }
                    for (const auto& Item : Receptacle->InitialContainedItems)
                        if (!Unchanged(*Object, Item.ItemDefinitionId, Item.ItemLevel, Item.Quantity)) return false;
                }
                if (const auto* Inventory = Cast<UGridPartyInventoryComponent>(Object))
                {
                    bool bValid = true;
                    GridEditorInstanceCacheEvidence::Visit(Inventory->PartyInventoryState, [&](const FGridItemInstance& Item)
                    {
                        if (bValid && (Item.RuntimeObjectId.IsValid() || !Item.ItemDefinitionId.IsNone() || Item.ItemLevel != 0))
                            bValid = Unchanged(*Object, Item.ItemDefinitionId, Item.ItemLevel, Item.Quantity);
                    });
                    if (!bValid) return false;
                }
            }
        }
        if (Maps == 0 || Blueprints == 0)
        {
            Error = TEXT("Map/Blueprint inspection did not cover the project");
            return false;
        }
        UE_LOG(LogTemp, Display, TEXT("[LEVEL05] Direct defaults checked Maps=%d Blueprints=%d"), Maps, Blueprints);
        return true;
    }
}

UGridArmamentLevel05StageCommandlet::UGridArmamentLevel05StageCommandlet()
{
    IsClient = false;
    IsEditor = true;
    LogToConsole = true;
}

int32 UGridArmamentLevel05StageCommandlet::Main(const FString& Params)
{
    using namespace GridArmamentLevel05Conversion;
    static_assert(GridItemLevel::MaxArmament == 20, "Run only against the historical source.");
    if (FParse::Param(*Params, TEXT("ExportSave"))) return ExportSave(Params);
    FString Output, Error;
    if (!FParse::Param(*Params, TEXT("Stage")) || !FParse::Value(*Params, TEXT("Output="), Output) ||
        Output.IsEmpty() || FPaths::IsRelative(Output)) return 1;
    Output = Normalize(Output);
    const FString Project = Normalize(FPaths::ProjectDir());
    if (Output.Equals(Project, ESearchCase::IgnoreCase) || Output.StartsWith(Project + TEXT("/"), ESearchCase::IgnoreCase) ||
        IFileManager::Get().DirectoryExists(*Output) || FPaths::FileExists(Output)) return 1;

    TStrongObjectPtr<UGridItemSystemAsset> Root(GetDefault<UGridItemSubsystem>()->LoadConfiguredItemSystemForPreview());
    TStrongObjectPtr<UGameInstance> GI(NewObject<UGameInstance>(GetTransientPackage()));
    TStrongObjectPtr<UGridItemSubsystem> Registry(NewObject<UGridItemSubsystem>(GI.Get()));
    TArray<FString> Errors;
    if (!Root.IsValid() || !Root->WeaponCatalogue || !Root->WeaponVisualCatalogue ||
        Root->WeaponCatalogue->Archetypes.Num() != 82 || !Registry->RegisterItemSystem(Root.Get(), Errors))
        return 2;

    // Confirm the exact approved old anchor data before generating anything.
    // The workbook oracle is a guard, never a source of authored mechanics.
    TArray<FGridWeaponArchetype> Converted = Root->WeaponCatalogue->Archetypes;
    int32 Profiles = 0;
    for (auto& Target : Converted)
    {
        const auto* Source = Root->WeaponCatalogue->Find(Target.ArchetypeId);
        int32 OracleIndex = INDEX_NONE;
        for (int32 I = 0; I < 82; ++I)
            if (Target.ArchetypeId == FName(*FString::Printf(TEXT("ARM%03d"), I + 1))) OracleIndex = I;
        if (!Source || OracleIndex == INDEX_NONE || !TryConvertArchetype(*Source, Target)) return 2;
        for (int32 I = 0; I < TargetLevelCount; ++I)
        {
            const auto& Expected = GridLevel05Oracle::Profiles[OracleIndex][I];
            FGridResolvedWeapon Old;
            if (!Source->TryResolve(SourceLevels[I], Old) || Old.DamageDice.bEnabled != (Expected.DiceCount > 0) ||
                Old.DamageDice.DiceCount != Expected.DiceCount || Old.DamageDice.DiceSides != Expected.DiceSides ||
                Old.DamageDice.FlatBonus != Expected.FlatBonus || Old.PhysicalArmor != Expected.PhysicalArmor ||
                Old.MagicalArmor != Expected.MagicalArmor) return 2;
            ++Profiles;
        }
    }
    if (Profiles != 410) return 2;

    struct FEdit { int32* Address; int32 Old; int32 New; };
    TArray<FEdit> Edits;
    TMap<FString, UObject*> Packages;
    TArray<FString> Rows;
    bool bValid = true;
    auto AddPackage = [&](UObject& Owner)
    {
        const FString Name = Owner.GetOutermost()->GetName();
        if (!Name.StartsWith(TEXT("/Game/")) || Owner.GetOutermost()->IsDirty() ||
            (Packages.Contains(Name) && Packages.FindRef(Name) != &Owner))
        {
            bValid = false;
            return;
        }
        Packages.Add(Name, &Owner);
    };
    auto AddEdit = [&](UObject& Owner, const FString& Field, int32& Old, int32 New)
    {
        if (Old == New) return;
        AddPackage(Owner);
        Edits.Add({&Old, Old, New});
        Rows.Add(FString::Printf(TEXT("%s\t%s\t%d\t%d"), *Owner.GetPathName(), *Field, Old, New));
    };
    auto Item = [&](UObject& Owner, const FString& Field, FName Id, int32& Old)
    {
        FGridResolvedItem Resolved;
        int32 New = -1;
        if (!Registry->ResolveItem(Id, Old, Resolved) || !Resolved.IsValid() ||
            Resolved.ItemId != Id || Resolved.ItemLevel != Old ||
            !TryMapSourceLevel(Resolved.bIsArmament, Old, New))
        {
            bValid = false;
            return;
        }
        AddEdit(Owner, Field + TEXT("/") + Id.ToString(), Old, New);
    };
    auto Threshold = [&](UObject& Owner, const FString& Field, int32& Old, bool bAllowZero)
    {
        int32 New = -1;
        if (!TryMapSourceLevel(!(bAllowZero && Old == 0), Old, New))
        {
            bValid = false;
            return;
        }
        AddEdit(Owner, Field, Old, New);
    };

    TArray<TStrongObjectPtr<UObject>> KeepAlive;
    if (!GridArmamentLevel05NativePlan::Visit(*Root.Get(), Item, Threshold, KeepAlive, Error) || !bValid ||
        !CheckDirectAuthoring(*Registry.Get(), Error))
    {
        UE_LOG(LogTemp, Error, TEXT("[LEVEL05] Source plan refused: %s"), *Error);
        return 2;
    }
    AddPackage(*Root->WeaponCatalogue);
    if (!bValid) return 2;

    TArray<FString> Names;
    Packages.GetKeys(Names);
    Names.Sort();
    struct FFile { FString Relative; FString Source; FString Before; };
    TArray<FFile> Files;
    for (const FString& Name : Names)
    {
        FFile File;
        File.Relative = TEXT("Content/") + Name.Mid(6) + TEXT(".uasset");
        File.Source = FPackageName::LongPackageNameToFilename(Name, FPackageName::GetAssetPackageExtension());
        if (!Digest(File.Source, File.Before)) return 2;
        const FString Stem = FPaths::ChangeExtension(File.Source, TEXT(""));
        if (FPaths::FileExists(Stem + TEXT(".uexp")) || FPaths::FileExists(Stem + TEXT(".ubulk"))) return 2;
        Files.Add(MoveTemp(File));
    }
    // All reads and checks precede the in-memory mutation. No source path
    // is passed to SavePackage. A partial external export has no receipt.
    if (!IFileManager::Get().MakeDirectory(*Output, true)) return 3;
    for (const FEdit& Edit : Edits)
        if (*Edit.Address != Edit.Old) return 3;
    for (const FEdit& Edit : Edits) *Edit.Address = Edit.New;
    Root->WeaponCatalogue->Archetypes = MoveTemp(Converted);
    TArray<FString> Manifest;
    Manifest.Add(TEXT("relative_path\tsource_sha1\tstaged_sha1"));
    for (int32 I = 0; I < Names.Num(); ++I)
    {
        const auto& File = Files[I];
        UObject* Asset = Packages.FindRef(Names[I]);
        const FString Target = Output / File.Relative;
        if (!IFileManager::Get().MakeDirectory(*FPaths::GetPath(Target), true)) return 3;
        FSavePackageArgs Args;
        Args.TopLevelFlags = RF_Public | RF_Standalone;
        Args.SaveFlags = SAVE_NoError;
        if (!UPackage::SavePackage(Asset->GetOutermost(), Asset, *Target, Args)) return 3;
        FString After, Staged;
        if (!Digest(File.Source, After) || After != File.Before || !Digest(Target, Staged)) return 3;
        Manifest.Add(File.Relative + TEXT("\t") + File.Before + TEXT("\t") + Staged);
    }
    TArray<FString> Written;
    IFileManager::Get().FindFilesRecursive(Written, *Output, TEXT("*"), true, false);
    if (Written.Num() != Files.Num()) return 3;
    Rows.Sort();
    Rows.Insert(TEXT("object\tfield\told\tnew"), 0);
    if (!FFileHelper::SaveStringArrayToFile(Rows, *(Output / TEXT("level-changes.tsv"))) ||
        !FFileHelper::SaveStringArrayToFile(Manifest, *(Output / TEXT("packages.tsv")))) return 3;
    if (!FFileHelper::SaveStringToFile(FString::Printf(TEXT("LEVEL05 staged profiles=%d packages=%d fields=%d"),
        Profiles, Files.Num(), Edits.Num()), *(Output / TEXT("COMPLETE.txt")))) return 3;
    UE_LOG(LogTemp, Display, TEXT("[LEVEL05] Staging complete: %d packages, %d field changes"), Files.Num(), Edits.Num());
    return 0;
}
