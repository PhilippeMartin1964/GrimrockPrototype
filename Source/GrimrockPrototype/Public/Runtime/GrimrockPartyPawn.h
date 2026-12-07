#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "Core/GridTypes.h"
#include "Core/GridObjectBehavior.h"
#include "Runtime/GridInventoryTypes.h"
#include "Runtime/GridPartyProgressionReminderState.h"
#include "GrimrockPartyPawn.generated.h"

class UCameraComponent;
class USpringArmComponent;
class USoundBase;
class UInputMappingContext;
class UInputAction;
struct FInputActionValue;
class AGridLevelRuntimeActor;
class AGridItemActor;
class AGridReceptacleActor;
class AGridThrownItemActor;
class UGridPartyInventoryComponent;
class UGridPersistentHudWidget;
class UGridInventoryWidget;
class UGridItemExaminationWidget;
class UGridCharacterSheetWidget;
class UGridInventoryBagWidget;
class UGridMapWidget;
class UGridSkillsWidget;
class UGridCombatHudWidget;
class UGridTurnManagerComponent;
class UGrimrockMenuWidget;
enum class EInventoryTopTab : uint8;
class URPGCharacterCreationWidget;
class URPGStoryCompanionAsset;
class URPGStoryCompanionRecruitmentWidget;

UENUM(BlueprintType)
enum class EGrimrockPartyStartupMode : uint8
{
	NewGame,
	Continue
};

UCLASS()
class GRIMROCKPROTOTYPE_API AGrimrockPartyPawn : public APawn
{
	GENERATED_BODY()

public:
	AGrimrockPartyPawn();

	virtual void PostInitializeComponents() override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USpringArmComponent* SpringArm;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UCameraComponent* Camera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> HeldItemRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory")
	TObjectPtr<UGridPartyInventoryComponent> PartyInventoryComponent;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grid")
	TObjectPtr<AGridLevelRuntimeActor> LevelRuntimeActor;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grid")
	int32 CurrentCellX = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grid")
	int32 CurrentCellY = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grid")
	EGridEdge Facing = EGridEdge::North;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement")
	float MoveDuration = 0.36f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement")
	float TurnDuration = 0.12f;

