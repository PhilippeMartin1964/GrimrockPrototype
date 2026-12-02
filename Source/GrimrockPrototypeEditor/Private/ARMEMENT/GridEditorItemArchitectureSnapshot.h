#pragma once

#include "Engine/GameInstance.h"
#include "Runtime/Items/GridItemSubsystem.h"
#include "Runtime/Combat/GridAttackPresentationReadModel.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Modules/ModuleManager.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

// Editor-only, read-only witness of the native source. The normalized output
// describes the intended schema without changing any loaded package.
namespace GridEditorItemArchitectureSnapshot
{
    inline bool ConvertPresentation(FName PresentationId, const FGridPlayerAttackPresentationProfile& P,
        FGridActionPresentation& Converted)
    {
        Converted = FGridActionPresentation();
        Converted.PresentationId = PresentationId;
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
        return Converted.IsValid() && FGridAttackPresentationReadModel::ProjectProfile(Converted, RoundTrip) &&
            FGridPlayerAttackPresentationProfile::StaticStruct()->CompareScriptStruct(&P, &RoundTrip, 0);
    }

    inline void Append(FString& Out, const FString& Key, const FString& Value)
    {
        Out += FString::Printf(TEXT("%d:%s=%d:%s\n"), Key.Len(), *Key, Value.Len(), *Value);
    }

    inline FString ExportField(const FProperty& Field, const void* Container, UObject* Owner)
    {
        FString Result;
        Field.ExportTextItem_Direct(Result, Field.ContainerPtrToValuePtr<void>(Container),
            nullptr, Owner, PPF_None);
        return Result;
    }

    inline FString ExportStruct(const UStruct* Type, const void* Value)
    {
        TArray<FString> Rows;
        for (TFieldIterator<FProperty> Field(Type); Field; ++Field)
        {
            FString Row;
            Append(Row, Field->GetName(), ExportField(**Field, Value, nullptr));
            Rows.Add(MoveTemp(Row));
        }
        Rows.Sort();
        return FString::Join(Rows, TEXT(""));
    }

    inline FString ExportAsset(UObject& Asset, UClass* Base, bool bNormalizeItem)
    {
        TArray<FString> Rows;
        for (UClass* Class = Asset.GetClass(); Class && Class->IsChildOf(Base); Class = Class->GetSuperClass())
        {
            for (TFieldIterator<FProperty> Field(Class, EFieldIteratorFlags::ExcludeSuper); Field; ++Field)
            {
                if (Field->HasAnyPropertyFlags(CPF_Transient)) continue;
                const FName Name = Field->GetFName();
                // These two normalized values are captured explicitly from the
                // resolved item. All other authored fields retain their exact text.
                if (bNormalizeItem && (Name == TEXT("MaxStack") || Name == TEXT("UseActions") ||
                    Name == TEXT("ActionBindings"))) continue;
                FString Row;
                Append(Row, Field->GetName(), ExportField(**Field, &Asset, &Asset));
                Rows.Add(MoveTemp(Row));
            }
        }
        Rows.Sort();
        return FString::Join(Rows, TEXT(""));
    }

    inline FString TargetClassName(const UGridItemDefinitionAsset& Item)
    {
        const FString Name = Item.GetClass()->GetName();
        return Name == TEXT("GridConsumableDefinitionAsset") ||
            Name == TEXT("GridGenericStackableDefinitionAsset")
            ? TEXT("GridNonArmamentDefinitionAsset") : Name;
    }

    inline FString TargetPrimaryId(const UGridItemDefinitionAsset& Item)
    {
        FString Id = Item.GetPrimaryAssetId().ToString();
        Id.ReplaceInline(TEXT("GridConsumableDefinitionAsset:"), TEXT("GridNonArmamentDefinitionAsset:"));
        Id.ReplaceInline(TEXT("GridGenericStackableDefinitionAsset:"), TEXT("GridNonArmamentDefinitionAsset:"));
        return Id;
    }

    inline void AppendReferences(FString& Out, IAssetRegistry& Registry, const UObject& Object)
    {
        TArray<FName> Refs;
        Registry.GetReferencers(Object.GetOutermost()->GetFName(), Refs,
            UE::AssetRegistry::EDependencyCategory::Package, UE::AssetRegistry::FDependencyQuery());
        TArray<FString> Paths;
        for (const FName Ref : Refs)
        {
            if (Ref.ToString().StartsWith(TEXT("/Game/"))) Paths.AddUnique(Ref.ToString());
        }
        Paths.Sort();
        Append(Out, TEXT("PackageReferencers"), FString::Join(Paths, TEXT("\n")));
    }

