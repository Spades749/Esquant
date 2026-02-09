// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "InventoryComponent.generated.h"

USTRUCT(BlueprintType)
struct FInventoryItemData
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ItemData")
	FName ItemID;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ItemData")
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
	void AddItem (FInventoryItemData item);
	
	UFUNCTION(BlueprintCallable)
	void RemoveItem (FName itemID);
	
	UFUNCTION(BlueprintCallable)
	bool HasItem (FName itemID);
	
protected:
	// Called when the game starts
	virtual void BeginPlay() override;
	
	UPROPERTY(BlueprintReadWrite, Category = "ItemInventory")
	TArray<FInventoryItemData> Items;

public:	
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

		
};
