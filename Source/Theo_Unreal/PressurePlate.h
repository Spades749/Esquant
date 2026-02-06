// PressurePlate.h
// Esquant - Plaque de pression avec deux modes :
// - OneShot (Rouge) : juste passer dessus suffit pour activer (réactive les portails)
// - Hold (Orange/Bleu) : il faut rester dessus pour maintenir l'activation (pour les ponts)
// Auto-snap sur la grille via OnConstruction + BeginPlay.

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
	 * Appelé quand un acteur entre sur la plaque.
	 * - OneShot : active immédiatement et reste activé
	 * - Hold : active tant qu'il y a quelqu'un dessus
	 */
	UFUNCTION(BlueprintCallable, Category = "Pressure Plate")
	void OnActorEnter(AActor* Actor);

	/** 
	 * Appelé quand un acteur quitte la plaque.
	 * - OneShot : ne fait rien (reste activé)
	 * - Hold : désactive si plus personne dessus
	 */
	UFUNCTION(BlueprintCallable, Category = "Pressure Plate")
	void OnActorExit(AActor* Actor);

	/** Réinitialise la plaque à son état initial */
	UFUNCTION(BlueprintCallable, Category = "Pressure Plate")
	void ResetPlate();

	/** Snap la plaque sur la grille (au sol de la cellule) */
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
	
	/** Broadcasted quand l'état change (activé/désactivé) - pour les plaques Hold */
	UPROPERTY(BlueprintAssignable, Category = "Pressure Plate|Events")
	FOnPlateStateChanged OnPlateStateChanged;

	/** Broadcasted quand la plaque est déclenchée - pour les plaques OneShot */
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

	/** Référence à la grille de puzzle (obligatoire pour le snap automatique) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pressure Plate|Config", meta = (DisplayPriority = 1))
	TObjectPtr<APuzzleGrid> Grid;

	/** Position sur la grille (X, Y). Modifiez cette valeur pour repositionner. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pressure Plate|Config", meta = (DisplayPriority = 2))
	FIntPoint GridPosition = FIntPoint::ZeroValue;

	/** Type de plaque : OneShot (rouge) ou Hold (orange/bleu) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pressure Plate|Config")
	EPlateType PlateType = EPlateType::Hold;
	
	/** Couleur visuelle de la plaque */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pressure Plate|Config")
	EPlateColor PlateColor = EPlateColor::Orange;

	/** Acteurs à déclencher (Portails pour OneShot, Ponts pour Hold) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pressure Plate|Config")
	TArray<TObjectPtr<AActor>> TargetActors;

	/** Décalage vertical par rapport au sol de la cellule (en cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pressure Plate|Config")
	float ZOffset = 0.0f;

	// ─── State ────────────────────────────────────
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Pressure Plate|State")
	bool bIsActivated = false;

	/** Nombre d'acteurs actuellement sur la plaque */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Pressure Plate|State")
	int32 OccupantCount = 0;

	/** Pour OneShot : a déjà été déclenchée cette session */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Pressure Plate|State")
	bool bHasBeenTriggered = false;

private:
	void TriggerTargets(bool bActivated);
	void ActivatePlate();
	void DeactivatePlate();
};
