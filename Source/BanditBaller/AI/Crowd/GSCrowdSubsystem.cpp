// BanditBaller

#include "GSCrowdSubsystem.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "BanditBaller.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "DynamicRHI.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameplayEffect.h"
#include "GSCrowdSettings.h"
#include "GSEnemyData.h"
#include "GSGameMode.h"
#include "GSGameplayTags.h"
#include "GSMapBoundary.h"
#include "GSPlayerController.h"
#include "GSRunRandom.h"
#include "GSRunStats.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInterface.h"
#include "Misc/App.h"
#include "RenderTimer.h"

namespace GSCrowdLocal
{
	TAutoConsoleVariable<int32> CVarCrowdShadows(
		TEXT("gs.Crowd.Shadows"), -1,
		TEXT("Crowd test (Prompt 61f): 1 = light cops cast shadows, 0 = they don't, -1 = DA_CrowdSettings bCastShadows."),
		ECVF_Cheat);

	TAutoConsoleVariable<int32> CVarCrowdDraw(
		TEXT("gs.Crowd.Draw"), 1,
		TEXT("Crowd test (Prompt 61f): 0 hides the light cops' instances (they keep moving), to measure what drawing them costs."),
		ECVF_Cheat);

	/** Seed salt for the crowd's own spawn stream (derived from the run seed; the run stream itself isn't touched). */
	constexpr int32 CrowdStreamSalt = 61061;

	/** The 8 neighbour steps and their costs (10 straight, 14 diagonal). */
	constexpr int32 CrowdNeighbourDX[8] = { 1, -1, 0, 0, 1, 1, -1, -1 };
	constexpr int32 CrowdNeighbourDY[8] = { 0, 0, 1, -1, 1, -1, 1, -1 };
	constexpr int32 CrowdNeighbourCost[8] = { 10, 10, 10, 10, 14, 14, 14, 14 };

	/** Cops closer than this to the player steer straight at it instead of following the grid (smooth last metres). */
	constexpr float CrowdDirectSteerDistance = 300.f;

	double ToMs(uint64 Cycles) { return FPlatformTime::ToMilliseconds64(Cycles); }

	double Percentile95(TArray<double>& Values)
	{
		if (Values.Num() == 0)
		{
			return 0.0;
		}
		Values.Sort();
		return Values[FMath::Clamp(FMath::FloorToInt(Values.Num() * 0.95), 0, Values.Num() - 1)];
	}

	double Average(const TArray<double>& Values)
	{
		double Sum = 0.0;
		for (double V : Values)
		{
			Sum += V;
		}
		return Values.Num() > 0 ? Sum / Values.Num() : 0.0;
	}

	/**
	 * Distance along the ray (Origin + Dir * t, Dir a unit vector) where it enters the capsule A-B of radius R; 0 if it
	 * starts inside; -1 if it misses (Inigo Quilez's ray-capsule intersection).
	 */
	float CrowdRayCapsule(const FVector& Origin, const FVector& Dir, const FVector& A, const FVector& B, float R)
	{
		const FVector BA = B - A;
		const FVector OA = Origin - A;
		const float BABA = BA | BA;
		// Starting inside: the closest point of the axis is within R.
		const float Along = BABA > 0.f ? FMath::Clamp((OA | BA) / BABA, 0.f, 1.f) : 0.f;
		if (FVector::DistSquared(Origin, A + BA * Along) <= R * R)
		{
			return 0.f;
		}
		const float BARD = BA | Dir;
		const float BAOA = BA | OA;
		const float RDOA = Dir | OA;
		const float OAOA = OA | OA;
		const float QA = BABA - BARD * BARD;
		float QB = BABA * RDOA - BAOA * BARD;
		float QC = BABA * OAOA - BAOA * BAOA - R * R * BABA;
		float H = QB * QB - QA * QC;
		if (H >= 0.f && QA > KINDA_SMALL_NUMBER)
		{
			const float T = (-QB - FMath::Sqrt(H)) / QA;
			const float Y = BAOA + T * BARD;
			if (Y > 0.f && Y < BABA)
			{
				return T >= 0.f ? T : -1.f; // the body
			}
		}
		// The end caps (or a ray parallel to the axis).
		auto Sphere = [&Origin, &Dir, R](const FVector& C)
		{
			const FVector OC = Origin - C;
			const float SB = Dir | OC;
			const float SC = (OC | OC) - R * R;
			const float SH = SB * SB - SC;
			if (SH < 0.f)
			{
				return -1.f;
			}
			const float T = -SB - FMath::Sqrt(SH);
			return T >= 0.f ? T : -1.f;
		};
		const float TA = Sphere(A);
		const float TB = Sphere(B);
		if (TA < 0.f)
		{
			return TB;
		}
		return TB < 0.f ? TA : FMath::Min(TA, TB);
	}

	/** The player's controller behind a hit's source ASC (its owner is the PlayerState). */
	AGSPlayerController* CrowdHitController(const UAbilitySystemComponent* ASC)
	{
		const APlayerState* PS = ASC ? Cast<APlayerState>(ASC->GetOwnerActor()) : nullptr;
		return PS ? Cast<AGSPlayerController>(PS->GetPlayerController()) : nullptr;
	}

	/** Who gets the kill: the player's pawn, else the PlayerState that owns the ASC. */
	AActor* CrowdHitKiller(const UAbilitySystemComponent* ASC)
	{
		if (!ASC)
		{
			return nullptr;
		}
		AActor* Avatar = ASC->GetAvatarActor();
		return Avatar ? Avatar : ASC->GetOwnerActor();
	}
}

using namespace GSCrowdLocal;

FString FGSCrowdStatsWindow::ToString() const
{
	return FString::Printf(
		TEXT("%d frames in %.1f s | fps %.1f | frame avg %.2f p95 %.2f max %.2f ms | game avg %.2f p95 %.2f | render avg %.2f p95 %.2f | gpu avg %.2f p95 %.2f | ")
		TEXT("cops %.0f, in view ~%.0f | crowd game-thread %.3f ms: flow %.3f (max %.2f, %.1f rebuilds/s), separation %.3f, move %.3f, instances %.3f | memory %.2f MB"),
		Frames, Seconds, FrameAvg > 0.0 ? 1000.0 / FrameAvg : 0.0, FrameAvg, FrameP95, FrameMax, GameAvg, GameP95, RenderAvg, RenderP95, GPUAvg, GPUP95,
		AliveAvg, InViewAvg, TotalAvg, FlowAvg, FlowMax, FlowRebuildsPerSecond, SeparationAvg, MoveAvg, InstancesAvg, MemoryBytes / (1024.0 * 1024.0));
}

UGSCrowdSubsystem* UGSCrowdSubsystem::Get(const UObject* WorldContextObject)
{
	UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<UGSCrowdSubsystem>() : nullptr;
}

bool UGSCrowdSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UGSCrowdSubsystem::Deinitialize()
{
	ClearCrowd();
	Super::Deinitialize();
}

TStatId UGSCrowdSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UGSCrowdSubsystem, STATGROUP_Tickables);
}

bool UGSCrowdSubsystem::IsTickable() const
{
	return Positions.Num() > 0 || Dying.Num() > 0 || bSampling || CirclePlayer.IsValid();
}

// ---------------------------------------------------------------------------
// Setup
// ---------------------------------------------------------------------------

bool UGSCrowdSubsystem::Prepare(APlayerController* Player)
{
	UWorld* World = GetWorld();
	const AGSGameMode* GameMode = World ? World->GetAuthGameMode<AGSGameMode>() : nullptr;
	if (!GameMode || !GameMode->GetCrowdSettings())
	{
		UE_LOG(LogBanditBaller, Warning, TEXT("[crowd] No AGSGameMode with CrowdSettings (DA_CrowdSettings on BP_GSGameMode); the crowd test runs in the run map only."));
		return false;
	}
	if (!Player || !Player->GetPawn())
	{
		UE_LOG(LogBanditBaller, Warning, TEXT("[crowd] No player pawn to chase."));
		return false;
	}
	if (Settings != GameMode->GetCrowdSettings())
	{
		Settings = GameMode->GetCrowdSettings();
		GridW = GridH = 0; // settings changed (or first use): rebuild the grid
	}
	TargetPlayer = Player;
	// The hit capsule is the drawn body: the mesh's height (its origin is at the feet) x DrawScale.
	if (Settings->Mesh)
	{
		const FBoxSphereBounds Bounds = Settings->Mesh->GetBounds();
		const float Height = (Bounds.Origin.Z + Bounds.BoxExtent.Z) * Settings->DrawScale;
		HitHalfHeight = FMath::Max(Height * 0.5f, Settings->HitRadius);
	}
	if (!IsGridBuilt() && !BuildGrid())
	{
		return false;
	}
	int32 PX, PY;
	if (!CellOf(Player->GetPawn()->GetActorLocation(), PX, PY))
	{
		UE_LOG(LogBanditBaller, Warning, TEXT("[crowd] The player is outside the crowd grid."));
		return false;
	}
	RebuildFlowField(CellIndex(PX, PY));
	LastFlowBuildTime = World->GetTimeSeconds();
	EnsureDrawActor();
	return true;
}

