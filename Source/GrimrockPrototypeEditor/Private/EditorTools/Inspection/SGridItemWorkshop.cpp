#include "SGridItemWorkshop.h"
#include "GridItemWorkshopReport.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformApplicationMisc.h"
#include "UI/UILocalizationText.h"
#include "Misc/FileHelper.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Paths.h"
#include "Widgets/Input/SMultiLineEditableTextBox.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Runtime/Items/GridItemLevel.h"
#include "Runtime/Combat/GridPlayerAttackPresentationComponent.h"

#include "SGridItemWorkshopViewport.h"
#include "Components/StaticMeshComponent.h"
#include "Editor.h"
#include "Engine/Engine.h"
#include "Sound/SoundBase.h"
#include "Widgets/Input/SSpinBox.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstance.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "Modules/ModuleManager.h"
#include "Misc/MessageDialog.h"
#include "Misc/TransactionObjectEvent.h"
#include "ScopedTransaction.h"
#include "UObject/UnrealType.h"
#include "UObject/UObjectGlobals.h"
#include "UObject/Package.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SComboButton.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SExpandableArea.h"
#include "Styling/AppStyle.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/Input/SSearchBox.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSplitter.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Views/STableRow.h"

#define LOCTEXT_NAMESPACE "GrimrockItemWorkshop"

namespace
{
	template<typename T>
	TArray<FSoftObjectPath> VariantPaths(const TArray<TSoftObjectPtr<T>>& References)
	{
		TArray<FSoftObjectPath> Paths;
		Paths.Reserve(References.Num());
		for (const auto& Reference : References) Paths.Add(Reference.ToSoftObjectPath());
		return Paths;
	}

	FText VariantLabel(int32 OneBasedIndex, const FSoftObjectPath& Path)
	{
		return FText::Format(LOCTEXT("NamedVariant", "{0} — {1}"), FText::AsNumber(OneBasedIndex),
			Path.IsNull() ? LOCTEXT("NullVariant", "Référence absente") : FText::FromString(Path.GetAssetName()));
	}

	// Editor-only sections: keep the original controls alive when collapsed.
	const FLinearColor IdentityColor(.58f, .76f, .95f);
	const FLinearColor FinishColor(.95f, .76f, .43f);
	const FLinearColor AudioColor(.52f, .84f, .72f);
	const FLinearColor VFXColor(.79f, .66f, .96f);
	const FLinearColor MotionColor(.95f, .66f, .48f);

	// Local editor settings only; never write project defaults or gameplay saves.
	const TCHAR* WorkspaceSection = TEXT("Grimrock.ItemWorkshop.Workspace");
	constexpr int32 WorkspaceVersion = 1;
	constexpr float DefaultPanelWeights[] = { .25f, .50f, .25f };

	struct FWorkspaceReader
	{
		bool bUseSaved = false;

		explicit FWorkspaceReader(bool bRequested)
		{
			int32 Version = 0;
			bUseSaved = bRequested && GConfig && !GEditorPerProjectIni.IsEmpty() &&
				GConfig->GetInt(WorkspaceSection, TEXT("Version"), Version, GEditorPerProjectIni) && Version == WorkspaceVersion;
		}

		int32 Int(const TCHAR* Key, int32 Default, int32 Min, int32 Max) const
		{
			int32 Value = Default;
			if (bUseSaved && GConfig->GetInt(WorkspaceSection, Key, Value, GEditorPerProjectIni) && Value >= Min && Value <= Max)
				return Value;
			return Default;
		}

		bool Bool(const TCHAR* Key, bool Default) const
		{
			bool Value = Default;
			if (bUseSaved) GConfig->GetBool(WorkspaceSection, Key, Value, GEditorPerProjectIni);
			return Value;
		}

		double Number(const TCHAR* Key, double Default, double Min, double Max) const
		{
			double Value = Default;
			if (bUseSaved && GConfig->GetDouble(WorkspaceSection, Key, Value, GEditorPerProjectIni) &&
				FMath::IsFinite(Value) && Value >= Min && Value <= Max)
				return Value;
			return Default;
		}

		FString String(const TCHAR* Key) const
		{
			FString Value;
			if (bUseSaved) GConfig->GetString(WorkspaceSection, Key, Value, GEditorPerProjectIni);
			return Value;
		}

		FName Name(const TCHAR* Key) const
		{
			const FString Value = String(Key);
			return Value.Len() < NAME_SIZE ? FName(*Value) : NAME_None;
		}
	};

	void SaveOrbit(const TCHAR* Prefix, const FGridItemInspectionOrbit& Orbit)
	{
		const FString Key(Prefix);
		GConfig->SetBool(WorkspaceSection, *(Key + TEXT("Ready")), Orbit.bReady, GEditorPerProjectIni);
		if (!Orbit.bReady) return;
		const FQuat Rotation = Orbit.Orientation;
		GConfig->SetDouble(WorkspaceSection, *(Key + TEXT("QX")), Rotation.X, GEditorPerProjectIni);
		GConfig->SetDouble(WorkspaceSection, *(Key + TEXT("QY")), Rotation.Y, GEditorPerProjectIni);
		GConfig->SetDouble(WorkspaceSection, *(Key + TEXT("QZ")), Rotation.Z, GEditorPerProjectIni);
		GConfig->SetDouble(WorkspaceSection, *(Key + TEXT("QW")), Rotation.W, GEditorPerProjectIni);
		GConfig->SetDouble(WorkspaceSection, *(Key + TEXT("Distance")), Orbit.RequestedDistance, GEditorPerProjectIni);
		GConfig->SetDouble(WorkspaceSection, *(Key + TEXT("PanX")), Orbit.PanOffset.X, GEditorPerProjectIni);
		GConfig->SetDouble(WorkspaceSection, *(Key + TEXT("PanY")), Orbit.PanOffset.Y, GEditorPerProjectIni);
	}

	void RestoreOrbit(const FWorkspaceReader& Reader, const TCHAR* Prefix, SGridItemWorkshopViewport& Viewport)
	{
		const FString Key(Prefix);
		if (!Reader.Bool(*(Key + TEXT("Ready")), false) || !Viewport.HasOrbitTarget()) return;
		FGridItemInspectionOrbit Framing = Viewport.GetInspectionOrbit();
		const FQuat Rotation(
			Reader.Number(*(Key + TEXT("QX")), Framing.Orientation.X, -1., 1.),
			Reader.Number(*(Key + TEXT("QY")), Framing.Orientation.Y, -1., 1.),
			Reader.Number(*(Key + TEXT("QZ")), Framing.Orientation.Z, -1., 1.),
			Reader.Number(*(Key + TEXT("QW")), Framing.Orientation.W, -1., 1.));
		if (FMath::Abs(Rotation.SizeSquared() - 1.) > .01) return;
		Framing.Orientation = Rotation.GetNormalized();
		Framing.RequestedDistance = Reader.Number(*(Key + TEXT("Distance")), Framing.RequestedDistance, UE_SMALL_NUMBER, 1.e8);
		Framing.PanOffset.X = Reader.Number(*(Key + TEXT("PanX")), 0., -1.e8, 1.e8);
		Framing.PanOffset.Y = Reader.Number(*(Key + TEXT("PanY")), 0., -1.e8, 1.e8);
		Viewport.RestoreInspectionFraming(Framing);
	}

	int32 RestoreVariant(const FWorkspaceReader& Reader, const TCHAR* Key, const TArray<FSoftObjectPath>& Paths)
	{
		const FString Saved = Reader.String(Key);
		const int32 Index = Paths.IndexOfByPredicate([&Saved](const FSoftObjectPath& Path)
		{
			return !Path.IsNull() && Path.ToString() == Saved;
		});
		if (Index != INDEX_NONE) return Index + 1;
		const int32 First = Paths.IndexOfByPredicate([](const FSoftObjectPath& Path) { return !Path.IsNull(); });
		return First == INDEX_NONE ? 1 : First + 1;
	}

	void SaveVariant(const TCHAR* Key, const TArray<FSoftObjectPath>& Paths, int32 OneBasedIndex)
	{
		const FString Value = Paths.IsValidIndex(OneBasedIndex - 1) ? Paths[OneBasedIndex - 1].ToString() : FString();
		GConfig->SetString(WorkspaceSection, Key, *Value, GEditorPerProjectIni);
	}

	bool IsProjectAsset(const UObject* Object)
	{
		return IsValid(Object) && Object->GetOutermost()->GetName().StartsWith(TEXT("/Game/"));
	}
}

TSharedRef<SWidget> SGridItemWorkshop::MakeWorkshopSection(FName Id, const FText& Title, const FLinearColor& Color,
	const TSharedRef<SWidget>& Content, bool bCollapsed)
{
	TSharedRef<SExpandableArea> Area = SNew(SExpandableArea)
		.InitiallyCollapsed(bCollapsed)
		.HeaderContent()
		[
			SNew(STextBlock).Text(Title).Font(FAppStyle::GetFontStyle("BoldFont")).ColorAndOpacity(FSlateColor(Color))
		]
		.BodyContent()[Content];
	WorkspaceAreas.Add(Id, Area);
	WorkspaceAreaDefaults.Add(Id, !bCollapsed);
	return Area;
}

void SGridItemWorkshop::Construct(const FArguments&)
{
	SAssignNew(PreviewViewport, SGridItemWorkshopViewport);
	ChildSlot
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(6)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1)
			[
				SNew(STextBlock).Text(LOCTEXT("Title", "Grimrock — Atelier d'objets | Essais et édition contrôlée"))
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SButton).Text(LOCTEXT("ExportTrial", "Exporter les essais"))
				.IsEnabled(this, &SGridItemWorkshop::CanExportReport)
				.OnClicked(this, &SGridItemWorkshop::ExportReport)
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SButton).Text(LOCTEXT("Refresh", "Actualiser les assets"))
				.OnClicked_Lambda([this]() { RefreshRegistry(); return FReply::Handled(); })
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SButton).Text(LOCTEXT("ResetWorkspace", "Réinitialiser l'espace de travail"))
				.IsEnabled_Lambda([]() { return GEditor && !GEditor->PlayWorld; })
				.OnClicked(this, &SGridItemWorkshop::ResetWorkspace)
			]
		]
		+ SVerticalBox::Slot().FillHeight(1)
		[
			SAssignNew(WorkspaceSplitter, SSplitter)
			+ SSplitter::Slot().Value(DefaultPanelWeights[0])
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(4)
				[
					SAssignNew(WorkspaceSearch, SSearchBox).HintText(LOCTEXT("Search", "Nom, ItemId ou ARMXXX"))
					.OnTextChanged_Lambda([this](const FText& Text) { Search = Text.ToString(); RefreshList(); })
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(4)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1)
					[
						SNew(SButton).Text(LOCTEXT("All", "Tous"))
						.OnClicked_Lambda([this]() { Filter = EGridWorkshopFilter::All; RefreshList(); return FReply::Handled(); })
					]
					+ SHorizontalBox::Slot().FillWidth(1)
					[
						SNew(SButton).Text(LOCTEXT("Arms", "ARM"))
						.OnClicked_Lambda([this]() { Filter = EGridWorkshopFilter::Armaments; RefreshList(); return FReply::Handled(); })
					]
					+ SHorizontalBox::Slot().FillWidth(1)
					[
						SNew(SButton).Text(LOCTEXT("Equipment", "Équip."))
						.OnClicked_Lambda([this]() { Filter = EGridWorkshopFilter::Equipment; RefreshList(); return FReply::Handled(); })
					]
					+ SHorizontalBox::Slot().FillWidth(1)
					[
						SNew(SButton).Text(LOCTEXT("Other", "Autres"))
						.OnClicked_Lambda([this]() { Filter = EGridWorkshopFilter::Other; RefreshList(); return FReply::Handled(); })
					]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(4)
				[
					MakeSortControls()
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(4)
				[
					SNew(STextBlock).Text_Lambda([this]() {
						return FText::Format(LOCTEXT("Count", "{0} / {1} objets"), FText::AsNumber(Filtered.Num()), FText::AsNumber(Session.GetEntries().Num()));
					})
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(4)
				[
					SNew(STextBlock).AutoWrapText(true).Text_Lambda([this]()
					{
						return ArtProgress.IsReady() ? FText::Format(LOCTEXT("ArtTotal", "Artistique : {0}/{1} ARM acceptées{2}"),
							FText::AsNumber(ArtProgress.Accepted()), FText::AsNumber(ArtProgress.Total()),
							ArtProgress.IsDirty() ? LOCTEXT("ArtDraft", " — brouillon") : FText::GetEmpty())
							: LOCTEXT("ArtUnavailable", "Suivi artistique indisponible");
					})
				]
				+ SVerticalBox::Slot().FillHeight(1)
				[
					SAssignNew(ItemList, SListView<TSharedPtr<FGridWorkshopEntry>>)
					.ListItemsSource(&Filtered).SelectionMode(ESelectionMode::Single)
					.OnGenerateRow(this, &SGridItemWorkshop::MakeItemRow)
					.OnSelectionChanged(this, &SGridItemWorkshop::OnSelection)
				]
			]
			+ SSplitter::Slot().Value(DefaultPanelWeights[1])
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(4)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1)
					[
						SNew(SButton).Text(LOCTEXT("Frame", "Recentrer"))
						.OnClicked_Lambda([this]() { PreviewViewport->Frame(); return FReply::Handled(); })
					]
					+ SHorizontalBox::Slot().FillWidth(1)
					[
						SNew(SButton).Text(LOCTEXT("Front", "Face (+X)"))
						.OnClicked_Lambda([this]() { PreviewViewport->Frame(FRotator(0, 180, 0)); return FReply::Handled(); })
					]
					+ SHorizontalBox::Slot().FillWidth(1)
					[
						SNew(SButton).Text(LOCTEXT("Side", "Profil (+Y)"))
						.OnClicked_Lambda([this]() { PreviewViewport->Frame(FRotator(0, -90, 0)); return FReply::Handled(); })
					]
					+ SHorizontalBox::Slot().FillWidth(1)
					[
						SNew(SButton).Text(LOCTEXT("Back", "Dos (-X)"))
						.OnClicked_Lambda([this]() { PreviewViewport->Frame(FRotator::ZeroRotator); return FReply::Handled(); })
					]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(4)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth()
					[
						SNew(SButton)
						.IsEnabled_Lambda([this]() { return Session.GetView().HasLevel(); })
						.Text_Lambda([this]() { return bShowComparison ? LOCTEXT("SingleView", "Vue simple") : LOCTEXT("CompareAB", "Comparer A/B"); })
						.OnClicked_Lambda([this]() { ToggleComparison(); return FReply::Handled(); })
					]
					+ SHorizontalBox::Slot().AutoWidth().Padding(8, 0)
					[
						SNew(SCheckBox)
						.Visibility_Lambda([this]() { return bShowComparison ? EVisibility::Visible : EVisibility::Collapsed; })
						.IsChecked_Lambda([this]() { return bSynchronizeViews ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
						.OnCheckStateChanged_Lambda([this](ECheckBoxState State) { bSynchronizeViews = State == ECheckBoxState::Checked; LinkViews(); })
						[
							SNew(STextBlock).Text(LOCTEXT("LinkViews", "Synchroniser les vues"))
						]
					]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(4)
				[
					MakeContextControls()
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(4)
				[
					MakePrestigeControls()
				]
				+ SVerticalBox::Slot().FillHeight(1)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1)
					[
						MakePreviewPane(PreviewViewport.ToSharedRef(), false)
					]
					+ SHorizontalBox::Slot().FillWidth(1)
					[
						SAssignNew(ComparisonHost, SBox)
						.Visibility_Lambda([this]() { return bShowComparison ? EVisibility::Visible : EVisibility::Collapsed; })
					]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(6)
				[
					SNew(STextBlock).AutoWrapText(true)
					.Text(LOCTEXT("Navigation", "Clic gauche : rotation 360° · Clic droit ou milieu : déplacement · Molette : zoom de détail · Recentrer : vue initiale"))
				]
			]
			+ SSplitter::Slot().Value(DefaultPanelWeights[2])
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(6)
				[
					SNew(STextBlock).AutoWrapText(true)
					.Font(FAppStyle::GetFontStyle("BoldFont")).ColorAndOpacity(FSlateColor(IdentityColor))
					.Text_Lambda([this]()
					{
						const auto& View = Session.GetView();
						if (!View.IsValid()) return LOCTEXT("NoWorkshopIdentity", "Aucun objet résolu");
						return View.HasLevel()
							? FText::Format(LOCTEXT("WorkshopARMIdentity", "{0} — {1} N{2}"),
								View.Item.DisplayName, FText::FromName(View.Item.ArchetypeId), FText::AsNumber(View.Item.ItemLevel))
							: View.Item.DisplayName;
					})
				]
				+ SVerticalBox::Slot().FillHeight(1.f).Padding(6)
				[
					SNew(SScrollBox)
					+ SScrollBox::Slot()
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)
						[
							MakeWorkshopSection(FName(TEXT("ArtProgressSection")), LOCTEXT("ArtProgressSection", "Production artistique"), FinishColor, MakeArtProgressControls())
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)
						[
							MakeWorkshopSection(FName(TEXT("DetailsSection")), LOCTEXT("DetailsSection", "Identité, propriétés et matériaux"), IdentityColor,
								SNew(SVerticalBox)
								+ SVerticalBox::Slot().AutoHeight()
								[
									SNew(STextBlock).AutoWrapText(true).Text_Lambda([this]() { return DetailsText; })
								]
								+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)
								[
									SAssignNew(DetailsNativeHost, SBox)
								]
								+ SVerticalBox::Slot().AutoHeight().Padding(0, 8)
								[
									SNew(STextBlock).AutoWrapText(true)
									.Visibility_Lambda([this]() { return bShowComparison ? EVisibility::Visible : EVisibility::Collapsed; })
									.Text_Lambda([this]() { return ComparisonDetails; })
								])
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)
						[
							MakeWorkshopSection(FName(TEXT("FinishSection")), LOCTEXT("FinishSection", "Finitions — essais locaux"), FinishColor, MakeFinishTrialControls())
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)
						[
							MakeMediaControls()
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)
						[
							MakeWorkshopSection(FName(TEXT("ReportSection")), LOCTEXT("ReportSection", "Observations et export"), IdentityColor, MakeReportControls())
						]
					]
				]
			]
		]
	];

	ChangedHandle = FCoreUObjectDelegates::OnObjectPropertyChanged.AddSP(this, &SGridItemWorkshop::OnAssetChanged);
	TransactedHandle = FCoreUObjectDelegates::OnObjectTransacted.AddSP(this, &SGridItemWorkshop::OnAssetTransacted);
	BeginPIEHandle = FEditorDelegates::BeginPIE.AddSP(this, &SGridItemWorkshop::OnBeginPIE);
	FString ArtError;
	if (!ArtProgress.Reload(ArtError)) ArtStatus = FText::FromString(ArtError);
	RefreshRegistry(true);
	RefreshArtProgressControls();
}

SGridItemWorkshop::~SGridItemWorkshop()
{
	SaveWorkspace();
	StopMedia();
	FEditorDelegates::BeginPIE.Remove(BeginPIEHandle);
	FCoreUObjectDelegates::OnObjectPropertyChanged.Remove(ChangedHandle);
	FCoreUObjectDelegates::OnObjectTransacted.Remove(TransactedHandle);
}

void SGridItemWorkshop::Tick(const FGeometry& Geometry, double Time, float Delta)
{
	SCompoundWidget::Tick(Geometry, Time, Delta);
	if (MediaAudio.IsValid() && !MediaAudio->IsPlaying())
	{
		MediaAudio.Reset();
	}
	if (ImpactVoice.IsValid() && !ImpactVoice->IsPlaying())
	{
		ImpactVoice.Reset();
	}
	if (bRefreshPending)
	{
		RefreshRegistry();
	}
	if (PendingLevel != INDEX_NONE)
	{
		const int32 Level = PendingLevel;
		PendingLevel = INDEX_NONE;
		if (Session.GetSelectedLevel() != Level)
		{
			Session.SelectLevel(Level);
			RefreshSelection(false);
		}
	}
	const bool bWasRunning = StrikeClock.bRunning || DualClock.bRunning || ProjectileClock.bRunning;
	const float Step = Playback.Step(Delta);
	AdvanceStrike(Step);
	AdvanceProjectile(Step);
	AdvanceDual(Step);
	if (OffAttackVoice.IsValid() && !OffAttackVoice->IsPlaying()) OffAttackVoice.Reset();
	if (OffImpactVoice.IsValid() && !OffImpactVoice->IsPlaying()) OffImpactVoice.Reset();
	if (!bWasRunning) AdvanceRepeat(Delta);
	if (PendingComparisonLevel != INDEX_NONE)
	{
		const int32 Level = PendingComparisonLevel;
		PendingComparisonLevel = INDEX_NONE;
		if (bShowComparison && ComparisonLevel != Level)
		{
			ComparisonLevel = Level;
			RefreshComparison(false);
		}
	}
}

TSharedRef<SWidget> SGridItemWorkshop::MakePreviewPane(const TSharedRef<SGridItemWorkshopViewport>& Viewport, bool bComparison)
{
	const auto GetLevel = [this, bComparison]()
	{
		const int32 Pending = bComparison ? PendingComparisonLevel : PendingLevel;
		return Pending == INDEX_NONE ? (bComparison ? ComparisonLevel : Session.GetSelectedLevel()) : Pending;
	};
	const auto Queue = [this, bComparison](int32 Level)
	{
		if (bComparison)
		{
			QueueComparisonLevel(Level);
		}
		else
		{
			QueueLevel(Level);
		}
	};
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(STextBlock)
			.Visibility_Lambda([this]() { return bShowComparison ? EVisibility::Visible : EVisibility::Collapsed; })
			.Text(bComparison ? LOCTEXT("ViewB", "B") : LOCTEXT("ViewA", "A"))
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(4, 1)
		[
			SNew(SCheckBox)
			.Visibility_Lambda([this]() { return CanTryPrestige() ? EVisibility::Visible : EVisibility::Collapsed; })
			.IsChecked_Lambda([this, bComparison]() { return (bComparison ? bShowPrestigeB : bShowPrestigeA) ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
			.OnCheckStateChanged_Lambda([this, bComparison](ECheckBoxState State)
			{
				(bComparison ? bShowPrestigeB : bShowPrestigeA) = State == ECheckBoxState::Checked;
				RefreshPrestigeTrial();
			})
			[
				SNew(STextBlock).Text_Lambda([this, bComparison, GetLevel]()
				{
					const float Strength = GridItemLevel::IsArmament(GetLevel()) && (bComparison ? bShowPrestigeB : bShowPrestigeA)
						? PrestigeTrialN5 * GridItemLevel::Progress(GetLevel()) : 0.f;
					return FText::Format(LOCTEXT("PrestigePane", "Aura de prestige : {0} %"), FText::AsNumber(FMath::RoundToInt(Strength * 100.f)));
				})
			]
		]
		+ SVerticalBox::Slot().FillHeight(1)
		[
			SNew(SOverlay)
			+ SOverlay::Slot()
			[
				Viewport
			]
			+ SOverlay::Slot()
			[
				SNew(SGridItemWorkshopOrbitInput).PreviewViewport(Viewport).Visibility(EVisibility::Visible)
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(4)
		[
			SNew(SHorizontalBox)
			.Visibility_Lambda([this]() { return Session.GetView().HasLevel() ? EVisibility::Visible : EVisibility::Collapsed; })
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SButton).Text(LOCTEXT("Previous", "−"))
				.OnClicked_Lambda([GetLevel, Queue]() { Queue(GetLevel() - 1); return FReply::Handled(); })
			]
			+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center).Padding(6, 0)
			[
				SNew(SSlider).StepSize(1.0f / (GridItemLevel::MaxArmament - 1))
				.Value_Lambda([GetLevel]() { return GridItemLevel::Progress(FMath::Clamp(GetLevel(), 1, GridItemLevel::MaxArmament)); })
				.OnValueChanged_Lambda([Queue](float Value) { Queue(1 + FMath::RoundToInt(Value * (GridItemLevel::MaxArmament - 1))); })
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6, 0)
			[
				SNew(STextBlock).Text_Lambda([GetLevel]() { return FText::Format(LOCTEXT("Level", "N{0}"), FText::AsNumber(GetLevel())); })
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SButton).Text(LOCTEXT("Next", "+"))
				.OnClicked_Lambda([GetLevel, Queue]() { Queue(GetLevel() + 1); return FReply::Handled(); })
			]
		];
}

