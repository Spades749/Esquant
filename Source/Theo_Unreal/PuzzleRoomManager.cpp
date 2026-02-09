// PuzzleRoomManager.cpp
// Esquant - Orchestrateur du puzzle HSR-like.
//
// Séquence d'un step :
// 1. RequestPlayerMove() → bouge joueur (gravité incluse)
// 2. OnPlayerMoveCompleted() → ProcessStepResult()
// 3. ProcessStepResult() :
//    a. Déplacer le clone
//    b. Portails simultanés (swap si joueur et clone sur paire opposée)
//    c. Gravité post-portail
//    d. Spikes check
//    e. Plaques de pression
//    f. Collision clone
//    g. Victoire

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

	if (!Grid)
	{
		UE_LOG(LogPuzzle, Error, TEXT("PuzzleRoomManager [%s]: No Grid assigned!"), *GetName());
	}
	if (!CloneClass)
	{
		UE_LOG(LogPuzzle, Warning, TEXT("PuzzleRoomManager [%s]: No CloneClass assigned."), *GetName());
	}

	if (PuzzleCamera)
	{
		PuzzleCamera->OnTransitionComplete.AddDynamic(this, &APuzzleRoomManager::OnCameraTransitionFinished);
	}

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
		PlayerMovement->OnMoveCompleted.AddDynamic(this, &APuzzleRoomManager::OnPlayerMoveCompleted);
		PlayerMovement->OnGridPositionChanged.AddDynamic(this, &APuzzleRoomManager::OnPlayerGridPositionChanged);
		PlayerMovement->OnFellToDeath.AddDynamic(this, &APuzzleRoomManager::OnPlayerFellToDeath);
	}

	if (RetroCoherence)
	{
		RetroCoherence->SetMaxRecordedActions(StepsBeforeClone);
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
	CloneStep = 0;
	CurrentPhase = EPuzzlePhase::Playing;

	ResetAllPuzzleElements();
	PlayerMovement->Initialize(Grid, PlayerSpawnPosition);
	RetroCoherence->StartRecording(PlayerSpawnPosition);

	PreviousPositions.Empty();
	PreviousPositions.Add(PlayerMovement->GetOwner(), PlayerSpawnPosition);

	UpdatePressurePlatesForActor(PlayerMovement->GetOwner(), PlayerSpawnPosition, FIntPoint(-999, -999));

	BP_OnPuzzleStarted();
	UE_LOG(LogPuzzle, Log, TEXT("PuzzleRoomManager: Puzzle STARTED"));
}

void APuzzleRoomManager::ResetPuzzle()
{
	DestroyClone();
	ResetAllPuzzleElements();

	if (RetroCoherence) { RetroCoherence->ClearRecording(); }

	PreviousPositions.Empty();
	CurrentPhase = EPuzzlePhase::Idle;
	CurrentStep = 0;
	CloneStep = 0;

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
	if (CurrentPhase != EPuzzlePhase::Playing) return;
	if (!PlayerMovement || !PlayerMovement->CanAcceptInput()) return;

	const FIntPoint PlayerPosBefore = PlayerMovement->GetGridPosition();

	if (!PlayerMovement->MoveInDirection(Direction)) return;

	const FIntPoint PlayerPosAfter = PlayerMovement->GetGridPosition();
	if (RetroCoherence && !RetroCoherence->IsRecordingComplete())
	{
		RetroCoherence->RecordAction(Direction, PlayerPosBefore, PlayerPosAfter);
	}
}

void APuzzleRoomManager::OnPlayerDeath()
{
	if (CurrentPhase != EPuzzlePhase::Playing) return;

	CurrentPhase = EPuzzlePhase::Dead;
	UE_LOG(LogPuzzle, Log, TEXT("PuzzleRoomManager: Player DIED"));

	OnPlayerDied.Broadcast();
	BP_OnPlayerDied();

	FTimerHandle TimerHandle;
	GetWorld()->GetTimerManager().SetTimer(TimerHandle, [this]()
	{
		ResetPuzzle();
		StartPuzzleImmediate();
	}, 1.5f, false);
}

void APuzzleRoomManager::OnPlayerFellToDeath()
{
	UE_LOG(LogPuzzle, Log, TEXT("PuzzleRoomManager: Player fell to death!"));
	OnPlayerDeath();
}

// ─── Step Processing ─────────────────────────────

void APuzzleRoomManager::OnPlayerMoveCompleted(FIntPoint NewPosition, EPuzzleAction Action)
{
	ProcessStepResult();
}

