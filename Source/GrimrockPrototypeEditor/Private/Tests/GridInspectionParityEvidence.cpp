#if WITH_DEV_AUTOMATION_TESTS

#include "../EditorTools/Inspection/SGridItemWorkshopViewport.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Components/Image.h"
#include "Editor.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "EditorViewportClient.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/FileManager.h"
#include "ImageUtils.h"
#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"
#include "NiagaraComponent.h"
#include "NiagaraEmitter.h"
#include "NiagaraSystem.h"
#include "NiagaraSystemInstance.h"
#include "NiagaraSystemInstanceController.h"
#include "PrimitiveSceneProxy.h"
#include "Runtime/GridItemVisualEffectsComponent.h"
#include "Runtime/GrimrockPartyPawn.h"
#include "Runtime/Inspection/GridItemInspectionReadModel.h"
#include "Runtime/Inspection/GridItemPreviewActor.h"
#include "Runtime/Inspection/GridItemRuntimePreview.h"
#include "StaticMeshResources.h"
#include "Tests/GridCanonicalRegistryFixture.h"
#include "Tests/GridAutomationSaveIsolation.h"
#include "Tests/AutomationEditorCommon.h"
#include "TextureResource.h"
#include "Slate/SceneViewport.h"
#include "Widgets/SWindow.h"
#include "UI/GridInventoryWidget.h"
#include "UI/GridItemExaminationWidget.h"

namespace
{
	struct FParityEvidence
	{
		FGridCanonicalRegistryFixture Registry;
		FGridItemRuntimePreview Preview;
		UWorld* Host = UWorld::CreateWorld(EWorldType::Game, false);
		TSharedRef<SGridItemWorkshopViewport> Workshop = SNew(SGridItemWorkshopViewport);
		TSharedRef<SWindow> Window = SNew(SWindow).Title(FText::FromString(TEXT("Inspection GPU")))
			.ClientSize(FVector2D(800, 800)).SizingRule(ESizingRule::FixedSize)[Workshop];
		FString Out = FPaths::ProjectSavedDir() / TEXT("InspectionEvidence");
		int32 Index = 0;
		int32 Frame = 0;
		FGridItemInspectionView View;
		double Start = FPlatformTime::Seconds();

