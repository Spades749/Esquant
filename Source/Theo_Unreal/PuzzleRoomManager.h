// PuzzleRoomManager.h
// Esquant - Multi-puzzle retro-coherence orchestrator.
//
// Contient une liste de FPuzzleRoomConfig (une par salle).
// Does NOT start a puzzle at BeginPlay — waits for BeginPuzzle(Index) call
// triggered by a PuzzleTriggerZone or manually from Blueprint.
//
// Player must be registered once via RegisterPlayer (at BP BeginPlay).
// Input swapping (puzzle vs TPS mapping context) is handled here automatically.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PuzzleTypes.h"
#include "PuzzleCamera.h"
#include "PuzzleRoomManager.generated.h"

class APuzzleGrid;
class APressurePlate;
class APortal;
class ABridge;
class ASpikes;
class ASanctuary;
class ALadder;
class ARetroCoherenceClone;
class URetroCoherenceComponent;
class UGridMovementComponent;
class UInputMappingContext;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnStepChanged, int32, NewStep);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnPuzzleCompleted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnPuzzleReset);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnPlayerDied);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnCloneSpawned);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPuzzleBegun, int32, PuzzleIndex);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPuzzleEnded, int32, PuzzleIndex);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnCloneStepAdvanced, int32, CloneStepIndex, EPuzzleAction, Action);

UCLASS()
class THEO_UNREAL_API APuzzleRoomManager : public AActor
{
	GENERATED_BODY()

public:
	APuzzleRoomManager();

protected:
	virtual void BeginPlay() override;

public:
	// ─── Player Registration ──────────────────────────
	// Called ONCE at BP_PlayerCharacter BeginPlay.
	// Does NOT activate puzzle, just connects player <-> manager.

	UFUNCTION(BlueprintCallable, Category = "Puzzle Room")
	void RegisterPlayer(UGridMovementComponent* InPlayerMovement, URetroCoherenceComponent* InRetroCoherence);

	// ─── Puzzle Lifecycle ─────────────────────────────

	/**
	 * Starts a puzzle by its index in the PuzzleRooms list.
	 * Called by PuzzleTriggerZone or manually from Blueprint.
	 * Handles camera transition and input swapping automatically.
	 */
	UFUNCTION(BlueprintCallable, Category = "Puzzle Room")
	void BeginPuzzle(int32 PuzzleIndex);

	/**
	 * Ends the current puzzle and returns to free mode (TPS).
	 * Called automatically when puzzle is completed (based on TransitionMode),
	 * or manually if the player exits the room.
	 */
	UFUNCTION(BlueprintCallable, Category = "Puzzle Room")
	void EndPuzzle();

	/** Resets current puzzle (death, manual reset) */
	UFUNCTION(BlueprintCallable, Category = "Puzzle Room")
	void ResetCurrentPuzzle();

	/** Sends a movement to the current puzzle */
	UFUNCTION(BlueprintCallable, Category = "Puzzle Room")
	void RequestPlayerMove(EPuzzleAction Direction);

	/** Notifies player death */
	UFUNCTION(BlueprintCallable, Category = "Puzzle Room")
	void OnPlayerDeath();

	// ─── Queries ──────────────────────────────────────

	UFUNCTION(BlueprintPure, Category = "Puzzle Room")
	int32 GetCurrentStep() const { return CurrentStep; }

	UFUNCTION(BlueprintPure, Category = "Puzzle Room")
	EPuzzlePhase GetCurrentPhase() const { return CurrentPhase; }

	UFUNCTION(BlueprintPure, Category = "Puzzle Room")
	bool IsCloneActive() const { return ActiveClone != nullptr; }

	UFUNCTION(BlueprintPure, Category = "Puzzle Room")
	bool IsInPuzzle() const { return CurrentPhase != EPuzzlePhase::Idle; }

