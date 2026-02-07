// GridMovementComponent.cpp
// Esquant - Déplacement sur grille avec interpolation.
// Gère les échelles, la gravité logique, et l'état de chute.

#include "GridMovementComponent.h"
#include "PuzzleGrid.h"

// ─── Constructor ─────────────────────────────────

UGridMovementComponent::UGridMovementComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
}

// ─── API ─────────────────────────────────────────

void UGridMovementComponent::Initialize(APuzzleGrid* InGrid, FIntPoint StartPosition)
{
	if (!InGrid)
	{
		UE_LOG(LogPuzzle, Error, TEXT("GridMovement [%s]: Initialize called with null grid"),
			*GetOwner()->GetName());
		return;
	}

	Grid = InGrid;
	CurrentGridPosition = StartPosition;

	const FVector WorldPos = Grid->GridToWorld(StartPosition);
	GetOwner()->SetActorLocation(WorldPos);

	SetMoveState(EPlayerMoveState::Idle);
	MoveAlpha = 0.0f;

	UE_LOG(LogPuzzle, Log, TEXT("GridMovement [%s]: Initialized at (%d,%d)"),
		*GetOwner()->GetName(), StartPosition.X, StartPosition.Y);
}

bool UGridMovementComponent::MoveInDirection(EPuzzleAction Direction)
{
	// Bloquer si pas Idle
	if (MoveState != EPlayerMoveState::Idle)
	{
		UE_LOG(LogPuzzle, Verbose, TEXT("GridMovement [%s]: MoveInDirection rejected - state=%d"),
			*GetOwner()->GetName(), static_cast<int32>(MoveState));
		return false;
	}

	if (!Grid)
	{
		UE_LOG(LogPuzzle, Warning, TEXT("GridMovement [%s]: MoveInDirection called without grid"),
			*GetOwner()->GetName());
		return false;
	}

	// Actions non-directionnelles (Wait, None, Teleport)
	if (Direction == EPuzzleAction::Wait || Direction == EPuzzleAction::None)
	{
		OnMoveCompleted.Broadcast(CurrentGridPosition, Direction);
		return true;
	}

	// Vérifier si mouvement vertical est autorisé (échelle requise)
	if ((Direction == EPuzzleAction::MoveUp || Direction == EPuzzleAction::MoveDown) && 
		!CanMoveVertically(CurrentGridPosition, Direction))
	{
		UE_LOG(LogPuzzle, Verbose, TEXT("GridMovement [%s]: Vertical move rejected - no ladder at (%d,%d)"),
			*GetOwner()->GetName(), CurrentGridPosition.X, CurrentGridPosition.Y);
		return false;
	}

	// Calculer la destination
	const FIntPoint TargetPos = CalculateDestination(CurrentGridPosition, Direction);

	// ─── Démarrer l'interpolation ────────────────
	CurrentMoveAction = Direction;
	MoveStartLocation = GetOwner()->GetActorLocation();
	MoveEndLocation = Grid->GridToWorld(TargetPos);
	MoveAlpha = 0.0f;

	SetMoveState(EPlayerMoveState::Moving);
	SetGridPosition(TargetPos);

	UE_LOG(LogPuzzle, Verbose, TEXT("GridMovement [%s]: Moving to (%d,%d)"),
		*GetOwner()->GetName(), TargetPos.X, TargetPos.Y);

	return true;
}

FIntPoint UGridMovementComponent::MoveInDirectionInstant(EPuzzleAction Direction)
{
	if (!Grid)
	{
		return CurrentGridPosition;
	}

	// Actions non-directionnelles → pas de mouvement
	if (Direction == EPuzzleAction::Wait || Direction == EPuzzleAction::None ||
		Direction == EPuzzleAction::Teleport)
	{
		return CurrentGridPosition;
	}

	// Vérifier si mouvement vertical est autorisé
	if ((Direction == EPuzzleAction::MoveUp || Direction == EPuzzleAction::MoveDown) && 
		!CanMoveVertically(CurrentGridPosition, Direction))
	{
		return CurrentGridPosition;
	}

	// Calculer et appliquer la destination instantanément
	const FIntPoint TargetPos = CalculateDestination(CurrentGridPosition, Direction);

	SetGridPosition(TargetPos);
	const FVector WorldPos = Grid->GridToWorld(TargetPos);
	GetOwner()->SetActorLocation(WorldPos);

	UE_LOG(LogPuzzle, Verbose, TEXT("GridMovement [%s]: Instant move to (%d,%d)"),
		*GetOwner()->GetName(), TargetPos.X, TargetPos.Y);

	return TargetPos;
}

