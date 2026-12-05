// BanditBaller

#include "GSRunLog.h"
#include "AbilitySystemComponent.h"
#include "BanditBaller.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "GSAttributeSet.h"
#include "GSAutoPlay.h"
#include "GSCrowdSubsystem.h"
#include "GSGameMode.h"
#include "GSGameState.h"
#include "GSItemComponent.h"
#include "GSPlayerController.h"
#include "GSPlayerState.h"
#include "GSPoker.h"
#include "GSProgressionComponent.h"
#include "GSRunStats.h"
#include "GSUpgradeComponent.h"
#include "GSUpgradeData.h"
#include "GSWaveDirector.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace GSRunLogLocal
{
	/** The run log's end shows this many seconds before the run ended. */
	constexpr double RunLogEndWindowSeconds = 5.0;
	/** A 30 s row every this many seconds of run time. */
	constexpr float RunLogRowSeconds = 30.f;
	/** The sampler's interval (AGSGameMode::StartPlay sets the timer to it). */
	constexpr float RunLogTickSeconds = 0.5f;

	FString RunLogPercent(float Share)
	{
		return FString::Printf(TEXT("%.0f%%"), Share * 100.f);
	}

	FString RunLogJoin(const TArray<FString>& Items)
	{
		return Items.IsEmpty() ? FString(TEXT("none")) : FString::Join(Items, TEXT(", "));
	}

	FString RunLogUpgradeName(const UGSUpgradeData* Upgrade)
	{
		if (!Upgrade)
		{
			return TEXT("?");
		}
		const FString Name = Upgrade->DisplayName.ToString();
		return Name.IsEmpty() ? Upgrade->GetName() : Name;
	}

	/** "x3 (Common 2, Rare 1)" for a stack's picks. */
	FString RunLogPicks(const FGSUpgradeStack& Stack)
	{
		int32 ByRarity[4] = {};
		for (const FGSUpgradePick& Pick : Stack.Picks)
		{
			ByRarity[FMath::Clamp(static_cast<int32>(Pick.Rarity), 0, 3)] += 1;
		}
		FString Rarities;
		for (int32 Index = 0; Index < 4; ++Index)
		{
			if (ByRarity[Index] > 0)
			{
				Rarities += FString::Printf(TEXT("%s%s %d"), Rarities.IsEmpty() ? TEXT("") : TEXT(", "),
					*UGSUpgradeData::GetRarityName(static_cast<EGSUpgradeRarity>(Index)), ByRarity[Index]);
			}
		}
		return FString::Printf(TEXT("x%d (%s)"), Stack.Stacks, *Rarities);
	}

	const AGSPlayerState* RunLogFirstPlayer(const AGSGameState* GS)
	{
		for (const APlayerState* PS : GS ? GS->PlayerArray : TArray<TObjectPtr<APlayerState>>())
		{
			if (const AGSPlayerState* GSPS = Cast<AGSPlayerState>(PS))
			{
				return GSPS;
			}
		}
		return nullptr;
	}
}

FString GSRunLog::FormatTime(double Seconds)
{
	if (Seconds < 0.0)
	{
		return TEXT("-");
	}
	const int32 Whole = FMath::FloorToInt(Seconds);
	return FString::Printf(TEXT("%d:%02d"), Whole / 60, Whole % 60);
}

