// Sanctuary.h
// Esquant - End-of-puzzle sanctuary.
// Auto-snaps to grid via OnConstruction + BeginPlay.
// The player must reach this position to complete the puzzle.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Sanctuary.generated.h"

class APuzzleGrid;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnSanctuaryReached, ASanctuary*, Sanctuary, AActor*, Player);

UCLASS()
class ASanctuary : public AActor
{
	GENERATED_BODY()

public:
	ASanctuary();

protected:
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

public:
	// ─── API ──────────────────────────────────────
	
	/** Snaps the sanctuary to the grid */
	UFUNCTION(BlueprintCallable, Category = "Sanctuary")
	void SnapToGrid();

	/** Called when the player reaches the sanctuary */
	UFUNCTION(BlueprintCallable, Category = "Sanctuary")
	void OnPlayerReached(AActor* Player);

	/** Returns grid position */
	UFUNCTION(BlueprintPure, Category = "Sanctuary")
	FIntPoint GetGridPosition() const { return GridPosition; }

	/** Checks if a position matches the sanctuary */
	UFUNCTION(BlueprintPure, Category = "Sanctuary")
	bool IsAtPosition(FIntPoint Position) const { return GridPosition == Position; }

	// ─── Events ───────────────────────────────────

	UPROPERTY(BlueprintAssignable, Category = "Sanctuary|Events")
	FOnSanctuaryReached OnSanctuaryReached;

protected:
	// ─── Blueprint Events ─────────────────────────
	
	UFUNCTION(BlueprintImplementableEvent, Category = "Sanctuary", meta = (DisplayName = "On Player Reached"))
	void BP_OnPlayerReached(AActor* Player);

protected:
	// ─── Components ───────────────────────────────
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> SanctuaryMesh;

	// ─── Config ───────────────────────────────────

	/** Reference to the puzzle grid (REQUIRED) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sanctuary|Config", meta = (DisplayPriority = 1))
	TObjectPtr<APuzzleGrid> Grid;

	/** Grid position (X, Y) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sanctuary|Config", meta = (DisplayPriority = 2))
	FIntPoint GridPosition = FIntPoint::ZeroValue;

	/** Vertical offset */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sanctuary|Config")
	float ZOffset = 0.0f;
};
