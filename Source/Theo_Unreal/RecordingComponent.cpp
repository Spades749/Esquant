// Fill out your copyright notice in the Description page of Project Settings.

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
	Snapshots.Reserve(1000); // Pré-alloue de la mémoire pour éviter les réallocations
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
	if (!Owner)
		return;

	FPlayerSnapshot NewSnapshot;
	NewSnapshot.TimeStamp = GetWorld()->GetTimeSeconds() - RecordingStartTime;
	NewSnapshot.Location = Owner->GetActorLocation();
	NewSnapshot.Rotation = Owner->GetActorRotation();

	// Si c'est un Character, on récupère aussi la vélocité
	if (ACharacter* Character = Cast<ACharacter>(Owner))
	{
		if (UCharacterMovementComponent* MovementComp = Character->GetCharacterMovement())
		{
			NewSnapshot.Velocity = MovementComp->Velocity;
		}
	}

	NewSnapshot.bWasInteracting = bInteractedThisFrame;
	NewSnapshot.InteractedActor = LastInteractedActor;

	Snapshots.Add(NewSnapshot);
}

void URecordingComponent::RecordInteraction(AActor* InteractedActor)
{
	bInteractedThisFrame = true;
	LastInteractedActor = InteractedActor;
}

bool URecordingComponent::GetSnapshotAtTime(float Time, FPlayerSnapshot& OutSnapshot)
{
	if (Snapshots.Num() == 0)
		return false;

	// Si le temps demandé est avant le début
	if (Time <= Snapshots[0].TimeStamp)
	{
		OutSnapshot = Snapshots[0];
		return true;
	}

	// Si le temps demandé est après la fin
	if (Time >= Snapshots.Last().TimeStamp)
	{
		OutSnapshot = Snapshots.Last();
		return true;
	}

	// Trouve les deux snapshots entre lesquels interpoler
	for (int32 i = 0; i < Snapshots.Num() - 1; i++)
	{
		if (Snapshots[i].TimeStamp <= Time && Snapshots[i + 1].TimeStamp >= Time)
		{
			const FPlayerSnapshot& Prev = Snapshots[i];
			const FPlayerSnapshot& Next = Snapshots[i + 1];

			// Calcule le facteur d'interpolation
			float Alpha = (Time - Prev.TimeStamp) / (Next.TimeStamp - Prev.TimeStamp);

			// Interpole les valeurs
			OutSnapshot.TimeStamp = Time;
			OutSnapshot.Location = FMath::Lerp(Prev.Location, Next.Location, Alpha);
			OutSnapshot.Rotation = FMath::Lerp(Prev.Rotation, Next.Rotation, Alpha);
			OutSnapshot.Velocity = FMath::Lerp(Prev.Velocity, Next.Velocity, Alpha);

			// Pour l'interaction, on prend celle du snapshot précédent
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
	if (Snapshots.Num() == 0)
		return 0.f;
	
	return Snapshots.Last().TimeStamp;
}
