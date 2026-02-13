// Spikes.h
// Esquant - Kill zone (spikes) that kills the player and resets the puzzle.
// Placed below the puzzle to punish falls.
// Uses a BoxComponent with Pawn channel overlap.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PuzzleTypes.h"
#include "Spikes.generated.h"

class APuzzleGrid;
class UBoxComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnActorKilled, ASpikes*, Spikes, AActor*, Victim);

UCLASS()
class ASpikes : public AActor
{
	GENERATED_BODY()

public:
	ASpikes();

protected:
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

public:
	// ─── API ──────────────────────────────────────

	/** Snaps the spikes to the grid */
	UFUNCTION(BlueprintCallable, Category = "Spikes")
	void SnapToGrid();

	// ─── Queries ──────────────────────────────────

	UFUNCTION(BlueprintPure, Category = "Spikes")
	FIntPoint GetGridPosition() const { return GridPosition; }

	UFUNCTION(BlueprintPure, Category = "Spikes")
	bool IsAtPosition(FIntPoint Position) const { return GridPosition == Position; }

	// ─── Events ───────────────────────────────────

	/** Broadcasted when an actor is killed */
	UPROPERTY(BlueprintAssignable, Category = "Spikes|Events")
	FOnActorKilled OnActorKilled;

protected:
	// ─── Blueprint Events ─────────────────────────

	UFUNCTION(BlueprintImplementableEvent, Category = "Spikes", meta = (DisplayName = "On Actor Killed"))
	void BP_OnActorKilled(AActor* Victim);

protected:
	// ─── Components ───────────────────────────────

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> SpikesMesh;

	/** Kill zone detection box */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBoxComponent> KillZone;

	// ─── Config ───────────────────────────────────

	/** Reference to the puzzle grid */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spikes|Config", meta = (DisplayPriority = 1))
	TObjectPtr<APuzzleGrid> Grid;

	/** Grid position (X, Y) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spikes|Config", meta = (DisplayPriority = 2))
	FIntPoint GridPosition = FIntPoint::ZeroValue;

	/** Vertical offset */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spikes|Config")
	float ZOffset = 0.0f;

	/** Tag for killable actors (empty = all Pawns) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spikes|Config")
	FName KillableTag = NAME_None;

private:
	UFUNCTION()
	void OnKillZoneBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	void TryKillActor(AActor* Actor);
};
