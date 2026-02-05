// Portal.h
// Esquant - Portail de téléportation pour le puzzle.
// Auto-snap sur la grille via OnConstruction + BeginPlay.
// Bidirectionnel, usage unique : se désactive (la paire) après une téléportation.
// Réactivable via une plaque de pression (implémente ITriggerableInterface).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TriggerableInterface.h"
#include "PuzzleTypes.h"
#include "Portal.generated.h"

class APuzzleGrid;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnPortalStateChanged, APortal*, Portal, bool, bIsActive);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnPortalTeleport, APortal*, Portal, AActor*, Traveler);

UCLASS(BlueprintType)
class THEO_UNREAL_API APortal : public AActor, public ITriggerableInterface
{
	GENERATED_BODY()

public:
	APortal();

protected:
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

public:
	// ─── Configuration ───────────────────────────

	/** Référence à la grille de puzzle (obligatoire pour le snap automatique) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Portal|Config", meta = (DisplayPriority = 1))
	TObjectPtr<APuzzleGrid> Grid;

	/** L'autre portail auquel celui-ci est connecté */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Portal|Config")
	TObjectPtr<APortal> PairedPortal;

	/** Position sur la grille de puzzle */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Portal|Config", meta = (DisplayPriority = 2))
	FIntPoint GridPosition = FIntPoint::ZeroValue;

	/** Est-ce que le portail démarre actif */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Portal|Config")
	bool bStartActive = true;

	/** Décalage vertical par rapport au sol de la cellule (en cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Portal|Config")
	float ZOffset = 0.0f;

	// ─── Events ──────────────────────────────────

	/** Broadcasted quand l'état du portail change (actif/inactif) */
	UPROPERTY(BlueprintAssignable, Category = "Portal|Events")
	FOnPortalStateChanged OnPortalStateChanged;

	/** Broadcasted quand un acteur est téléporté */
	UPROPERTY(BlueprintAssignable, Category = "Portal|Events")
	FOnPortalTeleport OnTeleport;

	// ─── API ─────────────────────────────────────

	/**
	 * Téléporter un acteur vers le portail jumelé.
	 * Désactive la paire après téléportation.
	 * @param Traveler - L'acteur à téléporter
	 * @return Position grille de destination, ou position actuelle si échec
	 */
	UFUNCTION(BlueprintCallable, Category = "Portal")
	FIntPoint TeleportActor(AActor* Traveler);

	/** Le portail est-il utilisable ? */
	UFUNCTION(BlueprintPure, Category = "Portal")
	bool IsActive() const { return bIsActive; }

	/** Changer l'état actif/inactif du portail */
	UFUNCTION(BlueprintCallable, Category = "Portal")
	void SetActive(bool bNewActive);

	/** Réactiver CE portail ET son jumeau */
	UFUNCTION(BlueprintCallable, Category = "Portal")
	void ReactivatePair();

	/** Désactiver CE portail ET son jumeau */
	UFUNCTION(BlueprintCallable, Category = "Portal")
	void DeactivatePair();

	/** Snap le portail sur la grille (au sol de la cellule) */
	UFUNCTION(BlueprintCallable, Category = "Portal")
	void SnapToGrid();

	/** Obtenir la position de destination (position du portail jumelé) */
	UFUNCTION(BlueprintPure, Category = "Portal")
	FIntPoint GetDestinationPosition() const;

	/** Vérifier si une position grille correspond à ce portail */
	UFUNCTION(BlueprintPure, Category = "Portal")
	FORCEINLINE bool IsAtPosition(FIntPoint Position) const { return GridPosition == Position; }

	// ─── ITriggerableInterface ───────────────────

	virtual void OnTriggered_Implementation(bool bActivated, AActor* TriggerInstigator) override;

protected:
	// ─── Blueprint Feedback Hooks ────────────────

	/** Appelé quand un acteur est téléporté (pour VFX, SFX) */
	UFUNCTION(BlueprintImplementableEvent, Category = "Portal|Feedback")
	void BP_OnTeleport(AActor* Traveler);

	/** Appelé quand le portail devient actif */
	UFUNCTION(BlueprintImplementableEvent, Category = "Portal|Feedback")
	void BP_OnActivated();

	/** Appelé quand le portail devient inactif */
	UFUNCTION(BlueprintImplementableEvent, Category = "Portal|Feedback")
	void BP_OnDeactivated();

	// ─── Components ──────────────────────────────

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Portal|Components")
	TObjectPtr<USceneComponent> SceneRoot;

	/** Mesh du portail - assignez le visuel dans le Blueprint enfant */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Portal|Components")
	TObjectPtr<UStaticMeshComponent> PortalMesh;

private:
	UPROPERTY(VisibleAnywhere, Category = "Portal|State")
	bool bIsActive = true;

	/** Guard contre les téléportations récursives */
	bool bIsTeleporting = false;
};