FString GSRunLog::GetCheatName(const FString& Command, const TArray<FString>& Args)
{
	// Commands that only show, list or measure, travel, restart, or do what the screens do: no cheat. gs.God is noted by
	// UGSDebugLibrary::SetGodMode when it turns on, and gs.Round.Pause by the state check while it holds.
	static const TCHAR* Harmless[] = { TEXT("SlotsShow"), TEXT("BlackjackShow"), TEXT("BookieShow"), TEXT("PokerShow"), TEXT("RouletteShow"),
		TEXT("UpgradeList"), TEXT("ItemList"), TEXT("CrowdStats"), TEXT("CrowdLook"), TEXT("MarketTeleport"), TEXT("MarketReturn"),
		TEXT("RunSeed"), TEXT("UpgradeChoose"), TEXT("UpgradeReroll"), TEXT("UpgradeBanish"), TEXT("God"), TEXT("BalanceWindow") };
	for (const TCHAR* Name : Harmless)
	{
		if (Command == Name)
		{
			return FString();
		}
	}
	if (Command == TEXT("RoundPause") && Args.Num() > 0 && !Args[0].ToBool())
	{
		return FString(); // releasing the hold
	}
	static const TPair<const TCHAR*, const TCHAR*> Names[] = {
		{ TEXT("Spawn"), TEXT("gs.Spawn") }, { TEXT("KillAll"), TEXT("gs.KillAll") }, { TEXT("GiveWeapon"), TEXT("gs.GiveWeapon") },
		{ TEXT("SetAttr"), TEXT("gs.SetAttr") }, { TEXT("CrowdTest"), TEXT("gs.Crowd.Test") }, { TEXT("CrowdHold"), TEXT("gs.Crowd.Hold") },
		{ TEXT("CrowdRunCircle"), TEXT("gs.Crowd.RunCircle") }, { TEXT("CrowdRunRoute"), TEXT("gs.Crowd.RunRoute") },
		{ TEXT("RoundSkip"), TEXT("gs.Round.Skip") }, { TEXT("RoundSet"), TEXT("gs.Round.Set") }, { TEXT("RoundPause"), TEXT("gs.Round.Pause") },
		{ TEXT("RunAddCash"), TEXT("gs.Run.AddCash") }, { TEXT("XPAdd"), TEXT("gs.XP.Add") }, { TEXT("XPSetLevel"), TEXT("gs.XP.SetLevel") },
		{ TEXT("HealthOrbSpawn"), TEXT("gs.HealthOrb.Spawn") }, { TEXT("MolotovPatches"), TEXT("gs.Molotov.Patches") },
		{ TEXT("UpgradeGrant"), TEXT("gs.Upgrade.Grant") }, { TEXT("UpgradeOffer"), TEXT("gs.Upgrade.Offer") }, { TEXT("ItemGrant"), TEXT("gs.Item.Grant") },
		{ TEXT("SlotsSpin"), TEXT("gs.Slots.Spin") }, { TEXT("BlackjackDeck"), TEXT("gs.Blackjack.Deck") }, { TEXT("BookieTake"), TEXT("gs.Bookie.Take") },
		{ TEXT("BookieFinish"), TEXT("gs.Bookie.Finish") }, { TEXT("PokerGive"), TEXT("gs.Poker.Give") }, { TEXT("PokerHandIn"), TEXT("gs.Poker.HandIn") },
		{ TEXT("RouletteSpin"), TEXT("gs.Roulette.Spin") }, { TEXT("BalanceStandardRound"), TEXT("gs.Balance.StandardRound") } };
	for (const TPair<const TCHAR*, const TCHAR*>& Pair : Names)
	{
		if (Command == Pair.Key)
		{
			return Pair.Value;
		}
	}
	return FString(TEXT("gs.")) + Command; // an unknown command counts (better listed than missed)
}

void GSRunLog::CheckCheatState(const AGSGameMode& GameMode, UGSRunStats& Stats)
{
	UWorld* World = GameMode.GetWorld();
	if (!World)
	{
		return;
	}
	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		const AGSPlayerController* PC = Cast<AGSPlayerController>(It->Get());
		if (PC && PC->IsDebugGodMode())
		{
			Stats.RecordCheat(TEXT("gs.God"), false);
		}
		const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
		if (Pawn && !Pawn->GetActorEnableCollision())
		{
			Stats.RecordCheat(TEXT("ghost"), false);
		}
	}
	if (GameMode.IsRoundTimerPaused())
	{
		Stats.RecordCheat(TEXT("gs.Round.Pause"), false);
	}
	if (const AWorldSettings* Settings = World->GetWorldSettings(); Settings && !FMath::IsNearlyEqual(Settings->GetEffectiveTimeDilation(), 1.f))
	{
		Stats.RecordCheat(TEXT("time dilation (slomo)"), false);
	}
	if (const UGSCrowdSubsystem* Crowd = UGSCrowdSubsystem::Get(World); Crowd && Crowd->IsHolding())
	{
		Stats.RecordCheat(TEXT("gs.Crowd.Hold"), false);
	}
	IConsoleManager& Console = IConsoleManager::Get();
	if (const IConsoleVariable* Var = Console.FindConsoleVariable(TEXT("gs.Wave.MaxAlive")); Var && Var->GetInt() != 0)
	{
		Stats.RecordCheat(TEXT("gs.Wave.MaxAlive"), false);
	}
	if (const IConsoleVariable* Var = Console.FindConsoleVariable(TEXT("gs.Cash.Lifetime")); Var && Var->GetFloat() != 0.f)
	{
		Stats.RecordCheat(TEXT("gs.Cash.Lifetime"), false);
	}
	// The automatic player picks cards and fires by itself; these two alone (a person playing) count as cheats.
	if (!GSAutoPlay::IsEnabled())
	{
		if (const IConsoleVariable* Var = Console.FindConsoleVariable(TEXT("gs.Debug.AutoFire")); Var && Var->GetInt() != 0)
		{
			Stats.RecordCheat(TEXT("gs.Debug.AutoFire"), false);
		}
		if (const IConsoleVariable* Var = Console.FindConsoleVariable(TEXT("gs.Debug.AutoPickUpgrades")); Var && Var->GetInt() != 0)
		{
			Stats.RecordCheat(TEXT("gs.Debug.AutoPickUpgrades"), false);
		}
	}
}

