// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "InteractionComponent.generated.h"


UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class THEO_UNREAL_API UInteractionComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UInteractionComponent();
	
	UFUNCTION(BlueprintCallable)
	void TryInteract();

protected:
	UPROPERTY(EditAnywhere,BlueprintReadOnly,Category = "Interaction")
	float InteractionRange = 300.f;
	
	UPROPERTY(EditAnywhere,BlueprintReadOnly,Category = "Interaction")
	float Cooldown = 1.f;

public:	
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// Accesseur pour le dernier acteur avec lequel on a interagi
	UFUNCTION(BlueprintCallable, Category = "Interaction")
	AActor* GetLastInteractedActor() const { return LastInteractedActor; }

private :
	float LastInteractionTime = -100.f;

	// NOUVEAU : Stocke le dernier acteur avec lequel on a interagi
	UPROPERTY()
	AActor* LastInteractedActor = nullptr;
};