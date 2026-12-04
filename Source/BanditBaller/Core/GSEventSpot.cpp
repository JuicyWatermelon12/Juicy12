// BanditBaller

#include "GSEventSpot.h"
#include "Components/BillboardComponent.h"
#include "DrawDebugHelpers.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"

namespace
{
	TAutoConsoleVariable<int32> CVarShowEventSpots(
		TEXT("gs.Map.ShowEventSpots"), 0,
		TEXT("1 = draw the map's event spots (AGSEventSpot): a 3 m circle, a post and the quarter's name, in its colour."),
		ECVF_Cheat);
}

AGSEventSpot::AGSEventSpot()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;
	SetActorHiddenInGame(true);
	SetCanBeDamaged(false);

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

#if WITH_EDITORONLY_DATA
	Sprite = CreateEditorOnlyDefaultSubobject<UBillboardComponent>(TEXT("Sprite"));
	if (Sprite)
	{
		Sprite->SetupAttachment(Root);
		Sprite->SetRelativeLocation(FVector(0.f, 0.f, 150.f));
		Sprite->bIsScreenSizeScaled = true;
	}
#endif
}

void AGSEventSpot::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
#if ENABLE_DRAW_DEBUG
	if (CVarShowEventSpots.GetValueOnGameThread())
	{
		const FColor Color = GetQuarterDebugColor(Quarter);
		const FVector L = GetActorLocation();
		DrawDebugCircle(GetWorld(), L + FVector(0.f, 0.f, 10.f), 300.f, 32, Color, false, -1.f, 0, 8.f, FVector(1.f, 0.f, 0.f), FVector(0.f, 1.f, 0.f), false);
		DrawDebugLine(GetWorld(), L, L + FVector(0.f, 0.f, 600.f), Color, false, -1.f, 0, 12.f);
		DrawDebugString(GetWorld(), L + FVector(0.f, 0.f, 650.f), FString::Printf(TEXT("%s spot"), *GetQuarterName(Quarter)), nullptr, Color, 0.f, true, 1.4f);
	}
#endif
}

FString AGSEventSpot::GetQuarterName(EGSQuarter InQuarter)
{
	switch (InQuarter)
	{
	case EGSQuarter::Diamonds: return TEXT("Diamonds");
	case EGSQuarter::Hearts: return TEXT("Hearts");
	case EGSQuarter::Clubs: return TEXT("Clubs");
	case EGSQuarter::Spades: return TEXT("Spades");
	default: return TEXT("Plaza");
	}
}

FColor AGSEventSpot::GetQuarterDebugColor(EGSQuarter InQuarter)
{
	switch (InQuarter)
	{
	case EGSQuarter::Diamonds: return FColor(205, 235, 255); // ice white
	case EGSQuarter::Hearts: return FColor(255, 110, 20);    // orange
	case EGSQuarter::Clubs: return FColor(150, 70, 255);     // violet
	case EGSQuarter::Spades: return FColor(0, 200, 255);     // cyan
	default: return FColor(255, 215, 90);                    // the plaza: gold
	}
}

TArray<AGSEventSpot*> AGSEventSpot::GetAll(const UWorld* World)
{
	TArray<AGSEventSpot*> Spots;
	if (World)
	{
		for (TActorIterator<AGSEventSpot> It(World); It; ++It)
		{
			Spots.Add(*It);
		}
	}
	return Spots;
}

TArray<AGSEventSpot*> AGSEventSpot::GetAllInQuarter(const UWorld* World, EGSQuarter InQuarter)
{
	TArray<AGSEventSpot*> Spots = GetAll(World);
	Spots.RemoveAll([InQuarter](const AGSEventSpot* Spot) { return Spot->GetQuarter() != InQuarter; });
	return Spots;
}

void AGSEventSpot::SortByLocation(TArray<AGSEventSpot*>& Spots)
{
	Spots.RemoveAll([](const AGSEventSpot* Spot) { return Spot == nullptr; });
	Spots.Sort([](const AGSEventSpot& A, const AGSEventSpot& B)
	{
		const FVector LA = A.GetActorLocation();
		const FVector LB = B.GetActorLocation();
		return LA.X != LB.X ? LA.X < LB.X : (LA.Y != LB.Y ? LA.Y < LB.Y : LA.Z < LB.Z);
	});
}

AGSEventSpot* AGSEventSpot::TakeSpaced(TArray<AGSEventSpot*>& Candidates, const TArray<AGSEventSpot*>& Picked, FRandomStream& Stream, float MinSpacing)
{
	if (Candidates.IsEmpty())
	{
		return nullptr;
	}
	TArray<int32> Spaced;
	int32 Farthest = 0;
	float FarthestDistance = -1.f;
	for (int32 i = 0; i < Candidates.Num(); ++i)
	{
		float Distance = TNumericLimits<float>::Max(); // to the nearest picked spot
		for (const AGSEventSpot* Other : Picked)
		{
			Distance = FMath::Min(Distance, FVector::Dist2D(Candidates[i]->GetActorLocation(), Other->GetActorLocation()));
		}
		if (Distance >= MinSpacing)
		{
			Spaced.Add(i);
		}
		if (Distance > FarthestDistance)
		{
			FarthestDistance = Distance;
			Farthest = i;
		}
	}
	const int32 Index = Spaced.Num() > 0 ? Spaced[Stream.RandRange(0, Spaced.Num() - 1)] : Farthest;
	AGSEventSpot* Spot = Candidates[Index];
	Candidates.RemoveAt(Index);
	return Spot;
}

TArray<AGSEventSpot*> AGSEventSpot::PickFreeInQuarter(TArray<AGSEventSpot*> Spots, const TArray<const AGSEventSpot*>& Used, FRandomStream& Stream,
	int32 Count, float MinSpacing, EGSQuarter InQuarter)
{
	SortByLocation(Spots);
	TArray<AGSEventSpot*> Candidates = Spots.FilterByPredicate([&Used, InQuarter](const AGSEventSpot* Spot)
	{
		return Spot->GetQuarter() == InQuarter && !Used.Contains(Spot);
	});
	TArray<AGSEventSpot*> Picked;
	while (Picked.Num() < Count)
	{
		AGSEventSpot* Spot = TakeSpaced(Candidates, Picked, Stream, MinSpacing);
		if (!Spot)
		{
			break; // fewer free spots in the quarter than wanted
		}
		Picked.Add(Spot);
	}
	return Picked;
}
