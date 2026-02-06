// RetroCoherenceComponent.h
// Esquant - Composant de rétro-cohérence.
// Enregistre les actions du joueur pour les rejouer avec le clone.
// Simplifié : pas de système de rounds, un seul enregistrement.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PuzzleTypes.h"
#include "RetroCoherenceComponent.generated.h"

UCLASS(ClassGroup = (Puzzle), meta = (BlueprintSpawnableComponent))
class THEO_UNREAL_API URetroCoherenceComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URetroCoherenceComponent();

	// ─── API ─────────────────────────────────────

	/** Démarrer l'enregistrement des actions */
	UFUNCTION(BlueprintCallable, Category = "RetroCoherence")
	void StartRecording(FIntPoint StartPosition);

	/** Arrêter l'enregistrement */
	UFUNCTION(BlueprintCallable, Category = "RetroCoherence")
	void StopRecording();

	/** Enregistrer une action */
	UFUNCTION(BlueprintCallable, Category = "RetroCoherence")
	void RecordAction(EPuzzleAction Action, FIntPoint FromPosition, FIntPoint ToPosition);

	/** Effacer l'enregistrement */
	UFUNCTION(BlueprintCallable, Category = "RetroCoherence")
	void ClearRecording();

	// ─── Queries ──────────────────────────────────

	/** Y a-t-il un enregistrement valide ? */
	UFUNCTION(BlueprintPure, Category = "RetroCoherence")
	bool HasRecording() const { return Recording.IsValid(); }

	/** Est-on en train d'enregistrer ? */
	UFUNCTION(BlueprintPure, Category = "RetroCoherence")
	bool IsRecording() const { return bIsRecording; }

	/** Obtenir l'enregistrement actuel */
	UFUNCTION(BlueprintPure, Category = "RetroCoherence")
	const FCloneRecording& GetRecording() const { return Recording; }

	/** Obtenir l'action à un step donné */
	UFUNCTION(BlueprintPure, Category = "RetroCoherence")
	EPuzzleAction GetActionAtStep(int32 Step) const;

	/** Obtenir le nombre d'actions enregistrées */
	UFUNCTION(BlueprintPure, Category = "RetroCoherence")
	int32 GetRecordedActionCount() const { return Recording.Actions.Num(); }

private:
	FCloneRecording Recording;
	bool bIsRecording = false;
};
