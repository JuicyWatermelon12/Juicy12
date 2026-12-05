// BanditBaller

#include "GSWaveDirector.h"
#include "GSRunStats.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "BanditBaller.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerState.h"
#include "GSAttributeSet.h"
#include "GSCrowdSettings.h"
#include "GSCrowdSubsystem.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GSEnemyCharacter.h"
#include "GSEnemyData.h"
#include "GSGameMode.h"
#include "GSGameState.h"
#include "GSHealthComponent.h"
#include "GSRoundSettings.h"
#include "GSRunRandom.h"
#include "GSSpawnLocationFinder.h"
#include "GSSpawnTelegraph.h"
#include "GSWaveSettings.h"
#include "HAL/IConsoleManager.h"
#include "NavigationSystem.h"

namespace
{
	TAutoConsoleVariable<int32> CVarWaveMaxAlive(
		TEXT("gs.Wave.MaxAlive"), 0,
		TEXT("Override the wave director's max-enemies-alive cap (0 = use DA_WaveSettings)."));

	FString WaveEnemyShortName(const UGSEnemyData* Data)
	{
		FString Name = GetNameSafe(Data);
		Name.RemoveFromStart(TEXT("DA_Enemy_"));
		return Name;
	}

	/** "20 BeatCop, 10 PatrolOfficer" */
	FString DescribeWaveComposition(const TArray<TObjectPtr<UGSEnemyData>>& Enemies)
	{
		TMap<const UGSEnemyData*, int32> Counts;
		for (const UGSEnemyData* Data : Enemies)
		{
			++Counts.FindOrAdd(Data);
		}
		FString Out;
		for (const TPair<const UGSEnemyData*, int32>& Pair : Counts)
		{
			Out += FString::Printf(TEXT("%s%d %s"), Out.IsEmpty() ? TEXT("") : TEXT(", "), Pair.Value, *WaveEnemyShortName(Pair.Key));
		}
		return Out;
	}
}

UGSWaveDirector::UGSWaveDirector()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	PrimaryComponentTick.bTickEvenWhenPaused = false; // the game pause (upgrade choice) stops spawning
}

void UGSWaveDirector::BeginPlay()
{
	Super::BeginPlay();

	if (AGSGameMode* GameMode = Cast<AGSGameMode>(GetOwner()))
	{
		GameMode->OnEnemyKilled.AddDynamic(this, &UGSWaveDirector::HandleEnemyKilled);
		GameMode->OnCrowdKilled.AddUObject(this, &UGSWaveDirector::HandleCrowdKilled);
	}
	if (!WaveSettings)
	{
		UE_LOG(LogBanditBaller, Warning, TEXT("UGSWaveDirector on %s has no WaveSettings (DA_WaveSettings); rounds have no special enemies."), *GetNameSafe(GetOwner()));
	}
}

const UGSWaveSettings& UGSWaveDirector::GetSettings() const
{
	if (WaveSettingsOverride)
	{
		return *WaveSettingsOverride;
	}
	return WaveSettings ? *WaveSettings : *GetDefault<UGSWaveSettings>();
}

const UGSRoundSettings& UGSWaveDirector::GetRoundSettings() const
{
	const AGSGameMode* GameMode = Cast<AGSGameMode>(GetOwner());
	return GameMode ? GameMode->GetRoundSettings() : *GetDefault<UGSRoundSettings>();
}

void UGSWaveDirector::RegisterCorpse(AGSEnemyCharacter* Enemy)
{
	if (!Enemy)
	{
		return;
	}
	Corpses.RemoveAll([](const TWeakObjectPtr<AGSEnemyCharacter>& Corpse) { return !Corpse.IsValid() || Corpse->IsActorBeingDestroyed(); });
	Corpses.AddUnique(Enemy);

	const int32 MaxCorpses = GetSettings().MaxCorpses;
	while (MaxCorpses > 0 && Corpses.Num() > MaxCorpses)
	{
		if (AGSEnemyCharacter* Oldest = Corpses[0].Get())
		{
			Oldest->Destroy();
			++CorpsesRemovedByLimit;
		}
		Corpses.RemoveAt(0);
	}
}

int32 UGSWaveDirector::GetCorpseCount() const
{
	int32 Count = 0;
	for (const TWeakObjectPtr<AGSEnemyCharacter>& Corpse : Corpses)
	{
		Count += (Corpse.IsValid() && !Corpse->IsActorBeingDestroyed()) ? 1 : 0;
	}
	return Count;
}

int32 UGSWaveDirector::GetMaxAlive() const
{
	const int32 Override = CVarWaveMaxAlive.GetValueOnGameThread();
	return Override > 0 ? Override : GetSettings().MaxAliveEnemies;
}

const FGSWaveRow* UGSWaveDirector::FindWaveRow(int32 Round) const
{
	if (!WavesTable)
	{
		return nullptr;
	}
	const FName RowName(*FString::Printf(TEXT("Round%d"), Round));
	return WavesTable->FindRow<FGSWaveRow>(RowName, TEXT("UGSWaveDirector"), /*bWarnIfRowMissing*/ false);
}

int32 UGSWaveDirector::GetLastTableRound() const
{
	int32 Last = 0;
	if (WavesTable)
	{
		for (const FName& Name : WavesTable->GetRowNames())
		{
			FString Text = Name.ToString();
			if (Text.RemoveFromStart(TEXT("Round")) && Text.IsNumeric())
			{
				Last = FMath::Max(Last, FCString::Atoi(*Text));
			}
		}
	}
	return Last;
}

float UGSWaveDirector::GetRangedShare(const TArray<UGSEnemyData*>& Enemies)
{
	int32 Ranged = 0;
	for (const UGSEnemyData* Data : Enemies)
	{
		Ranged += (Data && Data->bRanged) ? 1 : 0;
	}
	return Enemies.IsEmpty() ? 0.f : static_cast<float>(Ranged) / Enemies.Num();
}

float UGSWaveDirector::GetTypeShare(const TArray<UGSEnemyData*>& Enemies, const UGSEnemyData* Type)
{
	int32 Count = 0;
	for (const UGSEnemyData* Data : Enemies)
	{
		Count += (Data && Data == Type) ? 1 : 0;
	}
	return Enemies.IsEmpty() ? 0.f : static_cast<float>(Count) / Enemies.Num();
}

void UGSWaveDirector::PurchaseWave(const UObject* WorldContextObject, const TArray<TObjectPtr<UGSEnemyData>>& Pool, float Budget, int32 Round,
	int32 MaxCount, TArray<UGSEnemyData*>& OutEnemies, float* OutBudgetLeft, float MaxRangedShare, TArray<int32>* OutArrivalSizes)
{
	PurchaseWaveFromStream(UGSRunRandom::GetStream(WorldContextObject), Pool, Budget, Round, MaxCount, OutEnemies, OutBudgetLeft, MaxRangedShare,
		OutArrivalSizes);
}

