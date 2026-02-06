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

	UE_LOG(LogPuzzle, Log, TEXT("RetroCoherence [%s]: Started recording at (%d,%d)"),
		*GetOwner()->GetName(), StartPosition.X, StartPosition.Y);
}

void URetroCoherenceComponent::StopRecording()
{
	bIsRecording = false;

	UE_LOG(LogPuzzle, Log, TEXT("RetroCoherence [%s]: Stopped recording (%d actions)"),
		*GetOwner()->GetName(), Recording.Actions.Num());
}

void URetroCoherenceComponent::RecordAction(EPuzzleAction Action, FIntPoint FromPosition, FIntPoint ToPosition)
{
	if (!bIsRecording)
	{
		UE_LOG(LogPuzzle, Warning, TEXT("RetroCoherence [%s]: RecordAction called but not recording"),
			*GetOwner()->GetName());
		return;
	}

	Recording.Actions.Add(FRecordedAction(Action, FromPosition, ToPosition));

	UE_LOG(LogPuzzle, Verbose, TEXT("RetroCoherence [%s]: Recorded action %d: (%d,%d) -> (%d,%d)"),
		*GetOwner()->GetName(), static_cast<int32>(Action),
		FromPosition.X, FromPosition.Y, ToPosition.X, ToPosition.Y);
}

void URetroCoherenceComponent::ClearRecording()
{
	Recording.Reset();
	bIsRecording = false;

	UE_LOG(LogPuzzle, Log, TEXT("RetroCoherence [%s]: Recording cleared"), *GetOwner()->GetName());
}

EPuzzleAction URetroCoherenceComponent::GetActionAtStep(int32 Step) const
{
	if (Recording.Actions.IsValidIndex(Step))
	{
		return Recording.Actions[Step].Action;
	}
	return EPuzzleAction::Wait;
}
