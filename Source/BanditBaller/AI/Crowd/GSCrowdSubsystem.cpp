// BanditBaller

#include "GSCrowdSubsystem.h"
#include "GSCriticalHit.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "BanditBaller.h"
#include "Camera/PlayerCameraManager.h"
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
#include "GSGameState.h"
#include "GSMapBoundary.h"
#include "GSPlayerController.h"
#include "GSRunRandom.h"
#include "GSRunStats.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInterface.h"
#include "Misc/App.h"
#include "NiagaraComponent.h"
#include "RenderTimer.h"
#include "UObject/UObjectIterator.h"
#include "GSFrameProfile.h"
#include "GSCashPickup.h"
#include "GSCashPickupSubsystem.h"
#include "GSHUDWidget.h"
#include "GSWaveDirector.h"
#include "Components/CapsuleComponent.h"
#include "EngineUtils.h"
#include "GSAttributeSet.h"
#include "GSCombatSettings.h"
#include "GSEnemyCharacter.h"
#include "GSTarget.h"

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

	TAutoConsoleVariable<float> CVarCrowdKeepLook(
		TEXT("gs.Crowd.KeepLook"), 0.f,
		TEXT("Measuring aid (Prompt 61i): non-zero = every frame, set the camera's pitch to this (e.g. -35; the yaw is left alone), so ")
		TEXT("the view stays on the crowd while gs.Debug.AutoFire's recoil would tip it up. 0 = off."),
		ECVF_Cheat);

	/** Seed salt for the crowd's own spawn stream (derived from the run seed; the run stream itself isn't touched). */
	constexpr int32 CrowdStreamSalt = 61061;

	/** The 8 neighbour steps and their costs (10 straight, 14 diagonal). */
	constexpr int32 CrowdNeighbourDX[8] = { 1, -1, 0, 0, 1, 1, -1, -1 };
	constexpr int32 CrowdNeighbourDY[8] = { 0, 0, 1, -1, 1, -1, 1, -1 };
	constexpr int32 CrowdNeighbourCost[8] = { 10, 10, 10, 10, 14, 14, 14, 14 };

	/** Cops closer than this to the player steer straight at it instead of following the grid (smooth last metres). */
	constexpr float CrowdDirectSteerDistance = 300.f;

	/** Prompt 67b (spread): a cop's fixed share of the flank offset, -1..1, from its id (no random stream used). */
	FORCEINLINE float CrowdFlankShare(int32 Id)
	{
		const uint32 H = uint32(Id) * 2654435761u;
		return float((H >> 8) & 0xFFFF) / 32767.5f - 1.f;
	}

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
		TEXT("cops %.0f, in view ~%.0f | crowd game-thread %.3f ms: flow %.3f (max %.2f, %.1f rebuilds/s, %.2f ms each), separation %.3f, move %.3f, instances %.3f | memory %.2f MB"),
		Frames, Seconds, FrameAvg > 0.0 ? 1000.0 / FrameAvg : 0.0, FrameAvg, FrameP95, FrameMax, GameAvg, GameP95, RenderAvg, RenderP95, GPUAvg, GPUP95,
		AliveAvg, InViewAvg, TotalAvg, FlowAvg, FlowMax, FlowRebuildsPerSecond, FlowPerRebuild, SeparationAvg, MoveAvg, InstancesAvg, MemoryBytes / (1024.0 * 1024.0));
}

FString FGSCrowdStatsWindow::DescribeCombat() const
{
	FString Out = FString::Printf(TEXT("  combat: %.1f kills/s, %.1f hits/s | specials %.1f | piles: cash %.0f, XP %.0f | crowd damage numbers %.1f | effects alive %.0f | process memory %.0f MB"),
		KillsPerSecond, HitsPerSecond, SpecialsAvg, CashPilesAvg, XPPilesAvg, NumbersAvg, EffectsAvg, ProcessMemoryBytes / (1024.0 * 1024.0));
	FString Buckets;
	for (int32 i = 0; i < BucketMs.Num(); ++i)
	{
		if (BucketMs[i] > 0.0005 || (BucketQueryMs.IsValidIndex(i) && BucketQueryMs[i] > 0.0005))
		{
			Buckets += FString::Printf(TEXT("%s%s %.3f (crowd queries %.3f)"), Buckets.IsEmpty() ? TEXT("") : TEXT(", "),
				GSFrameProfile::GetBucketName(static_cast<GSFrameProfile::EBucket>(i)), BucketMs[i], BucketQueryMs.IsValidIndex(i) ? BucketQueryMs[i] : 0.0);
		}
	}
	Out += FString::Printf(TEXT("\n  ms per frame (inclusive): %s%s"), Buckets.IsEmpty() ? TEXT("none") : *Buckets,
		QueryOtherMs > 0.0005 ? *FString::Printf(TEXT(", queries outside a weapon %.3f"), QueryOtherMs) : TEXT(""));
	if (!Timeline.IsEmpty())
	{
		Out += TEXT("\n  alive every 5 s (light cops / specials): ") + Timeline;
	}
	Out += FString::Printf(TEXT("\n  frames over 33 ms: %d%s"), FramesOver33, *SlowFrames);
	return Out;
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
	if (PostGCHandle.IsValid())
	{
		FCoreUObjectDelegates::GetPostGarbageCollect().Remove(PostGCHandle);
		PostGCHandle.Reset();
	}
	if (bSampling)
	{
		GSFrameProfile::SetEnabled(false);
	}
	ClearCrowd();
	// gs.Crowd.KeepLook is a measuring aid: it must never outlive the session it was set in. A console variable keeps its
	// value across PIE sessions in the editor, and one left on locks the player's camera pitch in the next play.
	if (GSCrowdLocal::CVarCrowdKeepLook.GetValueOnGameThread() != 0.f)
	{
		GSCrowdLocal::CVarCrowdKeepLook->Set(0.f, ECVF_SetByConsole);
	}
	Super::Deinitialize();
}

TStatId UGSCrowdSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UGSCrowdSubsystem, STATGROUP_Tickables);
}

bool UGSCrowdSubsystem::IsTickable() const
{
	return Positions.Num() > 0 || Dying.Num() > 0 || bSampling || CirclePlayer.IsValid() || RoutePlayer.IsValid() || HoldCount > 0 || (GridW > 0 && GridBuildRow < GridH);
}

// ---------------------------------------------------------------------------
// Setup
// ---------------------------------------------------------------------------

bool UGSCrowdSubsystem::EnsureReady(APlayerController* Player)
{
	UWorld* World = GetWorld();
	const AGSGameMode* GameMode = World ? World->GetAuthGameMode<AGSGameMode>() : nullptr;
	if (!GameMode || !GameMode->GetCrowdSettings() || GameMode->GetCrowdSettings()->Types.Num() == 0)
	{
		UE_LOG(LogBanditBaller, Warning, TEXT("[crowd] No AGSGameMode with CrowdSettings (DA_CrowdSettings with Types, on BP_GSGameMode); the crowd runs in the run map only."));
		return false;
	}
	if (!Player || !Player->GetPawn())
	{
		UE_LOG(LogBanditBaller, Warning, TEXT("[crowd] No player pawn to chase."));
		return false;
	}
	if (Settings != GameMode->GetCrowdSettings())
	{
		// Settings changed (or first use): the grid and the drawing follow the new asset.
		ClearCrowd();
		Settings = GameMode->GetCrowdSettings();
		GridW = GridH = 0;
		for (UInstancedStaticMeshComponent* ISM : TypeInstances)
		{
			if (ISM)
			{
				ISM->DestroyComponent();
			}
		}
		for (UInstancedStaticMeshComponent* ISM : TypeDyingInstances)
		{
			if (ISM)
			{
				ISM->DestroyComponent();
			}
		}
		TypeInstances.Reset();
		TypeDyingInstances.Reset();
	}
	TargetPlayer = Player;
	// Each type's hit capsule is its drawn body: the mesh's height (its origin is at the feet) x DrawScale.
	const int32 NumTypes = Settings->Types.Num();
	TypeHalfHeight.SetNum(NumTypes);
	TypeRadius.SetNum(NumTypes);
	InstanceCop.SetNum(NumTypes);
	for (int32 T = 0; T < NumTypes; ++T)
	{
		const FGSCrowdCopType& Type = Settings->Types[T];
		TypeRadius[T] = Type.HitRadius;
		TypeHalfHeight[T] = 77.f;
		if (Type.Mesh)
		{
			const FBoxSphereBounds Bounds = Type.Mesh->GetBounds();
			const float Height = (Bounds.Origin.Z + Bounds.BoxExtent.Z) * Type.DrawScale;
			TypeHalfHeight[T] = FMath::Max(Height * 0.5f, Type.HitRadius);
		}
	}
	if (!IsGridBuilt())
	{
		if (GridW > 0)
		{
			BuildGridRows(GridH); // needed now: finish the rows the countdown hasn't built yet
		}
		else if (!BuildGrid())
		{
			return false;
		}
	}
	int32 PX, PY;
	if (!CellOf(Player->GetPawn()->GetActorLocation(), PX, PY))
	{
		UE_LOG(LogBanditBaller, Warning, TEXT("[crowd] The player is outside the crowd grid."));
		return false;
	}
	// The flow field is rebuilt here only if it is missing or stale (the tick keeps it fresh while there are cops).
	if (FlowTargetCell == INDEX_NONE || World->GetTimeSeconds() - LastFlowBuildTime >= Settings->FlowRebuildInterval)
	{
		RebuildFlowField(CellIndex(PX, PY));
		LastFlowBuildTime = World->GetTimeSeconds();
	}
	EnsureDrawActor();
	if (!bRelocateStreamSeeded)
	{
		RelocateStream = UGSRunRandom::MakeRoundStream(this, CrowdStreamSalt + 7);
		bRelocateStreamSeeded = true;
	}
	return true;
}

bool UGSCrowdSubsystem::Prepare(APlayerController* Player)
{
	if (!EnsureReady(Player))
	{
		return false;
	}
	int32 PX, PY;
	CellOf(Player->GetPawn()->GetActorLocation(), PX, PY);
	RebuildFlowField(CellIndex(PX, PY));
	LastFlowBuildTime = GetWorld()->GetTimeSeconds();
	return true;
}

bool UGSCrowdSubsystem::BuildGrid()
{
	if (!BeginGridBuild())
	{
		return false;
	}
	BuildGridRows(GridH);
	return true;
}

bool UGSCrowdSubsystem::BeginGridBuild()
{
	UWorld* World = GetWorld();
	const AGSMapBoundary* Boundary = AGSMapBoundary::Find(World);
	if (!Boundary || !Settings)
	{
		UE_LOG(LogBanditBaller, Warning, TEXT("[crowd] The crowd grid needs an AGSMapBoundary in the map."));
		return false;
	}
	Cell = Settings->CellSize;
	GridBounds = Boundary->GetPlayBounds();
	GridGroundBase = Boundary->GetGroundZ();
	GridOrigin = FVector2D(GridBounds.Min.X, GridBounds.Min.Y);
	GridW = FMath::CeilToInt32((GridBounds.Max.X - GridBounds.Min.X) / Cell);
	GridH = FMath::CeilToInt32((GridBounds.Max.Y - GridBounds.Min.Y) / Cell);
	const int32 NumCells = GridW * GridH;
	Walkable.SetNumZeroed(NumCells);
	GroundZ.SetNumZeroed(NumCells);
	TopZ.SetNumZeroed(NumCells);
	LowZ.SetNumZeroed(NumCells);
	SurfaceFree.SetNumZeroed(NumCells);
	FlowCost.Init(MAX_int32, NumCells);
	FlowTouched.Reset();
	HashStart.SetNumZeroed(NumCells + 1);
	FlowTargetCell = INDEX_NONE;
	StepHeight = Settings->MaxStepHeight;
	RaisedCells = 0;
	GridBuildRow = 0;
	GridBuildMs = 0.0;
	GridWalkable = 0;
	return true;
}

