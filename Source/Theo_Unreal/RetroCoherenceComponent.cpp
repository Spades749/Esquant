// RetroCoherenceComponent.cpp
// Esquant - Enregistrement des actions du joueur pour la rétro-cohérence.
// L'enregistrement en cours devient "previous" quand le round se termine.

#include "RetroCoherenceComponent.h"

URetroCoherenceComponent::URetroCoherenceComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void URetroCoherenceComponent::StartRecording(FIntPoint PlayerStartPosition, int32 InMaxSteps)
{
	// Sauvegarder le round précédent
	if (CurrentRoundRecording.Actions.Num() > 0)
	{
		PreviousRoundRecording = CurrentRoundRecording;
	}

	// Préparer le nouveau round
	CurrentRoundRecording.Reset();
	CurrentRoundRecording.StartPosition = PlayerStartPosition;
	CurrentRoundRecording.MaxSteps = InMaxSteps;
	bIsRecording = true;

	UE_LOG(LogPuzzle, Log,
		TEXT("RetroCoherence [%s]: Recording started. StartPos=(%d,%d), MaxSteps=%d, HasPrevious=%d"),
		*GetOwner()->GetName(), PlayerStartPosition.X, PlayerStartPosition.Y,
		InMaxSteps, PreviousRoundRecording.Actions.Num() > 0);
}

void URetroCoherenceComponent::StopRecording()
{
	if (!bIsRecording)
	{
		UE_LOG(LogPuzzle, Warning, TEXT("RetroCoherence [%s]: StopRecording called but not recording"),
			*GetOwner()->GetName());
		return;
	}

	bIsRecording = false;

	UE_LOG(LogPuzzle, Log, TEXT("RetroCoherence [%s]: Recording stopped. %d actions recorded."),
		*GetOwner()->GetName(), CurrentRoundRecording.Actions.Num());
}

void URetroCoherenceComponent::RecordAction(EPuzzleAction Action, FIntPoint FromPos, FIntPoint ToPos)
{
	if (!bIsRecording)
	{
		UE_LOG(LogPuzzle, Warning, TEXT("RetroCoherence [%s]: RecordAction called but not recording"),
			*GetOwner()->GetName());
		return;
	}

	CurrentRoundRecording.Actions.Emplace(Action, FromPos, ToPos);

	UE_LOG(LogPuzzle, Verbose,
		TEXT("RetroCoherence [%s]: Action #%d recorded - %d from (%d,%d) to (%d,%d)"),
		*GetOwner()->GetName(), CurrentRoundRecording.Actions.Num(),
		static_cast<int32>(Action), FromPos.X, FromPos.Y, ToPos.X, ToPos.Y);
}

EPuzzleAction URetroCoherenceComponent::GetPreviousActionAtStep(int32 StepIndex) const
{
	if (!PreviousRoundRecording.Actions.IsValidIndex(StepIndex))
	{
		return EPuzzleAction::Wait;
	}

	return PreviousRoundRecording.Actions[StepIndex].Action;
}

void URetroCoherenceComponent::ClearAllRecordings()
{
	CurrentRoundRecording.Reset();
	PreviousRoundRecording.Reset();
	bIsRecording = false;

	UE_LOG(LogPuzzle, Log, TEXT("RetroCoherence [%s]: All recordings cleared"), *GetOwner()->GetName());
}
