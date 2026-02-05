// Platform.cpp
// Esquant - Implémentation de la plateforme visuelle.

#include "PuzzlePlatform.h"
#include "PuzzleGrid.h"
#include "PuzzleTypes.h"

APuzzlePlatform::APuzzlePlatform()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	PlatformMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlatformMesh"));
	PlatformMesh->SetupAttachment(SceneRoot);
	PlatformMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void APuzzlePlatform::BeginPlay()
{
	Super::BeginPlay();

	UE_LOG(LogPuzzle, Verbose, TEXT("Platform [%s]: Position=(%d,%d)"),
		*GetName(), GridPosition.X, GridPosition.Y);
}

void APuzzlePlatform::SnapToGrid(APuzzleGrid* Grid)
{
	if (!Grid)
	{
		UE_LOG(LogPuzzle, Warning, TEXT("Platform [%s]: SnapToGrid called with null grid"), *GetName());
		return;
	}

	const FVector WorldPos = Grid->GridToWorld(GridPosition);
	SetActorLocation(WorldPos);
}
