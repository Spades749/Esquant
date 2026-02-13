// Bridge.h
// Esquant - Dynamic bridge that can be toggled on/off.
// Auto-snaps to grid via OnConstruction + BeginPlay.
// When deactivated: invisible, no collision (player falls through).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PuzzleTypes.h"
#include "TriggerableInterface.h"
#include "Bridge.generated.h"

class APuzzleGrid;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnBridgeDeactivatedAtPosition, ABridge*, Bridge, FIntPoint, Position);

UENUM(BlueprintType)
enum class EBridgeColor : uint8
{
	Orange,
	Blue,
	Red,
	Green
};

UCLASS()
class ABridge : public AActor, public ITriggerableInterface
{
	GENERATED_BODY()

public:
	ABridge();

protected:
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

public:
	// ─── ITriggerableInterface ────────────────────
	virtual void OnTriggered_Implementation(bool bActivated, AActor* TriggerInstigator) override;

	// ─── API ──────────────────────────────────────
	
	/** Activates the bridge (visible + collision) */
	UFUNCTION(BlueprintCallable, Category = "Bridge")
	void ActivateBridge();

	/** Deactivates the bridge (invisible + no collision) */
	UFUNCTION(BlueprintCallable, Category = "Bridge")
	void DeactivateBridge();

	/** Toggles bridge state */
	UFUNCTION(BlueprintCallable, Category = "Bridge")
	void ToggleBridge();

	/** Resets to initial state */
	UFUNCTION(BlueprintCallable, Category = "Bridge")
	void ResetBridge();

	/** Snaps the bridge to the grid */
	UFUNCTION(BlueprintCallable, Category = "Bridge")
	void SnapToGrid();

	// ─── Queries ──────────────────────────────────
	
	UFUNCTION(BlueprintPure, Category = "Bridge")
	bool IsActive() const { return bIsActive; }

	UFUNCTION(BlueprintPure, Category = "Bridge")
	bool IsAtPosition(FIntPoint Position) const { return GridPosition == Position; }

	UFUNCTION(BlueprintPure, Category = "Bridge")
	FIntPoint GetGridPosition() const { return GridPosition; }

	UFUNCTION(BlueprintPure, Category = "Bridge")
	EBridgeColor GetBridgeColor() const { return BridgeColor; }

	/** Fired when bridge deactivates so the manager can recheck gravity */
	UPROPERTY(BlueprintAssignable, Category = "Bridge|Events")
	FOnBridgeDeactivatedAtPosition OnBridgeDeactivatedAtPosition;

protected:
	// ─── Blueprint Events ─────────────────────────
	
	UFUNCTION(BlueprintImplementableEvent, Category = "Bridge", meta = (DisplayName = "On Bridge Activated"))
	void BP_OnActivated();

	UFUNCTION(BlueprintImplementableEvent, Category = "Bridge", meta = (DisplayName = "On Bridge Deactivated"))
	void BP_OnDeactivated();

protected:
	// ─── Components ───────────────────────────────
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> BridgeMesh;

	// ─── Config ───────────────────────────────────

	/** Reference to the puzzle grid (REQUIRED) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bridge|Config", meta = (DisplayPriority = 1))
	TObjectPtr<APuzzleGrid> Grid;

	/** Grid position (X, Y) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bridge|Config", meta = (DisplayPriority = 2))
	FIntPoint GridPosition = FIntPoint::ZeroValue;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bridge|Config")
	EBridgeColor BridgeColor = EBridgeColor::Orange;

	/** If true, bridge starts active (visible + collision) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bridge|Config")
	bool bStartActive = true;

	/** Vertical offset */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bridge|Config")
	float ZOffset = 0.0f;

	// ─── State ────────────────────────────────────
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bridge|State")
	bool bIsActive = true;

private:
	void UpdateVisuals();
};
