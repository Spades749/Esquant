// InteractableActor.cpp
// Esquant - Base interactable actor implementation.

#include "InteractableActor.h"

AInteractableActor::AInteractableActor()
{
	PrimaryActorTick.bCanEverTick = false;
}

void AInteractableActor::Interact_Implementation(AActor* Interactor)
{
	// Override in Blueprint
}

bool AInteractableActor::CanInteract_Implementation(AActor* Interactor)
{
	return bIsEnabled;
}
