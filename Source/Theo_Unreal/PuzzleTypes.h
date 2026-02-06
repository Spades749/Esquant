// PuzzleTypes.h
// Esquant - Types partagés pour le système de puzzle
// Structs et enums utilisés par la grille, les plaques, portails et la rétro-cohérence.

#pragma once

#include "CoreMinimal.h"
#include "PuzzleTypes.generated.h"

// Log category for all puzzle systems
DECLARE_LOG_CATEGORY_EXTERN(LogPuzzle, Log, All);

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
