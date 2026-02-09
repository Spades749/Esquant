// PuzzleTriggerZone.h
// Esquant - Zone de déclenchement pour entrer dans une salle de puzzle.
// Quand le joueur entre dans la zone, elle signale au PuzzleRoomManager
// de démarrer le puzzle correspondant (par index).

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

	/** Référence au PuzzleRoomManager qui gère les puzzles */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Puzzle Trigger|Config")
	TObjectPtr<APuzzleRoomManager> PuzzleManager;

	/** Index du puzzle à démarrer dans la liste du PuzzleRoomManager */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Trigger|Config", meta = (ClampMin = "0"))
	int32 PuzzleIndex = 0;

	/** Désactiver la zone après le premier déclenchement ? (réactivable via ReactivateZone) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Trigger|Config")
	bool bOneShot = false;

	/** La zone est-elle active au démarrage ? */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Trigger|Config")
	bool bStartActive = true;

	// ─── API ─────────────────────────────────────

	/** Active/désactive la zone manuellement */
	UFUNCTION(BlueprintCallable, Category = "Puzzle Trigger")
	void SetZoneActive(bool bActive);

	/** Réactive la zone (utile pour les zones OneShot ou désactivées programmatiquement) */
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