void UGSWaveDirector::PurchaseWaveFromStream(FRandomStream& Stream, const TArray<TObjectPtr<UGSEnemyData>>& Pool, float Budget, int32 Round,
	int32 MaxCount, TArray<UGSEnemyData*>& OutEnemies, float* OutBudgetLeft, float MaxRangedShare, TArray<int32>* OutArrivalSizes)
{
	OutEnemies.Reset();
	if (OutArrivalSizes)
	{
		OutArrivalSizes->Reset();
	}
	int32 RangedBought = 0;
	TArray<UGSEnemyData*> Unlocked;
	bool bAnyNonRanged = false;
	for (UGSEnemyData* Data : Pool)
	{
		if (Data && Data->MinRound <= Round && Data->SpawnCost > 0.f)
		{
			Unlocked.Add(Data);
			bAnyNonRanged |= !Data->bRanged;
		}
	}

	// Ranged cap: Count more ranged enemies must keep the bought enemies (the specials; Prompt 64b: no longer the light
	// cops) at or under the share (the small margin keeps float noise such as 0.4 x 5 = 2.0000001 from refusing an exact
	// fit). Prompt 64b: it holds only while a non-ranged type is unlocked to take the budget; a round whose only types are
	// ranged (rounds 2-5: the Patrol Officer) buys them freely.
	auto RangedFits = [&](int32 Count)
	{
		return MaxRangedShare >= 1.f || !bAnyNonRanged
			|| static_cast<float>(RangedBought + Count) <= MaxRangedShare * static_cast<float>(OutEnemies.Num() + Count) + KINDA_SMALL_NUMBER;
	};
	// Per-type cap (Prompt 61c, UGSEnemyData::MaxWaveShare), the same rule per type. Prompt 64b: and a type with
	// MaxAliveOfType is bought at most that many times (no more than may be alive at once). All the caps must hold. A type
	// with none of them and not ranged always fits, so it draws from the stream exactly as before.
	TMap<const UGSEnemyData*, int32> TypeBought;
	auto Fits = [&](const UGSEnemyData* Data, int32 Count)
	{
		if (Data->bRanged && !RangedFits(Count))
		{
			return false;
		}
		if (Data->MaxAliveOfType > 0 && TypeBought.FindRef(Data) + Count > Data->MaxAliveOfType)
		{
			return false;
		}
		return !Data->HasWaveShareLimit()
			|| static_cast<float>(TypeBought.FindRef(Data) + Count) <= Data->MaxWaveShare * static_cast<float>(OutEnemies.Num() + Count) + KINDA_SMALL_NUMBER;
	};

	float Left = Budget;
	TArray<UGSEnemyData*> Affordable;
	while (OutEnemies.Num() < MaxCount)
	{
		const int32 Room = MaxCount - OutEnemies.Num();
		Affordable.Reset();
		for (UGSEnemyData* Data : Unlocked)
		{
			// A pack needs room and budget for a whole PackMin pack (a single enemy: PackMin 1, as before).
			const int32 MinCount = Data->GetPackMin();
			if (MinCount <= Room && Data->GetMinArrivalCost() <= Left + KINDA_SMALL_NUMBER && Fits(Data, MinCount))
			{
				Affordable.Add(Data);
			}
		}
		if (Affordable.IsEmpty())
		{
			break;
		}
		UGSEnemyData* Pick = Affordable[Stream.RandRange(0, Affordable.Num() - 1)];
		int32 Count = 1;
		if (Pick->IsPackType())
		{
			// The pack's size, rolled on the same stream: as big as PackMax, the room, the budget, the ranged cap and the
			// type's own share allow (both caps only get easier with a smaller pack, and PackMin fits, checked above).
			int32 MaxSize = FMath::Min3(Pick->GetPackMax(), Room, FMath::FloorToInt((Left + KINDA_SMALL_NUMBER) / Pick->SpawnCost));
			while (MaxSize > Pick->GetPackMin() && !Fits(Pick, MaxSize))
			{
				--MaxSize;
			}
			Count = Stream.RandRange(Pick->GetPackMin(), FMath::Max(Pick->GetPackMin(), MaxSize));
		}
		for (int32 Index = 0; Index < Count; ++Index)
		{
			OutEnemies.Add(Pick);
		}
		if (OutArrivalSizes)
		{
			OutArrivalSizes->Add(Count);
		}
		RangedBought += Pick->bRanged ? Count : 0;
		TypeBought.FindOrAdd(Pick) += Count;
		Left -= Pick->SpawnCost * Count;
	}

	if (OutBudgetLeft)
	{
		*OutBudgetLeft = FMath::Max(0.f, Left);
	}
}

void UGSWaveDirector::BuildRoundCrowd(int32 Round, FRandomStream& Stream, TArray<uint8>& OutCrowd, TArray<int32>* OutByType, float StakesBonus) const
{
	OutCrowd.Reset();
	const AGSGameMode* GameMode = Cast<AGSGameMode>(GetOwner());
	const UGSCrowdSettings* Crowd = GameMode ? GameMode->GetCrowdSettings() : nullptr;
	const int32 Count = Crowd ? Crowd->GetCopsForRound(Round, StakesBonus) : 0;
	if (OutByType)
	{
		OutByType->Init(0, Crowd ? Crowd->Types.Num() : 0);
	}
	if (Count <= 0 || Crowd->Types.Num() == 0)
	{
		return;
	}
	// Every type past the first that is unlocked gets its rolled share; the first (Beat Cop) fills the rest.
	int32 Left = Count;
	for (int32 T = 1; T < Crowd->Types.Num(); ++T)
	{
		const FGSCrowdCopType& Type = Crowd->Types[T];
		if (Type.MinRound > Round || Type.RoundShareMax <= 0.f)
		{
			continue;
		}
		const float Share = Stream.FRandRange(Type.RoundShareMin, FMath::Max(Type.RoundShareMin, Type.RoundShareMax));
		const int32 N = FMath::Min(FMath::RoundToInt32(Share * Count), Left);
		for (int32 i = 0; i < N; ++i)
		{
			OutCrowd.Add(static_cast<uint8>(T));
		}
		Left -= N;
		if (OutByType)
		{
			(*OutByType)[T] = N;
		}
	}
	for (int32 i = 0; i < Left; ++i)
	{
		OutCrowd.Add(0);
	}
	if (OutByType)
	{
		(*OutByType)[0] = Left;
	}
	// Mixed in: the arrival order is shuffled with the round's stream (Fisher-Yates).
	for (int32 Index = OutCrowd.Num() - 1; Index > 0; --Index)
	{
		OutCrowd.Swap(Index, Stream.RandRange(0, Index));
	}
}

