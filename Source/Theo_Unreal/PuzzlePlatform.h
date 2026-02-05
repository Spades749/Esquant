// Platform.h
// Esquant - Plateforme visuelle pour les cases walkable.
// Actor simple avec un mesh, à placer sur les cases de la grille.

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

public:
	// ─── API ──────────────────────────────────────
	
	/** Snap la plateforme sur la grille */
	UFUNCTION(BlueprintCallable, Category = "Platform")
	void SnapToGrid(APuzzleGrid* Grid);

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
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Platform|Config")
	FIntPoint GridPosition = FIntPoint::ZeroValue;
};
