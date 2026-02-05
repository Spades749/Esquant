// PuzzleRoomManager.cpp
// Esquant - Orchestrateur complet du puzzle de rétro-cohérence.
//
// Séquence d'un pas :
// 1. RequestPlayerMove() → enregistre l'action, bouge joueur + clone
// 2. OnAnyMoveCompleted() × N → décremente PendingMoveCount
// 3. PendingMoveCount == 0 → ProcessStepResult()
// 4. ProcessStepResult() → portails, plaques, ponts, victoire, fin de round

#include "PuzzleRoomManager.h"
#include "PuzzleGrid.h"
#include "PressurePlate.h"
#include "Portal.h"
#include "Bridge.h"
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

	// Validation des références
	if (!Grid)
	{
		UE_LOG(LogPuzzle, Error, TEXT("PuzzleRoomManager [%s]: No Grid assigned!"), *GetName());
	}
	if (!CloneClass)
	{
		UE_LOG(LogPuzzle, Warning, TEXT("PuzzleRoomManager [%s]: No CloneClass assigned. Clone spawning will fail."), *GetName());
	}
	if (!PuzzleCamera)
	{
		UE_LOG(LogPuzzle, Warning, TEXT("PuzzleRoomManager [%s]: No PuzzleCamera assigned. Camera transitions disabled."), *GetName());
	}

	// Connecter le callback de la caméra
	if (PuzzleCamera)
	{
		PuzzleCamera->OnTransitionComplete.AddDynamic(this, &APuzzleRoomManager::OnCameraTransitionFinished);
	}

	UE_LOG(LogPuzzle, Log,
		TEXT("PuzzleRoomManager [%s]: Ready. Grid=%s, Plates=%d, Portals=%d, Bridges=%d, MaxSteps=%d, Sanctuary=(%d,%d)"),
		*GetName(), *GetNameSafe(Grid), PressurePlates.Num(), Portals.Num(), Bridges.Num(),
		MaxStepsPerRound, SanctuaryPosition.X, SanctuaryPosition.Y);
}

// ─── Public API ──────────────────────────────────

void APuzzleRoomManager::RegisterPlayerMovement(UGridMovementComponent* InPlayerMovement, URetroCoherenceComponent* InRetroCoherence)
{
	PlayerMovement = InPlayerMovement;
	RetroCoherence = InRetroCoherence;

	if (PlayerMovement)
	{
		PlayerMovement->OnMoveCompleted.AddDynamic(this, &APuzzleRoomManager::OnAnyMoveCompleted);
	}

	UE_LOG(LogPuzzle, Log, TEXT("PuzzleRoomManager: Player registered (Movement=%s, RetroCoherence=%s)"),
		*GetNameSafe(InPlayerMovement ? InPlayerMovement->GetOwner() : nullptr),
		*GetNameSafe(InRetroCoherence ? InRetroCoherence->GetOwner() : nullptr));
}

void APuzzleRoomManager::StartPuzzle()
{
	if (CurrentPhase != EPuzzlePhase::Idle)
	{
		UE_LOG(LogPuzzle, Warning, TEXT("PuzzleRoomManager: StartPuzzle called but phase is not Idle"));
		return;
	}

	if (!PlayerMovement || !RetroCoherence || !Grid)
	{
		UE_LOG(LogPuzzle, Error, TEXT("PuzzleRoomManager: Cannot start - missing references (Player=%d, RetroCoherence=%d, Grid=%d)"),
			PlayerMovement != nullptr, RetroCoherence != nullptr, Grid != nullptr);
		return;
	}

	// Démarrer la transition caméra si disponible
	if (PuzzleCamera)
	{
		CurrentPhase = EPuzzlePhase::TransitioningIn;
		StartCameraTransitionIn();
	}
	else
	{
		// Pas de caméra, démarrer directement
		StartPuzzleImmediate();
	}

	UE_LOG(LogPuzzle, Log, TEXT("PuzzleRoomManager: Puzzle START requested"));
}

