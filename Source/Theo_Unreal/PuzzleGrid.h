// PuzzleGrid.h
// Esquant - Grille de puzzle pour le système de déplacement case par case.
// Gère la conversion coordonnées grille <-> monde et la walkabilité des cellules.
// Pour le side-view : Grid X = World X (horizontal), Grid Y = World Z (vertical).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PuzzleTypes.h"
#include "PuzzleGrid.generated.h"

UCLASS(BlueprintType)
class THEO_UNREAL_API APuzzleGrid : public AActor
{
	GENERATED_BODY()

public:
	APuzzleGrid();

	// ─── Configuration ───────────────────────────

	/** Largeur de la grille (nombre de colonnes, axe X) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grid|Config", meta = (ClampMin = "1", ClampMax = "64"))
	int32 GridWidth = 8;

	/** Hauteur de la grille (nombre de lignes, axe Z en side-view) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grid|Config", meta = (ClampMin = "1", ClampMax = "64"))
	int32 GridHeight = 8;

	/** Taille d'une cellule en unités monde (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grid|Config", meta = (ClampMin = "50.0"))
	float CellSize = 200.0f;

	/**
	 * Carte de walkabilité : tableau 1D de taille GridWidth * GridHeight (row-major).
	 * Index = Y * GridWidth + X. true = la cellule est traversable.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid|Data")
	TArray<bool> WalkableCells;

	// ─── Utilitaires de grille ───────────────────

	/** Convertir une position grille en position monde (centre de la cellule) */
	UFUNCTION(BlueprintPure, Category = "Grid")
	FVector GridToWorld(FIntPoint GridPos) const;

	/** 
	 * Convertir une position grille en position monde (bas de la cellule).
	 * Utilisé pour positionner les plateformes et éléments au sol.
	 * @param GridPos - Coordonnées de la cellule
	 * @param ZOffset - Décalage vertical supplémentaire (défaut 0)
	 */
	UFUNCTION(BlueprintPure, Category = "Grid")
	FVector GridToWorldFloor(FIntPoint GridPos, float ZOffset = 0.0f) const;

	/** Convertir une position monde en coordonnées grille (cellule la plus proche) */
	UFUNCTION(BlueprintPure, Category = "Grid")
	FIntPoint WorldToGrid(FVector WorldPos) const;

	/** Vérifier si une position est dans les limites de la grille */
	UFUNCTION(BlueprintPure, Category = "Grid")
	bool IsValidPosition(FIntPoint GridPos) const;

	/** Vérifier si une position est valide ET traversable */
	UFUNCTION(BlueprintPure, Category = "Grid")
	bool IsWalkable(FIntPoint GridPos) const;

	/**
	 * Obtenir la cellule voisine dans une direction donnée.
	 * Retourne la position d'origine si la destination n'est pas walkable.
	 */
	UFUNCTION(BlueprintPure, Category = "Grid")
	FIntPoint GetNeighbor(FIntPoint From, EPuzzleAction Direction) const;

	/** Marquer une cellule comme walkable ou non */
	UFUNCTION(BlueprintCallable, Category = "Grid")
	void SetCellWalkable(FIntPoint GridPos, bool bWalkable);

	/** Réinitialiser la grille (toutes les cellules walkable) */
	UFUNCTION(CallInEditor, BlueprintCallable, Category = "Grid")
	void InitializeGrid();

	/** Obtenir la direction opposée */
	UFUNCTION(BlueprintPure, Category = "Grid")
	static EPuzzleAction GetOppositeDirection(EPuzzleAction Direction);

	/** Convertir une direction en vecteur de déplacement sur la grille */
	UFUNCTION(BlueprintPure, Category = "Grid")
	static FIntPoint DirectionToVector(EPuzzleAction Direction);

	/** Obtenir la taille de cellule (pour les éléments qui ont besoin de connaître les dimensions) */
	UFUNCTION(BlueprintPure, Category = "Grid")
	float GetCellSize() const { return CellSize; }

	// ─── Debug ───────────────────────────────────

	/** Afficher la grille en debug dans l'éditeur et en PIE */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid|Debug")
	bool bDrawDebugGrid = false;

	/** Durée d'affichage du debug (0 = permanent) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid|Debug", meta = (EditCondition = "bDrawDebugGrid"))
	float DebugDrawDuration = 0.0f;

	/** Dessiner la grille manuellement (utile en runtime) */
	UFUNCTION(BlueprintCallable, Category = "Grid|Debug")
	void DrawDebugGrid() const;

protected:
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Grid|Components")
	TObjectPtr<USceneComponent> SceneRoot;

	/** Convertir coordonnées 2D en index 1D (row-major) */
	FORCEINLINE int32 ToIndex(FIntPoint Pos) const { return Pos.Y * GridWidth + Pos.X; }

	/** Map statique Direction -> Vecteur de déplacement */
	static const TMap<EPuzzleAction, FIntPoint> DirectionVectors;
};
