// BanditBaller

#include "GSRunStats.h"
#include "BanditBaller.h"
#include "GameFramework/GameStateBase.h"
#include "GSGameplayTags.h"
#include "GSPoker.h"
#include "Net/UnrealNetwork.h"

EGSDamageSource GSDamageSource::FromTags(const FGameplayTagContainer& Tags)
{
	if (Tags.HasTagExact(GSGameplayTags::Damage_Source_Gun)) { return EGSDamageSource::Gun; }
	if (Tags.HasTagExact(GSGameplayTags::Damage_Source_FloatingGun)) { return EGSDamageSource::FloatingGun; }
	if (Tags.HasTagExact(GSGameplayTags::Damage_Source_RazorCards)) { return EGSDamageSource::RazorCards; }
	if (Tags.HasTagExact(GSGameplayTags::Damage_Source_BarbedWire)) { return EGSDamageSource::BarbedWire; }
	if (Tags.HasTagExact(GSGameplayTags::Damage_Source_PowderKeg)) { return EGSDamageSource::PowderKeg; }
	if (Tags.HasTagExact(GSGameplayTags::Damage_Source_Dynamite)) { return EGSDamageSource::Dynamite; }
	if (Tags.HasTagExact(GSGameplayTags::Damage_Source_LuckyCoin)) { return EGSDamageSource::LuckyCoin; }
	if (Tags.HasTagExact(GSGameplayTags::Damage_Source_Molotov)) { return EGSDamageSource::Molotov; }
	if (Tags.HasTagExact(GSGameplayTags::Damage_Source_Tomahawk)) { return EGSDamageSource::Tomahawk; }
	if (Tags.HasTagExact(GSGameplayTags::Damage_Source_DroneBlast)) { return EGSDamageSource::DroneBlast; }
	if (Tags.HasTagExact(GSGameplayTags::Damage_Source_SpikedJacket)) { return EGSDamageSource::SpikedJacket; }
	if (Tags.HasTagExact(GSGameplayTags::Damage_Source_Trample)) { return EGSDamageSource::Trample; }
	return EGSDamageSource::Other;
}

const TCHAR* GSDamageSource::GetName(EGSDamageSource Source)
{
	switch (Source)
	{
	case EGSDamageSource::Gun: return TEXT("rifle/pistol");
	case EGSDamageSource::FloatingGun: return TEXT("Floating Gun");
	case EGSDamageSource::RazorCards: return TEXT("Razor Cards");
	case EGSDamageSource::BarbedWire: return TEXT("Barbed Wire");
	case EGSDamageSource::PowderKeg: return TEXT("Powder Keg");
	case EGSDamageSource::Dynamite: return TEXT("Dynamite");
	case EGSDamageSource::LuckyCoin: return TEXT("Lucky Coin");
	case EGSDamageSource::Molotov: return TEXT("Molotov");
	case EGSDamageSource::Tomahawk: return TEXT("Tomahawk");
	case EGSDamageSource::DroneBlast: return TEXT("Drone blast");
	case EGSDamageSource::SpikedJacket: return TEXT("Spiked Jacket");
	case EGSDamageSource::Trample: return TEXT("Trample");
	default: return TEXT("other");
	}
}

const TCHAR* GSHealSource::GetName(EGSHealSource Source)
{
	switch (Source)
	{
	case EGSHealSource::Orb: return TEXT("orbs");
	case EGSHealSource::LevelUp: return TEXT("level-ups");
	case EGSHealSource::Regen: return TEXT("Regen");
	case EGSHealSource::Leech: return TEXT("Leech");
	default: return TEXT("other");
	}
}

void FGSNamedAmounts::Add(const FString& Name, float Amount)
{
	int32 Index = Names.IndexOfByKey(Name);
	if (Index == INDEX_NONE)
	{
		Index = Names.Add(Name);
		Amounts.Add(0.f);
		Counts.Add(0);
	}
	Amounts[Index] += Amount;
	++Counts[Index];
}

float FGSNamedAmounts::GetTotal() const
{
	float Total = 0.f;
	for (const float Amount : Amounts)
	{
		Total += Amount;
	}
	return Total;
}

float FGSNamedAmounts::Get(const FString& Name) const
{
	const int32 Index = Names.IndexOfByKey(Name);
	return Index != INDEX_NONE ? Amounts[Index] : 0.f;
}