void UGSWaveDirector::BuildRoundWave(int32 Round, TArray<TObjectPtr<UGSEnemyData>>& OutQueue, FString* OutSource, TArray<int32>* OutArrivalSizes,
	TArray<uint8>* OutCrowd, float StakesBonus, float* OutSpecialsBudget) const
{
	OutQueue.Reset();
	if (OutArrivalSizes)
	{
		OutArrivalSizes->Reset();
	}
	FRandomStream Stream = UGSRunRandom::MakeRoundStream(this, Round);
	const UGSWaveSettings& Settings = GetSettings();

	// 1) The crowd: count, the Rusher share, the order (Prompt 61h). DT_Waves is no longer read.
	TArray<uint8> Crowd;
	TArray<int32> ByType;
	// Raise the Stakes (Prompt 76) only scales the count: the same seed and the same picks give the same wave.
	const float Stakes = StakesBonus >= 0.f ? StakesBonus : GetStakesBonus();
	BuildRoundCrowd(Round, Stream, Crowd, &ByType, Stakes);

	// 2) The specials, bought with crowd / CrowdPerBudgetPoint; the shares count the specials only (Prompt 64b).
	TArray<TPair<UGSEnemyData*, int32>> Arrivals;
	const float Budget = Settings.GetSpecialsBudget(Crowd.Num()); // more guards, more specials (Prompt 76)
	if (OutSpecialsBudget)
	{
		*OutSpecialsBudget = Budget;
	}
	float Left = 0.f;
	TArray<UGSEnemyData*> Bought;
	TArray<int32> Sizes;
	PurchaseWaveFromStream(Stream, Settings.EnemyPool, Budget, Round, Settings.MaxGeneratedEnemies, Bought, &Left, Settings.MaxRangedShare, &Sizes);
	int32 Next = 0;
	for (const int32 Size : Sizes)
	{
		Arrivals.Emplace(Bought[Next], Size);
		Next += Size;
	}
	if (OutSource)
	{
		FString CrowdText;
		const AGSGameMode* GameMode = Cast<AGSGameMode>(GetOwner());
		const UGSCrowdSettings* CrowdSettings = GameMode ? GameMode->GetCrowdSettings() : nullptr;
		for (int32 T = 0; T < ByType.Num(); ++T)
		{
			CrowdText += FString::Printf(TEXT("%s%d %s"), CrowdText.IsEmpty() ? TEXT("") : TEXT(", "), ByType[T],
				CrowdSettings && CrowdSettings->GetType(T) ? *CrowdSettings->Types[T].Name.ToString() : TEXT("?"));
		}
		*OutSource = FString::Printf(TEXT("%scrowd %d (%s), specials budget %.1f, %.1f left, specials %.0f%% ranged (cap %.0f%%)"),
			Stakes > 0.f ? *FString::Printf(TEXT("Raise the Stakes +%.0f%%, "), Stakes * 100.f) : TEXT(""), Crowd.Num(), *CrowdText,
			Budget, Left, GetRangedShare(Bought) * 100.f, Settings.MaxRangedShare * 100.f);
		for (const UGSEnemyData* Data : Settings.EnemyPool)
		{
			if (Data && Data->HasWaveShareLimit() && Data->MinRound <= Round)
			{
				*OutSource += FString::Printf(TEXT(", %s %.0f%% (cap %.0f%%)"), *Data->DisplayName.ToString(),
					GetTypeShare(Bought, Data) * 100.f, Data->MaxWaveShare * 100.f);
			}
		}
	}

	// 3) Shuffle the specials' arrivals with the round's stream (Fisher-Yates); a pack stays together.
	for (int32 Index = Arrivals.Num() - 1; Index > 0; --Index)
	{
		Arrivals.Swap(Index, Stream.RandRange(0, Index));
	}
	for (const TPair<UGSEnemyData*, int32>& Arrival : Arrivals)
	{
		for (int32 Index = 0; Index < Arrival.Value; ++Index)
		{
			OutQueue.Add(Arrival.Key);
		}
		if (OutArrivalSizes)
		{
			OutArrivalSizes->Add(Arrival.Value);
		}
	}
	if (OutCrowd)
	{
		*OutCrowd = MoveTemp(Crowd);
	}
}

FGSRoundWave* UGSWaveDirector::FindRoundWaveMutable(int32 Round)
{
	return ActiveRounds.FindByPredicate([Round](const FGSRoundWave& Wave) { return Wave.Round == Round; });
}

const FGSRoundWave* UGSWaveDirector::FindRoundWave(int32 Round) const
{
	return ActiveRounds.FindByPredicate([Round](const FGSRoundWave& Wave) { return Wave.Round == Round; });
}

int32 UGSWaveDirector::GetNewestRound() const
{
	int32 Newest = 0;
	for (const FGSRoundWave& Wave : ActiveRounds)
	{
		Newest = FMath::Max(Newest, Wave.Round);
	}
	return Newest;
}

const FGSRoundWave* UGSWaveDirector::GetReportedRound() const
{
	const int32 Newest = GetNewestRound();
	return Newest > 0 ? FindRoundWave(Newest) : (LastFinished.Round > 0 ? &LastFinished : nullptr);
}

int32 UGSWaveDirector::GetTotal() const { const FGSRoundWave* W = GetReportedRound(); return W && IsWaveActive() ? W->GetTotalAll() : 0; }
int32 UGSWaveDirector::GetSpawned() const { const FGSRoundWave* W = GetReportedRound(); return W ? W->Spawned : 0; }
int32 UGSWaveDirector::GetKilled() const { const FGSRoundWave* W = GetReportedRound(); return W ? W->Killed : 0; }
int32 UGSWaveDirector::GetRemaining() const { const FGSRoundWave* W = IsWaveActive() ? GetReportedRound() : nullptr; return W ? W->GetRemaining() : 0; }
int32 UGSWaveDirector::GetFallbackSpawns() const { const FGSRoundWave* W = GetReportedRound(); return W ? W->FallbackSpawns : 0; }
int32 UGSWaveDirector::GetOnScreenSpawns() const { const FGSRoundWave* W = GetReportedRound(); return W ? W->OnScreenSpawns : 0; }
float UGSWaveDirector::GetClosestSpawnDistance() const { const FGSRoundWave* W = GetReportedRound(); return W ? W->GetClosestSpawnDistance() : 0.f; }
float UGSWaveDirector::GetFarthestSpawnDistance() const { const FGSRoundWave* W = GetReportedRound(); return W ? W->MaxSpawnDistance : 0.f; }

int32 UGSWaveDirector::GetAlive() const
{
	int32 Alive = 0;
	for (const FGSRoundWave& Wave : ActiveRounds)
	{
		Alive += Wave.GetAlive();
	}
	return Alive;
}

int32 UGSWaveDirector::GetCrowdAlive() const
{
	int32 Alive = 0;
	for (const FGSRoundWave& Wave : ActiveRounds)
	{
		Alive += Wave.GetCrowdAlive();
	}
	return Alive;
}

int32 UGSWaveDirector::GetCrowdCap() const
{
	const AGSGameMode* GameMode = Cast<AGSGameMode>(GetOwner());
	const UGSCrowdSettings* Crowd = GameMode ? GameMode->GetCrowdSettings() : nullptr;
	if (!Crowd)
	{
		return 0;
	}
	// The newest round's own count (Raise the Stakes included when it started), up to the most alive at once (Prompt 76).
	const int32 Newest = GetNewestRound();
	const FGSRoundWave* Wave = Newest > 0 ? FindRoundWave(Newest) : nullptr;
	const int32 Count = Wave ? Wave->CrowdTotal : Crowd->GetCopsForRound(Newest);
	return FMath::Min(Count, Crowd->MaxRoundCopsAlive);
}

float UGSWaveDirector::GetStakesBonus() const
{
	float Bonus = 0.f;
	const AGameStateBase* GameState = GetWorld() ? GetWorld()->GetGameState() : nullptr;
	if (!GameState)
	{
		return 0.f;
	}
	for (const APlayerState* PlayerState : GameState->PlayerArray)
	{
		const UAbilitySystemComponent* ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(PlayerState);
		if (ASC && ASC->HasAttributeSetForAttribute(UGSAttributeSet::GetRaiseTheStakesAttribute()))
		{
			Bonus = FMath::Max(Bonus, ASC->GetNumericAttribute(UGSAttributeSet::GetRaiseTheStakesAttribute()));
		}
	}
	return Bonus;
}

