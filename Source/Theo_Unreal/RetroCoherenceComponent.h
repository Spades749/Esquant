// RetroCoherenceComponent.h
// Esquant - Composant d'enregistrement des actions du joueur.
// Attaché au joueur, enregistre chaque action pour le rejeu par le clone.
// Le PuzzleRoomManager contrôle quand l'enregistrement démarre/s'arrête.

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

	/** Démarrer l'enregistrement d'un nouveau round */
	UFUNCTION(BlueprintCallable, Category = "RetroCoherence")
	void StartRecording(FIntPoint PlayerStartPosition, int32 InMaxSteps);

	/** Arrêter l'enregistrement du round en cours */
	UFUNCTION(BlueprintCallable, Category = "RetroCoherence")
	void StopRecording();

	/**
	 * Enregistrer une action du joueur.
	 * @param Action - Direction du mouvement
	 * @param FromPos - Position avant l'action
	 * @param ToPos - Position après l'action
	 */
	UFUNCTION(BlueprintCallable, Category = "RetroCoherence")
	void RecordAction(EPuzzleAction Action, FIntPoint FromPos, FIntPoint ToPos);

	/** Obtenir l'enregistrement du round précédent (pour le clone) */
	UFUNCTION(BlueprintPure, Category = "RetroCoherence")
	const FRoundRecording& GetPreviousRecording() const { return PreviousRoundRecording; }

	/** Existe-t-il un enregistrement du round précédent ? */
	UFUNCTION(BlueprintPure, Category = "RetroCoherence")
	bool HasPreviousRecording() const { return PreviousRoundRecording.Actions.Num() > 0; }

	/** Est-on en train d'enregistrer ? */
	UFUNCTION(BlueprintPure, Category = "RetroCoherence")
	bool IsRecording() const { return bIsRecording; }

	/** Obtenir l'action N du round précédent (pour le rejeu par le clone) */
	UFUNCTION(BlueprintPure, Category = "RetroCoherence")
	EPuzzleAction GetPreviousActionAtStep(int32 StepIndex) const;

	/** Réinitialiser tous les enregistrements */
	UFUNCTION(BlueprintCallable, Category = "RetroCoherence")
	void ClearAllRecordings();

	/** Nombre d'actions enregistrées dans le round en cours */
	UFUNCTION(BlueprintPure, Category = "RetroCoherence")
	int32 GetCurrentRecordingCount() const { return CurrentRoundRecording.Actions.Num(); }

private:
	/** Enregistrement du round en cours */
	FRoundRecording CurrentRoundRecording;

	/** Enregistrement du round précédent (utilisé par le clone) */
	FRoundRecording PreviousRoundRecording;

	bool bIsRecording = false;
};
