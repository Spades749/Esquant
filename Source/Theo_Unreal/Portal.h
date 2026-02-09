// Portal.h
// Esquant - Portail de téléportation pour le puzzle.
// Auto-snap sur la grille via OnConstruction + BeginPlay.
// Bidirectionnel, usage unique : se désactive après une téléportation.
// Réactivable via une plaque de pression rouge (OneShot).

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

	/** Référence à la grille de puzzle (OBLIGATOIRE) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Portal|Config", meta = (DisplayPriority = 1))
	TObjectPtr<APuzzleGrid> Grid;

	/** L'autre portail auquel celui-ci est connecté */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Portal|Config")
	TObjectPtr<APortal> PairedPortal;

	/** Position sur la grille */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Portal|Config", meta = (DisplayPriority = 2))
	FIntPoint GridPosition = FIntPoint::ZeroValue;

	/** Est-ce que le portail démarre actif */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Portal|Config")
	bool bStartActive = true;

	/** Décalage vertical */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Portal|Config")
	float ZOffset = 0.0f;

	// ─── Events ──────────────────────────────────

	UPROPERTY(BlueprintAssignable, Category = "Portal|Events")
	FOnPortalStateChanged OnPortalStateChanged;

	UPROPERTY(BlueprintAssignable, Category = "Portal|Events")
	FOnPortalTeleport OnTeleport;

	// ─── API ─────────────────────────────────────

	/**
	 * Téléporter un acteur vers le portail jumelé.
	 * Désactive la paire après téléportation.
	 */
	UFUNCTION(BlueprintCallable, Category = "Portal")
	FIntPoint TeleportActor(AActor* Traveler);

	UFUNCTION(BlueprintPure, Category = "Portal")
	bool IsActive() const { return bIsActive; }

	UFUNCTION(BlueprintCallable, Category = "Portal")
	void SetActive(bool bNewActive);

	UFUNCTION(BlueprintCallable, Category = "Portal")
	void ReactivatePair();

	UFUNCTION(BlueprintCallable, Category = "Portal")
	void DeactivatePair();

	UFUNCTION(BlueprintCallable, Category = "Portal")
	void SnapToGrid();

	UFUNCTION(BlueprintPure, Category = "Portal")
	FIntPoint GetDestinationPosition() const;

	UFUNCTION(BlueprintPure, Category = "Portal")
	FIntPoint GetGridPosition() const { return GridPosition; }

	UFUNCTION(BlueprintPure, Category = "Portal")
	FORCEINLINE bool IsAtPosition(FIntPoint Position) const { return GridPosition == Position; }

	/** 
	 * Déclenche les feedbacks visuels/audio de téléportation sans désactiver le portail.
	 * Utilisé par le PuzzleRoomManager pour les swaps simultanés joueur/clone.
	 */
	UFUNCTION(BlueprintCallable, Category = "Portal")
	void NotifyTeleportFeedback(AActor* Traveler);

	// ─── ITriggerableInterface ───────────────────

	virtual void OnTriggered_Implementation(bool bActivated, AActor* TriggerInstigator) override;

protected:
	// ─── Blueprint Feedback Hooks ────────────────

	UFUNCTION(BlueprintImplementableEvent, Category = "Portal|Feedback")
	void BP_OnTeleport(AActor* Traveler);

	UFUNCTION(BlueprintImplementableEvent, Category = "Portal|Feedback")
	void BP_OnActivated();

	UFUNCTION(BlueprintImplementableEvent, Category = "Portal|Feedback")
	void BP_OnDeactivated();

	// ─── Components ──────────────────────────────

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Portal|Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Portal|Components")
	TObjectPtr<UStaticMeshComponent> PortalMesh;

private:
	UPROPERTY(VisibleAnywhere, Category = "Portal|State")
	bool bIsActive = true;

	bool bIsTeleporting = false;
};