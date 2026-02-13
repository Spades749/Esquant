// PuzzleRoomManager.cpp
// Esquant - Multi-puzzle retro-coherence orchestrator.
//
// Puzzle lifecycle:
// 1. RegisterPlayer() - once at BP BeginPlay
// 2. BeginPuzzle(Index) - triggered by PuzzleTriggerZone
//    a. Swap inputs (TPS -> Puzzle)
//    b. Camera transition (if configured)
//    c. StartPuzzleImmediate() - init grid, spawn player, recording
// 3. ProcessStepResult() at each step:
//    a. Move the clone
//    b. Simultaneous player/clone portals
//    c. Spikes, plates, collision, win check
// 4. HandlePuzzleCompleted() or EndPuzzle()
//    a. Return camera transition (if applicable)
//    b. Swap inputs (Puzzle -> TPS)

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
#include "EnhancedInputSubsystems.h"

// ─── Constructor ─────────────────────────────────

APuzzleRoomManager::APuzzleRoomManager()
{
	PrimaryActorTick.bCanEverTick = false;
}

// ─── Lifecycle ───────────────────────────────────

void APuzzleRoomManager::BeginPlay()
{
	Super::BeginPlay();

	// Validate configs at startup
	for (int32 i = 0; i < PuzzleRooms.Num(); i++)
	{
		const FPuzzleRoomConfig& Config = PuzzleRooms[i];
		if (!Config.IsValid())
		{
			UE_LOG(LogPuzzle, Warning, TEXT("PuzzleRoomManager [%s]: Room[%d] '%s' has invalid config (missing Grid or Sanctuary)"),
				*GetName(), i, *Config.RoomName);
		}
	}

	UE_LOG(LogPuzzle, Log, TEXT("PuzzleRoomManager [%s]: Ready with %d puzzle rooms. Waiting for BeginPuzzle()."),
		*GetName(), PuzzleRooms.Num());
}

// ─── Player Registration ─────────────────────────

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

	UE_LOG(LogPuzzle, Log, TEXT("PuzzleRoomManager: Player registered (Movement=%s, RetroCoherence=%s)"),
		*GetNameSafe(InPlayerMovement), *GetNameSafe(InRetroCoherence));
}

// ─── Puzzle Lifecycle ────────────────────────────

void APuzzleRoomManager::BeginPuzzle(int32 PuzzleIndex)
{
	// Validations
	if (CurrentPhase != EPuzzlePhase::Idle)
	{
		UE_LOG(LogPuzzle, Warning, TEXT("PuzzleRoomManager: BeginPuzzle(%d) called but already in phase %d"),
			PuzzleIndex, static_cast<int32>(CurrentPhase));
		return;
	}

	if (!PuzzleRooms.IsValidIndex(PuzzleIndex))
	{
		UE_LOG(LogPuzzle, Error, TEXT("PuzzleRoomManager: BeginPuzzle(%d) - invalid index (have %d rooms)"),
			PuzzleIndex, PuzzleRooms.Num());
		return;
	}

	if (!PlayerMovement || !RetroCoherence)
	{
		UE_LOG(LogPuzzle, Error, TEXT("PuzzleRoomManager: BeginPuzzle(%d) - player not registered yet!"), PuzzleIndex);
		return;
	}

	const FPuzzleRoomConfig& Config = PuzzleRooms[PuzzleIndex];
	if (!Config.IsValid())
	{
		UE_LOG(LogPuzzle, Error, TEXT("PuzzleRoomManager: BeginPuzzle(%d) '%s' - invalid config"), PuzzleIndex, *Config.RoomName);
		return;
	}

	// Activate puzzle
	CurrentPuzzleIndex = PuzzleIndex;

	UE_LOG(LogPuzzle, Log, TEXT("PuzzleRoomManager: === BEGIN PUZZLE [%d] '%s' ==="), PuzzleIndex, *Config.RoomName);

	// Swap inputs: TPS -> Puzzle
	ActivatePuzzleInputs();

	// Bind spike events for this puzzle
	BindSpikeEvents();

	// Setup RetroCoherence for this room
	RetroCoherence->SetMaxRecordedActions(Config.StepsBeforeClone);

	// Bind camera if configured
	UnbindCurrentCamera();
	CurrentPuzzleCamera = Config.PuzzleCamera;

	if (CurrentPuzzleCamera)
	{
		CurrentPuzzleCamera->OnTransitionComplete.AddDynamic(this, &APuzzleRoomManager::OnCameraTransitionFinished);
		CurrentPhase = EPuzzlePhase::TransitioningIn;
		StartCameraTransitionIn();
	}
	else
	{
		// No camera -> immediate start
		StartPuzzleImmediate();
	}

	BP_OnEnterPuzzleMode(PuzzleIndex);
}

