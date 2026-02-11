// Fill out your copyright notice in the Description page of Project Settings.


#include "InteractionComponent.h"
#include "InteractableInterface.h"
#include "RecordingComponent.h"

// Sets default values for this component's properties
UInteractionComponent::UInteractionComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;

	// ...
}


// Called every frame
void UInteractionComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// ...
}

void UInteractionComponent::TryInteract()
{
	if (GetWorld()->TimeSeconds - LastInteractionTime < Cooldown)
		return;
	
	AActor* Owner = GetOwner();
	if (!Owner) return;
	
	FVector Start = Owner->GetActorLocation();
	FVector End = Start + Owner->GetActorForwardVector() * InteractionRange;
	
	FHitResult Hit;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(Owner);
	
	if (GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params))
	{
		if (Hit.GetActor() &&
			Hit.GetActor()->Implements<UInteractableInterface>())
		{
			// NOUVEAU : Stocke l'acteur avec lequel on interagit
			LastInteractedActor = Hit.GetActor();
			
			// NOUVEAU : Notifie le RecordingComponent si présent
			if (URecordingComponent* RecordingComp = Owner->FindComponentByClass<URecordingComponent>())
			{
				RecordingComp->RecordInteraction(LastInteractedActor);
			}
			
			IInteractableInterface::Execute_Interact(Hit.GetActor(), Owner);
			LastInteractionTime = GetWorld()->TimeSeconds;
		}
	}
}