FString FGSNamedAmounts::Describe(bool bCounts) const
{
	FString Text;
	for (int32 Index = 0; Index < Names.Num(); ++Index)
	{
		Text += FString::Printf(TEXT("%s%s %.0f"), Text.IsEmpty() ? TEXT("") : TEXT(", "), *Names[Index], Amounts[Index]);
		if (bCounts)
		{
			Text += FString::Printf(TEXT(" (%d hit%s)"), Counts[Index], Counts[Index] == 1 ? TEXT("") : TEXT("s"));
		}
	}
	return Text.IsEmpty() ? FString(TEXT("none")) : Text;
}

namespace GSRunStatsLocal
{
	/** Seconds of hits and Health samples kept for the run log's end (it shows the last 5 s). */
	constexpr double RunStatsRecentKeepSeconds = 10.0;
}

FString UGSRunStats::DescribeDamageBySource(const float* BySource) const
{
	FString Text;
	for (int32 Index = 0; Index < GSDamageSource::Num; ++Index)
	{
		if (BySource[Index] > 0.f)
		{
			Text += FString::Printf(TEXT("%s%s %.0f"), Text.IsEmpty() ? TEXT("") : TEXT(", "), GSDamageSource::GetName(static_cast<EGSDamageSource>(Index)), BySource[Index]);
		}
	}
	return Text.IsEmpty() ? FString(TEXT("none")) : Text;
}

UGSRunStats::UGSRunStats()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UGSRunStats::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UGSRunStats, RoundsCleared);
	DOREPLIFETIME(UGSRunStats, TotalKills);
	DOREPLIFETIME(UGSRunStats, KillsByType);
	DOREPLIFETIME(UGSRunStats, CashEarned);
	DOREPLIFETIME(UGSRunStats, CashSpent);
	DOREPLIFETIME(UGSRunStats, DamageDealt);
	DOREPLIFETIME(UGSRunStats, DamageTaken);
	DOREPLIFETIME(UGSRunStats, XPEarned);
	DOREPLIFETIME(UGSRunStats, LevelReached);
	DOREPLIFETIME(UGSRunStats, RunStartTime);
	DOREPLIFETIME(UGSRunStats, RunEndTime);
}

bool UGSRunStats::CanWrite() const
{
	return GetOwner() && GetOwner()->HasAuthority();
}

void UGSRunStats::Changed()
{
	OnStatsChanged.Broadcast();
}

void UGSRunStats::OnRep_Stats()
{
	OnStatsChanged.Broadcast();
}

void UGSRunStats::ResetStats(double InRunStartTime)
{
	if (!CanWrite())
	{
		return;
	}
	RoundsCleared = 0;
	TotalKills = 0;
	KillsByType.Reset();
	CashEarned = 0;
	CashSpent = 0;
	CashBanked = 0;
	SlotSpins = 0;
	SlotCashSpent = 0;
	SlotCashWon = 0;
	SlotItemsWon = 0;
	BlackjackDeals = 0;
	BlackjackCashStaked = 0;
	BlackjackCashWon = 0;
	BlackjackItemsWon = 0;
	BookieBets = 0;
	BookieBetsWon = 0;
	BookieCashStaked = 0;
	PokerHands = 0;
	BestPokerHand = 0;
	RouletteSpins = 0;
	RouletteCashStaked = 0;
	RouletteItemsWon = 0;
	DamageDealt = 0.f;
	DamageTaken = 0.f;
	XPEarned = 0;
	LevelReached = 1;
	BestCombo = 0;
	HealthOrbsCollected = 0;
	HealthHealedByOrbs = 0.f;
	HealthOrbsDropped = 0;
	FMemory::Memzero(DamageDealtBySource);
	LightKills = 0;
	SpecialKills = 0;
	FMemory::Memzero(KillsBySource);
	DamageTakenBySource.Reset();
	ShieldBlocks = 0;
	FMemory::Memzero(HealBySource);
	CheatsUsed.Reset();
	CheatCounts.Reset();
	ItemsByGame.Reset();
	AutoPlaySeconds = 0.f;
	Samples.Reset();
	RecentDamageTaken.Reset();
	RecentHealth.Reset();
	BlackjackDealStake = 0;
	PendingBookieRound = 0;
	PendingBookieIndex = INDEX_NONE;
	PendingRouletteRound = 0;
	PendingRouletteIndex = INDEX_NONE;
	bDied = false;
	DeathGuardsNear = 0;
	DeathSpecialsNear = 0;
	DeathOpenRounds.Reset();
	Rounds.Reset();
	LastRoundClearPayout = FGSRoundClearPayout();
	RunStartTime = InRunStartTime;
	RunEndTime = 0.0;
	Changed();
}