// ---------------------------------------------------------------------------
// AGSGameMode: the run log
// ---------------------------------------------------------------------------

bool AGSGameMode::GetRunLogPlayerState(float& OutHealth, float& OutMaxHealth, int32& OutLevel, int32& OutRunCash) const
{
	const AGSPlayerState* PS = GSRunLogLocal::RunLogFirstPlayer(GetGameState<AGSGameState>());
	const UAbilitySystemComponent* ASC = PS ? PS->GetAbilitySystemComponent() : nullptr;
	if (!ASC)
	{
		return false;
	}
	OutHealth = ASC->GetNumericAttribute(UGSAttributeSet::GetHealthAttribute());
	OutMaxHealth = ASC->GetNumericAttribute(UGSAttributeSet::GetMaxHealthAttribute());
	OutLevel = PS->GetProgressionComponent() ? PS->GetProgressionComponent()->GetLevel() : 1;
	OutRunCash = PS->GetRunCash();
	return true;
}

void AGSGameMode::TickRunLog()
{
	const AGSGameState* GS = GetGameState<AGSGameState>();
	UGSRunStats* Stats = GetRunStats();
	if (!GS || !Stats || GS->GetRoundPhase() == EGSRoundPhase::GameOver || RunSeed == 0)
	{
		return; // after the death the run is over (its end is written from the death)
	}
	float Health = 0.f, MaxHealth = 0.f;
	int32 Level = 0, RunCash = 0;
	const bool bPlayer = GetRunLogPlayerState(Health, MaxHealth, Level, RunCash);
	if (bPlayer)
	{
		Stats->NoteHealth(Health);
	}
	if (GSAutoPlay::IsEnabled())
	{
		Stats->AddAutoPlayTime(GSRunLogLocal::RunLogTickSeconds);
	}
	GSRunLog::CheckCheatState(*this, *Stats);

	// One row every 30 s of run time.
	const float RunTime = Stats->GetRunTime();
	while (RunTime >= NextRunLogSampleAt)
	{
		FGSRunLogSample Sample;
		Sample.Time = NextRunLogSampleAt;
		Sample.NewestRound = GS->GetRoundNumber();
		const UGSCrowdSubsystem* Crowd = UGSCrowdSubsystem::Get(this);
		Sample.GuardsAlive = Crowd ? Crowd->GetNumCops() : 0;
		Sample.SpecialsAlive = WaveDirector ? WaveDirector->GetAlive() : 0;
		Sample.Kills = Stats->GetTotalKills() - LastSampleKills;
		Sample.DamageDealt = Stats->GetDamageDealt() - LastSampleDamageDealt;
		Sample.DamageTaken = Stats->GetDamageTaken() - LastSampleDamageTaken;
		Sample.Health = Health;
		Sample.MaxHealth = MaxHealth;
		Sample.Level = Level;
		Sample.RunCash = RunCash;
		Stats->AddSample(Sample);
		LastSampleKills = Stats->GetTotalKills();
		LastSampleDamageDealt = Stats->GetDamageDealt();
		LastSampleDamageTaken = Stats->GetDamageTaken();
		NextRunLogSampleAt += GSRunLogLocal::RunLogRowSeconds;
	}
}

