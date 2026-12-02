#include "UI/GridItemExaminationWidget.h"
#include "UI/GridItemExaminationActionWidget.h"
#include "UI/GridItemExaminationStatWidget.h"

#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Components/Button.h"
#include "Components/HorizontalBox.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/Widget.h"
#include "Engine/World.h"
#include "Engine/Texture2D.h"
#include "Input/Events.h"
#include "Input/Reply.h"
#include "Runtime/Inspection/GridItemInspectionReadModel.h"
#include "../Runtime/Combat/GridEquippedAttackReadModel.h"
#include "../Runtime/GridQuickItemUseReadModel.h"
#include "GridInventoryItemType.h"
#include "UI/GridWeaponTooltipProjection.h"
#include "GridEquipmentTooltipStats.h"
#include "UI/UILocalizationText.h"

DEFINE_LOG_CATEGORY_STATIC(LogGridItemExamination, Log, All);

namespace
{
	void SetShown(UWidget* Widget, bool bShown)
	{
		if (Widget)
		{
			Widget->SetVisibility(bShown ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
		}
	}

	void SetValue(UTextBlock* Widget, const FText& Value)
	{
		if (Widget)
		{
			Widget->SetText(Value);
			SetShown(Widget, !Value.IsEmpty());
		}
	}

	// Show the physical count for every valid item; clear the whole authored row on close.
	void SetQuantity(UTextBlock* Widget, const FText& Value, bool bRelevant)
	{
		if (!Widget) return;
		UHorizontalBox* Row = Cast<UHorizontalBox>(Widget->GetParent());
		const bool bDedicatedRow = Row && Row->GetChildrenCount() == 2 &&
			Cast<UTextBlock>(Row->GetChildAt(0)) && Cast<UTextBlock>(Row->GetChildAt(1));
		SetValue(Widget, bRelevant ? Value : FText::GetEmpty());
		if (bDedicatedRow)
		{
			SetShown(Row, bRelevant && !Value.IsEmpty());
		}
	}

	void AddFact(TArray<FGridWeaponTooltipFact>& Facts, FName Id, const TCHAR* Key, const FText& Value)
	{
		FGridWeaponTooltipFact& Fact = Facts.AddDefaulted_GetRef();
		Fact.StatId = Id;
		Fact.Label = FUILocalizationText::Get(Key);
		Fact.ValueText = Value;
	}

	void AddBonus(TArray<FGridWeaponTooltipFact>& Facts, FName Id, const TCHAR* Key, double Value)
	{
		if (!FMath::IsNearlyZero(Value))
		{
			const FText Number = FText::AsNumber(Value);
			const FText Signed = Value > 0.0
				? FText::FormatNamed(FUILocalizationText::Get(TEXT("Inventory.Tooltip.Global.PositiveDelta")), TEXT("Value"), Number)
				: Number;
			AddFact(Facts, Id, Key, Signed);
		}
	}

}

bool FGridItemExaminationData::Build(const UGridItemSubsystem* Registry, const FGridItemInstance& Instance,
	FGridItemExaminationData& Out)
{
	Out = FGridItemExaminationData();
	if (!FGridItemInspectionReadModel::ResolvePhysical(Registry, Instance, Out.View))
	{
		return false;
	}
	if (Out.View.HasLevel())
	{
		FGridWeaponTooltipPresentation Weapon;
		if (FGridWeaponTooltipProjection::Project(Instance, Out.View.Item, Weapon))
		{
			Out.Facts = MoveTemp(Weapon.Facts);
		}
	}
	else if (Out.View.HasProtection())
	{
		if (Out.View.GetNominalPhysicalArmor() > 0)
		{
			AddFact(Out.Facts, TEXT("Armor"), TEXT("Inventory.Tooltip.Weapon.Stat.ArmorPhysical"),
				FText::AsNumber(Out.View.GetNominalPhysicalArmor()));
		}
		if (Out.View.GetNominalMagicalArmor() > 0)
		{
			AddFact(Out.Facts, TEXT("WeaponMagicalArmor"), TEXT("Inventory.Tooltip.Weapon.Stat.ArmorMagical"),
				FText::AsNumber(Out.View.GetNominalMagicalArmor()));
		}
		if (Out.View.bHasPhysicalReserve && Out.View.PhysicalReserve.NominalPhysicalArmor > 0)
		{
			AddFact(Out.Facts, TEXT("WeaponPhysicalArmorRemaining"),
				TEXT("Inventory.Tooltip.Global.Stat.CurrentPhysicalArmor"),
				FText::FromString(FString::Printf(TEXT("%d/%d"), Out.View.PhysicalReserve.RemainingPhysicalArmor,
					Out.View.PhysicalReserve.NominalPhysicalArmor)));
		}
	}
	if (!Out.View.HasLevel() && Out.View.HasEquipment())
	{
		GridEquipmentTooltipStats::Visit(Out.View.Item.NonArmEquipmentBonuses, Out.View.Item.NonArmEquipmentResistances,
			{}, {}, [&](FName Id, const FText&, const TCHAR* Key, double Value, double, bool)
			{
				// Armor is already presented from the physical reserve above.
				if (Id != TEXT("Armor")) AddBonus(Out.Facts, Id, Key, Value);
			});
	}
	// The physical reserve is authoritative; do not add a second nominal bonus.
	if (Out.View.bHasPhysicalReserve && Out.View.PhysicalReserve.NominalMagicalArmor > 0)
	{
		if (FGridWeaponTooltipFact* Magic = Out.Facts.FindByPredicate([](const FGridWeaponTooltipFact& Fact)
			{ return Fact.StatId == TEXT("WeaponMagicalArmor"); }))
		{
			Magic->ValueText = FText::FromString(FString::Printf(TEXT("%d/%d"),
				Out.View.PhysicalReserve.RemainingMagicalArmor, Out.View.PhysicalReserve.NominalMagicalArmor));
		}
	}
	const FGridResolvedItem& Item = Out.View.Item;
	for (const FGridItemActionBinding& Binding : Item.AvailableActions)
	{
		FGridCombatActionDefinition Action;
		if (Registry->ResolveDetailedNonArmAction(Item, Binding.ActionId, Action))
		{
			Out.Actions.Add(MoveTemp(Action));
			continue;
		}
		FGridResolvedBoundAction Bound;
		if (Registry->ResolveBoundAction(Item, Binding.ActionId, Bound) &&
			FGridEquippedAttackReadModel::ProjectBoundAction(Registry, Item, Bound, Action))
		{
			Out.Actions.Add(MoveTemp(Action));
			continue;
		}
		// Only the existing QuickItem executor may interpret a compact Use.
		// Never synthesize a defense, ability or cost from a category alone.
		const FGridQuickItemUseReadView Quick = FGridQuickItemUseReadModel::Project(Registry, &Item, true);
		if (Quick.bResolved && Quick.Action.ActionId == Binding.ActionId)
		{
			Out.Actions.Add(Quick.Action);
		}
	}
	return true;
}

bool UGridItemExaminationWidget::HasDesignerContract() const
{
	TArray<FString> Missing;
	const auto Require = [&Missing](bool bPresent, const TCHAR* Name)
	{
		if (!bPresent) Missing.Add(Name);
	};
	Require(Text_ItemName != nullptr, TEXT("Text_ItemName"));
	Require(Text_ItemLevel != nullptr, TEXT("Text_ItemLevel"));
	Require(Border_LevelBadge != nullptr, TEXT("Border_LevelBadge"));
	Require(Text_Description != nullptr, TEXT("Text_Description"));
	Require(Text_Weight != nullptr, TEXT("Text_Weight"));
	Require(Text_Quantity != nullptr, TEXT("Text_Quantity"));
	Require(VerticalBox_Stats != nullptr, TEXT("VerticalBox_Stats"));
	Require(Section_Stats != nullptr, TEXT("Section_Stats"));
	Require(VerticalBox_Actions != nullptr, TEXT("VerticalBox_Actions"));
	Require(Section_Actions != nullptr, TEXT("Section_Actions"));
	Require(Button_Close != nullptr, TEXT("Button_Close"));
	Require(Button_Front != nullptr, TEXT("Button_Front"));
	Require(Button_Profile != nullptr, TEXT("Button_Profile"));
	Require(Button_Back != nullptr, TEXT("Button_Back"));
	Require(Button_Reset != nullptr, TEXT("Button_Reset"));
	Require(ExaminationStatRowWidgetClass.Get() != nullptr,
		TEXT("ExaminationStatRowWidgetClass (Class Defaults)"));
	Require(ActionRowWidgetClass.Get() != nullptr, TEXT("ActionRowWidgetClass (Class Defaults)"));
	if (!Missing.IsEmpty())
	{
		UE_LOG(LogGridItemExamination, Warning, TEXT("[ItemExamination] Missing Designer bindings Class=%s: %s"),
			*GetNameSafe(GetClass()), *FString::Join(Missing, TEXT(", ")));
		return false;
	}
	return true;
}

void UGridItemExaminationWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (Button_Close) Button_Close->OnClicked.AddUniqueDynamic(this, &UGridItemExaminationWidget::RequestClose);
	if (Button_Front) Button_Front->OnClicked.AddUniqueDynamic(this, &UGridItemExaminationWidget::FrameFront);
	if (Button_Profile) Button_Profile->OnClicked.AddUniqueDynamic(this, &UGridItemExaminationWidget::FrameProfile);
	if (Button_Back) Button_Back->OnClicked.AddUniqueDynamic(this, &UGridItemExaminationWidget::FrameBack);
	if (Button_Reset) Button_Reset->OnClicked.AddUniqueDynamic(this, &UGridItemExaminationWidget::FrameReset);
	if (!WorldCleanupHandle.IsValid())
	{
		WorldCleanupHandle = FWorldDelegates::OnWorldCleanup.AddUObject(this, &UGridItemExaminationWidget::HandleWorldCleanup);
	}
}