const FGSRoundStats* UGSRunStats::FindRound(int32 Round) const
{
	// The newest record of that number (gs.Round.Set can replay a round).
	for (int32 Index = Rounds.Num() - 1; Index >= 0; --Index)
	{
		if (Rounds[Index].Round == Round)
		{
			return &Rounds[Index];
		}
	}
	return nullptr;
}

const FGSRoundStats& UGSRunStats::GetCurrentRound() const
{
	static const FGSRoundStats Empty;
	return Rounds.IsEmpty() ? Empty : Rounds.Last();
}

int32 UGSRunStats::ResolveRound(int32 Round) const
{
	if (Round > 0 && FindRound(Round))
	{
		return Round;
	}
	return Rounds.IsEmpty() ? 0 : Rounds.Last().Round;
}

FGSRoundStats* UGSRunStats::FindRoundForStats(int32 Round)
{
	const int32 Resolved = ResolveRound(Round);
	return Resolved > 0 ? const_cast<FGSRoundStats*>(FindRound(Resolved)) : nullptr;
}

TArray<int32> UGSRunStats::GetOpenRounds() const
{
	TArray<int32> Open;
	for (const FGSRoundStats& Record : Rounds)
	{
		if (Record.bOpen)
		{
			Open.Add(Record.Round);
		}
	}
	return Open;
}

void UGSRunStats::RecordRoundCleared(int32 Round)
{
	if (!CanWrite())
	{
		return;
	}
	++RoundsCleared;
	if (FGSRoundStats* Record = const_cast<FGSRoundStats*>(FindRound(Round)))
	{
		Record->bCleared = true;
		Record->bOpen = false;
		const AGameStateBase* GameState = Cast<AGameStateBase>(GetOwner());
		Record->ClearedAt = GameState ? GameState->GetServerWorldTimeSeconds() : 0.0;
	}
	Changed();
}

void UGSRunStats::RecordKill(FName EnemyType, int32 Round)
{
	if (!CanWrite())
	{
		return;
	}
	++TotalKills;
	if (FGSRoundStats* Record = FindRoundForStats(Round))
	{
		++Record->Kills;
	}
	FGSEnemyKillCount* Entry = KillsByType.FindByPredicate([EnemyType](const FGSEnemyKillCount& Kill) { return Kill.EnemyType == EnemyType; });
	if (!Entry)
	{
		Entry = &KillsByType.AddDefaulted_GetRef();
		Entry->EnemyType = EnemyType;
	}
	++Entry->Count;
	Changed();
}

void UGSRunStats::AddCashEarned(int32 Amount, int32 Round)
{
	if (CanWrite() && Amount > 0)
	{
		CashEarned += Amount;
		if (FGSRoundStats* Record = FindRoundForStats(Round))
		{
			Record->CashCollected += Amount;
		}
		Changed();
	}
}

void UGSRunStats::AddCashSpent(int32 Amount)
{
	if (CanWrite() && Amount > 0)
	{
		CashSpent += Amount;
		Changed();
	}
}

void UGSRunStats::RecordCashBanked(int32 Amount)
{
	if (CanWrite())
	{
		CashBanked += FMath::Max(Amount, 0);
		Changed();
	}
}

void UGSRunStats::RecordSlotSpin(int32 Price, int32 CashWon, bool bItem)
{
	if (CanWrite())
	{
		++SlotSpins;
		SlotCashSpent += FMath::Max(Price, 0);
		SlotCashWon += FMath::Max(CashWon, 0);
		SlotItemsWon += bItem ? 1 : 0;
		AddGamble(FString::Printf(TEXT("Slots $%d: %s"), Price, CashWon > 0 ? *FString::Printf(TEXT("$%d back"), CashWon) : bItem ? TEXT("an item") : TEXT("nothing")));
		Changed();
	}
}

