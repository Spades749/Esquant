// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "RecordingComponent.h"
#include "CloneActor.generated.h"

/**
 * Clone qui rejoue les actions du joueur avec un délai
 */
UCLASS()
class THEO_UNREAL_API ACloneActor : public ACharacter
{
	GENERATED_BODY()

public:
	ACloneActor();

	virtual void Tick(float DeltaTime) override;

	// Définit le RecordingComponent source dont on va lire les données
	UFUNCTION(BlueprintCallable, Category = "Clone")
	void SetRecordingSource(URecordingComponent* Source);

	// Définit le délai en secondes entre les actions du joueur et du clone
	UFUNCTION(BlueprintCallable, Category = "Clone")
	void SetTimeDelay(float Delay);

	// Active/Désactive le clone
	UFUNCTION(BlueprintCallable, Category = "Clone")
	void SetCloneActive(bool bActive);

	// Spawn le clone avec un délai spécifique
	UFUNCTION(BlueprintCallable, Category = "Clone")
	static ACloneActor* SpawnClone(UObject* WorldContextObject, URecordingComponent* RecordingSource, 
	                                float TimeDelay, TSubclassOf<ACloneActor> CloneClass);

protected:
	virtual void BeginPlay() override;

private:
	// Source de l'enregistrement
	UPROPERTY()
	URecordingComponent* RecordingComponent;

	// Délai en secondes
	UPROPERTY(EditAnywhere, Category = "Clone", meta = (ClampMin = "0.1", ClampMax = "30.0"))
	float DelaySeconds = 3.0f;

	// Temps de playback actuel
	float PlaybackTime = 0.f;

	// Est-ce que le clone est actif ?
	UPROPERTY(EditAnywhere, Category = "Clone")
	bool bIsActive = true;

	// Temps au début du playback
	float PlaybackStartTime = 0.f;

	// Dernier snapshot interpolé
	FPlayerSnapshot CurrentSnapshot;

	// Index du dernier snapshot d'interaction traité
	int32 LastInteractionIndex = -1;

	// Met à jour la position et rotation du clone
	void UpdateCloneTransform();

	// Gère les interactions enregistrées
	void HandleInteractions();

	// Référence au component d'interaction (si le clone en a un)
	UPROPERTY()
	class UInteractionComponent* InteractionComp;
};
