// RecordingComponent.cpp
// Esquant - Periodic snapshot recording for time-delayed replay.

#include "RecordingComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

URecordingComponent::URecordingComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void URecordingComponent::BeginPlay()
{
	Super::BeginPlay();
	RecordingStartTime = GetWorld()->GetTimeSeconds();
	Snapshots.Reserve(1000);
}

void URecordingComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bIsRecording)
	{
		bInteractedThisFrame = false;
		return;
	}

	TimeSinceLastRecord += DeltaTime;

	if (TimeSinceLastRecord >= RecordingFrequency)
	{
		RecordSnapshot();
		TimeSinceLastRecord = 0.f;
		bInteractedThisFrame = false;
	}
}

void URecordingComponent::RecordSnapshot()
{
	AActor* Owner = GetOwner();
	if (!Owner) return;

	FPlayerSnapshot NewSnapshot;
	NewSnapshot.TimeStamp = GetWorld()->GetTimeSeconds() - RecordingStartTime;
	NewSnapshot.Location = Owner->GetActorLocation();
	NewSnapshot.Rotation = Owner->GetActorRotation();

	if (const ACharacter* Character = Cast<ACharacter>(Owner))
	{
		if (const UCharacterMovementComponent* MovementComp = Character->GetCharacterMovement())
		{
			NewSnapshot.Velocity = MovementComp->Velocity;
		}
	}

	NewSnapshot.bWasInteracting = bInteractedThisFrame;
	NewSnapshot.InteractedActor = LastInteractedActor;

	Snapshots.Add(NewSnapshot);
}

void URecordingComponent::RecordInteraction(AActor* InInteractedActor)
{
	bInteractedThisFrame = true;
	LastInteractedActor = InInteractedActor;
}

bool URecordingComponent::GetSnapshotAtTime(float Time, FPlayerSnapshot& OutSnapshot)
{
	if (Snapshots.Num() == 0) return false;

	if (Time <= Snapshots[0].TimeStamp)
	{
		OutSnapshot = Snapshots[0];
		return true;
	}

	if (Time >= Snapshots.Last().TimeStamp)
	{
		OutSnapshot = Snapshots.Last();
		return true;
	}

	for (int32 i = 0; i < Snapshots.Num() - 1; i++)
	{
		if (Snapshots[i].TimeStamp <= Time && Snapshots[i + 1].TimeStamp >= Time)
		{
			const FPlayerSnapshot& Prev = Snapshots[i];
			const FPlayerSnapshot& Next = Snapshots[i + 1];
			const float Alpha = (Time - Prev.TimeStamp) / (Next.TimeStamp - Prev.TimeStamp);

			OutSnapshot.TimeStamp = Time;
			OutSnapshot.Location = FMath::Lerp(Prev.Location, Next.Location, Alpha);
			OutSnapshot.Rotation = FMath::Lerp(Prev.Rotation, Next.Rotation, Alpha);
			OutSnapshot.Velocity = FMath::Lerp(Prev.Velocity, Next.Velocity, Alpha);
			OutSnapshot.bWasInteracting = Prev.bWasInteracting;
			OutSnapshot.InteractedActor = Prev.InteractedActor;

			return true;
		}
	}

	return false;
}

void URecordingComponent::SetRecording(bool bEnabled)
{
	bIsRecording = bEnabled;
	
	if (bEnabled && Snapshots.Num() == 0)
	{
		RecordingStartTime = GetWorld()->GetTimeSeconds();
	}
}

void URecordingComponent::ClearRecording()
{
	Snapshots.Empty();
	RecordingStartTime = GetWorld()->GetTimeSeconds();
	TimeSinceLastRecord = 0.f;
}

float URecordingComponent::GetRecordingDuration() const
{
	if (Snapshots.Num() == 0) return 0.f;
	return Snapshots.Last().TimeStamp;
}