void UGSRunStats::RecordBlackjackStake(int32 Amount, bool bNewDeal)
{
	if (CanWrite())
	{
		BlackjackDeals += bNewDeal ? 1 : 0;
		BlackjackCashStaked += FMath::Max(Amount, 0);
		BlackjackDealStake = (bNewDeal ? 0 : BlackjackDealStake) + FMath::Max(Amount, 0);
		Changed();
	}
}

void UGSRunStats::RecordBlackjackPayout(int32 CashWon, int32 ItemsWon)
{
	if (CanWrite())
	{
		BlackjackCashWon += FMath::Max(CashWon, 0);
		BlackjackItemsWon += FMath::Max(ItemsWon, 0);
		FString Result = ItemsWon > 0 ? FString::Printf(TEXT("%d item%s"), ItemsWon, ItemsWon == 1 ? TEXT("") : TEXT("s")) : FString();
		if (CashWon > 0)
		{
			Result += FString::Printf(TEXT("%s$%d back"), Result.IsEmpty() ? TEXT("") : TEXT(" and "), CashWon);
		}
		AddGamble(FString::Printf(TEXT("Blackjack $%d: %s"), BlackjackDealStake, Result.IsEmpty() ? TEXT("lost") : *Result));
		BlackjackDealStake = 0;
		Changed();
	}
}

void UGSRunStats::AddDamageDealt(float Amount, EGSDamageSource Source, int32 Round)
{
	if (CanWrite() && Amount > 0.f)
	{
		const int32 Index = FMath::Clamp(static_cast<int32>(Source), 0, GSDamageSource::Num - 1);
		DamageDealt += Amount;
		DamageDealtBySource[Index] += Amount;
		if (FGSRoundStats* Record = FindRoundForStats(Round))
		{
			Record->DamageBySource[Index] += Amount;
		}
		Changed();
	}
}

void UGSRunStats::RecordHealthOrbDropped(int32 Round)
{
	if (CanWrite())
	{
		++HealthOrbsDropped;
		if (FGSRoundStats* Record = FindRoundForStats(Round))
		{
			++Record->HealthOrbsDropped;
		}
		Changed();
	}
}

void UGSRunStats::AddDamageTaken(float Amount)
{
	if (CanWrite() && Amount > 0.f)
	{
		DamageTaken += Amount;
		// Every open round: a hit while two rounds overlap costs both their no-damage bonus.
		for (FGSRoundStats& Record : Rounds)
		{
			if (Record.bOpen)
			{
				Record.DamageTaken += Amount;
			}
		}
		Changed();
	}
}

void UGSRunStats::AddXPEarned(int32 Amount, int32 Round)
{
	if (CanWrite() && Amount > 0)
	{
		XPEarned = static_cast<int32>(FMath::Min<int64>(static_cast<int64>(XPEarned) + Amount, MAX_int32));
		if (FGSRoundStats* Record = FindRoundForStats(Round))
		{
			Record->XPEarned = static_cast<int32>(FMath::Min<int64>(static_cast<int64>(Record->XPEarned) + Amount, MAX_int32));
		}
		Changed();
	}
}

void UGSRunStats::BeginRound(int32 Round)
{
	if (!CanWrite() || Round <= 0)
	{
		return;
	}
	if (FGSRoundStats* Existing = const_cast<FGSRoundStats*>(FindRound(Round)); Existing && Existing->bOpen && !Existing->bCleared
		&& Existing->CombatStartTime < 0.0)
	{
		Changed(); // already opened (round 1's PreRound) and not started yet: keep it
		return;
	}
	FGSRoundStats& Record = Rounds.AddDefaulted_GetRef();
	Record.Round = Round;
	Record.bOpen = true;
	Changed();
}

void UGSRunStats::RecordCombatStarted(int32 Round, double Time, int32 WaveEnemies)
{
	if (!CanWrite())
	{
		return;
	}
	FGSRoundStats* Record = const_cast<FGSRoundStats*>(FindRound(Round));
	if (!Record || !Record->bOpen)
	{
		BeginRound(Round);
		Record = const_cast<FGSRoundStats*>(FindRound(Round));
	}
	if (Record)
	{
		Record->CombatStartTime = Time;
		Record->WaveEnemies = WaveEnemies;
	}
	Changed();
}

void UGSRunStats::CloseOpenRounds()
{
	if (!CanWrite())
	{
		return;
	}
	for (FGSRoundStats& Record : Rounds)
	{
		Record.bOpen = false;
	}
	Changed();
}

