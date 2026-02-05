// Sanctuary.h
// Esquant - Sanctuaire de fin de puzzle.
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

public:
	// ─── API ──────────────────────────────────────
	
	/** Snap le sanctuaire sur la grille */
	UFUNCTION(BlueprintCallable, Category = "Sanctuary")
	void SnapToGrid(APuzzleGrid* Grid);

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
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sanctuary|Config")
	FIntPoint GridPosition = FIntPoint::ZeroValue;
};
