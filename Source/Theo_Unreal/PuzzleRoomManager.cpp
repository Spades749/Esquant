// PuzzleRoomManager.cpp
// Esquant - Orchestrateur du puzzle HSR-like.
//
// Séquence d'un step :
// 1. RequestPlayerMove() → bouge joueur (+ clone si existe)
// 2. OnAnyMoveCompleted() → décremente PendingMoveCount
// 3. PendingMoveCount == 0 → ProcessStepResult()
// 4. ProcessStepResult() → portails, plaques, collision clone, victoire

#include "PuzzleRoomManager.h"
#include "PuzzleGrid.h"
#include "PressurePlate.h"
#include "Portal.h"
#include "Bridge.h"
#include "Spikes.h"
#include "Sanctuary.h"
#include "RetroCoherenceClone.h"
#include "RetroCoherenceComponent.h"
#include "GridMovementComponent.h"
#include "PuzzleCamera.h"
#include "GameFramework/PlayerController.h"

// ─── Constructor ─────────────────────────────────

APuzzleRoomManager::APuzzleRoomManager()
{
	PrimaryActorTick.bCanEverTick = false;
}

// ─── Lifecycle ───────────────────────────────────

void APuzzleRoomManager::BeginPlay()
{
	Super::BeginPlay();

	// Validation
	if (!Grid)
	{
		UE_LOG(LogPuzzle, Error, TEXT("PuzzleRoomManager [%s]: No Grid assigned!"), *GetName());
	}
	if (!CloneClass)
	{
		UE_LOG(LogPuzzle, Warning, TEXT("PuzzleRoomManager [%s]: No CloneClass assigned."), *GetName());
	}

	// Connecter les événements de la caméra
	if (PuzzleCamera)
	{
		PuzzleCamera->OnTransitionComplete.AddDynamic(this, &APuzzleRoomManager::OnCameraTransitionFinished);
	}

	// Connecter les événements des spikes
	BindSpikeEvents();

	UE_LOG(LogPuzzle, Log,
		TEXT("PuzzleRoomManager [%s]: Ready. Grid=%s, Plates=%d, Portals=%d, Bridges=%d, Spikes=%d, StepsBeforeClone=%d"),
		*GetName(), *GetNameSafe(Grid), PressurePlates.Num(), Portals.Num(), Bridges.Num(), 
		SpikeZones.Num(), StepsBeforeClone);
}

// ─── Public API ──────────────────────────────────

void APuzzleRoomManager::RegisterPlayer(UGridMovementComponent* InPlayerMovement, URetroCoherenceComponent* InRetroCoherence)
{
	PlayerMovement = InPlayerMovement;
	RetroCoherence = InRetroCoherence;

	if (PlayerMovement)
	{
		PlayerMovement->OnMoveCompleted.AddDynamic(this, &APuzzleRoomManager::OnAnyMoveCompleted);
		PlayerMovement->OnGridPositionChanged.AddDynamic(this, &APuzzleRoomManager::OnPlayerGridPositionChanged);
	}

	UE_LOG(LogPuzzle, Log, TEXT("PuzzleRoomManager: Player registered"));
}

void APuzzleRoomManager::StartPuzzle()
{
	if (CurrentPhase != EPuzzlePhase::Idle)
	{
		UE_LOG(LogPuzzle, Warning, TEXT("PuzzleRoomManager: StartPuzzle called but not in Idle phase"));
		return;
	}

	if (!PlayerMovement || !RetroCoherence || !Grid)
	{
		UE_LOG(LogPuzzle, Error, TEXT("PuzzleRoomManager: Cannot start - missing references"));
		return;
	}

	if (PuzzleCamera)
	{
		CurrentPhase = EPuzzlePhase::TransitioningIn;
		StartCameraTransitionIn();
	}
	else
	{
		StartPuzzleImmediate();
	}
}

void APuzzleRoomManager::StartPuzzleImmediate()
{
	CurrentStep = 0;
	CurrentPhase = EPuzzlePhase::Playing;

	// Reset tous les éléments
	ResetAllPuzzleElements();

	// Placer le joueur au spawn
	PlayerMovement->Initialize(Grid, PlayerSpawnPosition);

	// Démarrer l'enregistrement pour le clone
	RetroCoherence->StartRecording(PlayerSpawnPosition);

	// Initialiser le tracking
	PreviousPositions.Empty();
	PreviousPositions.Add(PlayerMovement->GetOwner(), PlayerSpawnPosition);

	// Vérifier les plaques initiales
	UpdatePressurePlates();

	BP_OnPuzzleStarted();

	UE_LOG(LogPuzzle, Log, TEXT("PuzzleRoomManager: Puzzle STARTED"));
}