void UGSRunStats::RecordRoundClearPayout(const FGSRoundClearPayout& Payout)
{
	if (CanWrite())
	{
		LastRoundClearPayout = Payout;
		if (FGSRoundStats* Record = const_cast<FGSRoundStats*>(FindRound(Payout.Round)))
		{
			Record->Payout = Payout;
		}
		CashEarned += Payout.GetTotal();
		Changed();
		OnRoundClearPaid.Broadcast(Payout);
	}
}

void UGSRunStats::RecordLevelReached(int32 Level)
{
	if (CanWrite() && Level > LevelReached)
	{
		LevelReached = Level;
		Changed();
	}
}

void UGSRunStats::RecordCombo(int32 Count)
{
	if (CanWrite() && Count > BestCombo)
	{
		BestCombo = Count;
		Changed();
	}
}

void UGSRunStats::RecordHealthOrbCollected(float Healed, int32 Round)
{
	if (CanWrite())
	{
		++HealthOrbsCollected;
		HealthHealedByOrbs += FMath::Max(Healed, 0.f);
		if (FGSRoundStats* Record = FindRoundForStats(Round))
		{
			++Record->HealthOrbsCollected;
			Record->HealthHealedByOrbs += FMath::Max(Healed, 0.f);
		}
		Changed();
	}
}

void UGSRunStats::EndRun(double InRunEndTime)
{
	if (CanWrite() && RunEndTime <= 0.0)
	{
		RunEndTime = InRunEndTime;
		Changed();
	}
}

int32 UGSRunStats::GetKillsOf(FName EnemyType) const
{
	const FGSEnemyKillCount* Entry = KillsByType.FindByPredicate([EnemyType](const FGSEnemyKillCount& Kill) { return Kill.EnemyType == EnemyType; });
	return Entry ? Entry->Count : 0;
}

float UGSRunStats::GetRunTime() const
{
	if (RunEndTime > 0.0)
	{
		return static_cast<float>(RunEndTime - RunStartTime);
	}
	const AGameStateBase* GameState = Cast<AGameStateBase>(GetOwner());
	const double Now = GameState ? GameState->GetServerWorldTimeSeconds() : 0.0;
	return FMath::Max(0.f, static_cast<float>(Now - RunStartTime));
}

FString UGSRunStats::ToDebugString() const
{
	const float Seconds = GetRunTime();
	FString Kills;
	for (const FGSEnemyKillCount& Kill : KillsByType)
	{
		Kills += FString::Printf(TEXT("%s%s %d"), Kills.IsEmpty() ? TEXT("") : TEXT(", "), *Kill.EnemyType.ToString(), Kill.Count);
	}
	const FGSRoundClearPayout& Payout = LastRoundClearPayout;
	const FString RoundLines = FString::Printf(
		TEXT("\nThis round:     round %d, %d kills, $%d collected, %d XP, %.0f damage taken\n")
		TEXT("Last clear bonus: %s"),
		GetCurrentRound().Round, GetCurrentRound().Kills, GetCurrentRound().CashCollected, GetCurrentRound().XPEarned, GetCurrentRound().DamageTaken,
		Payout.Round > 0
			? *FString::Printf(TEXT("round %d, $%d (base %d, no damage %d, fast clear %d; %.1f s of %.1f s)"), Payout.Round, Payout.GetTotal(),
				Payout.BaseBonus, Payout.NoDamageBonus, Payout.FastClearBonus, Payout.ClearTime, Payout.FastClearTime)
			: TEXT("none yet"));
	return FString::Printf(
		TEXT("Run time:       %d:%02d (%.1f s)%s\n")
		TEXT("Rounds cleared: %d\n")
		TEXT("Kills:          %d (%s)\n")
		TEXT("Cash earned:    %d\n")
		TEXT("Cash spent:     %d\n")
		TEXT("Slot machines:  %d spins, $%d bet, $%d won, %d items\n")
		TEXT("Blackjack:      %d deals, $%d staked, $%d won, %d items\n")
		TEXT("Bookie:         %d bets, %d won, $%d staked\n")
		TEXT("Poker:          %d hands, best %s\n")
		TEXT("Roulette:       %d spins, $%d staked, %d items\n")
		TEXT("Damage dealt:   %.0f\n")
		TEXT("Damage taken:   %.0f\n")
		TEXT("XP earned:      %d\n")
		TEXT("Level reached:  %d\n")
		TEXT("Best combo:     %d\n")
		TEXT("Damage by source: %s\n")
		TEXT("Health orbs:    %d dropped, %d collected, %.0f health healed%s"),
		FMath::FloorToInt(Seconds / 60.f), FMath::FloorToInt(FMath::Fmod(Seconds, 60.f)), Seconds, RunEndTime > 0.0 ? TEXT(" [ended]") : TEXT(""),
		RoundsCleared, TotalKills, Kills.IsEmpty() ? TEXT("none") : *Kills, CashEarned, CashSpent, SlotSpins, SlotCashSpent, SlotCashWon, SlotItemsWon, BlackjackDeals, BlackjackCashStaked, BlackjackCashWon, BlackjackItemsWon, BookieBets, BookieBetsWon, BookieCashStaked, PokerHands, *GSPoker::GetHandName(static_cast<EGSPokerHand>(BestPokerHand)), RouletteSpins, RouletteCashStaked, RouletteItemsWon, DamageDealt, DamageTaken, XPEarned, LevelReached,
		BestCombo, *DescribeDamageBySource(DamageDealtBySource), HealthOrbsDropped, HealthOrbsCollected, HealthHealedByOrbs, *RoundLines);
}

