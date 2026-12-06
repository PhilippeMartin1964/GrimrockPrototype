#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "Runtime/GridInventoryTypes.h"
#include "Runtime/GrimrockPartyPawn.h"
#include "GrimrockGameInstance.generated.h"

class UWorld;

USTRUCT(BlueprintType)
struct GRIMROCKPROTOTYPE_API FGrimrockSaveSlotInfo
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Main Menu|Save")
	FString SlotName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Main Menu|Save", meta = (ClampMin = "0"))
	int32 UserIndex = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Main Menu|Save")
	bool bExists = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Main Menu|Save")
	bool bIsLoadable = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Main Menu|Save")
	bool bIsDefaultSlot = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Main Menu|Save")
	FText DisplayName;
};

/**
 * Persistent runtime state shared across map transitions.
 *
 * The main menu uses this object to store the requested startup mode and save
 * slot before opening the runtime level. The runtime pawn then consumes that
 * request when the gameplay map starts.
 */
UCLASS(BlueprintType, Blueprintable)
class GRIMROCKPROTOTYPE_API UGrimrockGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	UGrimrockGameInstance();

	UFUNCTION(BlueprintCallable, Category = "Main Menu|Startup")
	void SetPendingStartupMode(EGrimrockPartyStartupMode NewMode);

	UFUNCTION(BlueprintPure, Category = "Main Menu|Startup")
	EGrimrockPartyStartupMode GetPendingStartupMode() const;

	UFUNCTION(BlueprintCallable, Category = "Main Menu|Startup")
	EGrimrockPartyStartupMode ConsumePendingStartupMode();

	UFUNCTION(BlueprintCallable, Category = "Main Menu|Startup")
	void ClearPendingStartupMode();

	UFUNCTION(BlueprintCallable, Category = "Main Menu|Startup", meta = (WorldContext = "WorldContextObject"))
	void RequestReturnToMainMenu(const UObject* WorldContextObject);

	UFUNCTION(BlueprintPure, Category = "Main Menu|Startup")
	FName GetMainMenuLevelName() const;

	UFUNCTION(BlueprintPure, Category = "Main Menu|Startup")
	FName GetDungeonLevelName() const;

	UFUNCTION(BlueprintCallable, Category = "Main Menu|Startup", meta = (WorldContext = "WorldContextObject"))
	bool OpenDungeonLevel(const UObject* WorldContextObject);

	UFUNCTION(BlueprintCallable, Category = "Main Menu|Startup")
	bool SetPendingNewPartyState(const FGridPartyInventoryState& NewPartyState);

	UFUNCTION(BlueprintPure, Category = "Main Menu|Startup")
	bool HasPendingNewPartyState() const;

	UFUNCTION(BlueprintCallable, Category = "Main Menu|Startup")
	bool ConsumePendingNewPartyState(FGridPartyInventoryState& OutPartyState);

	UFUNCTION(BlueprintCallable, Category = "Main Menu|Startup")
	void ClearPendingNewPartyState();

	bool IsNewGameDungeonBuildPending() const;
	void CompletePendingNewGameDungeonBuild();

	UFUNCTION(BlueprintPure, Category = "Main Menu|Save")
	bool HasDefaultPartySaveGame() const;

	UFUNCTION(BlueprintPure, Category = "Main Menu|Save")
	bool HasPartySaveGame(const FString& SlotName, int32 UserIndex) const;

	UFUNCTION(BlueprintPure, Category = "Main Menu|Save")
	bool DoesDefaultPartySaveGameExist() const;

	UFUNCTION(BlueprintPure, Category = "Main Menu|Save")
	bool DoesPartySaveGameExist(const FString& SlotName, int32 UserIndex) const;

	UFUNCTION(BlueprintPure, Category = "Main Menu|Save")
	FString GetDefaultPartySaveSlotName() const;

	UFUNCTION(BlueprintPure, Category = "Main Menu|Save")
	int32 GetDefaultPartySaveUserIndex() const;

	UFUNCTION(BlueprintCallable, Category = "Main Menu|Save")
	TArray<FGrimrockSaveSlotInfo> GetPartySaveSlotInfos() const;

	UFUNCTION(BlueprintCallable, Category = "Main Menu|Save")
	TArray<FGrimrockSaveSlotInfo> GetExistingPartySaveSlotInfos() const;

	UFUNCTION(BlueprintCallable, Category = "Main Menu|Save")
	bool RequestContinueDefaultPartySaveSlot();

	UFUNCTION(BlueprintCallable, Category = "Main Menu|Save")
	bool RequestLoadPartySaveSlot(const FString& SlotName, int32 UserIndex);

	UFUNCTION(BlueprintCallable, Category = "Main Menu|Save")
	void SetPendingLoadSlot(const FString& SlotName, int32 UserIndex);

	UFUNCTION(BlueprintPure, Category = "Main Menu|Save")
	bool HasPendingLoadSlot() const;

	UFUNCTION(BlueprintCallable, Category = "Main Menu|Save")
	bool ConsumePendingLoadSlot(FString& OutSlotName, int32& OutUserIndex);

	UFUNCTION(BlueprintCallable, Category = "Main Menu|Save")
	void ClearPendingLoadSlot();

	// EVENTHUD01.11 — persistent gameplay clock. Uses UWorld game time, so pause
	// and time dilation are respected without introducing a permanent Tick.
	void ResetGameplayClock();
	void StartGameplayClock(const UObject* WorldContextObject);
	void StopGameplayClock();
	void RestoreGameplayElapsedSeconds(double InElapsedSeconds);

	UFUNCTION(BlueprintPure, Category = "Runtime|Gameplay Time")
	double GetGameplayElapsedSeconds() const;

	UFUNCTION(BlueprintPure, Category = "Runtime|Gameplay Time")
	int64 GetGameplayElapsedWholeSeconds() const;

	UFUNCTION(BlueprintPure, Category = "Runtime|Gameplay Time")
	bool IsGameplayClockRunning() const;

	UFUNCTION(BlueprintPure, Category = "Runtime|Gameplay Time")
	double GetWorldTimeScale() const;

	/** Deterministic EVENTHUD01.11P helper used by the persistent world clock. */
	static double ScaleGameplayDeltaSeconds(double GameplayDeltaSeconds, double InWorldTimeScale);