bool UGSCrowdSubsystem::BuildGrid()
{
	UWorld* World = GetWorld();
	const AGSMapBoundary* Boundary = AGSMapBoundary::Find(World);
	if (!Boundary || !Settings)
	{
		UE_LOG(LogBanditBaller, Warning, TEXT("[crowd] The crowd grid needs an AGSMapBoundary in the map."));
		return false;
	}
	const double StartTime = FPlatformTime::Seconds();
	Cell = Settings->CellSize;
	const FBox Bounds = Boundary->GetPlayBounds();
	GridOrigin = FVector2D(Bounds.Min.X, Bounds.Min.Y);
	GridW = FMath::CeilToInt32((Bounds.Max.X - Bounds.Min.X) / Cell);
	GridH = FMath::CeilToInt32((Bounds.Max.Y - Bounds.Min.Y) / Cell);
	const int32 NumCells = GridW * GridH;
	Walkable.SetNumZeroed(NumCells);
	GroundZ.SetNumZeroed(NumCells);
	FlowCost.Init(MAX_int32, NumCells);
	HashStart.SetNumZeroed(NumCells + 1);

	const float GroundBase = Boundary->GetGroundZ();
	const float Inflate = Cell * 0.5f + Settings->AgentRadius;
	const float BandMin = Settings->ObstacleCheckMinHeight;
	const float BandMax = FMath::Max(Settings->ObstacleCheckMaxHeight, BandMin + 10.f);
	const FCollisionShape Box = FCollisionShape::MakeBox(FVector(Inflate, Inflate, (BandMax - BandMin) * 0.5f));
	FCollisionObjectQueryParams Solid;
	Solid.AddObjectTypesToQuery(ECC_WorldStatic);
	Solid.AddObjectTypesToQuery(ECC_WorldDynamic);
	const FCollisionObjectQueryParams Floor(ECC_WorldStatic);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(GSCrowdGrid), false);
	if (const APawn* Pawn = TargetPlayer.IsValid() ? TargetPlayer->GetPawn() : nullptr)
	{
		Params.AddIgnoredActor(Pawn);
	}

	int32 NumWalkable = 0;
	for (int32 Y = 0; Y < GridH; ++Y)
	{
		for (int32 X = 0; X < GridW; ++X)
		{
			const int32 Index = CellIndex(X, Y);
			const float CX = GridOrigin.X + (X + 0.5f) * Cell;
			const float CY = GridOrigin.Y + (Y + 0.5f) * Cell;
			// The outer cells touch the boundary walls (their own object type, not in the query): blocked.
			if (CX - Inflate < Bounds.Min.X || CY - Inflate < Bounds.Min.Y || CX + Inflate > Bounds.Max.X || CY + Inflate > Bounds.Max.Y)
			{
				continue;
			}
			FHitResult Hit;
			if (!World->LineTraceSingleByObjectType(Hit, FVector(CX, CY, GroundBase + 250.f), FVector(CX, CY, GroundBase - 500.f), Floor, Params))
			{
				continue;
			}
			GroundZ[Index] = Hit.ImpactPoint.Z;
			const FVector BoxCenter(CX, CY, Hit.ImpactPoint.Z + (BandMin + BandMax) * 0.5f);
			if (World->OverlapAnyTestByObjectType(BoxCenter, FQuat::Identity, Solid, Box, Params))
			{
				continue;
			}
			Walkable[Index] = 1;
			++NumWalkable;
		}
	}
	UE_LOG(LogBanditBaller, Log, TEXT("[crowd] Grid %d x %d (%.0f cm cells, %d cells), %d walkable (%.0f%%), built in %.0f ms"),
		GridW, GridH, Cell, NumCells, NumWalkable, 100.0 * NumWalkable / FMath::Max(NumCells, 1), (FPlatformTime::Seconds() - StartTime) * 1000.0);
	return true;
}

void UGSCrowdSubsystem::EnsureDrawActor()
{
	if (Instances)
	{
		return;
	}
	UWorld* World = GetWorld();
	FActorSpawnParameters SpawnParams;
	SpawnParams.ObjectFlags |= RF_Transient;
	SpawnParams.Name = TEXT("GSCrowdInstances");
	SpawnParams.NameMode = FActorSpawnParameters::ESpawnActorNameMode::Requested;
	DrawActor = World->SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity, SpawnParams);
	if (!DrawActor)
	{
		return;
	}
	Instances = NewObject<UInstancedStaticMeshComponent>(DrawActor, TEXT("CrowdInstances"), RF_Transient);
	Instances->SetMobility(EComponentMobility::Movable);
	Instances->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Instances->SetCollisionResponseToAllChannels(ECR_Ignore);
	Instances->SetGenerateOverlapEvents(false);
	Instances->SetCanEverAffectNavigation(false);
	Instances->bAffectDistanceFieldLighting = false;
	Instances->bVisibleInRayTracing = false;
	Instances->bReceivesDecals = false;
	Instances->NumCustomDataFloats = 4; // AnimToTexture auto-play: TimeOffset, PlayRate, StartFrame, EndFrame
	Instances->SetRemoveSwap(); // a dead cop is swap-removed, as the crowd's arrays are (CompactDead)
	Instances->SetStaticMesh(Settings->Mesh);
	for (int32 Slot = 0; Slot < Settings->Materials.Num(); ++Slot)
	{
		if (Settings->Materials[Slot])
		{
			Instances->SetMaterial(Slot, Settings->Materials[Slot]);
		}
	}
	DrawActor->SetRootComponent(Instances);
	Instances->RegisterComponent();
	AppliedShadows = AppliedDraw = -1;
	ApplyLookSettings();
}

void UGSCrowdSubsystem::ApplyLookSettings()
{
	if (!Instances || !Settings)
	{
		return;
	}
	const int32 ShadowSetting = CVarCrowdShadows.GetValueOnGameThread();
	const int32 Shadows = ShadowSetting < 0 ? (Settings->bCastShadows ? 1 : 0) : (ShadowSetting > 0 ? 1 : 0);
	if (Shadows != AppliedShadows)
	{
		Instances->SetCastShadow(Shadows != 0);
		AppliedShadows = Shadows;
	}
	const int32 Draw = CVarCrowdDraw.GetValueOnGameThread() != 0 ? 1 : 0;
	if (Draw != AppliedDraw)
	{
		Instances->SetVisibility(Draw != 0);
		AppliedDraw = Draw;
	}
}

void UGSCrowdSubsystem::ResetCrowdArrays(int32 Reserve)
{
	// Ids are never reused (a projectile may still hold an old one), so every old id stops resolving.
	for (int32 Id : Ids)
	{
		if (IdToIndex.IsValidIndex(Id))
		{
			IdToIndex[Id] = INDEX_NONE;
		}
	}
	Positions.Reset(Reserve);
	Velocities.Reset(Reserve);
	Speeds.Reset(Reserve);
	Yaws.Reset(Reserve);
	AnimOffsets.Reset(Reserve);
	Healths.Reset(Reserve);
	Dead.Reset(Reserve);
	Ids.Reset(Reserve);
	NumDeadPending = 0;
	bHashValid = false;
}

void UGSCrowdSubsystem::AddCop(const FVector& Location, FRandomStream& Stream)
{
	float Speed = Settings->FallbackSpeed;
	if (const UGSEnemyData* From = Settings->SpeedFrom)
	{
		Speed = From->MoveSpeed * (1.f + Stream.FRandRange(-From->MoveSpeedVariance, From->MoveSpeedVariance));
	}
	Positions.Add(Location);
	Velocities.Add(FVector2D::ZeroVector);
	Speeds.Add(Speed);
	// Face the player to start with.
	const FVector ToPlayer = TargetPlayer.IsValid() && TargetPlayer->GetPawn() ? TargetPlayer->GetPawn()->GetActorLocation() - Location : FVector::ForwardVector;
	Yaws.Add(FMath::RadiansToDegrees(FMath::Atan2(ToPlayer.Y, ToPlayer.X)));
	AnimOffsets.Add(Stream.FRandRange(0.f, 2.f));
	Healths.Add(Settings->Health);
	Dead.Add(0);
	Ids.Add(IdToIndex.Num());
	IdToIndex.Add(Positions.Num() - 1);
	bHashValid = false;
}