TSharedRef<SWidget> SGridItemWorkshop::MakeContextControls()
{
	const TSharedRef<SHorizontalBox> ContextRow = SNew(SHorizontalBox);
	const TSharedRef<SHorizontalBox> LightingRow = SNew(SHorizontalBox);
	const TPair<EGridWorkshopContext, FText> Contexts[] = {
		{EGridWorkshopContext::Examination, LOCTEXT("ContextExam", "Examen")},
		{EGridWorkshopContext::Floor, LOCTEXT("ContextFloor", "Sol")},
		{EGridWorkshopContext::Decor, LOCTEXT("ContextDecor", "Décor")},
		{EGridWorkshopContext::Held, LOCTEXT("ContextHeld", "Main (mesh)")},
		{EGridWorkshopContext::Flight, LOCTEXT("ContextFlight", "Vol (pose)")},
	};
	for (const auto& Entry : Contexts)
	{
		const EGridWorkshopContext Value = Entry.Key;
		const FText Label = Entry.Value;
		ContextRow->AddSlot().FillWidth(1)
		[
			SNew(SButton).Text(Label)
			.IsEnabled_Lambda([this, Value]() { return Value != Context && (Value == EGridWorkshopContext::Examination || FGridWorkshopContext::CanShow(Session.GetView(), Value)); })
			.OnClicked_Lambda([this, Value]() { SetContext(Value); return FReply::Handled(); })
		];
	}
	const TPair<EGridWorkshopLighting, FText> Lights[] = {
		{EGridWorkshopLighting::Studio, LOCTEXT("LightStudio", "Studio")},
		{EGridWorkshopLighting::Torch, LOCTEXT("LightTorch", "Torche")},
		{EGridWorkshopLighting::Dungeon, LOCTEXT("LightDungeon", "Donjon")},
	};
	for (const auto& Entry : Lights)
	{
		const EGridWorkshopLighting Value = Entry.Key;
		LightingRow->AddSlot().FillWidth(1)
		[
			SNew(SButton).Text(Entry.Value)
			.IsEnabled_Lambda([this, Value]() { return Value != Lighting; })
			.OnClicked_Lambda([this, Value]() { SetLighting(Value); return FReply::Handled(); })
		];
	}
	return SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight()[ContextRow] +
		SVerticalBox::Slot().AutoHeight().Padding(0, 3)[SNew(SHorizontalBox) + SHorizontalBox::Slot().FillWidth(1)[LightingRow] +
			SHorizontalBox::Slot().AutoWidth().Padding(8, 0)[SNew(SCheckBox)
					.IsChecked_Lambda(
						[this]()
						{
							return bTechnicalView ? ECheckBoxState::Checked : ECheckBoxState::Unchecked;
						})
					.OnCheckStateChanged_Lambda(
						[this](ECheckBoxState State)
						{
							bTechnicalView = State == ECheckBoxState::Checked;
							UpdateContactPreview();
						})[SNew(STextBlock).Text(FUILocalizationText::Get(TEXT("Workshop.Authoring.Technical")))]]];
}

void SGridItemWorkshop::UpdateContactPreview()
{
	if (!PreviewViewport.IsValid())
		return;
	PreviewViewport->SetTechnicalView(bTechnicalView);
	if (bTechnicalView && PreviewResult == EGridItemPreviewResult::Ready && TimedPlayback == ETimedPlayback::None)
	{
		auto Settings = ContactSettings;
		Settings.bShowTarget = false;
		PreviewViewport->PrepareStrikeContact(Settings);
	}
}

void SGridItemWorkshop::SetContext(EGridWorkshopContext NewContext)
{
	Context = NewContext;
	RefreshSelection(false);
	RefreshComparison(false);
}

void SGridItemWorkshop::SetLighting(EGridWorkshopLighting NewLighting)
{
	Lighting = NewLighting;
	PreviewViewport->SetLighting(Lighting);
	if (ComparisonViewport.IsValid())
	{
		ComparisonViewport->SetLighting(Lighting);
	}
}

void SGridItemWorkshop::ToggleComparison()
{
	bShowComparison = !bShowComparison && Session.GetView().HasLevel();
	if (bShowComparison)
	{
		SAssignNew(ComparisonViewport, SGridItemWorkshopViewport);
		ComparisonViewport->SetLighting(Lighting);
		ComparisonHost->SetContent(MakePreviewPane(ComparisonViewport.ToSharedRef(), true));
		RefreshComparison(true);
	}
	else
	{
		PendingComparisonLevel = INDEX_NONE;
		ComparisonHost->SetContent(SNullWidget::NullWidget);
		ComparisonViewport.Reset();
		ComparisonDetails = FText::GetEmpty();
	}
	LinkViews();
}

void SGridItemWorkshop::LinkViews()
{
	const bool bLink = bShowComparison && bSynchronizeViews && ComparisonViewport.IsValid();
	PreviewViewport->SetLinkedViewport(bLink ? ComparisonViewport : nullptr);
	if (ComparisonViewport.IsValid())
	{
		ComparisonViewport->SetLinkedViewport(bLink ? PreviewViewport : nullptr);
		if (bLink)
		{
			ComparisonViewport->MatchFraming(*PreviewViewport);
		}
	}
}

void SGridItemWorkshop::RefreshComparison(bool bRecenter)
{
	if (!bShowComparison || !ComparisonViewport.IsValid())
	{
		return;
	}
	if (!Session.GetView().HasLevel())
	{
		ToggleComparison();
		return;
	}
	FGridItemInspectionView ComparisonView;
	Session.ResolveComparison(ComparisonLevel, ComparisonView);
	ComparisonView = ProjectPrestige(ComparisonView, true);
	const EGridItemPreviewResult Result = ComparisonViewport->Display(ComparisonView, bRecenter, Context);
	if (bSynchronizeViews)
	{
		ComparisonViewport->MatchFraming(*PreviewViewport);
	}
	ComparisonDetails = FText::Format(LOCTEXT("DetailsB", "B — {0}"), BuildDetails(ComparisonView, *ComparisonViewport, Result));
}

void SGridItemWorkshop::QueueComparisonLevel(int32 Level)
{
	if (bShowComparison && Session.GetView().HasLevel())
	{
		PendingComparisonLevel = FMath::Clamp(Level, 1, GridItemLevel::MaxArmament);
	}
}


bool SGridItemWorkshop::CanTryPrestige() const
{
	const auto& View = Session.GetView();
	return View.HasLevel() && !View.Item.PhysicalPrestige.System.IsNull() && View.Item.PhysicalPrestige.IsValid() &&
		GEditor && !GEditor->PlayWorld;
}

FGridItemInspectionView SGridItemWorkshop::ProjectPrestige(const FGridItemInspectionView& View, bool bComparison) const
{
	return CanTryPrestige() ? FGridWorkshopPrestigeTrial::Project(View, PrestigeTrialN5, bComparison ? bShowPrestigeB : bShowPrestigeA) : View;
}

void SGridItemWorkshop::SetPrestigeTrial(float Value)
{
	if (CanTryPrestige() && FMath::IsFinite(Value) && Value >= 0.f && Value <= 1.f && PrestigeTrialN5 != Value)
	{
		PrestigeTrialN5 = Value;
		RefreshPrestigeTrial();
	}
}

void SGridItemWorkshop::RefreshPrestigeTrial()
{
	ApplyFinishTrial();
	RefreshComparison(false);
}

TSharedRef<SWidget> SGridItemWorkshop::MakePrestigeControls()
{
	return SNew(SHorizontalBox)
		.Visibility_Lambda([this]() { return CanTryPrestige() ? EVisibility::Visible : EVisibility::Collapsed; })
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(STextBlock).Text(LOCTEXT("PrestigeTrialTitle", "Aura : essai local N5 (0–1)"))
		]
		+ SHorizontalBox::Slot().FillWidth(1).Padding(8, 0)
		[
			SNew(SSpinBox<float>).MinValue(0.f).MaxValue(1.f).Delta(.05f)
			.Value_Lambda([this]() { return PrestigeTrialN5; })
			.OnValueCommitted_Lambda([this](float Value, ETextCommit::Type) { SetPrestigeTrial(Value); })
			.OnEndSliderMovement_Lambda([this](float Value) { SetPrestigeTrial(Value); })
		]
		+ SHorizontalBox::Slot().AutoWidth()
		[
			SNew(SButton).Text(LOCTEXT("PrestigeCanonical", "Référence catalogue"))
			.OnClicked_Lambda([this]()
			{
				bShowPrestigeA = bShowPrestigeB = true;
				PrestigeTrialN5 = Session.GetView().Item.PhysicalPrestige.StrengthN5;
				RefreshPrestigeTrial();
				return FReply::Handled();
			})
		]
		+ SHorizontalBox::Slot().AutoWidth().Padding(4, 0)
		[
			SNew(SButton).Text(LOCTEXT("PrestigeFull", "Essai 100 %"))
			.OnClicked_Lambda([this]()
			{
				bShowPrestigeA = bShowPrestigeB = true;
				PrestigeTrialN5 = 1.f;
				RefreshPrestigeTrial();
				return FReply::Handled();
			})
		];
}

bool SGridItemWorkshop::CanTryFinish(EGridWorkshopFinishField Field) const
{
	return Context == EGridWorkshopContext::Examination && PreviewResult == EGridItemPreviewResult::Ready &&
		GEditor && !GEditor->PlayWorld && FinishTrial.Matches(Session.GetView()) && FinishTrial.Supports(Field);
}

FText SGridItemWorkshop::FinishTrialDetails(EGridWorkshopFinishField Field) const
{
	if (!FinishTrial.Supports(Field)) return LOCTEXT("TrialUnwired", "Non raccordé — édition native uniquement.");
	const FGridWeaponFinish& Finish = Session.GetView().Item.WeaponFinish;
	UStaticMeshComponent* Mesh = PreviewViewport.IsValid() ? PreviewViewport->GetMesh() : nullptr;
	const int32 Slot = Mesh ? Mesh->GetMaterialIndex(Finish.ProgressionMaterialSlot) : INDEX_NONE;
	UMaterialInterface* Material = Mesh && Slot >= 0 && Slot < Mesh->GetNumMaterials() ? Mesh->GetMaterial(Slot) : nullptr;
	float Value = 0.f;
	FString Effective = TEXT("indisponible");
	if (UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(Material))
	{
		if (MID->GetScalarParameterValue(FMaterialParameterInfo(FGridWorkshopFinishTrial::Parameter(Field)), Value))
			Effective = FString::Printf(TEXT("%.3f (MID)"), Value);
	}
	else if (Material && Mesh->GetStaticMesh() && Material == Mesh->GetStaticMesh()->GetMaterial(Slot))
	{
		Effective = TEXT("matériau original");
	}
	return FText::FromString(FString::Printf(TEXT("Source %.3f | Proposition %.3f | Appliqué : %s"),
		FinishTrial.OriginalValue(Field), FinishTrial.ProposedValue(Field), *Effective));
}

void SGridItemWorkshop::SetFinishTrial(EGridWorkshopFinishField Field, float Value)
{
	if (CanTryFinish(Field) && FinishTrial.ProposedValue(Field) != Value && FinishTrial.Set(Field, Value))
		ApplyFinishTrial();
}

void SGridItemWorkshop::ApplyFinishTrial()
{
	StopMedia();
	if (!PreviewViewport.IsValid()) return;
	const FGridItemInspectionView Projected = ProjectPrestige(FinishTrial.Project(Session.GetView()), false);
	PreviewResult = PreviewViewport->Display(Projected, false, Context);
	DetailsText = BuildDetails(Session.GetView(), *PreviewViewport, PreviewResult);
	if (bShowComparison && bSynchronizeViews && ComparisonViewport.IsValid())
		ComparisonViewport->MatchFraming(*PreviewViewport);
}

TSharedRef<SWidget> SGridItemWorkshop::MakeFinishTrialControls()
{
	const auto Row = [this](EGridWorkshopFinishField Field, const FText& Label) -> TSharedRef<SWidget>
	{
		return SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(STextBlock).Text(Label)
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1)
				[
					SNew(SSpinBox<float>)
					.MinValue(FGridWorkshopFinishTrial::Min(Field)).MaxValue(FGridWorkshopFinishTrial::Max(Field))
					.Delta(.01f)
					.Value_Lambda([this, Field]() { return FinishTrial.ProposedValue(Field); })
					.IsEnabled_Lambda([this, Field]() { return CanTryFinish(Field); })
					.OnValueCommitted_Lambda([this, Field](float V, ETextCommit::Type) { SetFinishTrial(Field, V); })
					.OnEndSliderMovement_Lambda([this, Field](float V) { SetFinishTrial(Field, V); })
				]
				+ SHorizontalBox::Slot().AutoWidth()
				[
					SNew(SButton).Text(LOCTEXT("ResetTrialField", "Reset"))
					.IsEnabled_Lambda([this, Field]() { return CanTryFinish(Field) && FinishTrial.ProposedValue(Field) != FinishTrial.OriginalValue(Field); })
					.OnClicked_Lambda([this, Field]() { FinishTrial.Reset(Field); ApplyFinishTrial(); return FReply::Handled(); })
				]
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(STextBlock).AutoWrapText(true).Text_Lambda([this, Field]() { return FinishTrialDetails(Field); })
			];
	};
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(STextBlock).AutoWrapText(true).Text(LOCTEXT("FinishTrialTitle", "Essais de finition — vue A, contexte Examen"))
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(STextBlock).AutoWrapText(true).Text_Lambda([this]()
			{
				const auto& Finish = Session.GetView().Item.WeaponFinish;
				return FText::FromString(FString::Printf(TEXT("%s | Slot %s\nValeurs résolues au niveau courant, pas endpoints N5. %s"),
					*Finish.ProgressionMaterial.ToSoftObjectPath().ToString(), *Finish.ProgressionMaterialSlot.ToString(),
					FinishTrial.IsActive() ? TEXT("ESSAI LOCAL ACTIF — aucun asset modifié") : TEXT("Référence canonique")));
			})
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)
		[
			MakeNativeOpenRow(LOCTEXT("OpenFinishProfile", "Progression N1–N5 — profil visuel"),
				[this]() { return NativeVisualCataloguePath(); },
				[this]() { return NativeVisualProfileLabel(); }, [this]() { return NativeVisualFocus(true); })
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)
		[
			MakeNativeOpenRow(LOCTEXT("OpenFinishMaterial", "Matériau de progression"),
				[this]() { return Session.GetView().IsValid() ? Session.GetView().Item.WeaponFinish.ProgressionMaterial.ToSoftObjectPath() : FSoftObjectPath(); })
		]
		+ SVerticalBox::Slot().AutoHeight()[Row(EGridWorkshopFinishField::BladeRoughness, LOCTEXT("TrialRoughness", "Delta rugosité lame [-0,5 ; +0,5]"))]
		+ SVerticalBox::Slot().AutoHeight()[Row(EGridWorkshopFinishField::Engraving, LOCTEXT("TrialEngraving", "Accentuation gravures (×1–2)"))]
		+ SVerticalBox::Slot().AutoHeight()[Row(EGridWorkshopFinishField::Gold, LOCTEXT("TrialGold", "Dorure (0–1)"))]
		+ SVerticalBox::Slot().AutoHeight()[Row(EGridWorkshopFinishField::Guard, LOCTEXT("TrialGuardFinish", "Finition garde (0–1)"))]
		+ SVerticalBox::Slot().AutoHeight()[Row(EGridWorkshopFinishField::Grip, LOCTEXT("TrialGripFinish", "Finition poignée (0–1)"))]
		+ SVerticalBox::Slot().AutoHeight()[Row(EGridWorkshopFinishField::Pommel, LOCTEXT("TrialPommelFinish", "Finition pommeau (0–1)"))]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SButton).Text(LOCTEXT("ResetAllFinishTrials", "Restaurer toutes les finitions"))
			.IsEnabled_Lambda([this]() { return FinishTrial.IsActive() && GEditor && !GEditor->PlayWorld; })
			.OnClicked_Lambda([this]() { FinishTrial.ResetAll(); ApplyFinishTrial(); return FReply::Handled(); })
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 6)
		[
			MakeTransferControls(EGridWorkshopTransfer::Finish)
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SButton).Text(LOCTEXT("TrialReferenceB", "B = référence au même niveau"))
			.IsEnabled_Lambda([this]() { return Session.GetView().HasLevel() && Context == EGridWorkshopContext::Examination; })
			.OnClicked_Lambda([this]()
			{
				PendingComparisonLevel = INDEX_NONE;
				ComparisonLevel = Session.GetSelectedLevel();
				if (!bShowComparison) ToggleComparison();
				else RefreshComparison(false);
				return FReply::Handled();
			})
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(STextBlock).AutoWrapText(true).Text(LOCTEXT("FinishTrialHint", "Valider la saisie ou relâcher le curseur pour voir l'essai. Changer d'objet, niveau, contexte ou actualiser restaure la référence. Les autres matériaux restent en édition native."))
		];
}

TSharedRef<SWidget> SGridItemWorkshop::MakeContactControls()
{
	const auto Field = [this](const FText& Label, float FGridWorkshopContactSettings::* Member, float Min, float Max) -> TSharedRef<SWidget>
	{
		return SNew(SHorizontalBox) + SHorizontalBox::Slot().FillWidth(1)[SNew(STextBlock).Text(Label)] +
			SHorizontalBox::Slot().FillWidth(1)[SNew(SSpinBox<float>)
					.MinValue(Min)
					.MaxValue(Max)
					.Value_Lambda(
						[this, Member]()
						{
							return ContactSettings.*Member;
						})
					.OnValueChanged_Lambda(
						[this, Member](float V)
						{
							StopMedia();
							ContactSettings.*Member = V;
							UpdateContactPreview();
						})];
	};
	return SNew(SVerticalBox) +
		SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).AutoWrapText(true).Text(FUILocalizationText::Get(TEXT("Workshop.Authoring.ExperimentalTarget")))] +
		SVerticalBox::Slot().AutoHeight()[Field(LOCTEXT("ContactX", "Décalage X"), &FGridWorkshopContactSettings::OffsetX, -2000.f, 2000.f)] +
		SVerticalBox::Slot().AutoHeight()[Field(LOCTEXT("ContactY", "Décalage Y"), &FGridWorkshopContactSettings::OffsetY, -2000.f, 2000.f)] +
		SVerticalBox::Slot().AutoHeight()[Field(LOCTEXT("ContactZ", "Décalage Z"), &FGridWorkshopContactSettings::OffsetZ, -2000.f, 2000.f)] +
		SVerticalBox::Slot().AutoHeight()[Field(LOCTEXT("ContactYaw", "Normale lacet"), &FGridWorkshopContactSettings::NormalYaw, -180.f, 180.f)] +
		SVerticalBox::Slot().AutoHeight()[Field(LOCTEXT("ContactPitch", "Normale tangage"), &FGridWorkshopContactSettings::NormalPitch, -90.f, 90.f)] +
		SVerticalBox::Slot().AutoHeight()[Field(LOCTEXT("FlightDistance", "Vol cm (0 = auto)"), &FGridWorkshopContactSettings::FlightDistanceCm, 0.f, 2000.f)] +
		SVerticalBox::Slot().AutoHeight()[SNew(SCheckBox)
				.IsChecked_Lambda(
					[this]()
					{
						return ContactSettings.bShowTarget ? ECheckBoxState::Checked : ECheckBoxState::Unchecked;
					})
				.OnCheckStateChanged_Lambda(
					[this](ECheckBoxState State)
					{
						StopMedia();
						ContactSettings.bShowTarget = State == ECheckBoxState::Checked;
						UpdateContactPreview();
					})[SNew(STextBlock).Text(LOCTEXT("ShowContactTarget", "Afficher la cible et sa normale"))]] +
		SVerticalBox::Slot().AutoHeight()[SNew(SButton)
				.Text(LOCTEXT("ResetContact", "Réinitialiser la cible"))
				.OnClicked_Lambda(
					[this]()
					{
						StopMedia();
						ContactSettings = FGridWorkshopContactSettings();
						UpdateContactPreview();
						return FReply::Handled();
					})] +
		SVerticalBox::Slot().AutoHeight()[SNew(STextBlock)
				.AutoWrapText(true)
				.Text(LOCTEXT("ContactHint", "Surface : audio de frappe uniquement ; collision projectile générique. Dézoomer pour les grandes distances."))];
}

TSharedRef<SWidget> SGridItemWorkshop::MakeDualControls()
{
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(STextBlock).AutoWrapText(true).Text(LOCTEXT("DualTitle", "Double frappe — main principale = objet sélectionné"))
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(STextBlock).Text(LOCTEXT("DualOffLevel", "Niveau de la main secondaire"))
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SSpinBox<int32>).MinValue(1).MaxValue(GridItemLevel::MaxArmament)
			.Value_Lambda([this]() { return OffLevel; })
			.OnValueChanged_Lambda([this](int32 V) { StopMedia(); OffLevel = V; RefreshDualCandidates(); })
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SAssignNew(DualCombo, SComboBox<TSharedPtr<FGridWorkshopEntry>>)
			.OptionsSource(&DualCandidates)
			.OnGenerateWidget_Lambda([](TSharedPtr<FGridWorkshopEntry> Entry) -> TSharedRef<SWidget>
			{
				return SNew(STextBlock).Text(Entry ? Entry->Name : FText::GetEmpty());
			})
			.OnSelectionChanged_Lambda([this](TSharedPtr<FGridWorkshopEntry> Entry, ESelectInfo::Type)
			{
				StopMedia(); OffId = Entry ? Entry->Id : NAME_None;
			})
			[
				SNew(STextBlock).AutoWrapText(true).Text_Lambda([this]()
				{
					const auto* Entry = DualCandidates.FindByPredicate([this](const auto& Row) { return Row->Id == OffId; });
					return Entry ? (*Entry)->Name : LOCTEXT("DualNoPartner", "Aucune arme secondaire compatible");
				})
			]
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(STextBlock).AutoWrapText(true).Text_Lambda([this]()
			{
				return FText::FromString(FString::Printf(TEXT("Résultat OffHand : %s"),
					!bOffHit ? TEXT("Raté") : bOffCritical ? TEXT("Critique") : TEXT("Touché")));
			})
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1)
			[
				SNew(SButton).Text(LOCTEXT("DualOffHit", "Touché"))
				.OnClicked_Lambda([this]() { StopMedia(); bOffHit = true; bOffCritical = false; return FReply::Handled(); })
			]
			+ SHorizontalBox::Slot().FillWidth(1)
			[
				SNew(SButton).Text(LOCTEXT("DualOffMiss", "Raté"))
				.OnClicked_Lambda([this]() { StopMedia(); bOffHit = false; bOffCritical = false; return FReply::Handled(); })
			]
			+ SHorizontalBox::Slot().FillWidth(1)
			[
				SNew(SButton).Text(LOCTEXT("DualOffCrit", "Critique"))
				.OnClicked_Lambda([this]() { StopMedia(); bOffHit = true; bOffCritical = true; return FReply::Handled(); })
			]
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(STextBlock).AutoWrapText(true).Text(LOCTEXT("DualOffVariants", "Variantes audio OffHand : attaque / impact"))
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1)
			[
				MakeVariantSelector(OffAttackVariant, [this]() { return GetStrikeVariantPaths(true, false, false); })
			]
			+ SHorizontalBox::Slot().FillWidth(1)
			[
				MakeVariantSelector(OffImpactVariant, [this]() { return GetStrikeVariantPaths(true, true, false); })
			]
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			MakeStrikeVFXControls(true)
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SCheckBox).IsEnabled_Lambda([this]() { return bStrikeHit; })
			.IsChecked_Lambda([this]() { return bFirstDefeatsTarget ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
			.OnCheckStateChanged_Lambda([this](ECheckBoxState State) { StopMedia(); bFirstDefeatsTarget = State == ECheckBoxState::Checked; })
			[
				SNew(STextBlock).AutoWrapText(true).Text(LOCTEXT("DualFatal", "Premier coup fatal (scénario)"))
			]
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SButton).Text(LOCTEXT("DualPlay", "Simuler / rejouer la double frappe"))
			.IsEnabled_Lambda([this]() { return !OffId.IsNone() && Context == EGridWorkshopContext::Examination &&
				PreviewResult == EGridItemPreviewResult::Ready && GEditor && !GEditor->PlayWorld; })
			.OnClicked(this, &SGridItemWorkshop::PlayDual)
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(STextBlock).AutoWrapText(true).Text(LOCTEXT("DualHint", "Vue A, contexte Examen. Résultat et variantes MainHand ci-dessus, cadence authorée. Dézoomer pour voir les deux armes."))
		];
}

void SGridItemWorkshop::RefreshDualCandidates()
{
	const FName Previous = OffId;
	if (DualCombo) DualCombo->ClearSelection();
	Session.GetDualCandidates(OffLevel, DualCandidates);
	const auto* Found = DualCandidates.FindByPredicate([Previous](const auto& Entry) { return Entry->Id == Previous; });
	const auto Choice = Found ? *Found : (DualCandidates.IsEmpty() ? TSharedPtr<FGridWorkshopEntry>() : DualCandidates[0]);
	OffId = Choice ? Choice->Id : NAME_None;
	OffAttackVariant = OffImpactVariant = OffAttackVFX = OffImpactVFX = 1;
	if (DualCombo)
	{
		DualCombo->RefreshOptions();
		if (Choice) DualCombo->SetSelectedItem(Choice);
	}
}

TSharedRef<SWidget> SGridItemWorkshop::MakeVariantSelector(int32& Index,
	TFunction<TArray<FSoftObjectPath>()> ReadPaths, bool bShowAssetName)
{
	int32* Selection = &Index;
	return SNew(SComboButton)
		.IsEnabled_Lambda([this]() { return Session.GetView().IsValid() && GEditor && !GEditor->PlayWorld; })
		.OnGetMenuContent_Lambda([this, Selection, ReadPaths]() -> TSharedRef<SWidget>
		{
			const TArray<FSoftObjectPath> Paths = ReadPaths();
			if (Paths.IsEmpty())
			{
				return SNew(STextBlock).Text(LOCTEXT("NoVariantOptions", "Aucune variante configurée pour ce scénario."));
			}
			FMenuBuilder Menu(true, nullptr);
			for (int32 I = 0; I < Paths.Num(); ++I)
			{
				const FSoftObjectPath Path = Paths[I];
				Menu.AddMenuEntry(VariantLabel(I + 1, Path), FText::FromString(Path.ToString()), FSlateIcon(),
					FUIAction(FExecuteAction::CreateLambda([this, Selection, ReadPaths, I, Path]()
					{
						const auto Current = ReadPaths();
						if (GEditor && !GEditor->PlayWorld && Current.IsValidIndex(I) && Current[I] == Path && !Path.IsNull())
						{
							StopMedia();
							*Selection = I + 1;
						}
					}), FCanExecuteAction::CreateLambda([Path]() { return !Path.IsNull(); }),
						FIsActionChecked::CreateLambda([Selection, I]() { return *Selection == I + 1; })),
					NAME_None, EUserInterfaceActionType::RadioButton);
			}
			return Menu.MakeWidget();
		})
		.ButtonContent()
		[
			SNew(STextBlock).AutoWrapText(true).Text_Lambda([Selection, ReadPaths, bShowAssetName]()
			{
				// Only the isolated selector reads its inexpensive current channel on paint.
				// Sequence options resolve the canonical scenario on opening the menu, not every frame.
				if (bShowAssetName)
				{
					const auto Paths = ReadPaths();
					if (Paths.IsEmpty()) return LOCTEXT("NoSelectedVariants", "Non configuré");
					if (Paths.IsValidIndex(*Selection - 1)) return VariantLabel(*Selection, Paths[*Selection - 1]);
					return LOCTEXT("InvalidSelectedVariant", "Choisir une variante");
				}
				return FText::Format(LOCTEXT("ChooseVariantIndex", "Variante {0}"), FText::AsNumber(*Selection));
			})
		];
}

