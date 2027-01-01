#if WITH_DEV_AUTOMATION_TESTS

#include "../EditorTools/Inspection/SGridItemWorkshopViewport.h"
#include "Components/StaticMeshComponent.h"
#include "NiagaraComponent.h"
#include "NiagaraSystemInstanceController.h"
#include "NiagaraEmitterInstance.h"
#include "Runtime/GridItemVisualEffectsComponent.h"
#include "Runtime/GridItemActor.h"
#include "Runtime/GridLevelRuntimeActor.h"
#include "Engine/Texture2D.h"
#include "TextureCompiler.h"
#include "DynamicRHI.h"
#include "Engine/PointLight.h"
#include "Components/PointLightComponent.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/GameInstance.h"
#include "EngineUtils.h"
#include "Engine/TargetPoint.h"
#include "GameFramework/PlayerController.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Components/Button.h"
#include "Components/VerticalBox.h"
#include "Components/HorizontalBox.h"
#include "Components/TextBlock.h"
#include "Editor.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/GameViewportClient.h"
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
#include "Slate/SceneViewport.h"
#include "Widgets/SWindow.h"
#include "UI/GridInventoryWidget.h"
#include "UI/GridItemExaminationWidget.h"
#include "UI/GridItemExaminationActionWidget.h"
#include "UI/GridItemExaminationStatWidget.h"

namespace
{
	void CheckARM014Fittings(FAutomationTestBase& Test, const UStaticMeshComponent* Mesh, int32 Level)
	{
		if (!Test.TestTrue(TEXT("ARM014 mesh is present"), Mesh && Mesh->GetStaticMesh()))
		{
			return;
		}
		const int32 Slot = Mesh->GetMaterialIndex(TEXT("Material_001"));
		if (!Test.TestTrue(TEXT("ARM014 slot exists"), Slot >= 0))
		{
			return;
		}
		if (Level == 1)
		{
			Test.TestEqual(TEXT("ARM014 N1 retains exact original material"), Mesh->GetMaterial(Slot), Mesh->GetStaticMesh()->GetMaterial(Slot));
			return;
		}
		auto* MID = Cast<UMaterialInstanceDynamic>(Mesh->GetMaterial(Slot));
		if (Test.TestNotNull(TEXT("ARM014 localized production MID"), MID))
		{
			const float Strength = (Level - 1) / 4.f;
			for (const FName Parameter : { FName(TEXT("GuardFinish")), FName(TEXT("GripFinish")), FName(TEXT("PommelFinish")) })
			{
				Test.TestEqual(*Parameter.ToString(), MID->K2_GetScalarParameterValue(Parameter), Strength);
			}
		}
	}

	void CheckARM015Fittings(FAutomationTestBase& Test, const UStaticMeshComponent* Mesh, int32 Level)
	{
		if (!Test.TestTrue(TEXT("ARM015 mesh is present"), Mesh && Mesh->GetStaticMesh()))
			return;
		const int32 Slot = Mesh->GetMaterialIndex(TEXT("Material_001"));
		if (!Test.TestTrue(TEXT("ARM015 slot exists"), Slot >= 0))
			return;
		if (Level == 1)
		{
			Test.TestEqual(TEXT("ARM015 exact native N1"), Mesh->GetMaterial(Slot), Mesh->GetStaticMesh()->GetMaterial(Slot));
			return;
		}
		auto* MID = Cast<UMaterialInstanceDynamic>(Mesh->GetMaterial(Slot));
		if (!Test.TestNotNull(TEXT("ARM015 localized MID"), MID))
			return;
		const float Strength = GridItemLevel::Progress(Level);
		for (const FName Parameter : { FName(TEXT("GuardFinish")), FName(TEXT("GripFinish")), FName(TEXT("PommelFinish")) })
		{
			Test.TestEqual(*Parameter.ToString(), MID->K2_GetScalarParameterValue(Parameter), Strength);
		}
		Test.TestEqual(TEXT("ARM015 blade"), MID->K2_GetScalarParameterValue(TEXT("Blade_RoughnessDelta")), -.22f * Strength);
		Test.TestEqual(TEXT("ARM015 no engraving"), MID->K2_GetScalarParameterValue(TEXT("EngravingHighlight")), 1.f);
		Test.TestEqual(TEXT("ARM015 no gold"), MID->K2_GetScalarParameterValue(TEXT("EngravingGoldAmount")), 0.f);
	}

	// Evidence only: no force-solo or trial projection in the gameplay worlds.
	void CheckProductionPrestige(FAutomationTestBase& Test, UStaticMeshComponent* Mesh,
		UGridItemVisualEffectsComponent* Effects, int32 Level, bool bCheckSimulation = false)
	{
		CheckARM014Fittings(Test, Mesh, Level);
		if (!Test.TestNotNull(TEXT("Prestige executor"), Effects)) return;
		Test.TestEqual(TEXT("Production aura count"), Effects->GetConfiguredEffectCount(), Level > 1 ? 1 : 0);
		UNiagaraComponent* Effect = Effects->GetEffectComponent(0);
		if (Level == 1) { Test.TestNull(TEXT("N1 has no component"), Effect); return; }
		if (!Test.TestNotNull(TEXT("Production Niagara component"), Effect)) return;
		Test.TestTrue(TEXT("Direct attachment"), Effect->GetAttachParent() == Mesh);
		Test.TestEqual(TEXT("Production strength"), Effect->GetOverrideParameters().GetParameterValue<float>(
			FNiagaraVariable(FNiagaraTypeDefinition::GetFloatDef(), FGridItemNiagaraEffectConfig::PrestigeParameter())), GridItemLevel::Progress(Level));
		if (!bCheckSimulation) return;
		const auto Controller = Effect->GetSystemInstanceController();
		if (Test.TestTrue(TEXT("Game Niagara running"), Effect->IsActive() && Controller.IsValid() && Controller->IsValid() &&
			Controller->GetActualExecutionState() == ENiagaraExecutionState::Active))
		{
			Test.TestFalse(TEXT("Gameplay uses normal batched Niagara"), Controller->IsSolo());
			// Synchronize before reading emitter internals on the game thread.
			Controller->WaitForConcurrentTickAndFinalize();
			const FNiagaraSystemInstance* Instance = Controller->GetSystemInstance_Unsafe();
			if (Test.TestNotNull(TEXT("Game instance"), Instance))
			{
				uint32 Spawned = 0;
				for (const auto& Emitter : Instance->GetEmitters()) Spawned += Emitter->GetTotalSpawnedParticles();
				Test.AddInfo(FString::Printf(TEXT("AURA013 game simulation N%d: age %.2f, spawned %u"), Level, Instance->GetAge(), Spawned));
				Test.TestTrue(TEXT("Actual game particle emission"), Spawned > 0);
			}
		}
	}

	void CapturePrestigePIE(FAutomationTestBase& Test, FViewport* Viewport, const TCHAR* Name, const TCHAR* Folder = TEXT("DevTemp/AURA013"))
	{
		TArray<FColor> Pixels;
		if (!Test.TestTrue(TEXT("PIE native readback"), Viewport && Viewport->ReadPixels(Pixels) && !Pixels.IsEmpty())) return;
		const FIntPoint Size = Viewport->GetSizeXY();
		// Scene backbuffers can carry zero alpha. Preserve the RGB evidence.
		for (FColor& Pixel : Pixels) Pixel.A = 255;
		TArray64<uint8> PNG;
		FImageUtils::PNGCompressImageArray(Size.X, Size.Y, Pixels, PNG);
		const FString Dir = FPaths::ProjectSavedDir() / Folder;
		IFileManager::Get().MakeDirectory(*Dir, true);
		Test.TestTrue(TEXT("PIE evidence written"), FFileHelper::SaveArrayToFile(PNG, *(Dir / Name)));
	}

	struct FWorkshopEvidence
	{
		FGridCanonicalRegistryFixture Registry;
		TSharedRef<SGridItemWorkshopViewport> Workshop = SNew(SGridItemWorkshopViewport);
		TSharedRef<SWindow> Window = SNew(SWindow).Title(FText::FromString(TEXT("Inspection GPU")))
			.ClientSize(FVector2D(800, 800)).SizingRule(ESizingRule::FixedSize)[Workshop];
		int32 Index = 0;
		int32 Frame = 0;
		double CaseStarted = 0.;
		int32 Captures = 0;
		FGridItemInspectionView View;
		double Start = FPlatformTime::Seconds();

