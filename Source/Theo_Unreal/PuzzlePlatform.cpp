// PuzzlePlatform.cpp
// Esquant - Visual platform implementation.
// Auto-snap via OnConstruction (editor) and BeginPlay (runtime).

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
	
	// Collision enabled by default so the player can walk on it
	PlatformMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	PlatformMesh->SetCollisionResponseToAllChannels(ECR_Block);
	PlatformMesh->SetCollisionObjectType(ECC_WorldStatic);
}

void APuzzlePlatform::BeginPlay()
{
	Super::BeginPlay();

	// Runtime snap as safety net
	SnapToGrid();

	// Apply collision config
	if (PlatformMesh)
	{
		if (bEnableCollision)
		{
			PlatformMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		}
		else
		{
			PlatformMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
	}

	UE_LOG(LogPuzzle, Verbose, TEXT("Platform [%s]: Position=(%d,%d), Collision=%d"),
		*GetName(), GridPosition.X, GridPosition.Y, bEnableCollision);
}

void APuzzlePlatform::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	// Auto-snap in editor when GridPosition changes
	SnapToGrid();

	// Apply collision config in editor too
	if (PlatformMesh)
	{
		if (bEnableCollision)
		{
			PlatformMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		}
		else
		{
			PlatformMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
	}
}

#if WITH_EDITOR
void APuzzlePlatform::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	// Re-snap when GridPosition or Grid changes in editor
	const FName PropertyName = PropertyChangedEvent.GetPropertyName();
	if (PropertyName == GET_MEMBER_NAME_CHECKED(APuzzlePlatform, GridPosition) ||
		PropertyName == GET_MEMBER_NAME_CHECKED(APuzzlePlatform, Grid) ||
		PropertyName == GET_MEMBER_NAME_CHECKED(APuzzlePlatform, ZOffset))
	{
		SnapToGrid();
	}

	// Update collision
	if (PropertyName == GET_MEMBER_NAME_CHECKED(APuzzlePlatform, bEnableCollision))
	{
		if (PlatformMesh)
		{
			if (bEnableCollision)
			{
				PlatformMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			}
			else
			{
				PlatformMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			}
		}
	}
}
#endif

void APuzzlePlatform::SnapToGrid()
{
	if (!Grid)
	{
		// No warning - Grid might not be assigned yet
		return;
	}

	// Position at cell FLOOR (not center)
	const FVector WorldPos = Grid->GridToWorldFloor(GridPosition, ZOffset);
	SetActorLocation(WorldPos);
}
