// GridMovementComponent.cpp
// Esquant - Déplacement sur grille avec interpolation.
// Synchronise la GridPosition avec la position physique pour gérer la gravité.

#include "GridMovementComponent.h"
#include "PuzzleGrid.h"

// ─── Constructor ─────────────────────────────────

UGridMovementComponent::UGridMovementComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	// Tick activé pour la synchronisation physique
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

	bIsMoving = false;
	MoveAlpha = 0.0f;

	UE_LOG(LogPuzzle, Log, TEXT("GridMovement [%s]: Initialized at (%d,%d)"),
		*GetOwner()->GetName(), StartPosition.X, StartPosition.Y);
}

bool UGridMovementComponent::MoveInDirection(EPuzzleAction Direction)
{
	if (bIsMoving)
	{
		UE_LOG(LogPuzzle, Verbose, TEXT("GridMovement [%s]: MoveInDirection rejected - already moving"),
			*GetOwner()->GetName());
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
		// On fire quand même OnMoveCompleted pour que le manager sache que le "tour" est fini
		OnMoveCompleted.Broadcast(CurrentGridPosition, Direction);
		return true;
	}

	// Calculer la destination - PAS de vérification de walkability
	const FIntPoint TargetPos = Grid->GetNeighbor(CurrentGridPosition, Direction);

	// ─── Démarrer l'interpolation ────────────────
	CurrentMoveAction = Direction;
	MoveStartLocation = GetOwner()->GetActorLocation();
	MoveEndLocation = Grid->GridToWorld(TargetPos);
	
	// Garder la même hauteur Y pour le mouvement horizontal
	// La gravité s'occupera de faire tomber le personnage après
	MoveEndLocation.Z = MoveStartLocation.Z;
	if (Direction == EPuzzleAction::MoveUp || Direction == EPuzzleAction::MoveDown)
	{
		// Pour les mouvements verticaux, on utilise la hauteur de la grille
		MoveEndLocation.Z = Grid->GridToWorld(TargetPos).Z;
	}
	
	MoveAlpha = 0.0f;
	bIsMoving = true;

	// Mettre à jour la position logique immédiatement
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
	if (bIsMoving)
	{
		bIsMoving = false;
	}

	SetGridPosition(NewPosition);
	const FVector WorldPos = Grid->GridToWorld(NewPosition);
	GetOwner()->SetActorLocation(WorldPos);

	UE_LOG(LogPuzzle, Log, TEXT("GridMovement [%s]: Teleported to (%d,%d)"),
		*GetOwner()->GetName(), NewPosition.X, NewPosition.Y);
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

// ─── Tick ────────────────────────────────────────

void UGridMovementComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// Synchroniser avec la physique quand on ne bouge pas volontairement
	if (!bIsMoving && bSyncWithPhysics && Grid)
	{
		SyncGridPositionFromWorld();
	}

	if (!bIsMoving) return;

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

	bIsMoving = false;
	MoveAlpha = 0.0f;

	const EPuzzleAction CompletedAction = CurrentMoveAction;
	CurrentMoveAction = EPuzzleAction::None;

	// Notifier le manager
	OnMoveCompleted.Broadcast(CurrentGridPosition, CompletedAction);
}