void UGSCrowdSubsystem::BuildGridRows(int32 MaxRows)
{
	UWorld* World = GetWorld();
	if (!World || !Settings || GridW <= 0 || GridBuildRow >= GridH)
	{
		return;
	}
	const double StartTime = FPlatformTime::Seconds();
	const float Inflate = Cell * 0.5f + Settings->AgentRadius;
	const float BandMin = Settings->ObstacleCheckMinHeight;
	const float BandMax = FMath::Max(Settings->ObstacleCheckMaxHeight, BandMin + 10.f);
	const FCollisionShape Box = FCollisionShape::MakeBox(FVector(Inflate, Inflate, (BandMax - BandMin) * 0.5f));
	const float MinNormalZ = FMath::Cos(FMath::DegreesToRadians(Settings->MaxSlopeAngle));
	FCollisionObjectQueryParams Solid;
	Solid.AddObjectTypesToQuery(ECC_WorldStatic);
	Solid.AddObjectTypesToQuery(ECC_WorldDynamic);
	const FCollisionObjectQueryParams Floor(ECC_WorldStatic);
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(GSCrowdGrid), false);
	// A surface is free when nothing solid is in the band above it. On a slope the band starts higher by what the slope
	// rises across the box (Prompt 67b), so a ramp doesn't block its own cells.
	auto IsSurfaceFree = [&](const FHitResult& Hit, float CX, float CY) -> bool
	{
		const float Nz = Hit.ImpactNormal.Z;
		if (Nz < MinNormalZ)
		{
			return false;
		}
		const float Rise = FMath::Sqrt(FMath::Max(1.f - Nz * Nz, 0.f)) / FMath::Max(Nz, 0.1f) * Inflate;
		const FVector BoxCenter(CX, CY, Hit.ImpactPoint.Z + Rise + (BandMin + BandMax) * 0.5f);
		return !World->OverlapAnyTestByObjectType(BoxCenter, FQuat::Identity, Solid, Box, Params);
	};
	const int32 EndRow = FMath::Min(GridH, GridBuildRow + FMath::Max(MaxRows, 1));
	for (int32 Y = GridBuildRow; Y < EndRow; ++Y)
	{
		for (int32 X = 0; X < GridW; ++X)
		{
			const int32 Index = CellIndex(X, Y);
			const float CX = GridOrigin.X + (X + 0.5f) * Cell;
			const float CY = GridOrigin.Y + (Y + 0.5f) * Cell;
			// The outer cells touch the boundary walls (their own object type, not in the query): blocked.
			if (CX - Inflate < GridBounds.Min.X || CY - Inflate < GridBounds.Min.Y || CX + Inflate > GridBounds.Max.X || CY + Inflate > GridBounds.Max.Y)
			{
				continue;
			}
			// Prompt 67b: the top surface up to MaxSurfaceHeight (a low roof, a ramp, a car's roof)...
			FHitResult Top;
			if (!World->LineTraceSingleByObjectType(Top, FVector(CX, CY, GridGroundBase + Settings->MaxSurfaceHeight), FVector(CX, CY, GridGroundBase - 500.f), Floor, Params))
			{
				continue;
			}
			TopZ[Index] = Top.ImpactPoint.Z;
			SurfaceFree[Index] |= IsSurfaceFree(Top, CX, CY) ? 1 : 0;
			// ...and the ground as before (traced from 2.5 m): the same surface unless something higher is on top of it.
			if (Top.ImpactPoint.Z <= GridGroundBase + 250.f)
			{
				LowZ[Index] = TopZ[Index];
				SurfaceFree[Index] |= (SurfaceFree[Index] & 1) ? 2 : 0;
			}
			else
			{
				FHitResult Low;
				if (World->LineTraceSingleByObjectType(Low, FVector(CX, CY, GridGroundBase + 250.f), FVector(CX, CY, GridGroundBase - 500.f), Floor, Params))
				{
					LowZ[Index] = Low.ImpactPoint.Z;
					SurfaceFree[Index] |= IsSurfaceFree(Low, CX, CY) ? 2 : 0;
				}
			}
		}
	}
	GridBuildRow = EndRow;
	if (GridBuildRow >= GridH)
	{
		FinishGrid();
	}
	GridBuildMs += (FPlatformTime::Seconds() - StartTime) * 1000.0;
	if (GridBuildRow >= GridH)
	{
		const int32 NumCells = GridW * GridH;
		UE_LOG(LogBanditBaller, Log, TEXT("[crowd] Grid %d x %d (%.0f cm cells, %d cells), %d walkable (%.0f%%), %d of them raised (roofs, ramps), built in %.0f ms"),
			GridW, GridH, Cell, NumCells, GridWalkable, 100.0 * GridWalkable / FMath::Max(NumCells, 1), RaisedCells, GridBuildMs);
	}
}

int32 UGSCrowdSubsystem::LabelComponents(TArray<int32>& Labels) const
{
	const int32 NumCells = Walkable.Num();
	Labels.Init(INDEX_NONE, NumCells);
	TArray<int32> Stack;
	int32 Best = INDEX_NONE;
	int32 BestSize = 0;
	int32 Next = 0;
	for (int32 Seed = 0; Seed < NumCells; ++Seed)
	{
		if (!Walkable[Seed] || Labels[Seed] != INDEX_NONE)
		{
			continue;
		}
		const int32 Label = Next++;
		int32 Size = 0;
		Labels[Seed] = Label;
		Stack.Reset();
		Stack.Add(Seed);
		while (Stack.Num() > 0)
		{
			const int32 C = Stack.Pop(EAllowShrinking::No);
			++Size;
			const int32 X = C % GridW;
			const int32 Y = C / GridW;
			for (int32 n = 0; n < 4; ++n) // straight steps are enough to join a component
			{
				const int32 NX = X + CrowdNeighbourDX[n];
				const int32 NY = Y + CrowdNeighbourDY[n];
				if (NX < 0 || NY < 0 || NX >= GridW || NY >= GridH)
				{
					continue;
				}
				const int32 N = NY * GridW + NX;
				if (Labels[N] == INDEX_NONE && Walkable[N] && FMath::Abs(GroundZ[N] - GroundZ[C]) <= StepHeight)
				{
					Labels[N] = Label;
					Stack.Add(N);
				}
			}
		}
		if (Size > BestSize)
		{
			BestSize = Size;
			Best = Label;
		}
	}
	return Best;
}

void UGSCrowdSubsystem::FinishGrid()
{
	// Prompt 67b: one walkable height per cell. First every free top surface (a roof, a ramp, a car's roof, a planter...).
	const int32 NumCells = Walkable.Num();
	for (int32 i = 0; i < NumCells; ++i)
	{
		const uint8 Free = SurfaceFree[i];
		Walkable[i] = (Free & 3) ? 1 : 0;
		GroundZ[i] = (Free & 1) ? TopZ[i] : LowZ[i];
	}
	// A top that doesn't join the ground by steps (a car's or a planter's roof, a palm, a roof with no ramp) gives way to the
	// ground under it, which is blocked if the thing stands on it (as before Prompt 67b).
	TArray<int32> Labels;
	int32 Main = LabelComponents(Labels);
	bool bChanged = false;
	for (int32 i = 0; i < NumCells; ++i)
	{
		if (Walkable[i] && Labels[i] != Main && (SurfaceFree[i] & 1) && TopZ[i] - LowZ[i] > StepHeight)
		{
			GroundZ[i] = LowZ[i];
			Walkable[i] = (SurfaceFree[i] & 2) ? 1 : 0;
			bChanged = true;
		}
	}
	if (bChanged)
	{
		Main = LabelComponents(Labels);
	}
	// What still doesn't join the ground can't be reached by anyone walking: blocked.
	GridWalkable = 0;
	RaisedCells = 0;
	for (int32 i = 0; i < NumCells; ++i)
	{
		if (Walkable[i] && Labels[i] != Main)
		{
			Walkable[i] = 0;
		}
		if (Walkable[i])
		{
			++GridWalkable;
			RaisedCells += GroundZ[i] > GridGroundBase + StepHeight ? 1 : 0;
		}
	}
	TopZ.Empty();
	LowZ.Empty();
	SurfaceFree.Empty();
}

bool UGSCrowdSubsystem::GetCellHeight(const FVector& Location, float& OutZ) const
{
	int32 X, Y;
	if (!IsGridBuilt() || !CellOf(Location, X, Y) || !IsCellFree(X, Y))
	{
		return false;
	}
	OutZ = GroundZ[CellIndex(X, Y)];
	return true;
}

float UGSCrowdSubsystem::SurfaceZAt(const FVector2D& P, int32 C) const
{
	// Bilinear between the four nearest cell centres, each taken only if a cop could step there from C (so a roof edge
	// never blends with the ground below it); a ramp comes out as a slope instead of 53 cm steps.
	const float Here = GroundZ[C];
	const float FX = (P.X - GridOrigin.X) / Cell - 0.5f;
	const float FY = (P.Y - GridOrigin.Y) / Cell - 0.5f;
	const int32 X0 = FMath::FloorToInt32(FX);
	const int32 Y0 = FMath::FloorToInt32(FY);
	const float TX = FX - X0;
	const float TY = FY - Y0;
	auto ZAt = [&](int32 X, int32 Y) -> float
	{
		if (X < 0 || Y < 0 || X >= GridW || Y >= GridH)
		{
			return Here;
		}
		const int32 N = CellIndex(X, Y);
		return (Walkable[N] && FMath::Abs(GroundZ[N] - Here) <= StepHeight) ? GroundZ[N] : Here;
	};
	const float Z0 = FMath::Lerp(ZAt(X0, Y0), ZAt(X0 + 1, Y0), TX);
	const float Z1 = FMath::Lerp(ZAt(X0, Y0 + 1), ZAt(X0 + 1, Y0 + 1), TX);
	return FMath::Lerp(Z0, Z1, TY);
}

void UGSCrowdSubsystem::RebuildGridForTest()
{
	if (!Settings)
	{
		return;
	}
	BuildGrid();
	FlowTargetCell = INDEX_NONE;
	LastFlowBuildTime = -1000.0;
	bHashValid = false;
}

void UGSCrowdSubsystem::ComputeFlowCostsForTest(const FVector& Target, float RadiusCm, TArray<int32>& OutCosts)
{
	OutCosts.Init(MAX_int32, Walkable.Num());
	int32 X, Y;
	if (!CellOf(Target, X, Y))
	{
		return;
	}
	TArray<int32> Touched;
	ComputeFlow(CellIndex(X, Y), RadiusCm > 0.f ? FMath::CeilToInt32(RadiusCm / Cell) : 0, OutCosts.GetData(), Touched);
}

namespace GSCrowdLocal
{
	UInstancedStaticMeshComponent* CrowdMakeInstances(AActor* Owner, const FName Name, int32 CustomFloats, UStaticMesh* Mesh,
		const TArray<TObjectPtr<UMaterialInterface>>& Materials)
	{
		UInstancedStaticMeshComponent* ISM = NewObject<UInstancedStaticMeshComponent>(Owner, Name, RF_Transient);
		ISM->SetMobility(EComponentMobility::Movable);
		ISM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		ISM->SetCollisionResponseToAllChannels(ECR_Ignore);
		ISM->SetGenerateOverlapEvents(false);
		ISM->SetCanEverAffectNavigation(false);
		ISM->bAffectDistanceFieldLighting = false;
		ISM->bVisibleInRayTracing = false;
		ISM->bReceivesDecals = false;
		ISM->NumCustomDataFloats = CustomFloats;
		ISM->SetRemoveSwap(); // a removed instance is swap-removed (InstanceCop follows it)
		ISM->SetStaticMesh(Mesh);
		for (int32 Slot = 0; Slot < Materials.Num(); ++Slot)
		{
			if (Materials[Slot])
			{
				ISM->SetMaterial(Slot, Materials[Slot]);
			}
		}
		if (Owner->GetRootComponent())
		{
			ISM->SetupAttachment(Owner->GetRootComponent());
		}
		else
		{
			Owner->SetRootComponent(ISM);
		}
		ISM->RegisterComponent();
		return ISM;
	}
}

void UGSCrowdSubsystem::EnsureDrawActor()
{
	UWorld* World = GetWorld();
	if (!DrawActor)
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.ObjectFlags |= RF_Transient;
		SpawnParams.Name = TEXT("GSCrowdInstances");
		SpawnParams.NameMode = FActorSpawnParameters::ESpawnActorNameMode::Requested;
		DrawActor = World->SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity, SpawnParams);
		if (!DrawActor)
		{
			return;
		}
	}
	if (TypeInstances.Num() == Settings->Types.Num())
	{
		return;
	}
	TypeInstances.SetNum(Settings->Types.Num());
	for (int32 T = 0; T < Settings->Types.Num(); ++T)
	{
		if (!TypeInstances[T])
		{
			const FGSCrowdCopType& Type = Settings->Types[T];
			// AnimToTexture auto-play: TimeOffset, PlayRate, StartFrame, EndFrame.
			TypeInstances[T] = CrowdMakeInstances(DrawActor, *FString::Printf(TEXT("CrowdInstances_%s"), *Type.Name.ToString()), 4, Type.Mesh, Type.Materials);
		}
	}
	AppliedShadows = AppliedDraw = -1;
	ApplyLookSettings();
}

void UGSCrowdSubsystem::ApplyLookSettings()
{
	if (TypeInstances.Num() == 0 || !Settings)
	{
		return;
	}
	const int32 ShadowSetting = CVarCrowdShadows.GetValueOnGameThread();
	const int32 Shadows = ShadowSetting < 0 ? (Settings->bCastShadows ? 1 : 0) : (ShadowSetting > 0 ? 1 : 0);
	const int32 Draw = CVarCrowdDraw.GetValueOnGameThread() != 0 ? 1 : 0;
	for (UInstancedStaticMeshComponent* ISM : TypeInstances)
	{
		if (!ISM)
		{
			continue;
		}
		if (Shadows != AppliedShadows)
		{
			ISM->SetCastShadow(Shadows != 0);
		}
		if (Draw != AppliedDraw)
		{
			ISM->SetVisibility(Draw != 0);
		}
	}
	AppliedShadows = Shadows;
	AppliedDraw = Draw;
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
	CopTypes.Reset(Reserve);
	CopRounds.Reset(Reserve);
	TouchDamages.Reset(Reserve);
	AnimStates.Reset(Reserve);
	CopInstance.Reset(Reserve);
	KnockTimes.Reset(Reserve);
	KnockDirs.Reset(Reserve);
	for (TArray<int32>& Map : InstanceCop)
	{
		Map.Reset();
	}
	AliveByRound.Reset();
	NumRoundCops = 0;
	HoldRushers = 0;
	NumDeadPending = 0;
	bHashValid = false;
}

