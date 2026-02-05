// Sanctuary.h
// Esquant - Sanctuaire de fin de puzzle.
// Auto-snap sur la grille via OnConstruction + BeginPlay.
// Le joueur doit atteindre cette position pour compléter le puzzle.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Sanctuary.generated.h"

class APuzzleGrid;

UCLASS()
class ASanctuary : public AActor
{
	GENERATED_BODY()

public:
	ASanctuary();

protected:
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

public:
	// ─── API ──────────────────────────────────────
	
	/** Snap le sanctuaire sur la grille (au sol de la cellule) */
	UFUNCTION(BlueprintCallable, Category = "Sanctuary")
	void SnapToGrid();

	/** Appelé quand le joueur atteint le sanctuaire */
	UFUNCTION(BlueprintCallable, Category = "Sanctuary")
	void OnPlayerReached(AActor* Player);

	/** Retourne la position grille */
	UFUNCTION(BlueprintPure, Category = "Sanctuary")
	FIntPoint GetGridPosition() const { return GridPosition; }

	/** Vérifie si une position correspond au sanctuaire */
	UFUNCTION(BlueprintPure, Category = "Sanctuary")
	bool IsAtPosition(FIntPoint Position) const { return GridPosition == Position; }

protected:
	// ─── Blueprint Events ─────────────────────────
	
	UFUNCTION(BlueprintImplementableEvent, Category = "Sanctuary", meta = (DisplayName = "On Player Reached"))
	void BP_OnPlayerReached(AActor* Player);

protected:
	// ─── Components ───────────────────────────────
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> SanctuaryMesh;

	// ─── Config ───────────────────────────────────

	/** Référence à la grille de puzzle (obligatoire pour le snap automatique) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sanctuary|Config", meta = (DisplayPriority = 1))
	TObjectPtr<APuzzleGrid> Grid;

	/** Position sur la grille (X, Y). Modifiez cette valeur pour repositionner. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sanctuary|Config", meta = (DisplayPriority = 2))
	FIntPoint GridPosition = FIntPoint::ZeroValue;

	/** Décalage vertical par rapport au sol de la cellule (en cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sanctuary|Config")
	float ZOffset = 0.0f;
};
