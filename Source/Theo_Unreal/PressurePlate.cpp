// PressurePlate.cpp
// Esquant - Pressure plate implementation.
// OneShot: activates on each pass (re-triggerable after exit)
// Hold: toggles based on occupancy (for bridges)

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
	SnapToGrid();

	UE_LOG(LogPuzzle, Log, TEXT("PressurePlate [%s]: Position=(%d,%d), Type=%s, Color=%d, Targets=%d"),
		*GetName(), GridPosition.X, GridPosition.Y, 
		PlateType == EPlateType::OneShot ? TEXT("OneShot") : TEXT("Hold"),
		static_cast<int32>(PlateColor), TargetActors.Num());
}

void APressurePlate::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	SnapToGrid();
}

#if WITH_EDITOR
void APressurePlate::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	const FName PropertyName = PropertyChangedEvent.GetPropertyName();
	if (PropertyName == GET_MEMBER_NAME_CHECKED(APressurePlate, GridPosition) ||
		PropertyName == GET_MEMBER_NAME_CHECKED(APressurePlate, Grid) ||
		PropertyName == GET_MEMBER_NAME_CHECKED(APressurePlate, ZOffset))
	{
		SnapToGrid();
	}
}
#endif

void APressurePlate::OnActorEnter(AActor* Actor)
{
	OccupantCount++;

	if (PlateType == EPlateType::OneShot)
	{
		// OneShot: triggers on each pass (re-triggerable after exit)
		if (!bHasBeenTriggered)
		{
			bHasBeenTriggered = true;
			ActivatePlate();
			TriggerTargets(true);
			OnPlateTriggered.Broadcast(this);
			BP_OnTriggered();

			UE_LOG(LogPuzzle, Log, TEXT("PressurePlate [%s] at (%d,%d): TRIGGERED (OneShot) by [%s]"),
				*GetName(), GridPosition.X, GridPosition.Y, *GetNameSafe(Actor));
		}
	}
	else // Hold
	{
		// Hold: activate when someone enters
		if (!bIsActivated)
		{
			ActivatePlate();
			TriggerTargets(true);

			UE_LOG(LogPuzzle, Log, TEXT("PressurePlate [%s] at (%d,%d): ACTIVATED (Hold) by [%s]"),
				*GetName(), GridPosition.X, GridPosition.Y, *GetNameSafe(Actor));
		}
	}
}

void APressurePlate::OnActorExit(AActor* Actor)
{
	if (OccupantCount > 0)
	{
		OccupantCount--;
	}

	if (PlateType == EPlateType::OneShot)
	{
		// OneShot: reset flag when no one is on it,
		// allowing reactivation on next pass.
		if (OccupantCount <= 0)
		{
			bHasBeenTriggered = false;
			DeactivatePlate();

			UE_LOG(LogPuzzle, Log, TEXT("PressurePlate [%s] at (%d,%d): OneShot RESET (ready to re-trigger)"),
				*GetName(), GridPosition.X, GridPosition.Y);
		}
		return;
	}

	// Hold: deactivate if no one is on it
	if (bIsActivated && OccupantCount <= 0)
	{
		DeactivatePlate();
		TriggerTargets(false);

		UE_LOG(LogPuzzle, Log, TEXT("PressurePlate [%s] at (%d,%d): DEACTIVATED (Hold)"),
			*GetName(), GridPosition.X, GridPosition.Y);
	}
}

void APressurePlate::ResetPlate()
{
	bIsActivated = false;
	bHasBeenTriggered = false;
	OccupantCount = 0;

	// Deactivate targets
	TriggerTargets(false);

	UE_LOG(LogPuzzle, Log, TEXT("PressurePlate [%s]: RESET"), *GetName());
}

void APressurePlate::SnapToGrid()
{
	if (!Grid) return;

	const FVector WorldPos = Grid->GridToWorldFloor(GridPosition, ZOffset);
	SetActorLocation(WorldPos);
}

void APressurePlate::ActivatePlate()
{
	if (bIsActivated) return;
	
	bIsActivated = true;
	OnPlateStateChanged.Broadcast(this, true);
	BP_OnActivated();
}

void APressurePlate::DeactivatePlate()
{
	if (!bIsActivated) return;
	
	bIsActivated = false;
	OnPlateStateChanged.Broadcast(this, false);
	BP_OnDeactivated();
}

void APressurePlate::TriggerTargets(bool bActivated)
{
	for (AActor* Target : TargetActors)
	{
		if (!IsValid(Target)) continue;

		if (Target->Implements<UTriggerableInterface>())
		{
			ITriggerableInterface::Execute_OnTriggered(Target, bActivated, this);
			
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
