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
	// Le clone ne se synchronise pas avec la physique (il suit son enregistrement)
	GridMovement->bSyncWithPhysics = false;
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

	GridMovement->Initialize(InGrid, StartPosition);
	BP_OnInitialized();

	UE_LOG(LogPuzzle, Log, TEXT("RetroCoherenceClone [%s]: Initialized at (%d,%d)"),
		*GetName(), StartPosition.X, StartPosition.Y);
}

bool ARetroCoherenceClone::ExecuteAction(EPuzzleAction Action)
{
	if (!GridMovement)
	{
		return false;
	}

	const bool bSuccess = GridMovement->MoveInDirection(Action);
	
	if (bSuccess)
	{
		BP_OnActionExecuted(Action);
	}

	return bSuccess;
}

bool ARetroCoherenceClone::IsMoving() const
{
	return GridMovement && GridMovement->IsMoving();
}

FIntPoint ARetroCoherenceClone::GetGridPosition() const
{
	return GridMovement ? GridMovement->GetGridPosition() : FIntPoint::ZeroValue;
}
