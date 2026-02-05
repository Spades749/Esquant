// Sanctuary.cpp
// Esquant - Implémentation du sanctuaire.

#include "Sanctuary.h"
#include "PuzzleGrid.h"
#include "PuzzleTypes.h"

ASanctuary::ASanctuary()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	SanctuaryMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SanctuaryMesh"));
	SanctuaryMesh->SetupAttachment(SceneRoot);
	SanctuaryMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ASanctuary::BeginPlay()
{
	Super::BeginPlay();

	UE_LOG(LogPuzzle, Log, TEXT("Sanctuary [%s]: Position=(%d,%d)"),
		*GetName(), GridPosition.X, GridPosition.Y);
}

void ASanctuary::SnapToGrid(APuzzleGrid* Grid)
{
	if (!Grid)
	{
		UE_LOG(LogPuzzle, Warning, TEXT("Sanctuary [%s]: SnapToGrid called with null grid"), *GetName());
		return;
	}

	const FVector WorldPos = Grid->GridToWorld(GridPosition);
	SetActorLocation(WorldPos);
}

void ASanctuary::OnPlayerReached(AActor* Player)
{
	UE_LOG(LogPuzzle, Log, TEXT("Sanctuary [%s]: Player [%s] REACHED the sanctuary!"),
		*GetName(), *GetNameSafe(Player));

	BP_OnPlayerReached(Player);
}
