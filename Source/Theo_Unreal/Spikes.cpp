// Spikes.cpp
// Esquant - Implémentation de la zone de mort.
// Configuration collision pour détecter les Pawns.

#include "Spikes.h"
#include "PuzzleGrid.h"
#include "Components/BoxComponent.h"
#include "GameFramework/Pawn.h"

ASpikes::ASpikes()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	SpikesMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SpikesMesh"));
	SpikesMesh->SetupAttachment(SceneRoot);
	SpikesMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	KillZone = CreateDefaultSubobject<UBoxComponent>(TEXT("KillZone"));
	KillZone->SetupAttachment(SceneRoot);
	
	// Configuration collision pour détecter les Pawns
	KillZone->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	KillZone->SetCollisionObjectType(ECC_WorldStatic);
	KillZone->SetCollisionResponseToAllChannels(ECR_Ignore);
	KillZone->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	KillZone->SetGenerateOverlapEvents(true);
	
	// Taille par défaut
	KillZone->SetBoxExtent(FVector(100.0f, 100.0f, 50.0f));
}

void ASpikes::BeginPlay()
{
	Super::BeginPlay();
	SnapToGrid();

	// Bind overlap event
	KillZone->OnComponentBeginOverlap.AddDynamic(this, &ASpikes::OnKillZoneBeginOverlap);

	UE_LOG(LogPuzzle, Log, TEXT("Spikes [%s]: Position=(%d,%d), KillableTag=%s"),
		*GetName(), GridPosition.X, GridPosition.Y,
		KillableTag.IsNone() ? TEXT("ANY") : *KillableTag.ToString());
}

void ASpikes::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	SnapToGrid();
}

#if WITH_EDITOR
void ASpikes::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	const FName PropertyName = PropertyChangedEvent.GetPropertyName();
	if (PropertyName == GET_MEMBER_NAME_CHECKED(ASpikes, GridPosition) ||
		PropertyName == GET_MEMBER_NAME_CHECKED(ASpikes, Grid) ||
		PropertyName == GET_MEMBER_NAME_CHECKED(ASpikes, ZOffset))
	{
		SnapToGrid();
	}
}
#endif

void ASpikes::SnapToGrid()
{
	if (!Grid) return;

	const FVector WorldPos = Grid->GridToWorldFloor(GridPosition, ZOffset);
	SetActorLocation(WorldPos);
}

void ASpikes::OnKillZoneBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	TryKillActor(OtherActor);
}

void ASpikes::TryKillActor(AActor* Actor)
{
	if (!IsValid(Actor)) return;

	// Vérifier que c'est un Pawn
	APawn* Pawn = Cast<APawn>(Actor);
	if (!Pawn)
	{
		UE_LOG(LogPuzzle, Verbose, TEXT("Spikes [%s]: Ignoring non-Pawn actor [%s]"),
			*GetName(), *Actor->GetName());
		return;
	}

	// Vérifier le tag si spécifié
	if (!KillableTag.IsNone() && !Actor->ActorHasTag(KillableTag))
	{
		UE_LOG(LogPuzzle, Verbose, TEXT("Spikes [%s]: Actor [%s] doesn't have tag [%s]"),
			*GetName(), *Actor->GetName(), *KillableTag.ToString());
		return;
	}

	UE_LOG(LogPuzzle, Log, TEXT("Spikes [%s]: KILLED [%s]"),
		*GetName(), *Actor->GetName());

	OnActorKilled.Broadcast(this, Actor);
	BP_OnActorKilled(Actor);
}
