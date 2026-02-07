// GridMovementComponent.h
// Esquant - Composant de déplacement sur grille.
// Gère le mouvement case par case avec interpolation visuelle.
// Gère les échelles (Up/Down seulement sur échelle).
// Gère la gravité logique (détecte l'absence de sol et fait tomber).
// S'attache au joueur ET au clone (réutilisable).

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PuzzleTypes.h"
#include "GridMovementComponent.generated.h"

class APuzzleGrid;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnGridMoveCompleted, FIntPoint, NewPosition, EPuzzleAction, Action);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnGridPositionChanged, FIntPoint, NewPosition);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMoveStateChanged, EPlayerMoveState, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnLanded);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnFellToDeath);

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

	/** Durée de la chute par case (secondes) - plus rapide que le déplacement */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GridMovement|Config", meta = (ClampMin = "0.01", ClampMax = "2.0"))
	float FallTime = 0.08f;

	/** Courbe d'interpolation (optionnel, si null → lerp linéaire) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GridMovement|Config")
	TObjectPtr<UCurveFloat> MoveCurve;

	/** Si true, détecte automatiquement la chute via la grille (pas de sol) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GridMovement|Config")
	bool bDetectFalling = true;

	/** Si true, ce composant est pour un clone (pas d'interpolation de chute) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GridMovement|Config")
	bool bIsClone = false;

	// ─── Events ──────────────────────────────────

	/** Broadcasted quand un déplacement volontaire est terminé */
	UPROPERTY(BlueprintAssignable, Category = "GridMovement|Events")
	FOnGridMoveCompleted OnMoveCompleted;

	/** Broadcasted quand la position grille change (y compris par gravité) */
	UPROPERTY(BlueprintAssignable, Category = "GridMovement|Events")
	FOnGridPositionChanged OnGridPositionChanged;

	/** Broadcasted quand l'état de mouvement change */
	UPROPERTY(BlueprintAssignable, Category = "GridMovement|Events")
	FOnMoveStateChanged OnMoveStateChanged;

	/** Broadcasted quand le joueur atterrit après une chute */
	UPROPERTY(BlueprintAssignable, Category = "GridMovement|Events")
	FOnLanded OnLanded;

	/** Broadcasted quand le joueur tombe dans le vide (pas de sol trouvé) */
	UPROPERTY(BlueprintAssignable, Category = "GridMovement|Events")
	FOnFellToDeath OnFellToDeath;

	// ─── API ─────────────────────────────────────

	UFUNCTION(BlueprintCallable, Category = "GridMovement")
	void Initialize(APuzzleGrid* InGrid, FIntPoint StartPosition);

	UFUNCTION(BlueprintCallable, Category = "GridMovement")
	bool MoveInDirection(EPuzzleAction Direction);

	/**
	 * Déplacer instantanément à une position (utilisé pour le clone).
	 * Calcule la destination depuis la position actuelle + direction.
	 * Ne fait PAS d'interpolation, ne broadcast PAS OnMoveCompleted.
	 * @return La nouvelle position grille après le mouvement
	 */
	UFUNCTION(BlueprintCallable, Category = "GridMovement")
	FIntPoint MoveInDirectionInstant(EPuzzleAction Direction);

	UFUNCTION(BlueprintCallable, Category = "GridMovement")
	void TeleportToPosition(FIntPoint NewPosition);

	UFUNCTION(BlueprintCallable, Category = "GridMovement")
	void NotifyStartFalling();

	UFUNCTION(BlueprintCallable, Category = "GridMovement")
	void NotifyLanded();

	UFUNCTION(BlueprintCallable, Category = "GridMovement")
	void SyncGridPositionFromWorld();

	/**
	 * Vérifie si la case actuelle a un sol, sinon fait tomber le joueur.
	 * Appelé automatiquement après chaque mouvement.
	 * @return true si le joueur a dû tomber, false si stable
	 */
	UFUNCTION(BlueprintCallable, Category = "GridMovement")
	bool CheckAndApplyGravity();

	UFUNCTION(BlueprintPure, Category = "GridMovement")
	bool IsMoving() const { return MoveState == EPlayerMoveState::Moving; }

	UFUNCTION(BlueprintPure, Category = "GridMovement")
	bool IsFalling() const { return MoveState == EPlayerMoveState::Falling; }

	UFUNCTION(BlueprintPure, Category = "GridMovement")
	bool CanAcceptInput() const { return MoveState == EPlayerMoveState::Idle; }

	UFUNCTION(BlueprintPure, Category = "GridMovement")
	EPlayerMoveState GetMoveState() const { return MoveState; }

	UFUNCTION(BlueprintPure, Category = "GridMovement")
	FIntPoint GetGridPosition() const { return CurrentGridPosition; }

	UFUNCTION(BlueprintPure, Category = "GridMovement")
	APuzzleGrid* GetGrid() const { return Grid; }

	UFUNCTION(BlueprintPure, Category = "GridMovement")
	bool IsInitialized() const { return Grid != nullptr; }

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	UPROPERTY()
	TObjectPtr<APuzzleGrid> Grid;

	FIntPoint CurrentGridPosition = FIntPoint::ZeroValue;

	// ─── State ───────────────────────────────────
	EPlayerMoveState MoveState = EPlayerMoveState::Idle;

	// ─── Interpolation state ─────────────────────
	FVector MoveStartLocation = FVector::ZeroVector;
	FVector MoveEndLocation = FVector::ZeroVector;
	float MoveAlpha = 0.0f;
	EPuzzleAction CurrentMoveAction = EPuzzleAction::None;

	// ─── Falling state ───────────────────────────
	/** Position d'atterrissage pendant la chute */
	FIntPoint FallTargetPosition = FIntPoint::ZeroValue;

	void FinishMove();
	void FinishFall();

	void SetMoveState(EPlayerMoveState NewState);
	void SetGridPosition(FIntPoint NewPosition);

	bool CanMoveVertically(FIntPoint FromPosition, EPuzzleAction Direction) const;
	FIntPoint CalculateDestination(FIntPoint FromPosition, EPuzzleAction Direction) const;
};