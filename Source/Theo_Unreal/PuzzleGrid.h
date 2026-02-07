// PuzzleGrid.h
// Esquant - Grille de puzzle pour le système de déplacement case par case.
// Gère la conversion coordonnées grille <-> monde.
// Gère les échelles, plateformes, ponts et spikes pour la gravité logique.
// Pour le side-view : Grid X = World X (horizontal), Grid Y = World Z (vertical).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PuzzleTypes.h"
#include "PuzzleGrid.generated.h"

class ALadder;
class APuzzlePlatform;
class ABridge;
class ASpikes;

UCLASS(BlueprintType)
class THEO_UNREAL_API APuzzleGrid : public AActor
{
	GENERATED_BODY()

public:
	APuzzleGrid();

	// ─── Configuration ───────────────────────────

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grid|Config", meta = (ClampMin = "50.0"))
	float CellSize = 200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid|Config")
	TArray<TObjectPtr<ALadder>> Ladders;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid|Config")
	TArray<TObjectPtr<APuzzlePlatform>> Platforms;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid|Config")
	TArray<TObjectPtr<ABridge>> Bridges;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid|Config")
	TArray<TObjectPtr<ASpikes>> SpikeZones;

	// ─── Utilitaires de grille ───────────────────

	UFUNCTION(BlueprintPure, Category = "Grid")
	FVector GridToWorld(FIntPoint GridPos) const;

	UFUNCTION(BlueprintPure, Category = "Grid")
	FVector GridToWorldFloor(FIntPoint GridPos, float ZOffset = 0.0f) const;

	UFUNCTION(BlueprintPure, Category = "Grid")
	FIntPoint WorldToGrid(FVector WorldPos) const;

	UFUNCTION(BlueprintPure, Category = "Grid")
	float GetCellSize() const { return CellSize; }

	UFUNCTION(BlueprintPure, Category = "Grid")
	static FIntPoint DirectionToVector(EPuzzleAction Direction);

	// ─── Échelles ────────────────────────────────

	UFUNCTION(BlueprintPure, Category = "Grid|Ladder")
	bool HasLadderAt(FIntPoint Position) const;

	UFUNCTION(BlueprintPure, Category = "Grid|Ladder")
	FIntPoint GetLadderTopDestination(FIntPoint FromPosition) const;

	UFUNCTION(BlueprintPure, Category = "Grid|Ladder")
	FIntPoint GetLadderBottomDestination(FIntPoint FromPosition) const;

	// ─── Plateformes / Gravité ───────────────────

	/** Vérifie s'il y a un sol à cette position (plateforme ou pont actif) */
	UFUNCTION(BlueprintPure, Category = "Grid|Platform")
	bool HasGroundAt(FIntPoint Position) const;

	/** Vérifie s'il y a des spikes à cette position */
	UFUNCTION(BlueprintPure, Category = "Grid|Platform")
	bool HasSpikesAt(FIntPoint Position) const;

	/**
	 * Trouve la position d'atterrissage en dessous d'une position donnée.
	 * Cherche un sol (plateforme/pont) OU des spikes.
	 * @return Position d'atterrissage, ou (-1,-1) si chute infinie
	 */
	UFUNCTION(BlueprintPure, Category = "Grid|Platform")
	FIntPoint FindLandingPosition(FIntPoint Position) const;

	// ─── Debug ───────────────────────────────────

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid|Debug")
	bool bDrawDebugGrid = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid|Debug", meta = (EditCondition = "bDrawDebugGrid", ClampMin = "1", ClampMax = "32"))
	int32 DebugGridWidth = 10;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid|Debug", meta = (EditCondition = "bDrawDebugGrid", ClampMin = "1", ClampMax = "32"))
	int32 DebugGridHeight = 10;

	UFUNCTION(BlueprintCallable, Category = "Grid|Debug")
	void DrawDebugGrid() const;

protected:
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Grid|Components")
	TObjectPtr<USceneComponent> SceneRoot;

	static const TMap<EPuzzleAction, FIntPoint> DirectionVectors;
};