int32 UGSCrowdSubsystem::SpawnCrowd(APlayerController* Player, int32 Count)
{
	if (Count <= 0)
	{
		ClearCrowd();
		UE_LOG(LogBanditBaller, Log, TEXT("[crowd] gs.Crowd.Test 0: every light cop removed."));
		return 0;
	}
	if (!Prepare(Player))
	{
		return 0;
	}
	Count = FMath::Min(Count, Settings->MaxCops);
	FRandomStream Stream = UGSRunRandom::MakeRoundStream(this, CrowdStreamSalt + Count);
	const FVector Center = Player->GetPawn()->GetActorLocation();

	TArray<uint8> Used;
	Used.SetNumZeroed(Walkable.Num());
	ResetCrowdArrays(Count);
	const int32 MaxAttempts = Count * 30;
	int32 Attempts = 0;
	while (Positions.Num() < Count && Attempts++ < MaxAttempts)
	{
		const float Angle = Stream.FRandRange(0.f, 2.f * PI);
		// Uniform over the ring's area.
		const float R = FMath::Sqrt(Stream.FRandRange(FMath::Square(Settings->SpawnRingMin), FMath::Square(Settings->SpawnRingMax)));
		const FVector Candidate = Center + FVector(FMath::Cos(Angle) * R, FMath::Sin(Angle) * R, 0.f);
		int32 X, Y;
		if (!CellOf(Candidate, X, Y) || !IsCellFree(X, Y))
		{
			continue;
		}
		const int32 Index = CellIndex(X, Y);
		if (Used[Index] || FlowCost[Index] == MAX_int32)
		{
			continue; // one cop per cell to start, and only where the flow field reaches the player
		}
		Used[Index] = 1;
		const float Jitter = Cell * 0.2f;
		const FVector Location(GridOrigin.X + (X + 0.5f) * Cell + Stream.FRandRange(-Jitter, Jitter),
			GridOrigin.Y + (Y + 0.5f) * Cell + Stream.FRandRange(-Jitter, Jitter), GroundZ[Index]);
		AddCop(Location, Stream);
	}
	RebuildInstances();
	UE_LOG(LogBanditBaller, Log, TEXT("[crowd] gs.Crowd.Test %d: %d light cops placed %.0f-%.0f m around the player (%d attempts)."),
		Count, Positions.Num(), Settings->SpawnRingMin / 100.f, Settings->SpawnRingMax / 100.f, Attempts);
	return Positions.Num();
}

int32 UGSCrowdSubsystem::SpawnCrowdAt(APlayerController* Player, const TArray<FVector>& Locations)
{
	if (!Prepare(Player))
	{
		return 0;
	}
	FRandomStream Stream = UGSRunRandom::MakeRoundStream(this, CrowdStreamSalt);
	ResetCrowdArrays(Locations.Num());
	for (const FVector& Location : Locations)
	{
		int32 X, Y;
		if (CellOf(Location, X, Y) && IsCellFree(X, Y))
		{
			AddCop(FVector(Location.X, Location.Y, GroundZ[CellIndex(X, Y)]), Stream);
		}
	}
	RebuildInstances();
	return Positions.Num();
}

void UGSCrowdSubsystem::ClearCrowd()
{
	ResetCrowdArrays(0);
	InstanceTransforms.Reset();
	if (Instances)
	{
		Instances->ClearInstances();
	}
	Dying.Reset();
	if (DyingInstances)
	{
		DyingInstances->ClearInstances();
	}
	AreaStack.Reset();
	CirclePlayer.Reset();
}

void UGSCrowdSubsystem::RebuildInstances()
{
	if (!Instances)
	{
		return;
	}
	Instances->ClearInstances();
	const int32 Num = Positions.Num();
	InstanceTransforms.SetNum(Num);
	for (int32 i = 0; i < Num; ++i)
	{
		InstanceTransforms[i] = FTransform(FQuat(FVector::UpVector, FMath::DegreesToRadians(Yaws[i] + Settings->MeshYawOffset)), Positions[i], FVector(Settings->DrawScale));
	}
	if (Num == 0)
	{
		return;
	}
	Instances->SetNumCustomDataFloats(4);
	Instances->AddInstances(InstanceTransforms, /*bShouldReturnIndices*/ false, /*bWorldSpace*/ false, /*bUpdateNavigation*/ false);
	TArray<float> Custom;
	Custom.SetNumUninitialized(Num * 4);
	const float AuthoredSpeed = FMath::Max(Settings->AnimAuthoredSpeed, 1.f);
	for (int32 i = 0; i < Num; ++i)
	{
		Custom[i * 4 + 0] = AnimOffsets[i];
		Custom[i * 4 + 1] = Speeds[i] / AuthoredSpeed;
		Custom[i * 4 + 2] = static_cast<float>(Settings->AnimStartFrame);
		Custom[i * 4 + 3] = static_cast<float>(Settings->AnimEndFrame);
	}
	Instances->SetCustomData(0, Num - 1, Custom, /*bMarkRenderStateDirty*/ true);
}

// ---------------------------------------------------------------------------
// Flow field
// ---------------------------------------------------------------------------

void UGSCrowdSubsystem::RebuildFlowField(int32 TargetCell)
{
	const int32 NumCells = Walkable.Num();
	if (TargetCell < 0 || TargetCell >= NumCells)
	{
		return;
	}
	int32* Cost = FlowCost.GetData();
	for (int32 i = 0; i < NumCells; ++i)
	{
		Cost[i] = MAX_int32;
	}
	for (TArray<int32>& Bucket : BucketQueue)
	{
		Bucket.Reset();
	}

	// Dial's algorithm: integer edge costs of at most 14, so 16 rotating buckets hold every pending cost.
	Cost[TargetCell] = 0;
	BucketQueue[0].Add(TargetCell);
	int32 Pending = 1;
	const uint8* Free = Walkable.GetData();
	for (int32 Current = 0; Pending > 0; ++Current)
	{
		TArray<int32>& Bucket = BucketQueue[Current & 15];
		for (int32 b = 0; b < Bucket.Num(); ++b)
		{
			const int32 C = Bucket[b];
			--Pending;
			if (Cost[C] != Current)
			{
				continue; // stale entry
			}
			const int32 X = C % GridW;
			const int32 Y = C / GridW;
			for (int32 n = 0; n < 8; ++n)
			{
				const int32 NX = X + CrowdNeighbourDX[n];
				const int32 NY = Y + CrowdNeighbourDY[n];
				if (NX < 0 || NY < 0 || NX >= GridW || NY >= GridH)
				{
					continue;
				}
				const int32 N = NY * GridW + NX;
				if (!Free[N])
				{
					continue;
				}
				// No corner cutting: a diagonal step needs both straight neighbours free.
				if (n >= 4 && (!Free[Y * GridW + NX] || !Free[NY * GridW + X]))
				{
					continue;
				}
				const int32 NewCost = Current + CrowdNeighbourCost[n];
				if (NewCost < Cost[N])
				{
					Cost[N] = NewCost;
					BucketQueue[NewCost & 15].Add(N);
					++Pending;
				}
			}
		}
		Bucket.Reset();
	}
	FlowTargetCell = TargetCell;
	++FlowRebuilds;
}

FVector2D UGSCrowdSubsystem::FlowDirection(int32 X, int32 Y) const
{
	const int32 Here = FlowCost[CellIndex(X, Y)];
	if (Here == 0 || Here == MAX_int32)
	{
		return FVector2D::ZeroVector;
	}
	int32 Best = Here;
	int32 BestN = -1;
	for (int32 n = 0; n < 8; ++n)
	{
		const int32 NX = X + CrowdNeighbourDX[n];
		const int32 NY = Y + CrowdNeighbourDY[n];
		if (NX < 0 || NY < 0 || NX >= GridW || NY >= GridH)
		{
			continue;
		}
		if (n >= 4 && (FlowCost[CellIndex(NX, Y)] == MAX_int32 || FlowCost[CellIndex(X, NY)] == MAX_int32))
		{
			continue;
		}
		const int32 C = FlowCost[CellIndex(NX, NY)];
		if (C < Best)
		{
			Best = C;
			BestN = n;
		}
	}
	if (BestN < 0)
	{
		return FVector2D::ZeroVector;
	}
	return FVector2D(CrowdNeighbourDX[BestN], CrowdNeighbourDY[BestN]).GetSafeNormal();
}

// ---------------------------------------------------------------------------
// Simulation
// ---------------------------------------------------------------------------

void UGSCrowdSubsystem::BuildSpatialHash()
{
	const int32 Num = Positions.Num();
	const int32 NumCells = Walkable.Num();
	CopCell.SetNumUninitialized(Num);
	HashCopOfSlot.SetNumUninitialized(Num);
	int32* Start = HashStart.GetData();
	FMemory::Memzero(Start, sizeof(int32) * (NumCells + 1));
	for (int32 i = 0; i < Num; ++i)
	{
		int32 X, Y;
		CellOf(Positions[i], X, Y);
		X = FMath::Clamp(X, 0, GridW - 1);
		Y = FMath::Clamp(Y, 0, GridH - 1);
		const int32 C = CellIndex(X, Y);
		CopCell[i] = C;
		++Start[C + 1];
	}
	for (int32 c = 0; c < NumCells; ++c)
	{
		Start[c + 1] += Start[c];
	}
	// Fill slots (Start[c] is used as a running cursor, then restored).
	for (int32 i = 0; i < Num; ++i)
	{
		HashCopOfSlot[Start[CopCell[i]]++] = i;
	}
	// Restore the starts: after filling, Start[c] is the old Start[c + 1]; shift back.
	for (int32 c = NumCells; c > 0; --c)
	{
		Start[c] = Start[c - 1];
	}
	Start[0] = 0;
}