TArray<FSoftObjectPath> SGridItemWorkshop::GetStrikeVariantPaths(bool bOffHand, bool bImpact, bool bVFX) const
{
	FGridWorkshopStrikePlan Plan;
	if (bOffHand)
	{
		FGridAttackResult MainResult;
		MainResult.bHit = bStrikeHit;
		MainResult.bCriticalHit = bStrikeCritical;
		FGridAttackResult OffResult;
		OffResult.bHit = bOffHit;
		OffResult.bCriticalHit = bOffCritical;
		FGridWorkshopDualPlan Dual;
		if (!Session.ResolveDual(OffId, OffLevel, MainResult, OffResult, StrikeSurface, bFirstDefeatsTarget, Dual)) return {};
		const auto* Off = Dual.Strikes.FindByPredicate([](const FGridWorkshopDualStrike& Strike) { return Strike.Hand == EGridEquipmentSlot::OffHand; });
		if (!Off) return {};
		Plan = Off->Strike;
	}
	else if (!SelectedMedia || !Session.ResolveStrike(SelectedMedia->ActionId, bStrikeHit, bStrikeCritical, StrikeSurface, bDelayedStrike, Plan))
	{
		return {};
	}
	return bVFX ? VariantPaths(bImpact ? Plan.ImpactVFX.Systems : Plan.AttackVFX.Systems)
		: VariantPaths(bImpact ? Plan.ImpactAudio().Sounds : Plan.Profile.AttackAudio.Sounds);
}

TArray<FSoftObjectPath> SGridItemWorkshop::GetProjectileVariantPaths(int32 FGridWorkshopProjectileVariants::* Member) const
{
	FGridWorkshopProjectilePlan Plan;
	if (!SelectedMedia || !Session.ResolveProjectile(SelectedMedia->ActionId, ProjectileContactSeconds, bProjectileCollision, Plan)) return {};
	const auto& Cues = Plan.Cues;
	if (Member == &FGridWorkshopProjectileVariants::ReleaseAudio) return VariantPaths(Cues.ReleaseAudio.Sounds);
	if (Member == &FGridWorkshopProjectileVariants::ReleaseVFX) return VariantPaths(Cues.ReleaseVFX.Systems);
	if (Member == &FGridWorkshopProjectileVariants::FlightVFX) return VariantPaths(Plan.FlightVFX.Systems);
	if (Member == &FGridWorkshopProjectileVariants::StopVFX) return VariantPaths(Cues.StopVFX.Systems);
	if (!Plan.bCollision) return {};
	if (Member == &FGridWorkshopProjectileVariants::CollisionAudio) return VariantPaths(Cues.CollisionAudio.Sounds);
	if (Member == &FGridWorkshopProjectileVariants::CollisionVFX) return VariantPaths(Cues.CollisionVFX.Systems);
	return {};
}

TSharedRef<SWidget> SGridItemWorkshop::MakeStrikeVFXControls(bool bOffHand)
{
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(STextBlock).Text(bOffHand ? LOCTEXT("OffVFXVariants", "Variantes Niagara OffHand : attaque / impact")
				: LOCTEXT("MainVFXVariants", "Variantes Niagara MainHand : attaque / impact"))
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1)
			[
				MakeVariantSelector(bOffHand ? OffAttackVFX : StrikeAttackVFX,
					[this, bOffHand]() { return GetStrikeVariantPaths(bOffHand, false, true); })
			]
			+ SHorizontalBox::Slot().FillWidth(1)
			[
				MakeVariantSelector(bOffHand ? OffImpactVFX : StrikeImpactVFX,
					[this, bOffHand]() { return GetStrikeVariantPaths(bOffHand, true, true); })
			]
		];
}

TSharedRef<SWidget> SGridItemWorkshop::MakePlaybackControls()
{
	const auto Channel = [this](const FText& Label, bool FGridWorkshopPlaybackSettings::* Field)
	{
		return SNew(SCheckBox)
			.IsChecked_Lambda([this, Field]() { return Playback.*Field ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
			.OnCheckStateChanged_Lambda([this, Field](ECheckBoxState State)
			{
				StopMedia();
				Playback.*Field = State == ECheckBoxState::Checked;
				if (!Playback.HasChannel()) Playback.*Field = true;
			})
			[SNew(STextBlock).Text(Label)];
	};
	const auto RateButton = [this](float Rate, const FText& Label)
	{
		return SNew(SButton).Text(Label)
			.IsEnabled_Lambda([this, Rate]() { return Playback.Rate != Rate; })
			.OnClicked_Lambda([this, Rate]() { StopMedia(); Playback.Rate = Rate; return FReply::Handled(); });
	};
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[Channel(LOCTEXT("PlaybackAudio", "Audio"), &FGridWorkshopPlaybackSettings::bAudio)]
			+ SHorizontalBox::Slot().AutoWidth()[Channel(LOCTEXT("PlaybackVFX", "VFX"), &FGridWorkshopPlaybackSettings::bVFX)]
			+ SHorizontalBox::Slot().AutoWidth()[Channel(LOCTEXT("PlaybackMotion", "Mouvement"), &FGridWorkshopPlaybackSettings::bMotion)]
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1)[RateButton(.25f, LOCTEXT("RateQuarter", "0,25x"))]
			+ SHorizontalBox::Slot().FillWidth(1)[RateButton(.5f, LOCTEXT("RateHalf", "0,5x"))]
			+ SHorizontalBox::Slot().FillWidth(1)[RateButton(1.f, LOCTEXT("RateNormal", "1x"))]
			+ SHorizontalBox::Slot().FillWidth(1)[RateButton(2.f, LOCTEXT("RateDouble", "2x"))]
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(STextBlock).AutoWrapText(true).Text(LOCTEXT("PlaybackRateNote", "Séquences : horloge et mouvement uniquement ; sons et Niagara à vitesse native. Pas maximal 0,10 s. Les boutons isolés restent indépendants."))
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SCheckBox)
			.IsChecked_Lambda([this]() { return bRepeat ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
			.OnCheckStateChanged_Lambda([this](ECheckBoxState State) { StopMedia(); bRepeat = State == ECheckBoxState::Checked; })
			[SNew(STextBlock).Text(LOCTEXT("RepeatPlayback", "Répéter les séquences chronométrées"))]
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1)[SNew(STextBlock).Text(LOCTEXT("RepeatGap", "Intervalle réel (s)"))]
			+ SHorizontalBox::Slot().FillWidth(1)
			[
				SNew(SSpinBox<float>).MinValue(.25f).MaxValue(10.f)
				.Value_Lambda([this]() { return RepeatInterval; })
				.OnValueChanged_Lambda([this](float V) { StopMedia(); RepeatInterval = V; })
			]
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(STextBlock).AutoWrapText(true).Text(LOCTEXT("RepeatHint", "Activer puis jouer ; Stop annule la boucle. Chaque relance nettoie les médias précédents."))
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SProgressBar).Percent(this, &SGridItemWorkshop::PlaybackProgress)
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(STextBlock).AutoWrapText(true).Text(this, &SGridItemWorkshop::PlaybackTime)
		];
}

void SGridItemWorkshop::AdvanceRepeat(float RealDelta)
{
	if (!GEditor || GEditor->PlayWorld)
	{
		if (TimedPlayback != ETimedPlayback::None) StopMedia();
		return;
	}
	const bool bFinished = TimedPlayback != ETimedPlayback::None &&
		!StrikeClock.bRunning && !DualClock.bRunning && !ProjectileClock.bRunning;
	if (!RepeatClock.Advance(bRepeat, bFinished, RealDelta, RepeatInterval)) return;
	// Every Play function calls StopMedia before resolving or spawning anything.
	switch (TimedPlayback)
	{
	case ETimedPlayback::Strike: PlayStrike(); break;
	case ETimedPlayback::Dual: PlayDual(); break;
	case ETimedPlayback::Projectile: PlayProjectile(); break;
	default: break;
	}
}

TOptional<float> SGridItemWorkshop::PlaybackProgress() const
{
	float Elapsed = 0.f;
	float End = 0.f;
	switch (TimedPlayback)
	{
	case ETimedPlayback::Strike: Elapsed = StrikeClock.Elapsed; End = StrikePlan.EndSeconds; break;
	case ETimedPlayback::Dual: if (!DualPlan.Strikes.IsEmpty()) { Elapsed = DualClock.Elapsed; End = DualPlan.Strikes.Last().Timing.CompleteAtSeconds; } break;
	case ETimedPlayback::Projectile: Elapsed = ProjectileClock.Elapsed; End = ProjectilePlan.ContactSeconds; break;
	default: break;
	}
	return End > 0.f ? FMath::Clamp(Elapsed / End, 0.f, 1.f) : 0.f;
}

FText SGridItemWorkshop::PlaybackTime() const
{
	FString Text;
	switch (TimedPlayback)
	{
	case ETimedPlayback::Strike:
		Text = FString::Printf(TEXT("Frappe %.2f / %.2f s | départ 0 | impact %.2f | fin %.2f"),
			StrikeClock.Elapsed, StrikePlan.EndSeconds, StrikePlan.ImpactSeconds, StrikePlan.EndSeconds);
		break;
	case ETimedPlayback::Dual:
		Text = FString::Printf(TEXT("Double frappe %.2f s"), DualClock.Elapsed);
		for (const auto& Source : DualPlan.Strikes)
			Text += FString::Printf(TEXT("\n%s %s : %.2f / %.2f / %.2f s"),
				Source.Hand == EGridEquipmentSlot::OffHand ? TEXT("OffHand") : TEXT("MainHand"), *Source.ActionId.ToString(),
				Source.Timing.AttackAtSeconds, Source.Timing.ImpactAtSeconds, Source.Timing.CompleteAtSeconds);
		break;
	case ETimedPlayback::Projectile:
		Text = FString::Printf(TEXT("Vol %.2f / %.2f s | libération 0 | %s %.2f"),
			ProjectileClock.Elapsed, ProjectilePlan.ContactSeconds,
			ProjectilePlan.bCollision ? TEXT("collision et arrêt") : TEXT("arrêt"), ProjectilePlan.ContactSeconds);
		break;
	default: return LOCTEXT("PlaybackIdle", "Chronologie — aucune séquence");
	}
	if (bRepeat && !StrikeClock.bRunning && !DualClock.bRunning && !ProjectileClock.bRunning)
		Text += FString::Printf(TEXT("\nRelance dans %.2f s"), FMath::Max(0.f, RepeatInterval - RepeatClock.WaitingSeconds));
	return FText::FromString(Text);
}

TSharedRef<SWidget> SGridItemWorkshop::MakeProjectileVariantControls()
{
	const auto Field = [this](const FText& Label, int32 FGridWorkshopProjectileVariants::* Member) -> TSharedRef<SWidget>
	{
		return SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1)[SNew(STextBlock).Text(Label)]
				+ SHorizontalBox::Slot().FillWidth(1)
				[
					MakeVariantSelector(ProjectileVariants.*Member, [this, Member]() { return GetProjectileVariantPaths(Member); }, true)
				]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 2)
			[
				MakeNativeOpenRow(Label, [this, Member]()
				{
					const TArray<FSoftObjectPath> Paths = GetProjectileVariantPaths(Member);
					const int32 Index = ProjectileVariants.*Member - 1;
					return Paths.IsValidIndex(Index) ? Paths[Index] : FSoftObjectPath();
				})
			];
	};
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[Field(LOCTEXT("ReleaseAudioVariant", "Départ : audio"), &FGridWorkshopProjectileVariants::ReleaseAudio)]
		+ SVerticalBox::Slot().AutoHeight()[Field(LOCTEXT("ReleaseVFXVariant", "Départ : Niagara"), &FGridWorkshopProjectileVariants::ReleaseVFX)]
		+ SVerticalBox::Slot().AutoHeight()[Field(LOCTEXT("FlightVFXVariant", "Vol : Niagara"), &FGridWorkshopProjectileVariants::FlightVFX)]
		+ SVerticalBox::Slot().AutoHeight()[Field(LOCTEXT("CollisionAudioVariant", "Collision : audio"), &FGridWorkshopProjectileVariants::CollisionAudio)]
		+ SVerticalBox::Slot().AutoHeight()[Field(LOCTEXT("CollisionVFXVariant", "Collision : Niagara"), &FGridWorkshopProjectileVariants::CollisionVFX)]
		+ SVerticalBox::Slot().AutoHeight()[Field(LOCTEXT("StopVFXVariant", "Arrêt : Niagara"), &FGridWorkshopProjectileVariants::StopVFX)];
}

namespace
{
	constexpr float WorkshopCopyWidth = 64.f;

	TSharedRef<SWidget> WorkshopNativeHeadings()
	{
		return SNew(SHorizontalBox) + SHorizontalBox::Slot().FillWidth(2)[SNullWidget::NullWidget] +
			SHorizontalBox::Slot().FillWidth(1)[SNew(STextBlock).AutoWrapText(true).Text(FUILocalizationText::Get(TEXT("Workshop.Authoring.Source")))] +
			SHorizontalBox::Slot().FillWidth(1)[SNew(STextBlock).AutoWrapText(true).Text(FUILocalizationText::Get(TEXT("Workshop.Authoring.Proposed")))] +
			SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(WorkshopCopyWidth)];
	}

	TSharedRef<SWidget> WorkshopParameterGroup(const FText& Title)
	{
		return SNew(STextBlock).AutoWrapText(true).Font(FAppStyle::GetFontStyle("BoldFont")).Text(Title);
	}

	FText WorkshopParameterLabel(const FString& Property)
	{
		if (Property == TEXT("VolumeMultiplier")) return LOCTEXT("UI04Volume", "Volume");
		if (Property == TEXT("PitchMin")) return LOCTEXT("UI04PitchMin", "Hauteur min.");
		if (Property == TEXT("PitchMax")) return LOCTEXT("UI04PitchMax", "Hauteur max.");
		if (Property == TEXT("MotionDurationSeconds")) return LOCTEXT("UI04MotionDuration", "Durée du mouvement");
		if (Property == TEXT("ImpactDelaySeconds")) return LOCTEXT("UI04ImpactDelay", "Délai de l'impact");
		if (Property == TEXT("RecoveryDelaySeconds")) return LOCTEXT("UI04RecoveryDelay", "Récupération");
		if (Property.EndsWith(TEXT(".X"))) return FText::FromString(TEXT("X"));
		if (Property.EndsWith(TEXT(".Y"))) return FText::FromString(TEXT("Y"));
		if (Property.EndsWith(TEXT(".Z"))) return FText::FromString(TEXT("Z"));
		if (Property.EndsWith(TEXT(".Pitch"))) return LOCTEXT("UI04Pitch", "Tangage (Pitch)");
		if (Property.EndsWith(TEXT(".Yaw"))) return LOCTEXT("UI04Yaw", "Lacet (Yaw)");
		if (Property.EndsWith(TEXT(".Roll"))) return LOCTEXT("UI04Roll", "Roulis (Roll)");
		return FText::FromString(Property);
	}

	FSlateColor WorkshopParameterColor(const FString& Property)
	{
		// Unreal local axes: Roll around X, Pitch around Y, Yaw around Z.
		if (Property.EndsWith(TEXT(".X")) || Property.EndsWith(TEXT(".Roll"))) return FSlateColor(FLinearColor(.95f, .44f, .44f));
		if (Property.EndsWith(TEXT(".Y")) || Property.EndsWith(TEXT(".Pitch"))) return FSlateColor(FLinearColor(.40f, .82f, .49f));
		if (Property.EndsWith(TEXT(".Z")) || Property.EndsWith(TEXT(".Yaw"))) return FSlateColor(FLinearColor(.44f, .68f, .98f));
		return FSlateColor::UseForeground();
	}
}

bool SGridItemWorkshop::CanTryMediaVFX() const
{
	return SelectedMedia && !SelectedMedia->VFX.Systems.IsEmpty() &&
		PreviewResult == EGridItemPreviewResult::Ready && GEditor && !GEditor->PlayWorld;
}

FText SGridItemWorkshop::NativePropertyPath(bool bVFX, bool bMotion, FSoftObjectPath* OutAssetPath) const
{
	if (OutAssetPath) *OutAssetPath = FSoftObjectPath();
	if (!SelectedMedia) return FText::GetEmpty();
	const UGridItemSystemAsset* Root = GetDefault<UGridItemSubsystem>()->LoadConfiguredItemSystemForPreview();
	const UGridActionPresentationCatalogueAsset* Asset = Root ? Root->ActionPresentationCatalogue.Get() : nullptr;
	if (!Asset)
		return FText::GetEmpty();
	const int32 Index = Asset->Presentations.IndexOfByPredicate(
		[this](const FGridActionPresentation& P)
		{
			return P.PresentationId == SelectedMedia->PresentationId;
		});
	const FString Channel = bMotion ? FString() : SelectedMedia->PropertyPath(bVFX);
	if (Index == INDEX_NONE || (!bMotion && Channel.IsEmpty()))
		return FText::GetEmpty();
	if (OutAssetPath) *OutAssetPath = FSoftObjectPath(Asset);
	return FText::FromString(FString::Printf(TEXT("%s\nPresentationId = %s\nPresentations[%d]%s%s"), *Asset->GetPathName(),
		*SelectedMedia->PresentationId.ToString(), Index, Channel.IsEmpty() ? TEXT("") : TEXT("."), *Channel));
}

TSharedRef<SWidget> SGridItemWorkshop::MakeNativeValue(const TCHAR* Property, TFunction<double()> Source, TFunction<double()> Proposed,
	TFunction<void(double)> Write, TFunction<bool()> Enabled, TOptional<double> Min, TOptional<double> Max)
{
	const FString NativeName(Property);
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(2).VAlign(VAlign_Center)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(STextBlock).AutoWrapText(true).Text(WorkshopParameterLabel(NativeName))
				.ColorAndOpacity(WorkshopParameterColor(NativeName))
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(STextBlock).AutoWrapText(true).Font(FAppStyle::GetFontStyle("SmallFont"))
				.Text(FText::FromString(NativeName)).ToolTipText(FText::FromString(NativeName))
				.ColorAndOpacity(FSlateColor(FLinearColor(.65f, .65f, .65f)))
			]
		] +
		SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[SNew(STextBlock)
				.Text_Lambda(
					[Source]()
					{
						return FText::FromString(FString::Printf(TEXT("%.12g"), Source()));
					})] +
		SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[SNew(SSpinBox<double>)
				.MinValue(Min)
				.MaxValue(Max)
				.MaxFractionalDigits(12)
				.Delta(.01)
				.IsEnabled_Lambda(
					[Enabled]()
					{
						return Enabled();
					})
				.Value_Lambda(
					[Proposed]()
					{
						return Proposed();
					})
				.OnValueChanged_Lambda(
					[this, Write, Enabled](double V)
					{
						if (Enabled() && FMath::IsFinite(V))
						{
							StopMedia();
							Write(V);
							UpdateContactPreview();
						}
					})] +
		SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(WorkshopCopyWidth)
			[SNew(SButton)
				.Text(FUILocalizationText::Get(TEXT("Workshop.Authoring.Copy")))
				.IsEnabled_Lambda(
					[Enabled]()
					{
						return Enabled();
					})
				.OnClicked_Lambda(
					[Proposed]()
					{
						FPlatformApplicationMisc::ClipboardCopy(*FString::Printf(TEXT("%.17g"), Proposed()));
						return FReply::Handled();
					})]];
}

TSharedRef<SWidget> SGridItemWorkshop::MakeAudioTrialControls()
{
	const auto Field = [this](const TCHAR* Name, float FGridAudioVariants::* Member, double Min)
	{
		return MakeNativeValue(
			Name,
			[this, Member]()
			{
				return SelectedMedia ? SelectedMedia->Audio.*Member : 1.f;
			},
			[this, Member]()
			{
				return SelectedMedia ? SelectedMedia->ProposedAudio.*Member : 1.f;
			},
			[this, Member](double V)
			{
				auto& Audio = SelectedMedia->ProposedAudio;
				Audio.*Member = static_cast<float>(V);
				if (Member == &FGridAudioVariants::PitchMin)
					Audio.PitchMax = FMath::Max(Audio.PitchMin, Audio.PitchMax);
				if (Member == &FGridAudioVariants::PitchMax)
					Audio.PitchMin = FMath::Min(Audio.PitchMin, Audio.PitchMax);
			},
			[this]()
			{
				return SelectedMedia && !SelectedMedia->Audio.Sounds.IsEmpty() && GEditor && !GEditor->PlayWorld;
			},
			Min);
	};
	return SNew(SVerticalBox) +
		SVerticalBox::Slot().AutoHeight().Padding(0, 4)[MakePresentationOpenRow(false, false)] +
		SVerticalBox::Slot().AutoHeight()[WorkshopNativeHeadings()] +
		SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 3)[WorkshopParameterGroup(LOCTEXT("UI04VolumeGroup", "Volume — multiplicateur (×)"))] +
		SVerticalBox::Slot().AutoHeight()[Field(TEXT("VolumeMultiplier"), &FGridAudioVariants::VolumeMultiplier, 0.)] +
		SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 3)[WorkshopParameterGroup(LOCTEXT("UI04PitchGroup", "Hauteur sonore — multiplicateurs (×)"))] +
		SVerticalBox::Slot().AutoHeight()[Field(TEXT("PitchMin"), &FGridAudioVariants::PitchMin, .01)] +
		SVerticalBox::Slot().AutoHeight()[Field(TEXT("PitchMax"), &FGridAudioVariants::PitchMax, .01)] +
		SVerticalBox::Slot().AutoHeight()[SNew(SButton)
				.Text(FUILocalizationText::Get(TEXT("Workshop.Authoring.Restore")))
				.IsEnabled_Lambda(
					[this]()
					{
						return SelectedMedia && GEditor && !GEditor->PlayWorld;
					})
				.OnClicked_Lambda(
					[this]()
					{
						StopMedia();
						SelectedMedia->ProposedAudio = SelectedMedia->Audio;
						return FReply::Handled();
					})] +
		SVerticalBox::Slot().AutoHeight().Padding(0, 6)[MakeTransferControls(EGridWorkshopTransfer::Audio)];
}