void UGridItemExaminationWidget::NativeDestruct()
{
	FWorldDelegates::OnWorldCleanup.Remove(WorldCleanupHandle);
	WorldCleanupHandle.Reset();
	ClearExamination();
	Super::NativeDestruct();
}

bool UGridItemExaminationWidget::PresentItem(const UGridItemSubsystem* Registry, const FGridItemInstance& Instance)
{
	ClearExamination();
	FGridItemExaminationData Data;
	if (!HasDesignerContract())
	{
		return false;
	}
	if (!FGridItemExaminationData::Build(Registry, Instance, Data))
	{
		UE_LOG(LogGridItemExamination, Warning, TEXT("[ItemExamination] Physical item data resolution failed Item=%s Level=%d"),
			*Instance.ItemDefinitionId.ToString(), Instance.ItemLevel);
		return false;
	}

	const FGridItemInspectionView& View = Data.View;
	if (!View.HasMeshReference())
	{
		UE_LOG(LogGridItemExamination, Warning, TEXT("[ItemExamination] Open refused: no authored WorldMesh Item=%s Level=%d"),
			*Instance.ItemDefinitionId.ToString(), Instance.ItemLevel);
		return false;
	}
	SetValue(Text_ItemName, View.Item.DisplayName);
	if (Image_ItemIcon)
	{
		UTexture2D* Icon = View.Item.ItemIcon.LoadSynchronous();
		Image_ItemIcon->SetBrushFromTexture(Icon, false);
		SetShown(Image_ItemIcon, Icon != nullptr);
	}
	const EGridItemType ItemType = GridInventoryItemType::Classify(&View.Item);
	SetValue(Text_ItemType, GridInventoryItemType::DisplayName(ItemType));
	SetValue(Text_ItemLevel, View.HasLevel() ? FText::FormatNamed(
		FUILocalizationText::Get(TEXT("Inventory.Tooltip.Fallback.WeaponFact")),
		TEXT("Label"), FUILocalizationText::Get(TEXT("Talent.Node.State.LockedLevel")),
		TEXT("Value"), FText::AsNumber(View.Item.ItemLevel)) : FText::GetEmpty());
	SetShown(Border_LevelBadge, View.HasLevel());
	SetValue(Text_Description, View.Item.Description);
	SetValue(Text_Weight, FText::AsNumber(View.Item.WeightKg));
	SetQuantity(Text_Quantity, FText::AsNumber(View.Quantity), Data.HasRelevantQuantity());
	SetValue(Text_TotalWeight, Data.HasTotalWeight() ? FText::AsNumber(Data.GetTotalWeightKg()) : FText::GetEmpty());
	SetShown(HorizontalBox_TotalWeight, Data.HasTotalWeight());
	for (const FGridWeaponTooltipFact& Fact : Data.Facts)
	{
		UGridItemExaminationStatWidget* Row =
			CreateWidget<UGridItemExaminationStatWidget>(this, ExaminationStatRowWidgetClass);
		if (!Row || !Row->PresentFact(Fact))
		{
			UE_LOG(LogGridItemExamination, Warning, TEXT("[ItemExamination] Stat row failed Class=%s Stat=%s"),
				*GetNameSafe(ExaminationStatRowWidgetClass.Get()), *Fact.StatId.ToString());
			ClearExamination();
			return false;
		}
		VerticalBox_Stats->AddChildToVerticalBox(Row);
	}
	SetShown(Section_Stats, !Data.Facts.IsEmpty());
	for (const FGridCombatActionDefinition& Action : Data.Actions)
	{
		UGridItemExaminationActionWidget* Row =
			CreateWidget<UGridItemExaminationActionWidget>(this, ActionRowWidgetClass);
		if (!Row || !Row->PresentAction(Action, View.Item))
		{
			UE_LOG(LogGridItemExamination, Warning, TEXT("[ItemExamination] Action row failed Class=%s Action=%s"),
				*GetNameSafe(ActionRowWidgetClass.Get()), *Action.ActionId.ToString());
			ClearExamination();
			return false;
		}
		VerticalBox_Actions->AddChildToVerticalBox(Row);
	}
	SetShown(Text_NoActions, Data.Actions.IsEmpty());
	SetShown(Section_Actions, !Data.Actions.IsEmpty() || Text_NoActions != nullptr);

	if (!Preview.OpenDungeon(GetOwningPlayer(), View))
	{
		ClearExamination();
		return false;
	}
	PresentationWorld = GetWorld();
	bPresented = true;
	HideUnderlyingWidgets();
	PreviewTicker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UGridItemExaminationWidget::TickPreview));
	return true;
}

