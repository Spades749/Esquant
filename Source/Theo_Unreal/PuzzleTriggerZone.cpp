// PuzzleTriggerZone.cpp
// Esquant - Zone de déclenchement pour entrer dans une salle de puzzle.
// Détecte l'overlap avec un Pawn (le joueur) et signale au PuzzleRoomManager.

#include "PuzzleTriggerZone.h"
#include "PuzzleRoomManager.h"
#include "Components/BoxComponent.h"
#include "GameFramework/Pawn.h"

APuzzleTriggerZone::APuzzleTriggerZone()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
	TriggerBox->SetupAttachment(SceneRoot);
	TriggerBox->SetBoxExtent(FVector(200.0f, 200.0f, 150.0f));
	TriggerBox->SetCollisionProfileName(TEXT("Trigger"));
	TriggerBox->SetGenerateOverlapEvents(true);
}

void APuzzleTriggerZone::BeginPlay()
{
	Super::BeginPlay();

	bIsActive = bStartActive;

	TriggerBox->OnComponentBeginOverlap.AddDynamic(this, &APuzzleTriggerZone::OnOverlapBegin);
	TriggerBox->OnComponentEndOverlap.AddDynamic(this, &APuzzleTriggerZone::OnOverlapEnd);

	if (!PuzzleManager)
	{
		UE_LOG(LogTemp, Warning, TEXT("PuzzleTriggerZone [%s]: No PuzzleManager assigned!"), *GetName());
	}

	UE_LOG(LogTemp, Log, TEXT("PuzzleTriggerZone [%s]: Ready. PuzzleIndex=%d, Active=%d, OneShot=%d"),
		*GetName(), PuzzleIndex, bIsActive, bOneShot);
}

void APuzzleTriggerZone::OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
	bool bFromSweep, const FHitResult& SweepResult)
{
	if (!bIsActive) return;
	if (bOneShot && bHasTriggered) return;

	// Seul le joueur (Pawn possédé) déclenche la zone
	APawn* Pawn = Cast<APawn>(OtherActor);
	if (!Pawn || !Pawn->IsPlayerControlled()) return;

	if (!PuzzleManager)
	{
		UE_LOG(LogTemp, Error, TEXT("PuzzleTriggerZone [%s]: Cannot trigger - no PuzzleManager"), *GetName());
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("PuzzleTriggerZone [%s]: Player entered -> Starting puzzle %d"), *GetName(), PuzzleIndex);

	bHasTriggered = true;
	PuzzleManager->BeginPuzzle(PuzzleIndex);

	BP_OnPlayerEnteredZone(OtherActor);

	if (bOneShot)
	{
		bIsActive = false;
	}
}

void APuzzleTriggerZone::OnOverlapEnd(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	APawn* Pawn = Cast<APawn>(OtherActor);
	if (!Pawn || !Pawn->IsPlayerControlled()) return;

	BP_OnPlayerExitedZone(OtherActor);
}

void APuzzleTriggerZone::SetZoneActive(bool bActive)
{
	bIsActive = bActive;

	UE_LOG(LogTemp, Log, TEXT("PuzzleTriggerZone [%s]: SetActive=%d"), *GetName(), bIsActive);
}

void APuzzleTriggerZone::ReactivateZone()
{
	bIsActive = true;
	bHasTriggered = false;

	UE_LOG(LogTemp, Log, TEXT("PuzzleTriggerZone [%s]: Reactivated"), *GetName());
}