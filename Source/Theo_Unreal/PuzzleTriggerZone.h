// PuzzleTriggerZone.h
// Esquant - Trigger zone to enter a puzzle room.
// When the player enters, it signals the PuzzleRoomManager
// to start the corresponding puzzle (by index).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PuzzleTriggerZone.generated.h"

class APuzzleRoomManager;
class UBoxComponent;

UCLASS(BlueprintType)
class THEO_UNREAL_API APuzzleTriggerZone : public AActor
{
	GENERATED_BODY()

public:
	APuzzleTriggerZone();

protected:
	virtual void BeginPlay() override;

public:
	// ─── Config ───────────────────────────────────

	/** Reference to the PuzzleRoomManager handling puzzles */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Puzzle Trigger|Config")
	TObjectPtr<APuzzleRoomManager> PuzzleManager;

	/** Index of the puzzle to start in PuzzleRoomManager's list */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Trigger|Config", meta = (ClampMin = "0"))
	int32 PuzzleIndex = 0;

	/** Disable zone after first trigger? (re-enable via ReactivateZone) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Trigger|Config")
	bool bOneShot = false;

	/** Is the zone active at start? */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Trigger|Config")
	bool bStartActive = true;

	// ─── API ─────────────────────────────────────

	/** Manually enable/disable the zone */
	UFUNCTION(BlueprintCallable, Category = "Puzzle Trigger")
	void SetZoneActive(bool bActive);

	/** Reactivates the zone (useful for OneShot or programmatically disabled zones) */
	UFUNCTION(BlueprintCallable, Category = "Puzzle Trigger")
	void ReactivateZone();

	UFUNCTION(BlueprintPure, Category = "Puzzle Trigger")
	bool IsZoneActive() const { return bIsActive; }

protected:
	// ─── Blueprint Events ─────────────────────────

	UFUNCTION(BlueprintImplementableEvent, Category = "Puzzle Trigger", meta = (DisplayName = "On Player Entered Zone"))
	void BP_OnPlayerEnteredZone(AActor* Player);

	UFUNCTION(BlueprintImplementableEvent, Category = "Puzzle Trigger", meta = (DisplayName = "On Player Exited Zone"))
	void BP_OnPlayerExitedZone(AActor* Player);

	// ─── Components ──────────────────────────────

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBoxComponent> TriggerBox;

private:
	UFUNCTION()
	void OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
		bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnOverlapEnd(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	bool bIsActive = true;
	bool bHasTriggered = false;
};