void UGridItemExaminationWidget::ClearExamination()
{
	bPresented = false;
	DragButton = FKey();
	if (PreviewTicker.IsValid())
	{
		FTSTicker::RemoveTicker(PreviewTicker);
		PreviewTicker.Reset();
	}
	PresentationWorld.Reset();
	SetShown(Border_LevelBadge, false);
	SetShown(Section_Stats, false);
	SetShown(Section_Actions, false);
	SetValue(Text_ItemName, FText::GetEmpty());
	if (Image_ItemIcon)
	{
		Image_ItemIcon->SetBrushFromTexture(nullptr, false);
		SetShown(Image_ItemIcon, false);
	}
	SetValue(Text_ItemType, FText::GetEmpty());
	SetValue(Text_TotalWeight, FText::GetEmpty());
	SetShown(HorizontalBox_TotalWeight, false);
	SetShown(Text_NoActions, false);
	SetValue(Text_ItemLevel, FText::GetEmpty());
	SetValue(Text_Description, FText::GetEmpty());
	SetValue(Text_Weight, FText::GetEmpty());
	SetQuantity(Text_Quantity, FText::GetEmpty(), false);
	if (VerticalBox_Stats) VerticalBox_Stats->ClearChildren();
	if (VerticalBox_Actions) VerticalBox_Actions->ClearChildren();
	Preview.Close();
	RestoreUnderlyingWidgets();
}