	UFUNCTION(BlueprintPure, Category = "Puzzle Room")
	int32 GetCurrentPuzzleIndex() const { return CurrentPuzzleIndex; }

	UFUNCTION(BlueprintPure, Category = "Puzzle Room")
	int32 GetPuzzleCount() const { return PuzzleRooms.Num(); }

	UFUNCTION(BlueprintPure, Category = "Puzzle Room")
	bool HasNextPuzzle() const { return (CurrentPuzzleIndex + 1) < PuzzleRooms.Num(); }

	UFUNCTION(BlueprintPure, Category = "Puzzle Room")
	int32 GetCloneStep() const { return CloneStep; }

	/** Returns active puzzle config (nullptr if no active puzzle) */
	const FPuzzleRoomConfig* GetCurrentRoomConfig() const;

	// ─── Events ───────────────────────────────────────

	UPROPERTY(BlueprintAssignable, Category = "Puzzle Room|Events")
	FOnStepChanged OnStepChanged;

	UPROPERTY(BlueprintAssignable, Category = "Puzzle Room|Events")
	FOnPuzzleCompleted OnPuzzleCompleted;

	UPROPERTY(BlueprintAssignable, Category = "Puzzle Room|Events")
	FOnPuzzleReset OnPuzzleReset;

	UPROPERTY(BlueprintAssignable, Category = "Puzzle Room|Events")
	FOnPlayerDied OnPlayerDied;

	UPROPERTY(BlueprintAssignable, Category = "Puzzle Room|Events")
	FOnCloneSpawned OnCloneSpawned;

	UPROPERTY(BlueprintAssignable, Category = "Puzzle Room|Events")
	FOnCameraTransitionComplete OnCameraTransitionComplete;

	/** Fired when a puzzle begins (after camera transition) */
	UPROPERTY(BlueprintAssignable, Category = "Puzzle Room|Events")
	FOnPuzzleBegun OnPuzzleBegun;

	/** Fired when a puzzle ends (before return camera transition) */
	UPROPERTY(BlueprintAssignable, Category = "Puzzle Room|Events")
	FOnPuzzleEnded OnPuzzleEnded;

	/** Fired when the clone advances one step (for UI) */
	UPROPERTY(BlueprintAssignable, Category = "Puzzle Room|Events")
	FOnCloneStepAdvanced OnCloneStepAdvanced;

protected:
	// ─── Blueprint Events ─────────────────────────────

	UFUNCTION(BlueprintImplementableEvent, Category = "Puzzle Room", meta = (DisplayName = "On Puzzle Started"))
	void BP_OnPuzzleStarted();

	UFUNCTION(BlueprintImplementableEvent, Category = "Puzzle Room", meta = (DisplayName = "On Puzzle Completed"))
	void BP_OnPuzzleCompleted();

	UFUNCTION(BlueprintImplementableEvent, Category = "Puzzle Room", meta = (DisplayName = "On Puzzle Reset"))
	void BP_OnPuzzleReset();

	UFUNCTION(BlueprintImplementableEvent, Category = "Puzzle Room", meta = (DisplayName = "On Player Died"))
	void BP_OnPlayerDied();

	UFUNCTION(BlueprintImplementableEvent, Category = "Puzzle Room", meta = (DisplayName = "On Clone Spawned"))
	void BP_OnCloneSpawned();

	/** Called when entering puzzle mode (to change UI, etc.) */
	UFUNCTION(BlueprintImplementableEvent, Category = "Puzzle Room", meta = (DisplayName = "On Enter Puzzle Mode"))
	void BP_OnEnterPuzzleMode(int32 PuzzleIndex);

	/** Called when exiting puzzle mode (return to TPS) */
	UFUNCTION(BlueprintImplementableEvent, Category = "Puzzle Room", meta = (DisplayName = "On Exit Puzzle Mode"))
	void BP_OnExitPuzzleMode(int32 PuzzleIndex);

	// ─── Config ───────────────────────────────────────

