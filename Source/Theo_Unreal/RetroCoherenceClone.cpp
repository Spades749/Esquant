// RetroCoherenceClone.cpp
// Esquant - Clone de rétro-cohérence.
// Ré-exécute les DIRECTIONS depuis sa propre position, instantanément.

#include "RetroCoherenceClone.h"
#include "GridMovementComponent.h"
#include "PuzzleGrid.h"

ARetroCoherenceClone::ARetroCoherenceClone()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	CloneMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CloneMesh"));
	CloneMesh->SetupAttachment(SceneRoot);
	CloneMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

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

	// Mouvement instantané depuis la position actuelle du clone
	GridMovement->MoveInDirectionInstant(Action);

	// Gravité logique
	GridMovement->CheckAndApplyGravity();
	if (GridMovement->IsFalling())
	{
		// Pour le clone, la chute est instantanée
		const FIntPoint LandPos = GridMovement->GetGridPosition();
		GridMovement->TeleportToPosition(LandPos);
	}

	BP_OnActionExecuted(Action);
	CurrentActionIndex++;

	return true;
}

bool ARetroCoherenceClone::IsMoving() const
{
	return GridMovement && GridMovement->IsMoving();
}

FIntPoint ARetroCoherenceClone::GetGridPosition() const
{
	return GridMovement ? GridMovement->GetGridPosition() : FIntPoint::ZeroValue;
}