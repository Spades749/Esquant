// GridMovementComponent.cpp
// Esquant - Deplacement sur grille avec interpolation, gravite logique,
// rotation smooth et effet de dissolution quantique.

#include "GridMovementComponent.h"
#include "PuzzleGrid.h"
#include "DissolveEffectComponent.h"

UGridMovementComponent::UGridMovementComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
}

// --- Initialize ---

void UGridMovementComponent::Initialize(APuzzleGrid* InGrid, FIntPoint StartPosition)
{
	if (!InGrid)
	{
		UE_LOG(LogPuzzle, Error, TEXT("GridMovement [%s]: Initialize called with null grid"), *GetOwner()->GetName());
		return;
	}

	Grid = InGrid;
	CurrentGridPosition = StartPosition;

	const FVector WorldPos = Grid->GridToWorld(StartPosition);
	GetOwner()->SetActorLocation(WorldPos);

	SetMoveState(EPlayerMoveState::Idle);
	MoveAlpha = 0.0f;
	GridMoveSpeed = 0.0f;

	// Trouver et initialiser le DissolveEffectComponent (optionnel)
	DissolveEffect = GetOwner()->FindComponentByClass<UDissolveEffectComponent>();
	if (DissolveEffect)
	{
		DissolveEffect->InitializeMaterials();
	}

	UE_LOG(LogPuzzle, Log, TEXT("GridMovement [%s]: Initialized at (%d,%d)%s"),
		*GetOwner()->GetName(), StartPosition.X, StartPosition.Y,
		DissolveEffect ? TEXT(" [Dissolve OK]") : TEXT(" [No Dissolve]"));
}

// --- Movement ---

bool UGridMovementComponent::MoveInDirection(EPuzzleAction Direction)
{
	if (MoveState != EPlayerMoveState::Idle)
	{
		UE_LOG(LogPuzzle, Verbose, TEXT("GridMovement [%s]: MoveInDirection rejected - state=%d"),
			*GetOwner()->GetName(), static_cast<int32>(MoveState));
		return false;
	}

	if (!Grid) return false;

	if (Direction == EPuzzleAction::Wait || Direction == EPuzzleAction::None)
	{
		OnMoveCompleted.Broadcast(CurrentGridPosition, Direction);
		return true;
	}

	if ((Direction == EPuzzleAction::MoveUp || Direction == EPuzzleAction::MoveDown) &&
		!CanMoveVertically(CurrentGridPosition, Direction))
	{
		return false;
	}

	const FIntPoint TargetPos = CalculateDestination(CurrentGridPosition, Direction);

	CurrentMoveAction = Direction;
	MoveStartLocation = GetOwner()->GetActorLocation();
	MoveEndLocation = Grid->GridToWorld(TargetPos);
	MoveAlpha = 0.0f;

	// Mettre a jour la rotation cible
	TargetRotation = GetRotationForDirection(Direction);
	if (!bEnableSmoothRotation)
	{
		GetOwner()->SetActorRotation(TargetRotation);
	}

	SetMoveState(EPlayerMoveState::Moving);
	SetGridPosition(TargetPos);

	return true;
}

FIntPoint UGridMovementComponent::MoveInDirectionInstant(EPuzzleAction Direction)
{
	if (!Grid) return CurrentGridPosition;

	if (Direction == EPuzzleAction::Wait || Direction == EPuzzleAction::None ||
		Direction == EPuzzleAction::Teleport)
	{
		return CurrentGridPosition;
	}

	if ((Direction == EPuzzleAction::MoveUp || Direction == EPuzzleAction::MoveDown) &&
		!CanMoveVertically(CurrentGridPosition, Direction))
	{
		return CurrentGridPosition;
	}

	const FIntPoint TargetPos = CalculateDestination(CurrentGridPosition, Direction);
	SetGridPosition(TargetPos);
	const FVector WorldPos = Grid->GridToWorld(TargetPos);
	GetOwner()->SetActorLocation(WorldPos);

	// Snap rotation immediatement pour les mouvements instantanes
	TargetRotation = GetRotationForDirection(Direction);
	GetOwner()->SetActorRotation(TargetRotation);

	return TargetPos;
}

