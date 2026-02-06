// RetroCoherenceClone.h
// Esquant - Clone de rétro-cohérence.
// Rejoue les actions enregistrées du joueur.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PuzzleTypes.h"
#include "RetroCoherenceClone.generated.h"

class APuzzleGrid;
class UGridMovementComponent;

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

	/** Exécuter une action (appelé par le PuzzleRoomManager) */
	UFUNCTION(BlueprintCallable, Category = "RetroCoherence Clone")
	bool ExecuteAction(EPuzzleAction Action);

	/** Le clone est-il en mouvement ? */
	UFUNCTION(BlueprintPure, Category = "RetroCoherence Clone")
	bool IsMoving() const;

	/** Position actuelle sur la grille */
	UFUNCTION(BlueprintPure, Category = "RetroCoherence Clone")
	FIntPoint GetGridPosition() const;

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

protected:
	// ─── Components ──────────────────────────────

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> CloneMesh;
};
