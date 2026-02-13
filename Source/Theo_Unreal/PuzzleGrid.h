// PuzzleGrid.h
// Esquant - Puzzle grid for tile-based movement.
// Handles grid <-> world coordinate conversion.
// Manages ladders, platforms, bridges and spikes for logical gravity.
// Side-view mapping: Grid X = World X (horizontal), Grid Y = World Z (vertical).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PuzzleTypes.h"
#include "PuzzleGrid.generated.h"

class ALadder;
class APuzzlePlatform;
class ABridge;
class ASpikes;

UCLASS(BlueprintType)
class THEO_UNREAL_API APuzzleGrid : public AActor
{
	GENERATED_BODY()

public:
	APuzzleGrid();

	// ─── Configuration ───────────────────────────

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grid|Config", meta = (ClampMin = "50.0"))
	float CellSize = 200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid|Config")
	TArray<TObjectPtr<ALadder>> Ladders;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid|Config")
	TArray<TObjectPtr<APuzzlePlatform>> Platforms;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid|Config")
	TArray<TObjectPtr<ABridge>> Bridges;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid|Config")
	TArray<TObjectPtr<ASpikes>> SpikeZones;

	// ─── Grid Utilities ──────────────────────────

	UFUNCTION(BlueprintPure, Category = "Grid")
	FVector GridToWorld(FIntPoint GridPos) const;

	UFUNCTION(BlueprintPure, Category = "Grid")
	FVector GridToWorldFloor(FIntPoint GridPos, float ZOffset = 0.0f) const;

	UFUNCTION(BlueprintPure, Category = "Grid")
	FIntPoint WorldToGrid(FVector WorldPos) const;

	UFUNCTION(BlueprintPure, Category = "Grid")
	float GetCellSize() const { return CellSize; }

	UFUNCTION(BlueprintPure, Category = "Grid")
	static FIntPoint DirectionToVector(EPuzzleAction Direction);

	// ─── Ladders ─────────────────────────────────

	UFUNCTION(BlueprintPure, Category = "Grid|Ladder")
	bool HasLadderAt(FIntPoint Position) const;

	UFUNCTION(BlueprintPure, Category = "Grid|Ladder")
	FIntPoint GetLadderTopDestination(FIntPoint FromPosition) const;

	UFUNCTION(BlueprintPure, Category = "Grid|Ladder")
	FIntPoint GetLadderBottomDestination(FIntPoint FromPosition) const;

	// ─── Platforms / Gravity ─────────────────────

	/** Checks if there is ground at this position (platform or active bridge) */
	UFUNCTION(BlueprintPure, Category = "Grid|Platform")
	bool HasGroundAt(FIntPoint Position) const;

	/** Checks if there are spikes at this position */
	UFUNCTION(BlueprintPure, Category = "Grid|Platform")
	bool HasSpikesAt(FIntPoint Position) const;

	/**
	 * Finds the landing position below a given position.
	 * Looks for ground (platform/bridge) OR spikes.
	 * @return Landing position, or (-1,-1) if infinite fall
	 */
	UFUNCTION(BlueprintPure, Category = "Grid|Platform")
	FIntPoint FindLandingPosition(FIntPoint Position) const;

	// ─── Debug ───────────────────────────────────

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid|Debug")
	bool bDrawDebugGrid = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid|Debug", meta = (EditCondition = "bDrawDebugGrid", ClampMin = "1", ClampMax = "32"))
	int32 DebugGridWidth = 10;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid|Debug", meta = (EditCondition = "bDrawDebugGrid", ClampMin = "1", ClampMax = "32"))
	int32 DebugGridHeight = 10;

	UFUNCTION(BlueprintCallable, Category = "Grid|Debug")
	void DrawDebugGrid() const;

protected:
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Grid|Components")
	TObjectPtr<USceneComponent> SceneRoot;

	static const TMap<EPuzzleAction, FIntPoint> DirectionVectors;
};
