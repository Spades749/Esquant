// GridMovementComponent.h
// Esquant - Composant de deplacement sur grille.
// Gere le mouvement case par case avec interpolation visuelle.
// Gere les echelles (Up/Down seulement sur echelle).
// Gere la gravite logique (detecte l'absence de sol et fait tomber).
// Gere la rotation smooth interpolee vers la direction de deplacement.
// Pilote l'effet de dissolution quantique pendant le mouvement.
// S'attache au joueur ET au clone (reutilisable).

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PuzzleTypes.h"
#include "GridMovementComponent.generated.h"

class APuzzleGrid;
class UDissolveEffectComponent;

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

	// --- Movement Config ---

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GridMovement|Config", meta = (ClampMin = "0.01", ClampMax = "2.0"))
	float MoveTime = 0.15f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GridMovement|Config", meta = (ClampMin = "0.01", ClampMax = "2.0"))
	float FallTime = 0.08f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GridMovement|Config")
	TObjectPtr<UCurveFloat> MoveCurve;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GridMovement|Config")
	bool bDetectFalling = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GridMovement|Config")
	bool bIsClone = false;

	// --- Rotation Config ---

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GridMovement|Rotation", meta = (ClampMin = "90.0", ClampMax = "1440.0"))
	float RotationSpeed = 540.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GridMovement|Rotation")
	bool bEnableSmoothRotation = true;

	UPROPERTY(BlueprintReadOnly, Category = "GridMovement|Rotation")
	FRotator TargetRotation = FRotator::ZeroRotator;

	// --- Animation / VFX ---

	UPROPERTY(BlueprintReadOnly, Category = "GridMovement|VFX")
	TObjectPtr<UDissolveEffectComponent> DissolveEffect;

	UPROPERTY(BlueprintReadOnly, Category = "GridMovement|Animation")
	float GridMoveSpeed = 0.0f;

	// --- Events ---

	UPROPERTY(BlueprintAssignable, Category = "GridMovement|Events")
	FOnGridMoveCompleted OnMoveCompleted;

	UPROPERTY(BlueprintAssignable, Category = "GridMovement|Events")
	FOnGridPositionChanged OnGridPositionChanged;

	UPROPERTY(BlueprintAssignable, Category = "GridMovement|Events")
	FOnMoveStateChanged OnMoveStateChanged;

	UPROPERTY(BlueprintAssignable, Category = "GridMovement|Events")
	FOnLanded OnLanded;

	UPROPERTY(BlueprintAssignable, Category = "GridMovement|Events")
	FOnFellToDeath OnFellToDeath;

	// --- API ---

	UFUNCTION(BlueprintCallable, Category = "GridMovement")
	void Initialize(APuzzleGrid* InGrid, FIntPoint StartPosition);

	UFUNCTION(BlueprintCallable, Category = "GridMovement")
	bool MoveInDirection(EPuzzleAction Direction);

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
	EPlayerMoveState MoveState = EPlayerMoveState::Idle;

	FVector MoveStartLocation = FVector::ZeroVector;
	FVector MoveEndLocation = FVector::ZeroVector;
	float MoveAlpha = 0.0f;
	EPuzzleAction CurrentMoveAction = EPuzzleAction::None;
	FIntPoint FallTargetPosition = FIntPoint::ZeroValue;

	void FinishMove();
	void FinishFall();
	void SetMoveState(EPlayerMoveState NewState);
	void SetGridPosition(FIntPoint NewPosition);
	bool CanMoveVertically(FIntPoint FromPosition, EPuzzleAction Direction) const;
	FIntPoint CalculateDestination(FIntPoint FromPosition, EPuzzleAction Direction) const;

	void UpdateRotation(float DeltaTime);
	FRotator GetRotationForDirection(EPuzzleAction Direction) const;
};