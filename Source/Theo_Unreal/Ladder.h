// Ladder.h
// Esquant - Ladder for vertical movement.
// Player can only move Up/Down when on a ladder.
// Stacked ladders: a single Up/Down traverses the entire column.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Ladder.generated.h"

class APuzzleGrid;

UCLASS()
class ALadder : public AActor
{
	GENERATED_BODY()

public:
	ALadder();

protected:
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

public:
	// ─── API ──────────────────────────────────────

	/** Snaps the ladder to the grid */
	UFUNCTION(BlueprintCallable, Category = "Ladder")
	void SnapToGrid();

	/** Returns grid position */
	UFUNCTION(BlueprintPure, Category = "Ladder")
	FIntPoint GetGridPosition() const { return GridPosition; }

	/** Checks if a position matches this ladder */
	UFUNCTION(BlueprintPure, Category = "Ladder")
	bool IsAtPosition(FIntPoint Position) const { return GridPosition == Position; }

protected:
	// ─── Components ───────────────────────────────

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> LadderMesh;

	// ─── Config ───────────────────────────────────

	/** Reference to the puzzle grid (REQUIRED) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ladder|Config", meta = (DisplayPriority = 1))
	TObjectPtr<APuzzleGrid> Grid;

	/** Grid position (X, Y) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ladder|Config", meta = (DisplayPriority = 2))
	FIntPoint GridPosition = FIntPoint::ZeroValue;

	/** Vertical offset */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ladder|Config")
	float ZOffset = 0.0f;
};