void UGSCrowdSubsystem::AddCop(const FVector& Location, FRandomStream& Stream, int32 TypeIndex, int32 Round, int32 ScaleRoundOverride)
{
	const FGSCrowdCopType* Type = Settings->GetType(TypeIndex);
	if (!Type)
	{
		TypeIndex = 0;
		Type = Settings->GetType(0);
	}
	// Health and touch grow with the round (the difficulty curve, as a full enemy's); round 0 = the newest round's.
	float HealthMultiplier = 1.f;
	float DamageMultiplier = 1.f;
	if (const AGSGameMode* GameMode = GetWorld()->GetAuthGameMode<AGSGameMode>())
	{
		int32 ScaleRound = ScaleRoundOverride > 0 ? ScaleRoundOverride : Round;
		if (ScaleRound <= 0)
		{
			const AGSGameState* GS = GetWorld()->GetGameState<AGSGameState>();
			ScaleRound = GS ? FMath::Max(GS->GetRoundNumber(), 1) : 1;
		}
		HealthMultiplier = GameMode->GetEnemyHealthMultiplier(ScaleRound);
		DamageMultiplier = GameMode->GetEnemyDamageMultiplier(ScaleRound);
	}
	const float Speed = Type->Speed * (1.f + Stream.FRandRange(-Type->SpeedVariance, Type->SpeedVariance));
	Positions.Add(Location);
	Velocities.Add(FVector2D::ZeroVector);
	Speeds.Add(Speed);
	// Face the player to start with.
	const FVector ToPlayer = TargetPlayer.IsValid() && TargetPlayer->GetPawn() ? TargetPlayer->GetPawn()->GetActorLocation() - Location : FVector::ForwardVector;
	const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(ToPlayer.Y, ToPlayer.X));
	Yaws.Add(Yaw);
	const float AnimOffset = Stream.FRandRange(0.f, 2.f);
	AnimOffsets.Add(AnimOffset);
	Healths.Add(Type->Health * HealthMultiplier);
	Dead.Add(0);
	Ids.Add(IdToIndex.Num());
	IdToIndex.Add(Positions.Num() - 1);
	CopTypes.Add(static_cast<uint8>(TypeIndex));
	CopRounds.Add(Round);
	TouchDamages.Add(Type->TouchDamage * DamageMultiplier);
	AnimStates.Add(0);
	CopInstance.Add(INDEX_NONE);
	KnockTimes.Add(-1000.0);
	KnockDirs.Add(FVector2D::ZeroVector);
	AliveByRound.FindOrAdd(Round) += 1;
	HoldRushers += (Round == 0 && TypeIndex == 1) ? 1 : 0;
	NumRoundCops += Round > 0 ? 1 : 0;
	bHashValid = false;

	// Its instance (the type's living ISM), with the run loop.
	const int32 Index = Positions.Num() - 1;
	UInstancedStaticMeshComponent* ISM = TypeInstances.IsValidIndex(TypeIndex) ? TypeInstances[TypeIndex].Get() : nullptr;
	if (ISM && InstanceCop.IsValidIndex(TypeIndex) && ISM->GetInstanceCount() == InstanceCop[TypeIndex].Num())
	{
		const FVector Scale(Type->DrawScale * Type->WidthScale, Type->DrawScale * Type->WidthScale, Type->DrawScale);
		const int32 Instance = ISM->AddInstance(FTransform(FQuat(FVector::UpVector, FMath::DegreesToRadians(Yaw + Settings->MeshYawOffset)), Location, Scale), false);
		InstanceCop[TypeIndex].Add(Index);
		CopInstance[Index] = Instance;
		WriteInstanceAnim(Index);
	}
	else if (ISM)
	{
		RebuildInstances(); // out of step: draw everything again
	}
}

void UGSCrowdSubsystem::WriteInstanceAnim(int32 Index)
{
	const int32 TypeIndex = CopTypes[Index];
	UInstancedStaticMeshComponent* ISM = TypeInstances.IsValidIndex(TypeIndex) ? TypeInstances[TypeIndex].Get() : nullptr;
	const FGSCrowdCopType* Type = Settings ? Settings->GetType(TypeIndex) : nullptr;
	const int32 Instance = CopInstance[Index];
	if (!ISM || !Type || Instance == INDEX_NONE)
	{
		return;
	}
	const bool bAttack = AnimStates[Index] == 1;
	const bool bKnocked = AnimStates[Index] == 2; // Prompt 83: knocked down, the run pose stops
	const float PlayRate = bKnocked ? 0.f : bAttack ? 1.f : Speeds[Index] / FMath::Max(Type->AnimAuthoredSpeed, 1.f);
	const float Data[4] = { AnimOffsets[Index], PlayRate,
		static_cast<float>(bAttack ? Type->AttackStartFrame : Type->RunStartFrame), static_cast<float>(bAttack ? Type->AttackEndFrame : Type->RunEndFrame) };
	ISM->SetCustomData(Instance, MakeArrayView(Data, 4), /*bMarkRenderStateDirty*/ true);
}

bool UGSCrowdSubsystem::FindRoundSpot(const FVector& Center, FRandomStream& Stream, FVector& OutLocation) const
{
	const float RingMin = Settings->RoundSpawnRingMin;
	const float RingMax = FMath::Max(Settings->RoundSpawnRingMax, RingMin + Cell);
	// Off camera first (the first half of the attempts), then anywhere in the ring.
	const APlayerController* PC = TargetPlayer.Get();
	FVector CamLocation = Center;
	FVector CamForward = FVector::ForwardVector;
	float CosHalfFOV = 0.5f;
	if (PC && PC->PlayerCameraManager)
	{
		CamLocation = PC->PlayerCameraManager->GetCameraLocation();
		CamForward = PC->PlayerCameraManager->GetCameraRotation().Vector();
		// A margin past the horizontal half angle so a cop doesn't pop in at the very edge.
		CosHalfFOV = FMath::Cos(FMath::DegreesToRadians(FMath::Min(PC->PlayerCameraManager->GetFOVAngle() * 0.5f + 15.f, 89.f)));
	}
	constexpr int32 Attempts = 24;
	for (int32 Attempt = 0; Attempt < Attempts; ++Attempt)
	{
		const float Angle = Stream.FRandRange(0.f, 2.f * PI);
		const float R = FMath::Sqrt(Stream.FRandRange(FMath::Square(RingMin), FMath::Square(RingMax))); // uniform over the ring's area
		const float JitterX = Stream.FRandRange(-0.3f, 0.3f) * Cell;
		const float JitterY = Stream.FRandRange(-0.3f, 0.3f) * Cell;
		const FVector Candidate = Center + FVector(FMath::Cos(Angle) * R, FMath::Sin(Angle) * R, 0.f);
		int32 X, Y;
		if (!CellOf(Candidate, X, Y) || !IsCellFree(X, Y))
		{
			continue;
		}
		const int32 C = CellIndex(X, Y);
		if (FlowCost[C] == MAX_int32)
		{
			continue; // only where the flow field reaches the player
		}
		const FVector Spot(GridOrigin.X + (X + 0.5f) * Cell + JitterX, GridOrigin.Y + (Y + 0.5f) * Cell + JitterY, GroundZ[C]);
		if (Attempt < Attempts / 2)
		{
			const FVector ToSpot = (Spot + FVector(0.f, 0.f, 90.f) - CamLocation).GetSafeNormal();
			if ((ToSpot | CamForward) > CosHalfFOV)
			{
				continue; // in view: try for one off camera first
			}
		}
		OutLocation = Spot;
		return true;
	}
	return false;
}

int32 UGSCrowdSubsystem::SpawnRoundCops(APlayerController* Player, int32 Round, TConstArrayView<uint8> TypesToSpawn, FRandomStream& Stream)
{
	if (TypesToSpawn.Num() == 0 || !EnsureReady(Player))
	{
		return 0;
	}
	GSFrameProfile::FScope Scope(GSFrameProfile::EBucket::Placement);
	const FVector Center = Player->GetPawn()->GetActorLocation();
	int32 Placed = 0;
	for (const uint8 Type : TypesToSpawn)
	{
		FVector Spot;
		if (!FindRoundSpot(Center, Stream, Spot))
		{
			break;
		}
		AddCop(Spot, Stream, Type, Round);
		++Placed;
	}
	PlacedThisFrame += Placed;
	return Placed;
}

int32 UGSCrowdSubsystem::SpawnCopsOfType(APlayerController* Player, int32 Type, int32 Count)
{
	if (Count <= 0 || !EnsureReady(Player) || !Settings->GetType(Type))
	{
		return 0;
	}
	FRandomStream Stream = UGSRunRandom::MakeRoundStream(this, CrowdStreamSalt + 31 * Type + Count + CopsKilled);
	TArray<uint8> Types;
	Types.Init(static_cast<uint8>(Type), FMath::Min(Count, Settings->MaxCops));
	const int32 Placed = SpawnRoundCops(Player, 0, Types, Stream);
	UE_LOG(LogBanditBaller, Log, TEXT("[crowd] %d light %s placed %.0f-%.0f m around the player (no round)."), Placed,
		*Settings->Types[Type].Name.ToString(), Settings->RoundSpawnRingMin / 100.f, Settings->RoundSpawnRingMax / 100.f);
	return Placed;
}

void UGSCrowdSubsystem::SetHold(APlayerController* Player, int32 Count, int32 Round)
{
	Count = FMath::Max(Count, 0);
	Round = FMath::Max(Round, 1);
	UWorld* World = GetWorld();
	const double Now = World ? World->GetTimeSeconds() : 0.0;
	if (Count == 0)
	{
		HoldCount = 0;
		const int32 Removed = RemoveCopsWhere([this](int32 i) { return CopRounds[i] == 0; });
		CompactDead(Now);
		UE_LOG(LogBanditBaller, Log, TEXT("[crowd] gs.Crowd.Hold 0: off, %d held light cops removed."), Removed);
		return;
	}
	if (!Prepare(Player))
	{
		return;
	}
	Count = FMath::Min(Count, Settings->MaxCops);
	int32 Removed = 0;
	if (HoldCount > 0 && Round != HoldRound)
	{
		// Another round: every held cop is replaced, so the whole crowd has that round's health and touch.
		Removed = RemoveCopsWhere([this](int32 i) { return CopRounds[i] == 0; });
	}
	else
	{
		// Fewer: remove the extra ones, keeping the mix (no pay).
		int32 Extra = GetAliveInRound(0) - Count;
		for (int32 i = Positions.Num() - 1; i >= 0 && Extra > 0; --i)
		{
			if (Dead[i] || CopRounds[i] != 0)
			{
				continue;
			}
			const int32 Held = GetAliveInRound(0);
			const bool bTooManyRushers = HoldRushers > Settings->HoldRusherShare * (Held - 1);
			if ((CopTypes[i] == 1) == bTooManyRushers)
			{
				Dead[i] = 2;
				CountCopGone(i);
				++NumDeadPending;
				++Removed;
				--Extra;
			}
		}
		for (int32 i = Positions.Num() - 1; i >= 0 && Extra > 0; --i)
		{
			if (!Dead[i] && CopRounds[i] == 0)
			{
				Dead[i] = 2;
				CountCopGone(i);
				++NumDeadPending;
				++Removed;
				--Extra;
			}
		}
		bHashValid = false;
	}
	CompactDead(Now);
	if (HoldCount == 0)
	{
		HoldStream = UGSRunRandom::MakeRoundStream(this, CrowdStreamSalt + 6109);
		HoldPlaced = 0;
	}
	HoldCount = Count;
	HoldRound = Round;
	HoldPlayer = Player;
	UpdateHold();
	UE_LOG(LogBanditBaller, Log, TEXT("[crowd] gs.Crowd.Hold %d %d: holding %d light cops (%.0f%% Rushers) at round %d's health and touch, %.0f-%.0f m out; %d removed, %d alive now."),
		Count, Round, Count, Settings->HoldRusherShare * 100.f, Round, Settings->RoundSpawnRingMin / 100.f, Settings->RoundSpawnRingMax / 100.f,
		Removed, GetAliveInRound(0));
}

void UGSCrowdSubsystem::UpdateHold()
{
	APlayerController* Player = HoldPlayer.Get();
	if (HoldCount <= 0 || !Player || !Player->GetPawn() || !Settings || !IsGridBuilt() || FlowCost.Num() != Walkable.Num())
	{
		return;
	}
	const int32 Deficit = HoldCount - GetAliveInRound(0);
	if (Deficit <= 0)
	{
		return;
	}
	GSFrameProfile::FScope Scope(GSFrameProfile::EBucket::Placement);
	const FVector Center = Player->GetPawn()->GetActorLocation();
	const int32 Budget = FMath::Min(Deficit, Settings->HoldMaxPlacementsPerFrame);
	const bool bHasRusher = Settings->GetType(1) != nullptr;
	for (int32 n = 0; n < Budget; ++n)
	{
		FVector Spot;
		if (!FindRoundSpot(Center, HoldStream, Spot))
		{
			break;
		}
		const int32 Held = GetAliveInRound(0);
		const int32 Type = (bHasRusher && HoldRushers < Settings->HoldRusherShare * (Held + 1)) ? 1 : 0;
		AddCop(Spot, HoldStream, Type, 0, HoldRound);
		++HoldPlaced;
		++PlacedThisFrame;
	}
}

int32 UGSCrowdSubsystem::RemoveCopsWhere(TFunctionRef<bool(int32 Index)> Pred)
{
	int32 Removed = 0;
	for (int32 i = 0; i < Positions.Num(); ++i)
	{
		if (!Dead[i] && Pred(i))
		{
			Dead[i] = 2; // removed: no kill, no fall
			CountCopGone(i);
			++NumDeadPending;
			++Removed;
		}
	}
	bHashValid = false; // they leave the arrays at the next tick (CompactDead); until then queries skip them
	return Removed;
}

int32 UGSCrowdSubsystem::RemoveCopsOfRound(int32 Round)
{
	return RemoveCopsWhere([this, Round](int32 i) { return Round < 0 ? CopRounds[i] > 0 : CopRounds[i] == Round; });
}

void UGSCrowdSubsystem::CountCopGone(int32 Index)
{
	const int32 Round = CopRounds[Index];
	if (int32* N = AliveByRound.Find(Round))
	{
		*N = FMath::Max(*N - 1, 0);
	}
	NumRoundCops -= Round > 0 ? 1 : 0;
	HoldRushers -= (Round == 0 && CopTypes[Index] == 1) ? 1 : 0;
}

