// Fill out your copyright notice in the Description page of Project Settings.


#include "InventoryComponent.h"

// Sets default values for this component's properties
UInventoryComponent::UInventoryComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;

	// ...
}

void UInventoryComponent::AddItem(FInventoryItemData item)
{
	Items.Add(item);
}

void UInventoryComponent::RemoveItem(FName itemID)
{
	for (int32 i = Items.Num() - 1; i >= 0; i--)
	{
		if (Items[i].ItemID == itemID)
		{
			Items.RemoveAt(i);
			break;
		}
	}
}

bool UInventoryComponent::HasItem(FName itemID)
{
	for (int32 i = Items.Num() - 1; i >= 0; i--)
	{
		if (Items[i].ItemID == itemID)
		{
			return true;
		}
	}
	return false;
}


// Called when the game starts
void UInventoryComponent::BeginPlay()
{
	Super::BeginPlay();

	// ...
}


// Called every frame
void UInventoryComponent::TickComponent(float DeltaTime, ELevelTick TickType,
                                        FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// ...
}
