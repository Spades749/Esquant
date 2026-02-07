// PuzzleGrid.h
// Esquant - Grille de puzzle pour le système de déplacement case par case.
// Gère la conversion coordonnées grille <-> monde.
// Gère les échelles pour le mouvement vertical.
// Gère la détection de plateformes pour la gravité logique.
// Pour le side-view : Grid X = World X (horizontal), Grid Y = World Z (vertical).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PuzzleTypes.h"
#include "PuzzleGrid.generated.h"

class ALadder;
class APuzzlePlatform;
class ABridge;

UCLASS(BlueprintType)
class THEO_UNREAL_API APuzzleGrid : public AActor
{
	GENERATED_BODY()

public:
	APuzzleGrid();

	// ─── Configuration ───────────────────────────

	/** Taille d'une cellule en unités monde (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grid|Config", meta = (ClampMin = "50.0"))
	float CellSize = 200.0f;

	/** Liste des échelles dans ce puzzle */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid|Config")
	TArray<TObjectPtr<ALadder>> Ladders;

	/** Liste des plateformes dans ce puzzle (pour la détection de gravité) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid|Config")
	TArray<TObjectPtr<APuzzlePlatform>> Platforms;

	/** Liste des ponts dans ce puzzle (comptent comme sol quand actifs) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid|Config")
	TArray<TObjectPtr<ABridge>> Bridges;

	// ─── Utilitaires de grille ───────────────────

	/** Convertir une position grille en position monde (centre de la cellule) */
	UFUNCTION(BlueprintPure, Category = "Grid")
	FVector GridToWorld(FIntPoint GridPos) const;

	/** 
	 * Convertir une position grille en position monde (bas de la cellule).
	 * Utilisé pour positionner les plateformes et éléments au sol.
	 */
	UFUNCTION(BlueprintPure, Category = "Grid")
	FVector GridToWorldFloor(FIntPoint GridPos, float ZOffset = 0.0f) const;

	/** Convertir une position monde en coordonnées grille (cellule la plus proche) */
	UFUNCTION(BlueprintPure, Category = "Grid")
	FIntPoint WorldToGrid(FVector WorldPos) const;

	/** Obtenir la taille de cellule */
	UFUNCTION(BlueprintPure, Category = "Grid")
	float GetCellSize() const { return CellSize; }

	/** Convertir une direction en vecteur de déplacement sur la grille */
	UFUNCTION(BlueprintPure, Category = "Grid")
	static FIntPoint DirectionToVector(EPuzzleAction Direction);

	// ─── Échelles ────────────────────────────────

	/** Vérifie s'il y a une échelle à cette position */
	UFUNCTION(BlueprintPure, Category = "Grid|Ladder")
	bool HasLadderAt(FIntPoint Position) const;

	/** 
	 * Calcule la destination finale pour un mouvement Up sur échelle.
	 * Monte jusqu'à la dernière échelle de la colonne.
	 * @return Position finale après avoir monté toutes les échelles
	 */
	UFUNCTION(BlueprintPure, Category = "Grid|Ladder")
	FIntPoint GetLadderTopDestination(FIntPoint FromPosition) const;

	/** 
	 * Calcule la destination finale pour un mouvement Down sur échelle.
	 * Descend jusqu'à la première échelle de la colonne.
	 * @return Position finale après avoir descendu toutes les échelles
	 */
	UFUNCTION(BlueprintPure, Category = "Grid|Ladder")
	FIntPoint GetLadderBottomDestination(FIntPoint FromPosition) const;

	// ─── Plateformes / Gravité ───────────────────

	/**
	 * Vérifie s'il y a un sol à cette position (plateforme ou pont actif).
	 * Utilisé par le système de gravité logique.
	 */
	UFUNCTION(BlueprintPure, Category = "Grid|Platform")
	bool HasGroundAt(FIntPoint Position) const;

	/**
	 * Trouve la position d'atterrissage en dessous d'une position donnée.
	 * Descend jusqu'à trouver une case avec un sol (plateforme ou pont actif).
	 * @param Position Position de départ (la case où on est)
	 * @return Position avec un sol, ou (-1,-1) si aucun sol trouvé (chute infinie)
	 */
	UFUNCTION(BlueprintPure, Category = "Grid|Platform")
	FIntPoint FindLandingPosition(FIntPoint Position) const;

	// ─── Debug ───────────────────────────────────

	/** Afficher la grille en debug */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid|Debug")
	bool bDrawDebugGrid = false;

	/** Nombre de cellules à afficher en X pour le debug */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid|Debug", meta = (EditCondition = "bDrawDebugGrid", ClampMin = "1", ClampMax = "32"))
	int32 DebugGridWidth = 10;

	/** Nombre de cellules à afficher en Y pour le debug */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid|Debug", meta = (EditCondition = "bDrawDebugGrid", ClampMin = "1", ClampMax = "32"))
	int32 DebugGridHeight = 10;

	/** Dessiner la grille manuellement */
	UFUNCTION(BlueprintCallable, Category = "Grid|Debug")
	void DrawDebugGrid() const;

protected:
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Grid|Components")
	TObjectPtr<USceneComponent> SceneRoot;

	/** Map statique Direction -> Vecteur de déplacement */
	static const TMap<EPuzzleAction, FIntPoint> DirectionVectors;
};