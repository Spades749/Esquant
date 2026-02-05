// PuzzlePlatform.h
// Esquant - Plateforme visuelle pour les cases walkable.
// Auto-snap sur la grille via OnConstruction + BeginPlay.
// Collision physique activée pour la gravité du joueur.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PuzzlePlatform.generated.h"

class APuzzleGrid;

UCLASS()
class APuzzlePlatform : public AActor
{
	GENERATED_BODY()

public:
	APuzzlePlatform();

protected:
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

public:
	// ─── API ──────────────────────────────────────
	
	/** Snap la plateforme sur la grille (au sol de la cellule) */
	UFUNCTION(BlueprintCallable, Category = "Platform")
	void SnapToGrid();

	/** Retourne la position grille */
	UFUNCTION(BlueprintPure, Category = "Platform")
	FIntPoint GetGridPosition() const { return GridPosition; }

protected:
	// ─── Components ───────────────────────────────
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> PlatformMesh;

	// ─── Config ───────────────────────────────────
	
	/** Référence à la grille de puzzle (obligatoire pour le snap automatique) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Platform|Config", meta = (DisplayPriority = 1))
	TObjectPtr<APuzzleGrid> Grid;

	/** Position sur la grille (X, Y). Modifiez cette valeur pour repositionner. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Platform|Config", meta = (DisplayPriority = 2))
	FIntPoint GridPosition = FIntPoint::ZeroValue;

	/** Décalage vertical par rapport au sol de la cellule (en cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Platform|Config")
	float ZOffset = 0.0f;

	/** Activer les collisions physiques (pour que le joueur marche dessus) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Platform|Config")
	bool bEnableCollision = true;
};