void APuzzleRoomManager::StartPuzzleImmediate()
{
	CurrentRound = 0;
	CurrentPhase = EPuzzlePhase::Playing;

	StartNewRound();
	BP_OnPuzzleStarted();

	UE_LOG(LogPuzzle, Log, TEXT("PuzzleRoomManager: Puzzle STARTED (immediate)"));
}

void APuzzleRoomManager::ResetPuzzle()
{
	// Détruire le clone s'il existe
	DestroyClone();

	// Reset tous les éléments
	ResetAllPuzzleElements();

	// Reset les enregistrements
	if (RetroCoherence)
	{
		RetroCoherence->ClearAllRecordings();
	}

	// Reset le tracking de positions
	PreviousPositions.Empty();

	// Reset l'état
	CurrentPhase = EPuzzlePhase::Idle;
	CurrentRound = 0;
	CurrentStep = 0;
	PendingMoveCount = 0;

	// Replacer le joueur au spawn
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

	UE_LOG(LogPuzzle, Log, TEXT("PuzzleRoomManager: EXIT puzzle requested"));
}

void APuzzleRoomManager::RequestPlayerMove(EPuzzleAction Direction)
{
	// ─── Guards ──────────────────────────────────
	if (CurrentPhase != EPuzzlePhase::Playing)
	{
		UE_LOG(LogPuzzle, Verbose, TEXT("PuzzleRoomManager: Move rejected - not in Playing phase"));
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

	// ─── Enregistrer l'action du joueur ──────────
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

	// Mouvement simultané du clone (s'il existe)
	if (ActiveClone && RetroCoherence)
	{
		const EPuzzleAction CloneAction = RetroCoherence->GetPreviousActionAtStep(CurrentStep);
		if (ActiveClone->ExecuteAction(CloneAction))
		{
			PendingMoveCount++;
		}
	}

	// Si aucun mouvement en cours (tout bloqué), traiter directement
	if (PendingMoveCount == 0)
	{
		ProcessStepResult();
	}
}

// ─── Round Management ────────────────────────────

void APuzzleRoomManager::StartNewRound()
{
	CurrentRound++;
	CurrentStep = 0;

	// Détruire l'ancien clone
	DestroyClone();

	// Reset tous les éléments de puzzle pour le nouveau round
	ResetAllPuzzleElements();

	// Replacer le joueur au spawn
	PlayerMovement->Initialize(Grid, PlayerSpawnPosition);

	// Démarrer l'enregistrement
	RetroCoherence->StartRecording(PlayerSpawnPosition, MaxStepsPerRound);

	// Spawner le clone si on a un enregistrement du round précédent
	if (RetroCoherence->HasPreviousRecording())
	{
		SpawnClone();
	}

	// Initialiser le tracking de positions
	PreviousPositions.Empty();
	PreviousPositions.Add(PlayerMovement->GetOwner(), PlayerSpawnPosition);
	if (ActiveClone)
	{
		const FIntPoint CloneStart = RetroCoherence->GetPreviousRecording().StartPosition;
		PreviousPositions.Add(ActiveClone, CloneStart);
	}

	// Vérifier les plaques initiales (spawn sur une plaque ?)
	UpdatePressurePlates();

	OnRoundChanged.Broadcast(CurrentRound);
	BP_OnRoundStarted(CurrentRound);

	UE_LOG(LogPuzzle, Log, TEXT("PuzzleRoomManager: Round %d STARTED (Clone=%s)"),
		CurrentRound, ActiveClone ? TEXT("YES") : TEXT("NO"));
}

void APuzzleRoomManager::EndCurrentRound()
{
	// Arrêter l'enregistrement
	if (RetroCoherence)
	{
		RetroCoherence->StopRecording();
	}

	BP_OnRoundEnded(CurrentRound);

	UE_LOG(LogPuzzle, Log, TEXT("PuzzleRoomManager: Round %d ENDED"), CurrentRound);

	// Démarrer le round suivant
	StartNewRound();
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

void APuzzleRoomManager::ProcessStepResult()
{
	// 1. Vérifier les portails (téléportation)
	CheckPortals();

	// 2. Mettre à jour les plaques de pression
	UpdatePressurePlates();

	// 3. Vérifier la victoire
	if (CheckWinCondition())
	{
		CurrentPhase = EPuzzlePhase::Completed;
		OnPuzzleCompleted.Broadcast();
		BP_OnPuzzleCompleted();
		UE_LOG(LogPuzzle, Log, TEXT("PuzzleRoomManager: PUZZLE COMPLETED! Round %d, Step %d"), CurrentRound, CurrentStep);
		return;
	}

	// 4. Avancer le compteur d'étapes
	CurrentStep++;
	OnStepChanged.Broadcast(CurrentStep);

	UE_LOG(LogPuzzle, Verbose, TEXT("PuzzleRoomManager: Step %d/%d completed"), CurrentStep, MaxStepsPerRound);

	// 5. Fin de round ?
	if (CurrentStep >= MaxStepsPerRound)
	{
		EndCurrentRound();
	}
}

// ─── Element Checks ──────────────────────────────

void APuzzleRoomManager::CheckPortals()
{
	if (!PlayerMovement) return;

	// Vérifier le joueur
	const FIntPoint PlayerPos = PlayerMovement->GetGridPosition();
	APortal* PlayerPortal = FindActivePortalAtPosition(PlayerPos);
	if (PlayerPortal)
	{
		const FIntPoint Destination = PlayerPortal->TeleportActor(PlayerMovement->GetOwner());
		if (Destination != PlayerPos)
		{
			PlayerMovement->TeleportToPosition(Destination);
			UpdatePositionTracking(PlayerMovement->GetOwner(), Destination);
			UE_LOG(LogPuzzle, Log, TEXT("PuzzleRoomManager: Player teleported to (%d,%d)"), Destination.X, Destination.Y);
		}
	}

	// Vérifier le clone
	if (ActiveClone)
	{
		const FIntPoint ClonePos = ActiveClone->GridMovement->GetGridPosition();
		APortal* ClonePortal = FindActivePortalAtPosition(ClonePos);
		if (ClonePortal)
		{
			const FIntPoint Destination = ClonePortal->TeleportActor(ActiveClone);
			if (Destination != ClonePos)
			{
				ActiveClone->GridMovement->TeleportToPosition(Destination);
				UpdatePositionTracking(ActiveClone, Destination);
				UE_LOG(LogPuzzle, Log, TEXT("PuzzleRoomManager: Clone teleported to (%d,%d)"), Destination.X, Destination.Y);
			}
		}
	}
}

void APuzzleRoomManager::UpdatePressurePlates()
{
	if (!PlayerMovement) return;

	// Collecter les positions actuelles de tous les acteurs
	TMap<AActor*, FIntPoint> CurrentPositions;
	CurrentPositions.Add(PlayerMovement->GetOwner(), PlayerMovement->GetGridPosition());
	if (ActiveClone)
	{
		CurrentPositions.Add(ActiveClone, ActiveClone->GridMovement->GetGridPosition());
	}

	// Pour chaque plaque, vérifier si elle est occupée
	for (APressurePlate* Plate : PressurePlates)
	{
		if (!IsValid(Plate)) continue;

		bool bIsOccupied = false;
		AActor* Occupant = nullptr;

		// Vérifier si un acteur est sur cette plaque
		for (auto& [Actor, Position] : CurrentPositions)
		{
			if (Plate->IsAtPosition(Position))
			{
				bIsOccupied = true;
				Occupant = Actor;
				break;
			}
		}

		// Activer ou désactiver la plaque selon l'occupation
		if (bIsOccupied && !Plate->IsActivated())
		{
			Plate->Activate(Occupant);
		}
		else if (!bIsOccupied && Plate->IsActivated() && !Plate->GetStayActiveOnExit())
		{
			Plate->Deactivate();
		}
	}

	// Mettre à jour le tracking
	PreviousPositions = CurrentPositions;
}

bool APuzzleRoomManager::CheckWinCondition() const
{
	if (!PlayerMovement) return false;

	return PlayerMovement->GetGridPosition() == SanctuaryPosition;
}

// ─── Clone Management ────────────────────────────

void APuzzleRoomManager::SpawnClone()
{
	if (!CloneClass || !Grid || !RetroCoherence)
	{
		UE_LOG(LogPuzzle, Error, TEXT("PuzzleRoomManager: Cannot spawn clone (CloneClass=%d, Grid=%d, RetroCoherence=%d)"),
			CloneClass != nullptr, Grid != nullptr, RetroCoherence != nullptr);
		return;
	}

	const FRoundRecording& PreviousRecording = RetroCoherence->GetPreviousRecording();
	const FIntPoint CloneSpawnPos = PreviousRecording.StartPosition;

	// Spawn le clone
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

	// Connecter le callback de mouvement du clone
	ActiveClone->GridMovement->OnMoveCompleted.AddDynamic(this, &APuzzleRoomManager::OnAnyMoveCompleted);

	UE_LOG(LogPuzzle, Log, TEXT("PuzzleRoomManager: Clone spawned at (%d,%d) with %d recorded actions"),
		CloneSpawnPos.X, CloneSpawnPos.Y, PreviousRecording.Actions.Num());
}

void APuzzleRoomManager::DestroyClone()
{
	if (!ActiveClone) return;

	// Déconnecter le callback
	if (ActiveClone->GridMovement)
	{
		ActiveClone->GridMovement->OnMoveCompleted.RemoveDynamic(this, &APuzzleRoomManager::OnAnyMoveCompleted);
	}

	// Nettoyer le tracking
	PreviousPositions.Remove(ActiveClone);

	// Désactiver les plaques occupées par le clone
	APressurePlate* ClonePlate = FindPlateAtPosition(ActiveClone->GridMovement->GetGridPosition());
	if (ClonePlate)
	{
		ClonePlate->Deactivate();
	}

	ActiveClone->Destroy();
	ActiveClone = nullptr;

	UE_LOG(LogPuzzle, Log, TEXT("PuzzleRoomManager: Clone destroyed"));
}

// ─── Camera Management ───────────────────────────

void APuzzleRoomManager::OnCameraTransitionFinished()
{
	if (CurrentPhase == EPuzzlePhase::TransitioningIn)
	{
		// Transition entrée terminée, démarrer le puzzle
		StartPuzzleImmediate();
		OnCameraTransitionComplete.Broadcast();
	}
	else if (CurrentPhase == EPuzzlePhase::TransitioningOut)
	{
		// Transition sortie terminée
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
	// Reset toutes les plaques
	for (APressurePlate* Plate : PressurePlates)
	{
		if (IsValid(Plate))
		{
			Plate->ResetPlate();
		}
	}

	// Réactiver tous les portails à leur état initial
	for (APortal* Portal : Portals)
	{
		if (IsValid(Portal))
		{
			Portal->SetActive(Portal->bStartActive);
		}
	}

	// Reset tous les ponts
	for (ABridge* Bridge : Bridges)
	{
		if (IsValid(Bridge))
		{
			Bridge->ResetBridge();
		}
	}

	UE_LOG(LogPuzzle, Verbose, TEXT("PuzzleRoomManager: All puzzle elements reset"));
}

void APuzzleRoomManager::UpdatePositionTracking(AActor* Actor, FIntPoint NewPosition)
{
	if (Actor)
	{
		PreviousPositions.FindOrAdd(Actor) = NewPosition;
	}
}
