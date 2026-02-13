// PuzzleRoomManager.h
// Esquant - Orchestrateur multi-puzzle de rétro-cohérence.
//
// Contient une liste de FPuzzleRoomConfig (une par salle).
// Ne démarre PAS de puzzle au BeginPlay — attend un appel à BeginPuzzle(Index)
// déclenché par une PuzzleTriggerZone ou manuellement depuis Blueprint.
//
// Le joueur doit être enregistré une seule fois via RegisterPlayer (au BeginPlay du BP).
// Le swap d'inputs (mapping context puzzle vs TPS) est géré ici automatiquement.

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
	// Appelé UNE SEULE FOIS au BeginPlay du BP_PlayerCharacter.
	// N'active PAS le puzzle, juste la connexion player <-> manager.

	UFUNCTION(BlueprintCallable, Category = "Puzzle Room")
	void RegisterPlayer(UGridMovementComponent* InPlayerMovement, URetroCoherenceComponent* InRetroCoherence);

	// ─── Puzzle Lifecycle ─────────────────────────────

	/**
	 * Démarre un puzzle par son index dans la liste PuzzleRooms.
	 * Appelé par la PuzzleTriggerZone ou manuellement depuis Blueprint.
	 * Gère la transition caméra et le swap d'inputs automatiquement.
	 */
	UFUNCTION(BlueprintCallable, Category = "Puzzle Room")
	void BeginPuzzle(int32 PuzzleIndex);

	/**
	 * Termine le puzzle en cours et retourne au mode libre (TPS).
	 * Appelé automatiquement quand le puzzle est complété (selon TransitionMode),
	 * ou manuellement si le joueur quitte la salle.
	 */
	UFUNCTION(BlueprintCallable, Category = "Puzzle Room")
	void EndPuzzle();

	/** Réinitialise le puzzle en cours (mort, reset manuel) */
	UFUNCTION(BlueprintCallable, Category = "Puzzle Room")
	void ResetCurrentPuzzle();

	/** Envoie un mouvement au puzzle en cours */
	UFUNCTION(BlueprintCallable, Category = "Puzzle Room")
	void RequestPlayerMove(EPuzzleAction Direction);

	/** Notifie la mort du joueur */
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

	/** Retourne la config du puzzle actif (nullptr si aucun puzzle actif) */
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

	/** Déclenché quand un puzzle commence (après transition caméra) */
	UPROPERTY(BlueprintAssignable, Category = "Puzzle Room|Events")
	FOnPuzzleBegun OnPuzzleBegun;

	/** Déclenché quand un puzzle se termine (avant transition caméra retour) */
	UPROPERTY(BlueprintAssignable, Category = "Puzzle Room|Events")
	FOnPuzzleEnded OnPuzzleEnded;

	/** Déclenché quand le clone avance d'un step (pour l'UI) */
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

	/** Appelé quand on entre en mode puzzle (pour changer l'UI, etc.) */
	UFUNCTION(BlueprintImplementableEvent, Category = "Puzzle Room", meta = (DisplayName = "On Enter Puzzle Mode"))
	void BP_OnEnterPuzzleMode(int32 PuzzleIndex);

	/** Appelé quand on sort du mode puzzle (retour TPS) */
	UFUNCTION(BlueprintImplementableEvent, Category = "Puzzle Room", meta = (DisplayName = "On Exit Puzzle Mode"))
	void BP_OnExitPuzzleMode(int32 PuzzleIndex);

	// ─── Config ───────────────────────────────────────

	/** Liste ordonnée des puzzles gérés par ce manager */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Room|Config", meta = (TitleProperty = "RoomName"))
	TArray<FPuzzleRoomConfig> PuzzleRooms;

	/** Classe du clone de rétro-cohérence */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Room|Config")
	TSubclassOf<ARetroCoherenceClone> CloneClass;

	/** Mapping context à activer en mode puzzle (les inputs de mouvement grille) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Room|Input")
	TObjectPtr<UInputMappingContext> PuzzleMappingContext;

	/** Priorité du mapping context puzzle */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Room|Input")
	int32 PuzzleMappingPriority = 1;

	/** Mapping context du mode TPS (retiré pendant le puzzle, remis après) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Room|Input")
	TObjectPtr<UInputMappingContext> TPSMappingContext;

	/** Priorité du mapping context TPS */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Room|Input")
	int32 TPSMappingPriority = 0;

private:
	// ─── Internal Puzzle Lifecycle ─────────────────────

	/** Démarre le puzzle immédiatement (après transition caméra si applicable) */
	void StartPuzzleImmediate();

	/** Gère la fin d'un puzzle complété (enchaîne ou retourne au TPS) */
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

	/** Active les inputs puzzle et désactive les inputs TPS */
	void ActivatePuzzleInputs();

	/** Désactive les inputs puzzle et réactive les inputs TPS */
	void DeactivatePuzzleInputs();

	// ─── Helpers ──────────────────────────────────────

	APortal* FindActivePortalAtPosition(FIntPoint Position) const;
	APressurePlate* FindPlateAtPosition(FIntPoint Position) const;
	void ResetAllPuzzleElements();
	void BindSpikeEvents();
	void UnbindSpikeEvents();

	UFUNCTION()
	void OnSpikeKilledActor(ASpikes* Spike, AActor* Victim);

	// ─── State ────────────────────────────────────────

	UPROPERTY()
	TObjectPtr<UGridMovementComponent> PlayerMovement;

	UPROPERTY()
	TObjectPtr<URetroCoherenceComponent> RetroCoherence;

	UPROPERTY()
	TObjectPtr<ARetroCoherenceClone> ActiveClone;

	/** Index du puzzle actif dans PuzzleRooms (-1 = aucun) */
	int32 CurrentPuzzleIndex = -1;

	EPuzzlePhase CurrentPhase = EPuzzlePhase::Idle;
	int32 CurrentStep = 0;
	int32 CloneStep = 0;

	TMap<AActor*, FIntPoint> PreviousPositions;

	/** Guard flag to prevent re-entrant ProcessStepResult calls.
	 *  When a clone action deactivates a bridge under the player, the resulting
	 *  fall triggers OnMoveCompleted -> OnPlayerMoveCompleted. Without this flag,
	 *  that would chain into a second ProcessStepResult, making the clone execute
	 *  two actions in a single player turn. */
	bool bIsProcessingStep = false;

	/** Référence à la caméra du puzzle actif (pour unbind propre) */
	UPROPERTY()
	TObjectPtr<APuzzleCamera> CurrentPuzzleCamera;
};