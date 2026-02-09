// RetroCoherenceComponent.h
// Esquant - Composant de rétro-cohérence.
// Enregistre les X premières actions du joueur.
// Le clone rejoue ces actions UNE SEULE FOIS puis s'arrête.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PuzzleTypes.h"
#include "RetroCoherenceComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnActionRecorded, EPuzzleAction, Action, int32, ActionIndex);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnRecordingCleared);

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

	/** 
	 * Enregistrer une action.
	 * Ne fait rien si on a déjà atteint le nombre max d'actions.
	 */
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

	/** A-t-on atteint le nombre max d'actions enregistrées ? */
	UFUNCTION(BlueprintPure, Category = "RetroCoherence")
	bool IsRecordingComplete() const { return Recording.Actions.Num() >= MaxRecordedActions; }

	/** Obtenir l'enregistrement actuel */
	UFUNCTION(BlueprintPure, Category = "RetroCoherence")
	const FCloneRecording& GetRecording() const { return Recording; }

	/** Obtenir l'action à un step donné */
	UFUNCTION(BlueprintPure, Category = "RetroCoherence")
	EPuzzleAction GetActionAtStep(int32 Step) const;

	/** Obtenir la destination pour un step donné */
	UFUNCTION(BlueprintPure, Category = "RetroCoherence")
	FIntPoint GetDestinationAtStep(int32 Step) const;

	/** Obtenir le nombre d'actions enregistrées */
	UFUNCTION(BlueprintPure, Category = "RetroCoherence")
	int32 GetRecordedActionCount() const { return Recording.Actions.Num(); }

	/** Obtenir le nombre max d'actions à enregistrer */
	UFUNCTION(BlueprintPure, Category = "RetroCoherence")
	int32 GetMaxRecordedActions() const { return MaxRecordedActions; }

	/** Définir le nombre max d'actions à enregistrer */
	UFUNCTION(BlueprintCallable, Category = "RetroCoherence")
	void SetMaxRecordedActions(int32 NewMax) { MaxRecordedActions = FMath::Max(1, NewMax); }

	// ─── Events ───────────────────────────────────

	/** Broadcast quand une action est enregistrée (pour l'UI) */
	UPROPERTY(BlueprintAssignable, Category = "RetroCoherence|Events")
	FOnActionRecorded OnActionRecorded;

	/** Broadcast quand l'enregistrement est effacé (reset) */
	UPROPERTY(BlueprintAssignable, Category = "RetroCoherence|Events")
	FOnRecordingCleared OnRecordingCleared;

protected:
	/** Nombre maximum d'actions à enregistrer */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RetroCoherence|Config", meta = (ClampMin = "1"))
	int32 MaxRecordedActions = 10;

private:
	FCloneRecording Recording;
	bool bIsRecording = false;
};