TSharedRef<SWidget> SGridItemWorkshop::MakeMediaTrialControls()
{
	const auto Field = [this](const TCHAR* Name, auto Read, auto Write, TOptional<double> Min = {})
	{
		return MakeNativeValue(
			Name,
			[this, Read]()
			{
				return SelectedMedia ? Read(SelectedMedia->VFX) : 0.;
			},
			[this, Read]()
			{
				return SelectedMedia ? Read(SelectedMedia->ProposedVFX) : 0.;
			},
			[this, Write](double V)
			{
				Write(SelectedMedia->ProposedVFX, V);
			},
			[this]()
			{
				return CanTryMediaVFX();
			},
			Min);
	};
	const auto Scale = [this, &Field](const TCHAR* Name, int32 Axis)
	{
		return Field(
			Name,
			[Axis](const auto& P)
			{
				return P.Scale[Axis];
			},
			[this, Axis](auto& P, double V)
			{
				if (bLinkScale)
					P.Scale = FVector(V);
				else
					P.Scale[Axis] = V;
			},
			0.);
	};
	return SNew(SVerticalBox) +
		SVerticalBox::Slot().AutoHeight().Padding(0, 4)[MakePresentationOpenRow(true, false)] +
		SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 3)[WorkshopParameterGroup(LOCTEXT("UI04FrameGroup", "Référentiel spatial"))] +
		SVerticalBox::Slot().AutoHeight()
		[
			SNew(STextBlock).AutoWrapText(true)
			.Text_Lambda([this]()
			{
				if (!SelectedMedia || SelectedMedia->PropertyPath(true).IsEmpty())
					return LOCTEXT("UI04FrameNone", "Aucun canal Niagara natif sélectionné.");
				const auto& VFX = SelectedMedia->VFX;
				if (VFX.ReferenceFrame == EGridVFXReferenceFrame::Contact)
					return LOCTEXT("UI04FrameContact", "ReferenceFrame : Contact\nOrigine : surface de la cible. X+ : extérieur ; Y : tangente latérale ; Z : tangente supérieure.");
				if (SelectedMedia->Event == TEXT("Attack") && VFX.bAttachToHeldItem)
					return LOCTEXT("UI04FrameAttached", "ReferenceFrame : Native\nAttache à l'objet tenu : repère du composant ou du socket.");
				if (SelectedMedia->Event == TEXT("ImpactHit") || SelectedMedia->Event == TEXT("ImpactMiss"))
					return LOCTEXT("UI04FrameNativeImpact", "ReferenceFrame : Native\nPour un impact de mêlée natif, le décalage de position utilise les axes monde.");
				return LOCTEXT("UI04FrameNative", "ReferenceFrame : Native\nOrigine et axes déterminés par le canal de présentation.");
			})
		] +
		SVerticalBox::Slot().AutoHeight()[WorkshopNativeHeadings()] +
		SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 3)[WorkshopParameterGroup(LOCTEXT("UI04PositionGroup", "Position — centimètres (cm)"))] +
		SVerticalBox::Slot().AutoHeight()[Field(
			TEXT("LocationOffset.X"),
			[](const auto& P)
			{
				return P.LocationOffset.X;
			},
			[](auto& P, double V)
			{
				P.LocationOffset.X = V;
			})] +
		SVerticalBox::Slot().AutoHeight()[Field(
			TEXT("LocationOffset.Y"),
			[](const auto& P)
			{
				return P.LocationOffset.Y;
			},
			[](auto& P, double V)
			{
				P.LocationOffset.Y = V;
			})] +
		SVerticalBox::Slot().AutoHeight()[Field(
			TEXT("LocationOffset.Z"),
			[](const auto& P)
			{
				return P.LocationOffset.Z;
			},
			[](auto& P, double V)
			{
				P.LocationOffset.Z = V;
			})] +
		SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 3)[WorkshopParameterGroup(LOCTEXT("UI04RotationGroup", "Rotation — degrés (°)"))] +
		SVerticalBox::Slot().AutoHeight()[Field(
			TEXT("RotationOffset.Pitch"),
			[](const auto& P)
			{
				return P.RotationOffset.Pitch;
			},
			[](auto& P, double V)
			{
				P.RotationOffset.Pitch = V;
			})] +
		SVerticalBox::Slot().AutoHeight()[Field(
			TEXT("RotationOffset.Yaw"),
			[](const auto& P)
			{
				return P.RotationOffset.Yaw;
			},
			[](auto& P, double V)
			{
				P.RotationOffset.Yaw = V;
			})] +
		SVerticalBox::Slot().AutoHeight()[Field(
			TEXT("RotationOffset.Roll"),
			[](const auto& P)
			{
				return P.RotationOffset.Roll;
			},
			[](auto& P, double V)
			{
				P.RotationOffset.Roll = V;
			})] +
		SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 3)[WorkshopParameterGroup(LOCTEXT("UI04ScaleGroup", "Échelle — facteurs (×)"))] +
		SVerticalBox::Slot().AutoHeight()[Scale(TEXT("Scale.X"), 0)] + SVerticalBox::Slot().AutoHeight()[Scale(TEXT("Scale.Y"), 1)] +
		SVerticalBox::Slot().AutoHeight()[Scale(TEXT("Scale.Z"), 2)] +
		SVerticalBox::Slot().AutoHeight()[SNew(SCheckBox)
				.IsChecked_Lambda(
					[this]()
					{
						return bLinkScale ? ECheckBoxState::Checked : ECheckBoxState::Unchecked;
					})
				.OnCheckStateChanged_Lambda(
					[this](ECheckBoxState S)
					{
						bLinkScale = S == ECheckBoxState::Checked;
					})[SNew(STextBlock).Text(FUILocalizationText::Get(TEXT("Workshop.Authoring.LinkScale")))]] +
		SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 3)
		[
			SNew(SBox)
			.Visibility_Lambda([this]()
			{
				return SelectedMedia && SelectedMedia->Event == TEXT("Attack") && SelectedMedia->VFX.bAttachToHeldItem
					? EVisibility::Visible : EVisibility::Collapsed;
			})
			[WorkshopParameterGroup(LOCTEXT("UI04SocketGroup", "Attache — socket"))]
		] +
		SVerticalBox::Slot()
			.AutoHeight()[SNew(SHorizontalBox)
				.Visibility_Lambda([this]()
				{
					return SelectedMedia && SelectedMedia->Event == TEXT("Attack") && SelectedMedia->VFX.bAttachToHeldItem
						? EVisibility::Visible : EVisibility::Collapsed;
				})
				+ SHorizontalBox::Slot().FillWidth(2)[SNew(STextBlock).AutoWrapText(true).Text(FText::FromString(TEXT("SocketName")))] +
				SHorizontalBox::Slot().FillWidth(1)[SNew(STextBlock)
						.Text_Lambda(
							[this]()
							{
								return SelectedMedia ? FText::FromName(SelectedMedia->VFX.SocketName) : FText::GetEmpty();
							})] +
				SHorizontalBox::Slot().FillWidth(1)[SNew(SEditableTextBox)
						.IsEnabled_Lambda(
							[this]()
							{
								return CanTryMediaVFX() && SelectedMedia->ProposedVFX.bAttachToHeldItem && SelectedMedia->Event == TEXT("Attack");
							})
						.Text_Lambda(
							[this]()
							{
								return SelectedMedia ? FText::FromName(SelectedMedia->ProposedVFX.SocketName) : FText::GetEmpty();
							})
						.OnTextCommitted_Lambda(
							[this](const FText& Value, ETextCommit::Type)
							{
								if (!CanTryMediaVFX())
									return;
								StopMedia();
								SelectedMedia->ProposedVFX.SocketName = FName(*Value.ToString().TrimStartAndEnd());
							})] +
				SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(WorkshopCopyWidth)
					[SNew(SButton)
						.Text(FUILocalizationText::Get(TEXT("Workshop.Authoring.Copy")))
						.IsEnabled(this, &SGridItemWorkshop::CanTryMediaVFX)
						.OnClicked_Lambda(
							[this]()
							{
								FPlatformApplicationMisc::ClipboardCopy(*SelectedMedia->ProposedVFX.SocketName.ToString());
								return FReply::Handled();
							})]]] +
		SVerticalBox::Slot().AutoHeight().Padding(0, 8)[SNew(SButton)
				.Text(FUILocalizationText::Get(TEXT("Workshop.Authoring.Restore")))
				.IsEnabled(this, &SGridItemWorkshop::CanTryMediaVFX)
				.OnClicked_Lambda(
					[this]()
					{
						StopMedia();
						SelectedMedia->ProposedVFX = SelectedMedia->VFX;
						UpdateContactPreview();
						return FReply::Handled();
					})] +
		SVerticalBox::Slot().AutoHeight().Padding(0, 6)[MakeTransferControls(EGridWorkshopTransfer::VFX)];
}

bool SGridItemWorkshop::CanTransfer(EGridWorkshopTransfer Kind) const
{
	if (!GEditor || GEditor->PlayWorld || bRefreshPending || !Session.GetView().IsValid()) return false;
	if (Kind == EGridWorkshopTransfer::Finish)
		return Context == EGridWorkshopContext::Examination && PreviewResult == EGridItemPreviewResult::Ready &&
			Session.GetSelectedLevel() == GridItemLevel::MaxArmament && FinishTrial.Matches(Session.GetView()) && FinishTrial.IsActive();
	if (!SelectedMedia) return false;
	if (Kind == EGridWorkshopTransfer::Motion) return CanTryMotion(false) && MotionTrial.IsActive();
	if (Kind == EGridWorkshopTransfer::Audio)
		return !SelectedMedia->Audio.Sounds.IsEmpty() && !SelectedMedia->PropertyPath(false).IsEmpty() &&
			!FGridAudioVariants::StaticStruct()->CompareScriptStruct(&SelectedMedia->Audio, &SelectedMedia->ProposedAudio, 0);
	return CanTryMediaVFX() && !SelectedMedia->PropertyPath(true).IsEmpty() &&
		!FGridVFXVariants::StaticStruct()->CompareScriptStruct(&SelectedMedia->VFX, &SelectedMedia->ProposedVFX, 0);
}

TSharedRef<SWidget> SGridItemWorkshop::MakeTransferControls(EGridWorkshopTransfer Kind)
{
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SButton).Text(Kind == EGridWorkshopTransfer::Finish
				? LOCTEXT("TransferFinishN5", "Appliquer la proposition N5 au Data Asset")
				: LOCTEXT("TransferProposal", "Appliquer les propositions au Data Asset"))
			.ToolTipText(LOCTEXT("TransferHint", "Édition réelle après confirmation des différences. Annulable dans Unreal. Sauvegarde manuelle."))
			.IsEnabled_Lambda([this, Kind]() { return CanTransfer(Kind); })
			.OnClicked_Lambda([this, Kind]() { return TransferProposal(Kind); })
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(STextBlock).AutoWrapText(true).Text(Kind == EGridWorkshopTransfer::Finish
				? LOCTEXT("TransferFinishHint", "Transfert uniquement en N5 : modifie la progression N1–N5 du profil.")
				: LOCTEXT("TransferManualSave", "Modifie uniquement les valeurs proposées de cette section. Sauvegarde manuelle."))
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(STextBlock).AutoWrapText(true).Text_Lambda([this]() { return TransferStatus; })
		];
}

FReply SGridItemWorkshop::TransferProposal(EGridWorkshopTransfer Kind)
{
	if (!CanTransfer(Kind)) return FReply::Handled();
	const FName ItemId = Session.GetSelectedId();
	const int32 Level = Session.GetSelectedLevel();
	const auto Channel = SelectedMedia;
	const bool bFinish = Kind == EGridWorkshopTransfer::Finish;
	const FName EntryId = bFinish ? NativeVisualFocus(true).EntryId : Channel->PresentationId;

	// Rebuild a candidate from the current asset on both sides of the confirmation.
	// The typed entries keep unedited fields and no transient proposal is serialized.
	struct FCandidate
	{
		UObject* Asset = nullptr;
		FName Array;
		int32 Index = INDEX_NONE;
		FGridActionPresentation Presentation;
		FGridWeaponVisual Visual;
		FString Changes;
	};
	const auto Build = [&](FCandidate& Candidate)
	{
		if (!CanTransfer(Kind) || Session.GetSelectedId() != ItemId || Session.GetSelectedLevel() != Level ||
			(!bFinish && SelectedMedia != Channel) || EntryId.IsNone()) return false;
		const UGridItemSystemAsset* Root = GetDefault<UGridItemSubsystem>()->LoadConfiguredItemSystemForPreview();
		if (!Root) return false;
		TArray<FString> Errors;
		if (bFinish)
		{
			auto* Asset = Root->WeaponVisualCatalogue.Get();
			if (!Asset || NativeVisualFocus(true).EntryId != EntryId || !Asset->Validate(Errors)) return false;
			Candidate.Asset = Asset;
			Candidate.Array = GET_MEMBER_NAME_CHECKED(UGridWeaponVisualCatalogueAsset, VisualProfiles);
			Candidate.Index = Asset->VisualProfiles.IndexOfByPredicate([EntryId](const auto& Entry) { return Entry.VisualId == EntryId; });
			return Candidate.Index != INDEX_NONE && GridWorkshopTransfer::BuildFinish(*Asset, Asset->VisualProfiles[Candidate.Index],
				Session.GetView(), FinishTrial, Candidate.Visual, Candidate.Changes);
		}
		auto* Asset = Root->ActionPresentationCatalogue.Get();
		if (!Asset || !Asset->Validate(Errors)) return false;
		Candidate.Asset = Asset;
		Candidate.Array = GET_MEMBER_NAME_CHECKED(UGridActionPresentationCatalogueAsset, Presentations);
		Candidate.Index = Asset->Presentations.IndexOfByPredicate([EntryId](const auto& Entry) { return Entry.PresentationId == EntryId; });
		return Candidate.Index != INDEX_NONE && GridWorkshopTransfer::BuildPresentation(Asset->Presentations[Candidate.Index],
			*Channel, MotionTrial, Kind, Candidate.Presentation, Candidate.Changes);
	};

	FCandidate Before;
	const auto Reject = [this]()
	{
		TransferStatus = LOCTEXT("TransferRejected", "Transfert refusé : source modifiée, valeurs invalides ou profil indisponible. Vérifiez la source native puis refaites l'essai.");
		FMessageDialog::Open(EAppMsgType::Ok, TransferStatus);
		return FReply::Handled();
	};
	if (!Build(Before)) return Reject();
	const FSoftObjectPath AssetPath(Before.Asset);
	const FString Scope = bFinish ? TEXT("Progression N1–N5") : Kind == EGridWorkshopTransfer::Motion
		? TEXT("Mouvement") : Channel->PropertyPath(Kind == EGridWorkshopTransfer::VFX);
	const FText Confirm = FText::FromString(FString::Printf(
		TEXT("%s\n%s / %s\n\n%s\nCe profil peut être partagé par plusieurs objets, actions ou niveaux. Tous ses utilisateurs seront concernés.\n\nAppliquer au véritable Data Asset ? Annulation Unreal disponible ; aucune sauvegarde automatique."),
		*AssetPath.ToString(), *EntryId.ToString(), *Scope, *Before.Changes));
	if (FMessageDialog::Open(EAppMsgType::YesNo, Confirm) != EAppReturnType::Yes) return FReply::Handled();

	FCandidate After;
	if (!Build(After) || FSoftObjectPath(After.Asset) != AssetPath || After.Changes != Before.Changes) return Reject();
	FProperty* ArrayProperty = FindFProperty<FProperty>(After.Asset->GetClass(), After.Array);
	if (!ArrayProperty) return Reject();

	StopMedia();
	{
		const FScopedTransaction Transaction(LOCTEXT("TransferTransaction", "Grimrock : appliquer les propositions de l'atelier"));
		After.Asset->SetFlags(RF_Transactional);
		After.Asset->Modify();
		After.Asset->PreEditChange(ArrayProperty);
		if (bFinish)
			CastChecked<UGridWeaponVisualCatalogueAsset>(After.Asset)->VisualProfiles[After.Index] = MoveTemp(After.Visual);
		else
			CastChecked<UGridActionPresentationCatalogueAsset>(After.Asset)->Presentations[After.Index] = MoveTemp(After.Presentation);
		FPropertyChangedEvent Event(ArrayProperty, EPropertyChangeType::ValueSet);
		After.Asset->PostEditChangeProperty(Event);
		After.Asset->MarkPackageDirty();
	}
	const auto PreviousFinish = FinishTrial;
	const auto Framing = PreviewViewport->GetInspectionOrbit();
	const auto FramingB = ComparisonViewport.IsValid() ? ComparisonViewport->GetInspectionOrbit() : FGridItemInspectionOrbit();
	RefreshRegistry();
	if (Session.GetSelectedId() == ItemId)
	{
		if (!bFinish && PreviousFinish.Matches(Session.GetView()))
		{
			FinishTrial = PreviousFinish;
			if (FinishTrial.IsActive()) ApplyFinishTrial();
		}
		PreviewViewport->RestoreInspectionFraming(Framing);
		if (ComparisonViewport.IsValid() && !bSynchronizeViews)
			ComparisonViewport->RestoreInspectionFraming(FramingB);
		LinkViews();
	}
	TransferStatus = LOCTEXT("TransferSucceeded", "Propositions appliquées au Data Asset en mémoire. Enregistrez l'asset dans Unreal pour les conserver. Ctrl+Z pour annuler.");
	return FReply::Handled();
}

void SGridItemWorkshop::ResetMotionTrial()
{
	MotionTrial = FGridWorkshopMotionTrial();
	FGridWorkshopStrikePlan Plan;
	if (SelectedMedia && Session.ResolveStrike(SelectedMedia->ActionId, true, false, EGridAttackImpactSurface::Unknown, true, Plan))
		MotionTrial.Begin(SelectedMedia->ActionId, Plan);
	SourceStrikeInterval = GetDefault<UGridPlayerAttackPresentationComponent>()->MinimumStrikeStartIntervalSeconds;
	ProposedStrikeInterval = SourceStrikeInterval;
}

bool SGridItemWorkshop::CanTryMotion(bool bNeedsAnimation) const
{
	return SelectedMedia && !MotionTrial.ActionId.IsNone() && SelectedMedia->ActionId == MotionTrial.ActionId &&
		(!bNeedsAnimation || MotionTrial.Source.bAnimateHeldItem) && GEditor && !GEditor->PlayWorld &&
		PreviewResult == EGridItemPreviewResult::Ready;
}

TSharedRef<SWidget> SGridItemWorkshop::MakeMotionTrialControls()
{
	const auto Field = [this](const TCHAR* Property, bool bAnimation, auto Read, auto Write, TOptional<double> Min = {}, TOptional<double> Max = {})
	{
		return MakeNativeValue(
			Property,
			[this, Read]()
			{
				return Read(MotionTrial.Source);
			},
			[this, Read]()
			{
				return Read(MotionTrial.Proposed);
			},
			[this, Write](double V)
			{
				Write(MotionTrial.Proposed, V);
			},
			[this, bAnimation]()
			{
				return CanTryMotion(bAnimation);
			},
			Min, Max);
	};
	return SNew(SVerticalBox) +
		SVerticalBox::Slot().AutoHeight().Padding(0, 4)[MakePresentationOpenRow(false, true)] +
		SVerticalBox::Slot().AutoHeight()[WorkshopNativeHeadings()] +
		SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 3)[WorkshopParameterGroup(LOCTEXT("UI04TimingGroup", "Durée et délais — secondes (s)"))] +
		SVerticalBox::Slot().AutoHeight()[Field(
			TEXT("MotionDurationSeconds"), true,
			[](const auto& P)
			{
				return P.MotionDurationSeconds;
			},
			[](auto& P, double V)
			{
				P.MotionDurationSeconds = static_cast<float>(V);
			},
			.01, 2.)] +
		SVerticalBox::Slot().AutoHeight()[Field(
			TEXT("ImpactDelaySeconds"), false,
			[](const auto& P)
			{
				return P.ImpactDelaySeconds;
			},
			[](auto& P, double V)
			{
				P.ImpactDelaySeconds = static_cast<float>(V);
			},
			.01, 2.)] +
		SVerticalBox::Slot().AutoHeight()[Field(
			TEXT("RecoveryDelaySeconds"), false,
			[](const auto& P)
			{
				return P.RecoveryDelaySeconds;
			},
			[](auto& P, double V)
			{
				P.RecoveryDelaySeconds = static_cast<float>(V);
			},
			0., 2.)] +
		SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 3)[WorkshopParameterGroup(LOCTEXT("UI04MotionPosition", "Déplacement maximal — centimètres (cm)"))] +
		SVerticalBox::Slot().AutoHeight()[Field(
			TEXT("PeakLocationOffset.X"), true,
			[](const auto& P)
			{
				return P.PeakLocationOffset.X;
			},
			[](auto& P, double V)
			{
				P.PeakLocationOffset.X = V;
			})] +
		SVerticalBox::Slot().AutoHeight()[Field(
			TEXT("PeakLocationOffset.Y"), true,
			[](const auto& P)
			{
				return P.PeakLocationOffset.Y;
			},
			[](auto& P, double V)
			{
				P.PeakLocationOffset.Y = V;
			})] +
		SVerticalBox::Slot().AutoHeight()[Field(
			TEXT("PeakLocationOffset.Z"), true,
			[](const auto& P)
			{
				return P.PeakLocationOffset.Z;
			},
			[](auto& P, double V)
			{
				P.PeakLocationOffset.Z = V;
			})] +
		SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 3)[WorkshopParameterGroup(LOCTEXT("UI04MotionRotation", "Rotation maximale — degrés (°)"))] +
		SVerticalBox::Slot().AutoHeight()[Field(
			TEXT("PeakRotationOffset.Pitch"), true,
			[](const auto& P)
			{
				return P.PeakRotationOffset.Pitch;
			},
			[](auto& P, double V)
			{
				P.PeakRotationOffset.Pitch = V;
			})] +
		SVerticalBox::Slot().AutoHeight()[Field(
			TEXT("PeakRotationOffset.Yaw"), true,
			[](const auto& P)
			{
				return P.PeakRotationOffset.Yaw;
			},
			[](auto& P, double V)
			{
				P.PeakRotationOffset.Yaw = V;
			})] +
		SVerticalBox::Slot().AutoHeight()[Field(
			TEXT("PeakRotationOffset.Roll"), true,
			[](const auto& P)
			{
				return P.PeakRotationOffset.Roll;
			},
			[](auto& P, double V)
			{
				P.PeakRotationOffset.Roll = V;
			})] +
		SVerticalBox::Slot().AutoHeight().Padding(0, 6)[MakeTransferControls(EGridWorkshopTransfer::Motion)] +
		SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 3)[WorkshopParameterGroup(LOCTEXT("UI04DoubleTiming", "Double frappe — intervalle d'essai (s)"))] +
		SVerticalBox::Slot().AutoHeight()[SNew(STextBlock)
				.Text_Lambda(
					[this]()
					{
						return FText::FromString(FString::Printf(TEXT("Intervalle min. double frappe (s) — source %.3f"), SourceStrikeInterval));
					})] +
		SVerticalBox::Slot().AutoHeight()[SNew(SSpinBox<float>)
				.MinValue(.25f)
				.MaxValue(2.f)
				.Delta(.01f)
				.IsEnabled_Lambda(
					[this]()
					{
						return !OffId.IsNone() && GEditor && !GEditor->PlayWorld;
					})
				.Value_Lambda(
					[this]()
					{
						return ProposedStrikeInterval;
					})
				.OnValueChanged_Lambda(
					[this](float V)
					{
						StopMedia();
						ProposedStrikeInterval = V;
					})] +
		SVerticalBox::Slot().AutoHeight()[SNew(SButton)
				.Text(LOCTEXT("ResetStrikeInterval", "Restaurer intervalle"))
				.IsEnabled_Lambda(
					[this]()
					{
						return ProposedStrikeInterval != SourceStrikeInterval && GEditor && !GEditor->PlayWorld;
					})
				.OnClicked_Lambda(
					[this]()
					{
						StopMedia();
						ProposedStrikeInterval = SourceStrikeInterval;
						return FReply::Handled();
					})] +
		SVerticalBox::Slot().AutoHeight()[SNew(SButton)
				.Text(LOCTEXT("ResetMotionTrial", "Restaurer mouvement et cadence"))
				.IsEnabled_Lambda(
					[this]()
					{
						return GEditor && !GEditor->PlayWorld && (MotionTrial.IsActive() || ProposedStrikeInterval != SourceStrikeInterval);
					})
				.OnClicked_Lambda(
					[this]()
					{
						StopMedia();
						MotionTrial.Reset();
						ProposedStrikeInterval = SourceStrikeInterval;
						return FReply::Handled();
					})];
}