void UGridMovementComponent::TeleportToPosition(FIntPoint NewPosition)
{
	if (!Grid) return;

	if (MoveState == EPlayerMoveState::Moving || MoveState == EPlayerMoveState::Falling)
	{
		SetMoveState(EPlayerMoveState::Idle);
		GridMoveSpeed = 0.0f;

		// Reset la dissolution en cas de teleportation pendant un mouvement
		if (DissolveEffect)
		{
			DissolveEffect->ResetDissolve();
		}
	}

	SetGridPosition(NewPosition);
	const FVector WorldPos = Grid->GridToWorld(NewPosition);
	GetOwner()->SetActorLocation(WorldPos);
}

// --- Falling ---

void UGridMovementComponent::NotifyStartFalling()
{
	if (MoveState == EPlayerMoveState::Falling) return;
	if (MoveState == EPlayerMoveState::Moving)
	{
		MoveAlpha = 0.0f;
		CurrentMoveAction = EPuzzleAction::None;
		GridMoveSpeed = 0.0f;

		if (DissolveEffect)
		{
			DissolveEffect->ResetDissolve();
		}
	}
	SetMoveState(EPlayerMoveState::Falling);
}

void UGridMovementComponent::NotifyLanded()
{
	if (MoveState != EPlayerMoveState::Falling) return;
	SyncGridPositionFromWorld();
	if (Grid)
	{
		const FVector SnappedPos = Grid->GridToWorld(CurrentGridPosition);
		GetOwner()->SetActorLocation(SnappedPos);
	}
	SetMoveState(EPlayerMoveState::Idle);
	GridMoveSpeed = 0.0f;
	OnLanded.Broadcast();
}

bool UGridMovementComponent::CheckAndApplyGravity()
{
	if (!Grid || !bDetectFalling) return false;

	if (Grid->HasGroundAt(CurrentGridPosition)) return false;

	const FIntPoint LandingPos = Grid->FindLandingPosition(CurrentGridPosition);

	if (LandingPos == FIntPoint(-1, -1))
	{
		UE_LOG(LogPuzzle, Log, TEXT("GridMovement [%s]: Fell to death from (%d,%d)!"),
			*GetOwner()->GetName(), CurrentGridPosition.X, CurrentGridPosition.Y);
		OnFellToDeath.Broadcast();
		return true;
	}

	if (LandingPos == CurrentGridPosition) return false;

	UE_LOG(LogPuzzle, Log, TEXT("GridMovement [%s]: FALLING from (%d,%d) to (%d,%d)"),
		*GetOwner()->GetName(), CurrentGridPosition.X, CurrentGridPosition.Y,
		LandingPos.X, LandingPos.Y);

	FallTargetPosition = LandingPos;
	MoveStartLocation = GetOwner()->GetActorLocation();
	MoveEndLocation = Grid->GridToWorld(LandingPos);
	MoveAlpha = 0.0f;

	SetMoveState(EPlayerMoveState::Falling);
	SetGridPosition(LandingPos);

	return true;
}

// --- Sync & State ---

