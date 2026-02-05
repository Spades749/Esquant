// Bridge.cpp
// Esquant - Implémentation du pont dynamique.
// Modifie la walkability de la grille et sa propre visibilité selon l'état.

#include "Bridge.h"
#include "PuzzleGrid.h"

ABridge::ABridge()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	BridgeMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BridgeMesh"));
	BridgeMesh->SetupAttachment(SceneRoot);
	BridgeMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ABridge::BeginPlay()
{
	Super::BeginPlay();

	// Appliquer l'état initial
	bIsActive = bStartActive;
	UpdateGridWalkability();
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

// ─── ITriggerableInterface ───────────────────────

void ABridge::OnTriggered_Implementation(bool bActivated, AActor* TriggerInstigator)
{
	// La logique est inversée selon le type de pont :
	// - Pont Orange (bStartActive=true) : trigger ON → désactive (non-walkable)
	// - Pont Bleu (bStartActive=false) : trigger ON → active (walkable)
	
	if (bStartActive)
	{
		// Pont actif par défaut : trigger = désactiver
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
		// Pont inactif par défaut : trigger = activer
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
	UpdateGridWalkability();
	UpdateVisuals();
	BP_OnActivated();

	UE_LOG(LogPuzzle, Log, TEXT("Bridge [%s] at (%d,%d): ACTIVATED (walkable)"),
		*GetName(), GridPosition.X, GridPosition.Y);
}

void ABridge::DeactivateBridge()
{
	if (!bIsActive) return;

	bIsActive = false;
	UpdateGridWalkability();
	UpdateVisuals();
	BP_OnDeactivated();

	UE_LOG(LogPuzzle, Log, TEXT("Bridge [%s] at (%d,%d): DEACTIVATED (non-walkable)"),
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
	UpdateGridWalkability();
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

void ABridge::SnapToGrid(APuzzleGrid* Grid)
{
	if (!Grid)
	{
		UE_LOG(LogPuzzle, Warning, TEXT("Bridge [%s]: SnapToGrid called with null grid"), *GetName());
		return;
	}

	const FVector WorldPos = Grid->GridToWorld(GridPosition);
	SetActorLocation(WorldPos);
}

// ─── Private ─────────────────────────────────────

void ABridge::UpdateGridWalkability()
{
	if (!OwningGrid)
	{
		UE_LOG(LogPuzzle, Warning, TEXT("Bridge [%s]: No OwningGrid assigned, cannot update walkability"),
			*GetName());
		return;
	}

	OwningGrid->SetCellWalkable(GridPosition, bIsActive);
}

void ABridge::UpdateVisuals()
{
	if (BridgeMesh)
	{
		// Rendre visible/invisible selon l'état
		BridgeMesh->SetVisibility(bIsActive);
		
		// Optionnel : changer l'opacité au lieu de la visibilité complète
		// Ceci est géré dans BP_OnActivated/BP_OnDeactivated pour plus de flexibilité
	}
}
