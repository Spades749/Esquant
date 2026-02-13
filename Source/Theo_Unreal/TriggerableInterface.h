// TriggerableInterface.h
// Esquant - Interface for triggerable objects (portals, doors, bridges...)
// Implemented by any actor reacting to pressure plate activation.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "TriggerableInterface.generated.h"

UINTERFACE(MinimalAPI, Blueprintable)
class UTriggerableInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * Interface for objects that can be triggered by pressure plates.
 * Examples: Portals (reactivation), doors (open/close), bridges.
 */
class THEO_UNREAL_API ITriggerableInterface
{
	GENERATED_BODY()

public:
	/**
	 * Called when the object is triggered by a plate or another activator.
	 * @param bActivated - true = activation, false = deactivation
	 * @param Instigator - the actor responsible for triggering (player, clone...)
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Triggerable")
	void OnTriggered(bool bActivated, AActor* Instigator);
};
