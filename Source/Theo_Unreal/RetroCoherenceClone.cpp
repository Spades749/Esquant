// RetroCoherenceClone.cpp
// Esquant - Implémentation du clone de rétro-cohérence.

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
	GridMovement->bDetectFalling = false;
}

void ARetroCoherenceClone::BeginPlay()
{
	Super::BeginPlay();
}

void ARetroCoherenceClone::InitializeClone(APuzzleGrid* InGrid, FIntPoint StartPosition)
{
	if (!InGrid)
	{
		UE_LOG(LogPuzzle, Error, TEXT("RetroCoherenceClone [%s]: InitializeClone called with null grid"),
			*GetName());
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
	// Déjà géré ailleurs - cette fonction n'est plus utilisée directement
	return false;
}

bool ARetroCoherenceClone::ExecuteAction(EPuzzleAction Action, FIntPoint Destination)
{
	if (!GridMovement)
	{
		return false;
	}

	// Si l'action est None, le clone ne fait rien (il a fini ses actions)
	if (Action == EPuzzleAction::None)
	{
		if (!bHasFinishedActions)
		{
			bHasFinishedActions = true;
			OnFinishedActions.Broadcast();
			BP_OnFinishedAllActions();
			UE_LOG(LogPuzzle, Log, TEXT("RetroCoherenceClone [%s]: Finished all actions"), *GetName());
		}
		return false;
	}

	// Téléporter directement à la destination (le clone suit l'enregistrement exact)
	GridMovement->TeleportToPosition(Destination);
	BP_OnActionExecuted(Action);

	CurrentActionIndex++;

	UE_LOG(LogPuzzle, Verbose, TEXT("RetroCoherenceClone [%s]: Executed action %d -> (%d,%d)"),
		*GetName(), static_cast<int32>(Action), Destination.X, Destination.Y);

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
