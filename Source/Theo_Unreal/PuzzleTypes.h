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

/** Couleur indicatrice de la plaque de pression (pas de différence gameplay) */
UENUM(BlueprintType)
enum class EPressurePlateColor : uint8
{
	Orange UMETA(DisplayName = "Orange"),
	Blue   UMETA(DisplayName = "Blue"),
	Red    UMETA(DisplayName = "Red")
};

/** État du puzzle room */
UENUM(BlueprintType)
enum class EPuzzlePhase : uint8
{
	Idle       UMETA(DisplayName = "Idle"),
	Playing    UMETA(DisplayName = "Playing"),
	Replaying  UMETA(DisplayName = "Replaying"),
	TransitioningIn UMETA(DisplayName = "TransitioningIn"),
	TransitioningOut UMETA(DisplayName = "TransitioningOut"),
	Completed  UMETA(DisplayName = "Completed")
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

/** Enregistrement complet d'un round de puzzle */
USTRUCT(BlueprintType)
struct FRoundRecording
{
	GENERATED_BODY()

	/** Toutes les actions enregistrées pendant ce round */
	UPROPERTY(BlueprintReadOnly, Category = "RetroCoherence")
	TArray<FRecordedAction> Actions;

	/** Position de départ du joueur pour ce round */
	UPROPERTY(BlueprintReadOnly, Category = "RetroCoherence")
	FIntPoint StartPosition = FIntPoint::ZeroValue;

	/** Nombre d'étapes max avant l'apparition du clone */
	UPROPERTY(BlueprintReadOnly, Category = "RetroCoherence")
	int32 MaxSteps = 0;

	void Reset()
	{
		Actions.Empty();
		StartPosition = FIntPoint::ZeroValue;
		MaxSteps = 0;
	}
};