void UGSCrowdSubsystem::StepSimulation(float Dt, const FVector& PlayerLocation)
{
	const int32 Num = Positions.Num();
	if (Num == 0 || Dt <= 0.f)
	{
		return;
	}
	const FVector2D Player2(PlayerLocation.X, PlayerLocation.Y);
	const float Sep = Settings->SeparationDistance;
	const float SepSq = Sep * Sep;
	const float AvoidSq = FMath::Square(Sep * 1.1f);
	const float KeepAway = Settings->PlayerKeepAway;
	const float StopDist = Settings->StopDistance;
	const float TouchSq = FMath::Square(Settings->TouchRange);
	const float MaxDeltaV = Settings->Acceleration * Dt;
	const float MaxTurn = Settings->TurnRate * Dt;

	// 1) Desired velocity from the flow field (movement).
	uint64 T0 = FPlatformTime::Cycles64();
	Corrections.SetNumUninitialized(Num);
	TArray<FVector2D>& Desired = Corrections; // desired velocity; the separation pass replaces it with this step's velocity
	TArray<FVector2D>& Push = PushScratch;   // separation push
	Push.SetNumUninitialized(Num);
	for (int32 i = 0; i < Num; ++i)
	{
		const FVector2D P(Positions[i].X, Positions[i].Y);
		const FVector2D ToPlayer = Player2 - P;
		const float Dist = ToPlayer.Size();
		FVector2D Dir = FVector2D::ZeroVector;
		if (Dead[i] || Dist < StopDist)
		{
			Dir = FVector2D::ZeroVector;
		}
		else if (Dist < CrowdDirectSteerDistance)
		{
			Dir = ToPlayer / Dist;
		}
		else
		{
			int32 X, Y;
			if (CellOf(Positions[i], X, Y))
			{
				Dir = FlowDirection(X, Y);
			}
		}
		Desired[i] = Dir * Speeds[i];
	}
	uint64 T1 = FPlatformTime::Cycles64();

	// 2) Separation: spatial hash, no velocity into a close cop ahead, overlaps pushed apart (half each).
	BuildSpatialHash();
	const int32* Start = HashStart.GetData();
	const int32* Slots = HashCopOfSlot.GetData();
	for (int32 i = 0; i < Num; ++i)
	{
		const FVector2D P(Positions[i].X, Positions[i].Y);
		const int32 C = CopCell[i];
		const int32 CX = C % GridW;
		const int32 CY = C / GridW;
		// The velocity this step: turn the current one toward the desired one (acceleration), then constrain *that*, so a
		// cop never keeps moving into a neighbour just because its velocity lags behind the desired one.
		if (Dead[i])
		{
			Desired[i] = FVector2D::ZeroVector; // a dead cop stops where it fell (it is removed next tick)
			Push[i] = FVector2D::ZeroVector;
			continue;
		}
		FVector2D V = Velocities[i];
		{
			const FVector2D DeltaV = Desired[i] - V;
			const float DeltaSize = DeltaV.Size();
			V = DeltaSize <= MaxDeltaV ? Desired[i] : V + DeltaV * (MaxDeltaV / DeltaSize);
		}
		FVector2D Correction = FVector2D::ZeroVector;
		for (int32 dy = -1; dy <= 1; ++dy)
		{
			const int32 NY = CY + dy;
			if (NY < 0 || NY >= GridH)
			{
				continue;
			}
			for (int32 dx = -1; dx <= 1; ++dx)
			{
				const int32 NX = CX + dx;
				if (NX < 0 || NX >= GridW)
				{
					continue;
				}
				const int32 NC = NY * GridW + NX;
				for (int32 s = Start[NC]; s < Start[NC + 1]; ++s)
				{
					const int32 j = Slots[s];
					if (j == i || Dead[j])
					{
						continue;
					}
					const FVector2D D(P.X - Positions[j].X, P.Y - Positions[j].Y);
					const float DistSq = D.SizeSquared();
					if (DistSq >= AvoidSq)
					{
						continue;
					}
					const float Dist = FMath::Sqrt(DistSq);
					const FVector2D Away = Dist > KINDA_SMALL_NUMBER ? D / Dist : FVector2D(((i * 7919) & 1) ? 1.f : -1.f, ((i * 104729) & 2) ? 1.f : -1.f).GetSafeNormal();
					// Don't walk into a cop that is this close: drop the velocity component toward it (slide past instead).
					const float Into = -FVector2D::DotProduct(V, Away);
					if (Into > 0.f)
					{
						V += Away * Into;
					}
					if (DistSq < SepSq)
					{
						Correction += Away * ((Sep - Dist) * 0.5f);
					}
				}
			}
		}
		// The player is an obstacle too (they walk through the crowd; the crowd keeps off them).
		const FVector2D FromPlayer = P - Player2;
		const float PlayerDist = FromPlayer.Size();
		if (PlayerDist < KeepAway)
		{
			const FVector2D Away = PlayerDist > KINDA_SMALL_NUMBER ? FromPlayer / PlayerDist : FVector2D(1.f, 0.f);
			Correction += Away * (KeepAway - PlayerDist);
			const float Into = -FVector2D::DotProduct(V, Away);
			if (Into > 0.f)
			{
				V += Away * Into;
			}
		}
		const float MaxCorrection = Sep * 0.5f;
		if (Correction.SizeSquared() > MaxCorrection * MaxCorrection)
		{
			Correction = Correction.GetSafeNormal() * MaxCorrection;
		}
		Desired[i] = V;
		Push[i] = Correction;
	}
	uint64 T2 = FPlatformTime::Cycles64();

	// 3) Move: step with the constrained velocity, never into a blocked cell, ground height, facing.
	bool bTouching = false;
	for (int32 i = 0; i < Num; ++i)
	{
		FVector2D& Vel = Velocities[i];
		Vel = Desired[i];

		const FVector& Old = Positions[i];
		const FVector2D Step = Vel * Dt + Push[i];
		int32 OX, OY;
		CellOf(Old, OX, OY);
		FVector2D NewP(Old.X + Step.X, Old.Y + Step.Y);
		int32 NX, NY;
		const bool bInGrid = CellOf(FVector(NewP.X, NewP.Y, 0.f), NX, NY);
		if (!bInGrid || !IsCellFree(NX, NY))
		{
			// Slide: keep whichever axis stays on free ground.
			int32 AX, AY, BX, BY;
			const bool bXOk = CellOf(FVector(NewP.X, Old.Y, 0.f), AX, AY) && IsCellFree(AX, AY);
			const bool bYOk = CellOf(FVector(Old.X, NewP.Y, 0.f), BX, BY) && IsCellFree(BX, BY);
			if (bXOk)
			{
				NewP.Y = Old.Y; NX = AX; NY = AY;
				Vel.Y = 0.f;
			}
			else if (bYOk)
			{
				NewP.X = Old.X; NX = BX; NY = BY;
				Vel.X = 0.f;
			}
			else
			{
				NewP = FVector2D(Old.X, Old.Y); NX = OX; NY = OY;
				Vel = FVector2D::ZeroVector;
			}
		}
		const float Z = (NX >= 0 && NY >= 0 && NX < GridW && NY < GridH) ? GroundZ[CellIndex(NX, NY)] : Old.Z;
		Positions[i] = FVector(NewP.X, NewP.Y, Z);

		const FVector2D ToPlayer = Player2 - NewP;
		const float PlayerDistSq = ToPlayer.SizeSquared();
		bTouching |= !Dead[i] && PlayerDistSq <= TouchSq;
		float TargetYaw = Yaws[i];
		if (Vel.SizeSquared() > 900.f)
		{
			TargetYaw = FMath::RadiansToDegrees(FMath::Atan2(Vel.Y, Vel.X));
		}
		else if (PlayerDistSq < FMath::Square(StopDist * 2.f))
		{
			TargetYaw = FMath::RadiansToDegrees(FMath::Atan2(ToPlayer.Y, ToPlayer.X));
		}
		Yaws[i] = FMath::FixedTurn(Yaws[i], TargetYaw, MaxTurn);
	}
	bAnyTouching |= bTouching;
	uint64 T3 = FPlatformTime::Cycles64();

	LastMoveMs += ToMs(T1 - T0) + ToMs(T3 - T2);
	LastSeparationMs += ToMs(T2 - T1);
}

