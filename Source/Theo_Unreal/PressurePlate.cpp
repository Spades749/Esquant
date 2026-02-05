// PressurePlate.cpp
// Esquant - Implémentation de la plaque de pression.
// Gère le comptage d'occupants pour le comportement "hold".

#include "PressurePlate.h"
#include "PuzzleGrid.h"
#include "TriggerableInterface.h"

APressurePlate::APressurePlate()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	PlateMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlateMesh"));
	PlateMesh->SetupAttachment(SceneRoot);
	PlateMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void APressurePlate::BeginPlay()
{
	Super::BeginPlay();

	UE_LOG(LogPuzzle, Log, TEXT("PressurePlate [%s]: Position=(%d,%d), Color=%d, StayActive=%d, Targets=%d"),
		*GetName(), GridPosition.X, GridPosition.Y, 
		static_cast<int32>(PlateColor), bStayActiveOnExit, TargetActors.Num());
}

void APressurePlate::Activate(AActor* Activator)
{
	OccupantCount++;

	// Seulement activer si c'était désactivé
	if (!bIsActivated)
	{
		bIsActivated = true;
		TriggerTargets(true, Activator);
		OnPlateStateChanged.Broadcast(this, true);
		BP_OnActivated();

		UE_LOG(LogPuzzle, Log, TEXT("PressurePlate [%s] at (%d,%d): ACTIVATED by [%s]"),
			*GetName(), GridPosition.X, GridPosition.Y, *GetNameSafe(Activator));
	}
	else
	{
		UE_LOG(LogPuzzle, Verbose, TEXT("PressurePlate [%s]: Occupant added (count=%d)"),
			*GetName(), OccupantCount);
	}
}

void APressurePlate::Deactivate()
{
	if (OccupantCount > 0)
	{
		OccupantCount--;
	}

	// Seulement désactiver si plus personne dessus ET pas en mode "stay active"
	if (bIsActivated && OccupantCount <= 0 && !bStayActiveOnExit)
	{
		bIsActivated = false;
		TriggerTargets(false, nullptr);
		OnPlateStateChanged.Broadcast(this, false);
		BP_OnDeactivated();

		UE_LOG(LogPuzzle, Log, TEXT("PressurePlate [%s] at (%d,%d): DEACTIVATED"),
			*GetName(), GridPosition.X, GridPosition.Y);
	}
	else
	{
		UE_LOG(LogPuzzle, Verbose, TEXT("PressurePlate [%s]: Occupant removed (count=%d, stayActive=%d)"),
			*GetName(), OccupantCount, bStayActiveOnExit);
	}
}

void APressurePlate::ResetPlate()
{
	bIsActivated = false;
	OccupantCount = 0;

	// Notifier les cibles qu'elles doivent se reset aussi
	TriggerTargets(false, nullptr);

	UE_LOG(LogPuzzle, Log, TEXT("PressurePlate [%s]: RESET"), *GetName());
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

// CORRECTION: Renommé 'Instigator' en 'TriggerInstigator' pour éviter le conflit
// avec le membre protégé AActor::Instigator
void APressurePlate::TriggerTargets(bool bActivated, AActor* TriggerInstigator)
{
	for (AActor* Target : TargetActors)
	{
		if (!IsValid(Target)) continue;

		// Utiliser l'interface si implémentée
		if (Target->Implements<UTriggerableInterface>())
		{
			ITriggerableInterface::Execute_OnTriggered(Target, bActivated, TriggerInstigator ? TriggerInstigator : this);
			
			UE_LOG(LogPuzzle, Verbose, TEXT("PressurePlate [%s]: Triggered [%s] (activated=%d)"),
				*GetName(), *Target->GetName(), bActivated);
		}
		else
		{
			UE_LOG(LogPuzzle, Warning, TEXT("PressurePlate [%s]: Target [%s] doesn't implement ITriggerableInterface"),
				*GetName(), *Target->GetName());
		}
	}
}