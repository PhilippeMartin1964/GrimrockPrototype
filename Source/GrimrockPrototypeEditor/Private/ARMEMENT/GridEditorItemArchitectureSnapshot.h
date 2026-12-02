#pragma once

#include "Engine/GameInstance.h"
#include "Runtime/Items/GridItemSubsystem.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Modules/ModuleManager.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

// Editor-only, read-only witness of the native source. The normalized output
// describes the intended schema without changing any loaded package.
namespace GridEditorItemArchitectureSnapshot
{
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
                // Stack capacity and action bindings are captured from the resolved item.
                // Keep the v1 projection comparable to the pre-migration witness.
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
        Presentations.Sort([](const FGridActionPresentation& A, const FGridActionPresentation& B)
        {
            return FNameLexicalLess()(A.PresentationId, B.PresentationId);
        });
        for (const FGridActionPresentation& Row : Presentations)
            Append(Manifest, TEXT("Presentation/") + Row.PresentationId.ToString(),
                ExportStruct(FGridActionPresentation::StaticStruct(), &Row));
        TArray<FName> DefenseIds;
        Root.ActionPresentationCatalogue->EquipmentDefensePresentations.GetKeys(DefenseIds);
        DefenseIds.Sort(FNameLexicalLess());
        for (const FName Id : DefenseIds)
            Append(Manifest, TEXT("Defense/") + Id.ToString(),
                Root.ActionPresentationCatalogue->EquipmentDefensePresentations.FindChecked(Id).ToString());

        int32 Armaments = 0;
        int32 Resolutions = 0;
        for (UGridItemDefinitionAsset* Definition : Root.ItemDefinitions)
        {
            const bool bARM = Definition->IsA<UGridArmamentDefinitionAsset>();
            Armaments += bARM ? 1 : 0;
            FString Row;
            Append(Row, TEXT("Path"), Definition->GetPathName());
            Append(Row, TEXT("TargetClass"), Definition->GetClass()->GetName());
            Append(Row, TEXT("TargetPrimaryId"), Definition->GetPrimaryAssetId().ToString());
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
