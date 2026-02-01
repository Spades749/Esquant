// PressurePlate.h
// Esquant - Plaque de pression pour le système de puzzle.
// Activation basée sur la position grille (pas de physics overlap, plus déterministe).
// Orange/Bleue = indicateur visuel uniquement, pas de différence gameplay.
// Rouge = typiquement utilisée pour réactiver les portails.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PuzzleTypes.h"
#include "PressurePlate.generated.h"

class APuzzleGrid;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnPlateStateChanged, APressurePlate*, Plate, bool, bActivated);

UCLASS(BlueprintType)
class THEO_UNREAL_API APressurePlate : public AActor
{
	GENERATED_BODY()

public:
	APressurePlate();

	// ─── Configuration ───────────────────────────

	/** Couleur visuelle de la plaque (pas de différence gameplay entre Orange et Blue) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PressurePlate|Config")
	EPressurePlateColor PlateColor = EPressurePlateColor::Orange;

	/** Position de la plaque sur la grille */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PressurePlate|Config")
	FIntPoint GridPosition = FIntPoint::ZeroValue;

	/**
	 * Acteurs cibles qui implémentent ITriggerableInterface.
	 * Seront notifiés lors de l'activation/désactivation de la plaque.
	 */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "PressurePlate|Config")
	TArray<TObjectPtr<AActor>> TargetActors;

	/**
	 * Si true, la plaque reste activée même quand le personnage quitte la case.
	 * Utile pour certains puzzles où l'activation est définitive.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PressurePlate|Config")
	bool bStayActiveOnExit = false;

	// ─── Events ──────────────────────────────────

	/** Délégué broadcasted quand l'état de la plaque change */
	UPROPERTY(BlueprintAssignable, Category = "PressurePlate|Events")
	FOnPlateStateChanged OnStateChanged;

	// ─── API ─────────────────────────────────────

	/**
	 * Activer la plaque. Appelé par le système de mouvement quand un personnage
	 * (joueur ou clone) arrive sur la case correspondante.
	 * @param Activator - L'acteur qui active la plaque
	 */
	UFUNCTION(BlueprintCallable, Category = "PressurePlate")
	void Activate(AActor* Activator);

	/**
	 * Désactiver la plaque. Appelé quand le personnage quitte la case.
	 * Ne fait rien si bStayActiveOnExit est true.
	 */
	UFUNCTION(BlueprintCallable, Category = "PressurePlate")
	void Deactivate();

	/** Forcer le reset de la plaque (ignore bStayActiveOnExit) */
	UFUNCTION(BlueprintCallable, Category = "PressurePlate")
	void ResetPlate();

	/** Est-ce que la plaque est actuellement activée */
	UFUNCTION(BlueprintPure, Category = "PressurePlate")
	bool IsActivated() const { return bIsActivated; }

	/** Positionner l'acteur au centre de sa cellule sur la grille */
	UFUNCTION(BlueprintCallable, Category = "PressurePlate")
	void SnapToGrid(APuzzleGrid* Grid);

	/** Vérifier si une position grille correspond à cette plaque */
	UFUNCTION(BlueprintPure, Category = "PressurePlate")
	FORCEINLINE bool IsAtPosition(FIntPoint Position) const { return GridPosition == Position; }

protected:
	virtual void BeginPlay() override;

	// ─── Blueprint Feedback Hooks ────────────────
	// Implémentez ces events en Blueprint pour les effets visuels/audio.

	UFUNCTION(BlueprintImplementableEvent, Category = "PressurePlate|Feedback")
	void BP_OnActivated(AActor* Activator);

	UFUNCTION(BlueprintImplementableEvent, Category = "PressurePlate|Feedback")
	void BP_OnDeactivated();

	// ─── Components ──────────────────────────────

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PressurePlate|Components")
	TObjectPtr<USceneComponent> SceneRoot;

	/** Mesh de la plaque - assignez un mesh et matériau dans le Blueprint enfant */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PressurePlate|Components")
	TObjectPtr<UStaticMeshComponent> PlateMesh;

private:
	UPROPERTY(VisibleAnywhere, Category = "PressurePlate|State")
	bool bIsActivated = false;

	/** Compteur d'acteurs présents sur la plaque (joueur + clone possible) */
	UPROPERTY(VisibleAnywhere, Category = "PressurePlate|State")
	int32 OccupantCount = 0;

	/** Notifier tous les acteurs cibles via ITriggerableInterface */
	void NotifyTargets(bool bActivated, AActor* Instigator);
};
