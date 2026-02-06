// Spikes.h
// Esquant - Zone de mort (pics) qui tue le joueur et reset le puzzle.
// Placé en dessous du puzzle pour punir les chutes.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Spikes.generated.h"

class APuzzleGrid;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnActorKilled, ASpikes*, Spikes, AActor*, Victim);

UCLASS()
class ASpikes : public AActor
{
	GENERATED_BODY()

public:
	ASpikes();

protected:
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

public:
	// ─── API ──────────────────────────────────────

	/** Appelé quand un acteur entre dans la zone de mort */
	UFUNCTION(BlueprintCallable, Category = "Spikes")
	void OnActorEnterKillZone(AActor* Actor);

	/** Snap les spikes sur la grille */
	UFUNCTION(BlueprintCallable, Category = "Spikes")
	void SnapToGrid();

	// ─── Queries ──────────────────────────────────

	UFUNCTION(BlueprintPure, Category = "Spikes")
	FIntPoint GetGridPosition() const { return GridPosition; }

	UFUNCTION(BlueprintPure, Category = "Spikes")
	bool IsAtPosition(FIntPoint Position) const { return GridPosition == Position; }

	// ─── Events ───────────────────────────────────

	/** Broadcasted quand un acteur est tué */
	UPROPERTY(BlueprintAssignable, Category = "Spikes|Events")
	FOnActorKilled OnActorKilled;

protected:
	// ─── Blueprint Events ─────────────────────────

	UFUNCTION(BlueprintImplementableEvent, Category = "Spikes", meta = (DisplayName = "On Actor Killed"))
	void BP_OnActorKilled(AActor* Victim);

protected:
	// ─── Components ───────────────────────────────

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> SpikesMesh;

	/** Box de détection pour la zone de mort */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<class UBoxComponent> KillZone;

	// ─── Config ───────────────────────────────────

	/** Référence à la grille de puzzle */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spikes|Config", meta = (DisplayPriority = 1))
	TObjectPtr<APuzzleGrid> Grid;

	/** Position sur la grille (X, Y) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spikes|Config", meta = (DisplayPriority = 2))
	FIntPoint GridPosition = FIntPoint::ZeroValue;

	/** Décalage vertical */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spikes|Config")
	float ZOffset = 0.0f;

	/** Tag des acteurs qui peuvent être tués (vide = tous) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spikes|Config")
	FName KillableTag = NAME_None;

private:
	UFUNCTION()
	void OnKillZoneBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
};
