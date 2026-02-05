// PuzzleGrid.cpp
// Esquant - Implémentation de la grille de puzzle.
// Mapping : Grid X → World X (horizontal), Grid Y → World Z (vertical, side-view).

#include "PuzzleGrid.h"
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

	// Validate grid data
	const int32 ExpectedSize = GridWidth * GridHeight;
	if (WalkableCells.Num() != ExpectedSize)
	{
		UE_LOG(LogPuzzle, Warning,
			TEXT("PuzzleGrid [%s]: WalkableCells size mismatch (expected %d, got %d). Reinitializing."),
			*GetName(), ExpectedSize, WalkableCells.Num());
		InitializeGrid();
	}

	if (bDrawDebugGrid)
	{
		DrawDebugGrid();
	}
}

void APuzzleGrid::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	const int32 ExpectedSize = GridWidth * GridHeight;
	if (WalkableCells.Num() != ExpectedSize)
	{
		InitializeGrid();
	}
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

bool APuzzleGrid::IsValidPosition(FIntPoint GridPos) const
{
	return GridPos.X >= 0 && GridPos.X < GridWidth
		&& GridPos.Y >= 0 && GridPos.Y < GridHeight;
}

bool APuzzleGrid::IsWalkable(FIntPoint GridPos) const
{
	if (!IsValidPosition(GridPos))
	{
		return false;
	}

	const int32 Index = ToIndex(GridPos);
	return WalkableCells.IsValidIndex(Index) && WalkableCells[Index];
}

FIntPoint APuzzleGrid::GetNeighbor(FIntPoint From, EPuzzleAction Direction) const
{
	const FIntPoint DirVec = DirectionToVector(Direction);

	// Non-movement actions return same position
	if (DirVec == FIntPoint::ZeroValue)
	{
		return From;
	}

	const FIntPoint Target = From + DirVec;
	return IsWalkable(Target) ? Target : From;
}

void APuzzleGrid::SetCellWalkable(FIntPoint GridPos, bool bWalkable)
{
	if (!IsValidPosition(GridPos))
	{
		UE_LOG(LogPuzzle, Warning, TEXT("PuzzleGrid: SetCellWalkable called with invalid position (%d, %d)"),
			GridPos.X, GridPos.Y);
		return;
	}

	const int32 Index = ToIndex(GridPos);
	if (WalkableCells.IsValidIndex(Index))
	{
		WalkableCells[Index] = bWalkable;
	}
}

void APuzzleGrid::InitializeGrid()
{
	const int32 TotalCells = GridWidth * GridHeight;
	WalkableCells.Init(true, TotalCells);

	UE_LOG(LogPuzzle, Log, TEXT("PuzzleGrid [%s]: Initialized %dx%d grid (%d cells, CellSize=%.0f)"),
		*GetName(), GridWidth, GridHeight, TotalCells, CellSize);
}

// ─── Static Helpers ──────────────────────────────

EPuzzleAction APuzzleGrid::GetOppositeDirection(EPuzzleAction Direction)
{
	switch (Direction)
	{
	case EPuzzleAction::MoveLeft:  return EPuzzleAction::MoveRight;
	case EPuzzleAction::MoveRight: return EPuzzleAction::MoveLeft;
	case EPuzzleAction::MoveUp:    return EPuzzleAction::MoveDown;
	case EPuzzleAction::MoveDown:  return EPuzzleAction::MoveUp;
	default: return EPuzzleAction::None;
	}
}

FIntPoint APuzzleGrid::DirectionToVector(EPuzzleAction Direction)
{
	const FIntPoint* Found = DirectionVectors.Find(Direction);
	return Found ? *Found : FIntPoint::ZeroValue;
}

// ─── Debug Drawing ───────────────────────────────

void APuzzleGrid::DrawDebugGrid() const
{
	const UWorld* World = GetWorld();
	if (!World) return;

	const float Duration = (DebugDrawDuration <= 0.0f) ? 999999.0f : DebugDrawDuration;
	const float HalfCell = CellSize * 0.45f;

	for (int32 Y = 0; Y < GridHeight; ++Y)
	{
		for (int32 X = 0; X < GridWidth; ++X)
		{
			const FIntPoint Pos(X, Y);
			const FVector Center = GridToWorld(Pos);
			const bool bWalkable = IsWalkable(Pos);

			// Green = walkable, Red = blocked
			const FColor CellColor = bWalkable ? FColor::Green : FColor::Red;

			// Draw cell outline (thin box, flat on Y since side-view)
			DrawDebugBox(
				World, Center,
				FVector(HalfCell, 2.0f, HalfCell),
				CellColor, false, Duration, 0, 1.5f
			);

			// Draw coordinates text
			const FString CellText = FString::Printf(TEXT("%d,%d"), X, Y);
			DrawDebugString(
				World,
				Center + FVector(0.0f, -5.0f, HalfCell + 10.0f),
				CellText, nullptr, FColor::White, Duration, false, 0.8f
			);
		}
	}

	// Draw grid origin marker
	const FVector OriginPos = GetActorLocation();
	DrawDebugSphere(World, OriginPos, 15.0f, 8, FColor::Yellow, false, Duration, 0, 3.0f);
	DrawDebugString(World, OriginPos + FVector(0, -5, 30), TEXT("GRID ORIGIN (0,0)"), nullptr, FColor::Yellow, Duration);
}