void APuzzleRoomManager::StartPuzzleImmediate()
{
	if (!PuzzleRooms.IsValidIndex(CurrentPuzzleIndex)) return;
	const FPuzzleRoomConfig& Config = PuzzleRooms[CurrentPuzzleIndex];

	CurrentStep = 0;
	CloneStep = 0;
	CurrentPhase = EPuzzlePhase::Playing;

	ResetAllPuzzleElements();
	PlayerMovement->Initialize(Config.Grid, Config.PlayerSpawnPosition);
	RetroCoherence->StartRecording(Config.PlayerSpawnPosition);

	PreviousPositions.Empty();
	PreviousPositions.Add(PlayerMovement->GetOwner(), Config.PlayerSpawnPosition);

	UpdatePressurePlatesForActor(PlayerMovement->GetOwner(), Config.PlayerSpawnPosition, FIntPoint(-999, -999));

	OnPuzzleBegun.Broadcast(CurrentPuzzleIndex);
	BP_OnPuzzleStarted();

	UE_LOG(LogPuzzle, Log, TEXT("PuzzleRoomManager: Puzzle [%d] '%s' STARTED at spawn (%d,%d)"),
		CurrentPuzzleIndex, *Config.RoomName, Config.PlayerSpawnPosition.X, Config.PlayerSpawnPosition.Y);
}

void APuzzleRoomManager::EndPuzzle()
{
	if (CurrentPhase == EPuzzlePhase::Idle) return;

	const int32 EndedIndex = CurrentPuzzleIndex;
	
	UE_LOG(LogPuzzle, Log, TEXT("PuzzleRoomManager: === END PUZZLE [%d] ==="), EndedIndex);

	// Cleanup
	DestroyClone();
	if (RetroCoherence) { RetroCoherence->ClearRecording(); }
	PreviousPositions.Empty();

	// Unbind spike events for this puzzle
	UnbindSpikeEvents();

	// Events
	OnPuzzleEnded.Broadcast(EndedIndex);
	BP_OnExitPuzzleMode(EndedIndex);

	// Return camera transition
	if (CurrentPuzzleCamera)
	{
		CurrentPhase = EPuzzlePhase::TransitioningOut;
		StartCameraTransitionOut();
	}
	else
	{
		// No camera -> immediate TPS return
		CurrentPhase = EPuzzlePhase::Idle;
		CurrentPuzzleIndex = -1;
		DeactivatePuzzleInputs();
	}
}

void APuzzleRoomManager::ResetCurrentPuzzle()
{
	if (!PuzzleRooms.IsValidIndex(CurrentPuzzleIndex)) return;

	UE_LOG(LogPuzzle, Log, TEXT("PuzzleRoomManager: RESET puzzle [%d]"), CurrentPuzzleIndex);

	DestroyClone();
	ResetAllPuzzleElements();
	if (RetroCoherence) { RetroCoherence->ClearRecording(); }

	PreviousPositions.Empty();
	CurrentStep = 0;
	CloneStep = 0;

	const FPuzzleRoomConfig& Config = PuzzleRooms[CurrentPuzzleIndex];
	if (PlayerMovement && Config.Grid)
	{
		PlayerMovement->Initialize(Config.Grid, Config.PlayerSpawnPosition);
	}

	OnPuzzleReset.Broadcast();
	BP_OnPuzzleReset();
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
	UE_LOG(LogPuzzle, Log, TEXT("PuzzleRoomManager: Player DIED in puzzle [%d]"), CurrentPuzzleIndex);

	OnPlayerDied.Broadcast();
	BP_OnPlayerDied();

	// Auto-reset after delay
	FTimerHandle TimerHandle;
	GetWorld()->GetTimerManager().SetTimer(TimerHandle, [this]()
	{
		ResetCurrentPuzzle();
		StartPuzzleImmediate();
	}, 1.5f, false);
}

