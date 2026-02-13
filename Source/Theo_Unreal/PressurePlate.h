// PressurePlate.h
// Esquant - Pressure plate with two modes:
// - OneShot (Red): stepping on it once activates targets (reactivates portals)
// - Hold (Orange/Blue): must stay on it to keep targets active (for bridges)
// Auto-snaps to grid via OnConstruction + BeginPlay.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PuzzleTypes.h"
#include "PressurePlate.generated.h"

class APuzzleGrid;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnPlateStateChanged, APressurePlate*, Plate, bool, bIsActivated);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPlateTriggered, APressurePlate*, Plate);

UCLASS()
class APressurePlate : public AActor
{
	GENERATED_BODY()

public:
	APressurePlate();

protected:
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

public:
	// ─── API ──────────────────────────────────────
	
	/** 
	 * Called when an actor enters the plate.
	 * - OneShot: activates immediately and stays active
	 * - Hold: active while someone is on it
	 */
	UFUNCTION(BlueprintCallable, Category = "Pressure Plate")
	void OnActorEnter(AActor* Actor);

	/** 
	 * Called when an actor exits the plate.
	 * - OneShot: does nothing (stays active)
	 * - Hold: deactivates if no one is on it
	 */
	UFUNCTION(BlueprintCallable, Category = "Pressure Plate")
	void OnActorExit(AActor* Actor);

	/** Resets the plate to initial state */
	UFUNCTION(BlueprintCallable, Category = "Pressure Plate")
	void ResetPlate();

	/** Snaps the plate to the grid (at cell floor) */
	UFUNCTION(BlueprintCallable, Category = "Pressure Plate")
	void SnapToGrid();

	// ─── Queries ──────────────────────────────────
	
	UFUNCTION(BlueprintPure, Category = "Pressure Plate")
	bool IsActivated() const { return bIsActivated; }

	UFUNCTION(BlueprintPure, Category = "Pressure Plate")
	bool IsAtPosition(FIntPoint Position) const { return GridPosition == Position; }

	UFUNCTION(BlueprintPure, Category = "Pressure Plate")
	FIntPoint GetGridPosition() const { return GridPosition; }

	UFUNCTION(BlueprintPure, Category = "Pressure Plate")
	EPlateType GetPlateType() const { return PlateType; }

	UFUNCTION(BlueprintPure, Category = "Pressure Plate")
	EPlateColor GetPlateColor() const { return PlateColor; }

	UFUNCTION(BlueprintPure, Category = "Pressure Plate")
	int32 GetOccupantCount() const { return OccupantCount; }

	// ─── Events ───────────────────────────────────
	
	/** Broadcasted on state change (active/inactive) - for Hold plates */
	UPROPERTY(BlueprintAssignable, Category = "Pressure Plate|Events")
	FOnPlateStateChanged OnPlateStateChanged;

	/** Broadcasted when plate is triggered - for OneShot plates */
	UPROPERTY(BlueprintAssignable, Category = "Pressure Plate|Events")
	FOnPlateTriggered OnPlateTriggered;

protected:
	// ─── Blueprint Events ─────────────────────────
	
	UFUNCTION(BlueprintImplementableEvent, Category = "Pressure Plate", meta = (DisplayName = "On Activated"))
	void BP_OnActivated();

	UFUNCTION(BlueprintImplementableEvent, Category = "Pressure Plate", meta = (DisplayName = "On Deactivated"))
	void BP_OnDeactivated();

	UFUNCTION(BlueprintImplementableEvent, Category = "Pressure Plate", meta = (DisplayName = "On Triggered"))
	void BP_OnTriggered();

protected:
	// ─── Components ───────────────────────────────
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> PlateMesh;

	// ─── Config ───────────────────────────────────

	/** Reference to the puzzle grid (required for auto-snapping) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pressure Plate|Config", meta = (DisplayPriority = 1))
	TObjectPtr<APuzzleGrid> Grid;

	/** Grid position (X, Y). Change this to reposition. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pressure Plate|Config", meta = (DisplayPriority = 2))
	FIntPoint GridPosition = FIntPoint::ZeroValue;

	/** Plate type: OneShot (red) or Hold (orange/blue) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pressure Plate|Config")
	EPlateType PlateType = EPlateType::Hold;
	
	/** Visual plate color */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pressure Plate|Config")
	EPlateColor PlateColor = EPlateColor::Orange;

	/** Target actors to trigger (Portals for OneShot, Bridges for Hold) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pressure Plate|Config")
	TArray<TObjectPtr<AActor>> TargetActors;

	/** Vertical offset from cell floor (in cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pressure Plate|Config")
	float ZOffset = 0.0f;

	// ─── State ────────────────────────────────────
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Pressure Plate|State")
	bool bIsActivated = false;

	/** Number of actors currently on the plate */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Pressure Plate|State")
	int32 OccupantCount = 0;

	/** For OneShot: has been triggered this session */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Pressure Plate|State")
	bool bHasBeenTriggered = false;

private:
	void TriggerTargets(bool bActivated);
	void ActivatePlate();
	void DeactivatePlate();
};