void UGSRunStats::RecordBookieBet(int32 Stake)
{
	if (CanWrite())
	{
		++BookieBets;
		BookieCashStaked += FMath::Max(Stake, 0);
		PendingBookieIndex = AddGamble(FString::Printf(TEXT("Bookie $%d: "), Stake));
		PendingBookieRound = Rounds.IsEmpty() ? 0 : Rounds.Last().Round;
		Changed();
	}
}

void UGSRunStats::RecordBookieResult(bool bWon)
{
	if (CanWrite())
	{
		BookieBetsWon += bWon ? 1 : 0;
		const int32 Newest = Rounds.IsEmpty() ? 0 : Rounds.Last().Round;
		FinishGamble(PendingBookieRound, PendingBookieIndex, FString::Printf(TEXT("%s%s"), bWon ? TEXT("won") : TEXT("lost"),
			Newest != PendingBookieRound ? *FString::Printf(TEXT(" (in round %d)"), Newest) : TEXT("")));
		PendingBookieIndex = INDEX_NONE;
		Changed();
	}
}

void UGSRunStats::RecordPokerHandIn(int32 Hand)
{
	if (CanWrite())
	{
		++PokerHands;
		BestPokerHand = FMath::Max(BestPokerHand, Hand);
		AddGamble(FString::Printf(TEXT("Poker (no stake): %s"), *GSPoker::GetHandName(static_cast<EGSPokerHand>(Hand))));
		Changed();
	}
}

void UGSRunStats::RecordRouletteSpin(int32 Stake)
{
	if (CanWrite())
	{
		++RouletteSpins;
		RouletteCashStaked += FMath::Max(Stake, 0);
		PendingRouletteIndex = AddGamble(FString::Printf(TEXT("Roulette $%d: "), Stake));
		PendingRouletteRound = Rounds.IsEmpty() ? 0 : Rounds.Last().Round;
		Changed();
	}
}

void UGSRunStats::RecordRouletteResult(int32 ItemsWon)
{
	if (CanWrite())
	{
		RouletteItemsWon += FMath::Max(ItemsWon, 0);
		FinishGamble(PendingRouletteRound, PendingRouletteIndex, ItemsWon > 0
			? FString::Printf(TEXT("%d item%s"), ItemsWon, ItemsWon == 1 ? TEXT("") : TEXT("s")) : FString(TEXT("nothing")));
		PendingRouletteIndex = INDEX_NONE;
		Changed();
	}
}

// ---------------------------------------------------------------------------
// Prompt 89: the run log
// ---------------------------------------------------------------------------

int32 UGSRunStats::AddGamble(const FString& Line)
{
	if (Rounds.IsEmpty())
	{
		return INDEX_NONE;
	}
	return Rounds.Last().Gambles.Add(Line);
}

void UGSRunStats::FinishGamble(int32 Round, int32 Index, const FString& Text)
{
	FGSRoundStats* Record = Round > 0 ? const_cast<FGSRoundStats*>(FindRound(Round)) : nullptr;
	if (Record && Record->Gambles.IsValidIndex(Index))
	{
		Record->Gambles[Index] += Text;
	}
}