TSharedRef<SWidget> SGridItemWorkshop::MakeMediaControls()
{
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(STextBlock).Font(FAppStyle::GetFontStyle("BoldFont")).ColorAndOpacity(FSlateColor(AudioColor)).Text(LOCTEXT("MediaTitle", "Laboratoire audiovisuel — vue A"))
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(STextBlock).AutoWrapText(true).Text(FUILocalizationText::Get(TEXT("Workshop.Authoring.AssetValues")))
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SAssignNew(MediaCombo, SComboBox<TSharedPtr<FGridWorkshopMediaChannel>>)
			.OptionsSource(&MediaChannels)
			.OnGenerateWidget_Lambda([this](TSharedPtr<FGridWorkshopMediaChannel> Channel)
			{
				return SNew(STextBlock).Text(MediaLabel(Channel))
					.ColorAndOpacity(FSlateColor(Channel && (!Channel->Audio.Sounds.IsEmpty() || !Channel->VFX.Systems.IsEmpty())
						? AudioColor : FLinearColor(.65f, .65f, .65f)));
			})
			.OnSelectionChanged_Lambda([this](TSharedPtr<FGridWorkshopMediaChannel> Channel, ESelectInfo::Type)
			{
				if (Channel != SelectedMedia) SelectMedia(Channel);
			})
			[
				SNew(STextBlock).AutoWrapText(true).Text_Lambda([this]() { return MediaLabel(SelectedMedia); })
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)
		[
			MakeWorkshopSection(FName(TEXT("MediaSourceSection")), LOCTEXT("MediaSourceSection", "Détails du canal — valeurs sources"), IdentityColor,
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)
				[
					SNew(STextBlock).AutoWrapText(true).Text_Lambda([this]() { return MediaDetails(); })
				], true)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)
		[
			MakeWorkshopSection(FName(TEXT("AudioSection")), LOCTEXT("AudioSection", "Audio — écoute isolée"), AudioColor,
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(STextBlock).Text(LOCTEXT("MediaVariant", "Variante sonore"))
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					MakeVariantSelector(MediaVariant, [this]()
					{
						return SelectedMedia ? VariantPaths(SelectedMedia->Audio.Sounds) : TArray<FSoftObjectPath>();
					}, true)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)
				[
					MakeNativeOpenRow(LOCTEXT("OpenSelectedSound", "Ressource sonore sélectionnée"), [this]()
					{
						TSoftObjectPtr<USoundBase> Sound;
						return SelectedMedia && SelectedMedia->TrySelectAudio(MediaVariant - 1, Sound) ? Sound.ToSoftObjectPath() : FSoftObjectPath();
					})
				]
				+ SVerticalBox::Slot().AutoHeight()[MakeAudioTrialControls()]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1)
					[
						SNew(SButton).Text(LOCTEXT("MediaPlay", "Écouter / rejouer"))
						.IsEnabled_Lambda([this]() { return SelectedMedia && SelectedMedia->Audio.Sounds.IsValidIndex(MediaVariant - 1) && GEditor && !GEditor->PlayWorld; })
						.OnClicked(this, &SGridItemWorkshop::PlayMedia)
					]
					+ SHorizontalBox::Slot().AutoWidth()
					[
						SNew(SButton).Text(LOCTEXT("MediaStop", "Arrêter"))
						.OnClicked_Lambda([this]() { StopMedia(); return FReply::Handled(); })
					]
				], false)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)
		[
			MakeWorkshopSection(FName(TEXT("VFXSection")), LOCTEXT("VFXSection", "Niagara — aperçu et essais"), VFXColor,
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 6)
				[
					SNew(STextBlock).Text(LOCTEXT("VFXVariant", "Variante Niagara"))
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					MakeVariantSelector(VFXVariant, [this]()
					{
						return SelectedMedia ? VariantPaths(SelectedMedia->VFX.Systems) : TArray<FSoftObjectPath>();
					}, true)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)
				[
					MakeNativeOpenRow(LOCTEXT("OpenSelectedNiagara", "Système Niagara sélectionné"), [this]()
					{
						TSoftObjectPtr<UNiagaraSystem> System;
						return SelectedMedia && SelectedMedia->TrySelectVFX(VFXVariant - 1, System) ? System.ToSoftObjectPath() : FSoftObjectPath();
					})
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)
				[
					MakeMediaTrialControls()
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)
				[
					SNew(SButton).Text(LOCTEXT("VFXPlay", "Visualiser / rejouer Niagara"))
					.IsEnabled_Lambda([this]()
					{
						return SelectedMedia && SelectedMedia->VFX.Systems.IsValidIndex(VFXVariant - 1) &&
							PreviewResult == EGridItemPreviewResult::Ready && GEditor && !GEditor->PlayWorld;
					})
					.OnClicked(this, &SGridItemWorkshop::PlayVFX)
				], true)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)
		[
			MakeWorkshopSection(FName(TEXT("PlaybackSection")), LOCTEXT("PlaybackSection", "Lecture — canaux, vitesse et répétition"), MotionColor,
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)
				[
					MakePlaybackControls()
				], true)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)
		[
			MakeWorkshopSection(FName(TEXT("ContactSection")), LOCTEXT("ContactSection", "Cible — position et normale"), MotionColor,
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 8)
				[
					MakeContactControls()
				], true)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)
		[
			MakeWorkshopSection(FName(TEXT("StrikeSection")), LOCTEXT("StrikeSection", "Frappe simple — résultat et surface"), MotionColor,
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1)
					[
						SNew(SButton).Text(LOCTEXT("StrikeHit", "Touché"))
						.OnClicked_Lambda([this]() { StopMedia(); bStrikeHit = true; bStrikeCritical = false; return FReply::Handled(); })
					]
					+ SHorizontalBox::Slot().FillWidth(1)
					[
						SNew(SButton).Text(LOCTEXT("StrikeMiss", "Raté"))
						.OnClicked_Lambda([this]() { StopMedia(); bStrikeHit = false; bStrikeCritical = false; bFirstDefeatsTarget = false; return FReply::Handled(); })
					]
					+ SHorizontalBox::Slot().FillWidth(1)
					[
						SNew(SButton).Text(LOCTEXT("StrikeCrit", "Critique"))
						.OnClicked_Lambda([this]() { StopMedia(); bStrikeHit = true; bStrikeCritical = true; return FReply::Handled(); })
					]
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1)
					[
						SNew(SButton).Text(LOCTEXT("StrikeFlesh", "Chair"))
						.OnClicked_Lambda([this]() { StopMedia(); StrikeSurface = EGridAttackImpactSurface::Flesh; return FReply::Handled(); })
					]
					+ SHorizontalBox::Slot().FillWidth(1)
					[
						SNew(SButton).Text(LOCTEXT("StrikeMetal", "Métal"))
						.OnClicked_Lambda([this]() { StopMedia(); StrikeSurface = EGridAttackImpactSurface::Metal; return FReply::Handled(); })
					]
					+ SHorizontalBox::Slot().FillWidth(1)
					[
						SNew(SButton).Text(LOCTEXT("StrikeWood", "Bois"))
						.OnClicked_Lambda([this]() { StopMedia(); StrikeSurface = EGridAttackImpactSurface::Wood; return FReply::Handled(); })
					]
					+ SHorizontalBox::Slot().FillWidth(1)
					[
						SNew(SButton).Text(LOCTEXT("StrikeUnknown", "Autre"))
						.OnClicked_Lambda([this]() { StopMedia(); StrikeSurface = EGridAttackImpactSurface::Unknown; return FReply::Handled(); })
					]
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SCheckBox)
					.IsChecked_Lambda([this]() { return bDelayedStrike ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
					.OnCheckStateChanged_Lambda([this](ECheckBoxState State) { StopMedia(); bDelayedStrike = State == ECheckBoxState::Checked; })
					[
						SNew(STextBlock).AutoWrapText(true).Text(LOCTEXT("StrikeDelay", "Cadence séquencée (sinon impact immédiat)"))
					]
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(STextBlock).Text(LOCTEXT("StrikeVariant", "Variantes audio : attaque / impact"))
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1)
					[
						MakeVariantSelector(StrikeAttackVariant, [this]() { return GetStrikeVariantPaths(false, false, false); })
					]
					+ SHorizontalBox::Slot().FillWidth(1)
					[
						MakeVariantSelector(StrikeImpactVariant, [this]() { return GetStrikeVariantPaths(false, true, false); })
					]
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(STextBlock).AutoWrapText(true).Text_Lambda([this]() { return StrikeDetails(); })
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					MakeStrikeVFXControls(false)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)
				[
					SNew(SButton).Text(LOCTEXT("PlayStrike", "Simuler / rejouer la frappe"))
					.IsEnabled_Lambda([this]() { return SelectedMedia && !SelectedMedia->ActionId.IsNone() &&
						PreviewResult == EGridItemPreviewResult::Ready && GEditor && !GEditor->PlayWorld; })
					.OnClicked(this, &SGridItemWorkshop::PlayStrike)
				], true)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)
		[
			MakeWorkshopSection(FName(TEXT("MotionSection")), LOCTEXT("MotionSection", "Mouvement — durée et cadence"), MotionColor,
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					MakeMotionTrialControls()
				], true)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)
		[
			MakeWorkshopSection(FName(TEXT("DualSection")), LOCTEXT("DualSection", "Double frappe"), MotionColor,
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 8)
				[
					MakeDualControls()
				], true)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)
		[
			MakeWorkshopSection(FName(TEXT("DefenseSection")), LOCTEXT("DefenseSection", "Défense"), AudioColor,
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 6)
				[
					SNew(SButton).Text(LOCTEXT("PlayDefense", "Simuler la défense sélectionnée (médias seuls)"))
					.IsEnabled_Lambda([this]()
					{
						return SelectedMedia && SelectedMedia->ActionId.IsNone() &&
							PreviewResult == EGridItemPreviewResult::Ready && GEditor && !GEditor->PlayWorld;
					})
					.OnClicked(this, &SGridItemWorkshop::PlayDefense)
				], true)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)
		[
			MakeWorkshopSection(FName(TEXT("ProjectileSection")), LOCTEXT("ProjectileSection", "Projectile — vol et collision"), VFXColor,
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 6)
				[
					SNew(STextBlock).AutoWrapText(true).Text(LOCTEXT("ProjectileTitle", "Projectile — vol visuel et médias (sans balistique)"))
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(STextBlock).Text(LOCTEXT("ProjectileTime", "Délai de contact simulé (s)"))
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SSpinBox<float>).MinValue(.01f).MaxValue(10.f).MinSliderValue(.1f).MaxSliderValue(2.f)
					.Value_Lambda([this]() { return ProjectileContactSeconds; })
					.OnValueChanged_Lambda([this](float V) { StopMedia(); ProjectileContactSeconds = V; })
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SCheckBox)
					.IsChecked_Lambda([this]() { return bProjectileCollision ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
					.OnCheckStateChanged_Lambda([this](ECheckBoxState State) { StopMedia(); bProjectileCollision = State == ECheckBoxState::Checked; })
					[
						SNew(STextBlock).Text(LOCTEXT("ProjectileContact", "Avec collision avant arrêt"))
					]
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					MakeProjectileVariantControls()
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SButton).Text(LOCTEXT("PlayProjectile", "Rejouer le vol du projectile"))
					.IsEnabled_Lambda([this]()
					{
						return SelectedMedia && SelectedMedia->Event == FName(TEXT("ProjectileRelease")) &&
							PreviewResult == EGridItemPreviewResult::Ready && GEditor && !GEditor->PlayWorld;
					})
					.OnClicked(this, &SGridItemWorkshop::PlayProjectile)
				], true)
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(STextBlock).AutoWrapText(true).Text_Lambda([this]() { return MediaStatus; })
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(STextBlock).AutoWrapText(true).Text_Lambda([this]() { return FText::FromString(MediaTrace); })
		];
}

FText SGridItemWorkshop::MediaLabel(const TSharedPtr<FGridWorkshopMediaChannel>& Channel) const
{
	if (!Channel)
	{
		return LOCTEXT("NoMedia", "Aucun canal résolu");
	}
	const FText Label = FText::Format(LOCTEXT("MediaLabel", "{0} / {1} (A:{2}, V:{3})"),
		FText::FromName(Channel->PresentationId), FText::FromName(Channel->Event),
		FText::AsNumber(Channel->Audio.Sounds.Num()), FText::AsNumber(Channel->VFX.Systems.Num()));
	if (Channel->Event == FName(TEXT("Heavy")))
		return FText::Format(LOCTEXT("HeavyUnwiredLabel", "{0} — non raccordé en jeu"), Label);
	if (Channel->Audio.Sounds.IsEmpty() && Channel->VFX.Systems.IsEmpty())
		return FText::Format(LOCTEXT("EmptyMediaLabel", "{0} — aucun média"), Label);
	return Label;
}

FText SGridItemWorkshop::MediaDetails() const
{
	FString Details;
	if (SelectedMedia)
	{
		const auto& Channel = *SelectedMedia;
		Details = FString::Printf(TEXT("Action : %s\nAudio : %d | VFX : %d\nVolume source : %.3f | Pitch source : %.3f–%.3f"),
			*Channel.ActionId.ToString(), Channel.Audio.Sounds.Num(), Channel.VFX.Systems.Num(),
			Channel.Audio.VolumeMultiplier, Channel.Audio.PitchMin, Channel.Audio.PitchMax);
		if (Channel.bPreviewOnlyWithoutReserve)
		{
			Details += TEXT("\nFocaliseur passif — réserve magique nominale nulle : audition expérimentale, aucun déclenchement en combat.");
		}
		TSoftObjectPtr<USoundBase> Sound;
		if (Channel.TrySelectAudio(MediaVariant - 1, Sound))
		{
			Details += TEXT("\n") + Sound.ToSoftObjectPath().ToString();
		}
		else
		{
			Details += TEXT("\nAudio : non configuré");
		}
		TSoftObjectPtr<UNiagaraSystem> System;
		if (Channel.TrySelectVFX(VFXVariant - 1, System))
		{
			Details += TEXT("\n") + System.ToSoftObjectPath().ToString();
			Details += FString::Printf(TEXT("\nSocket : %s | Offset : %s | Rotation : %s | Scale : %s"),
				*Channel.VFX.SocketName.ToString(), *Channel.VFX.LocationOffset.ToString(),
				*Channel.VFX.RotationOffset.ToString(), *Channel.VFX.Scale.ToString());
		}
		else
		{
			Details += TEXT("\nVFX : non configuré");
		}
	}
	for (FName Id : UnresolvedMediaBindings)
	{
		Details += FString::Printf(TEXT("\nBinding non résolu : %s"), *Id.ToString());
	}
	return FText::FromString(Details);
}

void SGridItemWorkshop::RefreshMedia()
{
	StopMedia();
	const bool bSameItem = MediaItemId == Session.GetView().Item.ItemId;
	MediaItemId = Session.GetView().Item.ItemId;
	const auto PreviousChannels = MoveTemp(MediaChannels);
	const auto PreviousSelection = SelectedMedia;
	const auto PreviousMotion = MotionTrial;
	SelectedMedia.Reset();
	Session.GetMediaChannels(MediaChannels, UnresolvedMediaBindings);
	MotionTrial = FGridWorkshopMotionTrial();
	TSharedPtr<FGridWorkshopMediaChannel> Selection;
	if (bSameItem)
	{
		for (const auto& Row : MediaChannels)
		{
			if (const auto* Previous = PreviousChannels.FindByPredicate(
					[&Row](const auto& Old)
					{
						return Row->Matches(*Old);
					}))
			{
				Row->KeepProposals(**Previous);
				if (*Previous == PreviousSelection)
					Selection = Row;
			}
		}
	}
	if (MediaCombo)
	{
		MediaCombo->RefreshOptions();
	}
	if (!Selection)
	{
		const auto* FirstAudio = MediaChannels.FindByPredicate(
			[](const auto& Channel)
			{
				return !Channel->Audio.Sounds.IsEmpty();
			});
		Selection = FirstAudio ? *FirstAudio : (MediaChannels.IsEmpty() ? nullptr : MediaChannels[0]);
	}
	SelectMedia(Selection);
	if (bSameItem && PreviousMotion.ActionId == MotionTrial.ActionId && !MotionTrial.ActionId.IsNone())
	{
		auto SourceCheck = PreviousMotion;
		SourceCheck.Proposed = MotionTrial.Source;
		if (!SourceCheck.IsActive())
			MotionTrial.Proposed = PreviousMotion.Proposed;
	}
	if (MediaCombo)
		MediaCombo->SetSelectedItem(Selection);
	RefreshDualCandidates();
}

void SGridItemWorkshop::SelectMedia(TSharedPtr<FGridWorkshopMediaChannel> Channel)
{
	StopMedia();
	SelectedMedia = MoveTemp(Channel);
	MediaVariant = 1;
	VFXVariant = 1;
	StrikeAttackVariant = 1;
	StrikeImpactVariant = StrikeAttackVFX = StrikeImpactVFX = 1;
	ProjectileVariants = FGridWorkshopProjectileVariants();
	if (!SelectedMedia || MotionTrial.ActionId != SelectedMedia->ActionId)
		ResetMotionTrial();
	UpdateContactPreview();
}

void SGridItemWorkshop::StopMedia()
{
	TimedPlayback = ETimedPlayback::None;
	RepeatClock.Reset();
	MediaTrace.Reset();
	StrikeClock.Stop();
	DualClock.Stop();
	DualPlan = FGridWorkshopDualPlan();
	for (auto* Voice : {&OffAttackVoice, &OffImpactVoice})
	{
		if (Voice->IsValid()) (*Voice)->Stop();
		Voice->Reset();
	}
	ProjectileClock.Stop();
	ProjectilePlan = FGridWorkshopProjectilePlan();
	StrikePlan = FGridWorkshopStrikePlan();
	StrikeWarnings.Reset();
	if (ImpactVoice.IsValid())
	{
		ImpactVoice->Stop();
		ImpactVoice.Reset();
	}
	if (PreviewViewport.IsValid())
	{
		PreviewViewport->StopEventMotion();
		PreviewViewport->StopEventVFX();
	}
	if (MediaAudio.IsValid())
	{
		MediaAudio->Stop();
		MediaAudio.Reset();
	}
	StrikeAssets.Reset();
	MediaStatus = FText::GetEmpty();
}

FReply SGridItemWorkshop::PlayMedia()
{
	StopMedia();
	TSoftObjectPtr<USoundBase> Reference;
	if (!SelectedMedia || !SelectedMedia->TrySelectAudio(MediaVariant - 1, Reference))
	{
		MediaStatus = LOCTEXT("MissingAudio", "Variante non configurée.");
		return FReply::Handled();
	}
	const auto& Audio = SelectedMedia->ProposedAudio;
	if (!Audio.IsValid() || !StartAudioVoice(Reference, Audio.VolumeMultiplier, FMath::Lerp(Audio.PitchMin, Audio.PitchMax, .5f), MediaAudio))
	{
		MediaStatus = LOCTEXT("AudioUnavailable", "Son ou périphérique indisponible (hors PIE uniquement).");
		return FReply::Handled();
	}
	MediaStatus = FText::Format(LOCTEXT("PlayingMedia", "Écoute : {0}"), FText::FromString(Reference.ToSoftObjectPath().ToString()));
	return FReply::Handled();
}

bool SGridItemWorkshop::StartAudioVoice(TSoftObjectPtr<USoundBase> Reference, float Volume, float Pitch, TStrongObjectPtr<UAudioComponent>& Voice)
{
	if (Voice.IsValid())
	{
		Voice->Stop();
		Voice.Reset();
	}
	USoundBase* Sound = Reference.LoadSynchronous();
	if (!Sound || !GEditor || GEditor->PlayWorld || !GEngine || !GEngine->GetMainAudioDeviceRaw()) return false;
	Voice.Reset(NewObject<UAudioComponent>(GetTransientPackage(), NAME_None, RF_Transient));
	Voice->bAutoDestroy = false;
	Voice->bIsUISound = true;
	Voice->bIsPreviewSound = true;
	Voice->bAllowSpatialization = false;
	Voice->SetSound(Sound);
	Voice->SetVolumeMultiplier(Volume);
	Voice->SetPitchMultiplier(Pitch);
	Voice->Play();
	return true;
}

FReply SGridItemWorkshop::PlayVFX()
{
	StopMedia();
	const bool bImpact = SelectedMedia && (SelectedMedia->Event == TEXT("ImpactHit") || SelectedMedia->Event == TEXT("ImpactMiss"));
	FTransform Target;
	if (bImpact && PreviewViewport.IsValid())
	{
		auto Settings = ContactSettings;
		Settings.bShowTarget &= bTechnicalView;
		Target = PreviewViewport->PrepareStrikeContact(Settings);
	}
	if (!SelectedMedia || !PreviewViewport.IsValid() || PreviewResult != EGridItemPreviewResult::Ready || !GEditor || GEditor->PlayWorld ||
		!PreviewViewport->PlayEventVFX(
			SelectedMedia->ProposedVFX, VFXVariant - 1, SelectedMedia->Event == TEXT("Attack"), false, bImpact ? &Target : nullptr, false, bImpact))
	{
		MediaStatus = LOCTEXT("VFXUnavailable", "Effet non disponible (asset, socket, scène ou PIE).");
		return FReply::Handled();
	}
	MediaStatus = LOCTEXT("VFXStarted", "Effet lancé sur la vue A — aperçu isolé.");
	return FReply::Handled();
}

FText SGridItemWorkshop::StrikeDetails() const
{
	const FString Outcome = !bStrikeHit ? TEXT("Raté") : bStrikeCritical ? TEXT("Critique") : TEXT("Touché");
	const FString Surface = StaticEnum<EGridAttackImpactSurface>()->GetNameStringByValue(static_cast<int64>(StrikeSurface));
	return FText::FromString(FString::Printf(TEXT("%s / %s — %s"),
		*Outcome, *Surface, bDelayedStrike ? TEXT("Cadence authorée") : TEXT("Impact immédiat")));
}

FReply SGridItemWorkshop::PlayStrike()
{
	StopMedia();
	if (!SelectedMedia || !PreviewViewport.IsValid() || PreviewResult != EGridItemPreviewResult::Ready ||
		!GEditor || GEditor->PlayWorld ||
		!Session.ResolveStrike(SelectedMedia->ActionId, bStrikeHit, bStrikeCritical, StrikeSurface, bDelayedStrike, StrikePlan))
	{
		MediaStatus = LOCTEXT("StrikeUnavailable", "Frappe rapprochée non résolue ; écouter les médias séparément.");
		return FReply::Handled();
	}
	if (!MotionTrial.Apply(SelectedMedia->ActionId, bDelayedStrike, StrikePlan))
	{
		MediaStatus = LOCTEXT("InvalidMotionTrial", "Proposition de mouvement invalide.");
		return FReply::Handled();
	}
	StrikePlan.ApplyMediaProposals(MediaChannels);
	if (!PrepareStrikeMedia(StrikePlan, StrikeAttackVariant, StrikeImpactVariant)) return FReply::Handled();
	StrikeContactPose = PreviewViewport->PrepareStrikeContact(ContactSettings);
	TimedPlayback = ETimedPlayback::Strike;
	StrikeClock.Start();
	EmitStrikeMedia(false);
	AdvanceStrike(0.f);
	return FReply::Handled();
}

bool SGridItemWorkshop::PrepareStrikeMedia(const FGridWorkshopStrikePlan& Plan, int32 AttackVariant, int32 ImpactVariant, bool bOffHand)
{
	const int32 AttackSystem = bOffHand ? OffAttackVFX : StrikeAttackVFX;
	const int32 ImpactSystem = bOffHand ? OffImpactVFX : StrikeImpactVFX;
	if ((Playback.bAudio && (!Playback.AcceptVariant(Plan.Profile.AttackAudio.Sounds.Num(), AttackVariant) ||
		!Playback.AcceptVariant(Plan.ImpactAudio().Sounds.Num(), ImpactVariant))) ||
		(Playback.bVFX && (!Playback.AcceptVariant(Plan.AttackVFX.Systems.Num(), AttackSystem) ||
		!Playback.AcceptVariant(Plan.ImpactVFX.Systems.Num(), ImpactSystem))))
	{
		MediaStatus = LOCTEXT("StrikeVariantInvalid", "Index audio ou Niagara hors des variantes de la frappe.");
		return false;
	}
	const auto Preload = [this](const auto& Ref)
	{
		if (UObject* Asset = Ref.LoadSynchronous()) StrikeAssets.Emplace(Asset);
	};
	if (Playback.bAudio)
	{
		if (Plan.Profile.AttackAudio.Sounds.IsValidIndex(AttackVariant - 1)) Preload(Plan.Profile.AttackAudio.Sounds[AttackVariant - 1]);
		if (Plan.ImpactAudio().Sounds.IsValidIndex(ImpactVariant - 1)) Preload(Plan.ImpactAudio().Sounds[ImpactVariant - 1]);
	}
	if (Playback.bVFX)
	{
		if (Plan.AttackVFX.Systems.IsValidIndex(AttackSystem - 1)) Preload(Plan.AttackVFX.Systems[AttackSystem - 1]);
		if (Plan.ImpactVFX.Systems.IsValidIndex(ImpactSystem - 1)) Preload(Plan.ImpactVFX.Systems[ImpactSystem - 1]);
	}
	return true;
}

FReply SGridItemWorkshop::PlayDual()
{
	StopMedia();
	FGridAttackResult MainResult;
	MainResult.bHit = bStrikeHit;
	MainResult.bCriticalHit = bStrikeCritical;
	FGridAttackResult OffResult;
	OffResult.bHit = bOffHit;
	OffResult.bCriticalHit = bOffCritical;
	if (Context != EGridWorkshopContext::Examination || !PreviewViewport.IsValid() ||
		PreviewResult != EGridItemPreviewResult::Ready || !GEditor || GEditor->PlayWorld ||
		!Session.ResolveDual(OffId, OffLevel, MainResult, OffResult, StrikeSurface, bFirstDefeatsTarget, DualPlan))
	{
		MediaStatus = LOCTEXT("DualUnavailable", "Paire ou scénario de double frappe non résolu.");
		return FReply::Handled();
	}
	for (auto& Strike : DualPlan.Strikes)
		Strike.Strike.ApplyMediaProposals(MediaChannels);
	if (!DualPlan.Strikes.IsEmpty() && !MotionTrial.Apply(DualPlan.Strikes[0].ActionId, true, DualPlan.Strikes[0].Strike))
	{
		StopMedia();
		MediaStatus = LOCTEXT("InvalidDualMotionTrial", "Proposition de mouvement de la main principale invalide.");
		return FReply::Handled();
	}
	DualPlan.Reschedule(ProposedStrikeInterval);
	for (const auto& Source : DualPlan.Strikes)
	{
		const bool bOff = Source.Hand == EGridEquipmentSlot::OffHand;
		if (!PrepareStrikeMedia(Source.Strike, bOff ? OffAttackVariant : StrikeAttackVariant,
			bOff ? OffImpactVariant : StrikeImpactVariant, bOff))
		{
			const FText Failure = MediaStatus;
			StopMedia();
			MediaStatus = Failure;
			return FReply::Handled();
		}
	}
	if (DualPlan.Strikes.Num() > 1 && !PreviewViewport->PrepareDualPreview(DualPlan.Strikes[1].View))
	{
		StopMedia();
		MediaStatus = LOCTEXT("DualMeshUnavailable", "Mesh de la main secondaire indisponible.");
		return FReply::Handled();
	}
	StrikeContactPose = PreviewViewport->PrepareStrikeContact(ContactSettings);
	TimedPlayback = ETimedPlayback::Dual;
	DualClock.Start(DualPlan);
	AdvanceDual(0.f);
	return FReply::Handled();
}

void SGridItemWorkshop::AdvanceDual(float Delta)
{
	if (!DualClock.bRunning) return;
	if (!PreviewViewport.IsValid() || !GEditor || GEditor->PlayWorld)
	{
		StopMedia();
		return;
	}
	TArray<FGridWorkshopDualEvent> Events;
	DualClock.Advance(DualPlan, Delta, Events);
	for (const auto& Source : DualPlan.Strikes)
	{
		const bool bOff = Source.Hand == EGridEquipmentSlot::OffHand;
		if (Playback.bMotion && DualClock.Elapsed >= Source.Timing.AttackAtSeconds && DualClock.Elapsed < Source.Timing.CompleteAtSeconds)
			PreviewViewport->UpdateEventMotion(Source.Strike.Profile, DualClock.Elapsed - Source.Timing.AttackAtSeconds, bOff);
		else PreviewViewport->StopHandMotion(bOff);
	}
	for (const auto& Event : Events)
	{
		const auto& Source = DualPlan.Strikes[Event.StrikeIndex];
		const bool bOff = Source.Hand == EGridEquipmentSlot::OffHand;
		const int32 Variant = bOff ? (Event.bImpact ? OffImpactVariant : OffAttackVariant)
			: (Event.bImpact ? StrikeImpactVariant : StrikeAttackVariant);
		auto& Voice = bOff ? (Event.bImpact ? OffImpactVoice : OffAttackVoice) : (Event.bImpact ? ImpactVoice : MediaAudio);
		EmitStrike(Source.Strike, Event.bImpact, Variant, Voice, bOff);
	}
	if (!DualClock.bRunning) PreviewViewport->StopEventMotion();
	FString Timeline;
	for (const auto& Source : DualPlan.Strikes)
	{
		Timeline += FString::Printf(TEXT("\n%s %s N%d : départ %.2f / impact %.2f / fin %.2f s"),
			Source.Hand == EGridEquipmentSlot::OffHand ? TEXT("OffHand") : TEXT("MainHand"),
			*Source.View.Item.ItemId.ToString(), Source.View.Item.ItemLevel,
			Source.Timing.AttackAtSeconds, Source.Timing.ImpactAtSeconds, Source.Timing.CompleteAtSeconds);
	}
	MediaStatus = FText::FromString(FString::Printf(TEXT("Double frappe : %.2f / %.2f s%s%s%s"),
		DualClock.Elapsed, DualPlan.Strikes.Last().Timing.CompleteAtSeconds, *Timeline,
		DualPlan.bFirstDefeatsTarget ? TEXT("\nPremier coup fatal : pas de seconde frappe") : TEXT(""),
		*StrikeWarnings));
}

