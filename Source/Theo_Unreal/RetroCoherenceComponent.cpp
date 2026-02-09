// RetroCoherenceComponent.cpp
// Esquant - Implémentation du composant de rétro-cohérence.

#include "RetroCoherenceComponent.h"

URetroCoherenceComponent::URetroCoherenceComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void URetroCoherenceComponent::StartRecording(FIntPoint StartPosition)
{
	Recording.Reset();
	Recording.StartPosition = StartPosition;
	bIsRecording = true;

	UE_LOG(LogPuzzle, Log, TEXT("RetroCoherence [%s]: Started recording at (%d,%d), max=%d actions"),
		*GetOwner()->GetName(), StartPosition.X, StartPosition.Y, MaxRecordedActions);
}

void URetroCoherenceComponent::StopRecording()
{
	bIsRecording = false;

	UE_LOG(LogPuzzle, Log, TEXT("RetroCoherence [%s]: Stopped recording (%d/%d actions)"),
		*GetOwner()->GetName(), Recording.Actions.Num(), MaxRecordedActions);
}

void URetroCoherenceComponent::RecordAction(EPuzzleAction Action, FIntPoint FromPosition, FIntPoint ToPosition)
{
	if (!bIsRecording)
	{
		UE_LOG(LogPuzzle, Warning, TEXT("RetroCoherence [%s]: RecordAction called but not recording"),
			*GetOwner()->GetName());
		return;
	}

	// Ne pas enregistrer si on a atteint le max
	if (Recording.Actions.Num() >= MaxRecordedActions)
	{
		UE_LOG(LogPuzzle, Verbose, TEXT("RetroCoherence [%s]: Max actions reached (%d), ignoring"),
			*GetOwner()->GetName(), MaxRecordedActions);
		return;
	}

	const int32 NewIndex = Recording.Actions.Num();
	Recording.Actions.Add(FRecordedAction(Action, FromPosition, ToPosition));

	// Broadcast pour l'UI
	OnActionRecorded.Broadcast(Action, NewIndex);

	UE_LOG(LogPuzzle, Log, TEXT("RetroCoherence [%s]: Recorded action %d/%d: %d (%d,%d) -> (%d,%d)"),
		*GetOwner()->GetName(), 
		Recording.Actions.Num(), MaxRecordedActions,
		static_cast<int32>(Action),
		FromPosition.X, FromPosition.Y, 
		ToPosition.X, ToPosition.Y);
}

void URetroCoherenceComponent::ClearRecording()
{
	Recording.Reset();
	bIsRecording = false;

	OnRecordingCleared.Broadcast();

	UE_LOG(LogPuzzle, Log, TEXT("RetroCoherence [%s]: Recording cleared"), *GetOwner()->GetName());
}

EPuzzleAction URetroCoherenceComponent::GetActionAtStep(int32 Step) const
{
	if (Recording.Actions.IsValidIndex(Step))
	{
		return Recording.Actions[Step].Action;
	}
	return EPuzzleAction::None; // Plus d'actions → ne fait rien
}

FIntPoint URetroCoherenceComponent::GetDestinationAtStep(int32 Step) const
{
	if (Recording.Actions.IsValidIndex(Step))
	{
		return Recording.Actions[Step].ToPosition;
	}
	return FIntPoint::ZeroValue;
}