// GridMovementComponent.cpp
// Esquant - Déplacement sur grille avec interpolation.
// Le Tick ne tourne QUE pendant un mouvement (optimisation).

#include "GridMovementComponent.h"
#include "PuzzleGrid.h"

// ─── Constructor ─────────────────────────────────

UGridMovementComponent::UGridMovementComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	// Tick désactivé par défaut, activé uniquement pendant le mouvement
	PrimaryComponentTick.bStartWithTickEnabled = false;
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

	// Calculer la destination via la grille (gère walkability + limites)
	const FIntPoint TargetPos = Grid->GetNeighbor(CurrentGridPosition, Direction);

	if (TargetPos == CurrentGridPosition)
	{
		// Mouvement bloqué (mur ou hors-limites) → on finit le tour quand même
		UE_LOG(LogPuzzle, Verbose, TEXT("GridMovement [%s]: Move blocked at (%d,%d) direction %d"),
			*GetOwner()->GetName(), CurrentGridPosition.X, CurrentGridPosition.Y, static_cast<int32>(Direction));
		OnMoveCompleted.Broadcast(CurrentGridPosition, Direction);
		return true;
	}

	// ─── Démarrer l'interpolation ────────────────
	CurrentMoveAction = Direction;
	MoveStartLocation = GetOwner()->GetActorLocation();
	MoveEndLocation = Grid->GridToWorld(TargetPos);
	MoveAlpha = 0.0f;
	bIsMoving = true;

	// Mettre à jour la position logique immédiatement (pour les checks du manager)
	CurrentGridPosition = TargetPos;

	// Activer le tick pour l'interpolation
	SetComponentTickEnabled(true);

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
		SetComponentTickEnabled(false);
	}

	CurrentGridPosition = NewPosition;
	const FVector WorldPos = Grid->GridToWorld(NewPosition);
	GetOwner()->SetActorLocation(WorldPos);

	UE_LOG(LogPuzzle, Log, TEXT("GridMovement [%s]: Teleported to (%d,%d)"),
		*GetOwner()->GetName(), NewPosition.X, NewPosition.Y);
	
}

// ─── Tick (interpolation) ────────────────────────

void UGridMovementComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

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

	// Désactiver le tick jusqu'au prochain mouvement
	SetComponentTickEnabled(false);

	const EPuzzleAction CompletedAction = CurrentMoveAction;
	CurrentMoveAction = EPuzzleAction::None;

	// Notifier le manager
	OnMoveCompleted.Broadcast(CurrentGridPosition, CompletedAction);
}
