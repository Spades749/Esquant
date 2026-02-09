// PuzzleRoomManager.h
// Esquant - Orchestrateur du puzzle de rétro-cohérence.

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

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnStepChanged, int32, NewStep);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnPuzzleCompleted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnPuzzleReset);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnPlayerDied);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnCloneSpawned);

UCLASS()
class APuzzleRoomManager : public AActor
{
	GENERATED_BODY()

public:
	APuzzleRoomManager();

protected:
	virtual void BeginPlay() override;

public:
	UFUNCTION(BlueprintCallable, Category = "Puzzle Room")
	void RegisterPlayer(UGridMovementComponent* InPlayerMovement, URetroCoherenceComponent* InRetroCoherence);

	UFUNCTION(BlueprintCallable, Category = "Puzzle Room")
	void StartPuzzle();

	UFUNCTION(BlueprintCallable, Category = "Puzzle Room")
	void StartPuzzleImmediate();

	UFUNCTION(BlueprintCallable, Category = "Puzzle Room")
	void ResetPuzzle();

	UFUNCTION(BlueprintCallable, Category = "Puzzle Room")
	void ExitPuzzle();

	UFUNCTION(BlueprintCallable, Category = "Puzzle Room")
	void RequestPlayerMove(EPuzzleAction Direction);

	UFUNCTION(BlueprintCallable, Category = "Puzzle Room")
	void OnPlayerDeath();

	// ─── Queries ──────────────────────────────────────

	UFUNCTION(BlueprintPure, Category = "Puzzle Room")
	int32 GetCurrentStep() const { return CurrentStep; }

	UFUNCTION(BlueprintPure, Category = "Puzzle Room")
	EPuzzlePhase GetCurrentPhase() const { return CurrentPhase; }

	UFUNCTION(BlueprintPure, Category = "Puzzle Room")
	int32 GetStepsBeforeClone() const { return StepsBeforeClone; }

	UFUNCTION(BlueprintPure, Category = "Puzzle Room")
	bool IsCloneActive() const { return ActiveClone != nullptr; }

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

	// ─── Config ───────────────────────────────────────

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Room|Config")
	TObjectPtr<APuzzleGrid> Grid;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Room|Config")
	TArray<TObjectPtr<APressurePlate>> PressurePlates;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Room|Config")
	TArray<TObjectPtr<APortal>> Portals;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Room|Config")
	TArray<TObjectPtr<ABridge>> Bridges;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Room|Config")
	TArray<TObjectPtr<ASpikes>> SpikeZones;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Room|Config")
	TObjectPtr<ASanctuary> Sanctuary;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Room|Config")
	FIntPoint PlayerSpawnPosition = FIntPoint(0, 0);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Room|Config", meta = (ClampMin = "1"))
	int32 StepsBeforeClone = 10;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Room|Config")
	TSubclassOf<ARetroCoherenceClone> CloneClass;

	// ─── Camera Config ────────────────────────────────

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Room|Camera")
	TObjectPtr<APuzzleCamera> PuzzleCamera;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Room|Camera")
	float CameraTransitionDuration = 1.5f;

private:
	// ─── Step Processing ──────────────────────────────

	UFUNCTION()
	void OnPlayerMoveCompleted(FIntPoint NewPosition, EPuzzleAction Action);

	UFUNCTION()
	void OnPlayerGridPositionChanged(FIntPoint NewPosition);

	UFUNCTION()
	void OnPlayerFellToDeath();

	void ProcessStepResult();

	// ─── Element Checks ──────────────────────────────

	/** Gère la téléportation simultanée joueur/clone (swap sur paire de portails) */
	void ProcessPortalsSimultaneous();

	void CheckPortalsForActor(AActor* Actor, UGridMovementComponent* Movement);
	void UpdatePressurePlatesForActor(AActor* Actor, FIntPoint CurrentPos, FIntPoint PreviousPos);
	void CheckCloneCollision();
	bool CheckWinCondition() const;

	// ─── Clone Management ─────────────────────────────

	void TrySpawnClone();
	void SpawnClone();
	void DestroyClone();
	/** Déplace le clone d'un step (direction + gravité). PAS de portails/plaques. */
	void MoveCloneStep();

	// ─── Camera Management ────────────────────────────

	UFUNCTION()
	void OnCameraTransitionFinished();

	void StartCameraTransitionIn();
	void StartCameraTransitionOut();

	// ─── Helpers ──────────────────────────────────────

	APortal* FindActivePortalAtPosition(FIntPoint Position) const;
	APressurePlate* FindPlateAtPosition(FIntPoint Position) const;
	void ResetAllPuzzleElements();
	void BindSpikeEvents();

	UFUNCTION()
	void OnSpikeKilledActor(ASpikes* Spike, AActor* Victim);

	// ─── State ────────────────────────────────────────

	UPROPERTY()
	TObjectPtr<UGridMovementComponent> PlayerMovement;

	UPROPERTY()
	TObjectPtr<URetroCoherenceComponent> RetroCoherence;

	UPROPERTY()
	TObjectPtr<ARetroCoherenceClone> ActiveClone;

	EPuzzlePhase CurrentPhase = EPuzzlePhase::Idle;
	int32 CurrentStep = 0;
	int32 CloneStep = 0;

	TMap<AActor*, FIntPoint> PreviousPositions;
};