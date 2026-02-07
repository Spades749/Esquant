// PuzzleRoomManager.cpp
// Esquant - Orchestrateur du puzzle HSR-like.
//
// Séquence d'un step :
// 1. RequestPlayerMove() → bouge joueur
// 2. OnPlayerMoveCompleted() → traite le résultat (appelé APRÈS chute si gravité)
// 3. ProcessStepResult() → portails, plaques, clone, victoire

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
		
		// Connecter l'événement de mort par chute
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

	if (RetroCoherence)
	{
		RetroCoherence->ClearRecording();
	}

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
	if (CurrentPhase != EPuzzlePhase::Playing)
	{
		return;
	}

	if (!PlayerMovement || !PlayerMovement->CanAcceptInput())
	{
		return;
	}

	const FIntPoint PlayerPosBefore = PlayerMovement->GetGridPosition();

	if (!PlayerMovement->MoveInDirection(Direction))
	{
		return;
	}

	// Enregistrer la DIRECTION (pas la position post-portail/gravité)
	const FIntPoint PlayerPosAfter = PlayerMovement->GetGridPosition();
	if (RetroCoherence && !RetroCoherence->IsRecordingComplete())
	{
		RetroCoherence->RecordAction(Direction, PlayerPosBefore, PlayerPosAfter);
	}

	// NOTE: La gravité est vérifiée automatiquement dans FinishMove du 
	// GridMovementComponent. OnMoveCompleted sera broadcasted APRÈS 
	// l'atterrissage si le joueur a dû tomber.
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
	// Ce callback est appelé APRÈS la chute si gravité,
	// donc la position du joueur est déjà la bonne.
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

	// 1. Portails pour le joueur
	CheckPortalsForActor(PlayerMovement->GetOwner(), PlayerMovement);

	// 2. Plaques de pression pour le joueur
	UpdatePressurePlatesForActor(PlayerMovement->GetOwner(), PlayerMovement->GetGridPosition(), PrevPlayerPos);
	PreviousPositions.FindOrAdd(PlayerMovement->GetOwner()) = PlayerMovement->GetGridPosition();

	// 3. Bouger le clone (s'il existe)
	if (ActiveClone && !ActiveClone->HasFinishedAllActions())
	{
		MoveClone();
	}

	// 4. Collision avec clone
	CheckCloneCollision();

	// 5. Victoire ?
	if (CheckWinCondition())
	{
		CurrentPhase = EPuzzlePhase::Completed;
		OnPuzzleCompleted.Broadcast();
		BP_OnPuzzleCompleted();
		UE_LOG(LogPuzzle, Log, TEXT("PuzzleRoomManager: PUZZLE COMPLETED!"));
		return;
	}

	// 6. Avancer le step
	CurrentStep++;
	OnStepChanged.Broadcast(CurrentStep);

	// 7. Spawn clone si nécessaire
	TrySpawnClone();

	UE_LOG(LogPuzzle, Verbose, TEXT("PuzzleRoomManager: Step %d completed"), CurrentStep);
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
	CloneStep = 0;

	PreviousPositions.Add(ActiveClone, CloneSpawnPos);

	UpdatePressurePlatesForActor(ActiveClone, CloneSpawnPos, FIntPoint(-999, -999));

	OnCloneSpawned.Broadcast();
	BP_OnCloneSpawned();

	UE_LOG(LogPuzzle, Log, TEXT("PuzzleRoomManager: Clone SPAWNED at (%d,%d)"),
		CloneSpawnPos.X, CloneSpawnPos.Y);
}

void APuzzleRoomManager::MoveClone()
{
	if (!ActiveClone || !RetroCoherence) return;

	const EPuzzleAction CloneAction = RetroCoherence->GetActionAtStep(CloneStep);
	const FIntPoint CloneDestination = RetroCoherence->GetDestinationAtStep(CloneStep);

	if (CloneAction == EPuzzleAction::None)
	{
		UE_LOG(LogPuzzle, Log, TEXT("PuzzleRoomManager: Clone has no more actions (step %d)"), CloneStep);
		return;
	}

	const FIntPoint ClonePrevPos = ActiveClone->GetGridPosition();

	// Le clone exécute l'action instantanément (pas d'interpolation).
	// ExecuteAction utilise MoveInDirectionInstant + CheckAndApplyGravity
	// en interne, donc le clone se déplace depuis SA position avec la 
	// direction enregistrée et subit la gravité.
	ActiveClone->ExecuteAction(CloneAction, CloneDestination);

	const FIntPoint CloneNewPos = ActiveClone->GetGridPosition();

	// Portails pour le clone
	CheckPortalsForActor(ActiveClone, ActiveClone->GridMovement);

	// Après un portail, appliquer la gravité à nouveau
	// (le portail peut téléporter vers une case sans sol)
	if (ActiveClone->GridMovement)
	{
		ActiveClone->GridMovement->CheckAndApplyGravity();
		// Si le clone est tombé après le portail, snap instant
		if (ActiveClone->GridMovement->IsFalling())
		{
			const FIntPoint LandPos = ActiveClone->GridMovement->GetGridPosition();
			ActiveClone->GridMovement->TeleportToPosition(LandPos);
		}
	}

	// Plaques de pression pour le clone
	// On utilise ClonePrevPos (d'avant le mouvement) vs la position actuelle
	const FIntPoint CloneFinalPos = ActiveClone->GetGridPosition();
	UpdatePressurePlatesForActor(ActiveClone, CloneFinalPos, ClonePrevPos);
	PreviousPositions.FindOrAdd(ActiveClone) = CloneFinalPos;

	CloneStep++;

	UE_LOG(LogPuzzle, Verbose, TEXT("PuzzleRoomManager: Clone executed step %d: (%d,%d) -> (%d,%d)"),
		CloneStep - 1, ClonePrevPos.X, ClonePrevPos.Y, CloneFinalPos.X, CloneFinalPos.Y);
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
	if (PlayerMovement && Victim == PlayerMovement->GetOwner())
	{
		OnPlayerDeath();
	}
}