		~FWorkshopEvidence()
		{
			FSlateApplication::Get().RequestDestroyWindow(Window);
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridInspectionWorkshopGPU, "Game.UI.Items.Inspection.WorkshopGPU",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter | EAutomationTestFlags::NonNullRHI)

bool FGridInspectionWorkshopGPU::RunTest(const FString&)
{
	const auto State = MakeShared<FWorkshopEvidence>();
	if (!TestTrue(TEXT("Canonical registry for workshop"), State->Registry.bReady))
	{
		return false;
	}
	FSlateApplication::Get().AddWindow(State->Window);
	FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShared<FFunctionLatentCommand>(
		[this, State]()
		{
			const TCHAR* Items[] = { TEXT("Weapon_LongSword_01"), TEXT("Weapon_HolyAegis_01"), TEXT("Weapon_ArcaneOrb_01"), TEXT("Item_Torch"),
				TEXT("Item_Potion_Healing_01"), TEXT("Weapon_StraightSword_01"), TEXT("Weapon_StraightSword_01"), TEXT("Weapon_StraightSword_01"),
				TEXT("Weapon_StraightSword_01"), TEXT("Weapon_StraightSword_01"), TEXT("Weapon_LongSword_01"), TEXT("Weapon_LongSword_01"),
				TEXT("Weapon_LongSword_01"), TEXT("Weapon_LongSword_01") };
			const int32 Levels[] = { 1, 1, 1, 0, 0, 1, 2, 3, 4, 5, 2, 3, 4, 5 };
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
				if (!TestTrue(*Name, State->Workshop->Display(State->View, true) == EGridItemPreviewResult::Ready))
				{
					++State->Index;
					return false;
				}
				State->Workshop->Frame(FRotator(-10.0, 75.0, 0.0));
				State->Workshop->OrbitZoom(1.5);
				const UStaticMeshComponent* Mesh = State->Workshop->GetMesh();
				if (!TestTrue(TEXT("Workshop uses canonical mesh"), Mesh && Mesh->GetStaticMesh() == State->View.Item.WorldMesh.Get()))
					return true;
				if (Item.ItemDefinitionId == TEXT("Weapon_StraightSword_01"))
				{
					CheckARM014Fittings(*this, Mesh, Item.ItemLevel);
				}
				if (Item.ItemDefinitionId == TEXT("Weapon_LongSword_01"))
				{
					CheckARM015Fittings(*this, Mesh, Item.ItemLevel);
				}
				State->Frame = 1;
			}
			++State->Frame;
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
			const auto Viewport = State->Workshop->GetSceneViewport();
			TArray<FColor> Pixels;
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridLongSwordContextsGPU, "Game.UI.Items.Inspection.LongSwordContextsGPU",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter | EAutomationTestFlags::NonNullRHI)

bool FGridLongSwordContextsGPU::RunTest(const FString&)
{
	const auto State = MakeShared<FWorkshopEvidence>();
	if (!TestTrue(TEXT("Canonical registry"), State->Registry.bReady))
		return false;
	FSlateApplication::Get().AddWindow(State->Window);
	FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShared<FFunctionLatentCommand>(
		[this, State]()
		{
			const EGridWorkshopContext Contexts[] = { EGridWorkshopContext::Examination, EGridWorkshopContext::Floor, EGridWorkshopContext::Decor,
				EGridWorkshopContext::Flight };
			const TCHAR* Names[] = { TEXT("Examen"), TEXT("Sol"), TEXT("Decor"), TEXT("Vol") };
			if (State->Index >= 20)
				return true;
			if (FPlatformTime::Seconds() - State->Start > 120.)
			{
				AddError(TEXT("ARM015 contexts timed out"));
				return true;
			}
			const int32 Level = State->Index / 4 + 1;
			const int32 ContextIndex = State->Index % 4;
			const EGridWorkshopContext Context = Contexts[ContextIndex];
			if (State->Frame == 0)
			{
				if (!TestTrue(TEXT("Resolve ARM015 exact level"),
						FGridItemInspectionReadModel::ResolveExact(State->Registry.Registry.Get(), TEXT("Weapon_LongSword_01"), Level, State->View)))
					return true;
				const auto& Item = State->View.Item;
				TestTrue(TEXT("Canonical world and equipped fallback use one mesh"), Item.WorldMesh == Item.EquippedMesh);
				TestTrue(TEXT("Canonical identity visual transform"), Item.WorldVisualTransform.Equals(FTransform::Identity));
				TestFalse(TEXT("No persistent held emitter preview"), FGridWorkshopContext::CanShow(State->View, EGridWorkshopContext::Held));
				TestFalse(TEXT("No dedicated projectile appearance"), State->View.HasProjectileAppearance());
				TestTrue(TEXT("Existing generic throw is authored"), Item.Weapon.Projectile.bGenericThrowAuthored);
				TestTrue(TEXT("Context available"), FGridWorkshopContext::CanShow(State->View, Context));
				if (!TestTrue(TEXT("Native stage ready"), State->Workshop->Display(State->View, true, Context) == EGridItemPreviewResult::Ready))
					return true;
				TestFalse(TEXT("Required stage meshes loaded"), State->Workshop->HasStageError());
				State->Workshop->SetLighting(ContextIndex == 2 ? EGridWorkshopLighting::Torch : EGridWorkshopLighting::Studio);
				State->Workshop->Frame(FRotator(-12., 75., 0.));
				const auto* Mesh = State->Workshop->GetMesh();
				if (!TestTrue(TEXT("Exact canonical mesh"), Mesh && Mesh->GetStaticMesh() == Item.WorldMesh.Get()))
					return true;
				TestEqual(TEXT("Preview collision disabled"), Mesh->GetCollisionEnabled(), ECollisionEnabled::NoCollision);
				const FVector Size = Mesh->GetStaticMesh()->GetBounds().BoxExtent * 2.;
				TestTrue(TEXT("Preserved X width, Y thickness, Z length"), Size.Equals(FVector(25., 3.28, 118.09), .15));
				CheckARM015Fittings(*this, Mesh, Level);
				auto* Icon = Item.ItemIcon.LoadSynchronous();
				if (TestNotNull(TEXT("Canonical inventory icon"), Icon))
				{
					UTexture* Textures[] = { Icon };
					FTextureCompilingManager::Get().FinishCompilation(Textures);
					TestTrue(TEXT("Square icon at least 48 pixels after texture compilation"), Icon->GetSizeX() == Icon->GetSizeY() && Icon->GetSizeX() >= 48);
				}
				if (Level == 1 && ContextIndex == 0)
				{
					AddInfo(FString::Printf(TEXT("ARM015 size %s icon %dx%d (import %dx%d), flight context %s"), *Size.ToString(), Icon ? Icon->GetSizeX() : 0,
						Icon ? Icon->GetSizeY() : 0, Icon ? Icon->GetImportedSize().X : 0, Icon ? Icon->GetImportedSize().Y : 0,
						FGridWorkshopContext::CanShow(State->View, EGridWorkshopContext::Flight) ? TEXT("available") : TEXT("unavailable")));
				}
			}
			if (++State->Frame < 35)
				return false;
			const auto Viewport = State->Workshop->GetSceneViewport();
			if (!TestTrue(TEXT("Native viewport"), Viewport.IsValid()))
				return true;
			Viewport->Draw(false);
			const FString Name = FString::Printf(TEXT("Atelier_%s_N%d.png"), Names[ContextIndex], Level);
			CapturePrestigePIE(*this, Viewport.Get(), *Name, TEXT("DevTemp/ARM01504_Contexts"));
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
			RoomCamera = TWeakObjectPtr<ACameraActor>(),
			RoomTarget = TWeakObjectPtr<ATargetPoint>(), OriginalView = TWeakObjectPtr<AActor>(),
			InventoryVisibility = ESlateVisibility::Visible]() mutable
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
					TEXT("Item_Torch"), TEXT("Item_Potion_Healing_01"), TEXT("EmptyVial"),
					TEXT("Weapon_StraightSword_01"), TEXT("Weapon_StraightSword_01") };
				for (int32 Index = 0; Index < UE_ARRAY_COUNT(Items); ++Index)
				{
					FGridItemInstance Item;
					Item.ItemDefinitionId = Items[Index];
					Item.ItemLevel = Index < 3 || Index == 6 ? 1 : Index == 7 ? 5 : 0;
					Item.bLightsEnabled = Index == 3;
					Item.RuntimeObjectId = FGuid::NewGuid();
					if (!TestTrue(Items[Index], Party->AddItemInstanceToSelectedCharacterInventory(Item))) return true;
				}
				FGridItemInstance LongSwordN5;
				LongSwordN5.ItemDefinitionId = TEXT("Weapon_LongSword_01");
				LongSwordN5.ItemLevel = 5;
				LongSwordN5.RuntimeObjectId = FGuid::NewGuid();
				if (!TestTrue(TEXT("Add ARM015 N5 to isolated inventory"), Party->AddItemInstanceToSelectedCharacterInventory(LongSwordN5)))
					return true;
				if (!TestTrue(TEXT("Save only the isolated inventory fixture"), Party->SaveCurrentGame(Error)) ||
					!TestTrue(TEXT("Isolated inventory fixture remains saved"),
						UGameplayStatics::DoesSaveGameExist(FixtureSlot, 0)))
				{
					AddError(Error.ToString());
					return true;
				}
				// Verify the actual published anchors, then temporarily remove the
				// camera tag in PIE only to exercise safe refusal.
				for (TActorIterator<ACameraActor> It(World); It; ++It)
				{
					if (!It->ActorHasTag(TEXT("InspectionStudioCamera"))) continue;
					if (RoomCamera.IsValid()) { AddError(TEXT("Duplicate authored camera")); return true; }
					RoomCamera = *It;
				}
				for (TActorIterator<ATargetPoint> It(World); It; ++It)
				{
					if (!It->ActorHasTag(TEXT("InspectionStudioTarget"))) continue;
					if (RoomTarget.IsValid()) { AddError(TEXT("Duplicate authored target")); return true; }
					RoomTarget = *It;
				}
				if (!TestTrue(TEXT("Published studio anchors"), RoomCamera.IsValid() && RoomTarget.IsValid())) return true;
				RoomCamera->Tags.Remove(TEXT("InspectionStudioCamera"));
				OriginalView = PC->GetViewTarget();
				Party->ToggleInventoryWidget();
				if (!TestNotNull(TEXT("PIE inventory"), Party->GetInventoryWidget())) return true;
				Phase = 1;
				return false;
			}
			UGridInventoryWidget* Inventory = Party->GetInventoryWidget();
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
						InventoryVisibility = Inventory->GetVisibility();
						TestFalse(TEXT("Missing room refuses Examine"),
							Inventory->ExecuteInventoryContextAction(EGridItemActionType::Examine, EGridInventoryUiSlotType::Inventory, Slot));
						Phase = 2;
						return false;
					}
				}
				AddError(TEXT("No lit torch in the isolated bag"));
				return true;
			}
			if (Phase == 2)
			{
				TArray<UUserWidget*> Widgets;
				UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Widgets, UGridItemExaminationWidget::StaticClass(), true);
				TestTrue(TEXT("Missing room leaves no examination widget"), Widgets.IsEmpty());
				TestFalse(TEXT("Missing room leaves no open examination"), Inventory->IsItemExaminationOpen());
				TestTrue(TEXT("Missing room preserves camera"), PC->GetViewTarget() == OriginalView.Get());
				TestTrue(TEXT("Missing room preserves inventory"), Inventory->GetVisibility() == InventoryVisibility);
				Phase = 3;
				return false;
			}
			if (Phase == 3)
			{
				RoomCamera->Tags.AddUnique(TEXT("InspectionStudioCamera"));
				const UGridItemSubsystem* Registry = World->GetGameInstance()->GetSubsystem<UGridItemSubsystem>();
				FGridItemInspectionView Vial;
				if (TestTrue(TEXT("Resolve the vial fixture"), FGridItemInspectionReadModel::ResolveDefault(Registry, TEXT("EmptyVial"), Vial)) &&
					!Vial.HasMeshReference())
				{
					bool bFound = false;
					for (int32 Slot = 0; Slot < 100; ++Slot)
					{
						FGridFacingTargetContext Target;
						TArray<FGridItemContextAction> Actions;
						if (!Inventory->BuildContextActionsForSlot(EGridInventoryUiSlotType::Inventory, Slot, Target, Actions) ||
							Inventory->LastContextItem.ItemDefinitionId != TEXT("EmptyVial")) continue;
						bFound = true;
						TestFalse(TEXT("Missing mesh refuses Examine"), Inventory->ExecuteInventoryContextAction(
							EGridItemActionType::Examine, EGridInventoryUiSlotType::Inventory, Slot));
						break;
					}
					TestTrue(TEXT("Vial in isolated inventory"), bFound);
					TestFalse(TEXT("Missing mesh leaves no open examination"), Inventory->IsItemExaminationOpen());
					TestTrue(TEXT("Missing mesh preserves camera"), PC->GetViewTarget() == OriginalView.Get());
					TestTrue(TEXT("Missing mesh preserves inventory"), Inventory->GetVisibility() == InventoryVisibility);
					TArray<UUserWidget*> Widgets;
					UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Widgets, UGridItemExaminationWidget::StaticClass(), true);
					TestTrue(TEXT("Missing mesh leaves no examination widget"), Widgets.IsEmpty());
				}
				Phase = 4;
				return false;
			}

			// Route the actual inventory action through the authored-camera path.
			if (!PC->PlayerCameraManager || !Viewport->Viewport || !Inventory) return false;
			if (Phase == 4)
			{
				if (++Count < 25) return false;
				OriginalView = PC->GetViewTarget();
				InventoryVisibility = Inventory->GetVisibility();
				for (int32 Slot = 0; Slot < 100; ++Slot)
				{
					FGridFacingTargetContext Target;
					TArray<FGridItemContextAction> Actions;
					if (Inventory->BuildContextActionsForSlot(EGridInventoryUiSlotType::Inventory, Slot, Target, Actions) &&
						Inventory->LastContextItem.ItemDefinitionId == TEXT("Item_Potion_Healing_01"))
					{
						if (!TestTrue(TEXT("Inventory Examine opens real room"),
							Inventory->ExecuteInventoryContextAction(EGridItemActionType::Examine, EGridInventoryUiSlotType::Inventory, Slot) &&
							Inventory->IsItemExaminationOpen())) return true;
						Count = 0;
						Phase = 5;
						return false;
					}
				}
				AddError(TEXT("No healing potion in isolated inventory"));
				return true;
			}
			if (++Count < 40) return false;
			TestTrue(TEXT("Camera remains fixed"), PC->GetViewTarget() == RoomCamera.Get());
			TestTrue(TEXT("Underlying inventory is hidden"), Inventory->GetVisibility() == ESlateVisibility::Hidden);
			TArray<UUserWidget*> Widgets;
			UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Widgets, UGridItemExaminationWidget::StaticClass(), true);
			TestEqual(TEXT("Exactly one examination widget in the viewport"), Widgets.Num(), 1);
			if (!Widgets.IsEmpty())
			{
				TestNull(TEXT("No retired Render Target image"), Widgets[0]->GetWidgetFromName(TEXT("Image_RenderTarget")));
				TestNull(TEXT("No retired fallback icon"), Widgets[0]->GetWidgetFromName(TEXT("Image_FallbackIcon")));
				TestNull(TEXT("No retired unavailable text"), Widgets[0]->GetWidgetFromName(TEXT("Text_PreviewUnavailable")));
				TestNull(TEXT("No retired controls hint"), Widgets[0]->GetWidgetFromName(TEXT("Text_ControlsHint")));
				UVerticalBox* Stats = Cast<UVerticalBox>(Widgets[0]->GetWidgetFromName(TEXT("VerticalBox_Stats")));
				if (TestNotNull(TEXT("Native stat container"), Stats))
					TestEqual(TEXT("Potion has no stat rows"), Stats->GetChildrenCount(), 0);
				UWidget* StatsSection = Widgets[0]->GetWidgetFromName(TEXT("Section_Stats"));
				if (TestNotNull(TEXT("Native stat section"), StatsSection))
					TestTrue(TEXT("Empty stat section is collapsed"), StatsSection->GetVisibility() == ESlateVisibility::Collapsed);
				UVerticalBox* Actions = Cast<UVerticalBox>(Widgets[0]->GetWidgetFromName(TEXT("VerticalBox_Actions")));
				if (TestNotNull(TEXT("Native action container"), Actions) &&
					TestEqual(TEXT("Healing potion has one visible action row"), Actions->GetChildrenCount(), 1))
				{
					UGridItemExaminationActionWidget* Row = Cast<UGridItemExaminationActionWidget>(Actions->GetChildAt(0));
					if (TestNotNull(TEXT("Dedicated action row, no tooltip adapter"), Row))
					{
						UTextBlock* Cost = Cast<UTextBlock>(Row->GetWidgetFromName(TEXT("Text_ActionCost")));
						UTextBlock* Effects = Cast<UTextBlock>(Row->GetWidgetFromName(TEXT("Text_ActionEffects")));
						if (TestNotNull(TEXT("Authored cost text"), Cost))
						{
							TestFalse(TEXT("Cost is populated"), Cost->GetText().IsEmpty());
						}
						if (TestNotNull(TEXT("Authored effects text"), Effects))
						{
							TestTrue(TEXT("Actual healing displayed"), Effects->GetText().ToString().Contains(TEXT("+20")));
						}
					}
				}
			}
			TArray<FColor> Pixels;
			const FIntPoint Size = Viewport->Viewport->GetSizeXY();
			TestTrue(TEXT("Real viewport renders published room"), Viewport->Viewport->ReadPixels(Pixels) &&
				Size.X > 0 && Size.Y > 0 && Pixels.Num() == Size.X * Size.Y);
			TestTrue(TEXT("Real viewport has visible pixels"), Pixels.ContainsByPredicate([](const FColor& Pixel)
				{ return FMath::Max3(Pixel.R, Pixel.G, Pixel.B) > 8; }));
			AGridItemPreviewActor* Visual = nullptr;
			for (TActorIterator<AGridItemPreviewActor> It(World); It; ++It)
			{
				if (It->HasAnyFlags(RF_Transient))
				{
					if (Visual) AddError(TEXT("Multiple dungeon presentation actors"));
					Visual = *It;
				}
			}
			if (TestNotNull(TEXT("Non-interactive visual in real world"), Visual))
			{
				TestFalse(TEXT("Visual has no collision"), Visual->GetActorEnableCollision());
				TestTrue(TEXT("Target is the visual centre"), Visual->GetPresentationBounds().Origin.Equals(RoomTarget->GetActorLocation(), 0.1));
				UButton* Profile = Widgets.IsEmpty() ? nullptr : Cast<UButton>(Widgets[0]->GetWidgetFromName(TEXT("Button_Profile")));
				UButton* Reset = Widgets.IsEmpty() ? nullptr : Cast<UButton>(Widgets[0]->GetWidgetFromName(TEXT("Button_Reset")));
				if (TestNotNull(TEXT("Profile button"), Profile) && TestNotNull(TEXT("Reset button"), Reset))
				{
					const FTransform CameraTransform = RoomCamera->GetActorTransform();
					const FTransform Initial = Visual->GetActorTransform();
					TestTrue(TEXT("Navigation enabled"), Profile->GetIsEnabled() && Reset->GetIsEnabled());
					Profile->OnClicked.Broadcast();
					TestFalse(TEXT("Profile rotates the object"), Visual->GetActorQuat().Equals(Initial.GetRotation()));
					TestTrue(TEXT("Profile preserves centre"), Visual->GetPresentationBounds().Origin.Equals(RoomTarget->GetActorLocation(), 0.1));
					Reset->OnClicked.Broadcast();
					TestTrue(TEXT("Reset restores object transform"), Visual->GetActorTransform().Equals(Initial, 0.1));
					TestTrue(TEXT("Camera transform unchanged"), RoomCamera->GetActorTransform().Equals(CameraTransform));
				}
			}
			for (const FWorldContext& Context : GEngine->GetWorldContexts())
			{
				TestFalse(TEXT("Dungeon Examine does not create a second world"), Context.WorldType == EWorldType::GamePreview);
			}
			Inventory->CloseItemExamination();
			TestFalse(TEXT("Dungeon Examine closes"), Inventory->IsItemExaminationOpen());
			TestTrue(TEXT("Original player camera restored"), PC->GetViewTarget() == OriginalView.Get());
			TestTrue(TEXT("Inventory visibility restored"), Inventory->GetVisibility() == InventoryVisibility);
			TestFalse(TEXT("Transient visual destroyed"), IsValid(Visual));

			// Reopen through the real inventory route with an item that has stats.
			const UGridItemSubsystem* Registry = World->GetGameInstance()->GetSubsystem<UGridItemSubsystem>();
			bool bFoundSword = false;
			for (int32 Slot = 0; Slot < 100; ++Slot)
			{
				FGridFacingTargetContext Target;
				TArray<FGridItemContextAction> ContextActions;
				if (!Inventory->BuildContextActionsForSlot(EGridInventoryUiSlotType::Inventory, Slot, Target, ContextActions) ||
					Inventory->LastContextItem.ItemDefinitionId != TEXT("Weapon_LongSword_01")) continue;
				bFoundSword = true;
				const FGridItemInstance Sword = Inventory->LastContextItem;
				FGridItemExaminationData Expected;
				if (!TestTrue(TEXT("Resolve physical sword stats"), FGridItemExaminationData::Build(Registry, Sword, Expected)) ||
					!TestTrue(TEXT("Sword has canonical stats"), !Expected.Facts.IsEmpty())) break;
				if (!TestTrue(TEXT("Inventory Examine opens sword"), Inventory->ExecuteInventoryContextAction(
					EGridItemActionType::Examine, EGridInventoryUiSlotType::Inventory, Slot) &&
					Inventory->IsItemExaminationOpen())) break;
				Widgets.Reset();
				UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Widgets, UGridItemExaminationWidget::StaticClass(), true);
				if (TestEqual(TEXT("One reopened examination widget"), Widgets.Num(), 1))
				{
					UTextBlock* Name = Cast<UTextBlock>(Widgets[0]->GetWidgetFromName(TEXT("Text_ItemName")));
					UTextBlock* Weight = Cast<UTextBlock>(Widgets[0]->GetWidgetFromName(TEXT("Text_Weight")));
					UTextBlock* Quantity = Cast<UTextBlock>(Widgets[0]->GetWidgetFromName(TEXT("Text_Quantity")));
					if (TestNotNull(TEXT("Native item name"), Name))
						TestTrue(TEXT("Sword name comes from registry"), Name->GetText().EqualTo(Expected.View.Item.DisplayName));
					if (TestNotNull(TEXT("Native unit weight"), Weight))
						TestTrue(TEXT("Unit weight comes from registry"), Weight->GetText().EqualTo(FText::AsNumber(Expected.View.Item.WeightKg)));
					if (TestNotNull(TEXT("Native quantity value"), Quantity))
					{
						UHorizontalBox* Row = Cast<UHorizontalBox>(Quantity->GetParent());
						const bool bDedicatedRow = Row && Row->GetChildrenCount() == 2 &&
							Cast<UTextBlock>(Row->GetChildAt(0)) && Cast<UTextBlock>(Row->GetChildAt(1));
						TestTrue(TEXT("Physical quantity remains accurate"), Quantity->GetText().EqualTo(FText::AsNumber(Expected.View.Quantity)));
						if (bDedicatedRow)
						{
							TestTrue(TEXT("Quantity row visible for single items"), Row->GetVisibility() != ESlateVisibility::Collapsed);
						}
					}
					UVerticalBox* Stats = Cast<UVerticalBox>(Widgets[0]->GetWidgetFromName(TEXT("VerticalBox_Stats")));
					if (TestNotNull(TEXT("Sword stat container"), Stats) &&
						TestEqual(TEXT("One native stat row per canonical fact"), Stats->GetChildrenCount(), Expected.Facts.Num()))
					{
						for (int32 Index = 0; Index < Expected.Facts.Num(); ++Index)
						{
							const FGridWeaponTooltipFact& Fact = Expected.Facts[Index];
							UGridItemExaminationStatWidget* Row = Cast<UGridItemExaminationStatWidget>(Stats->GetChildAt(Index));
							if (!TestNotNull(TEXT("Dedicated stat row, no tooltip adapter"), Row)) continue;
							UTextBlock* Label = Cast<UTextBlock>(Row->GetWidgetFromName(TEXT("Text_Label")));
							UTextBlock* Value = Cast<UTextBlock>(Row->GetWidgetFromName(TEXT("Text_Value")));
							if (TestNotNull(TEXT("Authored stat label"), Label))
								TestTrue(TEXT("Displayed stat label equals canonical fact"), Label->GetText().EqualTo(Fact.Label));
							if (TestNotNull(TEXT("Authored stat value"), Value))
								TestTrue(TEXT("Displayed stat value equals canonical fact"), Value->GetText().EqualTo(Fact.ValueText));
						}
					}
				}
				Inventory->CloseItemExamination();
				TestFalse(TEXT("Sword examination closes"), Inventory->IsItemExaminationOpen());
				TestTrue(TEXT("Sword close restores camera"), PC->GetViewTarget() == OriginalView.Get());
				TestTrue(TEXT("Sword close restores inventory"), Inventory->GetVisibility() == InventoryVisibility);
				break;
			}
			TestTrue(TEXT("Long sword in isolated inventory"), bFoundSword);

			// The session methods are also used by the mouse handlers. Exercise
			// their geometry without synthetic Slate input or another screenshot.
			UGameInstance* GI = World->GetGameInstance();
			FGridItemInstance Item;
			Item.ItemDefinitionId = TEXT("Item_Potion_Healing_01");
			Item.RuntimeObjectId = FGuid::NewGuid();
			Item.Quantity = 1;
			FGridItemInspectionView View;
			FGridItemRuntimePreview Navigation;
			if (TestTrue(TEXT("Resolve navigation fixture"), FGridItemInspectionReadModel::ResolvePhysical(
				GI ? GI->GetSubsystem<UGridItemSubsystem>() : nullptr, Item, View)) &&
				TestTrue(TEXT("Open navigation fixture"), Navigation.OpenDungeon(PC, View)))
			{
				AGridItemPreviewActor* Object = Navigation.GetPreviewActor();
				const FTransform Initial = Object->GetActorTransform();
				const FTransform CameraTransform = RoomCamera->GetActorTransform();
				const float Fov = RoomCamera->GetCameraComponent()->FieldOfView;
				const FVector Center = Object->GetPresentationBounds().Origin;
				const FVector Eye = RoomCamera->GetActorLocation();
				Navigation.Drag(FVector2D(120.0, 30.0));
				TestFalse(TEXT("Drag rotates object"), Object->GetActorQuat().Equals(Initial.GetRotation()));
				Navigation.Zoom(2.0);
				TestTrue(TEXT("Wheel moves object closer"), FVector::Dist(Eye, Object->GetPresentationBounds().Origin) < FVector::Dist(Eye, Center));
				const FVector BeforePan = Object->GetPresentationBounds().Origin;
				Navigation.Pan(FVector2D(80.0, 0.0), 800.0);
				TestTrue(TEXT("Pan moves object right"), FVector::DotProduct(Object->GetPresentationBounds().Origin - BeforePan,
					RoomCamera->GetActorRightVector()) > 0.0);
				TestTrue(TEXT("Real object scale preserved"), Object->GetActorScale3D().Equals(Initial.GetScale3D()));
				TestTrue(TEXT("Fixed camera transform preserved"), RoomCamera->GetActorTransform().Equals(CameraTransform));
				TestEqual(TEXT("Fixed camera FOV preserved"), RoomCamera->GetCameraComponent()->FieldOfView, Fov);
				Navigation.Frame();
				TestTrue(TEXT("Reset restores initial centre"), Object->GetPresentationBounds().Origin.Equals(Center, 0.1));
				TestTrue(TEXT("Reset restores initial pose"), Object->GetActorTransform().Equals(Initial, 0.1));
				Navigation.Close();
				TestTrue(TEXT("View restored after navigation fixture"), PC->GetViewTarget() == OriginalView.Get());
			}
			// The ARM015 physical progression uses the same native room, without any prestige activation.
			for (int32 Level : { 1, 2, 3, 4, 5, 1 })
			{
				Item.ItemDefinitionId = TEXT("Weapon_LongSword_01");
				Item.ItemLevel = Level;
				if (TestTrue(TEXT("Resolve physical ARM015"), FGridItemInspectionReadModel::ResolvePhysical(Registry, Item, View)) &&
					TestTrue(TEXT("Open ARM015 in native examination room"), Navigation.OpenDungeon(PC, View)))
				{
					if (auto* Object = Navigation.GetPreviewActor())
					{
						CheckARM015Fittings(*this, Object->GetPreviewMesh(), Level);
					}
					else
					{
						AddError(TEXT("ARM015 preview actor missing"));
					}
					Navigation.Close();
					TestTrue(TEXT("ARM015 close restores camera"), PC->GetViewTarget() == OriginalView.Get());
				}
			}
			// Exercise every canonical level in the same real PIE room.
			for (int32 Level = 1; Level <= 5; ++Level)
			{
				Item.ItemDefinitionId = TEXT("Weapon_StraightSword_01");
				Item.ItemLevel = Level;
				if (TestTrue(TEXT("Resolve physical ARM014"), FGridItemInspectionReadModel::ResolvePhysical(Registry, Item, View)) &&
					TestTrue(TEXT("Open ARM014 in the native examination room"), Navigation.OpenDungeon(PC, View)))
				{
					if (auto* Object = Navigation.GetPreviewActor())
					{
						CheckProductionPrestige(*this, Object->GetPreviewMesh(), Object->GetPreviewEffects(), Level);
					}
					else
					{
						AddError(TEXT("ARM014 preview actor missing"));
					}
					Navigation.Close();
					TestTrue(TEXT("ARM014 close restores camera"), PC->GetViewTarget() == OriginalView.Get());
				}
			}
			return true;
		}));
	// ARM015 manipulation: actual inventory actions and world pickup round-trip, no attack.
	FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShared<FFunctionLatentCommand>(
		[this, Deadline = FPlatformTime::Seconds() + 180.0, Step = 0, Frame = 0, Level = 5, Id = FGuid(), Original = TWeakObjectPtr<AActor>()]() mutable
		{
			if (FPlatformTime::Seconds() >= Deadline)
			{
				AddError(TEXT("ARM015 manipulation timed out"));
				return true;
			}
			UWorld* World = GEditor ? GEditor->PlayWorld : nullptr;
			APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
			AGrimrockPartyPawn* Party = PC ? Cast<AGrimrockPartyPawn>(PC->GetPawn()) : nullptr;
			UGridInventoryWidget* Inventory = Party ? Party->GetInventoryWidget() : nullptr;
			if (!TestNotNull(TEXT("ARM015 PIE inventory"), Inventory))
				return true;
			const auto FindSlot = [&]() -> int32
			{
				for (int32 Slot = 0; Slot < 100; ++Slot)
				{
					FGridFacingTargetContext Target;
					TArray<FGridItemContextAction> Actions;
					if (Inventory->BuildContextActionsForSlot(EGridInventoryUiSlotType::Inventory, Slot, Target, Actions) &&
						Inventory->LastContextItem.ItemDefinitionId == TEXT("Weapon_LongSword_01") && Inventory->LastContextItem.ItemLevel == Level &&
						(!Id.IsValid() || Id == Inventory->LastContextItem.RuntimeObjectId))
						return Slot;
				}
				return INDEX_NONE;
			};
			const auto Capture = [&](const TCHAR* Context)
			{
				const FString Name = FString::Printf(TEXT("PIE_%s_N%d.png"), Context, Level);
				CapturePrestigePIE(*this, World->GetGameViewport()->Viewport, *Name, TEXT("DevTemp/ARM01504_Contexts"));
				if (FCString::Strcmp(Context, TEXT("Sol")) != 0)
				{
					const auto GameWidget = World->GetGameViewport()->GetGameViewportWidget();
					const auto Window = GameWidget.IsValid() ? FSlateApplication::Get().FindWidgetWindow(GameWidget.ToSharedRef()) : nullptr;
					TArray<FColor> Pixels;
					FIntVector Size(0, 0, 0);
					if (TestTrue(TEXT("Rendered game UI capture"),
							Window.IsValid() && FSlateApplication::Get().TakeScreenshot(Window.ToSharedRef(), Pixels, Size) && !Pixels.IsEmpty()))
					{
						for (FColor& Pixel : Pixels)
							Pixel.A = 255;
						TArray64<uint8> PNG;
						FImageUtils::PNGCompressImageArray(Size.X, Size.Y, Pixels, PNG);
						const FString Path = FPaths::ProjectSavedDir() / TEXT("DevTemp/ARM01504_Contexts") / (TEXT("UI_") + Name);
						TestTrue(TEXT("UI capture saved"), FFileHelper::SaveArrayToFile(PNG, *Path));
					}
				}
			};
			switch (Step)
			{
				case 0:
				{
					const int32 Slot = FindSlot();
					if (!TestTrue(TEXT("ARM015 inventory source found"), Slot != INDEX_NONE))
						return true;
					Id = Inventory->LastContextItem.RuntimeObjectId;
					Original = PC->GetViewTarget();
					Capture(TEXT("Inventaire"));
					if (!TestTrue(TEXT("ARM015 inventory Examine"),
							Inventory->ExecuteInventoryContextAction(EGridItemActionType::Examine, EGridInventoryUiSlotType::Inventory, Slot) &&
								Inventory->IsItemExaminationOpen()))
						return true;
					break;
				}
				case 1:
				{
					if (++Frame < 100)
						return false;
					AGridItemPreviewActor* Object = nullptr;
					for (TActorIterator<AGridItemPreviewActor> It(World); It; ++It)
					{
						Object = *It;
						break;
					}
					if (!TestNotNull(TEXT("Actual ARM015 examination actor"), Object))
						return true;
					CheckARM015Fittings(*this, Object->GetPreviewMesh(), Level);
					Capture(TEXT("Examiner"));
					Inventory->CloseItemExamination();
					TestTrue(TEXT("Player camera restored"), PC->GetViewTarget() == Original.Get());
					TestFalse(TEXT("Preview destroyed"), IsValid(Object));
					break;
				}
				case 2:
				{
					const int32 Slot = FindSlot();
					if (!TestTrue(TEXT("Same inventory GUID after examination"), Slot != INDEX_NONE))
						return true;
					if (!TestTrue(TEXT("Equip actual main hand"), Party->EquipSelectedCharacterItemFromInventorySlot(Slot, EGridEquipmentSlot::MainHand)))
						return true;
					FGridItemInstance Equipped;
					const auto* Component = Party->PartyInventoryComponent.Get();
					const int32 Character = Component->GetSelectedCharacterIndex();
					TestTrue(TEXT("Main hand keeps GUID and level"),
						Component->GetEquippedItem(Character, EGridEquipmentSlot::MainHand, Equipped) && Equipped.RuntimeObjectId == Id &&
							Equipped.ItemLevel == Level);
					TestFalse(TEXT("One handed weapon"), Component->IsTwoHandedEquipped(Character));
					TestFalse(TEXT("No permanent non-emitting sword in first person"), Party->IsHoldingItem(TEXT("Weapon_LongSword_01")));
					break;
				}
				case 3:
					if (++Frame < 50)
						return false;
					Capture(TEXT("Equipee"));
					if (!TestTrue(TEXT("Unequip to inventory"), Party->UnequipSelectedCharacterItemToInventory(EGridEquipmentSlot::MainHand)))
						return true;
					break;
				case 4:
				{
					const int32 Slot = FindSlot();
					if (!TestTrue(TEXT("Same GUID after unequip"), Slot != INDEX_NONE))
						return true;
					if (!TestTrue(TEXT("Drop via real inventory action"),
							Inventory->ExecuteInventoryContextAction(EGridItemActionType::DropToGround, EGridInventoryUiSlotType::Inventory, Slot)))
						return true;
					Party->ToggleInventoryWidget();
					break;
				}
				case 5:
				{
					if (++Frame < 260)
						return false;
					AGridItemActor* Dropped = nullptr;
					for (TActorIterator<AGridItemActor> It(World); It; ++It)
					{
						if (It->RuntimeObjectId == Id)
						{
							Dropped = *It;
							break;
						}
					}
					if (!TestNotNull(TEXT("Same physical actor GUID on floor"), Dropped))
						return true;
					TestEqual(TEXT("Floor retains N-level"), Dropped->WorldItemLevel, Level);
					CheckARM015Fittings(*this, Dropped->MeshComponent, Level);
					auto* Mesh = Dropped->MeshComponent.Get();
					TestTrue(TEXT("World pickup collision and physics"),
						Mesh->IsSimulatingPhysics() && Mesh->GetCollisionEnabled() != ECollisionEnabled::NoCollision);
					TestTrue(TEXT("Actual scale unchanged"), Mesh->GetComponentScale().Equals(FVector::OneVector, .01));
					AGridLevelRuntimeActor* Runtime = nullptr;
					for (TActorIterator<AGridLevelRuntimeActor> It(World); It; ++It)
					{
						Runtime = *It;
						break;
					}
					if (!TestNotNull(TEXT("Runtime pickup system"), Runtime))
						return true;
					Runtime->RefreshWorldItemPhysicsCells();
					const FBox Bounds = Mesh->Bounds.GetBox();
					const float FloorZ = Runtime->GetCellCenterWorld(Dropped->RuntimeCellX, Dropped->RuntimeCellY).Z;
					const bool bTipped = FMath::Abs(FVector::DotProduct(Mesh->GetUpVector(), FVector::UpVector)) < .65;
                // Chaos may retain contact jitter among other objects in the authored dungeon.
                // Require a low translation speed and a tipped pose, not perfectly zero angular velocity.
					const bool bSettled = Mesh->GetPhysicsLinearVelocity().Size() < 10.;
					if ((!bTipped || !bSettled) && Frame < 1200)
						return false;
					TestTrue(TEXT("World pickup reaches low linear velocity"), bSettled);
					TestTrue(TEXT("Sword is no longer balanced vertically"), bTipped);
					TestTrue(TEXT("World pickup stays above floor"), Bounds.Min.Z >= FloorZ - 12.);
					TestTrue(TEXT("World pickup fits a grid cell"), Bounds.GetSize().X < 200. && Bounds.GetSize().Y < 200.);
					AddInfo(FString::Printf(TEXT("ARM015 floor N%d: cell %d,%d, bounds %s, mass %.3f, speed %.3f"), Level, Dropped->RuntimeCellX,
						Dropped->RuntimeCellY, *Bounds.GetSize().ToString(), Mesh->GetMass(), Mesh->GetPhysicsLinearVelocity().Size()));
					Capture(TEXT("Sol"));
                // A free pickup may roll into another cell. Preserve the production reach rule:
                // position only the isolated PIE fixture closer before invoking the real pickup.
					const FIntPoint StartCell(Party->CurrentCellX, Party->CurrentCellY);
					const EGridEdge StartFacing = Party->Facing;
					const bool bApproach = !Runtime->CanPartyPickupItemActor(Dropped, Party);
					if (bApproach)
					{
						const FIntPoint Cell(Dropped->RuntimeCellX, Dropped->RuntimeCellY);
						if (!TestTrue(TEXT("Rolled pickup remains on a playable cell"),
								Runtime->LevelAsset && Runtime->LevelAsset->IsValidCoord(Cell.X, Cell.Y) &&
									Runtime->GetCell(Cell.X, Cell.Y).CellType != EGridCellType::Empty && !Runtime->GetCell(Cell.X, Cell.Y).bBlocksOccupancy))
							return true;
						AddInfo(TEXT("ARM015 rolled beyond reach; approach staged in isolated PIE, reach unchanged"));
						Party->SetGridStart(Runtime, Cell.X, Cell.Y, StartFacing);
					}
					const bool bPicked = Runtime->TryPickupItemActor(Dropped, Party);
					if (bApproach)
						Party->SetGridStart(Runtime, StartCell.X, StartCell.Y, StartFacing);
					if (!TestTrue(TEXT("Pick up actual dropped actor within reach"), bPicked))
						return true;
					TestFalse(TEXT("Picked actor removed"), IsValid(Dropped));
					Party->ToggleInventoryWidget();
					TestTrue(TEXT("Recovered same inventory GUID and level"), FindSlot() != INDEX_NONE);
					if (Level == 1)
						return true;
					Level = 1;
					Id.Invalidate();
					Step = 0;
					Frame = 0;
					return false;
				}
			}
			++Step;
			Frame = 0;
			return false;
		}));
	// Real inventory actions, with the exact production catalogue. Wait for
	// Niagara and the viewport, rather than inspecting activation on the same tick.
	FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShared<FFunctionLatentCommand>(
		[this, Deadline = FPlatformTime::Seconds() + 180.0, Step = 0, Frame = 0,
			Original = TWeakObjectPtr<AActor>(), Dropped = TArray<FGuid>()]() mutable
		{
			if (FPlatformTime::Seconds() >= Deadline) { AddError(TEXT("Prestige PIE actions timed out")); return true; }
			UWorld* World = GEditor ? GEditor->PlayWorld : nullptr;
			APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
			AGrimrockPartyPawn* Party = PC ? Cast<AGrimrockPartyPawn>(PC->GetPawn()) : nullptr;
			UGridInventoryWidget* Inventory = Party ? Party->GetInventoryWidget() : nullptr;
			if (!TestNotNull(TEXT("Prestige PIE inventory"), Inventory)) return true;
			auto Execute = [&](int32 Level, EGridItemActionType Action)
			{
				for (int32 Slot = 0; Slot < 100; ++Slot)
				{
					FGridFacingTargetContext Target;
					TArray<FGridItemContextAction> Actions;
					if (!Inventory->BuildContextActionsForSlot(EGridInventoryUiSlotType::Inventory, Slot, Target, Actions) ||
						Inventory->LastContextItem.ItemDefinitionId != TEXT("Weapon_StraightSword_01") ||
						Inventory->LastContextItem.ItemLevel != Level) continue;
					if (Action == EGridItemActionType::DropToGround) Dropped.Add(Inventory->LastContextItem.RuntimeObjectId);
					return Inventory->ExecuteInventoryContextAction(Action, EGridInventoryUiSlotType::Inventory, Slot);
				}
				return false;
			};
			if (Step == 0 || Step == 2)
			{
				if (Step == 0) Original = PC->GetViewTarget();
				if (!TestTrue(TEXT("ARM014 inventory Examine"), Execute(Step == 0 ? 5 : 1, EGridItemActionType::Examine) &&
					Inventory->IsItemExaminationOpen())) return true;
				++Step; Frame = 0; return false;
			}
			if (Step == 1 || Step == 3)
			{
				if (++Frame < 120) return false;
				AGridItemPreviewActor* Object = nullptr;
				for (TActorIterator<AGridItemPreviewActor> It(World); It; ++It) { Object = *It; break; }
				if (TestNotNull(TEXT("Actual inventory preview"), Object))
				{
					CheckProductionPrestige(*this, Object->GetPreviewMesh(), Object->GetPreviewEffects(), Step == 1 ? 5 : 1, true);
					CapturePrestigePIE(*this, World->GetGameViewport()->Viewport, Step == 1 ? TEXT("Examiner_N5.png") : TEXT("Examiner_N1.png"));
				}
				Inventory->CloseItemExamination();
				TestFalse(TEXT("Examine closes"), Inventory->IsItemExaminationOpen());
				TestTrue(TEXT("Player camera restored"), PC->GetViewTarget() == Original.Get());
				TestFalse(TEXT("Preview destroyed"), IsValid(Object));
				++Step; Frame = 0; return false;
			}
			if (Step == 4)
			{
				if (!TestTrue(TEXT("Drop N5 through inventory"), Execute(5, EGridItemActionType::DropToGround)) ||
					!TestTrue(TEXT("Drop N1 through inventory"), Execute(1, EGridItemActionType::DropToGround))) return true;
				Party->ToggleInventoryWidget();
				++Step; Frame = 0; return false;
			}
			if (++Frame < 150) return false;
			int32 Found = 0;
			for (TActorIterator<AGridItemActor> It(World); It; ++It)
			{
				if (!Dropped.Contains(It->RuntimeObjectId)) continue;
				++Found;
				CheckProductionPrestige(*this, It->MeshComponent, It->VisualEffectsComponent, It->WorldItemLevel, true);
			}
			TestEqual(TEXT("Both actual dropped items in dungeon"), Found, 2);
			CapturePrestigePIE(*this, World->GetGameViewport()->Viewport, TEXT("Dungeon_Dropped.png"));
			return true;
		}));
	// Controlled A/B in the actual PIE world: identical canonical N5 mesh/MID,
	// camera, lighting and actors. Only the presentation executor is toggled.
	// Off-dungeon transient stage avoids comparing different geometry or shadows.
	FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShared<FFunctionLatentCommand>(
		[this, Deadline = 0., Pass = 0, Frame = 0, Camera = TWeakObjectPtr<ACameraActor>(),
			Actors = TArray<TWeakObjectPtr<AGridItemActor>>(), Samples = TArray<float>()]() mutable
		{
			UWorld* World = GEditor ? GEditor->PlayWorld : nullptr;
			APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
			if (!TestNotNull(TEXT("Prestige benchmark player"), PC)) return true;
			if (Deadline == 0.)
			{
				Deadline = FPlatformTime::Seconds() + 120.;
				const auto* Registry = World->GetGameInstance()->GetSubsystem<UGridItemSubsystem>();
				FActorSpawnParameters Params;
				Params.ObjectFlags |= RF_Transient;
				Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
				const FVector Eye(100000., 100000., 5000.);
				Camera = World->SpawnActor<ACameraActor>(Eye, FRotator::ZeroRotator, Params);
				if (!TestTrue(TEXT("Benchmark camera"), Camera.IsValid())) return true;
				auto* CameraComponent = Camera->GetCameraComponent();
				CameraComponent->SetFieldOfView(65.f);
				CameraComponent->bConstrainAspectRatio = false;
				// Eliminate eye-adaptation drift between the off/on passes.
				auto& Exposure = CameraComponent->PostProcessSettings;
				Exposure.bOverride_AutoExposureMinBrightness = true;
				Exposure.bOverride_AutoExposureMaxBrightness = true;
				Exposure.AutoExposureMinBrightness = Exposure.AutoExposureMaxBrightness = 3.f;
				CameraComponent->PostProcessBlendWeight = 1.f;
				APointLight* Light = World->SpawnActor<APointLight>(Eye + FVector(0., 0., 200.), FRotator::ZeroRotator, Params);
				if (!TestNotNull(TEXT("Benchmark light"), Light)) return true;
				Light->GetLightComponent()->SetMobility(EComponentMobility::Movable);
				Light->PointLightComponent->SetIntensity(35000.f);
				Light->PointLightComponent->SetAttenuationRadius(2000.f);
				int32 SizeX = 0, SizeY = 0;
				PC->GetViewportSize(SizeX, SizeY);
				const double Aspect = SizeY > 0 ? double(SizeX) / SizeY : 1.777;
				double SpacingY = 0., SpacingZ = 0., Distance = 0.;
				for (int32 Index = 0; Index < 16; ++Index)
				{
					FGridItemInstance Item;
					Item.ItemDefinitionId = TEXT("Weapon_StraightSword_01");
					Item.ItemLevel = 5;
					Item.RuntimeObjectId = FGuid::NewGuid();
					auto* Actor = World->SpawnActor<AGridItemActor>(Eye, FRotator::ZeroRotator, Params);
					if (!TestNotNull(TEXT("Benchmark world actor"), Actor) ||
						!TestTrue(TEXT("Benchmark canonical world initialization"), Actor->InitializeFromItemInstance(Item, Registry))) return true;
					Actor->SetActorEnableCollision(false);
					Actor->SetActorRotation(FRotator(0., 90., 0.).Quaternion() * Actor->MeshComponent->GetRelativeRotation().Quaternion().Inverse());
					const FVector Extent = Actor->MeshComponent->Bounds.BoxExtent;
					if (Index == 0)
					{
						SpacingY = FMath::Max(40., Extent.Y * 3.0);
						SpacingZ = FMath::Max(80., Extent.Z * 2.8);
						Distance = 1.25 * FMath::Max(4. * SpacingY, Aspect * SpacingZ) / FMath::Tan(FMath::DegreesToRadians(32.5));
					}
					const FVector Center = Eye + FVector(Distance, (Index % 8 - 3.5) * SpacingY, (Index / 8 - .5) * SpacingZ);
					Actor->SetActorLocation(Actor->GetActorLocation() + Center - Actor->MeshComponent->Bounds.Origin);
					Actor->VisualEffectsComponent->SetPresentationEnabled(false);
					Actors.Add(Actor);
				}
				PC->SetViewTarget(Camera.Get());
			}
			if (FPlatformTime::Seconds() >= Deadline) { AddError(TEXT("Prestige GPU benchmark timed out")); return true; }
			const bool bAura = Pass == 1 || Pass == 2; // ABBA mitigates drift.
			if (Frame == 0)
			{
				Samples.Reset();
				for (auto Actor : Actors)
					if (Actor.IsValid()) Actor->VisualEffectsComponent->SetPresentationEnabled(bAura);
			}
			++Frame;
			if (Frame <= 120) return false; // settling, including delayed GPU timestamps
			const uint32 Cycles = RHIGetGPUFrameCycles(0);
			if (Cycles > 0) Samples.Add(FPlatformTime::ToMilliseconds(Cycles));
			if (Frame < 240) return false;
			TestTrue(TEXT("Benchmark camera is the current view"), PC->GetViewTarget() == Camera.Get());
			int32 Rendered = 0;
			int32 Active = 0;
			for (auto Actor : Actors)
			{
				if (!Actor.IsValid()) continue;
				FVector2D Screen;
				int32 Width = 0, Height = 0;
				PC->GetViewportSize(Width, Height);
				if (PC->ProjectWorldLocationToScreen(Actor->MeshComponent->Bounds.Origin, Screen) &&
					Screen.X >= 0 && Screen.X < Width && Screen.Y >= 0 && Screen.Y < Height &&
					Actor->MeshComponent->WasRecentlyRendered()) ++Rendered;
				if (auto* Niagara = Actor->VisualEffectsComponent->GetEffectComponent(0))
					if (Niagara->IsVisible() && Niagara->IsActive() && Niagara->WasRecentlyRendered()) ++Active;
			}
			TestEqual(TEXT("All 16 benchmark world meshes rendered on-screen"), Rendered, 16);
			TestEqual(TEXT("Benchmark aura state and visibility"), Active, bAura ? 16 : 0);
			if (TestTrue(TEXT("GPU timings available"), Samples.Num() >= 90))
			{
				Samples.Sort();
				AddInfo(FString::Printf(TEXT("AURA013 GPU pass %d aura=%d meshes=%d samples=%d median=%.4f ms p95=%.4f ms"),
					Pass, bAura, Rendered, Samples.Num(), Samples[Samples.Num() / 2],
					Samples[FMath::CeilToInt(.95 * Samples.Num()) - 1]));
			}
			if (Pass == 0 || Pass == 1)
				CapturePrestigePIE(*this, World->GetGameViewport()->Viewport, bAura ? TEXT("Benchmark_16_On.png") : TEXT("Benchmark_16_Off.png"));
			Frame = 0;
			return ++Pass == 4;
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridInspectionPrestigeGPU, "Game.UI.Items.Inspection.PrestigeGPU",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter | EAutomationTestFlags::NonNullRHI)

bool FGridInspectionPrestigeGPU::RunTest(const FString&)
{
	const auto State = MakeShared<FWorkshopEvidence>();
	if (!TestTrue(TEXT("Registry"), State->Registry.bReady)) return false;
	FSlateApplication::Get().AddWindow(State->Window);
	FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShared<FFunctionLatentCommand>(
		[this, State]()
		{
			if (FPlatformTime::Seconds() - State->Start > 90.)
			{
				AddError(TEXT("Prestige GPU evidence timed out"));
				return true;
			}
			const int32 Levels[] = { 5, 5, 1 };
			if (State->Index >= UE_ARRAY_COUNT(Levels)) return true;
			if (State->Frame == 0)
			{
				if (!TestTrue(TEXT("Resolve exact ARM014"), FGridItemInspectionReadModel::ResolveExact(State->Registry.Registry.Get(),
					TEXT("Weapon_StraightSword_01"), Levels[State->Index], State->View))) return true;
				// Only the A/B reference is a trial; N5 and N1 use the persisted production profile.
				if (State->Index == 0) State->View = FGridWorkshopPrestigeTrial::Project(State->View, 0.f, false);
				if (!TestTrue(TEXT("Workshop displays trial"), State->Workshop->Display(State->View, true) == EGridItemPreviewResult::Ready)) return true;
				State->Workshop->SetLighting(EGridWorkshopLighting::Studio);
				State->Workshop->Frame(FRotator(-10.0, 75.0, 0.0));
				State->Workshop->OrbitZoom(6.0);
				State->CaseStarted = FPlatformTime::Seconds();
				State->Captures = 0;
			}
			++State->Frame;
			// In unattended automation a floating tool window can be excluded from
			// the editor's normal visible-viewport tick. Drive the exact same client
			// explicitly; its world and Niagara still use the production path.
			if (const auto Client = State->Workshop->GetViewportClient())
			{
				// The engine deliberately suppresses realtime in background windows.
				// Request the test frames without changing the user's editor preference.
				Client->RequestRealTimeFrames(2);
				Client->Tick(1.f / 60.f);
			}
			if (State->Frame < 90 || FPlatformTime::Seconds() - State->CaseStarted < 2.0 + .6 * State->Captures) return false;
			UStaticMeshComponent* Mesh = State->Workshop->GetMesh();
			UNiagaraComponent* Effect = nullptr;
			if (Mesh)
				for (USceneComponent* Child : Mesh->GetAttachChildren())
					if (auto* Niagara = Cast<UNiagaraComponent>(Child)) Effect = Niagara;
			if (State->Index == 1)
			{
				if (TestNotNull(TEXT("Prestige attached directly to preview mesh"), Effect))
				{
					TestEqual(TEXT("Actual workshop user strength"), Effect->GetOverrideParameters().GetParameterValue<float>(
						FNiagaraVariable(FNiagaraTypeDefinition::GetFloatDef(), FGridItemNiagaraEffectConfig::PrestigeParameter())), 1.f);
					TestTrue(TEXT("Niagara actively simulates in actual workshop"), Effect->IsActive());
					const auto Controller = Effect->GetSystemInstanceController();
					TestTrue(TEXT("Niagara controller running"), Controller.IsValid() && Controller->IsValid() &&
						Controller->GetActualExecutionState() == ENiagaraExecutionState::Active);
					if (Controller.IsValid() && Controller->IsValid())
					{
						const FNiagaraSystemInstance* Instance = Controller->GetSoloSystemInstance();
						if (TestNotNull(TEXT("Solo editor preview simulation"), Instance))
						{
							uint32 Spawned = 0;
							for (const auto& Emitter : Instance->GetEmitters()) Spawned += Emitter->GetTotalSpawnedParticles();
							AddInfo(FString::Printf(TEXT("Prestige preview: age %.2f, total spawned %u, world time %.2f, component tick %d"),
								Instance->GetAge(), Spawned, Effect->GetWorld()->GetTimeSeconds(), Effect->IsComponentTickEnabled()));
							TestTrue(TEXT("Emitter actually spawns particles in editor preview"), Spawned > 0);
						}
					}
				}
			}
			else TestNull(TEXT("Zero and N1 have no direct aura component"), Effect);
			const auto Viewport = State->Workshop->GetSceneViewport();
			TArray<FColor> Pixels;
			if (Viewport.IsValid()) Viewport->Draw(false);
			if (TestTrue(TEXT("Rendered workshop pixels"), Viewport.IsValid() && Viewport->ReadPixels(Pixels) && !Pixels.IsEmpty()))
			{
				const FIntPoint Size = Viewport->GetSizeXY();
				for (FColor& Pixel : Pixels) Pixel.A = 255;
				TArray64<uint8> PNG;
				FImageUtils::PNGCompressImageArray(Size.X, Size.Y, Pixels, PNG);
				const FString Dir = FPaths::ProjectSavedDir() / TEXT("DevTemp/AURA013");
				IFileManager::Get().MakeDirectory(*Dir, true);
				TestTrue(TEXT("Native screenshot written"), FFileHelper::SaveArrayToFile(PNG, *(Dir / FString::Printf(TEXT("Workshop_%d_%d.png"), State->Index, State->Captures))));
			}
			++State->Captures;
			if (State->Index == 1 && State->Captures < 3) return false;
			State->Frame = 0;
			++State->Index;
			return false;
		}));
	return true;
}

#endif
