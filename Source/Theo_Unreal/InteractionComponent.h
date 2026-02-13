// InteractionComponent.h
// Esquant - Handles line-trace interaction with IInteractableInterface actors.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "InteractionComponent.generated.h"

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class THEO_UNREAL_API UInteractionComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	UInteractionComponent();
	
	/** Performs a line trace and interacts with the hit actor if valid */
	UFUNCTION(BlueprintCallable, Category = "Interaction")
	void TryInteract();

	UFUNCTION(BlueprintCallable, Category = "Interaction")
	AActor* GetLastInteractedActor() const { return LastInteractedActor; }

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction")
	float InteractionRange = 300.f;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction")
	float Cooldown = 1.f;

private:
	float LastInteractionTime = -100.f;

	UPROPERTY()
	AActor* LastInteractedActor = nullptr;
};
