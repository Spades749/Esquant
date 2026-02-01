// PuzzleRoomManager.h
// Esquant - Orchestrateur du puzzle de rétro-cohérence.
// Gère les phases, le compteur d'étapes, les plaques, les portails,
// le spawn/despawn du clone, et la condition de victoire.
//
// Flow d'un round :
// 1. Round démarre → joueur au spawn, clone au spawn (rejoue round N-1)
// 2. Chaque pas : joueur bouge + clone rejoue simultanément
// 3. Après mouvement : vérifier portails, plaques, victoire
// 4. Après MaxSteps : round terminé, nouveau round commence

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PuzzleTypes.h"
#include "PuzzleRoomManager.generated.h"

class APuzzleGrid;
class APressurePlate;
class APortal;
class ARetroCoherenceClone;
class UGridMovementComponent;
class URetroCoherenceComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRoundChanged, int32, NewRoundNumber);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnStepChanged, int32, NewStepCount);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnPuzzleCompleted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnPuzzleReset);

UCLASS(BlueprintType)
class THEO_UNREAL_API APuzzleRoomManager : public AActor
{
	GENERATED_BODY()

public:
	APuzzleRoomManager();

	// ─── Configuration (Level Design) ────────────

	/** Grille de puzzle de la salle */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "PuzzleRoom|Config")
	TObjectPtr<APuzzleGrid> Grid;

	/** Toutes les plaques de pression dans la salle */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "PuzzleRoom|Config")
	TArray<TObjectPtr<APressurePlate>> PressurePlates;

	/** Tous les portails dans la salle */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "PuzzleRoom|Config")
	TArray<TObjectPtr<APortal>> Portals;

	/** Position de départ du joueur sur la grille */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PuzzleRoom|Config")
	FIntPoint PlayerSpawnPosition = FIntPoint(0, 0);

	/** Position du sanctuaire (objectif = atteindre cette case) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PuzzleRoom|Config")
	FIntPoint SanctuaryPosition = FIntPoint(7, 7);

	/** Nombre max d'étapes par round avant que le clone apparaisse */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PuzzleRoom|Config", meta = (ClampMin = "1", ClampMax = "50"))
	int32 MaxStepsPerRound = 5;

	/** Classe du clone à spawner (Blueprint enfant de ARetroCoherenceClone) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PuzzleRoom|Config")
	TSubclassOf<ARetroCoherenceClone> CloneClass;

	// ─── Events ──────────────────────────────────

	UPROPERTY(BlueprintAssignable, Category = "PuzzleRoom|Events")
	FOnRoundChanged OnRoundChanged;

	UPROPERTY(BlueprintAssignable, Category = "PuzzleRoom|Events")
	FOnStepChanged OnStepChanged;

	UPROPERTY(BlueprintAssignable, Category = "PuzzleRoom|Events")
	FOnPuzzleCompleted OnPuzzleCompleted;

	UPROPERTY(BlueprintAssignable, Category = "PuzzleRoom|Events")
	FOnPuzzleReset OnPuzzleReset;

	// ─── API publique ────────────────────────────

	/**
	 * Point d'entrée principal : le joueur demande à se déplacer.
	 * Appelé par le Character quand il reçoit un input directionnel.
	 * @param Direction - Direction souhaitée
	 */
	UFUNCTION(BlueprintCallable, Category = "PuzzleRoom")
	void RequestPlayerMove(EPuzzleAction Direction);

	/** Démarrer le puzzle (appelé quand le joueur entre dans la salle) */
	UFUNCTION(BlueprintCallable, Category = "PuzzleRoom")
	void StartPuzzle();

	/** Reset complet du puzzle */
	UFUNCTION(BlueprintCallable, Category = "PuzzleRoom")
	void ResetPuzzle();

	/** Phase actuelle du puzzle */
	UFUNCTION(BlueprintPure, Category = "PuzzleRoom")
	EPuzzlePhase GetCurrentPhase() const { return CurrentPhase; }

	/** Numéro du round actuel */
	UFUNCTION(BlueprintPure, Category = "PuzzleRoom")
	int32 GetCurrentRound() const { return CurrentRound; }

	/** Étape actuelle dans le round */
	UFUNCTION(BlueprintPure, Category = "PuzzleRoom")
	int32 GetCurrentStep() const { return CurrentStep; }

	/** Le puzzle est-il terminé ? */
	UFUNCTION(BlueprintPure, Category = "PuzzleRoom")
	bool IsPuzzleCompleted() const { return CurrentPhase == EPuzzlePhase::Completed; }

	/** Enregistrer le GridMovementComponent du joueur */
	UFUNCTION(BlueprintCallable, Category = "PuzzleRoom")
	void RegisterPlayerMovement(UGridMovementComponent* InPlayerMovement, URetroCoherenceComponent* InRetroCoherence);

protected:
	virtual void BeginPlay() override;

	// ─── Blueprint Feedback Hooks ────────────────

	UFUNCTION(BlueprintImplementableEvent, Category = "PuzzleRoom|Feedback")
	void BP_OnRoundStarted(int32 RoundNumber);

	UFUNCTION(BlueprintImplementableEvent, Category = "PuzzleRoom|Feedback")
	void BP_OnRoundEnded(int32 RoundNumber);

	UFUNCTION(BlueprintImplementableEvent, Category = "PuzzleRoom|Feedback")
	void BP_OnPuzzleCompleted();

	UFUNCTION(BlueprintImplementableEvent, Category = "PuzzleRoom|Feedback")
	void BP_OnPuzzleReset();

private:
	// ─── State ───────────────────────────────────

	EPuzzlePhase CurrentPhase = EPuzzlePhase::Idle;
	int32 CurrentRound = 0;
	int32 CurrentStep = 0;
	int32 PendingMoveCount = 0;

	// ─── References ──────────────────────────────

	UPROPERTY()
	TObjectPtr<UGridMovementComponent> PlayerMovement;

	UPROPERTY()
	TObjectPtr<URetroCoherenceComponent> RetroCoherence;

	UPROPERTY()
	TObjectPtr<ARetroCoherenceClone> ActiveClone;

	/** Positions précédentes pour le tracking des plaques de pression */
	TMap<AActor*, FIntPoint> PreviousPositions;

	// ─── Round Management ────────────────────────

	void StartNewRound();
	void EndCurrentRound();

	// ─── Step Processing ─────────────────────────

	/** Callback quand un mouvement (joueur ou clone) est terminé */
	UFUNCTION()
	void OnAnyMoveCompleted(FIntPoint NewPosition, EPuzzleAction Action);

	/** Traiter les résultats d'un pas (après que tous les mouvements sont finis) */
	void ProcessStepResult();

	// ─── Element Checks ──────────────────────────

	/** Vérifier et gérer les téléportations via portails */
	void CheckPortals();

	/** Mettre à jour l'état des plaques de pression */
	void UpdatePressurePlates();

	/** Vérifier la condition de victoire */
	bool CheckWinCondition() const;

	// ─── Clone Management ────────────────────────

	void SpawnClone();
	void DestroyClone();

	// ─── Helpers ─────────────────────────────────

	/** Trouver le portail actif à une position donnée */
	APortal* FindActivePortalAtPosition(FIntPoint Position) const;

	/** Trouver la plaque à une position donnée */
	APressurePlate* FindPlateAtPosition(FIntPoint Position) const;

	/** Réinitialiser tous les éléments de puzzle (plaques, portails) */
	void ResetAllPuzzleElements();

	/** Mettre à jour le tracking de position d'un acteur */
	void UpdatePositionTracking(AActor* Actor, FIntPoint NewPosition);
};
