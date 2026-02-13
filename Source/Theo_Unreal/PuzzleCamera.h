// PuzzleCamera.h
// Esquant - Fixed camera for side-view puzzle mode.
// Handles smooth transition from the player camera.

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
	
	/** Starts the transition to this camera */
	UFUNCTION(BlueprintCallable, Category = "Puzzle Camera")
	void TransitionToThisCamera(APlayerController* PC, float Duration = 1.0f);

	/** Returns to the player's camera */
	UFUNCTION(BlueprintCallable, Category = "Puzzle Camera")
	void TransitionBackToPlayer(APlayerController* PC, float Duration = 1.0f);

	/** Cuts directly to this camera (no transition) */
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
	
	/** Default transition duration */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Camera|Config")
	float DefaultTransitionDuration = 1.5f;

	/** Interpolation curve for transition (optional) */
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
	
	// Reference to original player camera for return transition
	UPROPERTY()
	TObjectPtr<AActor> OriginalViewTarget;
};
