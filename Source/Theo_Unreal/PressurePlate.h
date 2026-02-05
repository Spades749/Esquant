// PressurePlate.h
// Esquant - Plaque de pression avec support pour ponts et comportement "hold".
// Peut cibler des portails ET des ponts via l'interface ITriggerableInterface.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PuzzleTypes.h"
#include "PressurePlate.generated.h"

UENUM(BlueprintType)
enum class EPlateColor : uint8
{
	Orange,
	Blue,
	Red,
	Green
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnPlateStateChanged, APressurePlate*, Plate, bool, bIsActivated);

UCLASS()
class APressurePlate : public AActor
{
	GENERATED_BODY()

public:
	APressurePlate();

protected:
	virtual void BeginPlay() override;

public:
	// ─── API ──────────────────────────────────────
	
	/** Active la plaque (appelé quand un acteur marche dessus) */
	UFUNCTION(BlueprintCallable, Category = "Pressure Plate")
	void Activate(AActor* Activator);

	/** Désactive la plaque (appelé quand l'acteur quitte) */
	UFUNCTION(BlueprintCallable, Category = "Pressure Plate")
	void Deactivate();

	/** Réinitialise la plaque à son état initial */
	UFUNCTION(BlueprintCallable, Category = "Pressure Plate")
	void ResetPlate();

	/** Snap la plaque sur la grille */
	UFUNCTION(BlueprintCallable, Category = "Pressure Plate")
	void SnapToGrid(class APuzzleGrid* Grid);

	// ─── Queries ──────────────────────────────────
	
	UFUNCTION(BlueprintPure, Category = "Pressure Plate")
	bool IsActivated() const { return bIsActivated; }

	UFUNCTION(BlueprintPure, Category = "Pressure Plate")
	bool IsAtPosition(FIntPoint Position) const { return GridPosition == Position; }

	UFUNCTION(BlueprintPure, Category = "Pressure Plate")
	FIntPoint GetGridPosition() const { return GridPosition; }

	UFUNCTION(BlueprintPure, Category = "Pressure Plate")
	EPlateColor GetPlateColor() const { return PlateColor; }

	UFUNCTION(BlueprintPure, Category = "Pressure Plate")
	bool GetStayActiveOnExit() const { return bStayActiveOnExit; }

	UFUNCTION(BlueprintPure, Category = "Pressure Plate")
	int32 GetOccupantCount() const { return OccupantCount; }

	// ─── Events ───────────────────────────────────
	
	UPROPERTY(BlueprintAssignable, Category = "Pressure Plate|Events")
	FOnPlateStateChanged OnPlateStateChanged;

protected:
	// ─── Blueprint Events ─────────────────────────
	
	UFUNCTION(BlueprintImplementableEvent, Category = "Pressure Plate", meta = (DisplayName = "On Activated"))
	void BP_OnActivated();

	UFUNCTION(BlueprintImplementableEvent, Category = "Pressure Plate", meta = (DisplayName = "On Deactivated"))
	void BP_OnDeactivated();

protected:
	// ─── Components ───────────────────────────────
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> PlateMesh;

	// ─── Config ───────────────────────────────────
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pressure Plate|Config")
	EPlateColor PlateColor = EPlateColor::Orange;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pressure Plate|Config")
	FIntPoint GridPosition = FIntPoint::ZeroValue;

	/** Acteurs à déclencher quand la plaque est activée/désactivée (Portails, Ponts, etc.) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pressure Plate|Config")
	TArray<TObjectPtr<AActor>> TargetActors;

	/** Si true, la plaque reste active même après que l'acteur l'a quittée */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pressure Plate|Config")
	bool bStayActiveOnExit = false;

	// ─── State ────────────────────────────────────
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Pressure Plate|State")
	bool bIsActivated = false;

	/** Nombre d'acteurs actuellement sur la plaque */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Pressure Plate|State")
	int32 OccupantCount = 0;

private:
	// CORRECTION: Renommé 'Instigator' en 'TriggerInstigator' pour éviter le conflit
	// avec le membre protégé AActor::Instigator
	void TriggerTargets(bool bActivated, AActor* TriggerInstigator);
};