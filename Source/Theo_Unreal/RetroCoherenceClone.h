// RetroCoherenceClone.h
// Esquant - Clone de retro-coherence.
// Rejoue les actions enregistrees du joueur UNE SEULE FOIS.
// Supporte le mouvement instantane ET anime (lerp).
// Apres avoir rejoue toutes ses actions, le clone s'arrete.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PuzzleTypes.h"
#include "GridMovementComponent.h"
#include "RetroCoherenceClone.generated.h"

class APuzzleGrid;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnCloneFinishedActions);

UCLASS()
class THEO_UNREAL_API ARetroCoherenceClone : public AActor
{
	GENERATED_BODY()

public:
	ARetroCoherenceClone();

	// --- API ---

	UFUNCTION(BlueprintCallable, Category = "RetroCoherence Clone")
	void InitializeClone(APuzzleGrid* InGrid, FIntPoint StartPosition);

	UFUNCTION(BlueprintCallable, Category = "RetroCoherence Clone")
	bool ExecuteNextAction();

	/** Executer une action INSTANTANEMENT (teleportation). */
	UFUNCTION(BlueprintCallable, Category = "RetroCoherence Clone")
	bool ExecuteAction(EPuzzleAction Action, FIntPoint Destination);

	/** Executer une action AVEC ANIMATION (lerp + rotation + dissolve).
	 *  Broadcast OnCloneMoveCompleted quand le mouvement est termine. */
	UFUNCTION(BlueprintCallable, Category = "RetroCoherence Clone")
	bool ExecuteActionAnimated(EPuzzleAction Action, FIntPoint Destination);

	UFUNCTION(BlueprintPure, Category = "RetroCoherence Clone")
	bool IsMoving() const;

	UFUNCTION(BlueprintPure, Category = "RetroCoherence Clone")
	bool HasFinishedAllActions() const { return bHasFinishedActions; }

	UFUNCTION(BlueprintPure, Category = "RetroCoherence Clone")
	FIntPoint GetGridPosition() const;

	UFUNCTION(BlueprintPure, Category = "RetroCoherence Clone")
	int32 GetCurrentActionIndex() const { return CurrentActionIndex; }

	// --- Config ---

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RetroCoherence Clone|Config",
	          meta = (ClampMin = "0.05", ClampMax = "1.0"))
	float CloneMoveTime = 0.12f;

	// --- Events ---

	UPROPERTY(BlueprintAssignable, Category = "RetroCoherence Clone|Events")
	FOnCloneFinishedActions OnFinishedActions;

	/** Broadcasted quand le clone a fini un mouvement anime */
	UPROPERTY(BlueprintAssignable, Category = "RetroCoherence Clone|Events")
	FOnGridMoveCompleted OnCloneMoveCompleted;

	// --- Components (public pour acces depuis Manager) ---

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UGridMovementComponent> GridMovement;

protected:
	virtual void BeginPlay() override;

	// --- Blueprint Events ---

	UFUNCTION(BlueprintImplementableEvent, Category = "RetroCoherence Clone", meta = (DisplayName = "On Clone Initialized"))
	void BP_OnInitialized();

	UFUNCTION(BlueprintImplementableEvent, Category = "RetroCoherence Clone", meta = (DisplayName = "On Action Executed"))
	void BP_OnActionExecuted(EPuzzleAction Action);

	UFUNCTION(BlueprintImplementableEvent, Category = "RetroCoherence Clone", meta = (DisplayName = "On Finished All Actions"))
	void BP_OnFinishedAllActions();

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> SceneRoot;

private:
	int32 CurrentActionIndex = 0;
	bool bHasFinishedActions = false;
	bool bMoveCallbackBound = false;

	UFUNCTION()
	void OnGridMoveFinished(FIntPoint NewPosition, EPuzzleAction Action);
};