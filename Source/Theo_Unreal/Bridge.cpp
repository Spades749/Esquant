// Bridge.cpp
// Esquant - Dynamic bridge implementation.
// Auto-snap via OnConstruction (editor) and BeginPlay (runtime).
// No WalkableCells modification - physical collision only.

#include "Bridge.h"
#include "PuzzleGrid.h"
#include "PuzzleTypes.h"

ABridge::ABridge()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	BridgeMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BridgeMesh"));
	BridgeMesh->SetupAttachment(SceneRoot);
	
	// Collision enabled by default
	BridgeMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	BridgeMesh->SetCollisionResponseToAllChannels(ECR_Block);
	BridgeMesh->SetCollisionObjectType(ECC_WorldStatic);
}

void ABridge::BeginPlay()
{
	Super::BeginPlay();

	// Runtime snap
	SnapToGrid();

	// Apply initial state
	bIsActive = bStartActive;
	UpdateVisuals();

	if (bIsActive)
	{
		BP_OnActivated();
	}
	else
	{
		BP_OnDeactivated();
	}

	UE_LOG(LogPuzzle, Log, TEXT("Bridge [%s]: Position=(%d,%d), Color=%d, StartActive=%d"),
		*GetName(), GridPosition.X, GridPosition.Y, 
		static_cast<int32>(BridgeColor), bStartActive);
}

void ABridge::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	SnapToGrid();
}

#if WITH_EDITOR
void ABridge::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	const FName PropertyName = PropertyChangedEvent.GetPropertyName();
	if (PropertyName == GET_MEMBER_NAME_CHECKED(ABridge, GridPosition) ||
		PropertyName == GET_MEMBER_NAME_CHECKED(ABridge, Grid) ||
		PropertyName == GET_MEMBER_NAME_CHECKED(ABridge, ZOffset))
	{
		SnapToGrid();
	}
}
#endif

// ─── ITriggerableInterface ───────────────────────

void ABridge::OnTriggered_Implementation(bool bActivated, AActor* TriggerInstigator)
{
	// HSR-like logic:
	// - Orange bridge (bStartActive=true): plate pressed -> deactivate
	// - Blue bridge (bStartActive=false): plate pressed -> activate
	
	if (bStartActive)
	{
		// Active by default: trigger = deactivate
		if (bActivated)
		{
			DeactivateBridge();
		}
		else
		{
			ActivateBridge();
		}
	}
	else
	{
		// Inactive by default: trigger = activate
		if (bActivated)
		{
			ActivateBridge();
		}
		else
		{
			DeactivateBridge();
		}
	}

	UE_LOG(LogPuzzle, Log, TEXT("Bridge [%s]: Triggered (bActivated=%d) -> IsActive=%d"),
		*GetName(), bActivated, bIsActive);
}

// ─── API ─────────────────────────────────────────

void ABridge::ActivateBridge()
{
	if (bIsActive) return;

	bIsActive = true;
	UpdateVisuals();
	BP_OnActivated();

	UE_LOG(LogPuzzle, Log, TEXT("Bridge [%s] at (%d,%d): ACTIVATED"),
		*GetName(), GridPosition.X, GridPosition.Y);
}

void ABridge::DeactivateBridge()
{
	if (!bIsActive) return;

	bIsActive = false;
	UpdateVisuals();
	BP_OnDeactivated();

	// Notify the PuzzleRoomManager so it can recheck gravity for actors on this cell
	OnBridgeDeactivatedAtPosition.Broadcast(this, GridPosition);

	UE_LOG(LogPuzzle, Log, TEXT("Bridge [%s] at (%d,%d): DEACTIVATED"),
		*GetName(), GridPosition.X, GridPosition.Y);
}

void ABridge::ToggleBridge()
{
	if (bIsActive)
	{
		DeactivateBridge();
	}
	else
	{
		ActivateBridge();
	}
}

void ABridge::ResetBridge()
{
	bIsActive = bStartActive;
	UpdateVisuals();

	if (bIsActive)
	{
		BP_OnActivated();
	}
	else
	{
		BP_OnDeactivated();
	}

	UE_LOG(LogPuzzle, Log, TEXT("Bridge [%s]: RESET to StartActive=%d"), *GetName(), bStartActive);
}

void ABridge::SnapToGrid()
{
	if (!Grid) return;

	const FVector WorldPos = Grid->GridToWorldFloor(GridPosition, ZOffset);
	SetActorLocation(WorldPos);
}

// ─── Private ─────────────────────────────────────

void ABridge::UpdateVisuals()
{
	if (!BridgeMesh) return;

	// Visible/invisible + collision
	BridgeMesh->SetVisibility(bIsActive);
	
	if (bIsActive)
	{
		BridgeMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	}
	else
	{
		BridgeMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
}
