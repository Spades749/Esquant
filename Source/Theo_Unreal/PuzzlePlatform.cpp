// PuzzlePlatform.cpp
// Esquant - Implémentation de la plateforme visuelle.
// Auto-snap via OnConstruction (éditeur) et BeginPlay (runtime).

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
	
	// Collision activée par défaut pour que le joueur puisse marcher dessus
	PlatformMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	PlatformMesh->SetCollisionResponseToAllChannels(ECR_Block);
	PlatformMesh->SetCollisionObjectType(ECC_WorldStatic);
}

void APuzzlePlatform::BeginPlay()
{
	Super::BeginPlay();

	// Snap au runtime pour être sûr
	SnapToGrid();

	// Appliquer la configuration de collision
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

	// Auto-snap dans l'éditeur quand on modifie GridPosition
	SnapToGrid();

	// Appliquer la configuration de collision dans l'éditeur aussi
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

	// Re-snap quand GridPosition ou Grid change dans l'éditeur
	const FName PropertyName = PropertyChangedEvent.GetPropertyName();
	if (PropertyName == GET_MEMBER_NAME_CHECKED(APuzzlePlatform, GridPosition) ||
		PropertyName == GET_MEMBER_NAME_CHECKED(APuzzlePlatform, Grid) ||
		PropertyName == GET_MEMBER_NAME_CHECKED(APuzzlePlatform, ZOffset))
	{
		SnapToGrid();
	}

	// Mettre à jour la collision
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
		// Pas de warning - c'est normal si Grid n'est pas encore assigné
		return;
	}

	// Positionner au SOL de la cellule (pas au centre)
	const FVector WorldPos = Grid->GridToWorldFloor(GridPosition, ZOffset);
	SetActorLocation(WorldPos);
}
