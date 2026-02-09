// PuzzleTypes.h
// Esquant - Types partagés pour le système de puzzle.
// Structs et enums utilisés par la grille, les plaques, portails et la rétro-cohérence.

#pragma once

#include "CoreMinimal.h"
#include "PuzzleTypes.generated.h"

// Log category for all puzzle systems
DECLARE_LOG_CATEGORY_EXTERN(LogPuzzle, Log, All);

// ─────────────────────────────────────────────
// Forward Declarations
// ─────────────────────────────────────────────

class APuzzleGrid;
class APressurePlate;
class APortal;
class ABridge;
class ASpikes;
class ASanctuary;
class APuzzleCamera;

// ─────────────────────────────────────────────
// Enums
// ─────────────────────────────────────────────

/** Direction de déplacement sur la grille */
UENUM(BlueprintType)
enum class EPuzzleAction : uint8
{
	None       UMETA(DisplayName = "None"),
	MoveLeft   UMETA(DisplayName = "Move Left"),
	MoveRight  UMETA(DisplayName = "Move Right"),
	MoveUp     UMETA(DisplayName = "Move Up"),
	MoveDown   UMETA(DisplayName = "Move Down"),
	Teleport   UMETA(DisplayName = "Teleport"),
	Wait       UMETA(DisplayName = "Wait")
};

/** État du puzzle room */
UENUM(BlueprintType)
enum class EPuzzlePhase : uint8
{
	Idle              UMETA(DisplayName = "Idle"),
	Playing           UMETA(DisplayName = "Playing"),
	TransitioningIn   UMETA(DisplayName = "TransitioningIn"),
	TransitioningOut  UMETA(DisplayName = "TransitioningOut"),
	Completed         UMETA(DisplayName = "Completed"),
	Dead              UMETA(DisplayName = "Dead")
};

/** État du mouvement du joueur */
UENUM(BlueprintType)
enum class EPlayerMoveState : uint8
{
	Idle      UMETA(DisplayName = "Idle"),
	Moving    UMETA(DisplayName = "Moving"),
	Falling   UMETA(DisplayName = "Falling")
};

/** Type de plaque de pression */
UENUM(BlueprintType)
enum class EPlateType : uint8
{
	/** Plaque rouge : activation one-shot (juste passer dessus suffit) - pour réactiver les portails */
	OneShot    UMETA(DisplayName = "One Shot (Red)"),
	
	/** Plaque orange/bleue : activation hold (il faut rester dessus) - pour les ponts */
	Hold       UMETA(DisplayName = "Hold (Orange/Blue)")
};

/** Couleur visuelle de la plaque (purement cosmétique) */
UENUM(BlueprintType)
enum class EPlateColor : uint8
{
	Red,
	Orange,
	Blue,
	Green
};

/** Comportement à la fin d'un puzzle quand un suivant existe */
UENUM(BlueprintType)
enum class EPuzzleTransitionMode : uint8
{
	/** Retour au TPS entre les puzzles (le joueur explore avant d'entrer dans la zone suivante) */
	ReturnToTPS    UMETA(DisplayName = "Return to TPS"),
	
	/** Enchaînement direct vers le puzzle suivant (pas de retour au TPS) */
	ChainToNext    UMETA(DisplayName = "Chain to Next Puzzle")
};

// ─────────────────────────────────────────────
// Structs
// ─────────────────────────────────────────────

/** Action enregistrée pour la rétro-cohérence */
USTRUCT(BlueprintType)
struct FRecordedAction
{
	GENERATED_BODY()

	/** Type d'action effectuée */
	UPROPERTY(BlueprintReadOnly, Category = "RetroCoherence")
	EPuzzleAction Action = EPuzzleAction::None;

	/** Position sur la grille AVANT l'action */
	UPROPERTY(BlueprintReadOnly, Category = "RetroCoherence")
	FIntPoint FromPosition = FIntPoint::ZeroValue;

	/** Position sur la grille APRÈS l'action */
	UPROPERTY(BlueprintReadOnly, Category = "RetroCoherence")
	FIntPoint ToPosition = FIntPoint::ZeroValue;

	FRecordedAction() = default;

	FRecordedAction(EPuzzleAction InAction, FIntPoint InFrom, FIntPoint InTo)
		: Action(InAction), FromPosition(InFrom), ToPosition(InTo)
	{
	}
};

/** Enregistrement des actions pour le clone */
USTRUCT(BlueprintType)
struct FCloneRecording
{
	GENERATED_BODY()

	/** Toutes les actions enregistrées */
	UPROPERTY(BlueprintReadOnly, Category = "RetroCoherence")
	TArray<FRecordedAction> Actions;

	/** Position de départ du joueur */
	UPROPERTY(BlueprintReadOnly, Category = "RetroCoherence")
	FIntPoint StartPosition = FIntPoint::ZeroValue;

	void Reset()
	{
		Actions.Empty();
		StartPosition = FIntPoint::ZeroValue;
	}

	bool IsValid() const
	{
		return Actions.Num() > 0;
	}
};

/**
 * Configuration d'une salle de puzzle individuelle.
 * Chaque entrée dans le PuzzleRoomManager représente un puzzle complet
 * avec sa propre grille, éléments, caméra et configuration.
 */
USTRUCT(BlueprintType)
struct FPuzzleRoomConfig
{
	GENERATED_BODY()

	/** Nom de la salle (pour le debug et l'UI) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Room Config")
	FString RoomName = TEXT("Unnamed Room");

	/** Grille associée à ce puzzle */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Room Config")
	TObjectPtr<APuzzleGrid> Grid = nullptr;

	/** Plaques de pression de ce puzzle */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Room Config")
	TArray<TObjectPtr<APressurePlate>> PressurePlates;

	/** Portails de ce puzzle */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Room Config")
	TArray<TObjectPtr<APortal>> Portals;

	/** Ponts de ce puzzle */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Room Config")
	TArray<TObjectPtr<ABridge>> Bridges;

	/** Zones de spikes de ce puzzle */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Room Config")
	TArray<TObjectPtr<ASpikes>> SpikeZones;

	/** Sanctuaire (objectif) de ce puzzle */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Room Config")
	TObjectPtr<ASanctuary> Sanctuary = nullptr;

	/** Position de spawn du joueur sur la grille */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Room Config")
	FIntPoint PlayerSpawnPosition = FIntPoint(0, 0);

	/** Nombre de steps avant l'apparition du clone */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Room Config", meta = (ClampMin = "1"))
	int32 StepsBeforeClone = 10;

	/** Caméra du puzzle (optionnel — si nullptr, pas de transition caméra) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Room Config")
	TObjectPtr<APuzzleCamera> PuzzleCamera = nullptr;

	/** Durée de la transition caméra */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Room Config")
	float CameraTransitionDuration = 1.5f;

	/** Mode de transition à la fin de ce puzzle */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Room Config")
	EPuzzleTransitionMode TransitionMode = EPuzzleTransitionMode::ReturnToTPS;

	/** Vérifie si la config est valide (a au moins une grille et un sanctuaire) */
	bool IsValid() const
	{
		return Grid != nullptr && Sanctuary != nullptr;
	}
};