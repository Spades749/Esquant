// PuzzleCamera.cpp
// Esquant - Implémentation de la caméra side-view.
// Utilise SetViewTargetWithBlend pour une transition smooth.

#include "PuzzleCamera.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "PuzzleTypes.h"

APuzzleCamera::APuzzleCamera()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	CameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("CameraComponent"));
	CameraComponent->SetupAttachment(SceneRoot);
	
	// Configuration par défaut pour side-view
	CameraComponent->SetFieldOfView(60.0f);
	CameraComponent->bUsePawnControlRotation = false;
}

void APuzzleCamera::BeginPlay()
{
	Super::BeginPlay();

	UE_LOG(LogPuzzle, Log, TEXT("PuzzleCamera [%s]: Ready at %s, Rotation=%s"),
		*GetName(), *GetActorLocation().ToString(), *GetActorRotation().ToString());
}

void APuzzleCamera::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bIsTransitioning) return;

	// Avancer l'alpha
	TransitionAlpha += DeltaTime / FMath::Max(TransitionDuration, 0.01f);

	if (TransitionAlpha >= 1.0f)
	{
		// Transition terminée
		TransitionAlpha = 1.0f;
		bIsTransitioning = false;
		SetActorTickEnabled(false);

		BP_OnTransitionCompleted(bTransitioningToThis);
		OnTransitionComplete.Broadcast();

		UE_LOG(LogPuzzle, Log, TEXT("PuzzleCamera [%s]: Transition COMPLETED (ToThis=%d)"),
			*GetName(), bTransitioningToThis);
	}
}

void APuzzleCamera::TransitionToThisCamera(APlayerController* PC, float Duration)
{
	if (!PC)
	{
		UE_LOG(LogPuzzle, Error, TEXT("PuzzleCamera [%s]: TransitionToThisCamera called with null PlayerController"),
			*GetName());
		return;
	}

	// Sauvegarder la cible de vue actuelle pour le retour
	OriginalViewTarget = PC->GetViewTarget();
	CachedPlayerController = PC;

	// Utiliser SetViewTargetWithBlend d'Unreal (gère tout automatiquement)
	FViewTargetTransitionParams TransitionParams;
	TransitionParams.BlendTime = Duration;
	TransitionParams.BlendFunction = EViewTargetBlendFunction::VTBlend_EaseInOut;
	TransitionParams.BlendExp = 2.0f;

	PC->SetViewTargetWithBlend(this, Duration, TransitionParams.BlendFunction, TransitionParams.BlendExp);

	bIsTransitioning = true;
	bTransitioningToThis = true;
	TransitionAlpha = 0.0f;
	TransitionDuration = Duration;
	SetActorTickEnabled(true);

	BP_OnTransitionStarted(true);

	UE_LOG(LogPuzzle, Log, TEXT("PuzzleCamera [%s]: Transitioning TO this camera (Duration=%.2f)"),
		*GetName(), Duration);
}

void APuzzleCamera::TransitionBackToPlayer(APlayerController* PC, float Duration)
{
	if (!PC)
	{
		PC = CachedPlayerController;
	}

	if (!PC)
	{
		UE_LOG(LogPuzzle, Error, TEXT("PuzzleCamera [%s]: TransitionBackToPlayer - no PlayerController"),
			*GetName());
		return;
	}

	AActor* TargetActor = OriginalViewTarget;
	if (!TargetActor)
	{
		// Fallback : utiliser le Pawn du joueur
		TargetActor = PC->GetPawn();
	}

	if (!TargetActor)
	{
		UE_LOG(LogPuzzle, Error, TEXT("PuzzleCamera [%s]: TransitionBackToPlayer - no valid target"),
			*GetName());
		return;
	}

	FViewTargetTransitionParams TransitionParams;
	TransitionParams.BlendTime = Duration;
	TransitionParams.BlendFunction = EViewTargetBlendFunction::VTBlend_EaseInOut;
	TransitionParams.BlendExp = 2.0f;

	PC->SetViewTargetWithBlend(TargetActor, Duration, TransitionParams.BlendFunction, TransitionParams.BlendExp);

	bIsTransitioning = true;
	bTransitioningToThis = false;
	TransitionAlpha = 0.0f;
	TransitionDuration = Duration;
	SetActorTickEnabled(true);

	BP_OnTransitionStarted(false);

	UE_LOG(LogPuzzle, Log, TEXT("PuzzleCamera [%s]: Transitioning BACK to player (Duration=%.2f)"),
		*GetName(), Duration);
}

void APuzzleCamera::CutToThisCamera(APlayerController* PC)
{
	if (!PC)
	{
		UE_LOG(LogPuzzle, Error, TEXT("PuzzleCamera [%s]: CutToThisCamera called with null PlayerController"),
			*GetName());
		return;
	}

	OriginalViewTarget = PC->GetViewTarget();
	CachedPlayerController = PC;

	PC->SetViewTarget(this);

	BP_OnTransitionCompleted(true);
	OnTransitionComplete.Broadcast();

	UE_LOG(LogPuzzle, Log, TEXT("PuzzleCamera [%s]: CUT to this camera"), *GetName());
}