private:
	FGrimrockSaveSlotInfo MakeSaveSlotInfo(const FString& SlotName, int32 UserIndex, bool bIsDefaultSlot, int32 DisplayIndex) const;
	void ResetPendingLoadSlot();
	void CommitGameplayClock();

private:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Main Menu|Startup", meta = (AllowPrivateAccess = "true"))
	EGrimrockPartyStartupMode PendingStartupMode = EGrimrockPartyStartupMode::Continue;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Main Menu|Startup", meta = (AllowPrivateAccess = "true"))
	FName MainMenuLevelName = TEXT("/Game/GrimrockPrototype/Maps/L_MainMenu");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Main Menu|Startup", meta = (AllowPrivateAccess = "true"))
	FName DungeonLevelName = TEXT("/Game/GrimrockPrototype/Maps/L_Dungeon");

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Main Menu|Startup", meta = (AllowPrivateAccess = "true"))
	bool bHasPendingNewPartyState = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Main Menu|Startup", meta = (AllowPrivateAccess = "true"))
	FGridPartyInventoryState PendingNewPartyState;

	UPROPERTY(Transient)
	bool bPendingNewGameDungeonBuild = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Main Menu|Save", meta = (AllowPrivateAccess = "true"))
	FString DefaultPartySaveSlotName = TEXT("GrimrockParty");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Main Menu|Save", meta = (AllowPrivateAccess = "true", ClampMin = "0"))
	int32 DefaultPartySaveUserIndex = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Main Menu|Save", meta = (AllowPrivateAccess = "true"))
	TArray<FString> ConfiguredPartySaveSlotNames;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Main Menu|Save", meta = (AllowPrivateAccess = "true"))
	bool bHasPendingLoadSlot = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Main Menu|Save", meta = (AllowPrivateAccess = "true"))
	FString PendingLoadSlotName;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Main Menu|Save", meta = (AllowPrivateAccess = "true"))
	int32 PendingLoadSlotUserIndex = 0;

	/**
	 * Logical world-time acceleration. 6.0 means ten real gameplay seconds
	 * advance one in-world minute. Authored in GameInstance Class Defaults.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Runtime|Gameplay Time",
		meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	double WorldTimeScale = 6.0;

	/** Accumulated logical world-time seconds persisted in the current SaveGame schema. */
	UPROPERTY(Transient)
	double AccumulatedGameplaySeconds = 0.0;

	UPROPERTY(Transient)
	bool bGameplayClockRunning = false;

	TWeakObjectPtr<UWorld> GameplayClockWorld;
	double GameplayClockWorldStartSeconds = 0.0;
};
