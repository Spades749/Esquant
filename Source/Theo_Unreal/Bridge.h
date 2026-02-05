// Bridge.h
// Esquant - Pont dynamique qui peut être activé/désactivé.
// Quand désactivé, la case devient non-walkable et le mesh devient invisible/transparent.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PuzzleTypes.h"
#include "TriggerableInterface.h"
#include "Bridge.generated.h"

class APuzzleGrid;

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

public:
	// ─── ITriggerableInterface ────────────────────
	virtual void OnTriggered_Implementation(bool bActivated, AActor* TriggerInstigator) override;

	// ─── API ──────────────────────────────────────
	
	/** Active le pont (walkable + visible) */
	UFUNCTION(BlueprintCallable, Category = "Bridge")
	void ActivateBridge();

	/** Désactive le pont (non-walkable + invisible/transparent) */
	UFUNCTION(BlueprintCallable, Category = "Bridge")
	void DeactivateBridge();

	/** Toggle l'état du pont */
	UFUNCTION(BlueprintCallable, Category = "Bridge")
	void ToggleBridge();

	/** Reset à l'état initial */
	UFUNCTION(BlueprintCallable, Category = "Bridge")
	void ResetBridge();

	/** Snap le pont sur la grille */
	UFUNCTION(BlueprintCallable, Category = "Bridge")
	void SnapToGrid(APuzzleGrid* Grid);

	// ─── Queries ──────────────────────────────────
	
	UFUNCTION(BlueprintPure, Category = "Bridge")
	bool IsActive() const { return bIsActive; }

	UFUNCTION(BlueprintPure, Category = "Bridge")
	bool IsAtPosition(FIntPoint Position) const { return GridPosition == Position; }

	UFUNCTION(BlueprintPure, Category = "Bridge")
	FIntPoint GetGridPosition() const { return GridPosition; }

	UFUNCTION(BlueprintPure, Category = "Bridge")
	EBridgeColor GetBridgeColor() const { return BridgeColor; }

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
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bridge|Config")
	EBridgeColor BridgeColor = EBridgeColor::Orange;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bridge|Config")
	FIntPoint GridPosition = FIntPoint::ZeroValue;

	/** Si true, le pont est walkable au départ */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bridge|Config")
	bool bStartActive = true;

	/** Référence à la grille pour modifier walkability */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bridge|Config")
	TObjectPtr<APuzzleGrid> OwningGrid;

	// ─── State ────────────────────────────────────
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bridge|State")
	bool bIsActive = true;

private:
	void UpdateGridWalkability();
	void UpdateVisuals();
};