	/** Visual-only nudge played when a requested grid translation is spatially blocked. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Blocked Feedback")
	bool bEnableBlockedMoveFeedback = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Blocked Feedback", meta = (ClampMin = "0.0"))
	float BlockedMoveDistance = 15.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Blocked Feedback", meta = (ClampMin = "0.01"))
	float BlockedMoveForwardDuration = 0.08f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Blocked Feedback", meta = (ClampMin = "0.01"))
	float BlockedMoveReturnDuration = 0.10f;

	/** Party-owned movement sounds. They are 2D presentation only and never affect movement authority. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Audio")
	bool bMovementAudioEnabled = true;

	/** Disable in automation tests to keep audio requests testable without an audio device. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Audio")
	bool bNativeMovementAudioPlaybackEnabled = true;

	/** One variant is selected for each accepted grid translation. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Audio")
	TArray<TObjectPtr<USoundBase>> FootstepSounds;

	/** One variant is selected when blocked movement reaches its maximum visual impact. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Audio")
	TArray<TObjectPtr<USoundBase>> BlockedMoveSounds;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Audio", meta = (ClampMin = "0.0"))
	float FootstepVolume = 0.75f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Audio", meta = (ClampMin = "0.0"))
	float BlockedMoveVolume = 0.85f;

	/** Symmetric deterministic pitch variation around 1.0. 0.04 means 0.96..1.04. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Audio", meta = (ClampMin = "0.0", ClampMax = "0.25"))
	float MovementAudioPitchVariation = 0.04f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement")
	float EyeHeight = 110.f;

	/** PIT01 controlled fall presentation. Gameplay remains grid-authoritative. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Pit Fall", meta = (ClampMin = "0.05"))
	float PitFallDuration = 0.65f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Pit Fall", meta = (ClampMin = "0.0"))
	float PitFallDistance = 220.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Pit Fall")
	TArray<TObjectPtr<USoundBase>> PitFallScreamSounds;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Pit Fall", meta = (ClampMin = "0.0"))
	float PitFallScreamVolume = 1.0f;

	/** Played only after a successful inter-level Pit landing. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Pit Fall|Landing")
	TArray<TObjectPtr<USoundBase>> PitFallLandingSounds;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Pit Fall|Landing", meta = (ClampMin = "0.0"))
	float PitFallLandingVolume = 1.0f;

	/** Visual-only vertical camera compression/rebound at the landing endpoint. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Pit Fall|Landing")
	bool bEnablePitFallLandingCameraImpact = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Pit Fall|Landing", meta = (ClampMin = "0.0"))
	float PitFallLandingCameraImpactDistance = 14.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Pit Fall|Landing", meta = (ClampMin = "0.01"))
	float PitFallLandingCameraImpactDuration = 0.07f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Pit Fall|Landing", meta = (ClampMin = "0.01"))
	float PitFallLandingCameraRecoveryDuration = 0.16f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera|View")
	FVector CameraLocalOffset = FVector(-40.f, 0.f, 0.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera|View")

	FRotator CameraLocalRotationOffset = FRotator(-4.f, 0.f, 0.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> MoveForwardAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> MoveBackwardAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> TurnLeftAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> TurnRightAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> StrafeLeftAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> StrafeRightAction;

	/** Temporary shell for non-inventory pages still awaiting independent migration. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI|Pages")
	TSubclassOf<UGrimrockMenuWidget> MenuWidgetClass;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "UI|Pages")
	TObjectPtr<UGrimrockMenuWidget> MenuWidgetInstance;

	/** Standalone Skills/Talents window opened directly by K. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RPG|Skills|UI")
	TSubclassOf<UGridSkillsWidget> SkillsWidgetClass;

	UPROPERTY(Transient, VisibleAnywhere, BlueprintReadOnly, Category = "RPG|Skills|UI")
	TObjectPtr<UGridSkillsWidget> SkillsWidgetInstance;

	/** Standalone map window opened directly by M. Presentation only; map authority remains in runtime/read-model state. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Map|UI")
	TSubclassOf<UGridMapWidget> MapWidgetClass;

	UPROPERTY(Transient, VisibleAnywhere, BlueprintReadOnly, Category = "Map|UI")
	TObjectPtr<UGridMapWidget> MapWidgetInstance;

	/** Independent left-side character/equipment window. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory|UI")
	TSubclassOf<UGridCharacterSheetWidget> CharacterSheetWidgetClass;

	/** Independent right-side inventory bag window. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory|UI")
	TSubclassOf<UGridInventoryBagWidget> InventoryBagWidgetClass;

	/** Shared Designer class for both inventory surfaces; optional until authored. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory|UI")
	TSubclassOf<UGridItemExaminationWidget> ItemExaminationWidgetClass;

	UPROPERTY(Transient, VisibleAnywhere, BlueprintReadOnly, Category = "Inventory|UI")
	TObjectPtr<UGridCharacterSheetWidget> CharacterSheetWidgetInstance;

	UPROPERTY(Transient, VisibleAnywhere, BlueprintReadOnly, Category = "Inventory|UI")
	TObjectPtr<UGridInventoryBagWidget> InventoryBagWidgetInstance;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory|UI")
	bool bInventoryWorkspaceVisible = false;

	/** True while an inventory workspace or another major gameplay page owns UI input. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "UI")
	bool bInventoryWidgetVisible = false;

	/** Canonical MON12.7 combat HUD. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|UI")
	TSubclassOf<UGridCombatHudWidget> CombatHudWidgetClass;

	UPROPERTY(Transient, VisibleAnywhere, BlueprintReadOnly, Category = "Combat|UI")
	TObjectPtr<UGridCombatHudWidget> CombatHudWidgetInstance;

	/** UI-GLOBALHUD01 permanent global navigation + general action bar. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI|Persistent HUD")
	TSubclassOf<UGridPersistentHudWidget> PersistentHudWidgetClass;

	UPROPERTY(Transient, VisibleAnywhere, BlueprintReadOnly, Category = "UI|Persistent HUD")
	TObjectPtr<UGridPersistentHudWidget> PersistentHudWidgetInstance;

	/** Background gameplay HUD layer. Major character/inventory pages intentionally render above it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI|Persistent HUD", meta = (ClampMin = "0"))
	int32 PersistentHudZOrder = 25;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|UI", meta = (ClampMin = "0"))
	int32 CombatActionPanelZOrder = 50;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RPG|Character Creation")
	TSubclassOf<URPGCharacterCreationWidget> CharacterCreationWidgetClass;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RPG|Character Creation")
	TObjectPtr<URPGCharacterCreationWidget> CharacterCreationWidgetInstance;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RPG|Character Creation")
	bool bCharacterCreationModalActive = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RPG|Recruitment")
	TSubclassOf<URPGStoryCompanionRecruitmentWidget> StoryCompanionRecruitmentWidgetClass;

	UPROPERTY(Transient, VisibleAnywhere, BlueprintReadOnly, Category = "RPG|Recruitment")
	TObjectPtr<URPGStoryCompanionRecruitmentWidget> StoryCompanionRecruitmentWidgetInstance;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RPG|Recruitment", meta = (ClampMin = "0"))
	int32 StoryCompanionRecruitmentZOrder = 500;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RPG|Save")
	EGrimrockPartyStartupMode PartyStartupMode = EGrimrockPartyStartupMode::Continue;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RPG|Save")
	FString PartySaveSlotName = TEXT("GrimrockParty");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RPG|Save", meta = (ClampMin = "0"))
	int32 PartySaveUserIndex = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RPG|Save")
	bool bAutoSaveOnInventoryClose = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input Buffer")
	bool bEnableInputBuffer = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input Buffer", meta = (ClampMin = "0.0"))
	float InputBufferMaxAge = 0.25f;
	// Head Bob
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera|Head Bob")
	bool bEnableHeadBob = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera|Head Bob", meta = (ClampMin = "0.0"))
	float HeadBobVerticalAmplitude = 6.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera|Head Bob", meta = (ClampMin = "0.0"))
	float HeadBobHorizontalAmplitude = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera|Head Bob", meta = (ClampMin = "0.0"))
	float HeadBobReturnSpeed = 10.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera|Head Bob")
	bool bHeadBobStrafeSway = true;
	// Free look
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera|Free Look")
	float FreeLookYawLimit = 80.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera|Free Look")
	float FreeLookPitchUpLimit = 80.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera|Free Look")
	float FreeLookPitchDownLimit = 80.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera|Free Look")
	float FreeLookSensitivityYaw = 0.50f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera|Free Look")
	float FreeLookSensitivityPitch = 0.50f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera|Free Look")
	bool bEnableFreeLookRecentering = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera|Free Look", meta = (EditCondition = "bEnableFreeLookRecentering", ClampMin = "0.0"))
	float FreeLookRecenteringSpeed = 6.f;

	UPROPERTY(BlueprintReadOnly, Category = "Camera|Free Look")
	bool bIsFreeLooking = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Held Item")
	FVector HeldItemRelativeLocation = FVector(45.f, 22.f, -24.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Held Item")
	FRotator HeldItemRelativeRotation = FRotator::ZeroRotator;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Held Item")
	FVector HeldItemRelativeScale = FVector::OneVector;

	// Visual-only actor attached to the party view. Real item ownership stays in inventory, equipment, cursor, receptacle, or world state.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Held Item")
	TObjectPtr<AGridItemActor> HeldItemActor;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Held Item")
	FName HeldItemDefinitionId = NAME_None;

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool HasInventoryItem(FName ItemDefinitionId) const;

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool CanAddItemInstanceToSelectedCharacterInventory(const FGridItemInstance& ItemInstance) const;

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool AddItemInstanceToSelectedCharacterInventory(const FGridItemInstance& ItemInstance);

	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Inventory|Debug")
	void LogPartyInventoryDiagnostics() const;

	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Inventory|Debug")
	void LogItemDefinitionDiagnostics() const;

	UFUNCTION(BlueprintCallable, Category = "Inventory|UI")
	void ToggleInventoryWidget();

	UFUNCTION(BlueprintCallable, Category = "UI|Navigation")
	void ToggleSkillsWidget();

	UFUNCTION(BlueprintCallable, Category = "RPG|Skills|UI")
	void ShowSkillsWidget();

	UFUNCTION(BlueprintCallable, Category = "RPG|Skills|UI")
	void HideSkillsWidget();

	UFUNCTION(BlueprintPure, Category = "RPG|Skills|UI")
	bool IsSkillsWidgetVisible() const;

	UFUNCTION(BlueprintCallable, Category = "UI|Navigation")
	void ToggleCraftingWidget();

	UFUNCTION(BlueprintCallable, Category = "UI|Navigation")
	void ToggleMapWidget();

	UFUNCTION(BlueprintCallable, Category = "Map|UI")
	void ShowMapWidget();

	/** Canonical standalone Map close path used by M, ESC and the title-bar close button. */
	UFUNCTION(BlueprintCallable, Category = "Map|UI")
	void HideMapWidget();

