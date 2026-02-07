// RetroCoherenceClone.cpp
// Esquant - Implémentation du clone de rétro-cohérence.
// Le clone ré-exécute les DIRECTIONS depuis sa propre position,
// de manière instantanée (pas d'interpolation). La gravité logique
// s'applique aussi au clone.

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
	// Le clone utilise aussi la détection de gravité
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
	return false;
}

bool ARetroCoherenceClone::ExecuteAction(EPuzzleAction Action, FIntPoint Destination)
{
	if (!GridMovement)
	{
		return false;
	}

	// Si l'action est None, le clone ne fait rien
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

	// Wait/Teleport → pas de mouvement physique
	if (Action == EPuzzleAction::Wait || Action == EPuzzleAction::Teleport)
	{
		BP_OnActionExecuted(Action);
		CurrentActionIndex++;
		return true;
	}

	// Exécuter le mouvement INSTANTANÉMENT depuis la position actuelle du clone.
	// Utilise MoveInDirectionInstant qui calcule la destination depuis 
	// la position actuelle du clone (pas la destination enregistrée du joueur).
	GridMovement->MoveInDirectionInstant(Action);

	// Appliquer la gravité logique au clone aussi
	GridMovement->CheckAndApplyGravity();
	// Pour le clone, la chute est instantanée — snap direct à la destination
	if (GridMovement->IsFalling())
	{
		// Forcer la fin de la chute instantanément pour le clone
		const FIntPoint LandPos = GridMovement->GetGridPosition();
		GridMovement->TeleportToPosition(LandPos);
	}

	BP_OnActionExecuted(Action);
	CurrentActionIndex++;

	UE_LOG(LogPuzzle, Verbose, TEXT("RetroCoherenceClone [%s]: Executed action %d -> (%d,%d)"),
		*GetName(), static_cast<int32>(Action), 
		GridMovement->GetGridPosition().X, GridMovement->GetGridPosition().Y);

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