void UGridMovementComponent::TeleportToPosition(FIntPoint NewPosition)
{
	if (!Grid)
	{
		UE_LOG(LogPuzzle, Warning, TEXT("GridMovement [%s]: TeleportToPosition called without grid"),
			*GetOwner()->GetName());
		return;
	}

	// Annuler tout mouvement en cours
	if (MoveState == EPlayerMoveState::Moving || MoveState == EPlayerMoveState::Falling)
	{
		SetMoveState(EPlayerMoveState::Idle);
	}

	SetGridPosition(NewPosition);
	const FVector WorldPos = Grid->GridToWorld(NewPosition);
	GetOwner()->SetActorLocation(WorldPos);

	UE_LOG(LogPuzzle, Log, TEXT("GridMovement [%s]: Teleported to (%d,%d)"),
		*GetOwner()->GetName(), NewPosition.X, NewPosition.Y);
}

void UGridMovementComponent::NotifyStartFalling()
{
	if (MoveState == EPlayerMoveState::Falling)
	{
		return;
	}

	if (MoveState == EPlayerMoveState::Moving)
	{
		MoveAlpha = 0.0f;
		CurrentMoveAction = EPuzzleAction::None;
	}

	SetMoveState(EPlayerMoveState::Falling);
	UE_LOG(LogPuzzle, Log, TEXT("GridMovement [%s]: Started FALLING"), *GetOwner()->GetName());
}

void UGridMovementComponent::NotifyLanded()
{
	if (MoveState != EPlayerMoveState::Falling)
	{
		return;
	}

	SyncGridPositionFromWorld();

	// Snap au centre de la cellule
	if (Grid)
	{
		const FVector SnappedPos = Grid->GridToWorld(CurrentGridPosition);
		GetOwner()->SetActorLocation(SnappedPos);
	}

	SetMoveState(EPlayerMoveState::Idle);
	OnLanded.Broadcast();

	UE_LOG(LogPuzzle, Log, TEXT("GridMovement [%s]: LANDED at (%d,%d)"),
		*GetOwner()->GetName(), CurrentGridPosition.X, CurrentGridPosition.Y);
}

bool UGridMovementComponent::CheckAndApplyGravity()
{
	if (!Grid || !bDetectFalling)
	{
		return false;
	}

	// Vérifier si la case actuelle a un sol
	if (Grid->HasGroundAt(CurrentGridPosition))
	{
		return false; // Stable, pas de chute
	}

	// Pas de sol → chercher où atterrir
	const FIntPoint LandingPos = Grid->FindLandingPosition(CurrentGridPosition);

	if (LandingPos == FIntPoint(-1, -1))
	{
		// Chute infinie → mort
		UE_LOG(LogPuzzle, Log, TEXT("GridMovement [%s]: Fell to death from (%d,%d)!"),
			*GetOwner()->GetName(), CurrentGridPosition.X, CurrentGridPosition.Y);
		OnFellToDeath.Broadcast();
		return true;
	}

	if (LandingPos == CurrentGridPosition)
	{
		return false; // Déjà au bon endroit
	}

	// Démarrer la chute visuelle vers la position d'atterrissage
	UE_LOG(LogPuzzle, Log, TEXT("GridMovement [%s]: FALLING from (%d,%d) to (%d,%d)"),
		*GetOwner()->GetName(), 
		CurrentGridPosition.X, CurrentGridPosition.Y,
		LandingPos.X, LandingPos.Y);

	FallTargetPosition = LandingPos;
	MoveStartLocation = GetOwner()->GetActorLocation();
	MoveEndLocation = Grid->GridToWorld(LandingPos);
	MoveAlpha = 0.0f;

	// Calculer la durée de chute proportionnelle à la distance
	const int32 FallDistance = CurrentGridPosition.Y - LandingPos.Y;
	// On utilise FallTime par case pour l'interpolation
	// Le MoveTime sera remplacé par FallTime * distance dans le Tick

	SetMoveState(EPlayerMoveState::Falling);
	SetGridPosition(LandingPos);

	return true;
}

void UGridMovementComponent::SyncGridPositionFromWorld()
{
	if (!Grid) return;

	const FVector CurrentWorldPos = GetOwner()->GetActorLocation();
	const FIntPoint NewGridPos = Grid->WorldToGrid(CurrentWorldPos);

	if (NewGridPos != CurrentGridPosition)
	{
		UE_LOG(LogPuzzle, Verbose, TEXT("GridMovement [%s]: Synced from physics (%d,%d) -> (%d,%d)"),
			*GetOwner()->GetName(), 
			CurrentGridPosition.X, CurrentGridPosition.Y,
			NewGridPos.X, NewGridPos.Y);

		SetGridPosition(NewGridPos);
	}
}