	UFUNCTION(BlueprintPure, Category = "Map|UI")
	bool IsMapWidgetVisible() const;

	UFUNCTION(BlueprintCallable, Category = "UI|Navigation")
	void ToggleJournalWidget();

	UFUNCTION(BlueprintCallable, Category = "UI|Navigation")
	void ToggleHelpWidget();

	/** Global ESC fallback after targeting/modal priorities have been resolved by the PlayerController. */
	UFUNCTION(BlueprintCallable, Category = "UI|Navigation")
	void HandleGlobalEscape();

	/** Presentation hook for the future in-game main/pause menu. Never routes to the title-screen map directly. */
	UFUNCTION(BlueprintImplementableEvent, Category = "UI|Navigation")
	void OnInGameMainMenuRequested();

	UFUNCTION(BlueprintCallable, Category = "Inventory|UI")
	void ShowInventoryWidget();

	/** Opens/restores the two canonical independent inventory viewport windows. */
	UFUNCTION(BlueprintCallable, Category = "Inventory|UI")
	void ShowInventoryWorkspace();

	UFUNCTION(BlueprintPure, Category = "Inventory|UI")
	bool IsInventoryWorkspaceVisible() const;

	UFUNCTION(BlueprintPure, Category = "Inventory|UI")
	bool IsSplitInventoryWorkspaceConfigured() const;

