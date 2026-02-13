// PuzzlePlatform.h
// Esquant - Visual platform for the puzzle.
// Auto-snaps to grid via OnConstruction + BeginPlay.
// Physical collision enabled for player gravity.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PuzzlePlatform.generated.h"

class APuzzleGrid;

UCLASS()
class APuzzlePlatform : public AActor
{
	GENERATED_BODY()

public:
	APuzzlePlatform();

protected:
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

public:
	// ─── API ──────────────────────────────────────
	
	/** Snaps the platform to the grid (at cell floor) */
	UFUNCTION(BlueprintCallable, Category = "Platform")
	void SnapToGrid();

	/** Returns grid position */
	UFUNCTION(BlueprintPure, Category = "Platform")
	FIntPoint GetGridPosition() const { return GridPosition; }

protected:
	// ─── Components ───────────────────────────────
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> PlatformMesh;

	// ─── Config ───────────────────────────────────
	
	/** Reference to the puzzle grid (REQUIRED for snapping) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Platform|Config", meta = (DisplayPriority = 1))
	TObjectPtr<APuzzleGrid> Grid;

	/** Grid position (X, Y). Change this to auto-reposition. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Platform|Config", meta = (DisplayPriority = 2))
	FIntPoint GridPosition = FIntPoint::ZeroValue;

	/** Vertical offset from cell floor (in cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Platform|Config")
	float ZOffset = 0.0f;

	/** Enable physical collision (for player to walk on) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Platform|Config")
	bool bEnableCollision = true;
};