void UGSWaveDirector::SetSpawningPaused(bool bPaused)
{
	if (bSpawningPaused == bPaused)
	{
		return;
	}
	bSpawningPaused = bPaused;
	if (bPaused)
	{
		// Nothing spawns in the breather: telegraphs already showing are cancelled and their enemies go back to the front of
		// their round's queue (they come first after it).
		for (const FGSPendingSpawn& Pending : PendingSpawns)
		{
			if (AGSSpawnTelegraph* Telegraph = Pending.Telegraph.Get())
			{
				Telegraph->Destroy();
			}
			if (FGSRoundWave* Wave = FindRoundWaveMutable(Pending.Round))
			{
				--Wave->Pending;
				Wave->Queue.Add(Pending.EnemyData);
				Wave->ArrivalSizes.Add(1);
			}
		}
		PendingSpawns.Reset();
	}
	else
	{
		// Nothing was banked while paused: what is still to come is due from now on.
		const double Now = GetWorld()->GetTimeSeconds();
		for (FGSRoundWave& Wave : ActiveRounds)
		{
			Wave.CrowdNextAt = FMath::Max(Wave.CrowdNextAt, Now);
			Wave.NextSpawnAt = FMath::Max(Wave.NextSpawnAt, Now);
		}
	}
	UE_LOG(LogBanditBaller, Log, TEXT("[wave] Spawning %s."), bPaused ? TEXT("paused (breather)") : TEXT("resumed"));
}

APlayerController* UGSWaveDirector::PickLivingPlayer() const
{
	TArray<APlayerController*> Living;
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APawn* Pawn = It->Get() ? It->Get()->GetPawn() : nullptr;
		const UGSHealthComponent* Health = UGSHealthComponent::FindHealthComponent(Pawn);
		if (Pawn && (!Health || !Health->IsDead()))
		{
			Living.Add(It->Get());
		}
	}
	return Living.IsEmpty() ? nullptr : Living[0]; // TODO(co-op): the crowd chases one player
}

const TArray<TObjectPtr<UGSEnemyData>>& UGSWaveDirector::GetSpawnQueue() const
{
	static const TArray<TObjectPtr<UGSEnemyData>> Empty;
	const int32 Newest = GetNewestRound();
	const FGSRoundWave* Wave = Newest > 0 ? FindRoundWave(Newest) : nullptr;
	return Wave ? Wave->Queue : Empty;
}

bool UGSWaveDirector::IsRollOverReady(int32 Round) const
{
	const FGSRoundWave* Wave = FindRoundWave(Round);
	if (!Wave)
	{
		return false;
	}
	// Prompt 64c: the crowd alone (a round with no crowd: its specials).
	return GetRoundSettings().IsRollOverReady(Wave->GetRuleTotal(), Wave->GetRemaining(), GetWorld()->GetTimeSeconds() - Wave->StartTime);
}

void UGSWaveDirector::StartRoundWave(int32 Round)
{
	if (FGSRoundWave* Existing = FindRoundWaveMutable(Round))
	{
		UE_LOG(LogBanditBaller, Warning, TEXT("[wave] Round %d was already open; its wave starts over."), Round);
		ActiveRounds.RemoveAll([Round](const FGSRoundWave& Wave) { return Wave.Round == Round; });
	}

	FGSRoundWave& Wave = ActiveRounds.AddDefaulted_GetRef();
	Wave.Round = Round;
	FString Source;
	Wave.StakesBonus = GetStakesBonus(); // taken now: a later pick doesn't change an open round (Prompt 76)
	BuildRoundWave(Round, Wave.Queue, &Source, &Wave.ArrivalSizes, &Wave.CrowdQueue, Wave.StakesBonus);
	Wave.Total = Wave.Queue.Num();
	{
		FGSNamedAmounts Specials; // Prompt 89: the run log's specials by type
		for (const UGSEnemyData* Data : Wave.Queue)
		{
			const FString Name = Data ? Data->DisplayName.ToString() : FString();
			Specials.Add(Name.IsEmpty() ? GetNameSafe(Data) : Name, 1.f);
		}
		Wave.SpecialsByType = Specials.Describe();
	}
	Wave.CrowdTotal = Wave.CrowdQueue.Num();
	Wave.CrowdByType.Init(0, 4);
	for (const uint8 Type : Wave.CrowdQueue)
	{
		if (!Wave.CrowdByType.IsValidIndex(Type))
		{
			Wave.CrowdByType.SetNumZeroed(Type + 1);
		}
		++Wave.CrowdByType[Type];
	}
	Wave.Arrivals = Wave.ArrivalSizes.Num();
	Wave.StartTime = GetWorld()->GetTimeSeconds();
	// A pack is one arrival in the steady stream (Prompt 61), so the gap is the window over the arrivals.
	Wave.Gap = GetRoundSettings().GetSpawnGap(Wave.Arrivals);
	Wave.NextSpawnAt = Wave.StartTime; // the first enemy is due at once
	Wave.CrowdGap = GetRoundSettings().GetCrowdGap(Wave.CrowdTotal);
	Wave.CrowdNextAt = Wave.StartTime;
	CrowdStreams.Add(Round, UGSRunRandom::MakeRoundStream(this, 100000 + Round)); // where its light cops appear (same seed, same spots)
	bLoggedCap = false;
	bLoggedCrowdCap = false;

	UE_LOG(LogBanditBaller, Log, TEXT("[wave] Round %d (%s): %d light cops, one every %.3f s (cap %d alive); %d specials in %d arrivals (%s), one every %.2f s, max alive %d, telegraph %.2f s; %d round(s) open"),
		Round, *Source, Wave.CrowdTotal, Wave.CrowdGap, GetCrowdCap(), Wave.Total, Wave.Arrivals, *DescribeWaveComposition(Wave.Queue), Wave.Gap, GetMaxAlive(),
		GetSettings().SpawnTelegraphTime, ActiveRounds.Num());
	if (Wave.GetTotalAll() == 0)
	{
		UE_LOG(LogBanditBaller, Warning, TEXT("[wave] Round %d has no enemies (no crowd settings, or the pool / budget too small)."), Round);
	}

	SpawnDueEnemies();
	// An empty wave is finished at once; its clear is sent next tick (after the caller has recorded the round's start).
	CheckRound(*FindRoundWaveMutable(Round));
	PushCounts();
	UpdateTickEnabled();
}