void UGridMovementComponent::SyncGridPositionFromWorld()
{
	if (!Grid) return;
	const FVector CurrentWorldPos = GetOwner()->GetActorLocation();
	const FIntPoint NewGridPos = Grid->WorldToGrid(CurrentWorldPos);
	if (NewGridPos != CurrentGridPosition)
	{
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

// --- Rotation ---

FRotator UGridMovementComponent::GetRotationForDirection(EPuzzleAction Direction) const
{
	// Convention side-view : droite = Yaw 0, gauche = Yaw 180
	// Up/Down ne changent pas le Yaw (on garde la derniere direction)
	switch (Direction)
	{
	case EPuzzleAction::MoveRight:
		return FRotator(0.0f, 0.0f, 0.0f);
	case EPuzzleAction::MoveLeft:
		return FRotator(0.0f, 180.0f, 0.0f);
	default:
		return TargetRotation;
	}
}

void UGridMovementComponent::UpdateRotation(float DeltaTime)
{
	if (!bEnableSmoothRotation) return;

	AActor* Owner = GetOwner();
	if (!Owner) return;

	const FRotator CurrentRot = Owner->GetActorRotation();

	// Si deja a la rotation cible, ne rien faire
	if (CurrentRot.Equals(TargetRotation, 0.5f)) return;

	// RInterpTo gere le shortest path automatiquement
	const FRotator NewRot = FMath::RInterpTo(
		CurrentRot,
		TargetRotation,
		DeltaTime,
		RotationSpeed / 90.0f
	);

	Owner->SetActorRotation(NewRot);
}

// --- Vertical Movement Helpers ---

bool UGridMovementComponent::CanMoveVertically(FIntPoint FromPosition, EPuzzleAction Direction) const
{
	if (!Grid) return false;
	return Grid->HasLadderAt(FromPosition);
}

FIntPoint UGridMovementComponent::CalculateDestination(FIntPoint FromPosition, EPuzzleAction Direction) const
{
	if (!Grid) return FromPosition;

	if (Direction == EPuzzleAction::MoveLeft || Direction == EPuzzleAction::MoveRight)
		return FromPosition + APuzzleGrid::DirectionToVector(Direction);

	if (Direction == EPuzzleAction::MoveUp)
		return Grid->GetLadderTopDestination(FromPosition);
	else if (Direction == EPuzzleAction::MoveDown)
		return Grid->GetLadderBottomDestination(FromPosition);

	return FromPosition;
}

// --- Tick ---

void UGridMovementComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// Toujours mettre a jour la rotation (meme en Idle, pour finir une rotation en cours)
	UpdateRotation(DeltaTime);

	// Interpolation de la chute
	if (MoveState == EPlayerMoveState::Falling)
	{
		const float FallDistanceCells = FMath::Abs((MoveEndLocation - MoveStartLocation).Z) / FMath::Max(Grid ? Grid->GetCellSize() : 200.0f, 1.0f);
		const float TotalFallTime = FMath::Max(FallTime * FallDistanceCells, 0.01f);

		MoveAlpha += DeltaTime / TotalFallTime;
		if (MoveAlpha >= 1.0f) { FinishFall(); return; }

		const float CurvedAlpha = MoveAlpha * MoveAlpha; // Acceleration
		const FVector NewLocation = FMath::Lerp(MoveStartLocation, MoveEndLocation, CurvedAlpha);
		GetOwner()->SetActorLocation(NewLocation);
		return;
	}

	// Interpolation du mouvement normal
	if (MoveState != EPlayerMoveState::Moving) return;

	MoveAlpha += DeltaTime / FMath::Max(MoveTime, 0.01f);
	if (MoveAlpha >= 1.0f) { FinishMove(); return; }

	float CurvedAlpha;
	if (MoveCurve) { CurvedAlpha = MoveCurve->GetFloatValue(MoveAlpha); }
	else { CurvedAlpha = FMath::SmoothStep(0.0f, 1.0f, MoveAlpha); }

	const FVector NewLocation = FMath::Lerp(MoveStartLocation, MoveEndLocation, CurvedAlpha);
	GetOwner()->SetActorLocation(NewLocation);

	// Mettre a jour l'effet de dissolution
	if (DissolveEffect)
	{
		DissolveEffect->UpdateDissolve(MoveAlpha);
	}

	// Calculer la vitesse pour l'ABP
	GridMoveSpeed = FVector::Dist(MoveStartLocation, MoveEndLocation) / FMath::Max(MoveTime, 0.01f);
}

// --- Finish ---

void UGridMovementComponent::FinishMove()
{
	GetOwner()->SetActorLocation(MoveEndLocation);
	MoveAlpha = 0.0f;
	GridMoveSpeed = 0.0f;

	// Reset la dissolution
	if (DissolveEffect)
	{
		DissolveEffect->ResetDissolve();
	}

	const EPuzzleAction CompletedAction = CurrentMoveAction;
	CurrentMoveAction = EPuzzleAction::None;

	// Verifier la gravite AVANT de passer en Idle
	if (bDetectFalling && CheckAndApplyGravity())
	{
		CurrentMoveAction = CompletedAction;
		return; // En chute - OnMoveCompleted sera broadcaste dans FinishFall
	}

	SetMoveState(EPlayerMoveState::Idle);
	OnMoveCompleted.Broadcast(CurrentGridPosition, CompletedAction);
}

void UGridMovementComponent::FinishFall()
{
	GetOwner()->SetActorLocation(MoveEndLocation);
	MoveAlpha = 0.0f;
	GridMoveSpeed = 0.0f;
	SetMoveState(EPlayerMoveState::Idle);
	OnLanded.Broadcast();

	const EPuzzleAction CompletedAction = CurrentMoveAction;
	CurrentMoveAction = EPuzzleAction::None;

	UE_LOG(LogPuzzle, Log, TEXT("GridMovement [%s]: LANDED at (%d,%d)"),
		*GetOwner()->GetName(), CurrentGridPosition.X, CurrentGridPosition.Y);

	OnMoveCompleted.Broadcast(CurrentGridPosition, CompletedAction);
}