void UGSCrowdSubsystem::UpdateInstances()
{
	const int32 Num = Positions.Num();
	if (!Instances || Num == 0)
	{
		return;
	}
	if (Instances->GetInstanceCount() != Num)
	{
		RebuildInstances();
		return;
	}
	InstanceTransforms.SetNum(Num, EAllowShrinking::No);
	const float YawOffset = Settings->MeshYawOffset;
	const FVector Scale(Settings->DrawScale);
	for (int32 i = 0; i < Num; ++i)
	{
		InstanceTransforms[i] = FTransform(FQuat(FVector::UpVector, FMath::DegreesToRadians(Yaws[i] + YawOffset)), Positions[i], Scale);
	}
	Instances->BatchUpdateInstancesTransforms(0, InstanceTransforms, /*bWorldSpace*/ false, /*bMarkRenderStateDirty*/ true, /*bTeleport*/ false);
}

void UGSCrowdSubsystem::ApplyTouchDamage(double Now)
{
	if (!bAnyTouching || Now - LastTouchTime < Settings->TouchInterval)
	{
		return;
	}
	APlayerController* PC = TargetPlayer.Get();
	APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	UAbilitySystemComponent* ASC = Pawn ? UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Pawn) : nullptr;
	if (!ASC || !Settings->DamageEffect || ASC->HasMatchingGameplayTag(GSGameplayTags::State_Dead))
	{
		return;
	}
	FGameplayEffectSpecHandle Spec = ASC->MakeOutgoingSpec(Settings->DamageEffect, 1.f, ASC->MakeEffectContext());
	if (Spec.IsValid())
	{
		Spec.Data->SetSetByCallerMagnitude(GSGameplayTags::Data_Damage, Settings->TouchDamage);
		ASC->ApplyGameplayEffectSpecToSelf(*Spec.Data);
	}
	LastTouchTime = Now;
	++TouchHits;
}

// ---------------------------------------------------------------------------
// Tick
// ---------------------------------------------------------------------------

void UGSCrowdSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	ApplyLookSettings();
	CompactDead(World->GetTimeSeconds()); // cops killed since the last tick leave the living arrays and start falling

	double CrowdMs = 0.0;
	APlayerController* PC = TargetPlayer.Get();
	const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	if (!World->IsPaused() && Pawn && Positions.Num() > 0 && Settings && IsGridBuilt() && bFrozenForTest)
	{
		// Tests: the cops stay where they were placed; touching and the touch damage go on.
		const FVector2D Player2(Pawn->GetActorLocation().X, Pawn->GetActorLocation().Y);
		const float TouchSq = FMath::Square(Settings->TouchRange);
		bAnyTouching = false;
		for (int32 i = 0; i < Positions.Num(); ++i)
		{
			bAnyTouching |= !Dead[i] && FVector2D::DistSquared(Player2, FVector2D(Positions[i].X, Positions[i].Y)) <= TouchSq;
		}
		ApplyTouchDamage(World->GetTimeSeconds());
		UpdateInstances();
	}
	else if (!World->IsPaused() && Pawn && Positions.Num() > 0 && Settings && IsGridBuilt())
	{
		const uint64 Begin = FPlatformTime::Cycles64();
		const FVector PlayerLocation = Pawn->GetActorLocation();
		const double Now = World->GetTimeSeconds();

		LastFlowMs = LastSeparationMs = LastMoveMs = LastInstancesMs = 0.0;
		bFlowRebuiltThisFrame = false;
		int32 PX, PY;
		if (CellOf(PlayerLocation, PX, PY))
		{
			const int32 TargetCell = CellIndex(PX, PY);
			const double Since = Now - LastFlowBuildTime;
			if ((TargetCell != FlowTargetCell && Since >= Settings->FlowRebuildMinInterval) || Since >= Settings->FlowRebuildInterval)
			{
				const uint64 F0 = FPlatformTime::Cycles64();
				RebuildFlowField(TargetCell);
				LastFlowMs = ToMs(FPlatformTime::Cycles64() - F0);
				LastFlowBuildTime = Now;
				bFlowRebuiltThisFrame = true;
			}
		}

		// Sub-steps keep every step under 40% of a cell (only long frames, e.g. tests at high time dilation, need more than one).
		float MaxSpeed = 0.f;
		for (float S : Speeds)
		{
			MaxSpeed = FMath::Max(MaxSpeed, S);
		}
		const int32 Steps = FMath::Clamp(FMath::CeilToInt32(MaxSpeed * DeltaTime / (Cell * 0.4f)), 1, 8);
		bAnyTouching = false;
		for (int32 s = 0; s < Steps; ++s)
		{
			StepSimulation(DeltaTime / Steps, PlayerLocation);
		}
		bHashValid = false; // the cops moved after the last step's hash; queries rebuild it on first use
		ApplyTouchDamage(Now);

		const uint64 I0 = FPlatformTime::Cycles64();
		UpdateInstances();
		LastInstancesMs = ToMs(FPlatformTime::Cycles64() - I0);
		CrowdMs = ToMs(FPlatformTime::Cycles64() - Begin);
	}
	if (!World->IsPaused())
	{
		UpdateRunCircle(DeltaTime);
		UpdateDying(World->GetTimeSeconds());
	}
	if (bSampling)
	{
		SampleStatsFrame(CrowdMs);
	}
}

// ---------------------------------------------------------------------------
// Combat (Prompt 61g)
// ---------------------------------------------------------------------------

float UGSCrowdSubsystem::GetHitRadius() const
{
	return Settings ? Settings->HitRadius : 29.f;
}

bool UGSCrowdSubsystem::IsCopAlive(int32 Id) const
{
	const int32 Index = GetCopIndex(Id);
	return Index != INDEX_NONE && !Dead[Index];
}

bool UGSCrowdSubsystem::GetCopCenter(int32 Id, FVector& OutCenter) const
{
	const int32 Index = GetCopIndex(Id);
	if (Index == INDEX_NONE)
	{
		return false;
	}
	OutCenter = FVector(Positions[Index].X, Positions[Index].Y, CopsCenterZ(Index));
	return true;
}

FVector UGSCrowdSubsystem::GetCopVelocity(int32 Id) const
{
	const int32 Index = GetCopIndex(Id);
	return Index != INDEX_NONE && !Dead[Index] && !bFrozenForTest ? FVector(Velocities[Index], 0.f) : FVector::ZeroVector;
}

float UGSCrowdSubsystem::GetCopHealth(int32 Id) const
{
	const int32 Index = GetCopIndex(Id);
	return Index != INDEX_NONE ? Healths[Index] : 0.f;
}

void UGSCrowdSubsystem::EnsureHash()
{
	if (!bHashValid && IsGridBuilt())
	{
		BuildSpatialHash();
		bHashValid = true;
	}
}

template <typename FuncType>
void UGSCrowdSubsystem::ForEachCopInBox(const FVector2D& Min, const FVector2D& Max, FuncType&& Fn)
{
	if (!IsGridBuilt() || GetNumCops() == 0)
	{
		return;
	}
	EnsureHash();
	// One cell of margin: a cop's capsule can reach into the next cell.
	const int32 X0 = FMath::Clamp(FMath::FloorToInt32((Min.X - GridOrigin.X) / Cell) - 1, 0, GridW - 1);
	const int32 Y0 = FMath::Clamp(FMath::FloorToInt32((Min.Y - GridOrigin.Y) / Cell) - 1, 0, GridH - 1);
	const int32 X1 = FMath::Clamp(FMath::FloorToInt32((Max.X - GridOrigin.X) / Cell) + 1, 0, GridW - 1);
	const int32 Y1 = FMath::Clamp(FMath::FloorToInt32((Max.Y - GridOrigin.Y) / Cell) + 1, 0, GridH - 1);
	const int32* Start = HashStart.GetData();
	const int32* Slots = HashCopOfSlot.GetData();
	for (int32 Y = Y0; Y <= Y1; ++Y)
	{
		for (int32 X = X0; X <= X1; ++X)
		{
			const int32 C = CellIndex(X, Y);
			for (int32 s = Start[C]; s < Start[C + 1]; ++s)
			{
				const int32 j = Slots[s];
				if (!Dead[j])
				{
					Fn(j);
				}
			}
		}
	}
}

