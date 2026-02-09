// Portal.cpp
// Esquant - Implémentation du portail de téléportation.
// Auto-snap via OnConstruction (éditeur) et BeginPlay (runtime).

#include "Portal.h"
#include "PuzzleGrid.h"
#include "PuzzleTypes.h"

// ─── Constructor ─────────────────────────────────

APortal::APortal()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	PortalMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PortalMesh"));
	PortalMesh->SetupAttachment(SceneRoot);
	PortalMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

// ─── Lifecycle ───────────────────────────────────

void APortal::BeginPlay()
{
	Super::BeginPlay();

	SnapToGrid();

	bIsActive = bStartActive;

	// Validation du jumelage
	if (!PairedPortal)
	{
		UE_LOG(LogPuzzle, Error, TEXT("Portal [%s] at (%d,%d): No paired portal assigned!"),
			*GetName(), GridPosition.X, GridPosition.Y);
	}
	else if (PairedPortal->PairedPortal != this)
	{
		UE_LOG(LogPuzzle, Warning,
			TEXT("Portal [%s]: Paired portal [%s] doesn't reference back. Auto-fixing."),
			*GetName(), *PairedPortal->GetName());
		PairedPortal->PairedPortal = this;
	}

	if (bIsActive)
	{
		BP_OnActivated();
	}
	else
	{
		BP_OnDeactivated();
	}

	UE_LOG(LogPuzzle, Verbose, TEXT("Portal [%s]: Position=(%d,%d), Active=%d, Paired=%s"),
		*GetName(), GridPosition.X, GridPosition.Y, bIsActive,
		PairedPortal ? *PairedPortal->GetName() : TEXT("NONE"));
}

void APortal::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	SnapToGrid();
}

#if WITH_EDITOR
void APortal::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	const FName PropertyName = PropertyChangedEvent.GetPropertyName();
	if (PropertyName == GET_MEMBER_NAME_CHECKED(APortal, GridPosition) ||
		PropertyName == GET_MEMBER_NAME_CHECKED(APortal, Grid) ||
		PropertyName == GET_MEMBER_NAME_CHECKED(APortal, ZOffset))
	{
		SnapToGrid();
	}
}
#endif

// ─── API ─────────────────────────────────────────

FIntPoint APortal::TeleportActor(AActor* Traveler)
{
	if (!IsValid(Traveler))
	{
		UE_LOG(LogPuzzle, Warning, TEXT("Portal [%s]: TeleportActor called with invalid traveler"), *GetName());
		return GridPosition;
	}

	if (!bIsActive)
	{
		UE_LOG(LogPuzzle, Log, TEXT("Portal [%s]: Cannot teleport - portal is inactive"), *GetName());
		return GridPosition;
	}

	if (!PairedPortal)
	{
		UE_LOG(LogPuzzle, Error, TEXT("Portal [%s]: Cannot teleport - no paired portal"), *GetName());
		return GridPosition;
	}

	if (bIsTeleporting)
	{
		UE_LOG(LogPuzzle, Verbose, TEXT("Portal [%s]: Teleport blocked - already in progress"), *GetName());
		return GridPosition;
	}

	// Guard anti-récursion
	bIsTeleporting = true;
	PairedPortal->bIsTeleporting = true;

	const FIntPoint Destination = PairedPortal->GridPosition;

	UE_LOG(LogPuzzle, Log, TEXT("Portal [%s]: Teleporting [%s] from (%d,%d) to (%d,%d)"),
		*GetName(), *Traveler->GetName(),
		GridPosition.X, GridPosition.Y,
		Destination.X, Destination.Y);

	// Feedback
	BP_OnTeleport(Traveler);
	PairedPortal->BP_OnTeleport(Traveler);

	OnTeleport.Broadcast(this, Traveler);
	PairedPortal->OnTeleport.Broadcast(PairedPortal, Traveler);

	// Désactiver la paire après utilisation
	DeactivatePair();

	// Relâcher le guard
	bIsTeleporting = false;
	PairedPortal->bIsTeleporting = false;

	return Destination;
}

void APortal::SetActive(bool bNewActive)
{
	if (bIsActive == bNewActive) return;

	bIsActive = bNewActive;
	OnPortalStateChanged.Broadcast(this, bIsActive);

	if (bIsActive)
	{
		BP_OnActivated();
		UE_LOG(LogPuzzle, Log, TEXT("Portal [%s] at (%d,%d): ACTIVATED"),
			*GetName(), GridPosition.X, GridPosition.Y);
	}
	else
	{
		BP_OnDeactivated();
		UE_LOG(LogPuzzle, Log, TEXT("Portal [%s] at (%d,%d): DEACTIVATED"),
			*GetName(), GridPosition.X, GridPosition.Y);
	}
}

void APortal::ReactivatePair()
{
	SetActive(true);
	if (PairedPortal)
	{
		PairedPortal->SetActive(true);
	}

	UE_LOG(LogPuzzle, Log, TEXT("Portal pair [%s <-> %s]: REACTIVATED"),
		*GetName(), PairedPortal ? *PairedPortal->GetName() : TEXT("NULL"));
}

void APortal::DeactivatePair()
{
	SetActive(false);
	if (PairedPortal)
	{
		PairedPortal->SetActive(false);
	}
}

void APortal::SnapToGrid()
{
	if (!Grid) return;

	const FVector WorldPos = Grid->GridToWorldFloor(GridPosition, ZOffset);
	SetActorLocation(WorldPos);
}

FIntPoint APortal::GetDestinationPosition() const
{
	return PairedPortal ? PairedPortal->GridPosition : GridPosition;
}

void APortal::NotifyTeleportFeedback(AActor* Traveler)
{
	BP_OnTeleport(Traveler);
	OnTeleport.Broadcast(this, Traveler);
}

// ─── ITriggerableInterface ───────────────────────

void APortal::OnTriggered_Implementation(bool bActivated, AActor* TriggerInstigator)
{
	// Plaque rouge (OneShot) → réactive la paire
	if (bActivated)
	{
		ReactivatePair();
		UE_LOG(LogPuzzle, Log, TEXT("Portal [%s]: Reactivated via trigger from [%s]"),
			*GetName(), *GetNameSafe(TriggerInstigator));
	}
}