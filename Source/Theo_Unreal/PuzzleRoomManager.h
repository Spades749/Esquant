// PuzzleRoomManager.h
// Esquant - Orchestrateur du puzzle de rétro-cohérence.
// Gère les rounds, les clones, les éléments déclenchables, les ponts et la caméra.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PuzzleTypes.h"
#include "PuzzleCamera.h" // AJOUT: Include pour accéder à FOnCameraTransitionComplete
#include "PuzzleRoomManager.generated.h"

class APuzzleGrid;
class APressurePlate;
class APortal;
class ABridge;
class ARetroCoherenceClone;
class URetroCoherenceComponent;
class UGridMovementComponent;
// class APuzzleCamera; // SUPPRIMÉ: Plus besoin de forward declaration, on include directement

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRoundChanged, int32, NewRound);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnStepChanged, int32, NewStep);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnPuzzleCompleted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnPuzzleReset);
// SUPPRIMÉ: DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnCameraTransitionComplete);
// Le delegate est déjà déclaré dans PuzzleCamera.h

UCLASS()
class APuzzleRoomManager : public AActor
{
	GENERATED_BODY()

public:
	APuzzleRoomManager();

protected:
	virtual void BeginPlay() override;

public:
	// ─── Public API ───────────────────────────────────

	/** Enregistre les composants du joueur */
	UFUNCTION(BlueprintCallable, Category = "Puzzle Room")
	void RegisterPlayerMovement(UGridMovementComponent* InPlayerMovement, URetroCoherenceComponent* InRetroCoherence);

	/** Démarre le puzzle avec transition caméra */
	UFUNCTION(BlueprintCallable, Category = "Puzzle Room")
	void StartPuzzle();

	/** Démarre le puzzle sans transition caméra (pour tests) */
	UFUNCTION(BlueprintCallable, Category = "Puzzle Room")
	void StartPuzzleImmediate();

	/** Réinitialise le puzzle */
	UFUNCTION(BlueprintCallable, Category = "Puzzle Room")
	void ResetPuzzle();

	/** Quitte le puzzle et retourne à la caméra joueur */
	UFUNCTION(BlueprintCallable, Category = "Puzzle Room")
	void ExitPuzzle();

	/** Demande un mouvement du joueur */
	UFUNCTION(BlueprintCallable, Category = "Puzzle Room")
	void RequestPlayerMove(EPuzzleAction Direction);

	// ─── Queries ──────────────────────────────────────

	UFUNCTION(BlueprintPure, Category = "Puzzle Room")
	int32 GetCurrentRound() const { return CurrentRound; }

	UFUNCTION(BlueprintPure, Category = "Puzzle Room")
	int32 GetCurrentStep() const { return CurrentStep; }

	UFUNCTION(BlueprintPure, Category = "Puzzle Room")
	EPuzzlePhase GetCurrentPhase() const { return CurrentPhase; }

	UFUNCTION(BlueprintPure, Category = "Puzzle Room")
	int32 GetMaxStepsPerRound() const { return MaxStepsPerRound; }

	// ─── Events ───────────────────────────────────────

	UPROPERTY(BlueprintAssignable, Category = "Puzzle Room|Events")
	FOnRoundChanged OnRoundChanged;

	UPROPERTY(BlueprintAssignable, Category = "Puzzle Room|Events")
	FOnStepChanged OnStepChanged;

	UPROPERTY(BlueprintAssignable, Category = "Puzzle Room|Events")
	FOnPuzzleCompleted OnPuzzleCompleted;

	UPROPERTY(BlueprintAssignable, Category = "Puzzle Room|Events")
	FOnPuzzleReset OnPuzzleReset;

	UPROPERTY(BlueprintAssignable, Category = "Puzzle Room|Events")
	FOnCameraTransitionComplete OnCameraTransitionComplete;

protected:
	// ─── Blueprint Events ─────────────────────────────

	UFUNCTION(BlueprintImplementableEvent, Category = "Puzzle Room", meta = (DisplayName = "On Puzzle Started"))
	void BP_OnPuzzleStarted();

	UFUNCTION(BlueprintImplementableEvent, Category = "Puzzle Room", meta = (DisplayName = "On Round Started"))
	void BP_OnRoundStarted(int32 RoundNumber);

	UFUNCTION(BlueprintImplementableEvent, Category = "Puzzle Room", meta = (DisplayName = "On Round Ended"))
	void BP_OnRoundEnded(int32 RoundNumber);

	UFUNCTION(BlueprintImplementableEvent, Category = "Puzzle Room", meta = (DisplayName = "On Puzzle Completed"))
	void BP_OnPuzzleCompleted();

	UFUNCTION(BlueprintImplementableEvent, Category = "Puzzle Room", meta = (DisplayName = "On Puzzle Reset"))
	void BP_OnPuzzleReset();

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
	FIntPoint PlayerSpawnPosition = FIntPoint(0, 0);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Room|Config")
	FIntPoint SanctuaryPosition = FIntPoint(6, 0);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Room|Config")
	int32 MaxStepsPerRound = 9;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Room|Config")
	TSubclassOf<ARetroCoherenceClone> CloneClass;

	// ─── Camera Config ────────────────────────────────

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Room|Camera")
	TObjectPtr<APuzzleCamera> PuzzleCamera;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Room|Camera")
	float CameraTransitionDuration = 1.5f;

private:
	// ─── Round Management ─────────────────────────────

	void StartNewRound();
	void EndCurrentRound();

	// ─── Step Processing ──────────────────────────────

	UFUNCTION()
	void OnAnyMoveCompleted(FIntPoint NewPosition, EPuzzleAction Action);

	void ProcessStepResult();

	// ─── Element Checks ───────────────────────────────

	void CheckPortals();
	void UpdatePressurePlates();
	void UpdateBridges();
	bool CheckWinCondition() const;

	// ─── Clone Management ─────────────────────────────

	void SpawnClone();
	void DestroyClone();

	// ─── Camera Management ────────────────────────────

	UFUNCTION()
	void OnCameraTransitionFinished();

	void StartCameraTransitionIn();
	void StartCameraTransitionOut();

	// ─── Helpers ──────────────────────────────────────

	APortal* FindActivePortalAtPosition(FIntPoint Position) const;
	APressurePlate* FindPlateAtPosition(FIntPoint Position) const;
	void ResetAllPuzzleElements();
	void UpdatePositionTracking(AActor* Actor, FIntPoint NewPosition);

	// ─── State ────────────────────────────────────────

	UPROPERTY()
	TObjectPtr<UGridMovementComponent> PlayerMovement;

	UPROPERTY()
	TObjectPtr<URetroCoherenceComponent> RetroCoherence;

	UPROPERTY()
	TObjectPtr<ARetroCoherenceClone> ActiveClone;

	EPuzzlePhase CurrentPhase = EPuzzlePhase::Idle;
	int32 CurrentRound = 0;
	int32 CurrentStep = 0;
	int32 PendingMoveCount = 0;

	// Tracking des positions pour les plaques de pression
	TMap<AActor*, FIntPoint> PreviousPositions;
};