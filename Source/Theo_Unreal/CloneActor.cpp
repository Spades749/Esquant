// Fill out your copyright notice in the Description page of Project Settings.

#include "CloneActor.h"
#include "InteractionComponent.h"
#include "InteractableInterface.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"

ACloneActor::ACloneActor()
{
	PrimaryActorTick.bCanEverTick = true;

	// Optionnel : Désactive les collisions avec le joueur si nécessaire
	// GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
}

void ACloneActor::BeginPlay()
{
	Super::BeginPlay();
	
	PlaybackStartTime = GetWorld()->GetTimeSeconds();

	// Trouve le component d'interaction si le clone en a un
	InteractionComp = FindComponentByClass<UInteractionComponent>();
}

void ACloneActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bIsActive || !RecordingComponent)
		return;

	// Calcule le temps de playback (temps actuel - délai)
	float CurrentTime = GetWorld()->GetTimeSeconds() - PlaybackStartTime;
	PlaybackTime = FMath::Max(0.f, CurrentTime - DelaySeconds);

	UpdateCloneTransform();
	HandleInteractions();
}

void ACloneActor::UpdateCloneTransform()
{
	if (!RecordingComponent)
		return;

	// Récupère le snapshot interpolé au temps actuel
	if (RecordingComponent->GetSnapshotAtTime(PlaybackTime, CurrentSnapshot))
	{
		// Met à jour la position et rotation
		SetActorLocation(CurrentSnapshot.Location);
		SetActorRotation(CurrentSnapshot.Rotation);

		// Optionnel : Met à jour la vélocité pour les animations
		if (UCharacterMovementComponent* MovementComp = GetCharacterMovement())
		{
			MovementComp->Velocity = CurrentSnapshot.Velocity;
		}
	}
}

void ACloneActor::HandleInteractions()
{
	if (!RecordingComponent)
		return;

	const TArray<FPlayerSnapshot>& Snapshots = RecordingComponent->GetSnapshots();

	// Parcourt les snapshots pour trouver les interactions
	for (int32 i = LastInteractionIndex + 1; i < Snapshots.Num(); i++)
	{
		const FPlayerSnapshot& Snapshot = Snapshots[i];

		// Si ce snapshot est dans le futur du playback, on arrête
		if (Snapshot.TimeStamp > PlaybackTime)
			break;

		// Si ce snapshot contient une interaction
		if (Snapshot.bWasInteracting && Snapshot.InteractedActor)
		{
			// Vérifie que l'acteur existe toujours
			if (IsValid(Snapshot.InteractedActor))
			{
				// Si l'acteur implémente l'interface Interactable
				if (Snapshot.InteractedActor->Implements<UInteractableInterface>())
				{
					// Vérifie si on peut interagir
					if (IInteractableInterface::Execute_CanInteract(Snapshot.InteractedActor, this))
					{
						// Execute l'interaction
						IInteractableInterface::Execute_Interact(Snapshot.InteractedActor, this);
						
						UE_LOG(LogTemp, Log, TEXT("Clone interacted with: %s"), 
						       *Snapshot.InteractedActor->GetName());
					}
				}
			}

			LastInteractionIndex = i;
		}
	}
}

void ACloneActor::SetRecordingSource(URecordingComponent* Source)
{
	RecordingComponent = Source;
	LastInteractionIndex = -1;
	PlaybackTime = 0.f;
	PlaybackStartTime = GetWorld()->GetTimeSeconds();
}

void ACloneActor::SetTimeDelay(float Delay)
{
	DelaySeconds = FMath::Max(0.1f, Delay);
}

void ACloneActor::SetCloneActive(bool bActive)
{
	bIsActive = bActive;
	
	// Optionnel : Cache le clone quand il est inactif
	SetActorHiddenInGame(!bActive);
	SetActorEnableCollision(bActive);
}

ACloneActor* ACloneActor::SpawnClone(UObject* WorldContextObject, URecordingComponent* RecordingSource, 
                                      float TimeDelay, TSubclassOf<ACloneActor> CloneClass)
{
	if (!WorldContextObject || !RecordingSource)
		return nullptr;

	UWorld* World = WorldContextObject->GetWorld();
	if (!World)
		return nullptr;

	// Position de spawn (pourrait être la position initiale du joueur)
	FVector SpawnLocation = FVector::ZeroVector;
	FRotator SpawnRotation = FRotator::ZeroRotator;

	// Si on a des snapshots, utilise la position du premier
	const TArray<FPlayerSnapshot>& Snapshots = RecordingSource->GetSnapshots();
	if (Snapshots.Num() > 0)
	{
		SpawnLocation = Snapshots[0].Location;
		SpawnRotation = Snapshots[0].Rotation;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	// Détermine la classe à utiliser
	UClass* ClassToSpawn = CloneClass ? CloneClass.Get() : ACloneActor::StaticClass();
	
	ACloneActor* Clone = World->SpawnActor<ACloneActor>(
		ClassToSpawn,
		SpawnLocation,
		SpawnRotation,
		SpawnParams
	);

	if (Clone)
	{
		Clone->SetRecordingSource(RecordingSource);
		Clone->SetTimeDelay(TimeDelay);
	}

	return Clone;
}