void APuzzleRoomManager::OnPlayerFellToDeath()
{
	UE_LOG(LogPuzzle, Log, TEXT("PuzzleRoomManager: Player fell to death!"));
	OnPlayerDeath();
}

// ─── Queries ─────────────────────────────────────

const FPuzzleRoomConfig* APuzzleRoomManager::GetCurrentRoomConfig() const
{
	if (PuzzleRooms.IsValidIndex(CurrentPuzzleIndex))
	{
		return &PuzzleRooms[CurrentPuzzleIndex];
	}
	return nullptr;
}

// ─── Step Processing ─────────────────────────────

void APuzzleRoomManager::OnPlayerMoveCompleted(FIntPoint NewPosition, EPuzzleAction Action)
{
	if (CurrentPhase == EPuzzlePhase::Playing)
	{
		ProcessStepResult();
	}
}

void APuzzleRoomManager::OnPlayerGridPositionChanged(FIntPoint NewPosition)
{
	if (CurrentPhase != EPuzzlePhase::Playing) return;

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
	const FPuzzleRoomConfig* Config = GetCurrentRoomConfig();
	if (!Config) return;

	const FIntPoint PrevPlayerPos = PreviousPositions.FindOrAdd(PlayerMovement->GetOwner());

	// ─── 1. Move clone (before portals) ───────────
	FIntPoint ClonePrevPos = FIntPoint(-999, -999);
	if (ActiveClone && !ActiveClone->HasFinishedAllActions())
	{
		ClonePrevPos = ActiveClone->GetGridPosition();
		MoveCloneStep();
	}

	// ─── 2. SIMULTANEOUS portals (player AND clone) ─
	ProcessPortalsSimultaneous();

	// ─── 3. Spikes check (after portals + gravity) ──
	if (Config->Grid && Config->Grid->HasSpikesAt(PlayerMovement->GetGridPosition()))
	{
		UE_LOG(LogPuzzle, Log, TEXT("PuzzleRoomManager: Player landed on spikes at (%d,%d)!"),
			PlayerMovement->GetGridPosition().X, PlayerMovement->GetGridPosition().Y);
		OnPlayerDeath();
		return;
	}

	// ─── 4. Pressure plates ──────────────────────────
	UpdatePressurePlatesForActor(PlayerMovement->GetOwner(), PlayerMovement->GetGridPosition(), PrevPlayerPos);
	PreviousPositions.FindOrAdd(PlayerMovement->GetOwner()) = PlayerMovement->GetGridPosition();

	if (ActiveClone && ClonePrevPos != FIntPoint(-999, -999))
	{
		const FIntPoint CloneFinalPos = ActiveClone->GetGridPosition();
		UpdatePressurePlatesForActor(ActiveClone, CloneFinalPos, ClonePrevPos);
		PreviousPositions.FindOrAdd(ActiveClone) = CloneFinalPos;
	}

	// ─── 5. Clone collision ──────────────────────────
	CheckCloneCollision();

	// ─── 6. Win check ────────────────────────────────
	if (CheckWinCondition())
	{
		CurrentPhase = EPuzzlePhase::Completed;
		OnPuzzleCompleted.Broadcast();
		BP_OnPuzzleCompleted();
		UE_LOG(LogPuzzle, Log, TEXT("PuzzleRoomManager: PUZZLE [%d] COMPLETED!"), CurrentPuzzleIndex);

		// Handle transition (chain or TPS return)
		HandlePuzzleCompleted();
		return;
	}

	// ─── 7. Advance step ─────────────────────────────
	CurrentStep++;
	OnStepChanged.Broadcast(CurrentStep);

	// ─── 8. Spawn clone if needed ────────────────────
	TrySpawnClone();

	UE_LOG(LogPuzzle, Verbose, TEXT("PuzzleRoomManager: Step %d completed"), CurrentStep);
}

