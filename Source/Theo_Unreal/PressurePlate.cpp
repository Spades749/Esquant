// PressurePlate.cpp
// Esquant - Implémentation de la plaque de pression.
// Utilise un compteur d'occupants pour gérer le cas joueur + clone sur la même plaque.

#include "PressurePlate.h"
#include "PuzzleGrid.h"
#include "TriggerableInterface.h"

// ─── Constructor ─────────────────────────────────

APressurePlate::APressurePlate()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	PlateMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlateMesh"));
	PlateMesh->SetupAttachment(SceneRoot);

	// Pas de collision physique : la détection est basée sur la grille
	PlateMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

// ─── Lifecycle ───────────────────────────────────

void APressurePlate::BeginPlay()
{
	Super::BeginPlay();

	UE_LOG(LogPuzzle, Verbose, TEXT("PressurePlate [%s]: Color=%d, Position=(%d,%d), Targets=%d"),
		*GetName(), static_cast<int32>(PlateColor),
		GridPosition.X, GridPosition.Y, TargetActors.Num());
}

// ─── API ─────────────────────────────────────────

void APressurePlate::Activate(AActor* Activator)
{
	OccupantCount++;

	// Déjà activée ? On incrémente juste le compteur
	if (bIsActivated)
	{
		UE_LOG(LogPuzzle, Verbose, TEXT("PressurePlate [%s]: Already active, occupant count now %d"),
			*GetName(), OccupantCount);
		return;
	}

	bIsActivated = true;

	NotifyTargets(true, Activator);
	OnStateChanged.Broadcast(this, true);
	BP_OnActivated(Activator);

	UE_LOG(LogPuzzle, Log, TEXT("PressurePlate [%s] ACTIVATED at (%d,%d) by [%s]"),
		*GetName(), GridPosition.X, GridPosition.Y, *GetNameSafe(Activator));
}

void APressurePlate::Deactivate()
{
	OccupantCount = FMath::Max(0, OccupantCount - 1);

	// Il reste quelqu'un sur la plaque, ou mode "stay active"
	if (OccupantCount > 0 || bStayActiveOnExit || !bIsActivated)
	{
		UE_LOG(LogPuzzle, Verbose, TEXT("PressurePlate [%s]: Deactivate called, occupants=%d, stayActive=%d"),
			*GetName(), OccupantCount, bStayActiveOnExit);
		return;
	}

	bIsActivated = false;

	NotifyTargets(false, nullptr);
	OnStateChanged.Broadcast(this, false);
	BP_OnDeactivated();

	UE_LOG(LogPuzzle, Log, TEXT("PressurePlate [%s] DEACTIVATED at (%d,%d)"),
		*GetName(), GridPosition.X, GridPosition.Y);
}

void APressurePlate::ResetPlate()
{
	bIsActivated = false;
	OccupantCount = 0;

	NotifyTargets(false, nullptr);
	OnStateChanged.Broadcast(this, false);
	BP_OnDeactivated();

	UE_LOG(LogPuzzle, Log, TEXT("PressurePlate [%s] RESET"), *GetName());
}

void APressurePlate::SnapToGrid(APuzzleGrid* Grid)
{
	if (!Grid)
	{
		UE_LOG(LogPuzzle, Warning, TEXT("PressurePlate [%s]: SnapToGrid called with null grid"), *GetName());
		return;
	}

	const FVector WorldPos = Grid->GridToWorld(GridPosition);
	SetActorLocation(WorldPos);
}

// ─── Internal ────────────────────────────────────

void APressurePlate::NotifyTargets(bool bActivated, AActor* InInstigator)
{
	for (AActor* Target : TargetActors)
	{
		if (!IsValid(Target))
		{
			UE_LOG(LogPuzzle, Warning, TEXT("PressurePlate [%s]: Null or invalid target in TargetActors"),
				*GetName());
			continue;
		}

		// Vérifier que la cible implémente ITriggerableInterface
		if (Target->GetClass()->ImplementsInterface(UTriggerableInterface::StaticClass()))
		{
			// Update the call to use the new argument name
			ITriggerableInterface::Execute_OnTriggered(Target, bActivated, InInstigator);
		}
		else
		{
			UE_LOG(LogPuzzle, Warning,
				TEXT("PressurePlate [%s]: Target [%s] does not implement ITriggerableInterface"),
				*GetName(), *Target->GetName());
		}
	}
}
