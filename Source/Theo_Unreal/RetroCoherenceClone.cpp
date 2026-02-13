// RetroCoherenceClone.cpp
// Esquant - Clone de retro-coherence.
// Supporte mouvement instantane (ExecuteAction) ET anime (ExecuteActionAnimated).

#include "RetroCoherenceClone.h"
#include "GridMovementComponent.h"
#include "PuzzleGrid.h"

ARetroCoherenceClone::ARetroCoherenceClone()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	GridMovement = CreateDefaultSubobject<UGridMovementComponent>(TEXT("GridMovement"));
	GridMovement->bIsClone = true;
	GridMovement->bDetectFalling = true;
}

void ARetroCoherenceClone::BeginPlay()
{
	Super::BeginPlay();
}

void ARetroCoherenceClone::InitializeClone(APuzzleGrid* InGrid, FIntPoint StartPosition)
{
	if (!InGrid)
	{
		UE_LOG(LogPuzzle, Error, TEXT("RetroCoherenceClone [%s]: InitializeClone called with null grid"), *GetName());
		return;
	}

	CurrentActionIndex = 0;
	bHasFinishedActions = false;

	GridMovement->Initialize(InGrid, StartPosition);
	BP_OnInitialized();

	UE_LOG(LogPuzzle, Log, TEXT("RetroCoherenceClone [%s]: Initialized at (%d,%d)"),
		*GetName(), StartPosition.X, StartPosition.Y);
}

// --- Mouvement instantane (comportement original) ---

bool ARetroCoherenceClone::ExecuteNextAction()
{
	return false;
}

bool ARetroCoherenceClone::ExecuteAction(EPuzzleAction Action, FIntPoint Destination)
{
	if (!GridMovement) return false;

	if (Action == EPuzzleAction::None)
	{
		if (!bHasFinishedActions)
		{
			bHasFinishedActions = true;
			OnFinishedActions.Broadcast();
			BP_OnFinishedAllActions();
		}
		return false;
	}

	if (Action == EPuzzleAction::Wait || Action == EPuzzleAction::Teleport)
	{
		BP_OnActionExecuted(Action);
		CurrentActionIndex++;
		return true;
	}

	GridMovement->MoveInDirectionInstant(Action);

	GridMovement->CheckAndApplyGravity();
	if (GridMovement->IsFalling())
	{
		const FIntPoint LandPos = GridMovement->GetGridPosition();
		GridMovement->TeleportToPosition(LandPos);
	}

	BP_OnActionExecuted(Action);
	CurrentActionIndex++;

	return true;
}

// --- Mouvement anime (lerp + rotation + dissolve) ---

bool ARetroCoherenceClone::ExecuteActionAnimated(EPuzzleAction Action, FIntPoint Destination)
{
	if (!GridMovement) return false;

	if (Action == EPuzzleAction::None)
	{
		if (!bHasFinishedActions)
		{
			bHasFinishedActions = true;
			OnFinishedActions.Broadcast();
			BP_OnFinishedAllActions();
		}
		return false;
	}

	// Bind le callback une seule fois
	if (!bMoveCallbackBound)
	{
		GridMovement->OnMoveCompleted.AddDynamic(this, &ARetroCoherenceClone::OnGridMoveFinished);
		bMoveCallbackBound = true;
	}

	// Appliquer le MoveTime du clone
	GridMovement->MoveTime = CloneMoveTime;

	if (Action == EPuzzleAction::Wait)
	{
		BP_OnActionExecuted(Action);
		CurrentActionIndex++;
		OnCloneMoveCompleted.Broadcast(GridMovement->GetGridPosition(), Action);
		return true;
	}

	if (Action == EPuzzleAction::Teleport)
	{
		GridMovement->TeleportToPosition(Destination);
		BP_OnActionExecuted(Action);
		CurrentActionIndex++;
		OnCloneMoveCompleted.Broadcast(Destination, Action);
		return true;
	}

	// Mouvement anime (lerp via GridMovementComponent::MoveInDirection)
	const bool bStarted = GridMovement->MoveInDirection(Action);
	if (bStarted)
	{
		BP_OnActionExecuted(Action);
		CurrentActionIndex++;
	}

	return bStarted;
}

void ARetroCoherenceClone::OnGridMoveFinished(FIntPoint NewPosition, EPuzzleAction Action)
{
	// Gravite logique apres le mouvement anime
	if (GridMovement->CheckAndApplyGravity())
	{
		// En chute - attendre FinishFall via OnMoveCompleted
		return;
	}

	OnCloneMoveCompleted.Broadcast(NewPosition, Action);
}

// --- Accessors ---

bool ARetroCoherenceClone::IsMoving() const
{
	return GridMovement && GridMovement->IsMoving();
}

FIntPoint ARetroCoherenceClone::GetGridPosition() const
{
	return GridMovement ? GridMovement->GetGridPosition() : FIntPoint::ZeroValue;
}