void APuzzleRoomManager::HandlePuzzleCompleted()
{
	const FPuzzleRoomConfig* Config = GetCurrentRoomConfig();
	if (!Config) return;

	if (Config->TransitionMode == EPuzzleTransitionMode::ChainToNext && HasNextPuzzle())
	{
		// Direct chaining: cleanup current puzzle then launch next
		const int32 NextIndex = CurrentPuzzleIndex + 1;

		UE_LOG(LogPuzzle, Log, TEXT("PuzzleRoomManager: Chaining to next puzzle [%d]"), NextIndex);

		// Partial cleanup (keep puzzle inputs active)
		DestroyClone();
		if (RetroCoherence) { RetroCoherence->ClearRecording(); }
		PreviousPositions.Empty();
		UnbindSpikeEvents();
		UnbindCurrentCamera();

		// Launch next
		CurrentPhase = EPuzzlePhase::Idle;
		CurrentPuzzleIndex = -1;
		BeginPuzzle(NextIndex);
	}
	else
	{
		// Return to TPS
		EndPuzzle();
	}
}

// ─── Portal Processing (Simultaneous) ───────────

void APuzzleRoomManager::ProcessPortalsSimultaneous()
{
	if (!PlayerMovement) return;

	const FIntPoint PlayerPos = PlayerMovement->GetGridPosition();
	APortal* PlayerPortal = FindActivePortalAtPosition(PlayerPos);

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

	// Same cell -> collision, no teleportation
	if (PlayerPos == ClonePos)
	{
		return;
	}

	// Swap: player on portal A, clone on portal B, A<->B paired
	if (PlayerPortal && ClonePortal
		&& PlayerPortal->PairedPortal == ClonePortal
		&& ClonePortal->PairedPortal == PlayerPortal)
	{
		const FIntPoint PlayerDest = ClonePos;
		const FIntPoint CloneDest = PlayerPos;

		UE_LOG(LogPuzzle, Log,
			TEXT("PuzzleRoomManager: SIMULTANEOUS SWAP - Player (%d,%d)->(%d,%d), Clone (%d,%d)->(%d,%d)"),
			PlayerPos.X, PlayerPos.Y, PlayerDest.X, PlayerDest.Y,
			ClonePos.X, ClonePos.Y, CloneDest.X, CloneDest.Y);

		PlayerMovement->TeleportToPosition(PlayerDest);
		PreviousPositions.FindOrAdd(PlayerMovement->GetOwner()) = PlayerDest;

		ActiveClone->GridMovement->TeleportToPosition(CloneDest);
		PreviousPositions.FindOrAdd(ActiveClone) = CloneDest;

		PlayerPortal->NotifyTeleportFeedback(PlayerMovement->GetOwner());
		ClonePortal->NotifyTeleportFeedback(ActiveClone);

		PlayerPortal->DeactivatePair();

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

	// Standard case: independent processing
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
	const FPuzzleRoomConfig* Config = GetCurrentRoomConfig();
	if (!Config) return;

	for (APressurePlate* Plate : Config->PressurePlates)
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
	const FPuzzleRoomConfig* Config = GetCurrentRoomConfig();
	if (!Config || !PlayerMovement || !Config->Sanctuary) return false;
	return PlayerMovement->GetGridPosition() == Config->Sanctuary->GetGridPosition();
}

// ─── Clone Management ────────────────────────────

void APuzzleRoomManager::TrySpawnClone()
{
	const FPuzzleRoomConfig* Config = GetCurrentRoomConfig();
	if (!Config) return;

	if (!ActiveClone && CurrentStep >= Config->StepsBeforeClone && RetroCoherence && RetroCoherence->HasRecording())
	{
		SpawnClone();
	}
}

void APuzzleRoomManager::SpawnClone()
{
	const FPuzzleRoomConfig* Config = GetCurrentRoomConfig();
	if (!CloneClass || !Config || !Config->Grid || !RetroCoherence) return;

	const FCloneRecording& Recording = RetroCoherence->GetRecording();
	const FIntPoint CloneSpawnPos = Recording.StartPosition;

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	const FVector SpawnLocation = Config->Grid->GridToWorld(CloneSpawnPos);

	ActiveClone = GetWorld()->SpawnActor<ARetroCoherenceClone>(
		CloneClass, SpawnLocation, FRotator::ZeroRotator, SpawnParams);

	if (!ActiveClone)
	{
		UE_LOG(LogPuzzle, Error, TEXT("PuzzleRoomManager: Failed to spawn clone"));
		return;
	}

	ActiveClone->InitializeClone(Config->Grid, CloneSpawnPos);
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
	if (!ActiveClone || !RetroCoherence) return;

	const EPuzzleAction CloneAction = RetroCoherence->GetActionAtStep(CloneStep);
	const FIntPoint CloneDestination = RetroCoherence->GetDestinationAtStep(CloneStep);

	if (CloneAction == EPuzzleAction::None)
	{
		UE_LOG(LogPuzzle, Log, TEXT("PuzzleRoomManager: Clone has no more actions (step %d)"), CloneStep);
		return;
	}

	ActiveClone->ExecuteAction(CloneAction, CloneDestination);
	CloneStep++;

	// Broadcast for UI du bandeau d'actions
	OnCloneStepAdvanced.Broadcast(CloneStep - 1, CloneAction);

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
		UnbindCurrentCamera();
		CurrentPhase = EPuzzlePhase::Idle;
		CurrentPuzzleIndex = -1;
		DeactivatePuzzleInputs();
		OnCameraTransitionComplete.Broadcast();
	}
}

