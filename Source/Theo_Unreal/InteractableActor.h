// InteractableActor.h
// Esquant - Base class for interactable actors. Override in Blueprints.

#pragma once

#include "CoreMinimal.h"
#include "InteractableInterface.h"
#include "GameFramework/Actor.h"
#include "InteractableActor.generated.h"

UCLASS()
class THEO_UNREAL_API AInteractableActor : public AActor, public IInteractableInterface
{
	GENERATED_BODY()
	
public:	
	AInteractableActor();
	
	virtual void Interact_Implementation(AActor* Interactor) override;
	virtual bool CanInteract_Implementation(AActor* Interactor) override;

protected:
	UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "Interaction")
	bool bIsEnabled = true;
};