	/** Ordered list of puzzles managed by this manager */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Room|Config", meta = (TitleProperty = "RoomName"))
	TArray<FPuzzleRoomConfig> PuzzleRooms;

	/** Retro-coherence clone class */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Room|Config")
	TSubclassOf<ARetroCoherenceClone> CloneClass;

	/** Mapping context for puzzle mode (grid movement inputs) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Room|Input")
	TObjectPtr<UInputMappingContext> PuzzleMappingContext;

	/** Puzzle mapping context priority */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Room|Input")
	int32 PuzzleMappingPriority = 1;

	/** TPS mode mapping context (removed during puzzle, restored after) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Room|Input")
	TObjectPtr<UInputMappingContext> TPSMappingContext;

	/** TPS mapping context priority */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Room|Input")
	int32 TPSMappingPriority = 0;

private:
	// ─── Internal Puzzle Lifecycle ─────────────────────

	/** Starts puzzle immediately (after camera transition if applicable) */
	void StartPuzzleImmediate();

	/** Handles completed puzzle (chains next or returns to TPS) */
	void HandlePuzzleCompleted();

	// ─── Step Processing ──────────────────────────────

	UFUNCTION()
	void OnPlayerMoveCompleted(FIntPoint NewPosition, EPuzzleAction Action);

	UFUNCTION()
	void OnPlayerGridPositionChanged(FIntPoint NewPosition);

	UFUNCTION()
	void OnPlayerFellToDeath();

	void ProcessStepResult();

	// ─── Element Checks ──────────────────────────────

	void ProcessPortalsSimultaneous();
	void CheckPortalsForActor(AActor* Actor, UGridMovementComponent* Movement);
	void UpdatePressurePlatesForActor(AActor* Actor, FIntPoint CurrentPos, FIntPoint PreviousPos);
	void CheckCloneCollision();
	bool CheckWinCondition() const;

	// ─── Clone Management ─────────────────────────────

	void TrySpawnClone();
	void SpawnClone();
	void DestroyClone();
	void MoveCloneStep();

	// ─── Camera Management ────────────────────────────

	UFUNCTION()
	void OnCameraTransitionFinished();

	void StartCameraTransitionIn();
	void StartCameraTransitionOut();
	void UnbindCurrentCamera();

	// ─── Input Management ─────────────────────────────

	/** Activates puzzle inputs and deactivates TPS inputs */
	void ActivatePuzzleInputs();

	/** Deactivates puzzle inputs and restores TPS inputs */
	void DeactivatePuzzleInputs();

	// ─── Helpers ──────────────────────────────────────

	APortal* FindActivePortalAtPosition(FIntPoint Position) const;
	APressurePlate* FindPlateAtPosition(FIntPoint Position) const;
	void ResetAllPuzzleElements();
	void BindSpikeEvents();
	void UnbindSpikeEvents();

	UFUNCTION()
	void OnSpikeKilledActor(ASpikes* Spike, AActor* Victim);

	UFUNCTION()
	void OnBridgeDeactivated(ABridge* Bridge, FIntPoint Position);

	// ─── State ────────────────────────────────────────

	UPROPERTY()
	TObjectPtr<UGridMovementComponent> PlayerMovement;

	UPROPERTY()
	TObjectPtr<URetroCoherenceComponent> RetroCoherence;

	UPROPERTY()
	TObjectPtr<ARetroCoherenceClone> ActiveClone;

	/** Active puzzle index in PuzzleRooms (-1 = none) */
	int32 CurrentPuzzleIndex = -1;

	EPuzzlePhase CurrentPhase = EPuzzlePhase::Idle;
	int32 CurrentStep = 0;
	int32 CloneStep = 0;

	TMap<AActor*, FIntPoint> PreviousPositions;

	/** Active puzzle camera reference (for clean unbind) */
	UPROPERTY()
	TObjectPtr<APuzzleCamera> CurrentPuzzleCamera;
};