bool UGSCrowdSubsystem::TraceCops(const FVector& Start, const FVector& End, float Radius, const TArray<int32>* Ignore, FGSCrowdQueryHit& OutHit)
{
	if (!IsGridBuilt() || GetNumCops() == 0)
	{
		return false;
	}
	EnsureHash();
	const FVector Delta = End - Start;
	const float Length = Delta.Size();
	const FVector Dir = Length > KINDA_SMALL_NUMBER ? Delta / Length : FVector::ForwardVector;
	const float CapsuleRadius = GetHitRadius();
	const float R = CapsuleRadius + FMath::Max(Radius, 0.f);
	const FVector AxisBottom(0.f, 0.f, CapsuleRadius);
	const FVector AxisTop(0.f, 0.f, FMath::Max(HitHalfHeight * 2.f - CapsuleRadius, CapsuleRadius));

	if (QueryStamp.Num() != Walkable.Num())
	{
		QueryStamp.Init(0, Walkable.Num());
		QueryStampValue = 0;
	}
	if (++QueryStampValue == 0)
	{
		FMemory::Memzero(QueryStamp.GetData(), QueryStamp.Num() * sizeof(int32));
		QueryStampValue = 1;
	}
	const int32 Stamp = static_cast<int32>(QueryStampValue);

	// Walk the segment in half-cell steps, testing every cop in the cells within Margin of each step (each cell once).
	const int32 Margin = 1 + FMath::CeilToInt32(FMath::Max(Radius, 0.f) / Cell);
	const float StepLength = Cell * 0.5f;
	const int32 NumSteps = FMath::CeilToInt32(Length / StepLength);
	const int32* HStart = HashStart.GetData();
	const int32* Slots = HashCopOfSlot.GetData();
	int32 Best = INDEX_NONE;
	float BestT = Length;
	for (int32 Step = 0; Step <= NumSteps; ++Step)
	{
		const float T = FMath::Min(Step * StepLength, Length);
		if (Best != INDEX_NONE && T > BestT + Cell * (Margin + 1))
		{
			break; // nothing further along can be nearer
		}
		const FVector P = Start + Dir * T;
		const int32 CX = FMath::FloorToInt32((P.X - GridOrigin.X) / Cell);
		const int32 CY = FMath::FloorToInt32((P.Y - GridOrigin.Y) / Cell);
		for (int32 Y = CY - Margin; Y <= CY + Margin; ++Y)
		{
			if (Y < 0 || Y >= GridH)
			{
				continue;
			}
			for (int32 X = CX - Margin; X <= CX + Margin; ++X)
			{
				if (X < 0 || X >= GridW)
				{
					continue;
				}
				const int32 C = CellIndex(X, Y);
				if (QueryStamp[C] == Stamp)
				{
					continue;
				}
				QueryStamp[C] = Stamp;
				for (int32 s = HStart[C]; s < HStart[C + 1]; ++s)
				{
					const int32 j = Slots[s];
					if (Dead[j] || (Ignore && Ignore->Contains(Ids[j])))
					{
						continue;
					}
					const float Hit = CrowdRayCapsule(Start, Dir, Positions[j] + AxisBottom, Positions[j] + AxisTop, R);
					if (Hit >= 0.f && Hit <= BestT)
					{
						BestT = Hit;
						Best = j;
					}
				}
			}
		}
	}
	if (Best == INDEX_NONE)
	{
		return false;
	}
	OutHit.Id = Ids[Best];
	OutHit.Distance = BestT;
	OutHit.Location = Start + Dir * BestT;
	return true;
}

void UGSCrowdSubsystem::GatherInSphere(const FVector& Center, float Radius, TArray<int32>& OutIds)
{
	const FVector2D C2(Center.X, Center.Y);
	const float RadiusSq = Radius * Radius;
	ForEachCopInBox(C2 - FVector2D(Radius), C2 + FVector2D(Radius), [&](int32 j)
	{
		if (FVector::DistSquared(FVector(Positions[j].X, Positions[j].Y, CopsCenterZ(j)), Center) <= RadiusSq)
		{
			OutIds.Add(Ids[j]);
		}
	});
}

void UGSCrowdSubsystem::GatherInCylinder(const FVector& Center, float Radius, float MaxHeightDifference, TArray<int32>& OutIds)
{
	const FVector2D C2(Center.X, Center.Y);
	const float RadiusSq = Radius * Radius;
	ForEachCopInBox(C2 - FVector2D(Radius), C2 + FVector2D(Radius), [&](int32 j)
	{
		if (FVector2D::DistSquared(FVector2D(Positions[j].X, Positions[j].Y), C2) <= RadiusSq
			&& FMath::Abs(CopsCenterZ(j) - Center.Z) <= MaxHeightDifference)
		{
			OutIds.Add(Ids[j]);
		}
	});
}

void UGSCrowdSubsystem::GatherInRange(const FVector& From, float Range, TArray<TPair<float, int32>>& Out)
{
	const FVector2D F2(From.X, From.Y);
	const float RangeSq = Range * Range;
	ForEachCopInBox(F2 - FVector2D(Range), F2 + FVector2D(Range), [&](int32 j)
	{
		const float DistSq = FVector::DistSquared(FVector(Positions[j].X, Positions[j].Y, CopsCenterZ(j)), From);
		if (DistSq <= RangeSq)
		{
			Out.Emplace(DistSq, Ids[j]);
		}
	});
}

void UGSCrowdSubsystem::BeginAreaHit(const FVector& Center)
{
	FAreaHit& Area = AreaStack.AddDefaulted_GetRef();
	Area.Center = Center;
}

void UGSCrowdSubsystem::EndAreaHit()
{
	if (AreaStack.Num() == 0)
	{
		return;
	}
	const FAreaHit Area = AreaStack.Pop(EAllowShrinking::No);
	if (Area.Total > 0.f)
	{
		if (AGSPlayerController* PC = CrowdHitController(Area.Source.Get()))
		{
			PC->NotifyCrowdDamage(Area.Center, Area.Total, 0, /*bKilled*/ false, /*bHitMarker*/ false);
		}
	}
}

float UGSCrowdSubsystem::DamageCop(int32 Id, const FGSCrowdHit& Hit)
{
	const int32 Index = GetCopIndex(Id);
	if (Index == INDEX_NONE || Dead[Index] || Hit.Amount <= 0.f)
	{
		return 0.f;
	}
	UAbilitySystemComponent* SourceASC = Hit.SourceASC.Get();
	const float Before = Healths[Index];
	Healths[Index] = FMath::Max(Before - Hit.Amount, 0.f);
	const float Applied = Before - Healths[Index]; // health actually removed (no overkill), as for a full enemy
	const bool bKilled = Healths[Index] <= 0.f;
	const FVector Center(Positions[Index].X, Positions[Index].Y, CopsCenterZ(Index));

	UWorld* World = GetWorld();
	if (AGSGameMode* GameMode = World ? World->GetAuthGameMode<AGSGameMode>() : nullptr)
	{
		GameMode->HandleCrowdDamage(Applied, GSDamageSource::FromTags(FGameplayTagContainer(Hit.SourceTag)), SourceASC ? SourceASC->GetOwnerActor() : nullptr);
	}

	// The damage number shows the hit's amount, as a full enemy's does. Inside an area attack the plain hits add up to one
	// number; critical hits always show their own.
	if (AreaStack.Num() > 0 && Hit.CritLevel == 0)
	{
		FAreaHit& Area = AreaStack.Last();
		Area.Total += Hit.Amount;
		Area.Source = Hit.SourceASC;
	}
	else if (AGSPlayerController* PC = CrowdHitController(SourceASC))
	{
		const FVector NumberAt = Hit.Location.IsSet() ? Hit.Location.GetValue() : Center + FVector(0.f, 0.f, HitHalfHeight * 0.6f);
		PC->NotifyCrowdDamage(NumberAt, Hit.Amount, Hit.CritLevel, bKilled, /*bHitMarker*/ AreaStack.Num() == 0);
	}

	if (bKilled)
	{
		KillCopAt(Index, CrowdHitKiller(SourceASC));
	}
	return Applied;
}

bool UGSCrowdSubsystem::KillCop(int32 Id, AActor* Killer)
{
	const int32 Index = GetCopIndex(Id);
	if (Index == INDEX_NONE || Dead[Index])
	{
		return false;
	}
	Healths[Index] = 0.f;
	KillCopAt(Index, Killer);
	return true;
}

int32 UGSCrowdSubsystem::KillAllCops(AActor* Killer)
{
	int32 Killed = 0;
	// By id: a kill can't move another cop (removal waits for the next tick), but it can kill others (Powder Keg).
	const TArray<int32> AllIds = Ids;
	for (int32 Id : AllIds)
	{
		Killed += KillCop(Id, Killer) ? 1 : 0;
	}
	return Killed;
}

void UGSCrowdSubsystem::KillCopAt(int32 Index, AActor* Killer)
{
	Dead[Index] = 1;
	++NumDeadPending;
	++CopsKilled;
	const FVector Center(Positions[Index].X, Positions[Index].Y, CopsCenterZ(Index));
	UWorld* World = GetWorld();
	if (AGSGameMode* GameMode = World ? World->GetAuthGameMode<AGSGameMode>() : nullptr)
	{
		GameMode->HandleCrowdKill(Center, Killer);
	}
}