void UGridMovementComponent::SetGridPosition(FIntPoint NewPosition)
{
	if (NewPosition != CurrentGridPosition)
	{
		CurrentGridPosition = NewPosition;
		OnGridPositionChanged.Broadcast(CurrentGridPosition);
	}
}

void UGridMovementComponent::SetMoveState(EPlayerMoveState NewState)
{
	if (NewState != MoveState)
	{
		MoveState = NewState;
		OnMoveStateChanged.Broadcast(MoveState);
	}
}

bool UGridMovementComponent::CanMoveVertically(FIntPoint FromPosition, EPuzzleAction Direction) const
{
	if (!Grid) return false;
	return Grid->HasLadderAt(FromPosition);
}

FIntPoint UGridMovementComponent::CalculateDestination(FIntPoint FromPosition, EPuzzleAction Direction) const
{
	if (!Grid) return FromPosition;

	if (Direction == EPuzzleAction::MoveLeft || Direction == EPuzzleAction::MoveRight)
	{
		return FromPosition + APuzzleGrid::DirectionToVector(Direction);
	}

	if (Direction == EPuzzleAction::MoveUp)
	{
		return Grid->GetLadderTopDestination(FromPosition);
	}
	else if (Direction == EPuzzleAction::MoveDown)
	{
		return Grid->GetLadderBottomDestination(FromPosition);
	}

	return FromPosition;
}

// ─── Tick ────────────────────────────────────────

void UGridMovementComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// ─── Interpolation de la chute ───────────────
	if (MoveState == EPlayerMoveState::Falling)
	{
		// Calculer la durée totale de la chute
		const FVector FallVector = MoveEndLocation - MoveStartLocation;
		const float FallDistanceCells = FMath::Abs(FallVector.Z) / FMath::Max(Grid ? Grid->GetCellSize() : 200.0f, 1.0f);
		const float TotalFallTime = FMath::Max(FallTime * FallDistanceCells, 0.01f);

		MoveAlpha += DeltaTime / TotalFallTime;

		if (MoveAlpha >= 1.0f)
		{
			FinishFall();
			return;
		}

		// Accélération de la chute (ease in)
		const float CurvedAlpha = MoveAlpha * MoveAlpha;
		const FVector NewLocation = FMath::Lerp(MoveStartLocation, MoveEndLocation, CurvedAlpha);
		GetOwner()->SetActorLocation(NewLocation);

		return;
	}

	// ─── Interpolation du mouvement normal ───────
	if (MoveState != EPlayerMoveState::Moving) return;

	MoveAlpha += DeltaTime / FMath::Max(MoveTime, 0.01f);

	if (MoveAlpha >= 1.0f)
	{
		FinishMove();
		return;
	}

	float CurvedAlpha;
	if (MoveCurve)
	{
		CurvedAlpha = MoveCurve->GetFloatValue(MoveAlpha);
	}
	else
	{
		CurvedAlpha = FMath::SmoothStep(0.0f, 1.0f, MoveAlpha);
	}

	const FVector NewLocation = FMath::Lerp(MoveStartLocation, MoveEndLocation, CurvedAlpha);
	GetOwner()->SetActorLocation(NewLocation);
}

// ─── Internal ────────────────────────────────────

void UGridMovementComponent::FinishMove()
{
	GetOwner()->SetActorLocation(MoveEndLocation);

	MoveAlpha = 0.0f;

	const EPuzzleAction CompletedAction = CurrentMoveAction;
	CurrentMoveAction = EPuzzleAction::None;

	// Vérifier la gravité AVANT de passer en Idle
	// Si on tombe, on ne broadcast pas OnMoveCompleted maintenant,
	// on le fera quand on atterrira (dans FinishFall)
	if (bDetectFalling && CheckAndApplyGravity())
	{
		// On est en chute — stocker l'action pour la broadcaster après l'atterrissage
		CurrentMoveAction = CompletedAction;
		return;
	}

	SetMoveState(EPlayerMoveState::Idle);

	// Notifier le manager
	OnMoveCompleted.Broadcast(CurrentGridPosition, CompletedAction);
}

void UGridMovementComponent::FinishFall()
{
	GetOwner()->SetActorLocation(MoveEndLocation);

	MoveAlpha = 0.0f;
	SetMoveState(EPlayerMoveState::Idle);
	OnLanded.Broadcast();

	const EPuzzleAction CompletedAction = CurrentMoveAction;
	CurrentMoveAction = EPuzzleAction::None;

	UE_LOG(LogPuzzle, Log, TEXT("GridMovement [%s]: LANDED at (%d,%d)"),
		*GetOwner()->GetName(), CurrentGridPosition.X, CurrentGridPosition.Y);

	// Broadcaster OnMoveCompleted maintenant qu'on a atterri
	OnMoveCompleted.Broadcast(CurrentGridPosition, CompletedAction);
}