int32 UGSCrowdSubsystem::SpawnCrowd(APlayerController* Player, int32 Count)
{
	HoldCount = 0; // gs.Crowd.Test replaces the round-less cops: the hold (Prompt 61i) is off
	if (Count <= 0)
	{
		const int32 Removed = RemoveCopsWhere([this](int32 i) { return CopRounds[i] == 0; });
		CompactDead(GetWorld()->GetTimeSeconds()); // gone at once (debug; nothing else is iterating the cops here)
		UE_LOG(LogBanditBaller, Log, TEXT("[crowd] gs.Crowd.Test 0: %d round-less light cops removed."), Removed);
		return 0;
	}
	if (!Prepare(Player))
	{
		return 0;
	}
	RemoveCopsWhere([this](int32 i) { return CopRounds[i] == 0; });
	CompactDead(GetWorld()->GetTimeSeconds());
	Count = FMath::Min(Count, Settings->MaxCops);
	FRandomStream Stream = UGSRunRandom::MakeRoundStream(this, CrowdStreamSalt + Count);
	const FVector Center = Player->GetPawn()->GetActorLocation();

	TArray<uint8> Used;
	Used.SetNumZeroed(Walkable.Num());
	const int32 MaxAttempts = Count * 30;
	int32 Attempts = 0;
	int32 Placed = 0;
	while (Placed < Count && Attempts++ < MaxAttempts)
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
		AddCop(Location, Stream, 0, 0);
		++Placed;
	}
	UE_LOG(LogBanditBaller, Log, TEXT("[crowd] gs.Crowd.Test %d: %d light cops placed %.0f-%.0f m around the player (%d attempts)."),
		Count, Placed, Settings->SpawnRingMin / 100.f, Settings->SpawnRingMax / 100.f, Attempts);
	return Placed;
}

int32 UGSCrowdSubsystem::SpawnCrowdAt(APlayerController* Player, const TArray<FVector>& Locations, int32 Type)
{
	if (!Prepare(Player))
	{
		return 0;
	}
	RemoveCopsWhere([this](int32 i) { return CopRounds[i] == 0; });
	CompactDead(GetWorld()->GetTimeSeconds());
	FRandomStream Stream = UGSRunRandom::MakeRoundStream(this, CrowdStreamSalt);
	int32 Placed = 0;
	for (const FVector& Location : Locations)
	{
		int32 X, Y;
		if (CellOf(Location, X, Y) && IsCellFree(X, Y))
		{
			AddCop(FVector(Location.X, Location.Y, GroundZ[CellIndex(X, Y)]), Stream, Type, 0);
			++Placed;
		}
	}
	return Placed;
}

void UGSCrowdSubsystem::ClearCrowd()
{
	HoldCount = 0; // a new run turns gs.Crowd.Hold off
	ResetCrowdArrays(0);
	InstanceTransforms.Reset();
	for (UInstancedStaticMeshComponent* ISM : TypeInstances)
	{
		if (ISM)
		{
			ISM->ClearInstances();
		}
	}
	Dying.Reset();
	for (UInstancedStaticMeshComponent* ISM : TypeDyingInstances)
	{
		if (ISM)
		{
			ISM->ClearInstances();
		}
	}
	AreaStack.Reset();
	CirclePlayer.Reset();
}

void UGSCrowdSubsystem::RebuildInstances()
{
	if (!Settings)
	{
		return;
	}
	InstanceCop.SetNum(Settings->Types.Num());
	for (int32 T = 0; T < TypeInstances.Num(); ++T)
	{
		UInstancedStaticMeshComponent* ISM = TypeInstances[T];
		if (!ISM)
		{
			continue;
		}
		ISM->ClearInstances();
		InstanceCop[T].Reset();
		const FGSCrowdCopType& Type = Settings->Types[T];
		const FVector Scale(Type.DrawScale * Type.WidthScale, Type.DrawScale * Type.WidthScale, Type.DrawScale);
		InstanceTransforms.Reset();
		for (int32 i = 0; i < Positions.Num(); ++i)
		{
			if (CopTypes[i] == T && !Dead[i])
			{
				CopInstance[i] = InstanceCop[T].Num();
				InstanceCop[T].Add(i);
				InstanceTransforms.Add(FTransform(FQuat(FVector::UpVector, FMath::DegreesToRadians(Yaws[i] + Settings->MeshYawOffset)), Positions[i], Scale));
			}
		}
		const int32 Num = InstanceTransforms.Num();
		if (Num == 0)
		{
			continue;
		}
		ISM->SetNumCustomDataFloats(4);
		ISM->AddInstances(InstanceTransforms, /*bShouldReturnIndices*/ false, /*bWorldSpace*/ false, /*bUpdateNavigation*/ false);
		TArray<float> Custom;
		Custom.SetNumUninitialized(Num * 4);
		const float AuthoredSpeed = FMath::Max(Type.AnimAuthoredSpeed, 1.f);
		for (int32 k = 0; k < Num; ++k)
		{
			const int32 i = InstanceCop[T][k];
			const bool bAttack = AnimStates[i] != 0;
			Custom[k * 4 + 0] = AnimOffsets[i];
			Custom[k * 4 + 1] = bAttack ? 1.f : Speeds[i] / AuthoredSpeed;
			Custom[k * 4 + 2] = static_cast<float>(bAttack ? Type.AttackStartFrame : Type.RunStartFrame);
			Custom[k * 4 + 3] = static_cast<float>(bAttack ? Type.AttackEndFrame : Type.RunEndFrame);
		}
		ISM->SetCustomData(0, Num - 1, Custom, /*bMarkRenderStateDirty*/ true);
	}
	for (int32 i = 0; i < Positions.Num(); ++i)
	{
		if (Dead[i])
		{
			CopInstance[i] = INDEX_NONE;
		}
	}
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
	const uint64 Start = FPlatformTime::Cycles64();
	// Prompt 67b: only the cells the last rebuild set hold a cost, so only they are reset (not the whole grid).
	int32* Cost = FlowCost.GetData();
	for (const int32 C : FlowTouched)
	{
		Cost[C] = MAX_int32;
	}
	FlowTouched.Reset();
	const float Radius = Settings ? Settings->FlowFieldRadius : 0.f;
	ComputeFlow(TargetCell, Radius > 0.f ? FMath::CeilToInt32(Radius / Cell) : 0, Cost, FlowTouched);
	FlowTargetCell = TargetCell;
	++FlowRebuilds;
	LastFlowBuildMs = ToMs(FPlatformTime::Cycles64() - Start);
}

void UGSCrowdSubsystem::ComputeFlow(int32 TargetCell, int32 RadiusCells, int32* Cost, TArray<int32>& Touched)
{
	for (TArray<int32>& Bucket : BucketQueue)
	{
		Bucket.Reset();
	}
	const int32 TX = TargetCell % GridW;
	const int32 TY = TargetCell / GridW;
	const int32 RadiusSq = RadiusCells > 0 ? RadiusCells * RadiusCells : MAX_int32;
	// The bounding box of the radius (whole grid without one): cells outside it are never looked at.
	const int32 MinX = RadiusCells > 0 ? FMath::Max(TX - RadiusCells, 0) : 0;
	const int32 MaxX = RadiusCells > 0 ? FMath::Min(TX + RadiusCells, GridW - 1) : GridW - 1;
	const int32 MinY = RadiusCells > 0 ? FMath::Max(TY - RadiusCells, 0) : 0;
	const int32 MaxY = RadiusCells > 0 ? FMath::Min(TY + RadiusCells, GridH - 1) : GridH - 1;

	// Dial's algorithm: integer edge costs of at most 14, so 16 rotating buckets hold every pending cost.
	Cost[TargetCell] = 0;
	Touched.Add(TargetCell);
	BucketQueue[0].Add(TargetCell);
	int32 Pending = 1;
	const uint8* Free = Walkable.GetData();
	const float* Z = GroundZ.GetData();
	const float Step = StepHeight;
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
			// The player on something a cop can't stand on (a car, a planter): the crowd still gathers round it, at any height.
			const bool bAnyHeight = !Free[C];
			const float ZC = Z[C];
			for (int32 n = 0; n < 8; ++n)
			{
				const int32 NX = X + CrowdNeighbourDX[n];
				const int32 NY = Y + CrowdNeighbourDY[n];
				if (NX < MinX || NY < MinY || NX > MaxX || NY > MaxY)
				{
					continue;
				}
				if (RadiusCells > 0 && (NX - TX) * (NX - TX) + (NY - TY) * (NY - TY) > RadiusSq)
				{
					continue; // Prompt 67b: outside the radius
				}
				const int32 N = NY * GridW + NX;
				if (!Free[N] || (!bAnyHeight && FMath::Abs(Z[N] - ZC) > Step))
				{
					continue; // blocked, or a step up or down a cop can't take (a roof edge): the ramp is the way
				}
				// No corner cutting: a diagonal step needs both straight neighbours free (and within a step).
				if (n >= 4)
				{
					const int32 A = Y * GridW + NX;
					const int32 B = NY * GridW + X;
					if (!Free[A] || !Free[B] || (!bAnyHeight && (FMath::Abs(Z[A] - ZC) > Step || FMath::Abs(Z[B] - ZC) > Step)))
					{
						continue;
					}
				}
				const int32 NewCost = Current + CrowdNeighbourCost[n];
				if (NewCost < Cost[N])
				{
					if (Cost[N] == MAX_int32)
					{
						Touched.Add(N);
					}
					Cost[N] = NewCost;
					BucketQueue[NewCost & 15].Add(N);
					++Pending;
				}
			}
		}
		Bucket.Reset();
	}
}

