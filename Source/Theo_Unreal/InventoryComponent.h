// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "InventoryComponent.generated.h"

USTRUCT(BlueprintType)
struct FItemData
{
	GENERATED_BODY()
	
	UPROPERTY(BlueprintReadWrite, Category = "ItemData")
	FName ItemID;
	
	UPROPERTY(BlueprintReadWrite, Category = "ItemData")
	FString ItemName;	

};

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class THEO_UNREAL_API UInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UInventoryComponent();

	UFUNCTION(BlueprintCallable)
	void AddItem (FItemData item);
	
	UFUNCTION(BlueprintCallable)
	void RemoveItem (FItemData item);
	
	UFUNCTION(BlueprintCallable)
	bool HasItem (FItemData item);
	
protected:
	// Called when the game starts
	virtual void BeginPlay() override;
	
	UPROPERTY(BlueprintReadWrite, Category = "ItemInventory")
	TArray<FItemData> Items;

public:	
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

		
};
