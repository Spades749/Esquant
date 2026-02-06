// GridMovementComponent.h
// Esquant - Composant de déplacement sur grille.
// Gère le mouvement case par case avec interpolation visuelle.
// Synchronise la GridPosition avec la position physique (gravité).
// S'attache au joueur ET au clone (réutilisable).

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PuzzleTypes.h"
#include "GridMovementComponent.generated.h"

class APuzzleGrid;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnGridMoveCompleted, FIntPoint, NewPosition, EPuzzleAction, Action);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnGridPositionChanged, FIntPoint, NewPosition);

UCLASS(ClassGroup = (Puzzle), meta = (BlueprintSpawnableComponent))
class THEO_UNREAL_API UGridMovementComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UGridMovementComponent();

	// ─── Configuration ───────────────────────────

	/** Durée du déplacement d'une case à l'autre (secondes) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GridMovement|Config", meta = (ClampMin = "0.01", ClampMax = "2.0"))
	float MoveTime = 0.15f;

	/** Courbe d'interpolation (optionnel, si null → lerp linéaire) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GridMovement|Config")
	TObjectPtr<UCurveFloat> MoveCurve;

	/** Si true, synchronise automatiquement la GridPosition avec la position physique (pour la gravité) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GridMovement|Config")
	bool bSyncWithPhysics = true;

	// ─── Events ──────────────────────────────────

	/** Broadcasted quand un déplacement volontaire est terminé */
	UPROPERTY(BlueprintAssignable, Category = "GridMovement|Events")
	FOnGridMoveCompleted OnMoveCompleted;

	/** Broadcasted quand la position grille change (y compris par gravité) */
	UPROPERTY(BlueprintAssignable, Category = "GridMovement|Events")
	FOnGridPositionChanged OnGridPositionChanged;

	// ─── API ─────────────────────────────────────

	/**
	 * Initialiser le composant avec une grille et une position de départ.
	 * Téléporte l'acteur au centre de la cellule.
	 */
	UFUNCTION(BlueprintCallable, Category = "GridMovement")
	void Initialize(APuzzleGrid* InGrid, FIntPoint StartPosition);

	/**
	 * Tenter un déplacement dans une direction.
	 * Le mouvement est TOUJOURS autorisé (pas de WalkableCells).
	 * @return true si le mouvement a démarré, false si déjà en mouvement
	 */
	UFUNCTION(BlueprintCallable, Category = "GridMovement")
	bool MoveInDirection(EPuzzleAction Direction);

	/**
	 * Téléporter instantanément l'acteur à une position grille.
	 * Ne déclenche PAS OnMoveCompleted. Utilisé par les portails.
	 */
	UFUNCTION(BlueprintCallable, Category = "GridMovement")
	void TeleportToPosition(FIntPoint NewPosition);

	/**
	 * Forcer la mise à jour de la GridPosition depuis la position monde actuelle.
	 * Appelé automatiquement si bSyncWithPhysics est true.
	 */
	UFUNCTION(BlueprintCallable, Category = "GridMovement")
	void SyncGridPositionFromWorld();

	/** L'acteur est-il en train de se déplacer (interpolation en cours) ? */
	UFUNCTION(BlueprintPure, Category = "GridMovement")
	bool IsMoving() const { return bIsMoving; }

	/** Position actuelle sur la grille */
	UFUNCTION(BlueprintPure, Category = "GridMovement")
	FIntPoint GetGridPosition() const { return CurrentGridPosition; }

	/** Référence à la grille */
	UFUNCTION(BlueprintPure, Category = "GridMovement")
	APuzzleGrid* GetGrid() const { return Grid; }

	/** Est-ce que le composant a été initialisé ? */
	UFUNCTION(BlueprintPure, Category = "GridMovement")
	bool IsInitialized() const { return Grid != nullptr; }

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	UPROPERTY()
	TObjectPtr<APuzzleGrid> Grid;

	FIntPoint CurrentGridPosition = FIntPoint::ZeroValue;

	// ─── Interpolation state ─────────────────────
	bool bIsMoving = false;
	FVector MoveStartLocation = FVector::ZeroVector;
	FVector MoveEndLocation = FVector::ZeroVector;
	float MoveAlpha = 0.0f;
	EPuzzleAction CurrentMoveAction = EPuzzleAction::None;

	/** Terminer le mouvement en cours */
	void FinishMove();

	/** Mettre à jour la position grille et notifier si changement */
	void SetGridPosition(FIntPoint NewPosition);
};