void UGSWaveDirector::StopAll(bool bDespawnLeftovers)
{
	for (const FGSPendingSpawn& Pending : PendingSpawns)
	{
		if (AGSSpawnTelegraph* Telegraph = Pending.Telegraph.Get())
		{
			Telegraph->Destroy();
		}
	}
	const int32 Cancelled = PendingSpawns.Num();
	PendingSpawns.Reset();
	QueuedRollOvers.Reset();
	QueuedClears.Reset();
	QueuedRetires.Reset();

	for (FGSRoundWave& Wave : ActiveRounds)
	{
		int32 Removed = 0;
		for (const TWeakObjectPtr<AGSEnemyCharacter>& Enemy : Wave.Enemies)
		{
			if (AGSEnemyCharacter* Alive = Enemy.Get())
			{
				Alive->OnDestroyed.RemoveDynamic(this, &UGSWaveDirector::HandleEnemyDestroyed);
				if (bDespawnLeftovers)
				{
					if (AController* Controller = Alive->GetController())
					{
						Controller->Destroy();
					}
					Alive->Destroy();
					++Removed;
				}
			}
		}
		int32 CopsRemoved = 0;
		if (bDespawnLeftovers)
		{
			if (UGSCrowdSubsystem* Crowd = UGSCrowdSubsystem::Get(this))
			{
				CopsRemoved = Crowd->RemoveCopsOfRound(Wave.Round);
			}
		}
		UE_LOG(LogBanditBaller, Warning, TEXT("[wave] Round %d stopped after %.1f s: %d/%d specials spawned, %d killed, %d leftovers removed, %d never spawned; light cops %d/%d placed, %d killed, %d removed, %d never placed."),
			Wave.Round, GetWorld()->GetTimeSeconds() - Wave.StartTime, Wave.Spawned, Wave.Total, Wave.Killed, Removed, Wave.Queue.Num() + Wave.Pending,
			Wave.CrowdSpawned, Wave.CrowdTotal, Wave.CrowdKilled, CopsRemoved, Wave.CrowdQueue.Num());
		LastFinished = Wave;
	}
	if (Cancelled > 0)
	{
		UE_LOG(LogBanditBaller, Log, TEXT("[wave] %d telegraphs cancelled."), Cancelled);
	}
	ActiveRounds.Reset();
	CrowdStreams.Reset();
	PushCounts();
	UpdateTickEnabled();
}

int32 UGSWaveDirector::ForceClearOpenRounds(const TCHAR* Why)
{
	if (ActiveRounds.IsEmpty())
	{
		return 0;
	}
	for (const FGSPendingSpawn& Pending : PendingSpawns)
	{
		if (AGSSpawnTelegraph* Telegraph = Pending.Telegraph.Get())
		{
			Telegraph->Destroy();
		}
	}
	PendingSpawns.Reset();

	int32 Count = 0;
	for (FGSRoundWave& Wave : ActiveRounds)
	{
		Count += Wave.bCleared ? 0 : 1; // a round already cleared (Prompt 64c) just leaves
		int32 Removed = 0;
		const TArray<TWeakObjectPtr<AGSEnemyCharacter>> Leftovers = Wave.Enemies;
		Wave.Enemies.Reset();
		for (const TWeakObjectPtr<AGSEnemyCharacter>& Enemy : Leftovers)
		{
			if (AGSEnemyCharacter* Alive = Enemy.Get())
			{
				Alive->OnDestroyed.RemoveDynamic(this, &UGSWaveDirector::HandleEnemyDestroyed);
				if (AController* Controller = Alive->GetController())
				{
					Controller->Destroy();
				}
				Alive->Destroy();
				++Removed;
			}
		}
		Wave.Lost += Removed + Wave.Queue.Num() + Wave.Pending;
		const int32 NeverSpawned = Wave.Queue.Num() + Wave.Pending;
		Wave.Queue.Reset();
		Wave.ArrivalSizes.Reset();
		Wave.Pending = 0;
		// Its light cops: the living ones removed, the rest never placed (all counted as lost).
		UGSCrowdSubsystem* Crowd = UGSCrowdSubsystem::Get(this);
		const int32 CopsRemoved = Crowd ? Crowd->RemoveCopsOfRound(Wave.Round) : 0;
		const int32 CopsNeverPlaced = Wave.CrowdQueue.Num();
		Wave.CrowdLost += Wave.GetCrowdAlive() + CopsNeverPlaced;
		Wave.CrowdQueue.Reset();
		UE_LOG(LogBanditBaller, Warning, TEXT("[wave] Round %d cleared by %s: %d leftovers removed, %d never spawned; %d light cops removed, %d never placed."),
			Wave.Round, Why, Removed, NeverSpawned, CopsRemoved, CopsNeverPlaced);
		CheckRound(Wave);
	}
	FlushEvents();
	return Count;
}

void UGSWaveDirector::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	SpawnDueEnemies();
	ResolvePendingSpawns();
	// The roll-over has a time limit too (RoundTimeLimit), so every open round is checked every frame.
	for (FGSRoundWave& Wave : ActiveRounds)
	{
		CheckRound(Wave);
	}
	FlushEvents();
}

void UGSWaveDirector::UpdateTickEnabled()
{
	SetComponentTickEnabled(!ActiveRounds.IsEmpty() || !PendingSpawns.IsEmpty());
}

void UGSWaveDirector::SpawnNextBatchNow()
{
	const int32 Newest = GetNewestRound();
	if (FGSRoundWave* Wave = Newest > 0 ? FindRoundWaveMutable(Newest) : nullptr)
	{
		BringForwardArrivalWithRoom(*Wave);
		const int32 Room = Wave->Queue.IsEmpty() ? 0 : GetRoomForNext(*Wave);
		if (Room > 0)
		{
			const double Now = GetWorld()->GetTimeSeconds();
			bool bWhole = true;
			SpawnOne(*Wave, Now, Room, bWhole);
			Wave->NextSpawnAt = bWhole ? Now + Wave->Gap : Now;
		}
		ResolvePendingSpawns();
		FlushEvents();
	}
}

void UGSWaveDirector::SpawnDueEnemies()
{
	UWorld* World = GetWorld();
	if (!World || ActiveRounds.IsEmpty())
	{
		return;
	}
	const double Now = World->GetTimeSeconds();
	if (bSpawningPaused)
	{
		return; // the breather: nothing spawns
	}
	// The light cops: older rounds first, within the crowd cap (every round together).
	UGSCrowdSubsystem* Crowd = UGSCrowdSubsystem::Get(this);
	int32 CrowdRoom = Crowd ? GetCrowdCap() - Crowd->GetNumRoundCops() : 0;
	for (FGSRoundWave& Wave : ActiveRounds)
	{
		SpawnDueCrowd(Wave, Now, CrowdRoom);
	}
	// The specials: older rounds first (they were added in order).
	for (FGSRoundWave& Wave : ActiveRounds)
	{
		// A long frame can owe several spawns (each at its own due time); the guard stops a runaway.
		for (int32 Guard = 0; Guard < 64 && !Wave.Queue.IsEmpty() && Now >= Wave.NextSpawnAt; ++Guard)
		{
			// A type at its limit doesn't hold up the round's other specials (Prompt 63b).
			BringForwardArrivalWithRoom(Wave);
			bool bTypeLimited = false;
			const int32 Room = GetRoomForNext(Wave, &bTypeLimited);
			if (Room <= 0)
			{
				if (!bLoggedCap)
				{
					bLoggedCap = true;
					if (bTypeLimited)
					{
						const UGSEnemyData* Next = Wave.Queue.Last();
						UE_LOG(LogBanditBaller, Log, TEXT("[wave] Round %d: %s limit %d alive reached; its spawns wait for room."), Wave.Round,
							*WaveEnemyShortName(Next), Next ? Next->MaxAliveOfType : 0);
					}
					else
					{
						UE_LOG(LogBanditBaller, Log, TEXT("[wave] Round %d: alive cap %d reached; its spawns wait for room."), Wave.Round, GetMaxAlive());
					}
				}
				break; // nothing banked: NextSpawnAt stays in the past, and the late rule below applies when room appears
			}
			const double Due = Wave.NextSpawnAt;
			bool bWhole = true;
			if (SpawnOne(Wave, Due, Room, bWhole) <= 0)
			{
				break; // no living player to spawn around: try again next frame
			}
			if (!bWhole)
			{
				break; // a pack cut short by a cap: its rest is still due and comes as soon as there is room
			}
			// On schedule (or catching up within one gap): the next is one gap after this one's due time. Held back by
			// the cap for longer: the next is one gap after now.
			Wave.NextSpawnAt = (Now - Due <= Wave.Gap) ? Due + Wave.Gap : Now + Wave.Gap;
		}
	}
	ResolvePendingSpawns();
	UpdateTickEnabled();
}

