// RetroCoherenceComponent.h
// Esquant - Retro-coherence component.
// Records the first X player actions.
// The clone replays these actions ONCE then stops.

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

	/** Start recording actions */
	UFUNCTION(BlueprintCallable, Category = "RetroCoherence")
	void StartRecording(FIntPoint StartPosition);

	/** Stop recording */
	UFUNCTION(BlueprintCallable, Category = "RetroCoherence")
	void StopRecording();

	/** 
	 * Enregistrer une action.
	 * Does nothing if max action count is already reached.
	 */
	UFUNCTION(BlueprintCallable, Category = "RetroCoherence")
	void RecordAction(EPuzzleAction Action, FIntPoint FromPosition, FIntPoint ToPosition);

	/** Clear the recording */
	UFUNCTION(BlueprintCallable, Category = "RetroCoherence")
	void ClearRecording();

	// ─── Queries ──────────────────────────────────

	/** Is there a valid recording? */
	UFUNCTION(BlueprintPure, Category = "RetroCoherence")
	bool HasRecording() const { return Recording.IsValid(); }

	/** Are we currently recording? */
	UFUNCTION(BlueprintPure, Category = "RetroCoherence")
	bool IsRecording() const { return bIsRecording; }

	/** Has the max recorded action count been reached? */
	UFUNCTION(BlueprintPure, Category = "RetroCoherence")
	bool IsRecordingComplete() const { return Recording.Actions.Num() >= MaxRecordedActions; }

	/** Get current recording */
	UFUNCTION(BlueprintPure, Category = "RetroCoherence")
	const FCloneRecording& GetRecording() const { return Recording; }

	/** Get action at a given step */
	UFUNCTION(BlueprintPure, Category = "RetroCoherence")
	EPuzzleAction GetActionAtStep(int32 Step) const;

	/** Get destination for a given step */
	UFUNCTION(BlueprintPure, Category = "RetroCoherence")
	FIntPoint GetDestinationAtStep(int32 Step) const;

	/** Get recorded action count */
	UFUNCTION(BlueprintPure, Category = "RetroCoherence")
	int32 GetRecordedActionCount() const { return Recording.Actions.Num(); }

	/** Get max recordable action count */
	UFUNCTION(BlueprintPure, Category = "RetroCoherence")
	int32 GetMaxRecordedActions() const { return MaxRecordedActions; }

	/** Set max recordable action count */
	UFUNCTION(BlueprintCallable, Category = "RetroCoherence")
	void SetMaxRecordedActions(int32 NewMax) { MaxRecordedActions = FMath::Max(1, NewMax); }

	// ─── Events ───────────────────────────────────

	/** Broadcasted when an action is recorded (for UI) */
	UPROPERTY(BlueprintAssignable, Category = "RetroCoherence|Events")
	FOnActionRecorded OnActionRecorded;

	/** Broadcasted when recording is cleared (reset) */
	UPROPERTY(BlueprintAssignable, Category = "RetroCoherence|Events")
	FOnRecordingCleared OnRecordingCleared;

protected:
	/** Maximum number of actions to record */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RetroCoherence|Config", meta = (ClampMin = "1"))
	int32 MaxRecordedActions = 10;

private:
	FCloneRecording Recording;
	bool bIsRecording = false;
};
