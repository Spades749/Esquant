// GridMovementComponent.cpp
// Esquant - Déplacement sur grille avec interpolation.
// Gère les échelles et l'état de chute.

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

	// Snap l'acteur au centre de la cellule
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

	// Actions non-directionnelles (Wait, None, Teleport) → pas de mouvement physique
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
		// On ne fait rien, le mouvement est simplement ignoré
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

void UGridMovementComponent::TeleportToPosition(FIntPoint NewPosition)
{
	if (!Grid)
	{
		UE_LOG(LogPuzzle, Warning, TEXT("GridMovement [%s]: TeleportToPosition called without grid"),
			*GetOwner()->GetName());
		return;
	}

	// Annuler tout mouvement en cours
	if (MoveState == EPlayerMoveState::Moving)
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
		return; // Déjà en chute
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

	// Synchroniser la position grille avec la position physique
	SyncGridPositionFromWorld();

	SetMoveState(EPlayerMoveState::Idle);
	OnLanded.Broadcast();

	UE_LOG(LogPuzzle, Log, TEXT("GridMovement [%s]: LANDED at (%d,%d)"),
		*GetOwner()->GetName(), CurrentGridPosition.X, CurrentGridPosition.Y);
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

	// Doit être sur une échelle pour monter/descendre
	return Grid->HasLadderAt(FromPosition);
}

FIntPoint UGridMovementComponent::CalculateDestination(FIntPoint FromPosition, EPuzzleAction Direction) const
{
	if (!Grid) return FromPosition;

	// Mouvement horizontal : une seule case
	if (Direction == EPuzzleAction::MoveLeft || Direction == EPuzzleAction::MoveRight)
	{
		return FromPosition + APuzzleGrid::DirectionToVector(Direction);
	}

	// Mouvement vertical sur échelle : monte/descend toute la colonne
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

	// Synchroniser pendant la chute (pour les clones aussi)
	if (MoveState == EPlayerMoveState::Falling && !bIsClone)
	{
		SyncGridPositionFromWorld();
	}

	// Gérer l'interpolation du mouvement
	if (MoveState != EPlayerMoveState::Moving) return;

	// Avancer l'alpha
	MoveAlpha += DeltaTime / FMath::Max(MoveTime, 0.01f);

	if (MoveAlpha >= 1.0f)
	{
		FinishMove();
		return;
	}

	// Interpolation (courbe custom ou EaseInOut par défaut)
	float CurvedAlpha;
	if (MoveCurve)
	{
		CurvedAlpha = MoveCurve->GetFloatValue(MoveAlpha);
	}
	else
	{
		// Smooth step (ease in/out)
		CurvedAlpha = FMath::SmoothStep(0.0f, 1.0f, MoveAlpha);
	}

	const FVector NewLocation = FMath::Lerp(MoveStartLocation, MoveEndLocation, CurvedAlpha);
	GetOwner()->SetActorLocation(NewLocation);
}

// ─── Internal ────────────────────────────────────

void UGridMovementComponent::FinishMove()
{
	// Snap à la position finale (éviter les erreurs de floating point)
	GetOwner()->SetActorLocation(MoveEndLocation);

	MoveAlpha = 0.0f;
	SetMoveState(EPlayerMoveState::Idle);

	const EPuzzleAction CompletedAction = CurrentMoveAction;
	CurrentMoveAction = EPuzzleAction::None;

	// Notifier le manager
	OnMoveCompleted.Broadcast(CurrentGridPosition, CompletedAction);
}