double UGSRunStats::GetNow() const
{
	const AGameStateBase* GameState = Cast<AGameStateBase>(GetOwner());
	return GameState ? GameState->GetServerWorldTimeSeconds() : 0.0;
}

void UGSRunStats::PruneRecent(double Now)
{
	const double Oldest = Now - GSRunStatsLocal::RunStatsRecentKeepSeconds;
	RecentDamageTaken.RemoveAll([Oldest](const FGSDamageTakenEvent& Event) { return Event.Time < Oldest; });
	RecentHealth.RemoveAll([Oldest](const TPair<double, float>& Sample) { return Sample.Key < Oldest; });
}

void UGSRunStats::RecordRoundEnemies(int32 Round, int32 InCrowdSize, int32 InSpecialsSize, const FString& InSpecialsByType)
{
	if (FGSRoundStats* Record = CanWrite() ? const_cast<FGSRoundStats*>(FindRound(Round)) : nullptr)
	{
		Record->CrowdSize = InCrowdSize;
		Record->SpecialsSize = InSpecialsSize;
		Record->SpecialsByType = InSpecialsByType;
	}
}

void UGSRunStats::RecordKillSource(bool bLight, EGSDamageSource Source, int32 Round)
{
	if (!CanWrite())
	{
		return;
	}
	const int32 Index = FMath::Clamp(static_cast<int32>(Source), 0, GSDamageSource::Num - 1);
	(bLight ? LightKills : SpecialKills) += 1;
	++KillsBySource[Index];
	if (FGSRoundStats* Record = FindRoundForStats(Round))
	{
		(bLight ? Record->LightKills : Record->SpecialKills) += 1;
		++Record->KillsBySource[Index];
	}
}

void UGSRunStats::AddDamageTakenFrom(float Amount, const FString& Source, float HealthAfter)
{
	if (!CanWrite() || Amount <= 0.f)
	{
		return;
	}
	AddDamageTaken(Amount);
	DamageTakenBySource.Add(Source, Amount);
	for (FGSRoundStats& Record : Rounds)
	{
		if (Record.bOpen)
		{
			Record.DamageTakenBySource.Add(Source, Amount);
		}
	}
	const double Now = GetNow();
	FGSDamageTakenEvent& Event = RecentDamageTaken.AddDefaulted_GetRef();
	Event.Time = Now;
	Event.Amount = Amount;
	Event.Source = Source;
	Event.HealthAfter = HealthAfter;
	if (HealthAfter >= 0.f)
	{
		NoteHealth(HealthAfter);
	}
	PruneRecent(Now);
}

void UGSRunStats::RecordShieldBlock()
{
	if (!CanWrite())
	{
		return;
	}
	++ShieldBlocks;
	for (FGSRoundStats& Record : Rounds)
	{
		Record.ShieldBlocks += Record.bOpen ? 1 : 0;
	}
}

void UGSRunStats::AddHealing(EGSHealSource Source, float Amount)
{
	if (!CanWrite() || Amount <= 0.f)
	{
		return;
	}
	const int32 Index = FMath::Clamp(static_cast<int32>(Source), 0, GSHealSource::Num - 1);
	HealBySource[Index] += Amount;
	for (FGSRoundStats& Record : Rounds)
	{
		Record.HealBySource[Index] += Record.bOpen ? Amount : 0.f;
	}
}

void UGSRunStats::NoteHealth(float Health)
{
	if (!CanWrite() || Health < 0.f)
	{
		return;
	}
	for (FGSRoundStats& Record : Rounds)
	{
		if (Record.bOpen)
		{
			Record.MinHealth = Record.MinHealth < 0.f ? Health : FMath::Min(Record.MinHealth, Health);
		}
	}
	const double Now = GetNow();
	RecentHealth.Emplace(Now, Health);
	PruneRecent(Now);
}

void UGSRunStats::RecordRoundEnd(int32 Round, float Health, int32 Level, int32 RunCash)
{
	if (FGSRoundStats* Record = CanWrite() ? const_cast<FGSRoundStats*>(FindRound(Round)) : nullptr)
	{
		Record->EndHealth = Health;
		Record->EndLevel = Level;
		Record->EndRunCash = RunCash;
		Record->MinHealth = Record->MinHealth < 0.f ? Health : FMath::Min(Record->MinHealth, Health);
	}
}