void UGSCrowdSubsystem::CompactDead(double Now)
{
	if (NumDeadPending <= 0)
	{
		return;
	}
	const FVector PlayerLocation = TargetPlayer.IsValid() && TargetPlayer->GetPawn() ? TargetPlayer->GetPawn()->GetActorLocation() : FVector::ZeroVector;
	const bool bInstancesMatch = Instances && Instances->GetInstanceCount() == Positions.Num();
	TArray<int32> Removed; // descending
	for (int32 i = Positions.Num() - 1; i >= 0; --i)
	{
		if (!Dead[i])
		{
			continue;
		}
		FDyingCop& Cop = Dying.AddDefaulted_GetRef();
		Cop.Location = Positions[i];
		Cop.Yaw = Yaws[i];
		Cop.AnimOffset = AnimOffsets[i];
		Cop.DeathTime = Now;
		const FVector2D Away = FVector2D(Positions[i].X - PlayerLocation.X, Positions[i].Y - PlayerLocation.Y).GetSafeNormal();
		Cop.FallDirection = Away.IsNearlyZero() ? FVector2D(-FMath::Cos(FMath::DegreesToRadians(Yaws[i])), -FMath::Sin(FMath::DegreesToRadians(Yaws[i]))) : Away;

		IdToIndex[Ids[i]] = INDEX_NONE;
		Positions.RemoveAtSwap(i, EAllowShrinking::No);
		Velocities.RemoveAtSwap(i, EAllowShrinking::No);
		Speeds.RemoveAtSwap(i, EAllowShrinking::No);
		Yaws.RemoveAtSwap(i, EAllowShrinking::No);
		AnimOffsets.RemoveAtSwap(i, EAllowShrinking::No);
		Healths.RemoveAtSwap(i, EAllowShrinking::No);
		Dead.RemoveAtSwap(i, EAllowShrinking::No);
		Ids.RemoveAtSwap(i, EAllowShrinking::No);
		if (i < Ids.Num())
		{
			IdToIndex[Ids[i]] = i; // the last cop moved into this slot
		}
		Removed.Add(i);
	}
	NumDeadPending = 0;
	bHashValid = false;
	// The instances are swap-removed in the same order, so instance i is still cop i (custom data moves with it).
	if (bInstancesMatch)
	{
		Instances->RemoveInstances(Removed, /*bInstanceArrayAlreadySortedInReverseOrder*/ true);
	}
	else
	{
		RebuildInstances();
	}
}

void UGSCrowdSubsystem::EnsureDyingActor()
{
	if (DyingInstances || !Settings)
	{
		return;
	}
	FActorSpawnParameters SpawnParams;
	SpawnParams.ObjectFlags |= RF_Transient;
	DyingActor = GetWorld()->SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity, SpawnParams);
	if (!DyingActor)
	{
		return;
	}
	DyingInstances = NewObject<UInstancedStaticMeshComponent>(DyingActor, TEXT("CrowdDyingInstances"), RF_Transient);
	DyingInstances->SetMobility(EComponentMobility::Movable);
	DyingInstances->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	DyingInstances->SetCollisionResponseToAllChannels(ECR_Ignore);
	DyingInstances->SetGenerateOverlapEvents(false);
	DyingInstances->SetCanEverAffectNavigation(false);
	DyingInstances->bAffectDistanceFieldLighting = false;
	DyingInstances->bVisibleInRayTracing = false;
	DyingInstances->bReceivesDecals = false;
	DyingInstances->NumCustomDataFloats = 5; // the auto-play four, then the fade (0 = solid, 1 = gone)
	DyingInstances->SetStaticMesh(Settings->Mesh);
	const TArray<TObjectPtr<UMaterialInterface>>& Materials = Settings->DyingMaterials.Num() > 0 ? Settings->DyingMaterials : Settings->Materials;
	for (int32 Slot = 0; Slot < Materials.Num(); ++Slot)
	{
		if (Materials[Slot])
		{
			DyingInstances->SetMaterial(Slot, Materials[Slot]);
		}
	}
	DyingInstances->SetCastShadow(Settings->bCastShadows);
	DyingActor->SetRootComponent(DyingInstances);
	DyingInstances->RegisterComponent();
}

void UGSCrowdSubsystem::UpdateDying(double Now)
{
	if (!Settings)
	{
		return;
	}
	const float FadeTime = FMath::Max(Settings->DeathFadeTime, 0.05f);
	const float FallTime = FMath::Clamp(Settings->DeathFallTime, 0.01f, FadeTime);
	const int32 Before = Dying.Num();
	Dying.RemoveAll([Now, FadeTime](const FDyingCop& Cop) { return Now - Cop.DeathTime >= FadeTime; });
	if (Dying.Num() == 0)
	{
		if (Before > 0 && DyingInstances)
		{
			DyingInstances->ClearInstances();
		}
		return;
	}
	EnsureDyingActor();
	if (!DyingInstances)
	{
		return;
	}
	// A handful of cops at a time: rebuilt every frame (transforms and the fade).
	const int32 Num = Dying.Num();
	TArray<FTransform> Transforms;
	Transforms.SetNumUninitialized(Num);
	TArray<float> Custom;
	Custom.SetNumUninitialized(Num * 5);
	const FVector Scale(Settings->DrawScale);
	for (int32 i = 0; i < Num; ++i)
	{
		const FDyingCop& Cop = Dying[i];
		const float Age = static_cast<float>(Now - Cop.DeathTime);
		// Tip over about the feet, away from the player, easing out; then fade and sink a little.
		const float FallAlpha = FMath::Clamp(Age / FallTime, 0.f, 1.f);
		const float Tip = FMath::DegreesToRadians(88.f) * (1.f - FMath::Square(1.f - FallAlpha));
		const float Fade = FMath::Clamp((Age - FallTime) / FMath::Max(FadeTime - FallTime, 0.01f), 0.f, 1.f);
		const FVector FallDir(Cop.FallDirection, 0.f);
		const FQuat Yaw(FVector::UpVector, FMath::DegreesToRadians(Cop.Yaw + Settings->MeshYawOffset));
		const FQuat TipQuat((FVector::UpVector ^ FallDir).GetSafeNormal(), Tip);
		Transforms[i] = FTransform(TipQuat * Yaw, Cop.Location - FVector(0.f, 0.f, 25.f * Fade), Scale);
		Custom[i * 5 + 0] = Cop.AnimOffset;
		Custom[i * 5 + 1] = 0.f; // the pose stops
		Custom[i * 5 + 2] = static_cast<float>(Settings->AnimStartFrame);
		Custom[i * 5 + 3] = static_cast<float>(Settings->AnimEndFrame);
		Custom[i * 5 + 4] = Fade;
	}
	DyingInstances->ClearInstances();
	DyingInstances->SetNumCustomDataFloats(5);
	DyingInstances->AddInstances(Transforms, false, false, false);
	DyingInstances->SetCustomData(0, Num - 1, Custom, true);
}

// ---------------------------------------------------------------------------
// Measuring aids
// ---------------------------------------------------------------------------

void UGSCrowdSubsystem::StartRunCircle(APlayerController* Player, float Seconds, float RadiusCm)
{
	const APawn* Pawn = Player ? Player->GetPawn() : nullptr;
	if (!Pawn || Seconds <= 0.f)
	{
		return;
	}
	CirclePlayer = Player;
	CircleEndTime = GetWorld()->GetTimeSeconds() + Seconds;
	CircleRadius = FMath::Max(RadiusCm, 200.f);
	// The circle passes through the player; its centre is to the right of the camera.
	const FRotator Yaw(0.f, Player->GetControlRotation().Yaw, 0.f);
	CircleCenter = Pawn->GetActorLocation() + FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y) * CircleRadius;
	UE_LOG(LogBanditBaller, Log, TEXT("[crowd] gs.Crowd.RunCircle: %.0f s on a %.1f m circle around (%.0f, %.0f)."), Seconds, CircleRadius / 100.f, CircleCenter.X, CircleCenter.Y);
}

void UGSCrowdSubsystem::LookAtCrowd(APlayerController* Player, float Pitch)
{
	const APawn* Pawn = Player ? Player->GetPawn() : nullptr;
	if (!Pawn || Positions.Num() == 0)
	{
		return;
	}
	FVector Sum = FVector::ZeroVector;
	for (const FVector& P : Positions)
	{
		Sum += P;
	}
	const FVector ToCrowd = Sum / Positions.Num() - Pawn->GetActorLocation();
	Player->SetControlRotation(FRotator(Pitch, ToCrowd.IsNearlyZero(1.f) ? Player->GetControlRotation().Yaw : ToCrowd.Rotation().Yaw, 0.f));
}