void UGSWaveDirector::SpawnDueCrowd(FGSRoundWave& Wave, double Now, int32& InOutRoom)
{
	if (Wave.CrowdQueue.IsEmpty() || Now < Wave.CrowdNextAt)
	{
		return;
	}
	if (InOutRoom <= 0)
	{
		if (!Wave.bCrowdHeld && !bLoggedCrowdCap)
		{
			bLoggedCrowdCap = true;
			UE_LOG(LogBanditBaller, Log, TEXT("[wave] Round %d: crowd cap %d light cops alive reached; its cops wait for room."), Wave.Round, GetCrowdCap());
		}
		Wave.bCrowdHeld = true; // nothing banked
		return;
	}
	APlayerController* Target = PickLivingPlayer();
	UGSCrowdSubsystem* Crowd = UGSCrowdSubsystem::Get(this);
	if (!Target || !Crowd)
	{
		return;
	}
	if (Wave.bCrowdHeld)
	{
		// Held back by the cap: one comes now, the next one gap later.
		Wave.CrowdNextAt = Now;
		Wave.bCrowdHeld = false;
	}
	// Every cop due by now (each one gap after the last), within the room and a per-frame guard.
	constexpr int32 MaxCrowdPerFrame = 400;
	const double Gap = FMath::Max<double>(Wave.CrowdGap, 0.0);
	const int32 Owed = Gap > 0.0 ? 1 + FMath::FloorToInt32((Now - Wave.CrowdNextAt) / Gap) : Wave.CrowdQueue.Num();
	const int32 Want = FMath::Min3(Owed, Wave.CrowdQueue.Num(), MaxCrowdPerFrame);
	const int32 N = FMath::Min(Want, InOutRoom);
	TArray<uint8> Batch;
	Batch.Reserve(N);
	for (int32 i = 0; i < N; ++i)
	{
		Batch.Add(Wave.CrowdQueue[Wave.CrowdQueue.Num() - 1 - i]);
	}
	FRandomStream& Stream = CrowdStreams.FindOrAdd(Wave.Round, UGSRunRandom::MakeRoundStream(this, 100000 + Wave.Round));
	const int32 Placed = Crowd->SpawnRoundCops(Target, Wave.Round, Batch, Stream);
	if (Placed <= 0)
	{
		return; // no free cell this frame: try again next frame
	}
	Wave.CrowdQueue.SetNum(Wave.CrowdQueue.Num() - Placed, EAllowShrinking::No);
	Wave.CrowdSpawned += Placed;
	InOutRoom -= Placed;
	if (Placed < Want && N < Want)
	{
		Wave.bCrowdHeld = true; // the cap stopped it: the rest waits for room
	}
	Wave.CrowdNextAt += Gap * Placed;
}

void UGSWaveDirector::HandleCrowdKilled(const FVector& Location, AActor* Killer, int32 Round)
{
	if (FGSRoundWave* Wave = Round > 0 ? FindRoundWaveMutable(Round) : nullptr)
	{
		++Wave->CrowdKilled;
		CheckRound(*Wave);
		FlushEvents();
	}
}

int32 UGSWaveDirector::GetAliveOfType(const UGSEnemyData* Data) const
{
	int32 Count = 0;
	for (const FGSRoundWave& Wave : ActiveRounds)
	{
		for (const TWeakObjectPtr<AGSEnemyCharacter>& Enemy : Wave.Enemies)
		{
			Count += (Enemy.IsValid() && Enemy->GetEnemyData() == Data) ? 1 : 0;
		}
	}
	for (const FGSPendingSpawn& Pending : PendingSpawns)
	{
		Count += Pending.EnemyData == Data ? 1 : 0;
	}
	return Count;
}

int32 UGSWaveDirector::GetRoomForNext(const FGSRoundWave& Wave, bool* bOutTypeLimited) const
{
	if (bOutTypeLimited)
	{
		*bOutTypeLimited = false;
	}
	int32 Room = GetMaxAlive() - (GetAlive() + GetPending());
	const UGSEnemyData* Next = Wave.Queue.IsEmpty() ? nullptr : Wave.Queue.Last().Get();
	if (Next && Next->MaxAliveOfType > 0)
	{
		const int32 TypeRoom = Next->MaxAliveOfType - GetAliveOfType(Next);
		if (TypeRoom < Room)
		{
			Room = TypeRoom;
			if (bOutTypeLimited)
			{
				*bOutTypeLimited = Room <= 0;
			}
		}
	}
	return FMath::Max(0, Room);
}

bool UGSWaveDirector::BringForwardArrivalWithRoom(FGSRoundWave& Wave)
{
	if (Wave.Queue.IsEmpty() || GetMaxAlive() - (GetAlive() + GetPending()) <= 0)
	{
		return false; // the alive cap holds every special back
	}
	if (Wave.ArrivalSizes.IsEmpty())
	{
		Wave.ArrivalSizes.Init(1, Wave.Queue.Num()); // a queue filled without arrivals: one enemy each
	}
	auto HasTypeRoom = [this](const UGSEnemyData* Data)
	{
		return !Data || Data->MaxAliveOfType <= 0 || GetAliveOfType(Data) < Data->MaxAliveOfType;
	};
	const UGSEnemyData* Next = Wave.Queue.Last();
	if (HasTypeRoom(Next))
	{
		return false;
	}
	// Walk the arrivals from the back (the nearest in line first); each covers a block of the queue's entries.
	int32 End = Wave.Queue.Num();
	for (int32 Arrival = Wave.ArrivalSizes.Num() - 1; Arrival >= 0; --Arrival)
	{
		const int32 Size = FMath::Clamp(Wave.ArrivalSizes[Arrival], 1, End);
		const int32 Start = End - Size;
		const UGSEnemyData* Data = Wave.Queue[Start];
		if (Data != Next && HasTypeRoom(Data))
		{
			// Move the block (and its size) to the back; the others keep their order.
			TArray<TObjectPtr<UGSEnemyData>> Block;
			Block.Append(&Wave.Queue[Start], Size);
			Wave.Queue.RemoveAt(Start, Size, EAllowShrinking::No);
			Wave.Queue.Append(Block);
			Wave.ArrivalSizes.RemoveAt(Arrival, 1, EAllowShrinking::No);
			Wave.ArrivalSizes.Add(Size);
			const bool bFirst = !RoundsLoggedBroughtForward.Contains(Wave.Round);
			RoundsLoggedBroughtForward.Add(Wave.Round);
			if (bFirst)
			{
				UE_LOG(LogBanditBaller, Log, TEXT("[wave] Round %d: %s at its limit %d alive; %d x %s from further back comes first."),
					Wave.Round, *WaveEnemyShortName(Next), Next->MaxAliveOfType, Size, *WaveEnemyShortName(Data));
			}
			else
			{
				UE_LOG(LogBanditBaller, Verbose, TEXT("[wave] Round %d: %s at its limit; %d x %s from further back comes first."),
					Wave.Round, *WaveEnemyShortName(Next), Size, *WaveEnemyShortName(Data));
			}
			return true;
		}
		End = Start;
	}
	return false;
}