void APuzzleRoomManager::OnPlayerGridPositionChanged(FIntPoint NewPosition)
{
	if (PlayerMovement)
	{
		const FIntPoint PrevPos = PreviousPositions.FindOrAdd(PlayerMovement->GetOwner());
		UpdatePressurePlatesForActor(PlayerMovement->GetOwner(), NewPosition, PrevPos);
		PreviousPositions.FindOrAdd(PlayerMovement->GetOwner()) = NewPosition;
	}
}

void APuzzleRoomManager::ProcessStepResult()
{
	if (!PlayerMovement) return;

	const FIntPoint PrevPlayerPos = PreviousPositions.FindOrAdd(PlayerMovement->GetOwner());

	// ─── 1. Déplacer le clone (avant les portails) ───────
	FIntPoint ClonePrevPos = FIntPoint(-999, -999);
	if (ActiveClone && !ActiveClone->HasFinishedAllActions())
	{
		ClonePrevPos = ActiveClone->GetGridPosition();
		MoveCloneStep();
	}

	// ─── 2. Portails SIMULTANÉS (joueur ET clone) ─────────
	// Gère le swap quand joueur et clone sont sur une paire de portails opposés,
	// et la collision si les deux sont sur le même portail.
	ProcessPortalsSimultaneous();

	// ─── 3. Spikes check (après portails + gravité) ───────
	if (Grid && Grid->HasSpikesAt(PlayerMovement->GetGridPosition()))
	{
		UE_LOG(LogPuzzle, Log, TEXT("PuzzleRoomManager: Player landed on spikes at (%d,%d)!"),
			PlayerMovement->GetGridPosition().X, PlayerMovement->GetGridPosition().Y);
		OnPlayerDeath();
		return;
	}

	// ─── 4. Plaques de pression ───────────────────────────
	UpdatePressurePlatesForActor(PlayerMovement->GetOwner(), PlayerMovement->GetGridPosition(), PrevPlayerPos);
	PreviousPositions.FindOrAdd(PlayerMovement->GetOwner()) = PlayerMovement->GetGridPosition();

	if (ActiveClone && ClonePrevPos != FIntPoint(-999, -999))
	{
		const FIntPoint CloneFinalPos = ActiveClone->GetGridPosition();
		UpdatePressurePlatesForActor(ActiveClone, CloneFinalPos, ClonePrevPos);
		PreviousPositions.FindOrAdd(ActiveClone) = CloneFinalPos;
	}

	// ─── 5. Collision avec clone ──────────────────────────
	CheckCloneCollision();

	// ─── 6. Victoire ? ────────────────────────────────────
	if (CheckWinCondition())
	{
		CurrentPhase = EPuzzlePhase::Completed;
		OnPuzzleCompleted.Broadcast();
		BP_OnPuzzleCompleted();
		UE_LOG(LogPuzzle, Log, TEXT("PuzzleRoomManager: PUZZLE COMPLETED!"));
		return;
	}

	// ─── 7. Avancer le step ───────────────────────────────
	CurrentStep++;
	OnStepChanged.Broadcast(CurrentStep);

	// ─── 8. Spawn clone si nécessaire ─────────────────────
	TrySpawnClone();

	UE_LOG(LogPuzzle, Verbose, TEXT("PuzzleRoomManager: Step %d completed"), CurrentStep);
}

// ─── Portal Processing (Simultaneous) ───────────

