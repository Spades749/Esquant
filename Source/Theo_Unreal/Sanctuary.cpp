// Sanctuary.cpp
// Esquant - Implémentation du sanctuaire de fin de puzzle.
// Auto-snap via OnConstruction (éditeur) et BeginPlay (runtime).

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

	// Snap au runtime pour être sûr
	SnapToGrid();

	UE_LOG(LogPuzzle, Log, TEXT("Sanctuary [%s]: Position=(%d,%d)"),
		*GetName(), GridPosition.X, GridPosition.Y);
}

void ASanctuary::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	// Auto-snap dans l'éditeur quand on modifie GridPosition
	SnapToGrid();
}

#if WITH_EDITOR
void ASanctuary::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	// Re-snap quand GridPosition ou Grid change dans l'éditeur
	const FName PropertyName = PropertyChangedEvent.GetPropertyName();
	if (PropertyName == GET_MEMBER_NAME_CHECKED(ASanctuary, GridPosition) ||
		PropertyName == GET_MEMBER_NAME_CHECKED(ASanctuary, Grid) ||
		PropertyName == GET_MEMBER_NAME_CHECKED(ASanctuary, ZOffset))
	{
		SnapToGrid();
	}
}
#endif

void ASanctuary::SnapToGrid()
{
	if (!Grid)
	{
		return;
	}

	// Positionner au SOL de la cellule (pas au centre)
	const FVector WorldPos = Grid->GridToWorldFloor(GridPosition, ZOffset);
	SetActorLocation(WorldPos);
}

void ASanctuary::OnPlayerReached(AActor* Player)
{
	BP_OnPlayerReached(Player);
	
	UE_LOG(LogPuzzle, Log, TEXT("Sanctuary [%s]: Player [%s] reached the sanctuary!"),
		*GetName(), *GetNameSafe(Player));
}
