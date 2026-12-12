#include "GridWorkshopNativeFocus.h"

#include "Editor.h"
#include "Framework/Docking/TabManager.h"
#include "IDetailsView.h"
#include "PropertyPath.h"
#include "Runtime/Items/GridItemCatalogues.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "UObject/UnrealType.h"
#include "Widgets/Docking/SDockTab.h"
#include "Layout/Children.h"

namespace
{
	template<typename EntryType>
	int32 UniqueEntryIndex(const TArray<EntryType>& Entries, FName EntryType::* Id, FName Wanted)
	{
		int32 Found = INDEX_NONE;
		for (int32 I = 0; I < Entries.Num(); ++I)
		{
			if (Entries[I].*Id != Wanted) continue;
			if (Found != INDEX_NONE) return INDEX_NONE;
			Found = I;
		}
		return Found;
	}

	// The simple native asset editor hosts the public IDetailsView interface
	// in its properties tab. Check the Slate type before downcasting; never
	// cast the toolkit itself or include a private engine header.
	TSharedPtr<IDetailsView> FindNativeDetails(const TSharedRef<SWidget>& Widget, const UObject* Asset)
	{
		if (Widget->GetType() == FName(TEXT("SDetailsView")))
		{
			const TSharedRef<IDetailsView> Details = StaticCastSharedRef<IDetailsView>(Widget);
			const auto& Objects = Details->GetSelectedObjects();
			if (Objects.Num() == 1 && Objects[0].Get() == Asset)
				return Details;
			return nullptr;
		}
		FChildren* Children = Widget->GetChildren();
		if (Children)
		{
			for (int32 I = 0; I < Children->Num(); ++I)
			{
				if (TSharedPtr<IDetailsView> Details = FindNativeDetails(Children->GetChildAt(I), Asset))
					return Details;
			}
		}
		return nullptr;
	}
}

bool FGridWorkshopNativeFocus::Resolve(const UObject* Asset, FPropertyPath& Out) const
{
	Out = FPropertyPath();
	if (!IsValid(Asset) || EntryId.IsNone() || Property.IsEmpty()) return false;

	FName ArrayName;
	int32 Index = INDEX_NONE;
	if (Catalogue == EGridWorkshopNativeCatalogue::Presentation)
	{
		const auto* Source = Cast<UGridActionPresentationCatalogueAsset>(Asset);
		if (!Source) return false;
		ArrayName = GET_MEMBER_NAME_CHECKED(UGridActionPresentationCatalogueAsset, Presentations);
		Index = UniqueEntryIndex(Source->Presentations, &FGridActionPresentation::PresentationId, EntryId);
	}
	else if (Catalogue == EGridWorkshopNativeCatalogue::Visual)
	{
		const auto* Source = Cast<UGridWeaponVisualCatalogueAsset>(Asset);
		if (!Source) return false;
		ArrayName = GET_MEMBER_NAME_CHECKED(UGridWeaponVisualCatalogueAsset, VisualProfiles);
		Index = UniqueEntryIndex(Source->VisualProfiles, &FGridWeaponVisual::VisualId, EntryId);
	}
	if (Index == INDEX_NONE) return false;

	FArrayProperty* Array = FindFProperty<FArrayProperty>(Asset->GetClass(), ArrayName);
	FStructProperty* Element = Array ? CastField<FStructProperty>(Array->Inner) : nullptr;
	if (!Element) return false;
	FPropertyPath Resolved;
	Resolved.AddProperty(FPropertyInfo(Array, INDEX_NONE));
	Resolved.AddProperty(FPropertyInfo(Element, Index));

	TArray<FString> Segments;
	Property.ParseIntoArray(Segments, TEXT("."), false);
	UStruct* Owner = Element->Struct;
	for (int32 I = 0; I < Segments.Num(); ++I)
	{
		FProperty* Field = Owner ? FindFProperty<FProperty>(Owner, *Segments[I]) : nullptr;
		if (!Field || !Field->HasAnyPropertyFlags(CPF_Edit)) return false;
		Resolved.AddProperty(FPropertyInfo(Field, INDEX_NONE));
		const FStructProperty* StructField = CastField<FStructProperty>(Field);
		Owner = StructField ? StructField->Struct : nullptr;
	}
	if (Segments.IsEmpty()) return false;
	Out = MoveTemp(Resolved);
	return true;
}

bool FGridWorkshopNativeFocus::Navigate(UObject* Asset) const
{
	if (!GEditor || GEditor->PlayWorld) return false;
	FPropertyPath Path;
	if (!Resolve(Asset, Path)) return false;
	auto* Editors = GEditor->GetEditorSubsystem<UAssetEditorSubsystem>();
	IAssetEditorInstance* Instance = Editors ? Editors->FindEditorForAsset(Asset, true) : nullptr;
	if (!Instance) return false;

	const TSharedPtr<FTabManager> Tabs = Instance->GetAssociatedTabManager();
	if (!Tabs) return false;
	const FTabId PropertiesTab(FName(TEXT("GenericEditor_Properties")));
	TSharedPtr<SDockTab> Tab = Tabs->FindExistingLiveTab(PropertiesTab);
	if (!Tab)
		Tab = Tabs->TryInvokeTab(PropertiesTab);
	if (!Tab) return false;
	const TSharedPtr<IDetailsView> Details = FindNativeDetails(Tab->GetContent(), Asset);
	if (!Details) return false;

	if (Details->HasActiveSearch()) Details->ClearSearch();
	// Verify the exact native path exists before requesting HighlightProperty.
	// The engine otherwise may highlight an ancestor rather than the requested row.
	const FString Wanted = Path.ToString();
	const TArray<FPropertyPath> Displayed = Details->GetPropertiesInOrderDisplayed();
	const FPropertyPath* Exact = Displayed.FindByPredicate([&Wanted](const FPropertyPath& Candidate)
	{
		return Candidate.ToString() == Wanted;
	});
	if (!Exact) return false;
	Details->HighlightProperty(*Exact);
	return true;
}