void UGSRunStats::RecordCardPicked(const FString& Name, const FString& Rarity)
{
	if (CanWrite() && !Rounds.IsEmpty())
	{
		Rounds.Last().Cards.Add(FString::Printf(TEXT("%s (%s)"), *Name, *Rarity));
	}
}

void UGSRunStats::RecordItemWon(const FString& Name, const FString& Rarity, const FString& Game)
{
	if (CanWrite() && !Rounds.IsEmpty())
	{
		Rounds.Last().Items.Add(FString::Printf(TEXT("%s (%s, %s)"), *Name, *Rarity, *Game));
	}
	if (CanWrite())
	{
		ItemsByGame.Add(Game, 1.f);
	}
}

void UGSRunStats::RecordCheat(const FString& Name, bool bCountUse)
{
	if (!CanWrite() || Name.IsEmpty())
	{
		return;
	}
	const int32 Index = CheatsUsed.IndexOfByKey(Name);
	if (Index == INDEX_NONE)
	{
		CheatsUsed.Add(Name);
		CheatCounts.Add(1);
		UE_LOG(LogBanditBaller, Log, TEXT("[runlog] cheat used: %s"), *Name);
	}
	else if (bCountUse)
	{
		++CheatCounts[Index];
	}
}

void UGSRunStats::NoteCheat(const UObject* WorldContext, const FString& Name, bool bCountUse)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const AGameStateBase* GameState = World ? World->GetGameState() : nullptr;
	if (UGSRunStats* Stats = GameState ? GameState->FindComponentByClass<UGSRunStats>() : nullptr)
	{
		Stats->RecordCheat(Name, bCountUse);
	}
}

FString UGSRunStats::DescribeCheats() const
{
	FString Text;
	for (int32 Index = 0; Index < CheatsUsed.Num(); ++Index)
	{
		Text += FString::Printf(TEXT("%s%s%s"), Text.IsEmpty() ? TEXT("") : TEXT(", "), *CheatsUsed[Index],
			CheatCounts[Index] > 1 ? *FString::Printf(TEXT(" x%d"), CheatCounts[Index]) : TEXT(""));
	}
	return Text.IsEmpty() ? FString(TEXT("none")) : Text;
}

void UGSRunStats::RecordDeath(int32 GuardsNear, int32 SpecialsNear, const FString& OpenRounds)
{
	if (CanWrite())
	{
		bDied = true;
		DeathGuardsNear = GuardsNear;
		DeathSpecialsNear = SpecialsNear;
		DeathOpenRounds = OpenRounds;
	}
}

FString UGSRunStats::DescribeKillsBySource(const int32* BySource)
{
	FString Text;
	for (int32 Index = 0; Index < GSDamageSource::Num; ++Index)
	{
		if (BySource[Index] > 0)
		{
			Text += FString::Printf(TEXT("%s%s %d"), Text.IsEmpty() ? TEXT("") : TEXT(", "), GSDamageSource::GetName(static_cast<EGSDamageSource>(Index)), BySource[Index]);
		}
	}
	return Text.IsEmpty() ? FString(TEXT("none")) : Text;
}

float UGSRunStats::SumDamage(const float* BySource)
{
	float Total = 0.f;
	for (int32 Index = 0; Index < GSDamageSource::Num; ++Index)
	{
		Total += BySource[Index];
	}
	return Total;
}

float UGSRunStats::GetGunShare(const float* BySource)
{
	const float Total = SumDamage(BySource);
	return Total > 0.f ? BySource[static_cast<int32>(EGSDamageSource::Gun)] / Total : 0.f;
}

float UGSRunStats::GetAutoWeaponShare(const float* BySource)
{
	const float Total = SumDamage(BySource);
	if (Total <= 0.f)
	{
		return 0.f;
	}
	const EGSDamageSource Weapons[] = { EGSDamageSource::FloatingGun, EGSDamageSource::RazorCards, EGSDamageSource::BarbedWire, EGSDamageSource::Dynamite,
		EGSDamageSource::LuckyCoin, EGSDamageSource::Molotov, EGSDamageSource::Tomahawk };
	float Sum = 0.f;
	for (const EGSDamageSource Weapon : Weapons)
	{
		Sum += BySource[static_cast<int32>(Weapon)];
	}
	return Sum / Total;
}