void APuzzleRoomManager::StartCameraTransitionIn()
{
	if (!CurrentPuzzleCamera) return;
	const FPuzzleRoomConfig* Config = GetCurrentRoomConfig();
	if (!Config) return;

	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (PC) { CurrentPuzzleCamera->TransitionToThisCamera(PC, Config->CameraTransitionDuration); }
}

void APuzzleRoomManager::StartCameraTransitionOut()
{
	if (!CurrentPuzzleCamera) return;
	const FPuzzleRoomConfig* Config = GetCurrentRoomConfig();
	const float Duration = Config ? Config->CameraTransitionDuration : 1.5f;

	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (PC) { CurrentPuzzleCamera->TransitionBackToPlayer(PC, Duration); }
}

void APuzzleRoomManager::UnbindCurrentCamera()
{
	if (CurrentPuzzleCamera)
	{
		CurrentPuzzleCamera->OnTransitionComplete.RemoveDynamic(this, &APuzzleRoomManager::OnCameraTransitionFinished);
		CurrentPuzzleCamera = nullptr;
	}
}

// ─── Input Management ────────────────────────────

void APuzzleRoomManager::ActivatePuzzleInputs()
{
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!PC) return;

	UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer());
	if (!Subsystem) return;

	// Remove TPS mapping
	if (TPSMappingContext)
	{
		Subsystem->RemoveMappingContext(TPSMappingContext);
		UE_LOG(LogPuzzle, Log, TEXT("PuzzleRoomManager: Removed TPS MappingContext"));
	}

	// Add Puzzle mapping
	if (PuzzleMappingContext)
	{
		Subsystem->AddMappingContext(PuzzleMappingContext, PuzzleMappingPriority);
		UE_LOG(LogPuzzle, Log, TEXT("PuzzleRoomManager: Added Puzzle MappingContext (priority=%d)"), PuzzleMappingPriority);
	}
}

void APuzzleRoomManager::DeactivatePuzzleInputs()
{
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!PC) return;

	UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer());
	if (!Subsystem) return;

	// Remove Puzzle mapping
	if (PuzzleMappingContext)
	{
		Subsystem->RemoveMappingContext(PuzzleMappingContext);
		UE_LOG(LogPuzzle, Log, TEXT("PuzzleRoomManager: Removed Puzzle MappingContext"));
	}

	// Restore TPS mapping
	if (TPSMappingContext)
	{
		Subsystem->AddMappingContext(TPSMappingContext, TPSMappingPriority);
		UE_LOG(LogPuzzle, Log, TEXT("PuzzleRoomManager: Restored TPS MappingContext (priority=%d)"), TPSMappingPriority);
	}
}

// ─── Helpers ─────────────────────────────────────

