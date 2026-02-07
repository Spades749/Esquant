// PuzzleGrid.cpp
// Esquant - Implémentation de la grille de puzzle.
// Mapping : Grid X → World X (horizontal), Grid Y → World Z (vertical, side-view).

#include "PuzzleGrid.h"
#include "Ladder.h"
#include "PuzzlePlatform.h"
#include "Bridge.h"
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

	UE_LOG(LogPuzzle, Log, TEXT("PuzzleGrid [%s]: Ready (CellSize=%.0f, Ladders=%d, Platforms=%d, Bridges=%d)"), 
		*GetName(), CellSize, Ladders.Num(), Platforms.Num(), Bridges.Num());
}

void APuzzleGrid::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
}

// ─── Grid Utilities ──────────────────────────────

FVector APuzzleGrid::GridToWorld(FIntPoint GridPos) const
{
	const FVector Origin = GetActorLocation();

	return FVector(
		Origin.X + (static_cast<float>(GridPos.X) * CellSize) + (CellSize * 0.5f),
		Origin.Y,
		Origin.Z + (static_cast<float>(GridPos.Y) * CellSize) + (CellSize * 0.5f)
	);
}

FVector APuzzleGrid::GridToWorldFloor(FIntPoint GridPos, float ZOffset) const
{
	const FVector Origin = GetActorLocation();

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
		FMath::RoundToInt32(Local.Z / CellSize)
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
	FIntPoint Current = FromPosition;
	
	while (true)
	{
		FIntPoint Next = Current + FIntPoint(0, 1);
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
	FIntPoint Current = FromPosition;
	
	while (true)
	{
		FIntPoint Next = Current + FIntPoint(0, -1);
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

// ─── Plateformes / Gravité ───────────────────────

bool APuzzleGrid::HasGroundAt(FIntPoint Position) const
{
	// Vérifier les plateformes statiques
	for (const APuzzlePlatform* Platform : Platforms)
	{
		if (IsValid(Platform) && Platform->GetGridPosition() == Position)
		{
			return true;
		}
	}

	// Vérifier les ponts actifs
	for (const ABridge* Bridge : Bridges)
	{
		if (IsValid(Bridge) && Bridge->IsActive() && Bridge->GetGridPosition() == Position)
		{
			return true;
		}
	}

	return false;
}

FIntPoint APuzzleGrid::FindLandingPosition(FIntPoint Position) const
{
	// Si la case actuelle a un sol, pas de chute
	if (HasGroundAt(Position))
	{
		return Position;
	}

	// Descendre case par case (max 50 pour éviter boucle infinie)
	FIntPoint Current = Position;
	for (int32 i = 0; i < 50; ++i)
	{
		Current.Y -= 1;

		if (Current.Y < 0)
		{
			// Tombé en dessous de la grille → chute infinie (mort)
			return FIntPoint(-1, -1);
		}

		if (HasGroundAt(Current))
		{
			return Current;
		}
	}

	return FIntPoint(-1, -1);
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

			FColor CellColor = FColor::Cyan;
			if (HasLadderAt(Pos))
			{
				CellColor = FColor::Yellow;
			}
			else if (HasGroundAt(Pos))
			{
				CellColor = FColor::Green;
			}

			DrawDebugBox(
				World, Center,
				FVector(HalfCell, 2.0f, HalfCell),
				CellColor, false, Duration, 0, 1.0f
			);

			const FString CellText = FString::Printf(TEXT("%d,%d"), X, Y);
			DrawDebugString(
				World,
				Center + FVector(0.0f, -5.0f, HalfCell + 10.0f),
				CellText, nullptr, FColor::White, Duration, false, 0.7f
			);
		}
	}

	const FVector OriginPos = GetActorLocation();
	DrawDebugSphere(World, OriginPos, 15.0f, 8, FColor::Yellow, false, Duration, 0, 3.0f);
	DrawDebugString(World, OriginPos + FVector(0, -5, 30), TEXT("GRID ORIGIN (0,0)"), nullptr, FColor::Yellow, Duration);
}