void UGSCrowdSubsystem::UpdateRunCircle(float DeltaTime)
{
	APlayerController* PC = CirclePlayer.Get();
	APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	if (!Pawn)
	{
		CirclePlayer.Reset();
		return;
	}
	if (GetWorld()->GetTimeSeconds() >= CircleEndTime)
	{
		CirclePlayer.Reset();
		return;
	}
	const FVector Offset = Pawn->GetActorLocation() - CircleCenter;
	const FVector2D Radial = FVector2D(Offset.X, Offset.Y).GetSafeNormal();
	const float Dist = FVector2D(Offset.X, Offset.Y).Size();
	// Counter-clockwise tangent plus a pull back onto the circle.
	FVector2D Dir = FVector2D(-Radial.Y, Radial.X) + Radial * FMath::Clamp((CircleRadius - Dist) / 300.f, -1.f, 1.f);
	Dir.Normalize();
	Pawn->AddMovementInput(FVector(Dir.X, Dir.Y, 0.f), 1.f);
	// Keep the camera on the crowd (it trails behind and inside the circle).
	LookAtCrowd(PC, PC->GetControlRotation().Pitch > 180.f ? PC->GetControlRotation().Pitch - 360.f : PC->GetControlRotation().Pitch);
}

// ---------------------------------------------------------------------------
// Stats
// ---------------------------------------------------------------------------

int32 UGSCrowdSubsystem::GetNumInstances() const
{
	return Instances ? Instances->GetInstanceCount() : 0;
}

bool UGSCrowdSubsystem::IsWalkable(const FVector& Location) const
{
	int32 X, Y;
	return IsGridBuilt() && CellOf(Location, X, Y) && IsCellFree(X, Y);
}

int32 UGSCrowdSubsystem::GetFlowCost(const FVector& Location) const
{
	int32 X, Y;
	if (!IsGridBuilt() || !CellOf(Location, X, Y))
	{
		return -1;
	}
	const int32 C = FlowCost[CellIndex(X, Y)];
	return C == MAX_int32 ? -1 : C;
}

int64 UGSCrowdSubsystem::GetMemoryBytes() const
{
	int64 Bytes = 0;
	// The crowd's own arrays (per cop and per cell).
	Bytes += Positions.GetAllocatedSize() + Velocities.GetAllocatedSize() + Speeds.GetAllocatedSize() + Yaws.GetAllocatedSize()
		+ AnimOffsets.GetAllocatedSize() + Corrections.GetAllocatedSize() + InstanceTransforms.GetAllocatedSize()
		+ CopCell.GetAllocatedSize() + HashCopOfSlot.GetAllocatedSize();
	Bytes += Walkable.GetAllocatedSize() + GroundZ.GetAllocatedSize() + FlowCost.GetAllocatedSize() + HashStart.GetAllocatedSize();
	for (const TArray<int32>& Bucket : BucketQueue)
	{
		Bytes += Bucket.GetAllocatedSize();
	}
	if (Instances)
	{
		// Instance data (transforms, custom data) on the component and its render copy.
		Bytes += Instances->GetResourceSizeBytes(EResourceSizeMode::EstimatedTotal);
		// The mesh and the VAT textures its materials read.
		if (const UStaticMesh* Mesh = Instances->GetStaticMesh())
		{
			Bytes += const_cast<UStaticMesh*>(Mesh)->GetResourceSizeBytes(EResourceSizeMode::EstimatedTotal);
		}
		TSet<UTexture*> Seen;
		for (int32 Slot = 0; Slot < Instances->GetNumMaterials(); ++Slot)
		{
			if (const UMaterialInterface* Material = Instances->GetMaterial(Slot))
			{
				TArray<UTexture*> Textures;
				Material->GetUsedTextures(Textures);
				for (UTexture* Texture : Textures)
				{
					if (Texture && !Seen.Contains(Texture))
					{
						Seen.Add(Texture);
						Bytes += Texture->CalcTextureMemorySizeEnum(TMC_ResidentMips);
					}
				}
			}
		}
	}
	return Bytes;
}

FString UGSCrowdSubsystem::DescribeSnapshot() const
{
	int32 NumWalkable = 0;
	for (uint8 W : Walkable)
	{
		NumWalkable += W;
	}
	return FString::Printf(TEXT("[crowd] %d light cops, %d instances (shadows %s, drawn %s) | grid %d x %d at %.0f cm, %d walkable | last frame: flow %.3f ms%s, separation %.3f, move %.3f, instances %.3f | %d flow rebuilds, %d touch hits | memory %.2f MB"),
		Positions.Num(), GetNumInstances(), AppliedShadows > 0 ? TEXT("on") : TEXT("off"), AppliedDraw != 0 ? TEXT("yes") : TEXT("no"),
		GridW, GridH, Cell, NumWalkable, LastFlowMs, bFlowRebuiltThisFrame ? TEXT(" (rebuilt)") : TEXT(""), LastSeparationMs, LastMoveMs, LastInstancesMs,
		FlowRebuilds, TouchHits, GetMemoryBytes() / (1024.0 * 1024.0));
}

void UGSCrowdSubsystem::StartStatsWindow(float Seconds)
{
	if (Seconds <= 0.f)
	{
		UE_LOG(LogBanditBaller, Log, TEXT("%s"), *DescribeSnapshot());
		return;
	}
	bSampling = true;
	SampleStart = FPlatformTime::Seconds();
	SampleEnd = SampleStart + Seconds;
	SampleRebuildsAtStart = FlowRebuilds;
	SampleFrame.Reset(); SampleGame.Reset(); SampleRender.Reset(); SampleGPU.Reset();
	SumFlow = MaxFlow = SumSeparation = SumMove = SumInstances = SumTotal = SumAlive = SumInView = 0.0;
	UE_LOG(LogBanditBaller, Log, TEXT("[crowd] gs.Crowd.Stats: sampling %.1f s..."), Seconds);
}

int32 UGSCrowdSubsystem::CountInView() const
{
	const APlayerController* PC = TargetPlayer.Get();
	if (!PC)
	{
		return 0;
	}
	int32 SizeX = 0, SizeY = 0;
	PC->GetViewportSize(SizeX, SizeY);
	int32 InView = 0;
	for (const FVector& P : Positions)
	{
		FVector2D Screen;
		if (PC->ProjectWorldLocationToScreen(P + FVector(0.f, 0.f, 90.f), Screen, false)
			&& Screen.X >= 0.f && Screen.Y >= 0.f && Screen.X <= SizeX && Screen.Y <= SizeY)
		{
			++InView;
		}
	}
	return InView;
}

void UGSCrowdSubsystem::SampleStatsFrame(double CrowdMs)
{
	SampleFrame.Add(FApp::GetDeltaTime() * 1000.0);
	SampleGame.Add(FPlatformTime::ToMilliseconds(GGameThreadTime));
	SampleRender.Add(FPlatformTime::ToMilliseconds(GRenderThreadTime));
	SampleGPU.Add(FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles(0)));
	SumFlow += LastFlowMs;
	MaxFlow = FMath::Max(MaxFlow, LastFlowMs);
	SumSeparation += LastSeparationMs;
	SumMove += LastMoveMs;
	SumInstances += LastInstancesMs;
	SumTotal += CrowdMs;
	SumAlive += Positions.Num();
	// The in-view count costs a projection per cop: every 10th frame only, so it barely shows in the numbers it reports.
	if ((InViewCounter++ % 10) == 0)
	{
		LastInView = CountInView();
	}
	SumInView += LastInView;
	if (FPlatformTime::Seconds() >= SampleEnd)
	{
		FinishStatsWindow();
	}
}

void UGSCrowdSubsystem::FinishStatsWindow()
{
	bSampling = false;
	FGSCrowdStatsWindow& W = LastWindow;
	W = FGSCrowdStatsWindow();
	W.Frames = SampleFrame.Num();
	W.Seconds = FPlatformTime::Seconds() - SampleStart;
	const double N = FMath::Max(W.Frames, 1);
	W.FrameAvg = Average(SampleFrame);
	W.GameAvg = Average(SampleGame);
	W.RenderAvg = Average(SampleRender);
	W.GPUAvg = Average(SampleGPU);
	for (double V : SampleFrame)
	{
		W.FrameMax = FMath::Max(W.FrameMax, V);
	}
	W.FrameP95 = Percentile95(SampleFrame);
	W.GameP95 = Percentile95(SampleGame);
	W.RenderP95 = Percentile95(SampleRender);
	W.GPUP95 = Percentile95(SampleGPU);
	W.FlowAvg = SumFlow / N;
	W.FlowMax = MaxFlow;
	W.SeparationAvg = SumSeparation / N;
	W.MoveAvg = SumMove / N;
	W.InstancesAvg = SumInstances / N;
	W.TotalAvg = SumTotal / N;
	W.FlowRebuildsPerSecond = (FlowRebuilds - SampleRebuildsAtStart) / FMath::Max(W.Seconds, 0.001);
	W.AliveAvg = SumAlive / N;
	W.InViewAvg = SumInView / N;
	W.MemoryBytes = GetMemoryBytes();
	UE_LOG(LogBanditBaller, Log, TEXT("[crowd] gs.Crowd.Stats: %s | shadows %s, drawn %s"), *W.ToString(),
		AppliedShadows > 0 ? TEXT("on") : TEXT("off"), AppliedDraw != 0 ? TEXT("yes") : TEXT("no"));
}