APortal* APuzzleRoomManager::FindActivePortalAtPosition(FIntPoint Position) const
{
	const FPuzzleRoomConfig* Config = GetCurrentRoomConfig();
	if (!Config) return nullptr;

	for (APortal* Portal : Config->Portals)
	{
		if (IsValid(Portal) && Portal->IsActive() && Portal->IsAtPosition(Position))
			return Portal;
	}
	return nullptr;
}

APressurePlate* APuzzleRoomManager::FindPlateAtPosition(FIntPoint Position) const
{
	const FPuzzleRoomConfig* Config = GetCurrentRoomConfig();
	if (!Config) return nullptr;

	for (APressurePlate* Plate : Config->PressurePlates)
	{
		if (IsValid(Plate) && Plate->IsAtPosition(Position))
			return Plate;
	}
	return nullptr;
}

void APuzzleRoomManager::ResetAllPuzzleElements()
{
	const FPuzzleRoomConfig* Config = GetCurrentRoomConfig();
	if (!Config) return;

	for (APressurePlate* Plate : Config->PressurePlates) { if (IsValid(Plate)) Plate->ResetPlate(); }
	for (APortal* Portal : Config->Portals) { if (IsValid(Portal)) Portal->SetActive(Portal->bStartActive); }
	for (ABridge* Bridge : Config->Bridges) { if (IsValid(Bridge)) Bridge->ResetBridge(); }
}

void APuzzleRoomManager::BindSpikeEvents()
{
	const FPuzzleRoomConfig* Config = GetCurrentRoomConfig();
	if (!Config) return;

	for (ASpikes* Spike : Config->SpikeZones)
	{
		if (IsValid(Spike))
		{
			Spike->OnActorKilled.AddDynamic(this, &APuzzleRoomManager::OnSpikeKilledActor);
		}
	}

	// Bind bridge deactivation events for gravity recheck
	for (ABridge* Bridge : Config->Bridges)
	{
		if (IsValid(Bridge))
		{
			Bridge->OnBridgeDeactivatedAtPosition.AddDynamic(this, &APuzzleRoomManager::OnBridgeDeactivated);
		}
	}
}

void APuzzleRoomManager::UnbindSpikeEvents()
{
	const FPuzzleRoomConfig* Config = GetCurrentRoomConfig();
	if (!Config) return;

	for (ASpikes* Spike : Config->SpikeZones)
	{
		if (IsValid(Spike))
		{
			Spike->OnActorKilled.RemoveDynamic(this, &APuzzleRoomManager::OnSpikeKilledActor);
		}
	}

	// Unbind bridge deactivation events
	for (ABridge* Bridge : Config->Bridges)
	{
		if (IsValid(Bridge))
		{
			Bridge->OnBridgeDeactivatedAtPosition.RemoveDynamic(this, &APuzzleRoomManager::OnBridgeDeactivated);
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

void APuzzleRoomManager::OnBridgeDeactivated(ABridge* Bridge, FIntPoint Position)
{
	if (CurrentPhase != EPuzzlePhase::Playing) return;

	UE_LOG(LogPuzzle, Log, TEXT("PuzzleRoomManager: Bridge deactivated at (%d,%d) - rechecking gravity"),
		Position.X, Position.Y);

	// Recheck gravity for the player if they are on this cell
	if (PlayerMovement && PlayerMovement->CanAcceptInput()
		&& PlayerMovement->GetGridPosition() == Position)
	{
		if (PlayerMovement->CheckAndApplyGravity())
		{
			UE_LOG(LogPuzzle, Log, TEXT("PuzzleRoomManager: Player falling from deactivated bridge at (%d,%d)"),
				Position.X, Position.Y);
		}
	}

	// Recheck gravity for the clone if it is on this cell
	if (ActiveClone && ActiveClone->GridMovement
		&& ActiveClone->GridMovement->CanAcceptInput()
		&& ActiveClone->GetGridPosition() == Position)
	{
		if (ActiveClone->GridMovement->CheckAndApplyGravity())
		{
			// Instant teleport to landing position for clone
			ActiveClone->GridMovement->TeleportToPosition(ActiveClone->GridMovement->GetGridPosition());

			UE_LOG(LogPuzzle, Log, TEXT("PuzzleRoomManager: Clone falling from deactivated bridge at (%d,%d)"),
				Position.X, Position.Y);
		}
	}
}