void SGridItemWorkshop::EmitStrikeMedia(bool bImpact)
{
	EmitStrike(StrikePlan, bImpact, bImpact ? StrikeImpactVariant : StrikeAttackVariant,
		bImpact ? ImpactVoice : MediaAudio);
}

void SGridItemWorkshop::RecordMedia(const TCHAR* Stage, const TCHAR* Channel, int32 Index, int32 Count, const FSoftObjectPath& Path, bool bStarted)
{
	MediaTrace += FString::Printf(TEXT("%s / %s — %d/%d : %s | %s\n"), Stage, Channel, Index + 1, Count,
		Path.IsNull() ? TEXT("aucun asset") : *Path.ToString(),
		bStarted ? TEXT("requête de lecture acceptée") : TEXT("non démarré"));
}

void SGridItemWorkshop::EmitStrike(const FGridWorkshopStrikePlan& Plan, bool bImpact, int32 Variant,
	TStrongObjectPtr<UAudioComponent>& Voice, bool bOffHand)
{
	const auto& Audio = bImpact ? Plan.ImpactAudio() : Plan.Profile.AttackAudio;
	const auto& VFX = bImpact ? Plan.ImpactVFX : Plan.AttackVFX;
	const int32 Index = Variant - 1;
	const int32 SystemIndex = (bOffHand ? (bImpact ? OffImpactVFX : OffAttackVFX)
		: (bImpact ? StrikeImpactVFX : StrikeAttackVFX)) - 1;
	const TCHAR* Hand = bOffHand ? TEXT("OffHand") : TEXT("MainHand");
	const TCHAR* Phase = bImpact ? TEXT("Impact") : TEXT("Attaque");
	const FString Stage = FString::Printf(TEXT("%s %s"), Hand, Phase);
	if (Playback.bAudio)
	{
		const bool bValid = Audio.Sounds.IsValidIndex(Index);
		const bool bStarted = bValid && StartAudioVoice(Audio.Sounds[Index], Audio.VolumeMultiplier, FMath::Lerp(Audio.PitchMin, Audio.PitchMax, .5f), Voice);
		RecordMedia(*Stage, TEXT("Audio"), Index, Audio.Sounds.Num(), bValid ? Audio.Sounds[Index].ToSoftObjectPath() : FSoftObjectPath(), bStarted);
		if (!bStarted) StrikeWarnings += FString::Printf(TEXT("\n%s : audio %s"), *Stage, bValid ? TEXT("indisponible") : TEXT("non configuré"));
	}
	if (Playback.bVFX)
	{
		const bool bValid = VFX.Systems.IsValidIndex(SystemIndex);
		const bool bStarted =
			bValid && PreviewViewport->PlayEventVFX(VFX, SystemIndex, !bImpact, false, bImpact ? &StrikeContactPose : nullptr, bOffHand, bImpact);
		RecordMedia(*Stage, TEXT("Niagara"), SystemIndex, VFX.Systems.Num(), bValid ? VFX.Systems[SystemIndex].ToSoftObjectPath() : FSoftObjectPath(), bStarted);
		if (!bStarted) StrikeWarnings += FString::Printf(TEXT("\n%s : VFX %s"), *Stage, bValid ? TEXT("indisponible") : TEXT("non configuré"));
	}
}

void SGridItemWorkshop::AdvanceStrike(float Delta)
{
	if (!StrikeClock.bRunning) return;
	if (!PreviewViewport.IsValid() || !GEditor || GEditor->PlayWorld)
	{
		StopMedia();
		return;
	}
	const bool bImpact = StrikeClock.Advance(StrikePlan, Delta);
	if (Playback.bMotion) PreviewViewport->UpdateEventMotion(StrikePlan.Profile, StrikeClock.Elapsed);
	if (bImpact) EmitStrikeMedia(true);
	if (!StrikeClock.bRunning) PreviewViewport->StopEventMotion();
	MediaStatus = FText::FromString(FString::Printf(TEXT("%.2f / %.2f s | Contact %.2f s | %s%s"),
		StrikeClock.Elapsed, StrikePlan.EndSeconds, StrikePlan.ImpactSeconds,
		StrikeClock.bRunning ? TEXT("Lecture") : TEXT("Frappe terminée (médias en fin de lecture)"), *StrikeWarnings));
}

void SGridItemWorkshop::PreloadCue(const FGridAudioVariants& Audio, const FGridVFXVariants& VFX, int32 AudioIndex, int32 SystemIndex)
{
	if (Playback.bAudio && Audio.Sounds.IsValidIndex(AudioIndex))
	{
		if (USoundBase* Asset = Audio.Sounds[AudioIndex].LoadSynchronous()) StrikeAssets.Emplace(Asset);
	}
	if (Playback.bVFX && VFX.Systems.IsValidIndex(SystemIndex))
	{
		if (UNiagaraSystem* Asset = VFX.Systems[SystemIndex].LoadSynchronous()) StrikeAssets.Emplace(Asset);
	}
}

void SGridItemWorkshop::EmitCue(const FGridAudioVariants& Audio, const FGridVFXVariants& VFX, int32 AudioIndex,
	int32 SystemIndex, TStrongObjectPtr<UAudioComponent>& Voice, const TCHAR* Stage, const FTransform* CuePose)
{
	if (Playback.bAudio)
	{
		const bool bValid = Audio.Sounds.IsValidIndex(AudioIndex);
		const bool bStarted = bValid && StartAudioVoice(Audio.Sounds[AudioIndex], Audio.VolumeMultiplier, FMath::Lerp(Audio.PitchMin, Audio.PitchMax, .5f), Voice);
		RecordMedia(Stage, TEXT("Audio"), AudioIndex, Audio.Sounds.Num(), bValid ? Audio.Sounds[AudioIndex].ToSoftObjectPath() : FSoftObjectPath(), bStarted);
		if (!bStarted) StrikeWarnings += FString::Printf(TEXT("\n%s : audio %s"), Stage, bValid ? TEXT("indisponible") : TEXT("non configuré"));
	}
	if (Playback.bVFX)
	{
		const bool bValid = VFX.Systems.IsValidIndex(SystemIndex);
		const bool bStarted = bValid && PreviewViewport->PlayEventVFX(VFX, SystemIndex, false, false, CuePose);
		RecordMedia(Stage, TEXT("Niagara"), SystemIndex, VFX.Systems.Num(), bValid ? VFX.Systems[SystemIndex].ToSoftObjectPath() : FSoftObjectPath(), bStarted);
		if (!bStarted) StrikeWarnings += FString::Printf(TEXT("\n%s : VFX %s"), Stage, bValid ? TEXT("indisponible") : TEXT("non configuré"));
	}
}

FReply SGridItemWorkshop::PlayDefense()
{
	StopMedia();
	FGridWorkshopMediaChannel Channel;
	if (!SelectedMedia || !SelectedMedia->ActionId.IsNone() || !PreviewViewport.IsValid() ||
		PreviewResult != EGridItemPreviewResult::Ready || !GEditor || GEditor->PlayWorld ||
		!Session.ResolveDefense(SelectedMedia->Event, Channel) || Channel.PresentationId != SelectedMedia->PresentationId)
	{
		MediaStatus = LOCTEXT("DefenseUnavailable", "Défense non résolue.");
		return FReply::Handled();
	}
	const int32 AudioIndex = MediaVariant - 1;
	const int32 SystemIndex = VFXVariant - 1;
	if (!Playback.bAudio && !Playback.bVFX)
	{
		MediaStatus = LOCTEXT("DefenseNoMotion", "Cette défense ne possède pas de mouvement simulé ; activer Audio ou VFX.");
		return FReply::Handled();
	}
	if ((Playback.bAudio && !Playback.AcceptVariant(Channel.Audio.Sounds.Num(), MediaVariant)) ||
		(Playback.bVFX && !Playback.AcceptVariant(Channel.VFX.Systems.Num(), VFXVariant)))
	{
		MediaStatus = LOCTEXT("DefenseVariantInvalid", "Variante de défense hors limites.");
		return FReply::Handled();
	}
	PreloadCue(SelectedMedia->ProposedAudio, SelectedMedia->ProposedVFX, AudioIndex, SystemIndex);
	EmitCue(SelectedMedia->ProposedAudio, SelectedMedia->ProposedVFX, AudioIndex, SystemIndex, MediaAudio, *Channel.Event.ToString());
	const TCHAR* Scenario = Channel.bPreviewOnlyWithoutReserve
		? TEXT(" — audition expérimentale : aucune réserve magique en production, aucun déclenchement en combat.")
		: TEXT(" — démonstration : aucune absorption calculée.");
	MediaStatus = FText::FromString(FString::Printf(TEXT("Défense : %s | Réserve nominale physique %d / magique %d%s%s"),
		*Channel.Event.ToString(), Session.GetView().GetNominalPhysicalArmor(), Session.GetView().GetNominalMagicalArmor(), Scenario, *StrikeWarnings));
	return FReply::Handled();
}

FReply SGridItemWorkshop::PlayProjectile()
{
	StopMedia();
	if (!SelectedMedia || !PreviewViewport.IsValid() || PreviewResult != EGridItemPreviewResult::Ready ||
		!GEditor || GEditor->PlayWorld || !Session.ResolveProjectile(SelectedMedia->ActionId, ProjectileContactSeconds, bProjectileCollision, ProjectilePlan))
	{
		MediaStatus = LOCTEXT("ProjectileUnavailable", "Projectile non résolu.");
		return FReply::Handled();
	}
	if (!ProjectileVariants.Accept(ProjectilePlan, Playback))
	{
		MediaStatus = LOCTEXT("ProjectileVariantInvalid", "Index de projectile hors variantes authorées.");
		return FReply::Handled();
	}
	for (const auto& Channel : MediaChannels)
	{
		if (Channel->ActionId != SelectedMedia->ActionId)
			continue;
		if (Channel->Event == TEXT("ProjectileRelease"))
		{
			ProjectilePlan.Cues.ReleaseAudio = Channel->ProposedAudio;
			ProjectilePlan.Cues.ReleaseVFX = Channel->ProposedVFX;
		}
		else if (Channel->Event == TEXT("ProjectileCollision"))
		{
			ProjectilePlan.Cues.CollisionAudio = Channel->ProposedAudio;
			ProjectilePlan.Cues.CollisionVFX = Channel->ProposedVFX;
		}
		else if (Channel->Event == TEXT("ProjectileStop"))
			ProjectilePlan.Cues.StopVFX = Channel->ProposedVFX;
	}
	const auto& Cues = ProjectilePlan.Cues;
	PreloadCue(Cues.ReleaseAudio, Cues.ReleaseVFX, ProjectileVariants.ReleaseAudio - 1, ProjectileVariants.ReleaseVFX - 1);
	if (ProjectilePlan.bCollision)
		PreloadCue(Cues.CollisionAudio, Cues.CollisionVFX, ProjectileVariants.CollisionAudio - 1, ProjectileVariants.CollisionVFX - 1);
	PreloadCue(FGridAudioVariants(), Cues.StopVFX, 0, ProjectileVariants.StopVFX - 1);
	const int32 FlightIndex = ProjectileVariants.FlightVFX - 1;
	PreloadCue(FGridAudioVariants(), ProjectilePlan.FlightVFX, 0, FlightIndex);
	bool bTrailStarted = false;
	if (!PreviewViewport->StartProjectileFlight(ProjectilePlan, ContactSettings, bTrailStarted, Playback.bMotion, Playback.bVFX, FlightIndex))
	{
		StopMedia();
		MediaStatus = LOCTEXT("ProjectileMeshUnavailable", "Mesh de vol indisponible ou distance de contact invalide ; les médias isolés restent accessibles.");
		return FReply::Handled();
	}
	if (Playback.bVFX && !bTrailStarted)
	{
		StrikeWarnings += ProjectilePlan.FlightVFX.Systems.IsEmpty()
			? TEXT("\nFlight : VFX non configuré") : TEXT("\nFlight : VFX indisponible");
	}
	TimedPlayback = ETimedPlayback::Projectile;
	ProjectileClock.Start();
	const FTransform Launch = PreviewViewport->ProjectileCuePose(false);
	EmitCue(Cues.ReleaseAudio, Cues.ReleaseVFX, ProjectileVariants.ReleaseAudio - 1, ProjectileVariants.ReleaseVFX - 1, MediaAudio, TEXT("Release"), &Launch);
	if (Playback.bVFX)
	{
		const auto& Systems = ProjectilePlan.FlightVFX.Systems;
		RecordMedia(TEXT("Flight"), TEXT("Niagara"), FlightIndex, Systems.Num(),
			Systems.IsValidIndex(FlightIndex) ? Systems[FlightIndex].ToSoftObjectPath() : FSoftObjectPath(), bTrailStarted);
	}
	const double Distance = PreviewViewport->GetProjectileDistanceCm();
	MediaStatus = FText::FromString(FString::Printf(TEXT("Vol visuel — %s N%d | %.1f cm (%.2f case standard de 200 cm) | %.2f s%s"),
		*ProjectilePlan.ProjectileItemId.ToString(), ProjectilePlan.ProjectileItemLevel, Distance, Distance / 200., ProjectilePlan.ContactSeconds, *StrikeWarnings));
	return FReply::Handled();
}

void SGridItemWorkshop::AdvanceProjectile(float Delta)
{
	if (!ProjectileClock.bRunning) return;
	if (!PreviewViewport.IsValid() || !GEditor || GEditor->PlayWorld)
	{
		StopMedia();
		return;
	}
	const float Previous = ProjectileClock.Elapsed;
	const bool bFinished = ProjectileClock.Advance(ProjectilePlan, Delta);
	PreviewViewport->UpdateProjectileFlight(ProjectilePlan, ProjectileClock.Elapsed, ProjectileClock.Elapsed - Previous);
	if (!bFinished) return;
	const FTransform Contact = PreviewViewport->ProjectileCuePose(true, true);
	const FTransform End = PreviewViewport->ProjectileCuePose(true);
	PreviewViewport->StopProjectileFlight();
	const auto& Cues = ProjectilePlan.Cues;
	if (ProjectilePlan.bCollision)
	{
		EmitCue(Cues.CollisionAudio, Cues.CollisionVFX, ProjectileVariants.CollisionAudio - 1, ProjectileVariants.CollisionVFX - 1, ImpactVoice, TEXT("Collision"), &Contact);
	}
	// Stop is a VFX-only authored cue. Do not invent a stop sound.
	if (Playback.bVFX)
	{
		const int32 Index = ProjectileVariants.StopVFX - 1;
		const auto& Systems = Cues.StopVFX.Systems;
		const bool bValid = Systems.IsValidIndex(Index);
		const bool bStarted = bValid && PreviewViewport->PlayEventVFX(Cues.StopVFX, Index, false, false, &End);
		RecordMedia(TEXT("Stop"), TEXT("Niagara"), Index, Systems.Num(),
			bValid ? Systems[Index].ToSoftObjectPath() : FSoftObjectPath(), bStarted);
		if (!bStarted) StrikeWarnings += bValid ? TEXT("\nStop : VFX indisponible") : TEXT("\nStop : VFX non configuré");
	}
	const double Distance = PreviewViewport->GetProjectileDistanceCm();
	MediaStatus = FText::FromString(FString::Printf(TEXT("%s — %.1f cm (%.2f case standard) | Point : %s | Normale : %s%s"),
		ProjectilePlan.bCollision ? TEXT("Collision générique puis arrêt") : TEXT("Arrêt sans collision"),
		Distance, Distance / 200., *End.GetLocation().ToCompactString(),
		ProjectilePlan.bCollision ? *Contact.GetRotation().GetForwardVector().ToCompactString() : TEXT("non applicable"), *StrikeWarnings));
}

void SGridItemWorkshop::OnBeginPIE(bool)
{
	StopMedia();
	const bool bHadFinishTrial = FinishTrial.IsActive();
	FinishTrial.ResetAll();
	if (!Session.GetView().Item.PhysicalPrestige.System.IsNull())
	{
		PrestigeTrialN5 = Session.GetView().Item.PhysicalPrestige.StrengthN5;
		bShowPrestigeA = bShowPrestigeB = true;
		RefreshPrestigeTrial();
	}
	else if (bHadFinishTrial)
	{
		ApplyFinishTrial();
	}
}

void SGridItemWorkshop::RefreshRegistry(bool bInitial)
{
	bRefreshPending = false;
	PendingLevel = INDEX_NONE;
	PendingComparisonLevel = INDEX_NONE;
	Session.Rebuild();
	if (bInitial)
	{
		RestoreWorkspace(true);
		return;
	}
	RefreshList();
	RefreshSelection(true);
}

void SGridItemWorkshop::SaveWorkspace() const
{
	// A failed registry load must not erase the last usable workspace.
	if (!GConfig || GEditorPerProjectIni.IsEmpty() || Session.GetEntries().IsEmpty()) return;
	const auto Int = [](const TCHAR* Key, int32 Value) { GConfig->SetInt(WorkspaceSection, Key, Value, GEditorPerProjectIni); };
	const auto Bool = [](const TCHAR* Key, bool Value) { GConfig->SetBool(WorkspaceSection, Key, Value, GEditorPerProjectIni); };
	const auto String = [](const TCHAR* Key, const FString& Value) { GConfig->SetString(WorkspaceSection, Key, *Value, GEditorPerProjectIni); };
	Int(TEXT("Version"), WorkspaceVersion);
	String(TEXT("ItemId"), Session.GetSelectedId().ToString());
	Int(TEXT("Level"), PendingLevel == INDEX_NONE ? Session.GetSelectedLevel() : PendingLevel);
	String(TEXT("Search"), Search);
	Int(TEXT("Filter"), static_cast<int32>(Filter));
	Int(TEXT("SortMode"), static_cast<int32>(SortMode));
	Bool(TEXT("SortAscending"), bSortAscending);
	Int(TEXT("Context"), static_cast<int32>(Context));
	Int(TEXT("Lighting"), static_cast<int32>(Lighting));
	Bool(TEXT("Comparison"), bShowComparison);
	Bool(TEXT("Synchronized"), bSynchronizeViews);
	Int(TEXT("ComparisonLevel"), PendingComparisonLevel == INDEX_NONE ? ComparisonLevel : PendingComparisonLevel);
	Bool(TEXT("TechnicalView"), bTechnicalView);
	Bool(TEXT("LinkScale"), bLinkScale);
	for (const auto& Pair : WorkspaceAreas)
	{
		if (Pair.Value.IsValid()) Bool(*(TEXT("Section.") + Pair.Key.ToString()), Pair.Value->IsExpanded());
	}
	if (WorkspaceSplitter.IsValid())
	{
		for (int32 I = 0; I < UE_ARRAY_COUNT(DefaultPanelWeights); ++I)
			GConfig->SetDouble(WorkspaceSection, *FString::Printf(TEXT("Panel%d"), I), WorkspaceSplitter->SlotAt(I).GetSizeValue(), GEditorPerProjectIni);
	}
	if (PreviewViewport.IsValid()) SaveOrbit(TEXT("ViewA."), PreviewViewport->GetInspectionOrbit());
	if (ComparisonViewport.IsValid() && bShowComparison) SaveOrbit(TEXT("ViewB."), ComparisonViewport->GetInspectionOrbit());
	else Bool(TEXT("ViewB.Ready"), false);
	String(TEXT("ActionId"), SelectedMedia ? SelectedMedia->ActionId.ToString() : FString());
	String(TEXT("PresentationId"), SelectedMedia ? SelectedMedia->PresentationId.ToString() : FString());
	String(TEXT("Event"), SelectedMedia ? SelectedMedia->Event.ToString() : FString());
	SaveVariant(TEXT("AudioVariant"), SelectedMedia ? VariantPaths(SelectedMedia->Audio.Sounds) : TArray<FSoftObjectPath>(), MediaVariant);
	SaveVariant(TEXT("VFXVariant"), SelectedMedia ? VariantPaths(SelectedMedia->VFX.Systems) : TArray<FSoftObjectPath>(), VFXVariant);
	GConfig->Flush(false, GEditorPerProjectIni);
}

void SGridItemWorkshop::RestoreWorkspace(bool bUseSaved)
{
	const FWorkspaceReader Reader(bUseSaved);
	StopMedia();
	bRepeat = false;
	PendingLevel = PendingComparisonLevel = INDEX_NONE;
	if (bShowComparison) ToggleComparison();
	MediaChannels.Reset();
	SelectedMedia.Reset();
	MediaItemId = NAME_None;
	MotionTrial = FGridWorkshopMotionTrial();
	ContactSettings = FGridWorkshopContactSettings();
	Playback = FGridWorkshopPlaybackSettings();
	Search = Reader.String(TEXT("Search"));
	Filter = static_cast<EGridWorkshopFilter>(Reader.Int(TEXT("Filter"), 0, 0, static_cast<int32>(EGridWorkshopFilter::Other)));
	SortMode = static_cast<EGridWorkshopSort>(Reader.Int(TEXT("SortMode"), static_cast<int32>(EGridWorkshopSort::DisplayName),
		0, static_cast<int32>(EGridWorkshopSort::ItemId)));
	bSortAscending = Reader.Bool(TEXT("SortAscending"), true);
	Context = static_cast<EGridWorkshopContext>(Reader.Int(TEXT("Context"), 0, 0, static_cast<int32>(EGridWorkshopContext::Flight)));
	const EGridWorkshopContext RequestedContext = Context;
	bTechnicalView = Reader.Bool(TEXT("TechnicalView"), false);
	bLinkScale = Reader.Bool(TEXT("LinkScale"), false);
	bSynchronizeViews = Reader.Bool(TEXT("Synchronized"), true);
	ComparisonLevel = Reader.Int(TEXT("ComparisonLevel"), GridItemLevel::MaxArmament, 1, GridItemLevel::MaxArmament);
	SetLighting(static_cast<EGridWorkshopLighting>(Reader.Int(TEXT("Lighting"), 0, 0, static_cast<int32>(EGridWorkshopLighting::Dungeon))));

	for (const auto& Pair : WorkspaceAreas)
	{
		if (Pair.Value.IsValid())
			Pair.Value->SetExpanded(Reader.Bool(*(TEXT("Section.") + Pair.Key.ToString()), WorkspaceAreaDefaults.FindRef(Pair.Key)));
	}
	if (WorkspaceSplitter.IsValid())
	{
		float Weights[UE_ARRAY_COUNT(DefaultPanelWeights)];
		float Total = 0.f;
		for (int32 I = 0; I < UE_ARRAY_COUNT(DefaultPanelWeights); ++I)
		{
			Weights[I] = static_cast<float>(Reader.Number(*FString::Printf(TEXT("Panel%d"), I), DefaultPanelWeights[I], .05, 1.));
			Total += Weights[I];
		}
		for (int32 I = 0; I < UE_ARRAY_COUNT(DefaultPanelWeights); ++I)
			WorkspaceSplitter->SlotAt(I).SetSizeValue(Weights[I] / Total);
	}

	Session.ClearSelection();
	const FName SavedId = Reader.Name(TEXT("ItemId"));
	const auto* SavedEntry = Session.GetEntries().FindByPredicate([SavedId](const auto& Entry) { return Entry->Id == SavedId && Entry->bResolved; });
	bool bRestoredItem = SavedEntry && Session.Select(SavedId);
	if (!bRestoredItem)
	{
		Session.Filter(Search, Filter, Filtered);
		FGridItemWorkshopSession::SortEntries(Filtered, SortMode, bSortAscending);
		const auto* First = Filtered.FindByPredicate([](const auto& Entry) { return Entry->bResolved; });
		if (!First)
		{
			Search.Reset();
			Filter = EGridWorkshopFilter::All;
			Session.Filter(Search, Filter, Filtered);
			FGridItemWorkshopSession::SortEntries(Filtered, SortMode, bSortAscending);
			First = Filtered.FindByPredicate([](const auto& Entry) { return Entry->bResolved; });
		}
		if (First) Session.Select((*First)->Id);
	}
	if (bRestoredItem && Session.GetView().HasLevel())
		Session.SelectLevel(Reader.Int(TEXT("Level"), Session.GetSelectedLevel(), 1, GridItemLevel::MaxArmament));
	if (WorkspaceSearch.IsValid()) WorkspaceSearch->SetText(FText::FromString(Search));
	RefreshList();
	RefreshSelection(true);
	if (bRestoredItem)
	{
		const FName Action = Reader.Name(TEXT("ActionId"));
		const FName Presentation = Reader.Name(TEXT("PresentationId"));
		const FName Event = Reader.Name(TEXT("Event"));
		const auto* Channel = MediaChannels.FindByPredicate([Action, Presentation, Event](const auto& Row)
		{
			return Row->ActionId == Action && Row->PresentationId == Presentation && Row->Event == Event;
		});
		if (Channel)
		{
			SelectMedia(*Channel);
			if (MediaCombo.IsValid()) MediaCombo->SetSelectedItem(*Channel);
			MediaVariant = RestoreVariant(Reader, TEXT("AudioVariant"), VariantPaths(SelectedMedia->Audio.Sounds));
			VFXVariant = RestoreVariant(Reader, TEXT("VFXVariant"), VariantPaths(SelectedMedia->VFX.Systems));
		}
	}
	if (Reader.Bool(TEXT("Comparison"), false) && Session.GetView().HasLevel()) ToggleComparison();
	if (bRestoredItem && Context == RequestedContext)
	{
		RestoreOrbit(Reader, TEXT("ViewA."), *PreviewViewport);
		if (ComparisonViewport.IsValid() && !bSynchronizeViews)
			RestoreOrbit(Reader, TEXT("ViewB."), *ComparisonViewport);
	}
	LinkViews();
	UpdateContactPreview();
}

