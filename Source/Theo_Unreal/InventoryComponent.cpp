// InventoryComponent.cpp
// Esquant - Inventory component implementation.

#include "InventoryComponent.h"

UInventoryComponent::UInventoryComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UInventoryComponent::AddItem(FInventoryItemData Item)
{
	Items.Add(Item);
}

void UInventoryComponent::RemoveItem(FName ItemID)
{
	for (int32 i = Items.Num() - 1; i >= 0; i--)
	{
		if (Items[i].ItemID == ItemID)
		{
			Items.RemoveAt(i);
			return;
		}
	}
}

bool UInventoryComponent::HasItem(FName ItemID) const
{
	for (const FInventoryItemData& Item : Items)
	{
		if (Item.ItemID == ItemID)
		{
			return true;
		}
	}
	return false;
}