		~FParityEvidence()
		{
			Preview.Close();
			if (Host) Host->DestroyWorld(false);
			FSlateApplication::Get().RequestDestroyWindow(Window);
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridInspectionParityEvidence, "Game.UI.Items.Inspection.ParityEvidence",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter | EAutomationTestFlags::NonNullRHI)

bool FGridInspectionParityEvidence::RunTest(const FString&)
{
	const auto State = MakeShared<FParityEvidence>();
	if (!TestTrue(TEXT("Registry and runtime studio"), State->Registry.bReady && State->Preview.Open(State->Host)))
	{
		return false;
	}
	FSlateApplication::Get().AddWindow(State->Window);
	IFileManager::Get().MakeDirectory(*State->Out, true);
	TArray<FName> Ids;
	State->Registry.Registry->GetItemIds(Ids);
	for (FName Id : Ids)
	{
		FGridItemInspectionView View;
		if (FGridItemInspectionReadModel::ResolveDefault(State->Registry.Registry.Get(), Id, View) &&
			!View.Item.VisualEffects.Effects.IsEmpty())
		{
			for (const FGridItemNiagaraEffectConfig& Effect : View.Item.VisualEffects.Effects)
			{
				AddInfo(FString::Printf(TEXT("Catalogue idle Niagara: %s %s"), *Id.ToString(), *Effect.NiagaraSystem.ToString()));
			}
		}
	}
	FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShared<FFunctionLatentCommand>(
		[this, State]()
		{
			const TCHAR* Items[] = {TEXT("Weapon_LongSword_01"), TEXT("Weapon_HolyAegis_01"), TEXT("Weapon_ArcaneOrb_01"), TEXT("Item_Torch"), TEXT("Item_Potion_Healing_01")};
			const int32 Levels[] = {1, 1, 1, 0, 0};
			if (State->Index >= UE_ARRAY_COUNT(Items))
			{
				return true;
			}
			if (FPlatformTime::Seconds() - State->Start > 90.0)
			{
				AddError(TEXT("Evidence timed out"));
				return true;
			}
			const FString Name(Items[State->Index]);
			if (State->Frame == 0)
			{
				FGridItemInstance Item;
				Item.ItemDefinitionId = *Name;
				Item.ItemLevel = Levels[State->Index];
				Item.RuntimeObjectId = FGuid::NewGuid();
				Item.bLightsEnabled = State->Index == 3;
				if (!TestTrue(*Name, FGridItemInspectionReadModel::ResolvePhysical(State->Registry.Registry.Get(), Item, State->View)))
				{
					++State->Index;
					return false;
				}
				if (!TestTrue(*Name, State->Preview.Present(State->View) == EGridItemPreviewResult::Ready &&
					State->Workshop->Display(State->View, true) == EGridItemPreviewResult::Ready))
				{
					++State->Index;
					return false;
				}
				State->Preview.Frame(FRotator(-10.0, 75.0, 0.0));
				State->Preview.Zoom(1.5);
				const UStaticMeshComponent* Mesh = State->Preview.GetPreviewActor()->GetPreviewMesh();
				AddInfo(FString::Printf(TEXT("%s sameMesh=%d component LOD modes %d/%d"),
					*Name, Mesh->GetStaticMesh() == State->Workshop->GetMesh()->GetStaticMesh(), Mesh->ForcedLodModel,
					State->Workshop->GetMesh()->ForcedLodModel));
				State->Frame = 1;
			}
			const EGridItemCaptureResult Result = State->Preview.RenderFrame(1.0f / 60.0f);
			if (Result != EGridItemCaptureResult::Ready)
			{
				return false;
			}
			++State->Frame;
			if (State->Frame == 3)
			{
				State->Workshop->Display(State->View, true);
				State->Workshop->Frame(State->Preview.GetOrbit().ViewRotation());
				const double InitialDistance = State->Preview.GetOrbit().Radius * 3.5;
				State->Workshop->OrbitZoom(FMath::Loge(State->Preview.GetOrbit().RequestedDistance / InitialDistance) / FMath::Loge(0.85));
			}
			if (State->Frame != 10 && State->Frame != 40 && State->Frame != 60 && State->Frame != 85)
			{
				return false;
			}
			UStaticMeshComponent* Mesh = State->Preview.GetPreviewActor()->GetPreviewMesh();
			const UStaticMesh* Asset = Mesh->GetStaticMesh();
			const auto* Data = Asset->GetRenderData();
			const auto* RuntimeProxy = Mesh->GetSceneProxy();
			const auto* WorkshopProxy = State->Workshop->GetMesh()->GetSceneProxy();
			AddInfo(FString::Printf(TEXT("%s trisLOD0=%d LODs=%d minLOD=%d sections=%d nanite=%d/%d proxy=%d/%d bounds=%s time=%.3f"),
				*Name, Data->LODResources[0].GetNumTriangles(), Data->LODResources.Num(), Asset->GetMinLODIdx(),
				Data->LODResources[0].Sections.Num(), RuntimeProxy && RuntimeProxy->IsNaniteMesh(), WorkshopProxy && WorkshopProxy->IsNaniteMesh(),
				RuntimeProxy != nullptr, WorkshopProxy != nullptr, *Mesh->Bounds.GetBox().ToString(), State->Preview.GetPreviewWorld()->GetTimeSeconds()));
			for (int32 Index = 0; Index < Mesh->GetNumMaterials(); ++Index)
			{
				AddInfo(FString::Printf(TEXT("%s slot%d %s"), *Name, Index, *GetNameSafe(Mesh->GetMaterial(Index))));
			}
			if (State->Frame == 40)
			{
				TArray<UTexture*> Textures;
				Mesh->GetUsedTextures(Textures, EMaterialQualityLevel::Num);
				for (const UTexture* Texture : Textures)
				{
					if (const auto* Texture2D = Cast<UTexture2D>(Texture))
					{
						AddInfo(FString::Printf(TEXT("%s %s mips resident=%d allowed=%d"), *Name, *Texture2D->GetName(),
							Texture2D->GetNumResidentMips(), Texture2D->GetNumMipsAllowed(false)));
					}
				}
			}
			const auto* Effects = State->Preview.GetPreviewActor()->GetPreviewEffects();
			for (int32 Index = 0; const UNiagaraComponent* Niagara = Effects->GetEffectComponent(Index); ++Index)
			{
				const auto Controller = Niagara->GetSystemInstanceController();
				const auto* Instance = Controller ? Controller->GetSystemInstance_Unsafe() : nullptr;
				AddInfo(FString::Printf(TEXT("%s VFX=%s active=%d warmup=%.2f age=%.3f"), *Name,
					*GetNameSafe(Niagara->GetAsset()), Niagara->IsActive(), Niagara->GetAsset()->GetWarmupTime(), Instance ? Instance->GetAge() : -1.0f));
				for (const FNiagaraEmitterHandle& Handle : Niagara->GetAsset()->GetEmitterHandles())
				{
					const FVersionedNiagaraEmitterData* Emitter = Handle.GetEmitterData();
					AddInfo(FString::Printf(TEXT("  %s enabled=%d simTarget=%d"), *Handle.GetName().ToString(), Handle.GetIsEnabled(), Emitter ? int32(Emitter->SimTarget) : -1));
				}
			}
			const auto Export = [&](const TCHAR* Mode, FIntPoint Size, TArray<FColor>& Pixels)
			{
				if (Pixels.Num() == Size.X * Size.Y && Pixels.Num() > 0)
				{
					FImageUtils::SaveImageByExtension(*(State->Out / FString::Printf(TEXT("%s-%s-%d.png"), *Name, Mode, State->Frame)),
						FImageView(Pixels.GetData(), Size.X, Size.Y));
				}
			};
			UTextureRenderTarget2D* Target = State->Preview.GetRenderTarget();
			TArray<FColor> Pixels;
			if (Target && Target->GameThread_GetRenderTargetResource()->ReadPixels(Pixels))
			{
				Export(TEXT("Examiner"), FIntPoint(Target->SizeX, Target->SizeY), Pixels);
			}
			const auto Viewport = State->Workshop->GetSceneViewport();
			Pixels.Reset();
			if (Viewport)
			{
				Viewport->Draw(false);
				if (Viewport->ReadPixels(Pixels))
				{
					Export(TEXT("Atelier"), Viewport->GetSizeXY(), Pixels);
				}
			}
			if (State->Frame == 40)
			{
				if (State->Index < 2)
				{
					State->Preview.Zoom(12.0);
					State->Workshop->OrbitZoom(12.0);
				}
				else if (Effects->GetEffectComponent(0))
				{
					auto* Capture = const_cast<USceneCaptureComponent2D*>(State->Preview.GetCaptureForTest());
					Capture->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
					Capture->ShowOnlyComponent(Effects->GetEffectComponent(0));
					Capture->bCameraCutThisFrame = true;
				}
			}
			if (State->Frame == 85)
			{
				auto* Capture = const_cast<USceneCaptureComponent2D*>(State->Preview.GetCaptureForTest());
				Capture->ClearShowOnlyComponents();
				Capture->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_RenderScenePrimitives;
				State->Frame = 0;
				++State->Index;
			}
			return false;
		}));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridInspectionPIEEvidence, "Game.UI.Items.Inspection.PIEEvidence",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter | EAutomationTestFlags::NonNullRHI)

bool FGridInspectionPIEEvidence::RunTest(const FString&)
{
	if (!GridAutomationSaveIsolation::Require(*this)) return false;
	ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(TEXT("/Game/GrimrockPrototype/Maps/L_Dungeon")));
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
	const FString Shot = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Examen-PIE.png"));
	FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShared<FFunctionLatentCommand>(
		[this, Shot, Deadline = FPlatformTime::Seconds() + 95.0, Phase = 0, Count = 0,
			GPUSamples = TArray<float>(), PreviewWorld = TWeakObjectPtr<UWorld>()]() mutable
		{
			if (FPlatformTime::Seconds() >= Deadline)
			{
				AddError(FString::Printf(TEXT("PIE evidence timed out at phase %d"), Phase));
				return true;
			}
			UWorld* World = GEditor ? GEditor->PlayWorld : nullptr;
			APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
			AGrimrockPartyPawn* Party = PC ? Cast<AGrimrockPartyPawn>(PC->GetPawn()) : nullptr;
			UGameViewportClient* Viewport = World ? World->GetGameViewport() : nullptr;
			if (!Party || !Viewport) return false;
			if (Phase == 0)
			{
				FText Error;
				if (Party->IsCharacterCreationModalActive() && !TestTrue(TEXT("Load only the isolated copy"), Party->LoadCurrentGame(Error)))
				{
					AddError(Error.ToString());
					return true;
				}
				const TCHAR* Items[] = { TEXT("Weapon_LongSword_01"), TEXT("Weapon_HolyAegis_01"), TEXT("Weapon_ArcaneOrb_01"),
					TEXT("Item_Torch"), TEXT("Item_Potion_Healing_01") };
				for (int32 Index = 0; Index < UE_ARRAY_COUNT(Items); ++Index)
				{
					FGridItemInstance Item;
					Item.ItemDefinitionId = Items[Index];
					Item.ItemLevel = Index < 3 ? 1 : 0;
					Item.bLightsEnabled = Index == 3;
					Item.RuntimeObjectId = FGuid::NewGuid();
					TestTrue(Items[Index], Party->AddItemInstanceToSelectedCharacterInventory(Item));
				}
				if (!TestTrue(TEXT("Write only the isolated game fixture"), Party->SaveCurrentGame(Error)))
				{
					AddError(Error.ToString());
					return true;
				}
				Party->ToggleInventoryWidget();
				if (!TestNotNull(TEXT("PIE inventory"), Party->GetInventoryWidget())) return true;
				Viewport->Exec(World, TEXT("stat unit"), *GLog);
				Phase = 1;
				return false;
			}
			UGridInventoryWidget* Inventory = Party->GetInventoryWidget();
			if (Phase == 2)
			{
				TArray<UUserWidget*> Widgets;
				UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Widgets, UGridItemExaminationWidget::StaticClass(), true);
				UImage* Image = Widgets.IsEmpty() ? nullptr : Cast<UImage>(Widgets[0]->GetWidgetFromName(TEXT("Image_RenderTarget")));
				UTextureRenderTarget2D* Target = Image ? Cast<UTextureRenderTarget2D>(Image->GetBrush().GetResourceObject()) : nullptr;
				if (!Target || Target->SizeX == Target->SizeY) return false;
				if (Count == 24)
				{
					TArray<FColor> Pixels;
					Target->GameThread_GetRenderTargetResource()->ReadPixels(Pixels);
					if (!Pixels.IsEmpty())
					{
						FImageUtils::SaveImageByExtension(*(FPaths::ProjectSavedDir() / TEXT("Examen-PIE-RT.png")),
							FImageView(Pixels.GetData(), Target->SizeX, Target->SizeY));
					}
					FScreenshotRequest::RequestScreenshot(Shot, true, false);
					AddInfo(FString::Printf(TEXT("PIE rect %dx%d"), Target->SizeX, Target->SizeY));
				}
				for (const FWorldContext& Context : GEngine->GetWorldContexts())
				{
					if (Context.WorldType == EWorldType::GamePreview) PreviewWorld = Context.World();
				}
			}
			++Count;
			if (Count > 24 && Viewport->GetStatUnitData() && Viewport->GetStatUnitData()->RawGPUFrameTime[0] > 0.0f)
			{
				GPUSamples.Add(Viewport->GetStatUnitData()->RawGPUFrameTime[0]);
			}
			if (Count < 96) return false;
			GPUSamples.Sort();
			AddInfo(FString::Printf(TEXT("GPU frame phase=%d n=%d median=%.3f ms"),
				Phase, GPUSamples.Num(), GPUSamples.IsEmpty() ? 0.0f : GPUSamples[GPUSamples.Num() / 2]));
			GPUSamples.Reset();
			Count = 0;
			if (Phase == 1)
			{
				for (int32 Slot = 0; Slot < 100; ++Slot)
				{
					FGridFacingTargetContext Target;
					TArray<FGridItemContextAction> Actions;
					if (Inventory->BuildContextActionsForSlot(EGridInventoryUiSlotType::Inventory, Slot, Target, Actions) &&
						Inventory->LastContextItem.ItemDefinitionId == TEXT("Item_Torch") && Inventory->LastContextItem.bLightsEnabled)
					{
						if (TestTrue(TEXT("Inventory Examine opens in PIE"),
							Inventory->ExecuteInventoryContextAction(EGridItemActionType::Examine, EGridInventoryUiSlotType::Inventory, Slot) &&
							Inventory->IsItemExaminationOpen()))
						{
							Phase = 2;
							return false;
						}
						return true;
					}
				}
				AddError(TEXT("No lit torch in the isolated bag"));
				return true;
			}
			if (Phase == 2)
			{
				TestTrue(TEXT("Real PIE screenshot exists"), IFileManager::Get().FileExists(*Shot));
				Inventory->CloseItemExamination();
				TestFalse(TEXT("Close Examine via inventory"), Inventory->IsItemExaminationOpen());
				Phase = 3;
				return false;
			}
			TestTrue(TEXT("Preview world released from the engine after closing"),
				!PreviewWorld.IsValid() || !GEngine->GetWorldContextFromWorld(PreviewWorld.Get()));
			return true;
		}));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	return true;
}

#endif
