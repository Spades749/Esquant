// InventoryComponent.h
// Esquant - Simple inventory system using item data structs.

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

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class THEO_UNREAL_API UInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	UInventoryComponent();

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void AddItem(FInventoryItemData Item);
	
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void RemoveItem(FName ItemID);
	
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool HasItem(FName ItemID) const;
	
protected:
	UPROPERTY(BlueprintReadWrite, Category = "Inventory")
	TArray<FInventoryItemData> Items;
};