void APuzzleRoomManager::ResetPuzzle()
{
	// Détruire le clone
	DestroyClone();

	// Reset tous les éléments
	ResetAllPuzzleElements();

	// Reset les enregistrements
	if (RetroCoherence)
	{
		RetroCoherence->ClearRecording();
	}

	// Reset le tracking
	PreviousPositions.Empty();

	// Reset l'état
	CurrentPhase = EPuzzlePhase::Idle;
	CurrentStep = 0;
	PendingMoveCount = 0;

	// Replacer le joueur
	if (PlayerMovement && Grid)
	{
		PlayerMovement->Initialize(Grid, PlayerSpawnPosition);
	}

	OnPuzzleReset.Broadcast();
	BP_OnPuzzleReset();

	UE_LOG(LogPuzzle, Log, TEXT("PuzzleRoomManager: Puzzle RESET"));
}

void APuzzleRoomManager::ExitPuzzle()
{
	if (PuzzleCamera)
	{
		CurrentPhase = EPuzzlePhase::TransitioningOut;
		StartCameraTransitionOut();
	}
	else
	{
		CurrentPhase = EPuzzlePhase::Idle;
	}
}

void APuzzleRoomManager::RequestPlayerMove(EPuzzleAction Direction)
{
	if (CurrentPhase != EPuzzlePhase::Playing)
	{
		return;
	}

	if (!PlayerMovement || PlayerMovement->IsMoving())
	{
		return;
	}

	if (ActiveClone && ActiveClone->IsMoving())
	{
		return;
	}

	if (PendingMoveCount > 0)
	{
		return;
	}

	// Enregistrer l'action
	const FIntPoint PlayerPosBefore = PlayerMovement->GetGridPosition();
	PendingMoveCount = 0;

	// Mouvement du joueur
	if (PlayerMovement->MoveInDirection(Direction))
	{
		PendingMoveCount++;

		const FIntPoint PlayerPosAfter = PlayerMovement->GetGridPosition();
		if (RetroCoherence)
		{
			RetroCoherence->RecordAction(Direction, PlayerPosBefore, PlayerPosAfter);
		}
	}

	// Mouvement simultané du clone
	if (ActiveClone && RetroCoherence)
	{
		const EPuzzleAction CloneAction = RetroCoherence->GetActionAtStep(CurrentStep);
		if (ActiveClone->ExecuteAction(CloneAction))
		{
			PendingMoveCount++;
		}
	}

	// Si aucun mouvement, traiter directement
	if (PendingMoveCount == 0)
	{
		ProcessStepResult();
	}
}

void APuzzleRoomManager::OnPlayerDeath()
{
	if (CurrentPhase != EPuzzlePhase::Playing)
	{
		return;
	}

	CurrentPhase = EPuzzlePhase::Dead;

	UE_LOG(LogPuzzle, Log, TEXT("PuzzleRoomManager: Player DIED"));

	OnPlayerDied.Broadcast();
	BP_OnPlayerDied();

	// Delay puis reset (pour laisser le temps aux VFX)
	FTimerHandle TimerHandle;
	GetWorld()->GetTimerManager().SetTimer(TimerHandle, [this]()
	{
		ResetPuzzle();
		StartPuzzleImmediate();
	}, 1.5f, false);
}

// ─── Step Processing ─────────────────────────────

void APuzzleRoomManager::OnAnyMoveCompleted(FIntPoint NewPosition, EPuzzleAction Action)
{
	PendingMoveCount--;

	if (PendingMoveCount <= 0)
	{
		PendingMoveCount = 0;
		ProcessStepResult();
	}
}

void APuzzleRoomManager::OnPlayerGridPositionChanged(FIntPoint NewPosition)
{
	// Mettre à jour le tracking quand la position change (gravité)
	if (PlayerMovement)
	{
		PreviousPositions.FindOrAdd(PlayerMovement->GetOwner()) = NewPosition;
	}
}

