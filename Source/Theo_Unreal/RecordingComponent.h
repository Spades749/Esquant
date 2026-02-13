// RecordingComponent.h
// Esquant - Records player state snapshots for time-delayed clone replay (TPS mode).

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "RecordingComponent.generated.h"

/** Player state captured at a single point in time */
USTRUCT(BlueprintType)
struct FPlayerSnapshot
{
	GENERATED_BODY()

	UPROPERTY()
	float TimeStamp = 0.f;

	UPROPERTY()
	FVector Location = FVector::ZeroVector;

	UPROPERTY()
	FRotator Rotation = FRotator::ZeroRotator;

	UPROPERTY()
	FVector Velocity = FVector::ZeroVector;

	UPROPERTY()
	bool bWasInteracting = false;

	UPROPERTY()
	AActor* InteractedActor = nullptr;
};

/**
 * Records periodic snapshots of the owning actor for time-based replay.
 * Used by CloneActor to replay the player's movement with a delay.
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class THEO_UNREAL_API URecordingComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	URecordingComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Records an interaction event for the current frame */
	UFUNCTION(BlueprintCallable, Category = "Recording")
	void RecordInteraction(AActor* InteractedActor);

	/** Returns an interpolated snapshot at the given time */
	UFUNCTION(BlueprintCallable, Category = "Recording")
	bool GetSnapshotAtTime(float Time, FPlayerSnapshot& OutSnapshot);

	UFUNCTION(BlueprintCallable, Category = "Recording")
	void SetRecording(bool bEnabled);

	UFUNCTION(BlueprintCallable, Category = "Recording")
	void ClearRecording();

	UFUNCTION(BlueprintCallable, Category = "Recording")
	float GetRecordingDuration() const;

	const TArray<FPlayerSnapshot>& GetSnapshots() const { return Snapshots; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Recording")
	bool bIsRecording = true;

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY()
	TArray<FPlayerSnapshot> Snapshots;

	UPROPERTY(EditAnywhere, Category = "Recording", meta = (ClampMin = "0.01", ClampMax = "0.5"))
	float RecordingFrequency = 0.05f;

	float TimeSinceLastRecord = 0.f;
	float RecordingStartTime = 0.f;

	void RecordSnapshot();

	UPROPERTY()
	AActor* LastInteractedActor = nullptr;

	bool bInteractedThisFrame = false;
};