	UFUNCTION(BlueprintCallable, Category = "Inventory|UI")
	void HideInventoryWidget();

	/** Returns the active canonical inventory view used by world/context interactions. */
	UFUNCTION(BlueprintCallable, Category = "Inventory|UI")
	UGridInventoryWidget* GetInventoryWidget() const;

	UFUNCTION(BlueprintCallable, Category = "Combat|UI")
	bool ShowCombatActionPanelWidget();

	UFUNCTION(BlueprintCallable, Category = "Combat|UI")
	void HideCombatActionPanelWidget();

	UFUNCTION(BlueprintCallable, Category = "Combat|UI")
	void RefreshCombatActionPanelWidget();

	UFUNCTION(BlueprintCallable, Category = "UI|Persistent HUD")
	bool ShowPersistentHudWidget();

	UFUNCTION(BlueprintCallable, Category = "UI|Persistent HUD")
	void HidePersistentHudWidget();

	UFUNCTION(BlueprintCallable, Category = "UI|Persistent HUD")
	void RefreshPersistentHudWidget();

	/** UI-COMBAT01: authoritative combat-start transition invoked by the TurnManager after bCombatActive becomes true. */
	void HandleCombatStarted();

	/** Executes a configured hotbar slot unless a modal UI owns input. */
	UFUNCTION(BlueprintCallable, Category = "Combat|UI")
	bool TryExecuteCombatHotbarSlot(int32 SlotIndex);

	UFUNCTION(BlueprintPure, Category = "Combat|UI")
	bool IsCombatHotbarExecutionBlocked() const;

	UFUNCTION(BlueprintCallable, Category = "RPG|Character Creation")
	void ShowInitialCharacterCreationWidget();

	UFUNCTION(BlueprintCallable, Category = "RPG|Character Creation")
	void HandleInitialCharacterCreated();

	UFUNCTION(BlueprintPure, Category = "RPG|Character Creation")
	bool IsCharacterCreationModalActive() const;

	/** Opens the existing character creation wizard in MON20.5 CustomRecruit context. */
	UFUNCTION(BlueprintCallable, Category = "RPG|Recruitment")
	bool ShowCustomRecruitCharacterCreationWidget();
	/** Closes only an active CustomRecruit wizard and restores gameplay input. */
	UFUNCTION(BlueprintCallable, Category = "RPG|Recruitment")
	void CloseCustomRecruitCharacterCreationWidget();

