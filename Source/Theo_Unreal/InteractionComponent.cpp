// InteractionComponent.cpp
// Esquant - Line-trace interaction with cooldown.

#include "InteractionComponent.h"
#include "InteractableInterface.h"
#include "RecordingComponent.h"

UInteractionComponent::UInteractionComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UInteractionComponent::TryInteract()
{
	if (GetWorld()->TimeSeconds - LastInteractionTime < Cooldown)
		return;
	
	AActor* Owner = GetOwner();
	if (!Owner) return;
	
	const FVector Start = Owner->GetActorLocation();
	const FVector End = Start + Owner->GetActorForwardVector() * InteractionRange;
	
	FHitResult Hit;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(Owner);
	
	if (GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params))
	{
		if (Hit.GetActor() && Hit.GetActor()->Implements<UInteractableInterface>())
		{
			LastInteractedActor = Hit.GetActor();
			
			// Notify RecordingComponent if present
			if (URecordingComponent* RecordingComp = Owner->FindComponentByClass<URecordingComponent>())
			{
				RecordingComp->RecordInteraction(LastInteractedActor);
			}
			
			IInteractableInterface::Execute_Interact(Hit.GetActor(), Owner);
			LastInteractionTime = GetWorld()->TimeSeconds;
		}
	}
}