void APuzzleRoomManager::ProcessStepResult()
{
	// 1. Portails
	CheckPortals();

	// 2. Plaques de pression
	UpdatePressurePlates();

	// 3. Collision avec clone
	CheckCloneCollision();

	// 4. Victoire ?
	if (CheckWinCondition())
	{
		CurrentPhase = EPuzzlePhase::Completed;
		OnPuzzleCompleted.Broadcast();
		BP_OnPuzzleCompleted();
		UE_LOG(LogPuzzle, Log, TEXT("PuzzleRoomManager: PUZZLE COMPLETED!"));
		return;
	}

	// 5. Avancer le step
	CurrentStep++;
	OnStepChanged.Broadcast(CurrentStep);

	// 6. Spawn clone si nécessaire
	TrySpawnClone();

	UE_LOG(LogPuzzle, Verbose, TEXT("PuzzleRoomManager: Step %d completed"), CurrentStep);
}

// ─── Element Checks ──────────────────────────────

void APuzzleRoomManager::CheckPortals()
{
	if (!PlayerMovement) return;

	// Joueur
	const FIntPoint PlayerPos = PlayerMovement->GetGridPosition();
	APortal* PlayerPortal = FindActivePortalAtPosition(PlayerPos);
	if (PlayerPortal)
	{
		const FIntPoint Dest = PlayerPortal->TeleportActor(PlayerMovement->GetOwner());
		if (Dest != PlayerPos)
		{
			PlayerMovement->TeleportToPosition(Dest);
			PreviousPositions.FindOrAdd(PlayerMovement->GetOwner()) = Dest;
		}
	}

	// Clone
	if (ActiveClone)
	{
		const FIntPoint ClonePos = ActiveClone->GridMovement->GetGridPosition();
		APortal* ClonePortal = FindActivePortalAtPosition(ClonePos);
		if (ClonePortal)
		{
			const FIntPoint Dest = ClonePortal->TeleportActor(ActiveClone);
			if (Dest != ClonePos)
			{
				ActiveClone->GridMovement->TeleportToPosition(Dest);
				PreviousPositions.FindOrAdd(ActiveClone) = Dest;
			}
		}
	}
}

void APuzzleRoomManager::UpdatePressurePlates()
{
	if (!PlayerMovement) return;

	// Collecter les positions actuelles
	TMap<AActor*, FIntPoint> CurrentPositions;
	CurrentPositions.Add(PlayerMovement->GetOwner(), PlayerMovement->GetGridPosition());
	if (ActiveClone)
	{
		CurrentPositions.Add(ActiveClone, ActiveClone->GridMovement->GetGridPosition());
	}

	// Pour chaque plaque
	for (APressurePlate* Plate : PressurePlates)
	{
		if (!IsValid(Plate)) continue;

		const FIntPoint PlatePos = Plate->GetGridPosition();

		// Vérifier qui entre/sort
		for (auto& [Actor, CurrentPos] : CurrentPositions)
		{
			const FIntPoint* PrevPos = PreviousPositions.Find(Actor);
			const bool bWasOnPlate = PrevPos && (*PrevPos == PlatePos);
			const bool bIsOnPlate = (CurrentPos == PlatePos);

			if (bIsOnPlate && !bWasOnPlate)
			{
				Plate->OnActorEnter(Actor);
			}
			else if (!bIsOnPlate && bWasOnPlate)
			{
				Plate->OnActorExit(Actor);
			}
		}
	}

	// Mettre à jour le tracking
	PreviousPositions = CurrentPositions;
}

void APuzzleRoomManager::CheckCloneCollision()
{
	if (!ActiveClone || !PlayerMovement) return;

	const FIntPoint PlayerPos = PlayerMovement->GetGridPosition();
	const FIntPoint ClonePos = ActiveClone->GridMovement->GetGridPosition();

	if (PlayerPos == ClonePos)
	{
		UE_LOG(LogPuzzle, Log, TEXT("PuzzleRoomManager: Player collided with clone!"));
		OnPlayerDeath();
	}
}

bool APuzzleRoomManager::CheckWinCondition() const
{
	if (!PlayerMovement || !Sanctuary) return false;
	return PlayerMovement->GetGridPosition() == Sanctuary->GetGridPosition();
}

// ─── Clone Management ────────────────────────────

void APuzzleRoomManager::TrySpawnClone()
{
	// Le clone apparaît après StepsBeforeClone steps
	if (!ActiveClone && CurrentStep >= StepsBeforeClone && RetroCoherence && RetroCoherence->HasRecording())
	{
		SpawnClone();
	}
}

