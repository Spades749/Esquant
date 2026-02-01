// RetroCoherenceClone.h
// Esquant - Le "joueur du passé" qui rejoue les actions enregistrées.
// Acteur simple avec un GridMovementComponent.
// Le PuzzleRoomManager lui ordonne de jouer ses actions pas à pas.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PuzzleTypes.h"
#include "RetroCoherenceClone.generated.h"

class UGridMovementComponent;
class APuzzleGrid;

UCLASS(BlueprintType)
class THEO_UNREAL_API ARetroCoherenceClone : public AActor
{
	GENERATED_BODY()

public:
	ARetroCoherenceClone();

	// ─── Components ──────────────────────────────

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Clone|Components")
	TObjectPtr<UGridMovementComponent> GridMovement;

	// ─── API ─────────────────────────────────────

	/**
	 * Initialiser le clone sur la grille.
	 * @param Grid - Référence à la grille
	 * @param StartPosition - Position de départ (= position de départ du joueur au round précédent)
	 */
	UFUNCTION(BlueprintCallable, Category = "Clone")
	void InitializeClone(APuzzleGrid* Grid, FIntPoint StartPosition);

	/**
	 * Exécuter une action (appelé par le PuzzleRoomManager à chaque pas).
	 * @param Action - L'action à exécuter
	 * @return true si le mouvement a démarré
	 */
	UFUNCTION(BlueprintCallable, Category = "Clone")
	bool ExecuteAction(EPuzzleAction Action);

	/** Le clone est-il en train de bouger ? */
	UFUNCTION(BlueprintPure, Category = "Clone")
	bool IsMoving() const;

protected:
	// ─── Blueprint Feedback Hooks ────────────────
	// Pour le visuel du clone (matériau translucide, particules, etc.)

	UFUNCTION(BlueprintImplementableEvent, Category = "Clone|Feedback")
	void BP_OnCloneSpawned();

	UFUNCTION(BlueprintImplementableEvent, Category = "Clone|Feedback")
	void BP_OnCloneActionExecuted(EPuzzleAction Action);

	UFUNCTION(BlueprintImplementableEvent, Category = "Clone|Feedback")
	void BP_OnCloneDespawned();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// ─── Visual Components ───────────────────────

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Clone|Components")
	TObjectPtr<USceneComponent> SceneRoot;

	/** Mesh du clone - configurez dans le Blueprint enfant (mesh translucide/fantôme) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Clone|Components")
	TObjectPtr<UStaticMeshComponent> CloneMesh;
};