void UGridItemExaminationWidget::HideUnderlyingWidgets()
{
	TArray<UUserWidget*> Widgets;
	UWidgetBlueprintLibrary::GetAllWidgetsOfClass(this, Widgets, UUserWidget::StaticClass(), true);
	for (UUserWidget* Widget : Widgets)
	{
		if (IsValid(Widget) && Widget != this && Widget->IsInViewport() && Widget->IsVisible() &&
			(!Widget->GetOwningPlayer() || Widget->GetOwningPlayer() == GetOwningPlayer()))
		{
			HiddenWidgets.Add(TWeakObjectPtr<UUserWidget>(Widget), Widget->GetVisibility());
			Widget->SetVisibility(ESlateVisibility::Hidden);
		}
	}
}

void UGridItemExaminationWidget::RestoreUnderlyingWidgets()
{
	for (const auto& Entry : HiddenWidgets)
	{
		if (UUserWidget* Widget = Entry.Key.Get(); Widget && Widget->IsInViewport() &&
			Widget->GetVisibility() == ESlateVisibility::Hidden)
		{
			Widget->SetVisibility(Entry.Value);
		}
	}
	HiddenWidgets.Reset();
}

void UGridItemExaminationWidget::HandleWorldCleanup(UWorld* World, bool, bool)
{
	if (World && World == PresentationWorld.Get())
	{
		RequestClose();
	}
}

