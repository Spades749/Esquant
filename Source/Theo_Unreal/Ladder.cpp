// Ladder.cpp
// Esquant - Implémentation de l'échelle.

#include "Ladder.h"
#include "PuzzleGrid.h"
#include "PuzzleTypes.h"

ALadder::ALadder()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	LadderMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LadderMesh"));
	LadderMesh->SetupAttachment(SceneRoot);
	LadderMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ALadder::BeginPlay()
{
	Super::BeginPlay();
	SnapToGrid();

	UE_LOG(LogPuzzle, Log, TEXT("Ladder [%s]: Position=(%d,%d)"),
		*GetName(), GridPosition.X, GridPosition.Y);
}

void ALadder::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	SnapToGrid();
}

#if WITH_EDITOR
void ALadder::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	const FName PropertyName = PropertyChangedEvent.GetPropertyName();
	if (PropertyName == GET_MEMBER_NAME_CHECKED(ALadder, GridPosition) ||
		PropertyName == GET_MEMBER_NAME_CHECKED(ALadder, Grid) ||
		PropertyName == GET_MEMBER_NAME_CHECKED(ALadder, ZOffset))
	{
		SnapToGrid();
	}
}
#endif

void ALadder::SnapToGrid()
{
	if (!Grid) return;

	const FVector WorldPos = Grid->GridToWorldFloor(GridPosition, ZOffset);
	SetActorLocation(WorldPos);
}
