// GridMovementComponent.h
// Esquant - Composant de déplacement sur grille.
// Gère le mouvement case par case avec interpolation visuelle.
// Gère les échelles (Up/Down seulement sur échelle).
// Gère l'état de chute (bloque les inputs pendant la chute).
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

	/** Si true, détecte automatiquement la chute via collision */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GridMovement|Config")
	bool bDetectFalling = true;

	/** Si true, ce composant est pour un clone (pas de détection de chute automatique) */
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

	// ─── API ─────────────────────────────────────

	/**
	 * Initialiser le composant avec une grille et une position de départ.
	 * Téléporte l'acteur au centre de la cellule.
	 */
	UFUNCTION(BlueprintCallable, Category = "GridMovement")
	void Initialize(APuzzleGrid* InGrid, FIntPoint StartPosition);

	/**
	 * Tenter un déplacement dans une direction.
	 * - Left/Right : toujours autorisé
	 * - Up/Down : seulement sur échelle
	 * - Bloqué si en chute
	 * @return true si le mouvement a démarré, false sinon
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
	 * Notifier que le joueur est en train de tomber (appelé par le système de physique).
	 */
	UFUNCTION(BlueprintCallable, Category = "GridMovement")
	void NotifyStartFalling();

	/**
	 * Notifier que le joueur a atterri (collision détectée).
	 */
	UFUNCTION(BlueprintCallable, Category = "GridMovement")
	void NotifyLanded();

	/**
	 * Forcer la mise à jour de la GridPosition depuis la position monde actuelle.
	 */
	UFUNCTION(BlueprintCallable, Category = "GridMovement")
	void SyncGridPositionFromWorld();

	/** L'acteur est-il en train de se déplacer (interpolation en cours) ? */
	UFUNCTION(BlueprintPure, Category = "GridMovement")
	bool IsMoving() const { return MoveState == EPlayerMoveState::Moving; }

	/** L'acteur est-il en train de tomber ? */
	UFUNCTION(BlueprintPure, Category = "GridMovement")
	bool IsFalling() const { return MoveState == EPlayerMoveState::Falling; }

	/** Peut-on accepter un input de mouvement ? */
	UFUNCTION(BlueprintPure, Category = "GridMovement")
	bool CanAcceptInput() const { return MoveState == EPlayerMoveState::Idle; }

	/** État actuel du mouvement */
	UFUNCTION(BlueprintPure, Category = "GridMovement")
	EPlayerMoveState GetMoveState() const { return MoveState; }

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

	// ─── State ───────────────────────────────────
	EPlayerMoveState MoveState = EPlayerMoveState::Idle;

	// ─── Interpolation state ─────────────────────
	FVector MoveStartLocation = FVector::ZeroVector;
	FVector MoveEndLocation = FVector::ZeroVector;
	float MoveAlpha = 0.0f;
	EPuzzleAction CurrentMoveAction = EPuzzleAction::None;

	/** Terminer le mouvement en cours */
	void FinishMove();

	/** Changer l'état de mouvement */
	void SetMoveState(EPlayerMoveState NewState);

	/** Mettre à jour la position grille et notifier si changement */
	void SetGridPosition(FIntPoint NewPosition);

	/** Vérifie si un mouvement vertical est valide (échelle) */
	bool CanMoveVertically(FIntPoint FromPosition, EPuzzleAction Direction) const;

	/** Calcule la destination pour un mouvement */
	FIntPoint CalculateDestination(FIntPoint FromPosition, EPuzzleAction Direction) const;
};