void APuzzleRoomManager::ProcessPortalsSimultaneous()
{
	if (!PlayerMovement) return;

	const FIntPoint PlayerPos = PlayerMovement->GetGridPosition();
	APortal* PlayerPortal = FindActivePortalAtPosition(PlayerPos);

	// --- Pas de clone actif ou clone terminé → traitement simple du joueur ---
	const bool bCloneActive = ActiveClone && !ActiveClone->HasFinishedAllActions();
	if (!bCloneActive)
	{
		if (PlayerPortal)
		{
			const FIntPoint Dest = PlayerPortal->TeleportActor(PlayerMovement->GetOwner());
			if (Dest != PlayerPos)
			{
				PlayerMovement->TeleportToPosition(Dest);
				PreviousPositions.FindOrAdd(PlayerMovement->GetOwner()) = Dest;
			}
		}
		return;
	}

	const FIntPoint ClonePos = ActiveClone->GetGridPosition();
	APortal* ClonePortal = FindActivePortalAtPosition(ClonePos);

	// --- Cas : les deux sont sur la MÊME case ---
	// La collision sera détectée dans CheckCloneCollision, on ne téléporte personne.
	if (PlayerPos == ClonePos)
	{
		return;
	}

	// --- Cas SWAP : joueur sur portail A, clone sur portail B, A et B sont jumelés ---
	if (PlayerPortal && ClonePortal
		&& PlayerPortal->PairedPortal == ClonePortal
		&& ClonePortal->PairedPortal == PlayerPortal)
	{
		// Swap simultané : on intervertit les positions
		const FIntPoint PlayerDest = ClonePos;
		const FIntPoint CloneDest = PlayerPos;

		UE_LOG(LogPuzzle, Log,
			TEXT("PuzzleRoomManager: SIMULTANEOUS SWAP - Player (%d,%d)->(%d,%d), Clone (%d,%d)->(%d,%d)"),
			PlayerPos.X, PlayerPos.Y, PlayerDest.X, PlayerDest.Y,
			ClonePos.X, ClonePos.Y, CloneDest.X, CloneDest.Y);

		// Téléporter les deux simultanément
		PlayerMovement->TeleportToPosition(PlayerDest);
		PreviousPositions.FindOrAdd(PlayerMovement->GetOwner()) = PlayerDest;

		ActiveClone->GridMovement->TeleportToPosition(CloneDest);
		PreviousPositions.FindOrAdd(ActiveClone) = CloneDest;

		// Feedback des portails (sans désactiver via TeleportActor)
		PlayerPortal->NotifyTeleportFeedback(PlayerMovement->GetOwner());
		ClonePortal->NotifyTeleportFeedback(ActiveClone);

		// Désactiver la paire après le swap
		PlayerPortal->DeactivatePair();

		// Gravité post-portail pour les deux
		PlayerMovement->CheckAndApplyGravity();
		if (PlayerMovement->IsFalling())
		{
			PlayerMovement->TeleportToPosition(PlayerMovement->GetGridPosition());
		}

		ActiveClone->GridMovement->CheckAndApplyGravity();
		if (ActiveClone->GridMovement->IsFalling())
		{
			ActiveClone->GridMovement->TeleportToPosition(ActiveClone->GridMovement->GetGridPosition());
		}

		return;
	}

	// --- Cas standard : traitement indépendant (pas sur la même paire) ---
	if (PlayerPortal)
	{
		const FIntPoint Dest = PlayerPortal->TeleportActor(PlayerMovement->GetOwner());
		if (Dest != PlayerPos)
		{
			PlayerMovement->TeleportToPosition(Dest);
			PreviousPositions.FindOrAdd(PlayerMovement->GetOwner()) = Dest;
		}
	}

	if (ClonePortal)
	{
		const FIntPoint Dest = ClonePortal->TeleportActor(ActiveClone);
		if (Dest != ClonePos)
		{
			ActiveClone->GridMovement->TeleportToPosition(Dest);
			PreviousPositions.FindOrAdd(ActiveClone) = Dest;
		}
	}

	// Gravité post-portail pour le clone
	if (ActiveClone && ActiveClone->GridMovement)
	{
		ActiveClone->GridMovement->CheckAndApplyGravity();
		if (ActiveClone->GridMovement->IsFalling())
		{
			ActiveClone->GridMovement->TeleportToPosition(ActiveClone->GridMovement->GetGridPosition());
		}
	}
}

// ─── Element Checks ──────────────────────────────

void APuzzleRoomManager::CheckPortalsForActor(AActor* Actor, UGridMovementComponent* Movement)
{
	if (!Actor || !Movement) return;

	const FIntPoint Pos = Movement->GetGridPosition();
	APortal* Portal = FindActivePortalAtPosition(Pos);
	
	if (Portal)
	{
		const FIntPoint Dest = Portal->TeleportActor(Actor);
		if (Dest != Pos)
		{
			Movement->TeleportToPosition(Dest);
			PreviousPositions.FindOrAdd(Actor) = Dest;

			UE_LOG(LogPuzzle, Log, TEXT("PuzzleRoomManager: [%s] teleported from (%d,%d) to (%d,%d)"),
				*Actor->GetName(), Pos.X, Pos.Y, Dest.X, Dest.Y);
		}
	}
}