bool UGSWaveDirector::AddToQueueBackForTest(int32 Round, UGSEnemyData* Data)
{
	FGSRoundWave* Wave = FindRoundWaveMutable(Round);
	if (!Wave || !Data)
	{
		return false;
	}
	if (Wave->ArrivalSizes.IsEmpty() && !Wave->Queue.IsEmpty())
	{
		Wave->ArrivalSizes.Init(1, Wave->Queue.Num());
	}
	Wave->Queue.Insert(Data, 0);
	Wave->ArrivalSizes.Insert(1, 0);
	++Wave->Total;
	++Wave->Arrivals;
	UpdateTickEnabled();
	return true;
}

int32 UGSWaveDirector::SpawnOne(FGSRoundWave& Wave, double DueTime, int32 Room, bool& bOutWholeArrival)
{
	bOutWholeArrival = true;
	UWorld* World = GetWorld();
	if (!World || Wave.Queue.IsEmpty() || Room <= 0)
	{
		return 0;
	}
	if (Wave.ArrivalSizes.IsEmpty())
	{
		Wave.ArrivalSizes.Init(1, Wave.Queue.Num()); // a queue filled without arrivals: one enemy each
	}
	// Spawn around a random living player.
	TArray<APlayerController*> Living;
	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		APawn* Pawn = It->Get() ? It->Get()->GetPawn() : nullptr;
		const UGSHealthComponent* Health = UGSHealthComponent::FindHealthComponent(Pawn);
		if (Pawn && (!Health || !Health->IsDead()))
		{
			Living.Add(It->Get());
		}
	}
	if (Living.IsEmpty())
	{
		return 0;
	}
	APlayerController* Target = Living[UGSRunRandom::RandRange(this, 0, Living.Num() - 1)];
	const FVector PlayerLocation = Target->GetPawn()->GetActorLocation();
	// A type with its own spawn ring (the Sniper, Prompt 65) arrives in it.
	const UGSEnemyData* NextData = Wave.Queue.Last();
	const TArray<FGSSpawnPoint> Points = UGSSpawnLocationFinder::FindSpawnLocations(Target, 1, nullptr,
		NextData ? NextData->SpawnRingMin : 0.f, NextData ? NextData->SpawnRingMax : 0.f);
	if (Points.IsEmpty())
	{
		return 0;
	}
	const FGSSpawnPoint& Point = Points[0];
	const UGSWaveSettings& Settings = GetSettings();
	const double Now = World->GetTimeSeconds();

	// The arrival: one enemy, or a pack (all of the same type) around the point. At most Room of it; the rest stays queued
	// as the next arrival.
	UGSEnemyData* Data = Wave.Queue.Last();
	const int32 ArrivalSize = FMath::Max(1, Wave.ArrivalSizes.Last());
	const int32 Count = FMath::Min3(ArrivalSize, Room, Wave.Queue.Num());
	const float Spread = Data ? Data->PackSpread : 0.f;
	const float StartAngle = ArrivalSize > 1 ? UGSRunRandom::FRandRange(this, 0.f, 2.f * PI) : 0.f;
	const UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);

	for (int32 Member = 0; Member < Count; ++Member)
	{
		// The first on the point, the others evenly round it at PackSpread, each projected onto the NavMesh.
		FVector Location = Point.Location;
		if (Member > 0 && Spread > 0.f)
		{
			const float Angle = StartAngle + 2.f * PI * static_cast<float>(Member - 1) / static_cast<float>(FMath::Max(1, ArrivalSize - 1));
			const FVector Desired = Point.Location + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.f) * Spread;
			FNavLocation OnNav;
			if (NavSys && NavSys->ProjectPointToNavigation(Desired, OnNav, FVector(60.f, 60.f, 250.f)))
			{
				Location = OnNav.Location;
			}
		}

		FGSPendingSpawn& Pending = PendingSpawns.AddDefaulted_GetRef();
		Pending.EnemyData = Wave.Queue.Pop();
		Pending.Location = Location;
		Pending.FaceTowards = PlayerLocation;
		Pending.SpawnAt = Now + Settings.SpawnTelegraphTime;
		Pending.Round = Wave.Round;
		++Wave.Pending;

		if (Settings.SpawnTelegraphTime > 0.f)
		{
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			if (AGSSpawnTelegraph* Telegraph = World->SpawnActor<AGSSpawnTelegraph>(AGSSpawnTelegraph::StaticClass(), Location, FRotator::ZeroRotator, Params))
			{
				Telegraph->Initialize(Settings.TelegraphMaterial, Settings.SpawnTelegraphTime);
				Pending.Telegraph = Telegraph;
			}
		}
	}

	// One arrival in the stream: one spawn time, one spawn point in the stats.
	Wave.ArrivalSizes.Last() -= Count;
	if (Wave.ArrivalSizes.Last() <= 0)
	{
		Wave.ArrivalSizes.Pop();
	}
	bOutWholeArrival = Count >= ArrivalSize;
	Wave.SpawnTimes.Add(Now);
	Wave.OnScreenSpawns += Point.bOnScreen ? 1 : 0;
	Wave.FallbackSpawns += Point.bFallback ? 1 : 0;
	Wave.MinSpawnDistance = FMath::Min(Wave.MinSpawnDistance, Point.DistanceToPlayer);
	Wave.MaxSpawnDistance = FMath::Max(Wave.MaxSpawnDistance, Point.DistanceToPlayer);
	UE_LOG(LogBanditBaller, Verbose, TEXT("[wave] Round %d t=%.2f s (due %.2f): telegraph %d x %s %.1f m%s%s%s | %d/%d placed, alive %d (all rounds), pending %d"),
		Wave.Round, Now - Wave.StartTime, DueTime - Wave.StartTime, Count, *WaveEnemyShortName(Data), Point.DistanceToPlayer / 100.f,
		Point.bOnScreen ? TEXT(" ON-SCREEN") : TEXT(""), Point.bFallback ? TEXT(" FALLBACK") : TEXT(""),
		bOutWholeArrival ? TEXT("") : TEXT(" (pack cut short by a cap; the rest follows)"), Wave.Total - Wave.Queue.Num(), Wave.Total,
		GetAlive(), GetPending());
	return Count;
}

void UGSWaveDirector::ResolvePendingSpawns()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	const double Now = World->GetTimeSeconds();
	for (int32 Index = 0; Index < PendingSpawns.Num();)
	{
		FGSPendingSpawn& Pending = PendingSpawns[Index];
		if (Pending.SpawnAt > Now)
		{
			++Index;
			continue;
		}
		if (AGSSpawnTelegraph* Telegraph = Pending.Telegraph.Get())
		{
			Telegraph->Destroy();
		}
		FGSRoundWave* Wave = FindRoundWaveMutable(Pending.Round);
		if (Wave)
		{
			--Wave->Pending;
			if (AGSEnemyCharacter* Enemy = AGSEnemyCharacter::SpawnEnemy(World, Pending.EnemyData, Pending.Location, Pending.FaceTowards, Wave->Round))
			{
				Enemy->OnDestroyed.AddDynamic(this, &UGSWaveDirector::HandleEnemyDestroyed);
				Wave->Enemies.Add(Enemy);
				++Wave->Spawned;
				Wave->PeakAlive = FMath::Max(Wave->PeakAlive, Wave->GetAlive());
			}
			else
			{
				Wave->Queue.Add(Pending.EnemyData); // retry when it is next due (as an arrival of its own)
				Wave->ArrivalSizes.Add(1);
			}
		}
		PendingSpawns.RemoveAt(Index);
	}
	PushCounts();
}