FReply SGridItemWorkshop::ResetWorkspace()
{
	if (!GEditor || GEditor->PlayWorld) return FReply::Handled();
	if (FMessageDialog::Open(EAppMsgType::YesNo, LOCTEXT("ResetWorkspaceConfirm",
		"Restaurer la disposition initiale ? Les propositions locales non reportées seront abandonnées. Aucun asset ne sera modifié.")) != EAppReturnType::Yes)
		return FReply::Handled();
	if (GConfig && !GEditorPerProjectIni.IsEmpty())
	{
		GConfig->EmptySection(WorkspaceSection, GEditorPerProjectIni);
		GConfig->Flush(false, GEditorPerProjectIni);
	}
	RestoreWorkspace(false);
	SaveWorkspace();
	return FReply::Handled();
}

TSharedRef<SWidget> SGridItemWorkshop::MakeSortControls()
{
	const auto Label = [](EGridWorkshopSort Mode)
	{
		switch (Mode)
		{
		case EGridWorkshopSort::ArchetypeId: return LOCTEXT("SortARM", "Identifiant ARMXXX");
		case EGridWorkshopSort::ItemId: return LOCTEXT("SortItemId", "Identifiant technique");
		default: return LOCTEXT("SortName", "Nom affiché");
		}
	};
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 4, 0)
		[SNew(STextBlock).Text(LOCTEXT("SortBy", "Trier par"))]
		+ SHorizontalBox::Slot().FillWidth(1)
		[
			SNew(SComboButton)
			.ToolTipText(LOCTEXT("SortHint", "Nom localisé, ARMXXX (armements d'abord), ou ItemId technique."))
			.OnGetMenuContent_Lambda([this, Label]()
			{
				FMenuBuilder Menu(true, nullptr);
				for (const auto Mode : { EGridWorkshopSort::DisplayName, EGridWorkshopSort::ArchetypeId, EGridWorkshopSort::ItemId })
				{
					Menu.AddMenuEntry(Label(Mode), FText::GetEmpty(), FSlateIcon(),
						FUIAction(FExecuteAction::CreateLambda([this, Mode]()
						{
							SortMode = Mode;
							RefreshList();
						})));
				}
				return Menu.MakeWidget();
			})
			.ButtonContent()
			[SNew(STextBlock).AutoWrapText(true).Text_Lambda([this, Label]() { return Label(SortMode); })]
		]
		+ SHorizontalBox::Slot().AutoWidth().Padding(4, 0, 0, 0)
		[
			SNew(SButton)
			.Text_Lambda([this]() { return bSortAscending ? LOCTEXT("SortAZ", "A–Z") : LOCTEXT("SortZA", "Z–A"); })
			.ToolTipText(LOCTEXT("SortDirection", "Inverser le sens du tri"))
			.OnClicked_Lambda([this]()
			{
				bSortAscending = !bSortAscending;
				RefreshList();
				return FReply::Handled();
			})
		];
}

void SGridItemWorkshop::RefreshList()
{
	Session.Filter(Search, Filter, Filtered);
	FGridItemWorkshopSession::SortEntries(Filtered, SortMode, bSortAscending);
	if (!ItemList.IsValid())
	{
		return;
	}
	ItemList->RequestListRefresh();
	const TSharedPtr<FGridWorkshopEntry>* Found = Filtered.FindByPredicate(
		[this](const TSharedPtr<FGridWorkshopEntry>& Entry) { return Entry->Id == Session.GetSelectedId(); });
	if (Found)
	{
		ItemList->SetSelection(*Found, ESelectInfo::Direct);
	}
	else
	{
		ItemList->ClearSelection();
	}
}

void SGridItemWorkshop::RefreshSelection(bool bRecenter)
{
	ReportNotes.Reset();
	RefreshMedia();
	FinishTrial.Begin(Session.GetView());
	if (PrestigeTrialItemId != Session.GetSelectedId())
	{
		PrestigeTrialItemId = Session.GetSelectedId();
		const float Canonical = Session.GetView().Item.PhysicalPrestige.StrengthN5;
		PrestigeTrialN5 = Canonical > 0.f ? Canonical : 1.f;
		bShowPrestigeA = bShowPrestigeB = true;
	}
	const bool bContextUnavailable = Context != EGridWorkshopContext::Examination && !FGridWorkshopContext::CanShow(Session.GetView(), Context);
	if (bContextUnavailable)
	{
		Context = EGridWorkshopContext::Examination;
	}
	PreviewResult = PreviewViewport->Display(ProjectPrestige(Session.GetView(), false), bRecenter, Context);
	UpdateContactPreview();
	UpdateAssets();
	RefreshDetailsNativeControls();
	if (ArtDisplayedId != Session.GetView().Item.ArchetypeId) RefreshArtProgressControls();
	DetailsText = BuildDetails(Session.GetView(), *PreviewViewport, PreviewResult);
	if (bRecenter || bContextUnavailable || !Session.GetView().HasLevel())
	{
		RefreshComparison(bRecenter);
	}
	else if (bShowComparison && bSynchronizeViews)
	{
		ComparisonViewport->MatchFraming(*PreviewViewport);
	}
}

void SGridItemWorkshop::OnAssetChanged(UObject* Object, FPropertyChangedEvent&)
{
	bRefreshPending |= IsProjectAsset(Object);
}

void SGridItemWorkshop::OnAssetTransacted(UObject* Object, const FTransactionObjectEvent&)
{
	bRefreshPending |= IsProjectAsset(Object);
}

void SGridItemWorkshop::OnSelection(TSharedPtr<FGridWorkshopEntry> Entry, ESelectInfo::Type SelectInfo)
{
	if (!Entry.IsValid() || SelectInfo == ESelectInfo::Direct)
	{
		return;
	}
	PendingLevel = INDEX_NONE;
	PendingComparisonLevel = INDEX_NONE;
	Session.Select(Entry->Id);
	RefreshSelection(true);
}

TSharedRef<ITableRow> SGridItemWorkshop::MakeItemRow(TSharedPtr<FGridWorkshopEntry> Entry, const TSharedRef<STableViewBase>& Owner)
{
	const FString Prefix = Entry->ArchetypeId.IsNone() ? Entry->Id.ToString() : Entry->ArchetypeId.ToString();
	const FString Text = FString::Printf(TEXT("%s — %s%s"), *Prefix, *Entry->Name.ToString(), Entry->bResolved ? TEXT("") : TEXT(" [!]"));
	return SNew(STableRow<TSharedPtr<FGridWorkshopEntry>>, Owner)
	[
		SNew(STextBlock).Text_Lambda([this, Entry, Text]()
		{
			const auto* Record = ArtProgress.IsReady() ? ArtProgress.Find(Entry->ArchetypeId) : nullptr;
			return FText::FromString(Text + (Record ? (Record->bAccepted ? TEXT(" [OK art]") : TEXT(" [art …]")) : TEXT("")));
		}).ToolTipText(FText::FromName(Entry->Id))
	];
}

TSharedRef<SWidget> SGridItemWorkshop::MakeArtProgressControls()
{
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(STextBlock).AutoWrapText(true).Text(LOCTEXT("ArtIntro", "Décisions de production (hors gameplay). Les tests techniques ne valident pas l'art. Enregistrez avant de fermer ; les brouillons sont temporaires. Commit Git manuel."))
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)[SAssignNew(ArtProgressHost, SBox)]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 3)
		[
			SNew(SButton).Text(LOCTEXT("ArtSave", "Enregistrer le suivi artistique"))
			.IsEnabled_Lambda([this]() { return ArtProgress.IsReady() && ArtProgress.IsDirty() && GEditor && !GEditor->PlayWorld; })
			.OnClicked(this, &SGridItemWorkshop::SaveArtProgress)
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SButton).Text(LOCTEXT("ArtReload", "Recharger le suivi depuis le disque"))
			.IsEnabled_Lambda([]() { return GEditor && !GEditor->PlayWorld; })
			.OnClicked(this, &SGridItemWorkshop::ReloadArtProgress)
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(STextBlock).AutoWrapText(true).Text_Lambda([this]() { return ArtStatus; })
		];
}

void SGridItemWorkshop::RefreshArtProgressControls()
{
	if (!ArtProgressHost.IsValid()) return;
	const auto& View = Session.GetView();
	ArtDisplayedId = View.IsValid() ? View.Item.ArchetypeId : NAME_None;
	const FName Id = ArtDisplayedId;
	if (!ArtProgress.IsReady() || !ArtProgress.Find(Id))
	{
		ArtProgressHost->SetContent(SNew(STextBlock).AutoWrapText(true).Text(ArtProgress.IsReady()
			? LOCTEXT("ArtNotARM", "Sélectionnez un armement actif du manifeste.")
			: LOCTEXT("ArtReadError", "Suivi indisponible : rechargez le fichier après correction.")));
		return;
	}

	const auto Enabled = [this, Id]() { return GEditor && !GEditor->PlayWorld && ArtProgress.IsReady() && ArtProgress.Find(Id); };
	const FText Labels[] = {
		LOCTEXT("ArtGeometry", "Géométrie et dimensions"), LOCTEXT("ArtPBR", "Matériaux et textures PBR"),
		LOCTEXT("ArtPlacement", "Positionnement et référentiels"), LOCTEXT("ArtAudio", "Effets sonores"),
		LOCTEXT("ArtNiagara", "Effets Niagara"), LOCTEXT("ArtMotion", "Mouvement et cadence"),
		LOCTEXT("ArtContexts", "Contextes applicables"), LOCTEXT("ArtWorkshop", "Recette atelier"),
		LOCTEXT("ArtPIE", "Recette en jeu"), LOCTEXT("ArtDocumentation", "Documentation ARMXXX"),
		FText::FromString(TEXT("N1")), FText::FromString(TEXT("N2")), FText::FromString(TEXT("N3")),
		FText::FromString(TEXT("N4")), FText::FromString(TEXT("N5"))
	};
	static_assert(UE_ARRAY_COUNT(Labels) == FGridArtRecord::CheckCount);
	const auto StatusText = [](EGridArtCheck State)
	{
		if (State == EGridArtCheck::Validated) return LOCTEXT("ArtValidated", "Validé");
		if (State == EGridArtCheck::NotApplicable) return LOCTEXT("ArtNA", "N/A");
		return LOCTEXT("ArtPending", "À faire / revoir");
	};
	TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox);
	Rows->AddSlot().AutoHeight().Padding(0, 4)
	[
		SNew(STextBlock).AutoWrapText(true).Text_Lambda([this, Id]()
		{
			const auto* Record = ArtProgress.Find(Id);
			if (!Record) return FText::GetEmpty();
			return FText::Format(LOCTEXT("ArtRecordHeader", "{0} — {1}\nContrôles renseignés : {2}/15"),
				FText::FromName(Id), Record->bAccepted ? LOCTEXT("ArtAccepted", "Acceptation artistique acquise") : LOCTEXT("ArtUnaccepted", "Non accepté"),
				FText::AsNumber(Record->Completed()));
		})
	];
	for (int32 I = 0; I < FGridArtRecord::CheckCount; ++I)
	{
		if (I == 10)
			Rows->AddSlot().AutoHeight().Padding(0, 6)[SNew(STextBlock).Font(FAppStyle::GetFontStyle("BoldFont")).Text(LOCTEXT("ArtLevels", "Progression artistique N1–N5"))];
		Rows->AddSlot().AutoHeight().Padding(0, 2)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
			[SNew(STextBlock).AutoWrapText(true).Text(Labels[I])]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SComboButton).IsEnabled_Lambda(Enabled)
				.OnGetMenuContent_Lambda([this, Id, I, Enabled, StatusText]()
				{
					FMenuBuilder Menu(true, nullptr);
					for (const auto State : { EGridArtCheck::Pending, EGridArtCheck::Validated, EGridArtCheck::NotApplicable })
					{
						if (State == EGridArtCheck::NotApplicable && (I == 7 || I == 8 || I >= 10)) continue;
						Menu.AddMenuEntry(StatusText(State), FText::GetEmpty(), FSlateIcon(),
							FUIAction(FExecuteAction::CreateLambda([this, Id, I, State, Enabled]()
							{
								if (Enabled()) ArtProgress.SetCheck(Id, I, State);
							})));
					}
					return Menu.MakeWidget();
				})
				.ButtonContent()
				[
					SNew(STextBlock).Text_Lambda([this, Id, I, StatusText]()
					{
						const auto* Record = ArtProgress.Find(Id);
						return Record ? StatusText(Record->Checks[I]) : FText::GetEmpty();
					})
				]
			]
		];
	}
	for (const bool bEvidence : { true, false })
	{
		Rows->AddSlot().AutoHeight().Padding(0, 5, 0, 1)
		[SNew(STextBlock).Text(bEvidence ? LOCTEXT("ArtEvidence", "Fiche / preuve de recette") : LOCTEXT("ArtNotes", "Observations artistiques"))];
		Rows->AddSlot().AutoHeight()
		[
			SNew(SEditableTextBox).IsEnabled_Lambda(Enabled)
			.Text_Lambda([this, Id, bEvidence]()
			{
				const auto* Record = ArtProgress.Find(Id);
				return Record ? FText::FromString(bEvidence ? Record->Evidence : Record->Notes) : FText::GetEmpty();
			})
			.OnTextCommitted_Lambda([this, Id, bEvidence, Enabled](const FText& Text, ETextCommit::Type)
			{
				if (Enabled()) ArtProgress.SetText(Id, bEvidence, Text.ToString());
			})
		];
	}
	Rows->AddSlot().AutoHeight().Padding(0, 6)
	[
		SNew(SButton)
		.Text_Lambda([this, Id]()
		{
			const auto* Record = ArtProgress.Find(Id);
			return Record && Record->bAccepted ? LOCTEXT("ArtReopen", "Rouvrir la recette artistique") : LOCTEXT("ArtAccept", "Accepter la recette artistique");
		})
		.IsEnabled_Lambda([this, Id, Enabled]()
		{
			const auto* Record = ArtProgress.Find(Id);
			return Enabled() && Record && (Record->bAccepted || Record->IsReady());
		})
		.OnClicked_Lambda([this, Id, Enabled]()
		{
			const auto* Record = ArtProgress.Find(Id);
			if (!Enabled() || !Record) return FReply::Handled();
			const bool bAccept = !Record->bAccepted;
			if (FMessageDialog::Open(EAppMsgType::YesNo, bAccept
				? LOCTEXT("ArtConfirmAccept", "Confirmer l'acceptation artistique globale de cet armement ?")
				: LOCTEXT("ArtConfirmReopen", "Rouvrir la recette de cet armement ?")) == EAppReturnType::Yes && Enabled())
				ArtProgress.SetAccepted(Id, bAccept);
			return FReply::Handled();
		})
	];
	Rows->AddSlot().AutoHeight()[SNew(STextBlock).AutoWrapText(true).Text(LOCTEXT("ArtAcceptHint",
		"Acceptation : contrôles renseignés, niveaux et recettes validés, preuve non vide. N/A uniquement si réellement inapplicable. Modifier un contrôle rouvre la recette."))];
	ArtProgressHost->SetContent(Rows);
}

FReply SGridItemWorkshop::SaveArtProgress()
{
	if (!GEditor || GEditor->PlayWorld || !ArtProgress.IsReady() || !ArtProgress.IsDirty()) return FReply::Handled();
	if (FMessageDialog::Open(EAppMsgType::YesNo, LOCTEXT("ArtSaveConfirm",
		"Enregistrer toutes les modifications du suivi artistique dans Config/Armement/WeaponArtisticProgress.csv ? Aucun Data Asset ne sera modifié.")) != EAppReturnType::Yes)
		return FReply::Handled();
	FString Error;
	ArtStatus = ArtProgress.Save(Error) ? LOCTEXT("ArtSaved", "Suivi enregistré. Vérifiez le diff Git avant commit.") : FText::FromString(Error);
	return FReply::Handled();
}

FReply SGridItemWorkshop::ReloadArtProgress()
{
	if (!GEditor || GEditor->PlayWorld) return FReply::Handled();
	if (ArtProgress.IsDirty() && FMessageDialog::Open(EAppMsgType::YesNo,
		LOCTEXT("ArtDiscard", "Abandonner les modifications non enregistrées du suivi artistique ?")) != EAppReturnType::Yes)
		return FReply::Handled();
	FString Error;
	ArtStatus = ArtProgress.Reload(Error) ? LOCTEXT("ArtReloaded", "Suivi artistique rechargé.") : FText::FromString(Error);
	RefreshArtProgressControls();
	return FReply::Handled();
}

void SGridItemWorkshop::QueueLevel(int32 Level)
{
	if (Session.GetView().HasLevel())
	{
		PendingLevel = FMath::Clamp(Level, 1, GridItemLevel::MaxArmament);
	}
}

FText SGridItemWorkshop::BuildDetails(const FGridItemInspectionView& View, const SGridItemWorkshopViewport& Viewport, EGridItemPreviewResult Result) const
{
	if (!View.IsValid())
	{
		const FString Error = Session.GetError();
		return Error.IsEmpty() ? FText::Format(LOCTEXT("Invalid", "Aucune projection valide. Résolution : {0}"),
			FText::FromString(StaticEnum<EGridItemResolveError>()->GetNameStringByValue(static_cast<int64>(View.Item.Error)))) : FText::FromString(Error);
	}
	const FGridResolvedItem& Item = View.Item;
	FString Details = FString::Printf(TEXT("%s\n%s\n\nItemId : %s\nPoids : %.3f kg\n%s\n"),
		*Item.DisplayName.ToString(), *Item.Description.ToString(), *Item.ItemId.ToString(), Item.WeightKg,
		View.bCanRead ? TEXT("Objet lisible") : TEXT(""));
	if (View.HasLevel())
	{
		Details += FString::Printf(TEXT("\n%s — N%d\nFinition : %s\nRugosité × %.3f\nNormales × %.3f\nTeinte : %s\n"),
			*Item.ArchetypeId.ToString(), Item.ItemLevel, *Item.WeaponFinish.FinishId.ToString(), Item.WeaponFinish.RoughnessScale,
			Item.WeaponFinish.NormalScale, *Item.WeaponFinish.Tint.ToString());
		if (!Item.WeaponFinish.ProgressionMaterial.IsNull())
		{
			Details += FString::Printf(TEXT("Progression localisée : %s / %s\nRugosité lame : %+.3f\nGravures × %.3f\nEngravingGoldAmount : %.3f\nGuardFinish : %.3f\nGripFinish : %.3f\nPommelFinish : %.3f\n"),
				*Item.WeaponFinish.ProgressionMaterial.ToSoftObjectPath().ToString(),
				*Item.WeaponFinish.ProgressionMaterialSlot.ToString(), Item.WeaponFinish.BladeRoughnessDelta, Item.WeaponFinish.EngravingHighlight,
				Item.WeaponFinish.EngravingGoldAmount, Item.WeaponFinish.GuardFinish, Item.WeaponFinish.GripFinish, Item.WeaponFinish.PommelFinish);
		}
		else
		{
			Details += TEXT("Progression fine non authorée à ce stade.\n");
		}
	}
	if (View.HasAttackStats())
	{
		const auto& W = Item.Weapon;
		Details += FString::Printf(TEXT("\nDégâts : %dd%d %+d\nPrécision : %+d\nPA : %d\nPortée : %d cases\n"),
			W.DamageDice.DiceCount, W.DamageDice.DiceSides, W.DamageDice.FlatBonus, W.AccuracyBonus, W.ActionPointCost, W.RangeCells);
	}
	if (View.HasProtection())
	{
		Details += FString::Printf(TEXT("\nProtection nominale physique : %d\nProtection nominale magique : %d\n"),
			View.GetNominalPhysicalArmor(), View.GetNominalMagicalArmor());
	}
	if (View.HasEquipment() && !Item.bIsArmament)
	{
		Details += TEXT("\nÉquipement non ARM :\n");
		for (EGridEquipmentSlot Slot : Item.NonArmEquipmentSlots)
		{
			Details += StaticEnum<EGridEquipmentSlot>()->GetNameStringByValue(static_cast<int64>(Slot)) + TEXT("\n");
		}
	}
	if (View.HasActionBindings())
	{
		Details += TEXT("\nActions configurées :\n");
		for (const FGridItemActionBinding& Binding : Item.AvailableActions)
		{
			Details += Binding.ActionId.ToString() + TEXT(" / ") + Binding.PresentationId.ToString() + TEXT("\n");
		}
	}
	if (Context == EGridWorkshopContext::Held)
	{
		Details += TEXT("\nMain : mesh équipé émetteur, sans pose du personnage ni lumière active simulée.\n");
	}
	else if (Context == EGridWorkshopContext::Flight)
	{
		Details += TEXT("\nVol : pose statique de lancement d'un objet physique, animation réservée au simulateur.\n");
	}
	else if (FGridWorkshopContext::HasFloor(Context))
	{
		Details += TEXT("\nSupport technique à l'échelle native, pose statique sans simulation de chute.\n");
	}
	if (Viewport.HasStageError())
	{
		Details += TEXT("\nSupport de décor indisponible.\n");
	}
	if (Result == EGridItemPreviewResult::MissingOrnament)
	{
		Details += TEXT("\nOrnement introuvable : présentation incomplète refusée.\n");
	}
	else if (Result != EGridItemPreviewResult::Ready)
	{
		Details += TEXT("\nMesh non affiché : ressource manquante ou hôte invalide.\n");
	}
	if (!Item.OrnamentMesh.IsNull())
	{
		Details += FString::Printf(TEXT("\nOrnement monde : %s\nTransform local : %s\n"),
			*Item.OrnamentMesh.ToSoftObjectPath().ToString(), *Item.OrnamentTransform.ToString());
	}
	Details += FString::Printf(TEXT("\nMesh monde : %s\nTransform : %s\nEffets persistants configurés : %d\n"),
		*Item.WorldMesh.ToSoftObjectPath().ToString(), *Item.WorldVisualTransform.ToString(), Item.VisualEffects.Effects.Num());
	UStaticMeshComponent* Mesh = Viewport.GetMesh();
	if (Mesh && Mesh->GetStaticMesh())
	{
		Details += FString::Printf(TEXT("\nMesh affiché : %s\nDimensions (AABB, cm) : %s\n"), *Mesh->GetStaticMesh()->GetName(), *(Mesh->Bounds.BoxExtent * 2.0).ToString());
		const TArray<FName> SlotNames = Mesh->GetMaterialSlotNames();
		for (int32 Slot = 0; Slot < Mesh->GetNumMaterials(); ++Slot)
		{
			const UMaterialInterface* Material = Mesh->GetMaterial(Slot);
			Details += FString::Printf(TEXT("\nSlot %d : %s\n%s\n"), Slot, SlotNames.IsValidIndex(Slot) ? *SlotNames[Slot].ToString() : TEXT(""),
				Material ? *Material->GetName() : TEXT("—"));
			if (!Material)
			{
				continue;
			}
			if (const UMaterialInterface* Base = Mesh->GetStaticMesh()->GetMaterial(Slot))
			{
				Details += TEXT("  Source : ") + Base->GetPathName() + TEXT("\n");
				if (const UMaterialInstance* Instance = Cast<UMaterialInstance>(Base))
				{
					if (Instance->Parent)
					{
						Details += TEXT("  Parent : ") + Instance->Parent->GetPathName() + TEXT("\n");
					}
				}
			}
			for (const FName Parameter : { FName(TEXT("RoughnessMultiplier")), FName(TEXT("RoughnessOverride")), FName(TEXT("NormalStrength")), FName(TEXT("Blade_RoughnessDelta")), FName(TEXT("EngravingHighlight")), FName(TEXT("EngravingGoldAmount")), FName(TEXT("GuardFinish")), FName(TEXT("GripFinish")), FName(TEXT("PommelFinish")) })
			{
				float Value = 0.0f;
				if (Material->GetScalarParameterValue(FMaterialParameterInfo(Parameter), Value))
				{
					Details += FString::Printf(TEXT("  %s : %.3f\n"), *Parameter.ToString(), Value);
				}
			}
			FLinearColor Tint;
			if (Material->GetVectorParameterValue(FMaterialParameterInfo(TEXT("BaseColorTint")), Tint))
			{
				Details += TEXT("  BaseColorTint : ") + Tint.ToString() + TEXT("\n");
			}
		}
	}
	return FText::FromString(Details);
}

TSharedRef<SWidget> SGridItemWorkshop::MakeReportControls()
{
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(STextBlock).AutoWrapText(true).Text(LOCTEXT("ReportNotes", "Observations de recette — objet/niveau/contexte courant"))
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SMultiLineEditableTextBox).AutoWrapText(true)
			.Text_Lambda([this]() { return FText::FromString(ReportNotes); })
			.OnTextChanged_Lambda([this](const FText& Text) { ReportNotes = Text.ToString(); })
			.IsEnabled_Lambda([this]() { return Session.GetView().IsValid() && GEditor && !GEditor->PlayWorld; })
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(STextBlock).AutoWrapText(true).Text(LOCTEXT("ReportHint", "Exporter avant changement d'objet, de niveau, de contexte ou actualisation : notes et essais temporaires. Fichiers dans Saved/DevTemp/Inspection."))
		];
}

bool SGridItemWorkshop::CanExportReport() const
{
	return Session.GetView().IsValid() && !bRefreshPending && PendingLevel == INDEX_NONE &&
		PendingComparisonLevel == INDEX_NONE && GEditor && !GEditor->PlayWorld;
}

