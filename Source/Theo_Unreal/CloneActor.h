// CloneActor.h
// Esquant - Time-delayed clone that replays player actions (TPS mode).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "RecordingComponent.h"
#include "CloneActor.generated.h"

/** Clone that replays the player's recorded actions with a time delay */
UCLASS()
class THEO_UNREAL_API ACloneActor : public ACharacter
{
	GENERATED_BODY()

public:
	ACloneActor();

	virtual void Tick(float DeltaTime) override;

	/** Sets the RecordingComponent source to read data from */
	UFUNCTION(BlueprintCallable, Category = "Clone")
	void SetRecordingSource(URecordingComponent* Source);

	/** Sets the time delay in seconds between player and clone actions */
	UFUNCTION(BlueprintCallable, Category = "Clone")
	void SetTimeDelay(float Delay);

	UFUNCTION(BlueprintCallable, Category = "Clone")
	void SetCloneActive(bool bActive);

	/** Spawns a clone with a specific delay */
	UFUNCTION(BlueprintCallable, Category = "Clone")
	static ACloneActor* SpawnClone(UObject* WorldContextObject, URecordingComponent* RecordingSource, 
									float TimeDelay, TSubclassOf<ACloneActor> CloneClass);

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY()
	URecordingComponent* RecordingComponent = nullptr;

	UPROPERTY(EditAnywhere, Category = "Clone", meta = (ClampMin = "0.1", ClampMax = "30.0"))
	float DelaySeconds = 3.0f;

	float PlaybackTime = 0.f;

	UPROPERTY(EditAnywhere, Category = "Clone")
	bool bIsActive = true;

	float PlaybackStartTime = 0.f;
	FPlayerSnapshot CurrentSnapshot;
	int32 LastInteractionIndex = -1;

	void UpdateCloneTransform();
	void HandleInteractions();

	UPROPERTY()
	class UInteractionComponent* InteractionComp = nullptr;
};