void UGSWaveDirector::CheckRound(FGSRoundWave& Wave)
{
	if (!Wave.bRollOverSent && IsRollOverReady(Wave.Round))
	{
		Wave.bRollOverSent = true;
		QueuedRollOvers.AddUnique(Wave.Round);
	}
	// Prompt 64c: the round clears with its crowd (its specials may still be alive or to come: it stays open for them),
	// and leaves the open rounds once everything is gone.
	if (!Wave.bCleared && Wave.IsClearReached())
	{
		Wave.bCleared = true;
		QueuedClears.AddUnique(Wave.Round);
	}
	if (Wave.bCleared && Wave.IsFinished())
	{
		QueuedRetires.AddUnique(Wave.Round);
	}
}

void UGSWaveDirector::FlushEvents()
{
	if (bFlushing)
	{
		return; // a handler started a round mid-flush: the outer flush sends the rest
	}
	bFlushing = true;
	for (int32 Pass = 0; Pass < 16 && (QueuedClears.Num() > 0 || QueuedRollOvers.Num() > 0 || QueuedRetires.Num() > 0); ++Pass)
	{
		// Finished rounds leave first, so handlers see a consistent director (and may start the next round).
		const TArray<int32> Clears = MoveTemp(QueuedClears);
		const TArray<int32> RollOvers = MoveTemp(QueuedRollOvers);
		const TArray<int32> Retires = MoveTemp(QueuedRetires);
		QueuedClears.Reset();
		QueuedRollOvers.Reset();
		QueuedRetires.Reset();
		for (const int32 Round : Clears)
		{
			if (const FGSRoundWave* Wave = FindRoundWave(Round))
			{
				LogRoundFinished(*Wave);
			}
		}
		for (const int32 Round : Retires)
		{
			if (const FGSRoundWave* Wave = FindRoundWave(Round))
			{
				if (!Clears.Contains(Round))
				{
					UE_LOG(LogBanditBaller, Log, TEXT("[wave] Round %d's last special is gone (%.1f s after its start): %d killed, %d lost."), Round,
						GetWorld()->GetTimeSeconds() - Wave->StartTime, Wave->Killed, Wave->Lost);
				}
				LastFinished = *Wave;
				ActiveRounds.RemoveAll([Round](const FGSRoundWave& W) { return W.Round == Round; });
			}
		}
		PushCounts();
		UpdateTickEnabled();
		for (const int32 Round : Clears)
		{
			OnRoundCleared.Broadcast(Round);
		}
		for (const int32 Round : RollOvers)
		{
			OnRollOverReady.Broadcast(Round);
		}
	}
	bFlushing = false;
	PushCounts();
}

void UGSWaveDirector::LogRoundFinished(const FGSRoundWave& Wave) const
{
	UE_LOG(LogBanditBaller, Log, TEXT("[wave] Round %d cleared in %.1f s: %d light cops killed, %d lost; %d specials killed, %d lost, %d still to beat, peak alive %d | specials' spawns: one every %.2f s, closest %.1f m, on-screen %d, fallback %d"),
		Wave.Round, GetWorld()->GetTimeSeconds() - Wave.StartTime, Wave.CrowdKilled, Wave.CrowdLost, Wave.Killed, Wave.Lost, Wave.GetSpecialsRemaining(),
		Wave.PeakAlive, Wave.Gap, Wave.GetClosestSpawnDistance() / 100.f, Wave.OnScreenSpawns, Wave.FallbackSpawns);
}

void UGSWaveDirector::HandleEnemyKilled(AActor* Enemy, AActor* Killer)
{
	const AGSEnemyCharacter* EnemyCharacter = Cast<AGSEnemyCharacter>(Enemy);
	FGSRoundWave* Wave = EnemyCharacter ? FindRoundWaveMutable(EnemyCharacter->GetWaveRound()) : nullptr;
	if (Wave && Wave->Enemies.RemoveAll([Enemy](const TWeakObjectPtr<AGSEnemyCharacter>& E) { return E.Get() == Enemy; }) > 0)
	{
		++Wave->Killed;
		CheckRound(*Wave);
		FlushEvents();
	}
}

void UGSWaveDirector::HandleEnemyDestroyed(AActor* DestroyedActor)
{
	// Still tracked means it left without dying (e.g. fell out of the world).
	const AGSEnemyCharacter* EnemyCharacter = Cast<AGSEnemyCharacter>(DestroyedActor);
	FGSRoundWave* Wave = EnemyCharacter ? FindRoundWaveMutable(EnemyCharacter->GetWaveRound()) : nullptr;
	if (Wave && Wave->Enemies.RemoveAll([DestroyedActor](const TWeakObjectPtr<AGSEnemyCharacter>& E) { return E.Get() == DestroyedActor; }) > 0)
	{
		++Wave->Lost;
		UE_LOG(LogBanditBaller, Warning, TEXT("[wave] %s (round %d) was removed without dying; not counted as a kill."), *GetNameSafe(DestroyedActor), Wave->Round);
		CheckRound(*Wave);
		FlushEvents();
	}
}

void UGSWaveDirector::PushCounts() const
{
	const UWorld* World = GetWorld();
	if (AGSGameState* GameState = World ? World->GetGameState<AGSGameState>() : nullptr)
	{
		const UGSCrowdSubsystem* Crowd = UGSCrowdSubsystem::Get(this);
		GameState->SetWaveCounts(GetTotal(), GetRemaining(), GetAlive(), Crowd ? Crowd->GetNumCops() : 0);
	}
}

int32 UGSWaveDirector::SpawnNextCrowdNow(int32 Count)
{
	const int32 Newest = GetNewestRound();
	FGSRoundWave* Wave = Newest > 0 ? FindRoundWaveMutable(Newest) : nullptr;
	UGSCrowdSubsystem* Crowd = UGSCrowdSubsystem::Get(this);
	APlayerController* Target = PickLivingPlayer();
	if (!Wave || !Crowd || !Target)
	{
		return 0;
	}
	const int32 N = FMath::Min3(Count, Wave->CrowdQueue.Num(), FMath::Max(0, GetCrowdCap() - Crowd->GetNumRoundCops()));
	TArray<uint8> Batch;
	for (int32 i = 0; i < N; ++i)
	{
		Batch.Add(Wave->CrowdQueue[Wave->CrowdQueue.Num() - 1 - i]);
	}
	FRandomStream& Stream = CrowdStreams.FindOrAdd(Wave->Round, UGSRunRandom::MakeRoundStream(this, 100000 + Wave->Round));
	const int32 Placed = Crowd->SpawnRoundCops(Target, Wave->Round, Batch, Stream);
	Wave->CrowdQueue.SetNum(Wave->CrowdQueue.Num() - Placed, EAllowShrinking::No);
	Wave->CrowdSpawned += Placed;
	PushCounts();
	return Placed;
}
