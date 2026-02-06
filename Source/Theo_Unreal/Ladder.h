// Ladder.h
// Esquant - Échelle pour permettre le mouvement vertical.
// Le joueur ne peut faire Up/Down QUE sur une échelle.
// Si plusieurs échelles sont empilées verticalement, un seul Up/Down traverse toute la colonne.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Ladder.generated.h"

class APuzzleGrid;

UCLASS()
class ALadder : public AActor
{
	GENERATED_BODY()

public:
	ALadder();

protected:
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

public:
	// ─── API ──────────────────────────────────────

	/** Snap l'échelle sur la grille */
	UFUNCTION(BlueprintCallable, Category = "Ladder")
	void SnapToGrid();

	/** Retourne la position grille */
	UFUNCTION(BlueprintPure, Category = "Ladder")
	FIntPoint GetGridPosition() const { return GridPosition; }

	/** Vérifie si une position correspond à cette échelle */
	UFUNCTION(BlueprintPure, Category = "Ladder")
	bool IsAtPosition(FIntPoint Position) const { return GridPosition == Position; }

protected:
	// ─── Components ───────────────────────────────

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> LadderMesh;

	// ─── Config ───────────────────────────────────

	/** Référence à la grille de puzzle (OBLIGATOIRE) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ladder|Config", meta = (DisplayPriority = 1))
	TObjectPtr<APuzzleGrid> Grid;

	/** Position sur la grille (X, Y) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ladder|Config", meta = (DisplayPriority = 2))
	FIntPoint GridPosition = FIntPoint::ZeroValue;

	/** Décalage vertical */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ladder|Config")
	float ZOffset = 0.0f;
};