void APuzzleRoomManager::SpawnClone()
{
	if (!CloneClass || !Grid || !RetroCoherence)
	{
		return;
	}

	const FCloneRecording& Recording = RetroCoherence->GetRecording();
	const FIntPoint CloneSpawnPos = Recording.StartPosition;

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	const FVector SpawnLocation = Grid->GridToWorld(CloneSpawnPos);

	ActiveClone = GetWorld()->SpawnActor<ARetroCoherenceClone>(
		CloneClass, SpawnLocation, FRotator::ZeroRotator, SpawnParams);

	if (!ActiveClone)
	{
		UE_LOG(LogPuzzle, Error, TEXT("PuzzleRoomManager: Failed to spawn clone"));
		return;
	}

	ActiveClone->InitializeClone(Grid, CloneSpawnPos);
	ActiveClone->GridMovement->OnMoveCompleted.AddDynamic(this, &APuzzleRoomManager::OnAnyMoveCompleted);

	PreviousPositions.Add(ActiveClone, CloneSpawnPos);

	OnCloneSpawned.Broadcast();
	BP_OnCloneSpawned();

	UE_LOG(LogPuzzle, Log, TEXT("PuzzleRoomManager: Clone SPAWNED at (%d,%d)"),
		CloneSpawnPos.X, CloneSpawnPos.Y);
}

void APuzzleRoomManager::DestroyClone()
{
	if (!ActiveClone) return;

	if (ActiveClone->GridMovement)
	{
		ActiveClone->GridMovement->OnMoveCompleted.RemoveDynamic(this, &APuzzleRoomManager::OnAnyMoveCompleted);
	}

	PreviousPositions.Remove(ActiveClone);

	ActiveClone->Destroy();
	ActiveClone = nullptr;
}

// ─── Camera Management ───────────────────────────

void APuzzleRoomManager::OnCameraTransitionFinished()
{
	if (CurrentPhase == EPuzzlePhase::TransitioningIn)
	{
		StartPuzzleImmediate();
		OnCameraTransitionComplete.Broadcast();
	}
	else if (CurrentPhase == EPuzzlePhase::TransitioningOut)
	{
		CurrentPhase = EPuzzlePhase::Idle;
		OnCameraTransitionComplete.Broadcast();
	}
}

void APuzzleRoomManager::StartCameraTransitionIn()
{
	if (!PuzzleCamera) return;

	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (PC)
	{
		PuzzleCamera->TransitionToThisCamera(PC, CameraTransitionDuration);
	}
}

void APuzzleRoomManager::StartCameraTransitionOut()
{
	if (!PuzzleCamera) return;

	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (PC)
	{
		PuzzleCamera->TransitionBackToPlayer(PC, CameraTransitionDuration);
	}
}

// ─── Helpers ─────────────────────────────────────

APortal* APuzzleRoomManager::FindActivePortalAtPosition(FIntPoint Position) const
{
	for (APortal* Portal : Portals)
	{
		if (IsValid(Portal) && Portal->IsActive() && Portal->IsAtPosition(Position))
		{
			return Portal;
		}
	}
	return nullptr;
}

APressurePlate* APuzzleRoomManager::FindPlateAtPosition(FIntPoint Position) const
{
	for (APressurePlate* Plate : PressurePlates)
	{
		if (IsValid(Plate) && Plate->IsAtPosition(Position))
		{
			return Plate;
		}
	}
	return nullptr;
}

void APuzzleRoomManager::ResetAllPuzzleElements()
{
	for (APressurePlate* Plate : PressurePlates)
	{
		if (IsValid(Plate))
		{
			Plate->ResetPlate();
		}
	}

	for (APortal* Portal : Portals)
	{
		if (IsValid(Portal))
		{
			Portal->SetActive(Portal->bStartActive);
		}
	}

	for (ABridge* Bridge : Bridges)
	{
		if (IsValid(Bridge))
		{
			Bridge->ResetBridge();
		}
	}
}

void APuzzleRoomManager::BindSpikeEvents()
{
	for (ASpikes* Spike : SpikeZones)
	{
		if (IsValid(Spike))
		{
			Spike->OnActorKilled.AddDynamic(this, &APuzzleRoomManager::OnSpikeKilledActor);
		}
	}
}

void APuzzleRoomManager::OnSpikeKilledActor(ASpikes* Spike, AActor* Victim)
{
	// Vérifier si c'est le joueur
	if (PlayerMovement && Victim == PlayerMovement->GetOwner())
	{
		OnPlayerDeath();
	}
}
