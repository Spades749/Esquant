// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "RecordingComponent.generated.h"

/**
 * Structure pour enregistrer l'état du joueur à un instant T
 */
USTRUCT(BlueprintType)
struct FPlayerSnapshot
{
	GENERATED_BODY()

	UPROPERTY()
	float TimeStamp;

	UPROPERTY()
	FVector Location;

	UPROPERTY()
	FRotator Rotation;

	UPROPERTY()
	FVector Velocity;

	UPROPERTY()
	bool bWasInteracting;

	UPROPERTY()
	AActor* InteractedActor;

	FPlayerSnapshot()
		: TimeStamp(0.f)
		, Location(FVector::ZeroVector)
		, Rotation(FRotator::ZeroRotator)
		, Velocity(FVector::ZeroVector)
		, bWasInteracting(false)
		, InteractedActor(nullptr)
	{
	}
};

/**
 * Component qui enregistre toutes les actions du joueur pour les rejouer plus tard
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class THEO_UNREAL_API URecordingComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	URecordingComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// Enregistre une interaction
	UFUNCTION(BlueprintCallable, Category = "Recording")
	void RecordInteraction(AActor* InteractedActor);

	// Récupère un snapshot à un temps donné (avec interpolation)
	UFUNCTION(BlueprintCallable, Category = "Recording")
	bool GetSnapshotAtTime(float Time, FPlayerSnapshot& OutSnapshot);

	// Active/Désactive l'enregistrement
	UFUNCTION(BlueprintCallable, Category = "Recording")
	void SetRecording(bool bEnabled);

	// Efface tous les enregistrements
	UFUNCTION(BlueprintCallable, Category = "Recording")
	void ClearRecording();

	// Récupère le temps total enregistré
	UFUNCTION(BlueprintCallable, Category = "Recording")
	float GetRecordingDuration() const;

	// Accesseur pour les snapshots (utilisé par le clone)
	const TArray<FPlayerSnapshot>& GetSnapshots() const { return Snapshots; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Recording")
	bool bIsRecording = true;
protected:
	virtual void BeginPlay() override;

private:
	// Tableau de tous les snapshots enregistrés
	UPROPERTY()
	TArray<FPlayerSnapshot> Snapshots;

	// Fréquence d'enregistrement (en secondes)
	UPROPERTY(EditAnywhere, Category = "Recording", meta = (ClampMin = "0.01", ClampMax = "0.5"))
	float RecordingFrequency = 0.05f; // 20 fois par seconde

	// Timer pour l'enregistrement
	float TimeSinceLastRecord = 0.f;

	// Est-ce qu'on enregistre actuellement ?

	// Temps de jeu au début de l'enregistrement
	float RecordingStartTime = 0.f;

	// Enregistre un snapshot du joueur
	void RecordSnapshot();

	// Référence au dernier acteur avec lequel on a interagi
	UPROPERTY()
	AActor* LastInteractedActor = nullptr;

	bool bInteractedThisFrame = false;
};
