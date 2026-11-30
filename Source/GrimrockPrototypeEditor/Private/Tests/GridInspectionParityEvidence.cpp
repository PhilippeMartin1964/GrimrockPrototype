#if WITH_DEV_AUTOMATION_TESTS

#include "../EditorTools/Inspection/SGridItemWorkshopViewport.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Runtime/GridItemActor.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Components/Image.h"
#include "Editor.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "Misc/AutomationTest.h"
#include "Kismet/GameplayStatics.h"
#include "Runtime/GrimrockPartyPawn.h"
#include "Runtime/GridPartyInventoryComponent.h"
#include "RPG/RPGCharacterTypes.h"
#include "RPG/RPGClassAsset.h"
#include "RPG/RPGRaceAsset.h"
#include "Runtime/Inspection/GridItemInspectionReadModel.h"
#include "Runtime/Inspection/GridItemPreviewActor.h"
#include "Runtime/Inspection/GridItemRuntimePreview.h"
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
				const UStaticMeshComponent* RuntimeMesh = State->Preview.GetPreviewActor()->GetPreviewMesh();
				const UStaticMeshComponent* WorkshopMesh = State->Workshop->GetMesh();
				if (!TestTrue(TEXT("Both hosts use the same production mesh"),
					RuntimeMesh && WorkshopMesh && RuntimeMesh->GetStaticMesh() &&
					RuntimeMesh->GetStaticMesh() == WorkshopMesh->GetStaticMesh()))
				{
					return true;
				}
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
			// Let temporal rendering and asset preparation settle before readback.
			if (State->Frame < 40)
			{
				return false;
			}
			const auto HasVisiblePixels = [](const TArray<FColor>& Pixels)
			{
				return Pixels.ContainsByPredicate([](const FColor& Pixel)
				{
					return FMath::Max3(Pixel.R, Pixel.G, Pixel.B) > 8;
				});
			};
			UTextureRenderTarget2D* Target = State->Preview.GetRenderTarget();
			TArray<FColor> Pixels;
			if (TestTrue(*FString::Printf(TEXT("%s: runtime readback"), *Name),
				Target && Target->GameThread_GetRenderTargetResource()->ReadPixels(Pixels) &&
				Pixels.Num() == Target->SizeX * Target->SizeY && !Pixels.IsEmpty()))
			{
				TestTrue(*FString::Printf(TEXT("%s: runtime visible pixels"), *Name), HasVisiblePixels(Pixels));
			}
			const auto Viewport = State->Workshop->GetSceneViewport();
			Pixels.Reset();
			if (TestTrue(TEXT("Workshop viewport exists"), Viewport.IsValid()))
			{
				Viewport->Draw(false);
				const FIntPoint Size = Viewport->GetSizeXY();
				if (TestTrue(*FString::Printf(TEXT("%s: workshop readback"), *Name),
					Viewport->ReadPixels(Pixels) && Pixels.Num() == Size.X * Size.Y && !Pixels.IsEmpty()))
				{
					TestTrue(*FString::Printf(TEXT("%s: workshop visible pixels"), *Name), HasVisiblePixels(Pixels));
				}
			}
			State->Frame = 0;
			++State->Index;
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
	const FString FixtureSlot = TEXT("GrimrockInspectionPIEFixture");
	const TSharedRef<bool> bFixtureSlotOwned = MakeShared<bool>(false);
	FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShared<FFunctionLatentCommand>(
		[this, FixtureSlot, bFixtureSlotOwned, Deadline = FPlatformTime::Seconds() + 120.0, Phase = 0, Count = 0,
			PreviewWorld = TWeakObjectPtr<UWorld>(), bPreviewWorldObserved = false,
			Probe = TWeakObjectPtr<AGridItemActor>(), Capture = TWeakObjectPtr<USceneCaptureComponent2D>()]() mutable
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
				if (!TestNotNull(TEXT("PIE party inventory"), Party->PartyInventoryComponent.Get())) return true;
				Party->PartySaveSlotName = FixtureSlot;
				Party->PartySaveUserIndex = 0;
				if (!TestFalse(TEXT("Dedicated PIE fixture slot starts empty"),
					UGameplayStatics::DoesSaveGameExist(FixtureSlot, 0))) return true;

				if (!Party->PartyInventoryComponent->HasCompletedInitialCharacterCreation())
				{
					URPGRaceAsset* Race = LoadObject<URPGRaceAsset>(nullptr,
						TEXT("/Game/GrimrockPrototype/Core/DataAssets/RPG/DA_Race_Human.DA_Race_Human"));
					URPGClassAsset* CharacterClass = LoadObject<URPGClassAsset>(nullptr,
						TEXT("/Game/GrimrockPrototype/Core/DataAssets/RPG/DA_Class_Warrior.DA_Class_Warrior"));
					if (!TestNotNull(TEXT("Production Human race"), Race) ||
						!TestNotNull(TEXT("Production Warrior class"), CharacterClass)) return true;
					FRPGCharacterCreationRequest Request;
					Request.DisplayName = FText::FromString(TEXT("Inspection PIE Hero"));
					Request.RaceDefinition = Race;
					Request.ClassDefinition = CharacterClass;
					Request.CombatActionSourceClassDefinition = CharacterClass;
					if (!TestTrue(TEXT("Create a real finalized PIE character"),
						Party->PartyInventoryComponent->CreateInitialCharacter(Request, Error)))
					{
						AddError(Error.ToString());
						return true;
					}
				}
				if (Party->IsCharacterCreationModalActive())
				{
					Party->HandleInitialCharacterCreated();
				}
				else if (!Party->SaveCurrentGame(Error))
				{
					AddError(Error.ToString());
					return true;
				}
				if (!TestTrue(TEXT("Dedicated PIE fixture save is written"),
					UGameplayStatics::DoesSaveGameExist(FixtureSlot, 0))) return true;
				*bFixtureSlotOwned = true;
				if (!TestTrue(TEXT("PIE party creation is finalized"),
					Party->PartyInventoryComponent->HasCompletedInitialCharacterCreation())) return true;

				const TCHAR* Items[] = { TEXT("Weapon_LongSword_01"), TEXT("Weapon_HolyAegis_01"), TEXT("Weapon_ArcaneOrb_01"),
					TEXT("Item_Torch"), TEXT("Item_Potion_Healing_01") };
				for (int32 Index = 0; Index < UE_ARRAY_COUNT(Items); ++Index)
				{
					FGridItemInstance Item;
					Item.ItemDefinitionId = Items[Index];
					Item.ItemLevel = Index < 3 ? 1 : 0;
					Item.bLightsEnabled = Index == 3;
					Item.RuntimeObjectId = FGuid::NewGuid();
					if (!TestTrue(Items[Index], Party->AddItemInstanceToSelectedCharacterInventory(Item))) return true;
				}
				if (!TestTrue(TEXT("Save only the isolated inventory fixture"), Party->SaveCurrentGame(Error)) ||
					!TestTrue(TEXT("Isolated inventory fixture remains saved"),
						UGameplayStatics::DoesSaveGameExist(FixtureSlot, 0)))
				{
					AddError(Error.ToString());
					return true;
				}
				Party->ToggleInventoryWidget();
				if (!TestNotNull(TEXT("PIE inventory"), Party->GetInventoryWidget())) return true;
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
				if (!Target) return false;
				if (Count == 24)
				{
					if (!TestTrue(TEXT("PIE examination render target is rectangular"),
						Target->SizeX > 0 && Target->SizeY > 0 && Target->SizeX != Target->SizeY)) return true;
					TArray<FColor> Pixels;
					if (!TestTrue(TEXT("PIE examination render target can be read back"),
						Target->GameThread_GetRenderTargetResource()->ReadPixels(Pixels) &&
							Pixels.Num() == Target->SizeX * Target->SizeY)) return true;
					int32 VisiblePixelCount = 0;
					for (const FColor& Pixel : Pixels)
					{
						if (FMath::Max3(Pixel.R, Pixel.G, Pixel.B) > 8) ++VisiblePixelCount;
					}
					if (!TestTrue(TEXT("PIE examination render target contains visible item pixels"), VisiblePixelCount > 0))
					{
						return true;
					}
					AddInfo(FString::Printf(TEXT("PIE rect %dx%d visiblePixels=%d"),
						Target->SizeX, Target->SizeY, VisiblePixelCount));
				}
				for (const FWorldContext& Context : GEngine->GetWorldContexts())
				{
					if (Context.WorldType == EWorldType::GamePreview)
					{
						PreviewWorld = Context.World();
						bPreviewWorldObserved = true;
					}
				}
			}
			// Preserve a short warm-up for the real UMG render target. No benchmark
			// sampling or screenshot files in the automatic gate.
			if ((Phase == 1 || Phase == 2) && ++Count < 25) return false;
			if (Phase <= 3) Count = 0;
			if (Phase == 1)
			{
				for (int32 Slot = 0; Slot < 100; ++Slot)
				{
					FGridFacingTargetContext Target;
					TArray<FGridItemContextAction> Actions;
					if (Inventory->BuildContextActionsForSlot(EGridInventoryUiSlotType::Inventory, Slot, Target, Actions) &&
						Inventory->LastContextItem.ItemDefinitionId == TEXT("Item_Torch") && Inventory->LastContextItem.bLightsEnabled)
					{
						const auto ExaminationClass = Party->ItemExaminationWidgetClass;
						Party->ItemExaminationWidgetClass = nullptr;
						const bool bOpenedWithoutClass = Inventory->ExecuteInventoryContextAction(
							EGridItemActionType::Examine, EGridInventoryUiSlotType::Inventory, Slot);
						Party->ItemExaminationWidgetClass = ExaminationClass;
						TestFalse(TEXT("Missing examination class is not a successful action"), bOpenedWithoutClass);
						TestFalse(TEXT("Missing examination class leaves no open examination"), Inventory->IsItemExaminationOpen());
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
				Inventory->CloseItemExamination();
				TestFalse(TEXT("Close Examine via inventory"), Inventory->IsItemExaminationOpen());
				Phase = 3;
				return false;
			}
			if (Phase == 3)
			{
				TestTrue(TEXT("Preview world was created during examination"), bPreviewWorldObserved);
				TestTrue(TEXT("Preview world released from the engine after closing"),
					!PreviewWorld.IsValid() || !GEngine->GetWorldContextFromWorld(PreviewWorld.Get()));
				Party->ToggleInventoryWidget();
				Phase = 4;
				return false;
			}

			// VISU-STUDIO01: same production potion, actual dungeon, same camera
			// pose; no asset mutation, no registered pickup and no further save.
			if (!PC->PlayerCameraManager || !Viewport->Viewport) return false;
			const FMinimalViewInfo& POV = PC->PlayerCameraManager->GetCameraCacheView();
			const FIntPoint Size = Viewport->Viewport->GetSizeXY();
			if (Size.X <= 0 || Size.Y <= 0) return false;
			if (Phase == 4)
			{
				if (++Count < 25) return false;
				FGridItemInstance Item;
				Item.ItemDefinitionId = TEXT("Item_Potion_Healing_01");
				Item.RuntimeObjectId = FGuid::NewGuid();
				Item.Quantity = 1;
				UGameInstance* GI = World->GetGameInstance();
				const UGridItemSubsystem* Registry = GI ? GI->GetSubsystem<UGridItemSubsystem>() : nullptr;
				FActorSpawnParameters Params;
				Params.ObjectFlags = RF_Transient;
				Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
				AGridItemActor* Potion = World->SpawnActor<AGridItemActor>(POV.Location, FRotator::ZeroRotator, Params);
				Probe = Potion;
				if (!TestTrue(TEXT("Real dungeon potion initialized from canonical registry"),
					Potion && Potion->InitializeFromItemInstance(Item, Registry))) return true;
				Potion->SetActorEnableCollision(false);
				UStaticMeshComponent* Mesh = Potion->MeshComponent.Get();
				Mesh->UpdateBounds();
				const double Distance = FMath::Max(30.0, Mesh->Bounds.SphereRadius * 2.6);
				Potion->AddActorWorldOffset(POV.Location + POV.Rotation.Vector() * Distance - Mesh->Bounds.Origin);
				Mesh->SetTextureForceResidentFlag(true);
				USceneCaptureComponent2D* Camera = NewObject<USceneCaptureComponent2D>(Potion, NAME_None, RF_Transient);
				Camera->bCaptureEveryFrame = false;
				Camera->bCaptureOnMovement = false;
				Camera->bAlwaysPersistRenderingState = true;
				Camera->CaptureSource = SCS_FinalToneCurveHDR;
				Camera->PostProcessSettings = POV.PostProcessSettings;
				Camera->PostProcessBlendWeight = 1.0f;
				Camera->PostProcessSettings.bOverride_DynamicGlobalIlluminationMethod = true;
				Camera->PostProcessSettings.DynamicGlobalIlluminationMethod = EDynamicGlobalIlluminationMethod::Lumen;
				Camera->PostProcessSettings.bOverride_ReflectionMethod = true;
				Camera->PostProcessSettings.ReflectionMethod = EReflectionMethod::Lumen;
				UTextureRenderTarget2D* Target = NewObject<UTextureRenderTarget2D>(Camera, NAME_None, RF_Transient);
				Target->RenderTargetFormat = RTF_RGBA8_SRGB;
				Target->bForceLinearGamma = false;
				Target->InitAutoFormat(Size.X, Size.Y);
				Target->UpdateResourceImmediate(true);
				Camera->TextureTarget = Target;
				Potion->AddInstanceComponent(Camera);
				Camera->RegisterComponent();
				Capture = Camera;
				Count = 0;
				Phase = 5;
				return false;
			}
			if (!TestTrue(TEXT("Dungeon comparison fixture remains valid"), Probe.IsValid() && Capture.IsValid()))
				return true;
			USceneCaptureComponent2D* Camera = Capture.Get();
			Camera->SetWorldLocationAndRotation(POV.Location, POV.Rotation);
			Camera->FOVAngle = POV.FOV;
			Camera->CaptureScene();
			if (++Count < 40) return false;

			const FString Directory = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() /
				TEXT("Saved/Automation/InspectionParity/VISU-STUDIO01"));
			IFileManager::Get().MakeDirectory(*Directory, true);
			const auto SaveEvidence = [this, &Directory](const TCHAR* Name, const FIntPoint& Extent, const TArray<FColor>& Pixels)
			{
				if (!TestTrue(Name, Extent.X > 0 && Extent.Y > 0 && Pixels.Num() == Extent.X * Extent.Y))
					return false;
				return TestTrue(Name, FFileHelper::CreateBitmap(*(Directory / Name), Extent.X, Extent.Y,
					Pixels.GetData(), nullptr, &IFileManager::Get()));
			};
			TArray<FColor> Pixels;
			UTextureRenderTarget2D* Target = Camera->TextureTarget;
			if (Phase == 5)
			{
				if (!TestTrue(TEXT("Dungeon viewport readback"), Viewport->Viewport->ReadPixels(Pixels)) ||
					!SaveEvidence(TEXT("01_Viewport.bmp"), Size, Pixels)) return true;
				Pixels.Reset();
			}
			if (!TestTrue(TEXT("Dungeon scene capture readback"), Target && Target->GameThread_GetRenderTargetResource()->ReadPixels(Pixels)) ||
				!SaveEvidence(Phase == 5 ? TEXT("02_Capture_Lumen.bmp") : TEXT("03_Capture_NoLumen.bmp"),
					FIntPoint(Target->SizeX, Target->SizeY), Pixels)) return true;
			if (Phase == 5)
			{
				Camera->PostProcessSettings.DynamicGlobalIlluminationMethod = EDynamicGlobalIlluminationMethod::None;
				Camera->PostProcessSettings.ReflectionMethod = EReflectionMethod::None;
				Camera->bCameraCutThisFrame = true;
				Count = 0;
				Phase = 6;
				return false;
			}
			Probe->MeshComponent->SetTextureForceResidentFlag(false);
			Probe->Destroy();
			AddInfo(TEXT("VISU-STUDIO01: three local BMPs recorded; glass quality requires visual comparison."));
			return true;
		}));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShared<FFunctionLatentCommand>(
		[this, FixtureSlot, bFixtureSlotOwned]()
		{
			if (*bFixtureSlotOwned)
			{
				GridAutomationSaveIsolation::DeleteOwnedSlot(*this, FixtureSlot, 0);
			}
			return true;
		}));
	return true;
}

#endif
