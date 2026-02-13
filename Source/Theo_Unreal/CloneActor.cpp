// CloneActor.cpp
// Esquant - Time-delayed clone replay implementation.

#include "CloneActor.h"
#include "InteractionComponent.h"
#include "InteractableInterface.h"
#include "PuzzleTypes.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"

ACloneActor::ACloneActor()
{
	PrimaryActorTick.bCanEverTick = true;
}

void ACloneActor::BeginPlay()
{
	Super::BeginPlay();
	PlaybackStartTime = GetWorld()->GetTimeSeconds();
	InteractionComp = FindComponentByClass<UInteractionComponent>();
}

void ACloneActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bIsActive || !RecordingComponent) return;

	const float CurrentTime = GetWorld()->GetTimeSeconds() - PlaybackStartTime;
	PlaybackTime = FMath::Max(0.f, CurrentTime - DelaySeconds);

	UpdateCloneTransform();
	HandleInteractions();
}

void ACloneActor::UpdateCloneTransform()
{
	if (!RecordingComponent) return;

	if (RecordingComponent->GetSnapshotAtTime(PlaybackTime, CurrentSnapshot))
	{
		SetActorLocation(CurrentSnapshot.Location);
		SetActorRotation(CurrentSnapshot.Rotation);

		if (UCharacterMovementComponent* MovementComp = GetCharacterMovement())
		{
			MovementComp->Velocity = CurrentSnapshot.Velocity;
		}
	}
}

void ACloneActor::HandleInteractions()
{
	if (!RecordingComponent) return;

	const TArray<FPlayerSnapshot>& Snapshots = RecordingComponent->GetSnapshots();

	for (int32 i = LastInteractionIndex + 1; i < Snapshots.Num(); i++)
	{
		const FPlayerSnapshot& Snapshot = Snapshots[i];

		if (Snapshot.TimeStamp > PlaybackTime) break;

		if (Snapshot.bWasInteracting && IsValid(Snapshot.InteractedActor))
		{
			if (Snapshot.InteractedActor->Implements<UInteractableInterface>())
			{
				if (IInteractableInterface::Execute_CanInteract(Snapshot.InteractedActor, this))
				{
					IInteractableInterface::Execute_Interact(Snapshot.InteractedActor, this);
					UE_LOG(LogPuzzle, Log, TEXT("Clone interacted with: %s"), 
					       *Snapshot.InteractedActor->GetName());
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
	SetActorHiddenInGame(!bActive);
	SetActorEnableCollision(bActive);
}

ACloneActor* ACloneActor::SpawnClone(UObject* WorldContextObject, URecordingComponent* RecordingSource, 
                                      float TimeDelay, TSubclassOf<ACloneActor> CloneClass)
{
	if (!WorldContextObject || !RecordingSource) return nullptr;

	UWorld* World = WorldContextObject->GetWorld();
	if (!World) return nullptr;

	FVector SpawnLocation = FVector::ZeroVector;
	FRotator SpawnRotation = FRotator::ZeroRotator;

	const TArray<FPlayerSnapshot>& Snapshots = RecordingSource->GetSnapshots();
	if (Snapshots.Num() > 0)
	{
		SpawnLocation = Snapshots[0].Location;
		SpawnRotation = Snapshots[0].Rotation;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	UClass* ClassToSpawn = CloneClass ? CloneClass.Get() : ACloneActor::StaticClass();
	
	ACloneActor* Clone = World->SpawnActor<ACloneActor>(ClassToSpawn, SpawnLocation, SpawnRotation, SpawnParams);

	if (Clone)
	{
		Clone->SetRecordingSource(RecordingSource);
		Clone->SetTimeDelay(TimeDelay);
	}

	return Clone;
}
