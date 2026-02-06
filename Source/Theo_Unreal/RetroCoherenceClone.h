// RetroCoherenceClone.h
// Esquant - Clone de rétro-cohérence.
// Rejoue les actions enregistrées du joueur UNE SEULE FOIS.
// Après avoir rejoué toutes ses actions, le clone s'arrête.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PuzzleTypes.h"
#include "RetroCoherenceClone.generated.h"

class APuzzleGrid;
class UGridMovementComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnCloneFinishedActions);

UCLASS()
class THEO_UNREAL_API ARetroCoherenceClone : public AActor
{
	GENERATED_BODY()

public:
	ARetroCoherenceClone();

	// ─── API ─────────────────────────────────────

	/** Initialiser le clone sur une grille à une position donnée */
	UFUNCTION(BlueprintCallable, Category = "RetroCoherence Clone")
	void InitializeClone(APuzzleGrid* InGrid, FIntPoint StartPosition);

	/** 
	 * Exécuter la prochaine action enregistrée.
	 * @return true si une action a été exécutée, false si plus d'actions
	 */
	UFUNCTION(BlueprintCallable, Category = "RetroCoherence Clone")
	bool ExecuteNextAction();

	/** 
	 * Exécuter une action spécifique (utilisé pour synchroniser avec le joueur).
	 * @param Action L'action à exécuter
	 * @param Destination La position cible
	 * @return true si l'action a été exécutée
	 */
	UFUNCTION(BlueprintCallable, Category = "RetroCoherence Clone")
	bool ExecuteAction(EPuzzleAction Action, FIntPoint Destination);

	/** Le clone est-il en mouvement ? */
	UFUNCTION(BlueprintPure, Category = "RetroCoherence Clone")
	bool IsMoving() const;

	/** Le clone a-t-il fini toutes ses actions ? */
	UFUNCTION(BlueprintPure, Category = "RetroCoherence Clone")
	bool HasFinishedAllActions() const { return bHasFinishedActions; }

	/** Position actuelle sur la grille */
	UFUNCTION(BlueprintPure, Category = "RetroCoherence Clone")
	FIntPoint GetGridPosition() const;

	/** Index de l'action actuelle */
	UFUNCTION(BlueprintPure, Category = "RetroCoherence Clone")
	int32 GetCurrentActionIndex() const { return CurrentActionIndex; }

	// ─── Events ──────────────────────────────────

	/** Broadcasted quand le clone a fini toutes ses actions */
	UPROPERTY(BlueprintAssignable, Category = "RetroCoherence Clone|Events")
	FOnCloneFinishedActions OnFinishedActions;

	// ─── Components (public pour accès depuis Manager) ───

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UGridMovementComponent> GridMovement;

protected:
	virtual void BeginPlay() override;

	// ─── Blueprint Events ─────────────────────────

	UFUNCTION(BlueprintImplementableEvent, Category = "RetroCoherence Clone", meta = (DisplayName = "On Clone Initialized"))
	void BP_OnInitialized();

	UFUNCTION(BlueprintImplementableEvent, Category = "RetroCoherence Clone", meta = (DisplayName = "On Action Executed"))
	void BP_OnActionExecuted(EPuzzleAction Action);

	UFUNCTION(BlueprintImplementableEvent, Category = "RetroCoherence Clone", meta = (DisplayName = "On Finished All Actions"))
	void BP_OnFinishedAllActions();

protected:
	// ─── Components ──────────────────────────────

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> CloneMesh;

private:
	/** Index de la prochaine action à exécuter */
	int32 CurrentActionIndex = 0;

	/** Le clone a-t-il fini toutes ses actions ? */
	bool bHasFinishedActions = false;
};