void UGridItemExaminationWidget::RequestClose()
{
	if (OnCloseRequested.IsBound())
	{
		OnCloseRequested.Broadcast(); // The inventory owner closes and releases the panel.
	}
	else
	{
		ClearExamination();
	}
}

bool UGridItemExaminationWidget::TickPreview(float)
{
	if (!Preview.IsDungeonViewActive())
	{
		RequestClose();
		return false;
	}
	return true;
}

void UGridItemExaminationWidget::FrameFront()
{
	if (bPresented) { Preview.Frame(FRotator::ZeroRotator); }
}

void UGridItemExaminationWidget::FrameProfile()
{
	if (bPresented) { Preview.Frame(FRotator(0.0, 90.0, 0.0)); }
}

void UGridItemExaminationWidget::FrameBack()
{
	if (bPresented) { Preview.Frame(FRotator(0.0, 180.0, 0.0)); }
}

void UGridItemExaminationWidget::FrameReset()
{
	if (bPresented) { Preview.Frame(); }
}

bool UGridItemExaminationWidget::IsOverPreview(const FVector2D& ScreenPosition) const
{
	return bPresented && Preview.IsDungeonViewActive() &&
		(Preview_InputArea ? Preview_InputArea->GetCachedGeometry() : GetCachedGeometry()).IsUnderLocation(ScreenPosition);
}

FReply UGridItemExaminationWidget::NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	if (bPresented && Event.GetKey() == EKeys::Escape)
	{
		RequestClose();
		return FReply::Handled().ReleaseMouseCapture();
	}
	return Super::NativeOnKeyDown(Geometry, Event);
}

FReply UGridItemExaminationWidget::NativeOnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event)
{
	const FKey Button = Event.GetEffectingButton();
	if (IsOverPreview(Event.GetScreenSpacePosition()) &&
		(Button == EKeys::LeftMouseButton || Button == EKeys::RightMouseButton || Button == EKeys::MiddleMouseButton))
	{
		DragButton = Button;
		if (const TSharedPtr<SWidget> Cached = GetCachedWidget())
		{
			return FReply::Handled().CaptureMouse(Cached.ToSharedRef());
		}
		DragButton = FKey();
		return FReply::Handled();
	}
	return Super::NativeOnMouseButtonDown(Geometry, Event);
}

FReply UGridItemExaminationWidget::NativeOnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (DragButton.IsValid() && Event.GetEffectingButton() == DragButton)
	{
		DragButton = FKey();
		return FReply::Handled().ReleaseMouseCapture();
	}
	return Super::NativeOnMouseButtonUp(Geometry, Event);
}

FReply UGridItemExaminationWidget::NativeOnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (DragButton.IsValid())
	{
		if (!Event.IsMouseButtonDown(DragButton) || !bPresented || !Preview.IsDungeonViewActive())
		{
			DragButton = FKey();
			return FReply::Handled().ReleaseMouseCapture();
		}
		const FGeometry& Surface = GetCachedGeometry();
		const FVector2D Delta = Surface.AbsoluteToLocal(Event.GetScreenSpacePosition()) -
			Surface.AbsoluteToLocal(Event.GetLastScreenSpacePosition());
		if (DragButton == EKeys::LeftMouseButton)
		{
			Preview.Drag(Delta);
		}
		else
		{
			const FVector2D Size = Surface.GetLocalSize();
			Preview.Pan(Delta, Size.X);
		}
		return FReply::Handled();
	}
	return Super::NativeOnMouseMove(Geometry, Event);
}

FReply UGridItemExaminationWidget::NativeOnMouseWheel(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (IsOverPreview(Event.GetScreenSpacePosition()))
	{
		Preview.Zoom(Event.GetWheelDelta());
		return FReply::Handled();
	}
	return Super::NativeOnMouseWheel(Geometry, Event);
}

void UGridItemExaminationWidget::NativeOnMouseCaptureLost(const FCaptureLostEvent& Event)
{
	DragButton = FKey();
	Super::NativeOnMouseCaptureLost(Event);
}