void APuzzleRoomManager::UpdatePressurePlatesForActor(AActor* Actor, FIntPoint CurrentPos, FIntPoint PrevPos)
{
	if (!Actor) return;

	for (APressurePlate* Plate : PressurePlates)
	{
		if (!IsValid(Plate)) continue;

		const FIntPoint PlatePos = Plate->GetGridPosition();
		const bool bWasOnPlate = (PrevPos == PlatePos);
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

void APuzzleRoomManager::CheckCloneCollision()
{
	if (!ActiveClone || !PlayerMovement) return;

	const FIntPoint PlayerPos = PlayerMovement->GetGridPosition();
	const FIntPoint ClonePos = ActiveClone->GetGridPosition();

	if (PlayerPos == ClonePos)
	{
		UE_LOG(LogPuzzle, Log, TEXT("PuzzleRoomManager: Player collided with clone at (%d,%d)!"),
			PlayerPos.X, PlayerPos.Y);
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
	if (!ActiveClone && CurrentStep >= StepsBeforeClone && RetroCoherence && RetroCoherence->HasRecording())
	{
		SpawnClone();
	}
}

void APuzzleRoomManager::SpawnClone()
{
	if (!CloneClass || !Grid || !RetroCoherence) return;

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
	CloneStep = 0;

	PreviousPositions.Add(ActiveClone, CloneSpawnPos);

	UpdatePressurePlatesForActor(ActiveClone, CloneSpawnPos, FIntPoint(-999, -999));

	OnCloneSpawned.Broadcast();
	BP_OnCloneSpawned();

	UE_LOG(LogPuzzle, Log, TEXT("PuzzleRoomManager: Clone SPAWNED at (%d,%d)"),
		CloneSpawnPos.X, CloneSpawnPos.Y);
}

void APuzzleRoomManager::MoveCloneStep()
{
	// Déplace le clone d'un step. NE vérifie PAS les portails/plaques ici.
	// Les portails et plaques sont vérifiés dans ProcessStepResult après 
	// que le joueur ET le clone aient bougé.
	if (!ActiveClone || !RetroCoherence) return;

	const EPuzzleAction CloneAction = RetroCoherence->GetActionAtStep(CloneStep);
	const FIntPoint CloneDestination = RetroCoherence->GetDestinationAtStep(CloneStep);

	if (CloneAction == EPuzzleAction::None)
	{
		UE_LOG(LogPuzzle, Log, TEXT("PuzzleRoomManager: Clone has no more actions (step %d)"), CloneStep);
		return;
	}

	// ExecuteAction déplace le clone instantanément (direction + gravité)
	ActiveClone->ExecuteAction(CloneAction, CloneDestination);

	CloneStep++;

	UE_LOG(LogPuzzle, Verbose, TEXT("PuzzleRoomManager: Clone executed step %d -> (%d,%d)"),
		CloneStep - 1, ActiveClone->GetGridPosition().X, ActiveClone->GetGridPosition().Y);
}

void APuzzleRoomManager::DestroyClone()
{
	if (!ActiveClone) return;

	const FIntPoint ClonePos = ActiveClone->GetGridPosition();
	UpdatePressurePlatesForActor(ActiveClone, FIntPoint(-999, -999), ClonePos);

	PreviousPositions.Remove(ActiveClone);

	ActiveClone->Destroy();
	ActiveClone = nullptr;
	CloneStep = 0;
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
	if (PC) { PuzzleCamera->TransitionToThisCamera(PC, CameraTransitionDuration); }
}

void APuzzleRoomManager::StartCameraTransitionOut()
{
	if (!PuzzleCamera) return;
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (PC) { PuzzleCamera->TransitionBackToPlayer(PC, CameraTransitionDuration); }
}

// ─── Helpers ─────────────────────────────────────

APortal* APuzzleRoomManager::FindActivePortalAtPosition(FIntPoint Position) const
{
	for (APortal* Portal : Portals)
	{
		if (IsValid(Portal) && Portal->IsActive() && Portal->IsAtPosition(Position))
			return Portal;
	}
	return nullptr;
}

APressurePlate* APuzzleRoomManager::FindPlateAtPosition(FIntPoint Position) const
{
	for (APressurePlate* Plate : PressurePlates)
	{
		if (IsValid(Plate) && Plate->IsAtPosition(Position))
			return Plate;
	}
	return nullptr;
}

void APuzzleRoomManager::ResetAllPuzzleElements()
{
	for (APressurePlate* Plate : PressurePlates) { if (IsValid(Plate)) Plate->ResetPlate(); }
	for (APortal* Portal : Portals) { if (IsValid(Portal)) Portal->SetActive(Portal->bStartActive); }
	for (ABridge* Bridge : Bridges) { if (IsValid(Bridge)) Bridge->ResetBridge(); }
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
	if (PlayerMovement && Victim == PlayerMovement->GetOwner())
	{
		OnPlayerDeath();
	}
}