    inline bool Build(UGridItemSystemAsset& Root, FString& Out, FString& Error)
    {
        Out.Reset();
        Error.Reset();
        TArray<FString> Errors;
        if (Root.ItemDefinitions.Num() != 48 || !Root.Validate(Errors) ||
            Root.ActionCatalogue->DetailedActions.Num() != 14)
        {
            Error = TEXT("Unexpected production registry shape or invalid data: ") + FString::Join(Errors, TEXT("; "));
            return false;
        }
        TStrongObjectPtr<UGameInstance> GI(NewObject<UGameInstance>());
        TStrongObjectPtr<UGridItemSubsystem> Registry(NewObject<UGridItemSubsystem>(GI.Get()));
        if (!Registry->RegisterItemSystem(&Root, Errors))
        {
            Error = FString::Join(Errors, TEXT("; "));
            return false;
        }
        IAssetRegistry& Assets = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();
        Assets.SearchAllAssets(true);
        FString Manifest;
        Append(Manifest, TEXT("Format"), TEXT("ITEM-ARCHITECTURE-OPT01-v1"));
        Append(Manifest, TEXT("RootPath"), Root.GetPathName());
        AppendReferences(Manifest, Assets, Root);
        Append(Manifest, TEXT("WeaponCataloguePath"), Root.WeaponCatalogue->GetPathName());
        Append(Manifest, TEXT("WeaponCatalogue"),
            ExportAsset(*Root.WeaponCatalogue, UGridWeaponCatalogueAsset::StaticClass(), false));
        Append(Manifest, TEXT("VisualCataloguePath"), Root.WeaponVisualCatalogue->GetPathName());
        Append(Manifest, TEXT("VisualCatalogue"),
            ExportAsset(*Root.WeaponVisualCatalogue, UGridWeaponVisualCatalogueAsset::StaticClass(), false));
        Append(Manifest, TEXT("ActionCataloguePath"), Root.ActionCatalogue->GetPathName());
        Append(Manifest, TEXT("ActionCatalogue"),
            ExportAsset(*Root.ActionCatalogue, UGridActionCatalogueAsset::StaticClass(), false));
        Append(Manifest, TEXT("PresentationCataloguePath"), Root.ActionPresentationCatalogue->GetPathName());
        AppendReferences(Manifest, Assets, *Root.ActionPresentationCatalogue);

        TArray<FGridActionPresentation> Presentations = Root.ActionPresentationCatalogue->Presentations;
        for (const FGridRuntimePresentation& Record : Root.ActionPresentationCatalogue->DetailedPresentations)
        {
            FGridActionPresentation Converted;
            if (!ConvertPresentation(Record.PresentationId, Record.Profile, Converted))
            {
                Error = TEXT("Presentation cannot be converted without loss: ") + Record.PresentationId.ToString();
                return false;
            }
            Presentations.Add(MoveTemp(Converted));
        }
        TStrongObjectPtr<UGridActionPresentationCatalogueAsset> Candidate(NewObject<UGridActionPresentationCatalogueAsset>());
        Candidate->Presentations = Presentations;
        Candidate->EquipmentDefensePresentations = Root.ActionPresentationCatalogue->EquipmentDefensePresentations;
        if (!Candidate->Validate(Errors))
        {
            Error = FString::Join(Errors, TEXT("; "));
            return false;
        }
        Presentations.Sort([](const FGridActionPresentation& A, const FGridActionPresentation& B)
        {
            return FNameLexicalLess()(A.PresentationId, B.PresentationId);
        });
        for (const FGridActionPresentation& Row : Presentations)
            Append(Manifest, TEXT("Presentation/") + Row.PresentationId.ToString(),
                ExportStruct(FGridActionPresentation::StaticStruct(), &Row));
        TArray<FName> DefenseIds;
        Candidate->EquipmentDefensePresentations.GetKeys(DefenseIds);
        DefenseIds.Sort(FNameLexicalLess());
        for (const FName Id : DefenseIds)
            Append(Manifest, TEXT("Defense/") + Id.ToString(),
                Candidate->EquipmentDefensePresentations.FindChecked(Id).ToString());

        int32 Armaments = 0;
        int32 Resolutions = 0;
        for (UGridItemDefinitionAsset* Definition : Root.ItemDefinitions)
        {
            const bool bARM = Definition->IsA<UGridArmamentDefinitionAsset>();
            Armaments += bARM ? 1 : 0;
            if (const auto* Consumable = Cast<UGridConsumableDefinitionAsset>(Definition))
            {
                // Current runtime selects UseActions. Reject any authoring
                // for which normalization would silently activate ignored data.
                if (!Consumable->ActionBindings.IsEmpty())
                {
                    Error = TEXT("Nonempty inherited consumable bindings require explicit reconciliation: ") +
                        Definition->ItemId.ToString();
                    return false;
                }
            }
            FString Row;
            Append(Row, TEXT("Path"), Definition->GetPathName());
            Append(Row, TEXT("TargetClass"), TargetClassName(*Definition));
            Append(Row, TEXT("TargetPrimaryId"), TargetPrimaryId(*Definition));
            Append(Row, TEXT("AuthoredFields"),
                ExportAsset(*Definition, UGridItemDefinitionAsset::StaticClass(), !bARM));
            AppendReferences(Row, Assets, *Definition);
            for (int32 Level = bARM ? 1 : 0; Level <= (bARM ? 20 : 0); ++Level)
            {
                FGridResolvedItem Resolved;
                if (!Registry->ResolveItem(Definition->ItemId, Level, Resolved))
                {
                    Error = TEXT("Cannot resolve ") + Definition->ItemId.ToString() + TEXT(" at level ") + FString::FromInt(Level);
                    return false;
                }
                Append(Row, TEXT("Resolved/") + FString::FromInt(Level),
                    ExportStruct(FGridResolvedItem::StaticStruct(), &Resolved));
                ++Resolutions;
            }
            Append(Manifest, TEXT("Item/") + Definition->ItemId.ToString(), Row);
        }
        if (Armaments != 22 || Resolutions != 466)
        {
            Error = TEXT("Unexpected ARM/non-ARM count");
            return false;
        }
        Append(Manifest, TEXT("ResolvedCount"), FString::FromInt(Resolutions));
        Out = MoveTemp(Manifest);
        return true;
    }
}