	UFUNCTION(BlueprintPure, Category = "RPG|Recruitment")
	bool IsCustomRecruitCharacterCreationModalActive() const;

	UFUNCTION(BlueprintPure, Category = "RPG|Recruitment")
	URPGCharacterCreationWidget* GetCustomRecruitCharacterCreationWidget() const;

	UFUNCTION(BlueprintCallable, Category = "RPG|Recruitment")
	bool ShowStoryCompanionRecruitmentWidget(URPGStoryCompanionAsset* CompanionDefinition);

	UFUNCTION(BlueprintCallable, Category = "RPG|Recruitment")
	void CloseStoryCompanionRecruitmentWidget();

	UFUNCTION(BlueprintPure, Category = "RPG|Recruitment")
	bool IsStoryCompanionRecruitmentModalActive() const;

	UFUNCTION(BlueprintPure, Category = "RPG|Recruitment")
	URPGStoryCompanionRecruitmentWidget* GetStoryCompanionRecruitmentWidget() const;

	UFUNCTION(BlueprintPure, Category = "RPG|Save")
	bool HasCurrentSave() const;

	UFUNCTION(BlueprintCallable, Category = "RPG|Save")
	bool SaveCurrentGame(UPARAM(ref) FText& OutError);

	UFUNCTION(BlueprintCallable, Category = "RPG|Save")
	bool LoadCurrentGame(UPARAM(ref) FText& OutError);

	UFUNCTION(BlueprintCallable, Category = "RPG|Save")
	bool StartNewGame(UPARAM(ref) FText& OutError);

	UFUNCTION(BlueprintCallable, Category = "Inventory|Equipment")
	bool EquipSelectedCharacterItemFromInventorySlot(int32 InventorySlotIndex, EGridEquipmentSlot TargetSlot);

	UFUNCTION(BlueprintCallable, Category = "Inventory|Equipment")
	bool UnequipSelectedCharacterItemToInventory(EGridEquipmentSlot SourceSlot);

	UFUNCTION(BlueprintCallable, Category = "Inventory|Equipment")
	bool TryTakeSelectedCharacterEquipmentSlotToCursor(EGridEquipmentSlot SourceSlot);

	UFUNCTION(BlueprintCallable, Category = "Inventory|Equipment")
	bool TryTakeSelectedCharacterMainHandToCursor();

	UFUNCTION(BlueprintCallable, Category = "Inventory|Equipment")
	bool TryTakeSelectedCharacterOffHandToCursor();

	UFUNCTION(BlueprintCallable, Category = "Inventory|Equipment")
	bool TryEquipCursorItemToSelectedCharacterSlot(EGridEquipmentSlot TargetSlot);

	UFUNCTION(BlueprintCallable, Category = "Inventory|Equipment")
	bool TryEquipCursorItemToSelectedCharacterMainHand();

	UFUNCTION(BlueprintCallable, Category = "Inventory|Equipment")
	bool TryEquipCursorItemToSelectedCharacterOffHand();

	UFUNCTION(BlueprintCallable, Category = "Inventory|Cursor")
	bool HasCursorItem() const;

	UFUNCTION(BlueprintCallable, Category = "Inventory|Cursor")
	bool GetCursorItem(FGridItemInstance& OutItem) const;

	UFUNCTION(BlueprintCallable, Category = "Inventory|Debug")
	bool DebugTakeInventorySlotToCursor(int32 CharacterIndex, int32 InventorySlotIndex);

	UFUNCTION(BlueprintCallable, Category = "Inventory|Debug")
	bool DebugPlaceCursorItemInSelectedInventory();

	UFUNCTION(BlueprintCallable, Category = "Inventory|Receptacle")
	bool TryPlaceCursorItemInReceptacle(AGridReceptacleActor* ReceptacleActor);

	UFUNCTION(BlueprintCallable, Category = "Inventory|World")
	bool TryDropCursorItemAtCell(int32 CellX, int32 CellY, EGridEdge Edge, const FVector& LocalOffset);

	UFUNCTION(BlueprintCallable, Category = "Inventory|Throw")
	bool TryThrowOneCursorItem(const FVector& LaunchDirection);

	/**
	 * Enters the shared utility-throw aiming mode. The item stays equipped until
	 * the player confirms a valid world target with the mouse.
	 */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Throw")
	bool BeginSelectedCharacterMainHandThrowAiming();