FGridWorkshopReport SGridItemWorkshop::BuildReport() const
{
	FGridWorkshopReport Report;
	const auto& Item = Session.GetView().Item;
	const auto N = [](double Value) { return FGridWorkshopReport::Number(Value); };
	const auto YesNo = [](bool bValue) { return bValue ? TEXT("Oui") : TEXT("Non"); };
	Report.Add(TEXT("Identité"), TEXT("UTC"), FDateTime::UtcNow().ToIso8601());
	Report.Add(TEXT("Identité"), TEXT("ItemId"), Item.ItemId.ToString());
	Report.Add(TEXT("Identité"), TEXT("ARM"), Item.ArchetypeId.ToString());
	Report.Add(TEXT("Identité"), TEXT("Nom"), Item.DisplayName.ToString());
	Report.Add(TEXT("Identité"), TEXT("Niveau A"), FString::FromInt(Item.ItemLevel));
	Report.Add(TEXT("Identité"), TEXT("Niveau B"), bShowComparison ? FString::FromInt(ComparisonLevel) : FString(TEXT("Non affiché")));
	const TCHAR* ContextNames[] = {TEXT("Examen"), TEXT("Sol"), TEXT("Décor"), TEXT("Main"), TEXT("Vol")};
	const TCHAR* LightingNames[] = {TEXT("Studio"), TEXT("Torche"), TEXT("Donjon")};
	Report.Add(TEXT("Identité"), TEXT("Contexte"), ContextNames[static_cast<int32>(Context)]);
	Report.Add(TEXT("Identité"), TEXT("Éclairage"), LightingNames[static_cast<int32>(Lighting)]);
	Report.Add(TEXT("Identité"), TEXT("Preview prêt"), YesNo(PreviewResult == EGridItemPreviewResult::Ready));
	Report.Add(TEXT("Finition"), TEXT("Matériau / slot"), Item.WeaponFinish.ProgressionMaterial.ToSoftObjectPath().ToString(),
		{}, Item.WeaponFinish.ProgressionMaterialSlot.ToString());
	for (int32 I = 0; I < static_cast<int32>(EGridWorkshopFinishField::Count); ++I)
	{
		const auto Field = static_cast<EGridWorkshopFinishField>(I);
		const bool bSupported = FinishTrial.Matches(Session.GetView()) && FinishTrial.Supports(Field);
		Report.Add(TEXT("Finition"), FGridWorkshopFinishTrial::Parameter(Field).ToString(),
			bSupported ? N(FinishTrial.OriginalValue(Field)) : FString(TEXT("Non raccordé")),
			bSupported ? N(FinishTrial.ProposedValue(Field)) : FString(),
			bSupported && Context == EGridWorkshopContext::Examination ? FinishTrialDetails(Field).ToString() : FString(TEXT("Pas de mesure MID dans ce contexte")));
	}
	Report.Add(TEXT("Finition"), TEXT("Portée"), TEXT("Valeurs au niveau courant, pas endpoints N5"));
	if (SelectedMedia)
	{
		const auto& C = *SelectedMedia;
		Report.Add(TEXT("Canal"), TEXT("Action / présentation / événement"), C.ActionId.ToString(), C.PresentationId.ToString(), C.Event.ToString());
		Report.Add(TEXT("Canal"), TEXT("Audio"), NativePropertyPath(false).ToString());
		Report.Add(TEXT("Canal"), TEXT("Niagara"), NativePropertyPath(true).ToString());
		Report.Add(TEXT("Audio"), TEXT("VolumeMultiplier"), N(C.Audio.VolumeMultiplier), N(C.ProposedAudio.VolumeMultiplier));
		Report.Add(TEXT("Audio"), TEXT("PitchMin"), N(C.Audio.PitchMin), N(C.ProposedAudio.PitchMin));
		Report.Add(TEXT("Audio"), TEXT("PitchMax"), N(C.Audio.PitchMax), N(C.ProposedAudio.PitchMax));
		TSoftObjectPtr<USoundBase> Sound;
		Report.Add(TEXT("Audio isolé"), TEXT("Variante"), FString::FromInt(MediaVariant), {},
			C.TrySelectAudio(MediaVariant - 1, Sound) ? Sound.ToSoftObjectPath().ToString() : FString(TEXT("Non configurée")));
		const auto& P = C.ProposedVFX;
		Report.Add(TEXT("Niagara isolé"), TEXT("LocationOffset"), C.VFX.LocationOffset.ToString(), P.LocationOffset.ToString());
		Report.Add(TEXT("Niagara isolé"), TEXT("RotationOffset"), C.VFX.RotationOffset.ToString(), P.RotationOffset.ToString());
		Report.Add(TEXT("Niagara isolé"), TEXT("Scale"), C.VFX.Scale.ToString(), P.Scale.ToString());
		Report.Add(TEXT("Niagara isolé"), TEXT("SocketName"), C.VFX.SocketName.ToString(), P.SocketName.ToString(),
			TEXT("Attache native : ") + FString(YesNo(C.VFX.bAttachToHeldItem)));
		TSoftObjectPtr<UNiagaraSystem> System;
		Report.Add(TEXT("Niagara isolé"), TEXT("Variante"), FString::FromInt(VFXVariant), {},
			C.TrySelectVFX(VFXVariant - 1, System) ? System.ToSoftObjectPath().ToString() : FString(TEXT("Non configurée")));
	}
	if (!MotionTrial.ActionId.IsNone())
	{
		const auto& S = MotionTrial.Source;
		const auto& P = MotionTrial.Proposed;
		Report.Add(TEXT("Mouvement"), TEXT("Action"), MotionTrial.ActionId.ToString(), {}, TEXT("Main principale seulement"));
		Report.Add(TEXT("Mouvement"), TEXT("Animation native"), YesNo(S.bAnimateHeldItem));
		Report.Add(TEXT("Mouvement"), TEXT("MotionDurationSeconds"), N(S.MotionDurationSeconds), N(P.MotionDurationSeconds));
		Report.Add(TEXT("Mouvement"), TEXT("ImpactDelaySeconds"), N(S.ImpactDelaySeconds), N(P.ImpactDelaySeconds),
			bDelayedStrike ? TEXT("Séquencé") : TEXT("Impact immédiat en frappe simple"));
		Report.Add(TEXT("Mouvement"), TEXT("RecoveryDelaySeconds"), N(S.RecoveryDelaySeconds), N(P.RecoveryDelaySeconds));
		Report.Add(TEXT("Mouvement"), TEXT("PeakLocationOffset"), S.PeakLocationOffset.ToString(), P.PeakLocationOffset.ToString());
		Report.Add(TEXT("Mouvement"), TEXT("PeakRotationOffset"), S.PeakRotationOffset.ToString(), P.PeakRotationOffset.ToString());
	}
	Report.Add(TEXT("Double frappe"), TEXT("Intervalle minimal (s)"), N(SourceStrikeInterval), N(ProposedStrikeInterval));
	Report.Add(TEXT("Double frappe"), TEXT("Main secondaire"), OffId.ToString(), FString::FromInt(OffLevel));
	Report.Add(TEXT("Double frappe"), TEXT("Premier fatal"), YesNo(bFirstDefeatsTarget));
	Report.Add(TEXT("Séquence"), TEXT("Scénario"), StrikeDetails().ToString());
	Report.Add(TEXT("Séquence"), TEXT("Vitesse horloge (×)"), N(Playback.Rate), {}, TEXT("Pas de time dilation audio/Niagara"));
	Report.Add(TEXT("Séquence"), TEXT("Audio / Niagara / mouvement"),
		FString::Printf(TEXT("%s / %s / %s"), YesNo(Playback.bAudio), YesNo(Playback.bVFX), YesNo(Playback.bMotion)));
	Report.Add(TEXT("Séquence"), TEXT("Variantes principales audio / Niagara (attaque, impact)"),
		FString::Printf(TEXT("%d,%d / %d,%d"), StrikeAttackVariant, StrikeImpactVariant, StrikeAttackVFX, StrikeImpactVFX));
	Report.Add(TEXT("Double frappe"), TEXT("Variantes secondaires audio / Niagara (attaque, impact)"),
		FString::Printf(TEXT("%d,%d / %d,%d"), OffAttackVariant, OffImpactVariant, OffAttackVFX, OffImpactVFX));
	Report.Add(TEXT("Double frappe"), TEXT("Scénario secondaire"), !bOffHit ? TEXT("Raté") : bOffCritical ? TEXT("Critique") : TEXT("Touché"));
	Report.Add(TEXT("Projectile"), TEXT("Contact (s)"), N(ProjectileContactSeconds), {}, bProjectileCollision ? TEXT("Collision") : TEXT("Arrêt seul"));
	Report.Add(TEXT("Projectile"), TEXT("Variantes release A/V, flight V, collision A/V, stop V"),
		FString::Printf(TEXT("%d/%d, %d, %d/%d, %d"), ProjectileVariants.ReleaseAudio, ProjectileVariants.ReleaseVFX,
			ProjectileVariants.FlightVFX, ProjectileVariants.CollisionAudio, ProjectileVariants.CollisionVFX, ProjectileVariants.StopVFX));
	Report.Add(TEXT("Contact"), TEXT("Distance (cm)"), N(ContactSettings.FlightDistanceCm), {}, TEXT("0 = automatique"));
	Report.Add(TEXT("Contact"), TEXT("Décalage / normale"), ContactSettings.Offset().ToString(), ContactSettings.NormalOffset().ToString());
	Report.Add(TEXT("Séquence"), TEXT("État au moment de l'export"), PlaybackTime().ToString(), {}, MediaStatus.ToString());
	Report.Add(TEXT("Séquence"), TEXT("Trace courante"), {}, {}, MediaTrace.IsEmpty() ? FString(TEXT("Aucune trace conservée")) : MediaTrace);
	for (const auto& Asset : Assets)
		Report.Add(TEXT("Assets"), FString::Join(Asset->Roles, TEXT(" ; ")), Asset->Path.ToString(), {}, TEXT("Vérifier les partages avant édition native"));
	Report.Add(TEXT("Recette"), TEXT("Observations utilisateur"), {}, {}, ReportNotes);
	Session.AppendPreflight(Report, true);
	if (Report.HasRecipe())
		Report.Add(TEXT("Recette / Synthèse"), TEXT("Brouillon de suivi courant"),
			ArtProgress.IsDirty() ? TEXT("Non enregistré, conservé dans l'atelier") : TEXT("Pas de brouillon signalé"), {},
			TEXT("La fiche reproduit les statuts lus sur disque ; ne recharge ni ne sauvegarde le brouillon."));
	return Report;
}

FReply SGridItemWorkshop::ExportReport()
{
	if (!CanExportReport()) return FReply::Handled();
	FGridWorkshopReport Report = BuildReport();
	const FString Directory = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("DevTemp"), TEXT("Inspection")));
	const FString Stem = TEXT("Workshop_") + FDateTime::UtcNow().ToString(TEXT("%Y%m%d_%H%M%S")) + TEXT("_") + FGuid::NewGuid().ToString(EGuidFormats::Digits);
	const FString MarkdownPath = FPaths::Combine(Directory, Stem + TEXT(".md"));
	const FString CsvPath = FPaths::Combine(Directory, Stem + TEXT(".csv"));
	IFileManager::Get().MakeDirectory(*Directory, true);
	if (Session.GetView().HasLevel())
	{
		const FString MaskPath = FPaths::Combine(Directory, Stem + TEXT("_UV0.json"));
		const bool bMask = !Report.MaskSourceJson.IsEmpty() && !FPaths::FileExists(MaskPath) &&
			FFileHelper::SaveStringToFile(Report.MaskSourceJson, *MaskPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
		Report.Add(TEXT("Préflight / Fabrication"), TEXT("Source UV0 N1"), bMask ? MaskPath : FString(TEXT("Non disponible")), {},
			bMask ? TEXT("Modèle source du mesh monde, pour masque isolé ; aucune modification d'asset") : TEXT("Source absente, invalide ou export impossible"));
	}
	if (Report.HasRecipe())
	{
		const FString RecipePath = FPaths::Combine(Directory, Stem + TEXT("_Recette.md"));
		const bool bRecipe = !FPaths::FileExists(RecipePath) &&
			FFileHelper::SaveStringToFile(Report.RecipeMarkdown(FPaths::GetCleanFilename(MarkdownPath)), *RecipePath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
		Report.Add(TEXT("Recette / Export"), TEXT("Fiche compacte"), bRecipe ? RecipePath : FString(TEXT("Non disponible")), {},
			bRecipe ? TEXT("Même instantané que le rapport, sans écriture du registre") : TEXT("Échec d'export de la fiche compacte ; les lignes de recette restent dans le rapport détaillé"));
	}
	const bool bMarkdown = !FPaths::FileExists(MarkdownPath) &&
		FFileHelper::SaveStringToFile(Report.Markdown(), *MarkdownPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	const bool bCsv = !FPaths::FileExists(CsvPath) &&
		FFileHelper::SaveStringToFile(Report.Csv(), *CsvPath, FFileHelper::EEncodingOptions::ForceUTF8);
	FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(FString::Printf(TEXT("Export Markdown : %s\n%s\n\nExport CSV : %s\n%s\n\nAucun asset modifié."),
		bMarkdown ? TEXT("OK") : TEXT("ÉCHEC"), *MarkdownPath, bCsv ? TEXT("OK") : TEXT("ÉCHEC"), *CsvPath)));
	return FReply::Handled();
}

void SGridItemWorkshop::UpdateAssets()
{
	Assets.Reset();
	const FGridItemInspectionView& View = Session.GetView();
	const auto Add = [this](const FText& Label, const FSoftObjectPath& Path)
	{
		if (Path.IsNull()) return;
		if (const auto* Existing = Assets.FindByPredicate([&Path](const TSharedPtr<FGridWorkshopAssetLink>& Entry) { return Entry->Path == Path; }))
		{
			(*Existing)->Roles.AddUnique(Label.ToString());
			return;
		}
		TSharedPtr<FGridWorkshopAssetLink> Entry = MakeShared<FGridWorkshopAssetLink>();
		Entry->Path = Path;
		Entry->Roles.Add(Label.ToString());
		Assets.Add(Entry);
	};
	UGridItemSystemAsset* Root = GetDefault<UGridItemSubsystem>()->LoadConfiguredItemSystemForPreview();
	if (IsValid(Root))
	{
		Add(LOCTEXT("Root", "Registre DA_ItemSystem"), FSoftObjectPath(Root));
		if (View.IsValid())
		{
			for (const auto& Definition : Root->ItemDefinitions)
			{
				if (Definition && Definition->ItemId == View.Item.ItemId)
				{
					Add(LOCTEXT("Definition", "Fiche de l'objet"), FSoftObjectPath(Definition.Get()));
				}
			}
			if (View.Item.bIsArmament)
			{
				Add(LOCTEXT("WeaponCatalog", "Catalogue mécanique"), FSoftObjectPath(Root->WeaponCatalogue.Get()));
				Add(LOCTEXT("VisualCatalog", "Catalogue visuel"), FSoftObjectPath(Root->WeaponVisualCatalogue.Get()));
			}
			if (View.HasActionBindings())
				Add(LOCTEXT("ActionCatalog", "Catalogue d'actions"), FSoftObjectPath(Root->ActionCatalogue.Get()));
			if (View.HasActionBindings() || !MediaChannels.IsEmpty())
				Add(LOCTEXT("PresentationCatalog", "Catalogue de présentation"), FSoftObjectPath(Root->ActionPresentationCatalogue.Get()));
		}
	}
	if (View.IsValid())
	{
		TArray<FGridWorkshopSourceLink> Links;
		Session.GetSourceLinks(Links);
		for (const auto& Link : Links) Add(FText::FromString(Link.Role), Link.Path);
		if (UStaticMesh* Mesh = View.Item.WorldMesh.Get())
		{
			for (const FStaticMaterial& Slot : Mesh->GetStaticMaterials())
			{
				if (Slot.MaterialInterface)
				{
					Add(FText::FromString(Slot.MaterialInterface->GetName()), FSoftObjectPath(Slot.MaterialInterface.Get()));
				}
			}
		}
		for (const auto& Binding : View.Item.AvailableActions)
		{
			FGridWorkshopProjectilePlan Flight;
			if (Session.ResolveProjectile(Binding.ActionId, .5f, true, Flight))
				Add(LOCTEXT("FlightSourceMesh", "Mesh réel en vol"), Flight.FlightView.Item.WorldMesh.ToSoftObjectPath());
		}
	}
}

FSoftObjectPath SGridItemWorkshop::NativeVisualCataloguePath() const
{
	const auto& View = Session.GetView();
	const UGridItemSystemAsset* Root = GetDefault<UGridItemSubsystem>()->LoadConfiguredItemSystemForPreview();
	const UGridWeaponVisualCatalogueAsset* Asset = Root ? Root->WeaponVisualCatalogue.Get() : nullptr;
	return View.IsValid() && View.Item.bIsArmament && Asset && Asset->FindForArchetype(View.Item.ArchetypeId)
		? FSoftObjectPath(Asset) : FSoftObjectPath();
}

FText SGridItemWorkshop::NativeVisualProfileLabel() const
{
	const auto& View = Session.GetView();
	const UGridItemSystemAsset* Root = GetDefault<UGridItemSubsystem>()->LoadConfiguredItemSystemForPreview();
	const UGridWeaponVisualCatalogueAsset* Asset = Root ? Root->WeaponVisualCatalogue.Get() : nullptr;
	const FGridWeaponVisual* Visual = View.IsValid() && View.Item.bIsArmament && Asset ? Asset->FindForArchetype(View.Item.ArchetypeId) : nullptr;
	if (!Visual) return FText::GetEmpty();
	return FText::Format(LOCTEXT("NativeVisualProfile", "VisualId : {0}"), FText::FromName(Visual->VisualId));
}

FGridWorkshopNativeFocus SGridItemWorkshop::NativeVisualFocus(bool bFinish) const
{
	const auto& View = Session.GetView();
	const UGridItemSystemAsset* Root = GetDefault<UGridItemSubsystem>()->LoadConfiguredItemSystemForPreview();
	const UGridWeaponVisualCatalogueAsset* Asset = Root ? Root->WeaponVisualCatalogue.Get() : nullptr;
	const FGridWeaponVisual* Visual = View.IsValid() && View.Item.bIsArmament && Asset ? Asset->FindForArchetype(View.Item.ArchetypeId) : nullptr;
	return { EGridWorkshopNativeCatalogue::Visual, Visual ? Visual->VisualId : NAME_None,
		bFinish ? TEXT("BladeRoughnessDeltaN5") : TEXT("WorldMesh") };
}

TSharedRef<SWidget> SGridItemWorkshop::MakeNativeOpenRow(const FText& Label, TFunction<FSoftObjectPath()> ReadPath,
	TFunction<FText()> ReadDetail, TFunction<FGridWorkshopNativeFocus()> ReadFocus)
{
	// Do not load assets during Slate attribute evaluation. Hide empty or missing references.
	const auto Exists = [ReadPath]()
	{
		const FSoftObjectPath Path = ReadPath();
		if (Path.IsNull()) return false;
		if (IsValid(Path.ResolveObject())) return true;
		IAssetRegistry& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();
		return Registry.GetAssetByObjectPath(Path).IsValid();
	};
	return SNew(SHorizontalBox)
		.Visibility_Lambda([Exists]() { return Exists() ? EVisibility::Visible : EVisibility::Collapsed; })
		+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(STextBlock).AutoWrapText(true).Text(Label)
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(STextBlock).AutoWrapText(true)
				.Text_Lambda([ReadPath, ReadDetail]()
				{
					const FString Name = ReadPath().GetAssetName();
					const FText Detail = ReadDetail ? ReadDetail() : FText::GetEmpty();
					return Detail.IsEmpty() ? FText::FromString(Name) : FText::FromString(Name + TEXT("\n") + Detail.ToString());
				})
				.ToolTipText_Lambda([ReadPath]() { return FText::FromString(ReadPath().ToString()); })
			]
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(4, 0)
		[
			SNew(SButton).Text(LOCTEXT("OpenSource", "Ouvrir"))
			.ToolTipText(LOCTEXT("NativeOpenHint", "Édition native réelle : la ressource peut être partagée. Les propositions locales ne sont pas transférées."))
			.IsEnabled_Lambda([Exists]() { return GEditor && !GEditor->PlayWorld && Exists(); })
			.OnClicked_Lambda([this, ReadPath, ReadFocus]() { return OpenNativeAsset(ReadPath(), ReadFocus ? ReadFocus() : FGridWorkshopNativeFocus()); })
		];
}

TSharedRef<SWidget> SGridItemWorkshop::MakePresentationOpenRow(bool bVFX, bool bMotion)
{
	return MakeNativeOpenRow(LOCTEXT("OpenPresentationParameters", "Paramètres de présentation"),
		[this, bVFX, bMotion]()
		{
			FSoftObjectPath Path;
			if (!bMotion || CanTryMotion(false)) NativePropertyPath(bVFX, bMotion, &Path);
			return Path;
		},
		[this, bVFX, bMotion]()
		{
			const FString Full = NativePropertyPath(bVFX, bMotion).ToString();
			FString Asset, Property;
			return Full.Split(TEXT("\n"), &Asset, &Property) ? FText::FromString(Property) : FText::GetEmpty();
		},
		[this, bVFX, bMotion]()
		{
			FGridWorkshopNativeFocus Focus;
			Focus.Catalogue = EGridWorkshopNativeCatalogue::Presentation;
			if (!SelectedMedia) return Focus;
			Focus.EntryId = SelectedMedia->PresentationId;
			if (bMotion)
			{
				Focus.Property = TEXT("ImpactDelaySeconds");
			}
			else
			{
				const FString Channel = SelectedMedia->PropertyPath(bVFX);
				if (!Channel.IsEmpty())
					Focus.Property = Channel + (bVFX ? TEXT(".ReferenceFrame") : TEXT(".VolumeMultiplier"));
			}
			return Focus;
		});
}

void SGridItemWorkshop::RefreshDetailsNativeControls()
{
	if (!DetailsNativeHost.IsValid()) return;
	TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox);
	const auto& View = Session.GetView();
	if (View.IsValid())
	{
		const UGridItemSystemAsset* Root = GetDefault<UGridItemSubsystem>()->LoadConfiguredItemSystemForPreview();
		if (Root)
		{
			for (const auto& Definition : Root->ItemDefinitions)
			{
				if (Definition && Definition->ItemId == View.Item.ItemId)
				{
					const FSoftObjectPath Path(Definition.Get());
					Rows->AddSlot().AutoHeight().Padding(0, 2)[MakeNativeOpenRow(LOCTEXT("Definition", "Fiche de l'objet"), [Path]() { return Path; })];
					break;
				}
			}
		}
		Rows->AddSlot().AutoHeight().Padding(0, 2)
		[
			MakeNativeOpenRow(LOCTEXT("NativeVisualPlacement", "Profil visuel — mesh et transform"),
				[this]() { return NativeVisualCataloguePath(); }, [this]() { return NativeVisualProfileLabel(); },
				[this]() { return NativeVisualFocus(false); })
		];
		const UStaticMeshComponent* Mesh = PreviewViewport.IsValid() ? PreviewViewport->GetMesh() : nullptr;
		if (Mesh && Mesh->GetStaticMesh())
		{
			const UStaticMesh* Source = Mesh->GetStaticMesh();
			const FSoftObjectPath MeshPath(Source);
			Rows->AddSlot().AutoHeight().Padding(0, 2)
			[
				MakeNativeOpenRow(LOCTEXT("NativeDisplayedMesh", "Mesh affiché — géométrie et sockets"), [MeshPath]() { return MeshPath; })
			];
			const TArray<FName> Names = Mesh->GetMaterialSlotNames();
			for (int32 Slot = 0; Slot < Source->GetStaticMaterials().Num(); ++Slot)
			{
				const UMaterialInterface* Material = Source->GetMaterial(Slot);
				if (!Material) continue;
				const FSoftObjectPath MaterialPath(Material);
				const FText SlotLabel = FText::Format(LOCTEXT("NativeMaterialSlot", "Matériau — slot {0} ({1})"),
					FText::AsNumber(Slot), Names.IsValidIndex(Slot) ? FText::FromName(Names[Slot]) : FText::GetEmpty());
				Rows->AddSlot().AutoHeight().Padding(0, 2)[MakeNativeOpenRow(SlotLabel, [MaterialPath]() { return MaterialPath; })];
			}
		}
	}
	DetailsNativeHost->SetContent(Rows);
}

FReply SGridItemWorkshop::OpenNativeAsset(const FSoftObjectPath& Path, const FGridWorkshopNativeFocus& Focus)
{
	if (Path.IsNull() || !GEditor || GEditor->PlayWorld) return FReply::Handled();
	StopMedia();
	if (UObject* Object = Path.TryLoad())
	{
		if (auto* Editors = GEditor->GetEditorSubsystem<UAssetEditorSubsystem>())
		{
			if (Editors->OpenEditorForAsset(Object))
			{
				if (Focus.IsRequested() && !Focus.Navigate(Object))
				{
					MediaStatus = LOCTEXT("NativeFocusUnavailable", "Éditeur natif ouvert ; positionnement automatique indisponible. Utiliser l'identifiant et le chemin affichés.");
					UE_LOG(LogTemp, Warning, TEXT("Workshop native focus unavailable: %s / %s / %s"),
						*Object->GetPathName(), *Focus.EntryId.ToString(), *Focus.Property);
				}
				return FReply::Handled();
			}
		}
	}
	FMessageDialog::Open(EAppMsgType::Ok, LOCTEXT("NativeAssetUnavailable", "Asset ou éditeur natif indisponible."));
	return FReply::Handled();
}

#undef LOCTEXT_NAMESPACE
