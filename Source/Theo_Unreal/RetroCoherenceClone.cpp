// RetroCoherenceClone.cpp
// Esquant - Le clone du joueur passé.
// Délègue le mouvement au GridMovementComponent.
// Le PuzzleRoomManager l'alimente action par action.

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
}

void ARetroCoherenceClone::BeginPlay()
{
	Super::BeginPlay();
	BP_OnCloneSpawned();
}

void ARetroCoherenceClone::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	BP_OnCloneDespawned();
	Super::EndPlay(EndPlayReason);
}

void ARetroCoherenceClone::InitializeClone(APuzzleGrid* Grid, FIntPoint StartPosition)
{
	if (!Grid)
	{
		UE_LOG(LogPuzzle, Error, TEXT("Clone [%s]: InitializeClone with null grid"), *GetName());
		return;
	}

	GridMovement->Initialize(Grid, StartPosition);

	UE_LOG(LogPuzzle, Log, TEXT("Clone [%s]: Initialized at (%d,%d)"),
		*GetName(), StartPosition.X, StartPosition.Y);
}

bool ARetroCoherenceClone::ExecuteAction(EPuzzleAction Action)
{
	BP_OnCloneActionExecuted(Action);
	return GridMovement->MoveInDirection(Action);
}

bool ARetroCoherenceClone::IsMoving() const
{
	return GridMovement ? GridMovement->IsMoving() : false;
}