	UFUNCTION(BlueprintCallable, Category = "Inventory|Throw")
	bool BeginSelectedCharacterInventoryItemThrowAiming(FName ItemDefinitionId);

	/**
	 * Canonical exploration/puzzle throw: launches one unit held in the selected
	 * character's MainHand. HandUsage, Weight and effective Strength decide eligibility.
	 */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Throw")
	bool TryThrowSelectedCharacterMainHandItem(const FVector& LaunchDirection);


	UFUNCTION(BlueprintCallable, Category = "Inventory|Throw")
	bool TryThrowSelectedCharacterInventoryItem(FName ItemDefinitionId, const FVector& LaunchDirection);

	/** Places one inventory unit selected through the hotbar, restoring its source slot if placement fails. */
	bool TryDropSelectedCharacterInventoryItemAtCell(FName ItemDefinitionId, int32 CellX, int32 CellY, const FVector& LocalOffset);

	/**
     * Transfers one unit from an equipped hand to a recoverable world
     * projectile. Combat damage remains entirely outside this function.
     */
	AGridThrownItemActor* TryLaunchEquippedItemForAttack(
		int32 CharacterIndex, EGridEquipmentSlot SourceSlot, FName ExpectedItemDefinitionId, const FVector& TargetWorldLocation, const FIntPoint& SourceCell);

	/**
     * Spawns the recoverable projectile for a throwable used directly from
     * inventory. This function never consumes the source; the TurnManager
     * commits the corresponding inventory transaction.
     */
	AGridThrownItemActor* TryLaunchInventoryItemForAttack(
		int32 CharacterIndex, FName ExpectedItemDefinitionId, const FVector& TargetWorldLocation, const FIntPoint& SourceCell);

	UFUNCTION(BlueprintCallable, Category = "Inventory|Receptacle|Debug")
	bool DebugPlaceCursorItemInFrontReceptacle();

	UFUNCTION(BlueprintCallable, Category = "Held Item")
	bool EquipHeldItem(FName ItemDefinitionId);

	/** X.42: the actual equipped physical N-level is required for any
	 * canonical ARM held visual. Never invent N1 from a mere ItemId. */
	bool EquipHeldItemFromInstance(const FGridItemInstance& Item);

	AGridItemActor* SpawnHeldItemAttackVisual(const FGridItemInstance& Item, FName TrailSocket);

	UFUNCTION(BlueprintCallable, Category = "Held Item")
	void ClearHeldItem();

	UFUNCTION(BlueprintCallable, Category = "Held Item")
	FName GetHeldItemDefinitionId() const;

	UFUNCTION(BlueprintCallable, Category = "Held Item")
	bool IsHoldingItem(FName ItemDefinitionId) const;

	UFUNCTION(BlueprintCallable, Category = "Held Item")
	void SyncHeldVisualFromSelectedCharacterEquipment();

private:
	AGridItemActor* SpawnHeldItemVisual(const FGridItemInstance& Item, bool bReplaceHeldItem, FName RequiredSocket);

public:
	UFUNCTION(BlueprintCallable, Category = "Grid")
	void SnapToCurrentCell();

	/** C5 starts an already-authorized adjacent combat translation without charging movement costs again. */
	bool BeginAuthorizedGridTranslation(EGridEdge MoveDirection, const FIntPoint& TargetCell);

	/** C5 applies an already-authorized direct same-level relocation without emitting ordinary cell-transition gameplay events. */
	bool ApplyAuthorizedGridRelocation(const FIntPoint& TargetCell);

	void ClearBufferedCommand();

	UFUNCTION(BlueprintCallable, Category = "Grid")
	void SetGridStart(AGridLevelRuntimeActor* InLevelRuntimeActor, int32 StartX, int32 StartY, EGridEdge StartFacing);


	UFUNCTION(BlueprintCallable, Category = "Movement|Pit Fall")
	bool BeginPitFall(const FGridRelocationBehaviorParams& Relocation);

