// PuzzleTypes.h
// Esquant - Shared types for the puzzle system.
// Structs and enums used by the grid, plates, portals and retro-coherence.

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

/** Grid movement direction */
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

/** Puzzle room state */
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

/** Player movement state */
UENUM(BlueprintType)
enum class EPlayerMoveState : uint8
{
	Idle      UMETA(DisplayName = "Idle"),
	Moving    UMETA(DisplayName = "Moving"),
	Falling   UMETA(DisplayName = "Falling")
};

/** Pressure plate type */
UENUM(BlueprintType)
enum class EPlateType : uint8
{
	/** Red plate: one-shot activation (step on once) - reactivates portals */
	OneShot    UMETA(DisplayName = "One Shot (Red)"),
	
	/** Orange/blue plate: hold activation (must stay on) - for bridges */
	Hold       UMETA(DisplayName = "Hold (Orange/Blue)")
};

/** Visual plate color (purely cosmetic) */
UENUM(BlueprintType)
enum class EPlateColor : uint8
{
	Red,
	Orange,
	Blue,
	Green
};

/** End-of-puzzle behavior when a next puzzle exists */
UENUM(BlueprintType)
enum class EPuzzleTransitionMode : uint8
{
	/** Return to TPS between puzzles (player explores before entering next zone) */
	ReturnToTPS    UMETA(DisplayName = "Return to TPS"),
	
	/** Direct chaining to next puzzle (no TPS return) */
	ChainToNext    UMETA(DisplayName = "Chain to Next Puzzle")
};

// ─────────────────────────────────────────────
// Structs
// ─────────────────────────────────────────────

/** Recorded action for retro-coherence */
USTRUCT(BlueprintType)
struct FRecordedAction
{
	GENERATED_BODY()

	/** Performed action type */
	UPROPERTY(BlueprintReadOnly, Category = "RetroCoherence")
	EPuzzleAction Action = EPuzzleAction::None;

	/** Grid position BEFORE the action */
	UPROPERTY(BlueprintReadOnly, Category = "RetroCoherence")
	FIntPoint FromPosition = FIntPoint::ZeroValue;

	/** Grid position AFTER the action */
	UPROPERTY(BlueprintReadOnly, Category = "RetroCoherence")
	FIntPoint ToPosition = FIntPoint::ZeroValue;

	FRecordedAction() = default;

	FRecordedAction(EPuzzleAction InAction, FIntPoint InFrom, FIntPoint InTo)
		: Action(InAction), FromPosition(InFrom), ToPosition(InTo)
	{
	}
};

/** Clone action recording */
USTRUCT(BlueprintType)
struct FCloneRecording
{
	GENERATED_BODY()

	/** All recorded actions */
	UPROPERTY(BlueprintReadOnly, Category = "RetroCoherence")
	TArray<FRecordedAction> Actions;

	/** Player starting position */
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
 * Individual puzzle room configuration.
 * Each entry in PuzzleRoomManager represents a complete puzzle
 * with its own grid, elements, camera and configuration.
 */
USTRUCT(BlueprintType)
struct FPuzzleRoomConfig
{
	GENERATED_BODY()

	/** Room name (for debug and UI) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Room Config")
	FString RoomName = TEXT("Unnamed Room");

	/** Grid associated with this puzzle */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Room Config")
	TObjectPtr<APuzzleGrid> Grid = nullptr;

	/** Pressure plates for this puzzle */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Room Config")
	TArray<TObjectPtr<APressurePlate>> PressurePlates;

	/** Portals for this puzzle */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Room Config")
	TArray<TObjectPtr<APortal>> Portals;

	/** Bridges for this puzzle */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Room Config")
	TArray<TObjectPtr<ABridge>> Bridges;

	/** Spike zones for this puzzle */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Room Config")
	TArray<TObjectPtr<ASpikes>> SpikeZones;

	/** Sanctuary (objective) for this puzzle */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Room Config")
	TObjectPtr<ASanctuary> Sanctuary = nullptr;

	/** Player spawn position on the grid */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Room Config")
	FIntPoint PlayerSpawnPosition = FIntPoint(0, 0);

	/** Steps before clone spawn */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Room Config", meta = (ClampMin = "1"))
	int32 StepsBeforeClone = 10;

	/** Puzzle camera (optional - if nullptr, no camera transition) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Room Config")
	TObjectPtr<APuzzleCamera> PuzzleCamera = nullptr;

	/** Camera transition duration */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Room Config")
	float CameraTransitionDuration = 1.5f;

	/** Transition mode at the end of this puzzle */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Room Config")
	EPuzzleTransitionMode TransitionMode = EPuzzleTransitionMode::ReturnToTPS;

	/** Checks if config is valid (needs at least a grid and a sanctuary) */
	bool IsValid() const
	{
		return Grid != nullptr && Sanctuary != nullptr;
	}
};