bool AGSGameMode::WriteRunLog(const FString& Ending, bool bFinal)
{
	if (bRunLogFinal || RunLogPath.IsEmpty() || RunSeed == 0)
	{
		return false;
	}
	const FString Text = BuildRunLogText(Ending);
	if (Text.IsEmpty())
	{
		return false;
	}
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(RunLogPath), /*Tree*/ true);
	const bool bWritten = FFileHelper::SaveStringToFile(Text, *RunLogPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	bRunLogFinal = bFinal;
	UE_LOG(LogBanditBaller, Log, TEXT("[runlog] %s %s (%s, %d characters)%s"), bFinal ? TEXT("wrote") : TEXT("updated"), *RunLogPath, *Ending, Text.Len(),
		bWritten ? TEXT("") : TEXT(" FAILED"));
	return bWritten;
}

FString AGSGameMode::BuildRunLogText(const FString& Ending) const
{
	using namespace GSRunLogLocal;
	const AGSGameState* GS = GetGameState<AGSGameState>();
	const UGSRunStats* Stats = GetRunStats();
	if (!GS || !Stats)
	{
		return FString();
	}
	const AGSPlayerState* PS = RunLogFirstPlayer(GS);
	const UGSUpgradeComponent* Upgrades = PS ? PS->GetUpgradeComponent() : nullptr;
	const UGSItemComponent* Items = PS ? PS->GetItemComponent() : nullptr;
	const double Start = Stats->GetRunStartTime();
	const double End = Start + Stats->GetRunTime();
	const float RunTime = Stats->GetRunTime();
	TArray<FString> L;

	// --- Head ---
	L.Add(TEXT("BanditBaller run log"));
	L.Add(FString::Printf(TEXT("Date:         %s"), *RunStartedAt.ToString(TEXT("%Y-%m-%d %H:%M:%S"))));
	L.Add(FString::Printf(TEXT("Seed:         %d"), RunSeed));
	L.Add(FString::Printf(TEXT("Map:          %s"), *UWorld::RemovePIEPrefix(GetWorld() ? GetWorld()->GetMapName() : FString())));
	const float AutoSeconds = Stats->GetAutoPlaySeconds();
	const FString Who = AutoSeconds <= 0.f ? FString(TEXT("the player"))
		: AutoSeconds >= RunTime - 1.f ? FString(TEXT("the automatic player (gs.Debug.AutoPlay)"))
		: FString::Printf(TEXT("the player and the automatic player (gs.Debug.AutoPlay for %s of %s)"), *GSRunLog::FormatTime(AutoSeconds), *GSRunLog::FormatTime(RunTime));
	L.Add(FString::Printf(TEXT("Played by:    %s"), *Who));
	L.Add(FString::Printf(TEXT("CHEATS USED: %s"), *Stats->DescribeCheats()));
	L.Add(FString::Printf(TEXT("Ended:        %s"), *Ending));
	L.Add(FString::Printf(TEXT("Written:      %s"), *FDateTime::Now().ToString(TEXT("%Y-%m-%d %H:%M:%S"))));
	L.Add(FString());

	// --- Summary ---
	L.Add(TEXT("SUMMARY"));
	L.Add(FString::Printf(TEXT("Newest round reached: %d"), GS->GetRoundNumber()));
	L.Add(FString::Printf(TEXT("Rounds cleared:       %d"), Stats->GetRoundsCleared()));
	L.Add(FString::Printf(TEXT("Time survived:        %s (%.1f s)"), *GSRunLog::FormatTime(RunTime), RunTime));
	L.Add(FString::Printf(TEXT("Level:                %d"), PS && PS->GetProgressionComponent() ? PS->GetProgressionComponent()->GetLevel() : Stats->GetLevelReached()));
	L.Add(FString::Printf(TEXT("Kills:                %d (light guards %d, specials %d)"), Stats->GetTotalKills(), Stats->GetLightKills(), Stats->GetSpecialKills()));
	L.Add(FString::Printf(TEXT("Cash:                 earned $%d, spent $%d, banked $%d (run cash now $%d)"), Stats->GetCashEarned(),
		Stats->GetCashSpent(), Stats->GetCashBanked(), PS ? PS->GetRunCash() : 0));
	TArray<FString> Weapons, Cards, ItemLines;
	if (Upgrades)
	{
		for (const UGSUpgradeData* Weapon : Upgrades->GetOwnedWeapons())
		{
			const FGSUpgradeStack* Entry = Upgrades->FindEntry(Weapon);
			Weapons.Add(FString::Printf(TEXT("%s power %g (%d pick%s)"), *RunLogUpgradeName(Weapon), Entry ? Entry->TotalValue : 0.f,
				Entry ? Entry->Stacks : 0, Entry && Entry->Stacks == 1 ? TEXT("") : TEXT("s")));
		}
		for (const FGSUpgradeStack& Stack : Upgrades->GetUpgradeStacks())
		{
			Cards.Add(FString::Printf(TEXT("%s %s"), *RunLogUpgradeName(Stack.Upgrade), *RunLogPicks(Stack)));
		}
	}
	if (Items)
	{
		for (const FGSUpgradeStack& Stack : Items->GetItems())
		{
			ItemLines.Add(FString::Printf(TEXT("%s %s, total %g"), *RunLogUpgradeName(Stack.Upgrade), *RunLogPicks(Stack), Stack.TotalValue));
		}
	}
	L.Add(FString::Printf(TEXT("Weapons:              %s"), *RunLogJoin(Weapons)));
	L.Add(FString::Printf(TEXT("Cards picked:         %s"), *RunLogJoin(Cards)));
	L.Add(FString::Printf(TEXT("Items held:           %s"), *RunLogJoin(ItemLines)));
	const FGSNamedAmounts& ItemsByGame = Stats->GetItemsByGame();
	L.Add(TEXT("Gambling:"));
	L.Add(FString::Printf(TEXT("  Slot machines: %d spins, $%d staked, $%d won back, %.0f items"), Stats->GetSlotSpins(), Stats->GetSlotCashSpent(), Stats->GetSlotCashWon(), ItemsByGame.Get(TEXT("slot machine"))));
	L.Add(FString::Printf(TEXT("  Blackjack:     %d deals, $%d staked, $%d won back, %.0f items"), Stats->GetBlackjackDeals(), Stats->GetBlackjackCashStaked(), Stats->GetBlackjackCashWon(), ItemsByGame.Get(TEXT("blackjack"))));
	L.Add(FString::Printf(TEXT("  Bookie:        %d bets (%d won), $%d staked, %.0f items"), Stats->GetBookieBets(), Stats->GetBookieBetsWon(), Stats->GetBookieCashStaked(), ItemsByGame.Get(TEXT("bookie"))));
	L.Add(FString::Printf(TEXT("  Poker:         %d hands (best %s), no stake, %.0f items"), Stats->GetPokerHands(), *GSPoker::GetHandName(static_cast<EGSPokerHand>(Stats->GetBestPokerHand())), ItemsByGame.Get(TEXT("poker"))));
	L.Add(FString::Printf(TEXT("  Roulette:      %d spins, $%d staked, %.0f items"), Stats->GetRouletteSpins(), Stats->GetRouletteCashStaked(), ItemsByGame.Get(TEXT("roulette"))));
	if (ItemsByGame.Get(TEXT("debug grant")) > 0.f)
	{
		L.Add(FString::Printf(TEXT("  (and %.0f items granted by gs.Item.Grant)"), ItemsByGame.Get(TEXT("debug grant"))));
	}
	const float* Dealt = Stats->GetDamageDealtBySourceArray();
	L.Add(FString::Printf(TEXT("Damage dealt:         %.0f (%s); gun %s, automatic weapons %s"), Stats->GetDamageDealt(), *Stats->DescribeDamageBySource(Dealt),
		*RunLogPercent(UGSRunStats::GetGunShare(Dealt)), *RunLogPercent(UGSRunStats::GetAutoWeaponShare(Dealt))));
	L.Add(FString::Printf(TEXT("Kills by source:      %s"), *UGSRunStats::DescribeKillsBySource(Stats->GetKillsBySourceArray())));
	L.Add(FString::Printf(TEXT("Damage taken:         %.0f (%s); hits stopped by shields %d"), Stats->GetDamageTaken(), *Stats->GetDamageTakenBySource().Describe(true), Stats->GetShieldBlocks()));
	L.Add(FString::Printf(TEXT("Healing:              orbs %.0f, level-ups %.0f, Regen %.0f, Leech %.0f"), Stats->GetHealBy(EGSHealSource::Orb), Stats->GetHealBy(EGSHealSource::LevelUp),
		Stats->GetHealBy(EGSHealSource::Regen), Stats->GetHealBy(EGSHealSource::Leech)));
	L.Add(FString());

	// --- The end: the last 5 s ---
	L.Add(FString::Printf(TEXT("THE END (the last %.0f s, to %s)"), RunLogEndWindowSeconds, *GSRunLog::FormatTime(RunTime)));
	FGSNamedAmounts LastTaken;
	TArray<TPair<double, float>> HealthLine;
	for (const FGSDamageTakenEvent& Event : Stats->GetRecentDamageTaken())
	{
		if (Event.Time >= End - RunLogEndWindowSeconds - KINDA_SMALL_NUMBER)
		{
			LastTaken.Add(Event.Source, Event.Amount);
			HealthLine.Emplace(Event.Time, Event.HealthAfter);
		}
	}
	for (const TPair<double, float>& Sample : Stats->GetRecentHealth())
	{
		if (Sample.Key >= End - RunLogEndWindowSeconds - KINDA_SMALL_NUMBER && !HealthLine.ContainsByPredicate([&Sample](const TPair<double, float>& P) { return FMath::IsNearlyEqual(P.Key, Sample.Key); }))
		{
			HealthLine.Add(Sample);
		}
	}
	HealthLine.Sort([](const TPair<double, float>& A, const TPair<double, float>& B) { return A.Key < B.Key; });
	TArray<FString> HealthTexts;
	for (const TPair<double, float>& Sample : HealthLine)
	{
		HealthTexts.Add(FString::Printf(TEXT("%.1f s %.0f"), Sample.Key - End, Sample.Value));
	}
	L.Add(FString::Printf(TEXT("Damage taken: %.0f (%s)"), LastTaken.GetTotal(), *LastTaken.Describe(true)));
	L.Add(FString::Printf(TEXT("Health:       %s"), *RunLogJoin(HealthTexts)));
	if (Stats->HasDied())
	{
		L.Add(FString::Printf(TEXT("At death:     %d guards and %d specials within 5 m; rounds open: %s"), Stats->GetDeathGuardsNear(), Stats->GetDeathSpecialsNear(), *Stats->GetDeathOpenRounds()));
	}
	else
	{
		TArray<FString> Open;
		for (const int32 Round : Stats->GetOpenRounds())
		{
			Open.Add(FString::FromInt(Round));
		}
		L.Add(FString::Printf(TEXT("Not dead;     rounds open: %s"), *RunLogJoin(Open)));
	}
	L.Add(FString());

	// --- One block per round started ---
	L.Add(TEXT("ROUNDS (damage taken, shield blocks and healing count for every round open at the time, so overlapping rounds share them)"));
	for (const FGSRoundStats& Round : Stats->GetRounds())
	{
		const bool bStarted = Round.CombatStartTime >= 0.0;
		FString When = bStarted ? FString::Printf(TEXT("started %s"), *GSRunLog::FormatTime(Round.CombatStartTime - Start)) : FString(TEXT("not started"));
		if (Round.bCleared)
		{
			When += FString::Printf(TEXT(", cleared %s (%.1f s)"), *GSRunLog::FormatTime(Round.ClearedAt - Start), Round.ClearedAt - Round.CombatStartTime);
		}
		else
		{
			When += Round.bOpen ? TEXT(", open") : Stats->HasDied() && Round.EndHealth == 0.f ? TEXT(", open at death") : TEXT(", stopped without a clear");
		}
		L.Add(FString::Printf(TEXT("Round %d: %s"), Round.Round, *When));
		L.Add(FString::Printf(TEXT("  enemies: %d guards; %d specials (%s)"), Round.CrowdSize, Round.SpecialsSize, Round.SpecialsByType.IsEmpty() ? TEXT("none") : *Round.SpecialsByType));
		L.Add(FString::Printf(TEXT("  kills: %d guards, %d specials; by source: %s"), Round.LightKills, Round.SpecialKills, *UGSRunStats::DescribeKillsBySource(Round.KillsBySource)));
		L.Add(FString::Printf(TEXT("  damage dealt: %.0f (%s); gun %s, automatic weapons %s"), UGSRunStats::SumDamage(Round.DamageBySource), *Stats->DescribeDamageBySource(Round.DamageBySource),
			*RunLogPercent(UGSRunStats::GetGunShare(Round.DamageBySource)), *RunLogPercent(UGSRunStats::GetAutoWeaponShare(Round.DamageBySource))));
		L.Add(FString::Printf(TEXT("  damage taken: %.0f (%s); hits stopped by shields: %d"), Round.DamageTaken, *Round.DamageTakenBySource.Describe(true), Round.ShieldBlocks));
		L.Add(FString::Printf(TEXT("  health: lowest %s, at its end %s; healing: orbs %.0f, level-ups %.0f, Regen %.0f, Leech %.0f"),
			Round.MinHealth >= 0.f ? *FString::Printf(TEXT("%.0f"), Round.MinHealth) : TEXT("-"), Round.EndHealth >= 0.f ? *FString::Printf(TEXT("%.0f"), Round.EndHealth) : TEXT("-"),
			Round.GetHealBy(EGSHealSource::Orb), Round.GetHealBy(EGSHealSource::LevelUp), Round.GetHealBy(EGSHealSource::Regen), Round.GetHealBy(EGSHealSource::Leech)));
		L.Add(FString::Printf(TEXT("  level at its end: %s; cards: %s"), Round.EndLevel > 0 ? *FString::FromInt(Round.EndLevel) : TEXT("-"), *RunLogJoin(Round.Cards)));
		L.Add(FString::Printf(TEXT("  cash: $%d collected + $%d bonus; run cash at its end: %s"), Round.CashCollected, Round.Payout.Round == Round.Round ? Round.Payout.GetTotal() : 0,
			Round.EndRunCash >= 0 ? *FString::Printf(TEXT("$%d"), Round.EndRunCash) : TEXT("-")));
		L.Add(FString::Printf(TEXT("  gambles: %s"), *RunLogJoin(Round.Gambles)));
		L.Add(FString::Printf(TEXT("  items won: %s"), *RunLogJoin(Round.Items)));
	}
	L.Add(FString());

	// --- One row every 30 s ---
	L.Add(TEXT("EVERY 30 SECONDS (kills and damage in those 30 s; the rest at that moment)"));
	L.Add(TEXT("  time | round | guards alive | specials alive | kills | damage dealt | damage taken |    health | level | run cash"));
	for (const FGSRunLogSample& Row : Stats->GetSamples())
	{
		L.Add(FString::Printf(TEXT("%6s | %5d | %12d | %14d | %5d | %12.0f | %12.0f | %4.0f/%-4.0f | %5d | $%d"), *GSRunLog::FormatTime(Row.Time), Row.NewestRound, Row.GuardsAlive,
			Row.SpecialsAlive, Row.Kills, Row.DamageDealt, Row.DamageTaken, Row.Health, Row.MaxHealth, Row.Level, Row.RunCash));
	}
	L.Add(FString());

	// --- A round table (one line per round, for comparing runs) ---
	L.Add(TEXT("ROUND TABLE (secs: from its start to its clear, or to the end of the run if it never cleared)"));
	L.Add(TEXT("round | start | clear |  secs | guards | specials | guard kills | special kills | gun % | auto % | dmg taken | taken/s | level | cash earned | gambles"));
	for (const FGSRoundStats& Round : Stats->GetRounds())
	{
		if (Round.CombatStartTime < 0.0)
		{
			continue;
		}
		const double RoundEnd = Round.bCleared ? Round.ClearedAt : End;
		const float Secs = FMath::Max(static_cast<float>(RoundEnd - Round.CombatStartTime), 0.001f);
		L.Add(FString::Printf(TEXT("%5d | %5s | %5s | %5.1f | %6d | %8d | %11d | %13d | %5.0f | %6.0f | %9.0f | %7.2f | %5s | %11d | %d"), Round.Round,
			*GSRunLog::FormatTime(Round.CombatStartTime - Start), Round.bCleared ? *GSRunLog::FormatTime(Round.ClearedAt - Start) : TEXT("-"), Secs, Round.CrowdSize,
			Round.SpecialsSize, Round.LightKills, Round.SpecialKills, UGSRunStats::GetGunShare(Round.DamageBySource) * 100.f,
			UGSRunStats::GetAutoWeaponShare(Round.DamageBySource) * 100.f, Round.DamageTaken, Round.DamageTaken / Secs,
			Round.EndLevel > 0 ? *FString::FromInt(Round.EndLevel) : TEXT("-"), Round.CashCollected + (Round.Payout.Round == Round.Round ? Round.Payout.GetTotal() : 0), Round.Gambles.Num()));
	}
	return FString::Join(L, LINE_TERMINATOR) + LINE_TERMINATOR;
}