	UFUNCTION(BlueprintPure, Category = "Movement|Pit Fall")
	bool IsPitFalling() const
	{
		return bIsPitFalling;
	}

protected:
	void HandleMoveForward(const FInputActionValue& Value);
	void HandleMoveBackward(const FInputActionValue& Value);
	void HandleTurnLeft(const FInputActionValue& Value);
	void HandleTurnRight(const FInputActionValue& Value);
	void HandleStrafeLeft(const FInputActionValue& Value);
	void HandleStrafeRight(const FInputActionValue& Value);
	void HandleCombatHotbarSlotOne();
	void HandleCombatHotbarSlotTwo();
	void HandleCombatHotbarSlotThree();
	void HandleCombatHotbarSlotFour();
	void HandleCombatHotbarSlotFive();
	void HandleCombatHotbarSlotSix();
	void HandleCombatHotbarSlotSeven();
	void HandleCombatHotbarSlotEight();
	void HandleCombatHotbarSlotNine();
	void HandleCombatHotbarSlotZero();
	void HandleCombatHotbarSlotApostrophe();
	void HandleCombatHotbarSlotCaret();
	bool TryStartMove(EGridEdge MoveDirection);
	bool TryStartTurn(bool bTurnRight);

	void UpdateMove(float DeltaSeconds);
	void UpdateTurn(float DeltaSeconds);
	void UpdatePitFall(float DeltaSeconds);
	void StartPitFallLandingCameraImpact();
	void UpdatePitFallLandingCameraImpact(float DeltaSeconds);
	bool TryStartBlockedMoveFeedback(EGridEdge MoveDirection);
	void UpdateBlockedMoveFeedback(float DeltaSeconds);

	bool HasLevelRuntimeActor() const;
	bool CanMoveOnLevel(int32 FromX, int32 FromY, EGridEdge Direction) const;
	bool TryGetNeighborOnLevel(int32 X, int32 Y, EGridEdge Direction, int32& OutX, int32& OutY) const;
	FVector GetCellCenterOnLevel(int32 X, int32 Y, float ZOffset) const;
	bool TryToggleDoorOnLevel(int32 X, int32 Y, EGridEdge Edge);
	// Head Bob
	void UpdateHeadBob(float DeltaSeconds);
	void ApplyCameraOffsets();
	// Free look
	void BeginFreeLook();
	void EndFreeLook();
	void UpdateFreeLook(float DeltaSeconds);
	void ApplyFreeLookRotation();
	void ApplyCameraLocalViewOffset();

	bool TryInteractOnLevel(int32 X, int32 Y, EGridEdge Edge);
	bool BuildSingleItemInstanceFromCursor(FGridItemInstance& OutSingleItem) const;
	void ConsumeOneCursorItemAfterSuccessfulAction();

private:
	/** UI-PROGRESSIONFEED01: one-second sampled read-only projection, five-minute reminders. */
	void UpdateProgressionEventFeed(float DeltaSeconds);

	UFUNCTION()
	void HandlePartyInventoryChanged(int32 CharacterIndex);

	bool DoesEquippedItemEmitLight(const FGridItemInstance& Item) const;

	enum class EBufferedCommandType : uint8
	{
		None,
		Move,
		Turn
	};

	void BufferMoveCommand(EGridEdge MoveDirection);
	void BufferTurnCommand(bool bTurnRight);
	void ApplyCharacterCreationInputMode(bool bIsActive);
	void ToggleMenuPage(EInventoryTopTab TopTab);
	void ShowMenuPage(EInventoryTopTab TopTab);
	bool EnsureSplitInventoryWorkspaceWidgets(APlayerController* PlayerController);
	void CollapseInventoryWorkspaceForMenuPage();
	void CollapseMajorGameplayUi();
	bool IsMajorGameplayUiBlockedByCombat() const;
	void ApplyMajorUiInputMode(bool bOpen);
	void RefreshMajorUiVisibilityAfterSplitClose();

	UFUNCTION()
	void HandleMapWindowCloseClicked();

	UFUNCTION()
	void HandleSkillsWindowCloseClicked();

	UFUNCTION()
	void HandleCharacterSheetWindowCloseClicked();

	UFUNCTION()
	void HandleInventoryBagWindowCloseClicked();

