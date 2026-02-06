// PuzzleGrid.cpp
// Esquant - Implémentation de la grille de puzzle.
// Mapping : Grid X → World X (horizontal), Grid Y → World Z (vertical, side-view).

#include "PuzzleGrid.h"
#include "Ladder.h"
#include "DrawDebugHelpers.h"

// ─── Static data ─────────────────────────────────

const TMap<EPuzzleAction, FIntPoint> APuzzleGrid::DirectionVectors = {
	{ EPuzzleAction::MoveLeft,  FIntPoint(-1,  0) },
	{ EPuzzleAction::MoveRight, FIntPoint( 1,  0) },
	{ EPuzzleAction::MoveUp,    FIntPoint( 0,  1) },
	{ EPuzzleAction::MoveDown,  FIntPoint( 0, -1) }
};

// ─── Constructor ─────────────────────────────────

APuzzleGrid::APuzzleGrid()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;
}

// ─── Lifecycle ───────────────────────────────────

void APuzzleGrid::BeginPlay()
{
	Super::BeginPlay();

	if (bDrawDebugGrid)
	{
		DrawDebugGrid();
	}

	UE_LOG(LogPuzzle, Log, TEXT("PuzzleGrid [%s]: Ready (CellSize=%.0f, Ladders=%d)"), 
		*GetName(), CellSize, Ladders.Num());
}

void APuzzleGrid::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
}

// ─── Grid Utilities ──────────────────────────────

FVector APuzzleGrid::GridToWorld(FIntPoint GridPos) const
{
	const FVector Origin = GetActorLocation();

	// Grid X → World X, Grid Y → World Z (side-view)
	// Retourne le CENTRE de la cellule
	return FVector(
		Origin.X + (static_cast<float>(GridPos.X) * CellSize) + (CellSize * 0.5f),
		Origin.Y,
		Origin.Z + (static_cast<float>(GridPos.Y) * CellSize) + (CellSize * 0.5f)
	);
}

FVector APuzzleGrid::GridToWorldFloor(FIntPoint GridPos, float ZOffset) const
{
	const FVector Origin = GetActorLocation();

	// Grid X → World X, Grid Y → World Z (side-view)
	// Retourne le BAS de la cellule (Z = base de la cellule + offset)
	return FVector(
		Origin.X + (static_cast<float>(GridPos.X) * CellSize) + (CellSize * 0.5f),
		Origin.Y,
		Origin.Z + (static_cast<float>(GridPos.Y) * CellSize) + ZOffset
	);
}

FIntPoint APuzzleGrid::WorldToGrid(FVector WorldPos) const
{
	const FVector Origin = GetActorLocation();
	const FVector Local = WorldPos - Origin;

	return FIntPoint(
		FMath::FloorToInt32(Local.X / CellSize),
		FMath::FloorToInt32(Local.Z / CellSize)
	);
}

// ─── Static Helpers ──────────────────────────────

FIntPoint APuzzleGrid::DirectionToVector(EPuzzleAction Direction)
{
	const FIntPoint* Found = DirectionVectors.Find(Direction);
	return Found ? *Found : FIntPoint::ZeroValue;
}

// ─── Ladders ─────────────────────────────────────

bool APuzzleGrid::HasLadderAt(FIntPoint Position) const
{
	for (const ALadder* Ladder : Ladders)
	{
		if (IsValid(Ladder) && Ladder->IsAtPosition(Position))
		{
			return true;
		}
	}
	return false;
}

FIntPoint APuzzleGrid::GetLadderTopDestination(FIntPoint FromPosition) const
{
	// Monter jusqu'à la dernière échelle de la colonne
	FIntPoint Current = FromPosition;
	
	while (true)
	{
		FIntPoint Next = Current + FIntPoint(0, 1); // Une case au-dessus
		if (HasLadderAt(Next))
		{
			Current = Next;
		}
		else
		{
			break;
		}
	}
	
	return Current;
}

FIntPoint APuzzleGrid::GetLadderBottomDestination(FIntPoint FromPosition) const
{
	// Descendre jusqu'à la première échelle de la colonne
	FIntPoint Current = FromPosition;
	
	while (true)
	{
		FIntPoint Next = Current + FIntPoint(0, -1); // Une case en-dessous
		if (HasLadderAt(Next))
		{
			Current = Next;
		}
		else
		{
			break;
		}
	}
	
	return Current;
}

// ─── Debug Drawing ───────────────────────────────

void APuzzleGrid::DrawDebugGrid() const
{
	const UWorld* World = GetWorld();
	if (!World) return;

	const float Duration = 999999.0f;
	const float HalfCell = CellSize * 0.45f;

	for (int32 Y = 0; Y < DebugGridHeight; ++Y)
	{
		for (int32 X = 0; X < DebugGridWidth; ++X)
		{
			const FIntPoint Pos(X, Y);
			const FVector Center = GridToWorld(Pos);

			// Couleur selon si échelle ou non
			const FColor CellColor = HasLadderAt(Pos) ? FColor::Yellow : FColor::Cyan;

			// Draw cell outline
			DrawDebugBox(
				World, Center,
				FVector(HalfCell, 2.0f, HalfCell),
				CellColor, false, Duration, 0, 1.0f
			);

			// Draw coordinates text
			const FString CellText = FString::Printf(TEXT("%d,%d"), X, Y);
			DrawDebugString(
				World,
				Center + FVector(0.0f, -5.0f, HalfCell + 10.0f),
				CellText, nullptr, FColor::White, Duration, false, 0.7f
			);
		}
	}

	// Draw grid origin marker
	const FVector OriginPos = GetActorLocation();
	DrawDebugSphere(World, OriginPos, 15.0f, 8, FColor::Yellow, false, Duration, 0, 3.0f);
	DrawDebugString(World, OriginPos + FVector(0, -5, 30), TEXT("GRID ORIGIN (0,0)"), nullptr, FColor::Yellow, Duration);
}
