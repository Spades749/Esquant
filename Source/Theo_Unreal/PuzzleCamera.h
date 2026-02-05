// PuzzleCamera.h
// Esquant - Caméra fixe pour le mode side-view puzzle.
// Gère la transition smooth depuis la caméra du joueur.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PuzzleCamera.generated.h"

class UCameraComponent;
class APlayerController;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnCameraTransitionComplete);

UCLASS()
class APuzzleCamera : public AActor
{
	GENERATED_BODY()

public:
	APuzzleCamera();

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

public:
	// ─── API ──────────────────────────────────────
	
	/** Démarre la transition vers cette caméra */
	UFUNCTION(BlueprintCallable, Category = "Puzzle Camera")
	void TransitionToThisCamera(APlayerController* PC, float Duration = 1.0f);

	/** Retourne à la caméra du joueur */
	UFUNCTION(BlueprintCallable, Category = "Puzzle Camera")
	void TransitionBackToPlayer(APlayerController* PC, float Duration = 1.0f);

	/** Coupe directement vers cette caméra (pas de transition) */
	UFUNCTION(BlueprintCallable, Category = "Puzzle Camera")
	void CutToThisCamera(APlayerController* PC);

	// ─── Events ───────────────────────────────────
	
	UPROPERTY(BlueprintAssignable, Category = "Puzzle Camera")
	FOnCameraTransitionComplete OnTransitionComplete;

protected:
	// ─── Blueprint Events ─────────────────────────
	
	UFUNCTION(BlueprintImplementableEvent, Category = "Puzzle Camera", meta = (DisplayName = "On Transition Started"))
	void BP_OnTransitionStarted(bool bToThisCamera);

	UFUNCTION(BlueprintImplementableEvent, Category = "Puzzle Camera", meta = (DisplayName = "On Transition Completed"))
	void BP_OnTransitionCompleted(bool bToThisCamera);

protected:
	// ─── Components ───────────────────────────────
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCameraComponent> CameraComponent;

	// ─── Config ───────────────────────────────────
	
	/** Durée par défaut de la transition */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Camera|Config")
	float DefaultTransitionDuration = 1.5f;

	/** Courbe d'interpolation pour la transition (optionnel) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Camera|Config")
	TObjectPtr<UCurveFloat> TransitionCurve;

	// ─── State ────────────────────────────────────
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Puzzle Camera|State")
	bool bIsTransitioning = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Puzzle Camera|State")
	bool bTransitioningToThis = true;

private:
	float TransitionAlpha = 0.0f;
	float TransitionDuration = 1.0f;
	
	UPROPERTY()
	TObjectPtr<APlayerController> CachedPlayerController;
	
	FVector StartLocation;
	FRotator StartRotation;
	FVector EndLocation;
	FRotator EndRotation;
	
	// Référence à la caméra d'origine du joueur pour le retour
	UPROPERTY()
	TObjectPtr<AActor> OriginalViewTarget;
};