	bool LoadCurrentGameData(FText& OutError, bool bApplyDungeonState);
	bool RehydrateLoadedItemDefinitions(FText& OutError);
	void CloseCharacterCreationWidget();
	void HandleCustomRecruitCommitted(URPGCharacterCreationWidget* SourceWidget, int32 CharacterIndex);
	void HandleCustomRecruitCancelled(URPGCharacterCreationWidget* SourceWidget);
	void FinishCustomRecruitCharacterCreationWidget(URPGCharacterCreationWidget* SourceWidget, bool bCommitted, int32 CharacterIndex);
	void HandleStoryCompanionRecruitmentClosed(URPGStoryCompanionRecruitmentWidget* ClosedWidget);
	bool TryConsumeBufferedCommand();
	bool IsBusy() const;
	bool PlayFootstepSound();
	bool PlayBlockedMoveSound();
	bool PlayPitFallScream();
	bool PlayPitFallLandingSound();
	bool PlayMovementSound(
		const TArray<TObjectPtr<USoundBase>>& Sounds, float VolumeMultiplier, int32& OccurrenceCounter, int32& PlaybackRequestCounter);
	float SelectMovementAudioPitch(int32 OccurrenceNumber) const;
	bool DismissReadableMessageIfVisible();
	UGridTurnManagerComponent* FindTurnManager() const;

private:
	FVector MoveStartLocation = FVector::ZeroVector;
	FVector MoveTargetLocation = FVector::ZeroVector;
	float MoveElapsed = 0.f;
	bool bIsMoving = false;

	FVector BlockedMoveOriginLocation = FVector::ZeroVector;
	FVector BlockedMoveDirectionWorld = FVector::ZeroVector;
	float BlockedMoveElapsed = 0.f;
	bool bIsBlockedMoveFeedbackActive = false;
	bool bBlockedMoveImpactSoundPlayed = false;

	int32 FootstepAudioOccurrence = 0;
	int32 BlockedMoveAudioOccurrence = 0;
	int32 FootstepAudioPlaybackRequestCount = 0;
	int32 BlockedMoveAudioPlaybackRequestCount = 0;
	int32 PitFallScreamAudioOccurrence = 0;
	int32 PitFallScreamPlaybackRequestCount = 0;
	int32 PitFallLandingAudioOccurrence = 0;
	int32 PitFallLandingPlaybackRequestCount = 0;

	bool bIsPitFalling = false;
	float PitFallElapsed = 0.f;
	FVector PitFallStartLocation = FVector::ZeroVector;
	FName PitFallTargetLevelId = NAME_None;
	int32 PitFallTargetCellX = INDEX_NONE;
	int32 PitFallTargetCellY = INDEX_NONE;
	EGridEdge PitFallTargetFacing = EGridEdge::None;

	bool bPitFallLandingCameraImpactActive = false;
	float PitFallLandingCameraImpactElapsed = 0.0f;
	FVector CurrentPitFallLandingCameraOffset = FVector::ZeroVector;

	float TurnStartYaw = 0.f;
	float TurnTargetYaw = 0.f;
	float TurnElapsed = 0.f;
	float TurnDeltaYaw = 0.f;
	bool bIsTurning = false;

	FGridPartyProgressionReminderState ProgressionReminderState;
	float ProgressionReminderPollSeconds = 0.0f;
	bool bProgressionReminderPollInitialized = false;

	EBufferedCommandType BufferedCommandType = EBufferedCommandType::None;
	EGridEdge BufferedMoveDirection = EGridEdge::None;
	bool bBufferedTurnRight = false;
	float BufferedCommandAge = 0.f;

	// Head Bob
	FVector SpringArmBaseRelativeLocation = FVector::ZeroVector;

	float HeadBobAlpha = 0.f;
	FVector CurrentHeadBobOffset = FVector::ZeroVector;
	FVector TargetHeadBobOffset = FVector::ZeroVector;
	EGridEdge ActiveMoveDirection = EGridEdge::None;
	//Free look
	float FreeLookYaw = 0.f;
	float FreeLookPitch = 0.f;

	int32 MoveStartCellX = 0;
	int32 MoveStartCellY = 0;

	friend class FGridMonsterMON12PartyMobilityLifecycleTest;
	friend class FGridMapInput01MovementLockTest;
	friend class FGridPartyBlockedMovementFeedbackTest;
	friend class FGridPartyMovementAudioFeedbackTest;
	friend class FGridPartyWeightMovementLockTest;
	friend class FGridPIT01FallLifecycleTest;
	friend class FGridIssue181LocalFallLifecycleTest;
	friend class FGridClean064X41CanonicalEquippedLight;
	friend class FGridRELOC01RuntimeTest;
};