FVector2D UGSCrowdSubsystem::FlowDirection(int32 X, int32 Y) const
{
	const int32 HereCell = CellIndex(X, Y);
	const int32 Here = FlowCost[HereCell];
	if (Here == 0 || Here == MAX_int32)
	{
		return FVector2D::ZeroVector;
	}
	int32 Best = Here;
	int32 BestN = -1;
	FVector2D Sum = FVector2D::ZeroVector;
	for (int32 n = 0; n < 8; ++n)
	{
		const int32 NX = X + CrowdNeighbourDX[n];
		const int32 NY = Y + CrowdNeighbourDY[n];
		if (NX < 0 || NY < 0 || NX >= GridW || NY >= GridH)
		{
			continue;
		}
		if (n >= 4 && (FlowCost[CellIndex(NX, Y)] == MAX_int32 || FlowCost[CellIndex(X, NY)] == MAX_int32
			|| !CanStep(HereCell, CellIndex(NX, Y)) || !CanStep(HereCell, CellIndex(X, NY))))
		{
			continue;
		}
		if (!CanStep(HereCell, CellIndex(NX, NY)) && FlowCost[CellIndex(NX, NY)] != 0)
		{
			continue; // Prompt 67b: never toward a cell up or down a wall (the player's own cell excepted: a car, a planter)
		}
		const int32 C = FlowCost[CellIndex(NX, NY)];
		if (C < Here)
		{
			// Prompt 67b (spread): a blend of every lower neighbour, weighted by how much lower it is per cm, instead of
			// the single cheapest one: the field then points in any direction, not only the 8 cell steps, so cops from
			// one area don't all lock onto the same chain of cells.
			const float Drop = float(Here - C) / float(CrowdNeighbourCost[n]);
			Sum += FVector2D(CrowdNeighbourDX[n], CrowdNeighbourDY[n]).GetSafeNormal() * (Drop * Drop);
		}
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
	// The blend only while it stays within 45 degrees of the best step: on a ridge (two equal ways round a building) the
	// two ways cancel and what is left can point straight at the wall, where a cop would stand still.
	const FVector2D BestDir = FVector2D(CrowdNeighbourDX[BestN], CrowdNeighbourDY[BestN]).GetSafeNormal();
	const FVector2D Blend = Sum.GetSafeNormal();
	return (Blend | BestDir) >= 0.7071f ? Blend : BestDir;
}

bool UGSCrowdSubsystem::IsGridLineClear(const FVector& From, const FVector2D& To) const
{
	// Prompt 67b (spread): a walk along the grid cells the line crosses (Amanatides-Woo), each free and reachable from the
	// last by a step (no walls, no roof edges); a diagonal crossing also needs one of its two side cells free.
	int32 X, Y, EX, EY;
	if (!CellOf(From, X, Y) || !CellOf(FVector(To.X, To.Y, 0.f), EX, EY))
	{
		return false;
	}
	const FVector2D A((From.X - GridOrigin.X) / Cell, (From.Y - GridOrigin.Y) / Cell);
	const FVector2D B((To.X - GridOrigin.X) / Cell, (To.Y - GridOrigin.Y) / Cell);
	const FVector2D D = B - A;
	const int32 SX = D.X > 0.f ? 1 : -1;
	const int32 SY = D.Y > 0.f ? 1 : -1;
	const float TDX = FMath::Abs(D.X) > KINDA_SMALL_NUMBER ? FMath::Abs(1.f / D.X) : BIG_NUMBER;
	const float TDY = FMath::Abs(D.Y) > KINDA_SMALL_NUMBER ? FMath::Abs(1.f / D.Y) : BIG_NUMBER;
	float TX = FMath::Abs(D.X) > KINDA_SMALL_NUMBER ? ((SX > 0 ? (X + 1 - A.X) : (A.X - X)) * TDX) : BIG_NUMBER;
	float TY = FMath::Abs(D.Y) > KINDA_SMALL_NUMBER ? ((SY > 0 ? (Y + 1 - A.Y) : (A.Y - Y)) * TDY) : BIG_NUMBER;
	int32 Prev = CellIndex(X, Y);
	for (int32 Guard = 0; Guard < 4 * (GridW + GridH) && (X != EX || Y != EY); ++Guard)
	{
		if (FMath::IsNearlyEqual(TX, TY, 1e-4f))
		{
			// Through a corner: one of the side cells must be passable too.
			const bool bSideX = IsCellFree(X + SX, Y) && CanStep(Prev, CellIndex(X + SX, Y));
			const bool bSideY = IsCellFree(X, Y + SY) && CanStep(Prev, CellIndex(X, Y + SY));
			if (!bSideX && !bSideY)
			{
				return false;
			}
			X += SX; Y += SY; TX += TDX; TY += TDY;
		}
		else if (TX < TY)
		{
			X += SX; TX += TDX;
		}
		else
		{
			Y += SY; TY += TDY;
		}
		if (X < 0 || Y < 0 || X >= GridW || Y >= GridH || !IsCellFree(X, Y))
		{
			return false;
		}
		const int32 Here = CellIndex(X, Y);
		if (!CanStep(Prev, Here))
		{
			return false;
		}
		Prev = Here;
	}
	return true;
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
	// Prompt 67b: a cop on another level than the player (under a roof edge) follows the field instead of the player.
	const float FeetZ = PlayerFeetZ;
	const float SameLevel = Settings->SameLevelHeight;

	// 1) Desired velocity from the flow field (movement).
	uint64 T0 = FPlatformTime::Cycles64();
	Corrections.SetNumUninitialized(Num);
	TArray<FVector2D>& Desired = Corrections; // desired velocity; the separation pass replaces it with this step's velocity
	TArray<FVector2D>& Push = PushScratch;   // separation push
	Push.SetNumUninitialized(Num);
	// Prompt 67b (spread): straight lines and flank offsets (see the settings).
	const float LineRange = Settings->DirectLineRange;
	const float FlankSpread = Settings->FlankSpread;
	const float FlankFade = FMath::Max(Settings->FlankFadeDistance, 1.f);
	const float Sidestep = Settings->SidestepStrength;
	const uint32 CheckEvery = uint32(FMath::Clamp(FMath::RoundToInt(Settings->DirectLineCheckInterval / Dt), 1, 60));
	++LineCheckFrame;
	ClearLine.SetNumZeroed(Num);
	for (int32 i = 0; i < Num; ++i)
	{
		const FVector2D P(Positions[i].X, Positions[i].Y);
		const FVector2D ToPlayer = Player2 - P;
		const float Dist = ToPlayer.Size();
		const bool bSameLevel = FMath::Abs(Positions[i].Z - FeetZ) <= SameLevel;
		FVector2D Dir = FVector2D::ZeroVector;
		if (Dead[i] || IsKnockedAt(i, SimNow) || (Dist < StopDist && bSameLevel)) // Prompt 83: a knocked-down cop lies still
		{
			Dir = FVector2D::ZeroVector;
		}
		else if (Dist < CrowdDirectSteerDistance && bSameLevel)
		{
			Dir = ToPlayer / Dist;
		}
		else
		{
			// Prompt 67b (spread): the cop's own aim point beside the player (its fixed share of FlankSpread, fading in
			// close); straight at it while the grid line there is clear, else the flow field.
			FVector2D Aim = Player2;
			if (Dist > KINDA_SMALL_NUMBER && FlankSpread > 0.f)
			{
				const float Fade = FMath::Clamp((Dist - CrowdDirectSteerDistance) / FlankFade, 0.f, 1.f);
				Aim += FVector2D(-ToPlayer.Y, ToPlayer.X) / Dist * (CrowdFlankShare(Ids[i]) * FlankSpread * Fade);
			}
			if (Dist <= LineRange)
			{
				if (((uint32(i) + LineCheckFrame) % CheckEvery) == 0)
				{
					ClearLine[i] = IsGridLineClear(Positions[i], Aim) ? 1 : 0;
				}
			}
			else
			{
				ClearLine[i] = 0;
			}
			if (ClearLine[i])
			{
				Dir = (Aim - P).GetSafeNormal();
			}
			else
			{
				int32 X, Y;
				if (CellOf(Positions[i], X, Y))
				{
					Dir = FlowDirection(X, Y);
				}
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
		if (Dead[i] || IsKnockedAt(i, SimNow))
		{
			// A dead cop stops where it fell (it is removed next tick); a knocked-down one lies still, unpushed (Prompt 83).
			Desired[i] = FVector2D::ZeroVector;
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
		const float Side = CrowdFlankShare(Ids[i]) >= 0.f ? 1.f : -1.f;
		FVector2D SideAdd = FVector2D::ZeroVector;
		FVector2D CloseAway[12];
		int32 NumClose = 0;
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
						// Prompt 67b (spread): and step to its own side round it (added after this loop, below), so a
						// crowd flows round itself instead of queueing behind the cop in front.
						SideAdd += FVector2D(-Away.Y, Away.X) * (Side * Into * Sidestep);
					}
					if (NumClose < int32(UE_ARRAY_COUNT(CloseAway)))
					{
						CloseAway[NumClose++] = Away;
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
		if (PlayerDist < KeepAway && FMath::Abs(Positions[i].Z - FeetZ) <= SameLevel)
		{
			const FVector2D Away = PlayerDist > KINDA_SMALL_NUMBER ? FromPlayer / PlayerDist : FVector2D(1.f, 0.f);
			Correction += Away * (KeepAway - PlayerDist);
			const float Into = -FVector2D::DotProduct(V, Away);
			if (Into > 0.f)
			{
				V += Away * Into;
			}
		}
		if (!SideAdd.IsNearlyZero())
		{
			// The sidestep may not walk into any close cop either (one more pass over the ones already found).
			V += SideAdd;
			for (int32 k = 0; k < NumClose; ++k)
			{
				const float Into = -FVector2D::DotProduct(V, CloseAway[k]);
				if (Into > 0.f)
				{
					V += CloseAway[k] * Into;
				}
			}
		}
		if (V.SizeSquared() > FMath::Square(Speeds[i]))
		{
			V = V.GetSafeNormal() * Speeds[i]; // a sidestep never makes a cop faster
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

	// 3) Move: step with the constrained velocity, never into a blocked cell or up or down a wall (Prompt 67b), the surface's
	// height, facing.
	bool bTouching = false;
	for (int32 i = 0; i < Num; ++i)
	{
		FVector2D& Vel = Velocities[i];
		Vel = Desired[i];

		const FVector& Old = Positions[i];
		const FVector2D Step = Vel * Dt + Push[i];
		int32 OX, OY;
		const bool bOldInGrid = CellOf(Old, OX, OY);
		const int32 OldCell = bOldInGrid ? CellIndex(OX, OY) : INDEX_NONE;
		// A cell a cop may move into from where it is (free; within a step of its own cell's height).
		auto CanEnter = [this, OldCell](int32 X, int32 Y) -> bool
		{
			return IsCellFree(X, Y) && (OldCell == INDEX_NONE || CanStep(OldCell, CellIndex(X, Y)));
		};
		FVector2D NewP(Old.X + Step.X, Old.Y + Step.Y);
		int32 NX, NY;
		const bool bInGrid = CellOf(FVector(NewP.X, NewP.Y, 0.f), NX, NY);
		if (!bInGrid || !CanEnter(NX, NY))
		{
			// Slide: keep whichever axis stays on free ground.
			int32 AX, AY, BX, BY;
			const bool bXOk = CellOf(FVector(NewP.X, Old.Y, 0.f), AX, AY) && CanEnter(AX, AY);
			const bool bYOk = CellOf(FVector(Old.X, NewP.Y, 0.f), BX, BY) && CanEnter(BX, BY);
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
		const float Z = (NX >= 0 && NY >= 0 && NX < GridW && NY < GridH) ? SurfaceZAt(NewP, CellIndex(NX, NY)) : Old.Z;
		Positions[i] = FVector(NewP.X, NewP.Y, Z);

		const FVector2D ToPlayer = Player2 - NewP;
		const float PlayerDistSq = ToPlayer.SizeSquared();
		if (!Dead[i] && !IsKnockedAt(i, SimNow) && PlayerDistSq <= TouchSq && FMath::Abs(Z - FeetZ) <= SameLevel) // Prompt 67b: on the player's level only; Prompt 83: not while down
		{
			bTouching = true;
			if (PlayerDistSq < NearestTouchDistSq)
			{
				NearestTouchDistSq = PlayerDistSq; // one hit for the crowd: the nearest touching cop's damage
				NearestTouchDamage = TouchDamages[i];
					NearestTouchIndex = i;
			}
		}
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

void UGSCrowdSubsystem::UpdateInstances(const FVector& PlayerLocation)
{
	const int32 Num = Positions.Num();
	if (Num == 0 || !Settings)
	{
		return;
	}
	bool bInStep = InstanceCop.Num() == TypeInstances.Num();
	for (int32 T = 0; T < TypeInstances.Num() && bInStep; ++T)
	{
		bInStep = TypeInstances[T] && TypeInstances[T]->GetInstanceCount() == InstanceCop[T].Num();
	}
	if (!bInStep)
	{
		RebuildInstances();
		return;
	}
	// The attack loop within reach of the player (nearly still), the run otherwise; a little hysteresis so it doesn't flicker.
	const FVector2D Player2(PlayerLocation.X, PlayerLocation.Y);
	const float EnterSq = FMath::Square(Settings->AttackLoopDistance);
	const float LeaveSq = FMath::Square(Settings->AttackLoopDistance * 1.3f);
	for (int32 i = 0; i < Num; ++i)
	{
		if (Dead[i])
		{
			continue;
		}
		// Prompt 67b: on another level (under the player's roof) it's never within reach.
		const float DistSq = FMath::Abs(Positions[i].Z - PlayerFeetZ) <= Settings->SameLevelHeight
			? FVector2D::DistSquared(Player2, FVector2D(Positions[i].X, Positions[i].Y)) : MAX_flt;
		const float SpeedSq = Velocities[i].SizeSquared();
		const uint8 Was = AnimStates[i] == 2 ? 0 : AnimStates[i];
		uint8 Want = Was ? (DistSq <= LeaveSq && SpeedSq < FMath::Square(250.f) ? 1 : 0) : (DistSq <= EnterSq && SpeedSq < FMath::Square(150.f) ? 1 : 0);
		Want = IsKnockedAt(i, SimNow) ? 2 : Want; // Prompt 83: knocked down, the pose stops
		if (Want != AnimStates[i])
		{
			AnimStates[i] = Want;
			WriteInstanceAnim(i);
		}
	}
	const float YawOffset = Settings->MeshYawOffset;
	for (int32 T = 0; T < TypeInstances.Num(); ++T)
	{
		const TArray<int32>& Map = InstanceCop[T];
		if (Map.Num() == 0)
		{
			continue;
		}
		const FGSCrowdCopType& Type = Settings->Types[T];
		const FVector Scale(Type.DrawScale * Type.WidthScale, Type.DrawScale * Type.WidthScale, Type.DrawScale);
		InstanceTransforms.SetNum(Map.Num(), EAllowShrinking::No);
		const float KnockTime = Settings->KnockDownTime;
		for (int32 k = 0; k < Map.Num(); ++k)
		{
			const int32 i = Map[k];
			const FQuat Yaw(FVector::UpVector, FMath::DegreesToRadians(Yaws[i] + YawOffset));
			const float KnockAge = static_cast<float>(SimNow - KnockTimes[i]);
			if (KnockAge >= 0.f && KnockAge < KnockTime)
			{
				// Prompt 83: knocked down: it tips over about its feet away from the player, lies, then stands up again (no bake).
				const float Fall = FMath::Clamp(KnockAge / Settings->KnockFallTime, 0.f, 1.f);
				const float Rise = FMath::Clamp((KnockTime - KnockAge) / Settings->KnockRiseTime, 0.f, 1.f);
				const float Alpha = FMath::Min(1.f - FMath::Square(1.f - Fall), Rise);
				const FVector TipAxis = (FVector::UpVector ^ FVector(KnockDirs[i], 0.f)).GetSafeNormal();
				const FQuat Tip = TipAxis.IsNearlyZero() ? FQuat::Identity : FQuat(TipAxis, FMath::DegreesToRadians(Settings->KnockTipAngle) * Alpha);
				InstanceTransforms[k] = FTransform(Tip * Yaw, Positions[i], Scale);
			}
			else
			{
				InstanceTransforms[k] = FTransform(Yaw, Positions[i], Scale);
			}
		}
		TypeInstances[T]->BatchUpdateInstancesTransforms(0, InstanceTransforms, /*bWorldSpace*/ false, /*bMarkRenderStateDirty*/ true, /*bTeleport*/ false);
	}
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
		Spec.Data->SetSetByCallerMagnitude(GSGameplayTags::Data_Damage, NearestTouchDamage);
		TouchHitCopId = GetCopId(NearestTouchIndex); // Prompt 78: Spiked Jacket answers the cop that landed it
		ASC->ApplyGameplayEffectSpecToSelf(*Spec.Data);
		TouchHitCopId = INDEX_NONE;
	}
	LastTouchTime = Now;
	LastTouchDamage = NearestTouchDamage;
	++TouchHits;
}

void UGSCrowdSubsystem::RelocateLeftBehind(const FVector& PlayerLocation, double Now)
{
	if (Now - LastLeftBehindCheck < Settings->LeftBehindCheckInterval)
	{
		return;
	}
	LastLeftBehindCheck = Now;
	const FVector2D Player2(PlayerLocation.X, PlayerLocation.Y);
	const float FarSq = FMath::Square(Settings->LeftBehindDistance);
	const bool bHaveField = FlowTargetCell != INDEX_NONE && FlowCost.Num() == Walkable.Num();
	for (int32 i = 0; i < Positions.Num(); ++i)
	{
		if (Dead[i])
		{
			continue;
		}
		bool bLeftBehind = FVector2D::DistSquared(Player2, FVector2D(Positions[i].X, Positions[i].Y)) > FarSq;
		if (!bLeftBehind && bHaveField)
		{
			// Prompt 67b: a cell the flow field doesn't reach (past its radius, or cut off) holds no direction: left behind too.
			int32 X, Y;
			bLeftBehind = !CellOf(Positions[i], X, Y) || FlowCost[CellIndex(X, Y)] == MAX_int32;
		}
		if (!bLeftBehind)
		{
			continue;
		}
		// Left behind: a fresh spot by the spawn rule; its health, type and round stay.
		FVector Spot;
		if (FindRoundSpot(PlayerLocation, RelocateStream, Spot))
		{
			Positions[i] = Spot;
			Velocities[i] = FVector2D::ZeroVector;
			const FVector ToPlayer = PlayerLocation - Spot;
			Yaws[i] = FMath::RadiansToDegrees(FMath::Atan2(ToPlayer.Y, ToPlayer.X));
			bHashValid = false;
			++Relocations;
		}
	}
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
	if (GridW > 0 && GridBuildRow < GridH)
	{
		BuildGridRows(8); // about 3-4 ms a frame in the town
	}
	ApplyLookSettings();
	CompactDead(World->GetTimeSeconds()); // cops killed since the last tick leave the living arrays and start falling

	if (!World->IsPaused() && HoldCount > 0)
	{
		UpdateHold(); // gs.Crowd.Hold: replace the cops that died (Prompt 61i)
	}
	double CrowdMs = 0.0;
	APlayerController* PC = TargetPlayer.Get();
	const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	NearestTouchDistSq = MAX_flt;
	NearestTouchDamage = 0.f;
	NearestTouchIndex = INDEX_NONE;
	if (Pawn)
	{
		// Prompt 67b: the player's feet, for the same-level checks (touch, steering, stopping).
		PlayerFeetZ = Pawn->GetActorLocation().Z - Pawn->GetSimpleCollisionHalfHeight();
	}
	SimNow = World->GetTimeSeconds();
	if (!World->IsPaused() && Pawn && Settings && IsGridBuilt()) // specials are trampled with no guards about too
	{
		// Prompt 83: before the step and the touches, so the cops trampled now neither move nor land a touch hit this frame.
		UpdateTrample(SimNow, Pawn);
	}
	if (!World->IsPaused() && Pawn && Positions.Num() > 0 && Settings && IsGridBuilt() && bFrozenForTest)
	{
		// Tests: the cops stay where they were placed; touching and the touch damage go on.
		const FVector2D Player2(Pawn->GetActorLocation().X, Pawn->GetActorLocation().Y);
		const float TouchSq = FMath::Square(Settings->TouchRange);
		bAnyTouching = false;
		for (int32 i = 0; i < Positions.Num(); ++i)
		{
			const float DistSq = FVector2D::DistSquared(Player2, FVector2D(Positions[i].X, Positions[i].Y));
			if (!Dead[i] && !IsKnockedAt(i, SimNow) && DistSq <= TouchSq && FMath::Abs(Positions[i].Z - PlayerFeetZ) <= Settings->SameLevelHeight)
			{
				bAnyTouching = true;
				if (DistSq < NearestTouchDistSq)
				{
					NearestTouchDistSq = DistSq;
					NearestTouchDamage = TouchDamages[i];
					NearestTouchIndex = i;
				}
			}
		}
		ApplyTouchDamage(World->GetTimeSeconds());
		UpdateInstances(Pawn->GetActorLocation());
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
				RebuildFlowField(TargetCell);
				LastFlowMs = LastFlowBuildMs;
				LastFlowBuildTime = Now;
				bFlowRebuiltThisFrame = true;
			}
		}
		RelocateLeftBehind(PlayerLocation, Now);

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
		UpdateInstances(PlayerLocation);
		LastInstancesMs = ToMs(FPlatformTime::Cycles64() - I0);
		CrowdMs = ToMs(FPlatformTime::Cycles64() - Begin);
	}
	if (!World->IsPaused())
	{
		UpdateRunCircle(DeltaTime);
		UpdateRunRoute();
		UpdateDying(World->GetTimeSeconds());
		// Prompt 61i: hold the view on the crowd for measuring (recoil would otherwise tip it to the sky).
		const float KeepLookPitch = GSCrowdLocal::CVarCrowdKeepLook.GetValueOnGameThread();
		// Pitch only: around a standing player the crowd's centre is almost on the player, so turning to it every frame
		// would spin the view (RunCircle and gs.Crowd.Look still set the yaw).
		if (APlayerController* LookPlayer = KeepLookPitch != 0.f ? TargetPlayer.Get() : nullptr)
		{
			LookPlayer->SetControlRotation(FRotator(KeepLookPitch, LookPlayer->GetControlRotation().Yaw, 0.f));
		}
	}
	if (bSampling)
	{
		SampleStatsFrame(CrowdMs);
	}
}

// ---------------------------------------------------------------------------
// Combat (Prompt 61g)
// ---------------------------------------------------------------------------

float UGSCrowdSubsystem::GetHitRadius(int32 Type) const
{
	return TypeRadius.IsValidIndex(Type) ? TypeRadius[Type] : (Settings && Settings->GetType(Type) ? Settings->GetType(Type)->HitRadius : 29.f);
}

float UGSCrowdSubsystem::GetHitHalfHeight(int32 Type) const
{
	return TypeHalfHeight.IsValidIndex(Type) ? TypeHalfHeight[Type] : 77.f;
}

float UGSCrowdSubsystem::CopHalfHeightAt(int32 Index) const
{
	return GetHitHalfHeight(CopTypes[Index]);
}

float UGSCrowdSubsystem::CopRadiusAt(int32 Index) const
{
	return GetHitRadius(CopTypes[Index]);
}

float UGSCrowdSubsystem::GetCopHalfHeight(int32 Id) const
{
	const int32 Index = GetCopIndex(Id);
	return Index != INDEX_NONE ? CopHalfHeightAt(Index) : GetHitHalfHeight(0);
}

int32 UGSCrowdSubsystem::GetCopRound(int32 Id) const
{
	const int32 Index = GetCopIndex(Id);
	return Index != INDEX_NONE ? CopRounds[Index] : INDEX_NONE;
}

int32 UGSCrowdSubsystem::GetCopType(int32 Id) const
{
	const int32 Index = GetCopIndex(Id);
	return Index != INDEX_NONE ? CopTypes[Index] : INDEX_NONE;
}

float UGSCrowdSubsystem::GetCopTouchDamage(int32 Id) const
{
	const int32 Index = GetCopIndex(Id);
	return Index != INDEX_NONE ? TouchDamages[Index] : 0.f;
}

int32 UGSCrowdSubsystem::GetCopAnimState(int32 Id) const
{
	const int32 Index = GetCopIndex(Id);
	return Index != INDEX_NONE ? AnimStates[Index] : 0;
}

bool UGSCrowdSubsystem::SetCopLocationForTest(int32 Id, const FVector& Location)
{
	const int32 Index = GetCopIndex(Id);
	if (Index == INDEX_NONE || Dead[Index])
	{
		return false;
	}
	Positions[Index] = Location;
	Velocities[Index] = FVector2D::ZeroVector;
	bHashValid = false;
	return true;
}

int32 UGSCrowdSubsystem::GetNumCopsOfType(int32 Type) const
{
	int32 Num = 0;
	for (int32 i = 0; i < Positions.Num(); ++i)
	{
		Num += (!Dead[i] && CopTypes[i] == Type) ? 1 : 0;
	}
	return Num;
}

UInstancedStaticMeshComponent* UGSCrowdSubsystem::GetInstances(int32 Type) const
{
	return TypeInstances.IsValidIndex(Type) ? TypeInstances[Type].Get() : nullptr;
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
	GSFrameProfile::FQueryScope QueryScope; // Prompt 61i: crowd query time per weapon (gs.Crowd.Stats)
	if (!IsGridBuilt() || GetNumCops() == 0)
	{
		return false;
	}
	EnsureHash();
	const FVector Delta = End - Start;
	const float Length = Delta.Size();
	const FVector Dir = Length > KINDA_SMALL_NUMBER ? Delta / Length : FVector::ForwardVector;
	const float Inflate = FMath::Max(Radius, 0.f);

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
					const float CapsuleRadius = CopRadiusAt(j);
					const float AxisTopZ = FMath::Max(CopHalfHeightAt(j) * 2.f - CapsuleRadius, CapsuleRadius);
					const float Hit = CrowdRayCapsule(Start, Dir, Positions[j] + FVector(0.f, 0.f, CapsuleRadius), Positions[j] + FVector(0.f, 0.f, AxisTopZ), CapsuleRadius + Inflate);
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
	GSFrameProfile::FQueryScope QueryScope; // Prompt 61i: crowd query time per weapon (gs.Crowd.Stats)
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
	GSFrameProfile::FQueryScope QueryScope; // Prompt 61i: crowd query time per weapon (gs.Crowd.Stats)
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
	GSFrameProfile::FQueryScope QueryScope; // Prompt 61i: crowd query time per weapon (gs.Crowd.Stats)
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
	// Prompt 82, Momentum: the attacker's speed over running speed at this moment, as for a full enemy (UGSAttributeSet).
	const float Amount = Hit.Amount * GSCombat::GetMomentumMultiplier(SourceASC);
	const float Before = Healths[Index];
	Healths[Index] = FMath::Max(Before - Amount, 0.f);
	const float Applied = Before - Healths[Index]; // health actually removed (no overkill), as for a full enemy
	const bool bKilled = Healths[Index] <= 0.f;
	const FVector Center(Positions[Index].X, Positions[Index].Y, CopsCenterZ(Index));
	++CrowdHits;

	UWorld* World = GetWorld();
	if (AGSGameMode* GameMode = World ? World->GetAuthGameMode<AGSGameMode>() : nullptr)
	{
		GameMode->HandleCrowdDamage(Applied, GSDamageSource::FromTags(FGameplayTagContainer(Hit.SourceTag)), SourceASC ? SourceASC->GetOwnerActor() : nullptr, CopRounds[Index]);
	}

	// The damage number shows the hit's amount, as a full enemy's does. Inside an area attack the plain hits add up to one
	// number; critical hits always show their own.
	if (AreaStack.Num() > 0 && Hit.CritLevel == 0)
	{
		FAreaHit& Area = AreaStack.Last();
		Area.Total += Amount;
		Area.Source = Hit.SourceASC;
	}
	else if (AGSPlayerController* PC = CrowdHitController(SourceASC))
	{
		const FVector NumberAt = Hit.Location.IsSet() ? Hit.Location.GetValue() : Center + FVector(0.f, 0.f, CopHalfHeightAt(Index) * 0.6f);
		PC->NotifyCrowdDamage(NumberAt, Amount, Hit.CritLevel, bKilled, /*bHitMarker*/ AreaStack.Num() == 0);
	}

	if (bKilled)
	{
		const FGSKillSourceScope KillSource(World, GSDamageSource::FromTags(FGameplayTagContainer(Hit.SourceTag))); // Prompt 89: the run log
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
	CountCopGone(Index);
	const FVector Center(Positions[Index].X, Positions[Index].Y, CopsCenterZ(Index));
	UWorld* World = GetWorld();
	if (AGSGameMode* GameMode = World ? World->GetAuthGameMode<AGSGameMode>() : nullptr)
	{
		GSFrameProfile::FScope Scope(GSFrameProfile::EBucket::KillPath);
		GameMode->HandleCrowdKill(Center, Killer, CopRounds[Index], CopTypes[Index]);
	}
}

void UGSCrowdSubsystem::CompactDead(double Now)
{
	if (NumDeadPending <= 0)
	{
		return;
	}
	const FVector PlayerLocation = TargetPlayer.IsValid() && TargetPlayer->GetPawn() ? TargetPlayer->GetPawn()->GetActorLocation() : FVector::ZeroVector;
	bool bRebuild = false;
	for (int32 i = Positions.Num() - 1; i >= 0; --i)
	{
		if (!Dead[i])
		{
			continue;
		}
		const int32 TypeIndex = CopTypes[i];
		if (Dead[i] == 1)
		{
			// Killed: it falls over and fades (a removed cop just goes).
			FDyingCop& Cop = Dying.AddDefaulted_GetRef();
			Cop.Location = Positions[i];
			Cop.Yaw = Yaws[i];
			Cop.AnimOffset = AnimOffsets[i];
			Cop.DeathTime = Now;
			Cop.Type = static_cast<uint8>(TypeIndex);
			const FVector2D Away = FVector2D(Positions[i].X - PlayerLocation.X, Positions[i].Y - PlayerLocation.Y).GetSafeNormal();
			Cop.FallDirection = Away.IsNearlyZero() ? FVector2D(-FMath::Cos(FMath::DegreesToRadians(Yaws[i])), -FMath::Sin(FMath::DegreesToRadians(Yaws[i]))) : Away;
		}

		// Its instance: swap-removed in its type's instances (the last instance moves into its slot).
		const int32 Instance = CopInstance[i];
		UInstancedStaticMeshComponent* ISM = TypeInstances.IsValidIndex(TypeIndex) ? TypeInstances[TypeIndex].Get() : nullptr;
		if (ISM && Instance != INDEX_NONE && InstanceCop.IsValidIndex(TypeIndex) && InstanceCop[TypeIndex].IsValidIndex(Instance)
			&& ISM->GetInstanceCount() == InstanceCop[TypeIndex].Num())
		{
			TArray<int32>& Map = InstanceCop[TypeIndex];
			ISM->RemoveInstance(Instance);
			const int32 Last = Map.Num() - 1;
			if (Instance != Last)
			{
				Map[Instance] = Map[Last];
				CopInstance[Map[Instance]] = Instance;
			}
			Map.RemoveAt(Last, EAllowShrinking::No);
		}
		else
		{
			bRebuild = true;
		}

		// The cop itself: the last cop moves into its slot.
		const int32 LastCop = Positions.Num() - 1;
		IdToIndex[Ids[i]] = INDEX_NONE;
		Positions.RemoveAtSwap(i, EAllowShrinking::No);
		Velocities.RemoveAtSwap(i, EAllowShrinking::No);
		Speeds.RemoveAtSwap(i, EAllowShrinking::No);
		Yaws.RemoveAtSwap(i, EAllowShrinking::No);
		AnimOffsets.RemoveAtSwap(i, EAllowShrinking::No);
		Healths.RemoveAtSwap(i, EAllowShrinking::No);
		Dead.RemoveAtSwap(i, EAllowShrinking::No);
		Ids.RemoveAtSwap(i, EAllowShrinking::No);
		CopTypes.RemoveAtSwap(i, EAllowShrinking::No);
		CopRounds.RemoveAtSwap(i, EAllowShrinking::No);
		TouchDamages.RemoveAtSwap(i, EAllowShrinking::No);
		AnimStates.RemoveAtSwap(i, EAllowShrinking::No);
		CopInstance.RemoveAtSwap(i, EAllowShrinking::No);
		KnockTimes.RemoveAtSwap(i, EAllowShrinking::No);
		KnockDirs.RemoveAtSwap(i, EAllowShrinking::No);
		if (i < LastCop)
		{
			IdToIndex[Ids[i]] = i; // the last cop moved into this slot
			const int32 MovedInstance = CopInstance[i];
			if (MovedInstance != INDEX_NONE && InstanceCop.IsValidIndex(CopTypes[i]) && InstanceCop[CopTypes[i]].IsValidIndex(MovedInstance))
			{
				InstanceCop[CopTypes[i]][MovedInstance] = i;
			}
		}
	}
	NumDeadPending = 0;
	bHashValid = false;
	if (bRebuild)
	{
		RebuildInstances();
	}
}

void UGSCrowdSubsystem::EnsureDyingActor()
{
	if (!Settings || TypeDyingInstances.Num() == Settings->Types.Num())
	{
		return;
	}
	if (!DyingActor)
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.ObjectFlags |= RF_Transient;
		DyingActor = GetWorld()->SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity, SpawnParams);
		if (!DyingActor)
		{
			return;
		}
	}
	TypeDyingInstances.SetNum(Settings->Types.Num());
	for (int32 T = 0; T < Settings->Types.Num(); ++T)
	{
		if (!TypeDyingInstances[T])
		{
			const FGSCrowdCopType& Type = Settings->Types[T];
			// The auto-play four, then the fade (0 = solid, 1 = gone).
			TypeDyingInstances[T] = CrowdMakeInstances(DyingActor, *FString::Printf(TEXT("CrowdDying_%s"), *Type.Name.ToString()), 5, Type.Mesh,
				Type.DyingMaterials.Num() > 0 ? Type.DyingMaterials : Type.Materials);
			TypeDyingInstances[T]->SetCastShadow(Settings->bCastShadows);
		}
	}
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
		if (Before > 0)
		{
			for (UInstancedStaticMeshComponent* ISM : TypeDyingInstances)
			{
				if (ISM)
				{
					ISM->ClearInstances();
				}
			}
		}
		return;
	}
	EnsureDyingActor();
	// A handful of cops at a time: rebuilt every frame (transforms and the fade), per type.
	TArray<FTransform> Transforms;
	TArray<float> Custom;
	for (int32 T = 0; T < TypeDyingInstances.Num(); ++T)
	{
		UInstancedStaticMeshComponent* ISM = TypeDyingInstances[T];
		if (!ISM)
		{
			continue;
		}
		const FGSCrowdCopType& Type = Settings->Types[T];
		const FVector Scale(Type.DrawScale * Type.WidthScale, Type.DrawScale * Type.WidthScale, Type.DrawScale);
		Transforms.Reset();
		Custom.Reset();
		for (const FDyingCop& Cop : Dying)
		{
			if (Cop.Type != T)
			{
				continue;
			}
			const float Age = static_cast<float>(Now - Cop.DeathTime);
			// Tip over about the feet, away from the player, easing out; then fade and sink a little.
			const float FallAlpha = FMath::Clamp(Age / FallTime, 0.f, 1.f);
			const float Tip = FMath::DegreesToRadians(88.f) * (1.f - FMath::Square(1.f - FallAlpha));
			const float Fade = FMath::Clamp((Age - FallTime) / FMath::Max(FadeTime - FallTime, 0.01f), 0.f, 1.f);
			const FVector FallDir(Cop.FallDirection, 0.f);
			const FQuat Yaw(FVector::UpVector, FMath::DegreesToRadians(Cop.Yaw + Settings->MeshYawOffset));
			const FQuat TipQuat((FVector::UpVector ^ FallDir).GetSafeNormal(), Tip);
			Transforms.Add(FTransform(TipQuat * Yaw, Cop.Location - FVector(0.f, 0.f, 25.f * Fade), Scale));
			Custom.Add(Cop.AnimOffset);
			Custom.Add(0.f); // the pose stops
			Custom.Add(static_cast<float>(Type.RunStartFrame));
			Custom.Add(static_cast<float>(Type.RunEndFrame));
			Custom.Add(Fade);
		}
		ISM->ClearInstances();
		if (Transforms.Num() == 0)
		{
			continue;
		}
		ISM->SetNumCustomDataFloats(5);
		ISM->AddInstances(Transforms, false, false, false);
		ISM->SetCustomData(0, Transforms.Num() - 1, Custom, true);
	}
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

void UGSCrowdSubsystem::StartRunRoute(APlayerController* Player, const TArray<FVector2D>& Points, float Seconds)
{
	if (!Player || !Player->GetPawn() || Points.Num() < 2 || Seconds <= 0.f)
	{
		RoutePlayer.Reset();
		return;
	}
	RoutePlayer = Player;
	RoutePoints = Points;
	RouteIndex = 0;
	RouteEndTime = GetWorld()->GetTimeSeconds() + Seconds;
	UE_LOG(LogBanditBaller, Log, TEXT("[crowd] gs.Crowd.RunRoute: %d points, %.0f s."), Points.Num(), Seconds);
}

void UGSCrowdSubsystem::UpdateRunRoute()
{
	APlayerController* PC = RoutePlayer.Get();
	APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	if (!Pawn || GetWorld()->GetTimeSeconds() >= RouteEndTime || RoutePoints.Num() < 2)
	{
		RoutePlayer.Reset();
		return;
	}
	const FVector2D Here(Pawn->GetActorLocation().X, Pawn->GetActorLocation().Y);
	if (FVector2D::Distance(Here, RoutePoints[RouteIndex]) < 200.f)
	{
		RouteIndex = (RouteIndex + 1) % RoutePoints.Num();
	}
	const FVector2D Dir = (RoutePoints[RouteIndex] - Here).GetSafeNormal();
	Pawn->AddMovementInput(FVector(Dir.X, Dir.Y, 0.f), 1.f);
	// The camera turns with the run (gs.Crowd.KeepLook holds the pitch).
	const FRotator Control = PC->GetControlRotation();
	const float TargetYaw = FMath::RadiansToDegrees(FMath::Atan2(Dir.Y, Dir.X));
	PC->SetControlRotation(FRotator(Control.Pitch, FMath::FixedTurn(Control.Yaw, TargetYaw, 240.f * GetWorld()->GetDeltaSeconds()), 0.f));
}

// ---------------------------------------------------------------------------
// Stats
// ---------------------------------------------------------------------------

int32 UGSCrowdSubsystem::GetNumInstances() const
{
	int32 Num = 0;
	for (const UInstancedStaticMeshComponent* ISM : TypeInstances)
	{
		Num += ISM ? ISM->GetInstanceCount() : 0;
	}
	return Num;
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
	TSet<UTexture*> Seen;
	for (UInstancedStaticMeshComponent* Instances : TypeInstances)
	{
		if (!Instances)
		{
			continue;
		}
		// Instance data (transforms, custom data) on the component and its render copy.
		Bytes += Instances->GetResourceSizeBytes(EResourceSizeMode::EstimatedTotal);
		// The mesh and the VAT textures its materials read.
		if (const UStaticMesh* Mesh = Instances->GetStaticMesh())
		{
			Bytes += const_cast<UStaticMesh*>(Mesh)->GetResourceSizeBytes(EResourceSizeMode::EstimatedTotal);
		}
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
	// Prompt 61i: the combat numbers.
	SampleKillsAtStart = CopsKilled;
	SampleHitsAtStart = CrowdHits;
	KillsAtLastFrame = CopsKilled;
	SumSpecials = SumCashPiles = SumXPPiles = SumNumbers = SumEffects = SumQueryOther = 0.0;
	LastEffects = 0;
	SumBucket.Init(0.0, static_cast<int32>(GSFrameProfile::EBucket::Count));
	SumBucketQuery.Init(0.0, static_cast<int32>(GSFrameProfile::EBucket::Count));
	NextTimelineAt = 0.0;
	TimelineText.Reset();
	SlowFrames.Reset();
	bGCSinceLastFrame = false;
	if (!PostGCHandle.IsValid())
	{
		PostGCHandle = FCoreUObjectDelegates::GetPostGarbageCollect().AddUObject(this, &UGSCrowdSubsystem::HandlePostGarbageCollect);
	}
	GSFrameProfile::SetEnabled(true);
	PlacedThisFrame = 0;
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

	// Prompt 61i: what else is alive, and where the game thread went this frame.
	UWorld* World = GetWorld();
	const AGSGameMode* GameMode = World ? World->GetAuthGameMode<AGSGameMode>() : nullptr;
	const UGSWaveDirector* Director = GameMode ? GameMode->GetWaveDirector() : nullptr;
	const int32 Specials = Director ? Director->GetAlive() : 0;
	SumSpecials += Specials;
	if (const UGSCashPickupSubsystem* Pickups = World ? World->GetSubsystem<UGSCashPickupSubsystem>() : nullptr)
	{
		SumCashPiles += Pickups->GetNumActiveOfKind(EGSPickupKind::Cash);
		SumXPPiles += Pickups->GetNumActiveOfKind(EGSPickupKind::XP);
	}
	const AGSPlayerController* GSPC = Cast<AGSPlayerController>(TargetPlayer.Get());
	if (const UGSHUDWidget* HUD = GSPC ? GSPC->GetGSHUD() : nullptr)
	{
		SumNumbers += HUD->GetActiveCrowdDamageNumbers();
	}
	if ((InViewCounter % 10) == 1)
	{
		int32 Effects = 0;
		for (TObjectIterator<UNiagaraComponent> It; It; ++It)
		{
			if (It->GetWorld() == World && It->IsActive())
			{
				++Effects;
			}
		}
		LastEffects = Effects;
	}
	SumEffects += LastEffects;

	const GSFrameProfile::FFrame Profile = GSFrameProfile::TakeFrame();
	FString FrameBuckets;
	for (int32 b = 0; b < static_cast<int32>(GSFrameProfile::EBucket::Count); ++b)
	{
		const double Ms = ToMs(Profile.Total[b]);
		const double QueryMs = ToMs(Profile.Query[b]);
		SumBucket[b] += Ms;
		SumBucketQuery[b] += QueryMs;
		if (Ms >= 0.5)
		{
			FrameBuckets += FString::Printf(TEXT("%s%s %.1f (q %.1f)"), FrameBuckets.IsEmpty() ? TEXT("") : TEXT(", "),
				GSFrameProfile::GetBucketName(static_cast<GSFrameProfile::EBucket>(b)), Ms, QueryMs);
		}
	}
	SumQueryOther += ToMs(Profile.QueryOther);

	const double Elapsed = FPlatformTime::Seconds() - SampleStart;
	if (Elapsed >= NextTimelineAt)
	{
		TimelineText += FString::Printf(TEXT("%s%.0f s %d / %d"), TimelineText.IsEmpty() ? TEXT("") : TEXT(", "), Elapsed, GetNumCops(), Specials);
		NextTimelineAt += 5.0;
	}

	// The slow frames: every one over 33 ms, and the slowest others (at most 10 kept besides those).
	const double FrameMs = SampleFrame.Last();
	FSlowFrame Slow;
	Slow.At = Elapsed;
	Slow.Frame = FrameMs;
	Slow.Game = SampleGame.Last();
	Slow.Render = SampleRender.Last();
	Slow.GPU = SampleGPU.Last();
	Slow.Crowd = CrowdMs;
	Slow.Flow = LastFlowMs;
	Slow.bFlowRebuilt = bFlowRebuiltThisFrame;
	Slow.bGC = bGCSinceLastFrame;
	Slow.Kills = CopsKilled - KillsAtLastFrame;
	Slow.Placed = PlacedThisFrame;
	Slow.Alive = GetNumCops();
	Slow.Buckets = FrameBuckets;
	int32 Others = 0;
	int32 Fastest = INDEX_NONE;
	for (int32 i = 0; i < SlowFrames.Num(); ++i)
	{
		if (SlowFrames[i].Frame <= 33.0)
		{
			++Others;
			if (Fastest == INDEX_NONE || SlowFrames[i].Frame < SlowFrames[Fastest].Frame)
			{
				Fastest = i;
			}
		}
	}
	if (FrameMs > 33.0 || Others < 10)
	{
		SlowFrames.Add(Slow);
	}
	else if (Fastest != INDEX_NONE && FrameMs > SlowFrames[Fastest].Frame)
	{
		SlowFrames[Fastest] = Slow;
	}
	KillsAtLastFrame = CopsKilled;
	PlacedThisFrame = 0;
	bGCSinceLastFrame = false;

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
	W.FlowPerRebuild = (FlowRebuilds - SampleRebuildsAtStart) > 0 ? SumFlow / (FlowRebuilds - SampleRebuildsAtStart) : 0.0;
	W.AliveAvg = SumAlive / N;
	W.InViewAvg = SumInView / N;
	W.MemoryBytes = GetMemoryBytes();

	// Prompt 61i: the combat numbers.
	GSFrameProfile::SetEnabled(false);
	const double Secs = FMath::Max(W.Seconds, 0.001);
	W.KillsPerSecond = (CopsKilled - SampleKillsAtStart) / Secs;
	W.HitsPerSecond = (CrowdHits - SampleHitsAtStart) / Secs;
	W.SpecialsAvg = SumSpecials / N;
	W.CashPilesAvg = SumCashPiles / N;
	W.XPPilesAvg = SumXPPiles / N;
	W.NumbersAvg = SumNumbers / N;
	W.EffectsAvg = SumEffects / N;
	W.BucketMs.SetNum(SumBucket.Num());
	W.BucketQueryMs.SetNum(SumBucketQuery.Num());
	for (int32 b = 0; b < SumBucket.Num(); ++b)
	{
		W.BucketMs[b] = SumBucket[b] / N;
		W.BucketQueryMs[b] = SumBucketQuery[b] / N;
	}
	W.QueryOtherMs = SumQueryOther / N;
	W.ProcessMemoryBytes = static_cast<int64>(FPlatformMemory::GetStats().UsedPhysical);
	W.Timeline = TimelineText;
	SlowFrames.Sort([](const FSlowFrame& A, const FSlowFrame& B) { return A.Frame > B.Frame; });
	for (const FSlowFrame& Slow : SlowFrames)
	{
		W.FramesOver33 += Slow.Frame > 33.0 ? 1 : 0;
		W.SlowFrames += FString::Printf(TEXT("\n    %s%.1f ms at %.1f s: game %.1f, render %.1f, GPU %.1f | crowd step %.1f (flow %.1f%s) | %d kills, %d placed, %d alive%s%s%s"),
			Slow.Frame > 33.0 ? TEXT("OVER 33: ") : TEXT(""), Slow.Frame, Slow.At, Slow.Game, Slow.Render, Slow.GPU, Slow.Crowd, Slow.Flow,
			Slow.bFlowRebuilt ? TEXT(", rebuilt") : TEXT(""), Slow.Kills, Slow.Placed, Slow.Alive, Slow.bGC ? TEXT(" | garbage collection") : TEXT(""),
			Slow.Buckets.IsEmpty() ? TEXT("") : TEXT(" | "), *Slow.Buckets);
	}
	UE_LOG(LogBanditBaller, Log, TEXT("[crowd] gs.Crowd.Stats: %s | shadows %s, drawn %s\n%s"), *W.ToString(),
		AppliedShadows > 0 ? TEXT("on") : TEXT("off"), AppliedDraw != 0 ? TEXT("yes") : TEXT("no"), *W.DescribeCombat());
}

// ---------------------------------------------------------------------------
// Settings (Prompt 61h)
// ---------------------------------------------------------------------------

UGSCrowdSettings::UGSCrowdSettings()
{
	// Light cops a round sends: 50 in round 1, 500 in 10, 1,500 in 20, 3,000 from 30 on (straight lines between).
	FRichCurve* Curve = CopsByRound.GetRichCurve();
	const float Keys[][2] = { { 1.f, 50.f }, { 10.f, 500.f }, { 20.f, 1500.f }, { 30.f, 3000.f } };
	for (const auto& Key : Keys)
	{
		Curve->SetKeyInterpMode(Curve->AddKey(Key[0], Key[1]), RCIM_Linear);
	}
	Curve->PreInfinityExtrap = RCCE_Constant;
	Curve->PostInfinityExtrap = RCCE_Constant;

	FGSCrowdCopType& BeatCop = Types.AddDefaulted_GetRef();
	BeatCop.Name = TEXT("BeatCop");
	BeatCop.DisplayName = NSLOCTEXT("GSCrowd", "BeatCop", "Bouncer"); // on screen since Prompt 66e (the House)
	BeatCop.Health = 30.f;
	BeatCop.Speed = 520.f;
	BeatCop.SpeedVariance = 0.15f;
	BeatCop.TouchDamage = 12.f;
	BeatCop.DrawScale = 0.85f;
	BeatCop.HitRadius = 29.f;

	FGSCrowdCopType& Rusher = Types.AddDefaulted_GetRef();
	Rusher.Name = TEXT("Rusher");
	Rusher.DisplayName = NSLOCTEXT("GSCrowd", "Rusher", "Runner");
	Rusher.Health = 15.f;
	Rusher.Speed = 780.f;
	Rusher.SpeedVariance = 0.1f;
	Rusher.TouchDamage = 5.f;
	Rusher.MinRound = 4;
	Rusher.RoundShareMin = 0.2f;
	Rusher.RoundShareMax = 0.3f;
	Rusher.DrawScale = 0.8f;
	Rusher.WidthScale = 0.85f;
	Rusher.HitRadius = 24.f;
}

int32 UGSCrowdSettings::GetCopsForRound(int32 Round) const
{
	if (Round <= 0)
	{
		return 0;
	}
	const FRichCurve* Curve = CopsByRound.GetRichCurveConst();
	return Curve && Curve->GetNumKeys() > 0 ? FMath::Max(FMath::RoundToInt32(Curve->Eval(static_cast<float>(Round))), 0) : 0;
}

int32 UGSCrowdSettings::GetCopsForRound(int32 Round, float StakesBonus) const
{
	const int32 Base = GetCopsForRound(Round);
	return StakesBonus > 0.f ? FMath::Max(FMath::RoundToInt32(Base * (1.f + StakesBonus)), 0) : Base;
}

int32 UGSCrowdSettings::FindType(FName Name) const
{
	for (int32 T = 0; T < Types.Num(); ++T)
	{
		if (Types[T].Name.IsEqual(Name, ENameCase::IgnoreCase))
		{
			return T;
		}
	}
	return INDEX_NONE;
}

int32 UGSCrowdSettings::FindTypeBySpawnName(const FString& SpawnName) const
{
	const FString Wanted = SpawnName.TrimStartAndEnd().Replace(TEXT(" "), TEXT(""));
	for (int32 T = 0; T < Types.Num(); ++T)
	{
		if (!Wanted.IsEmpty() && Types[T].DisplayName.ToString().Replace(TEXT(" "), TEXT("")).Equals(Wanted, ESearchCase::IgnoreCase))
		{
			return T;
		}
	}
	return INDEX_NONE;
}

float UGSCrowdSubsystem::GetCopSpeed(int32 Id) const
{
	const int32 Index = GetCopIndex(Id);
	return Index != INDEX_NONE ? Speeds[Index] : 0.f;
}

void UGSCrowdSubsystem::PrepareForRun(const UGSCrowdSettings* InSettings)
{
	if (!InSettings || InSettings->Types.Num() == 0)
	{
		return;
	}
	if (Settings != InSettings)
	{
		ClearCrowd();
		Settings = InSettings;
		GridW = GridH = 0;
		for (UInstancedStaticMeshComponent* ISM : TypeInstances)
		{
			if (ISM)
			{
				ISM->DestroyComponent();
			}
		}
		for (UInstancedStaticMeshComponent* ISM : TypeDyingInstances)
		{
			if (ISM)
			{
				ISM->DestroyComponent();
			}
		}
		TypeInstances.Reset();
		TypeDyingInstances.Reset();
	}
	if (GridW <= 0)
	{
		BeginGridBuild(); // the tick builds it a few rows a frame (no long frame at the run's start)
	}
	EnsureDrawActor(); // the types' instanced meshes too
	EnsureDyingActor();
}

// ---------------------------------------------------------------------------
// Trample (Prompt 83, the Trample item)
// ---------------------------------------------------------------------------

bool UGSCrowdSubsystem::IsKnockedAt(int32 Index, double Now) const
{
	return Settings && KnockTimes.IsValidIndex(Index) && Now - KnockTimes[Index] < Settings->KnockDownTime;
}

bool UGSCrowdSubsystem::IsCopKnockedDown(int32 Id) const
{
	const int32 Index = GetCopIndex(Id);
	return Index != INDEX_NONE && !Dead[Index] && IsKnockedAt(Index, SimNow);
}

void UGSCrowdSubsystem::UpdateTrample(double Now, const APawn* Pawn)
{
	// Below the speed (or without the item) this is all it costs: an attribute and a velocity.
	UAbilitySystemComponent* ASC = Pawn ? UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Pawn) : nullptr;
	const FGameplayAttribute TrampleAttribute = UGSAttributeSet::GetTrampleAttribute();
	if (!ASC || !Settings || !ASC->HasAttributeSetForAttribute(TrampleAttribute))
	{
		return;
	}
	const float PerHit = ASC->GetNumericAttribute(TrampleAttribute);
	const float RunSpeed = ASC->GetNumericAttribute(UGSAttributeSet::GetMoveSpeedAttribute());
	if (PerHit <= 0.f || Pawn->GetVelocity().Size2D() < Settings->TrampleSpeedScale * RunSpeed || ASC->HasMatchingGameplayTag(GSGameplayTags::State_Dead))
	{
		return;
	}
	UWorld* World = GetWorld();
	const AGSGameMode* GameMode = World ? World->GetAuthGameMode<AGSGameMode>() : nullptr;
	const UGSCombatSettings* Combat = GameMode ? GameMode->GetCombatSettings() : nullptr;
	if (!Combat || !Combat->BlastDamageEffect)
	{
		return;
	}

	// The light guards in reach: the spatial hash, on the player's level, not down or trampled lately.
	const FVector Center = Pawn->GetActorLocation();
	const FVector2D P(Center.X, Center.Y);
	const float Radius = Settings->TrampleRadius;
	const float RadiusSq = Radius * Radius;
	TrampleScratch.Reset();
	EnsureHash();
	ForEachCopInBox(P - FVector2D(Radius, Radius), P + FVector2D(Radius, Radius), [this, &P, RadiusSq, Now](int32 i)
	{
		if (Dead[i] || Now - KnockTimes[i] < Settings->TrampleImmuneTime || FMath::Abs(Positions[i].Z - PlayerFeetZ) > Settings->SameLevelHeight
			|| FVector2D::DistSquared(P, FVector2D(Positions[i].X, Positions[i].Y)) > RadiusSq)
		{
			return;
		}
		TrampleScratch.Add(i);
	});

	// The specials in reach (the same gap from their capsule's edge as a guard's centre); each one once per TrampleImmuneTime.
	TArray<AGSEnemyCharacter*, TInlineAllocator<8>> Specials;
	const float GuardRadius = TypeRadius.Num() > 0 ? TypeRadius[0] : 35.f;
	for (TActorIterator<AGSEnemyCharacter> It(World); It; ++It)
	{
		AGSEnemyCharacter* Enemy = *It;
		if (!IsValid(Enemy) || !Enemy->GetCapsuleComponent())
		{
			continue;
		}
		const float Reach = Radius + FMath::Max(Enemy->GetCapsuleComponent()->GetScaledCapsuleRadius() - GuardRadius, 0.f);
		const FVector L = Enemy->GetActorLocation();
		const double* Last = TrampledEnemyTimes.Find(Enemy);
		if (FVector2D::DistSquared(P, FVector2D(L.X, L.Y)) <= Reach * Reach && FMath::Abs(L.Z - Center.Z) <= Settings->SameLevelHeight
			&& (!Last || Now - *Last >= Settings->TrampleImmuneTime))
		{
			Specials.Add(Enemy);
		}
	}
	if (TrampleScratch.Num() == 0 && Specials.Num() == 0)
	{
		return;
	}

	// Trample x the player's Damage (no crit), through the shared damage path: kills are the player's, Momentum applies
	// where the hit lands, and the guards' numbers add up to one (an area hit).
	FGSTargetHit Hit;
	Hit.SourceASC = ASC;
	Hit.DamageEffect = Combat->BlastDamageEffect;
	Hit.Amount = PerHit * FMath::Max(ASC->GetNumericAttribute(UGSAttributeSet::GetDamageAttribute()), 0.f);
	Hit.SourceTag = GSGameplayTags::Damage_Source_Trample;
	{
		GSTargets::FAreaHitScope Area(World, Center);
		for (const int32 i : TrampleScratch)
		{
			// Knocked down first (it lies still and can't touch from this frame), then the damage (which may kill it).
			KnockTimes[i] = Now;
			const FVector2D Away = FVector2D(Positions[i].X, Positions[i].Y) - P;
			KnockDirs[i] = Away.IsNearlyZero() ? FVector2D(FMath::Cos(FMath::DegreesToRadians(Yaws[i] + 180.f)), FMath::Sin(FMath::DegreesToRadians(Yaws[i] + 180.f))) : Away.GetSafeNormal();
			Velocities[i] = FVector2D::ZeroVector;
			GSTargets::DamageTarget(World, FGSTarget::FromCrowd(Ids[i]), Hit);
		}
	}
	for (AGSEnemyCharacter* Enemy : Specials)
	{
		TrampledEnemyTimes.Add(Enemy, Now);
		GSTargets::DamageTarget(World, FGSTarget::FromEnemy(Enemy), Hit); // damaged, not knocked down
	}
	// Forget specials trampled long ago (the map stays small).
	if (TrampledEnemyTimes.Num() > 32)
	{
		for (auto It = TrampledEnemyTimes.CreateIterator(); It; ++It)
		{
			if (!It.Key().IsValid() || Now - It.Value() >= Settings->TrampleImmuneTime)
			{
				It.RemoveCurrent();
			}
		}
	}
	++TrampleCount;
	TrampledCops += TrampleScratch.Num();
	TrampledSpecials += Specials.Num();
	UE_LOG(LogBanditBaller, Verbose, TEXT("[crowd] trample: %d guards, %d specials, %.0f each"), TrampleScratch.Num(), Specials.Num(), Hit.Amount);
}
