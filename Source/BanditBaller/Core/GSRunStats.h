// BanditBaller

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "GSRunStats.generated.h"

/** Where a player's damage came from (the Damage.Source.* tag on the damage spec). */
enum class EGSDamageSource : uint8
{
	/** The player's own guns (GA_Fire: rifle, pistol). */
	Gun,
	FloatingGun,
	RazorCards,
	BarbedWire,
	PowderKeg,
	Dynamite,
	LuckyCoin,
	Molotov,
	Tomahawk,
	/** Prompt 66: a shot-down Drone's explosion (the kill was the player's). */
	DroneBlast,
	/** Prompt 78: the Spiked Jacket item (damage returned to an enemy that hit the player). */
	SpikedJacket,
	/** Prompt 83: the Trample item (enemies the fast player runs through). */
	Trample,
	/** Anything untagged (debug damage such as gs.KillAll). */
	Other,
	Count
};

namespace GSDamageSource
{
	constexpr int32 Num = static_cast<int32>(EGSDamageSource::Count);
	/** The source named by a spec's Damage.Source.* tag (Other if none). */
	BANDITBALLER_API EGSDamageSource FromTags(const FGameplayTagContainer& Tags);
	/** "rifle/pistol", "Floating Gun", ... for logs. */
	BANDITBALLER_API const TCHAR* GetName(EGSDamageSource Source);
}

/** Prompt 89: where a player's healing came from (the run log). */
enum class EGSHealSource : uint8
{
	Orb,
	LevelUp,
	Regen,
	Leech,
	Count
};

namespace GSHealSource
{
	constexpr int32 Num = static_cast<int32>(EGSHealSource::Count);
	/** "orbs", "level-ups", "Regen", "Leech". */
	BANDITBALLER_API const TCHAR* GetName(EGSHealSource Source);
}

/** Prompt 89: amounts by a name, in the order first seen ("crowd touch 120, Armed Guard 30"). */
struct BANDITBALLER_API FGSNamedAmounts
{
	TArray<FString> Names;
	TArray<float> Amounts;
	TArray<int32> Counts;

	void Add(const FString& Name, float Amount);
	float GetTotal() const;
	float Get(const FString& Name) const;
	/** "crowd touch 120 (8 hits), Armed Guard 30 (1 hit)" or "none". bCounts adds the hit counts. */
	FString Describe(bool bCounts = false) const;
	void Reset() { Names.Reset(); Amounts.Reset(); Counts.Reset(); }
};

/** Prompt 89: one row of the run log every 30 s. */
struct FGSRunLogSample
{
	float Time = 0.f;
	int32 NewestRound = 0;
	int32 GuardsAlive = 0;
	int32 SpecialsAlive = 0;
	int32 Kills = 0;
	float DamageDealt = 0.f;
	float DamageTaken = 0.f;
	float Health = 0.f;
	float MaxHealth = 0.f;
	int32 Level = 0;
	int32 RunCash = 0;
};

/** Prompt 89: a hit that reached a player's Health (the run log's last seconds). */
struct FGSDamageTakenEvent
{
	double Time = 0.0;
	float Amount = 0.f;
	FString Source;
	float HealthAfter = 0.f;
};

/** Kills of one enemy type (TMap doesn't replicate). */
USTRUCT(BlueprintType)
struct FGSEnemyKillCount
{
	GENERATED_BODY()

	/** Enemy type, e.g. "BeatCop" (UGSEnemyData name without DA_Enemy_). */
	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	FName EnemyType;

	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	int32 Count = 0;
};

/** The bonus paid when a round was cleared (its last enemy died). A bonus that wasn't earned is 0. */
USTRUCT(BlueprintType)
struct FGSRoundClearPayout
{
	GENERATED_BODY()

	/** Round it was paid for (0 = none yet this run). */
	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	int32 Round = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	int32 BaseBonus = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	int32 NoDamageBonus = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	int32 FastClearBonus = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	bool bNoDamage = false;

	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	bool bFastClear = false;

	/** Seconds from the round's start to its clear. */
	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	float ClearTime = 0.f;

	/** The fast-clear limit for this round's wave. */
	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	float FastClearTime = 0.f;

	int32 GetTotal() const { return BaseBonus + NoDamageBonus + FastClearBonus; }
};

/**
 * One round of the run (Prompt 59: rounds overlap, so each has its own record). It opens when the round starts (round
 * 1: at its PreRound) and closes when its last enemy dies (cleared) or the run moves on without it (gs.Round.Set, death).
 * Kills, cash, XP, health orbs and damage dealt count for the round the enemy belonged to; damage taken counts for
 * every open round.
 */
USTRUCT(BlueprintType)
struct FGSRoundStats
{
	GENERATED_BODY()

	/** Round number (0 before the first round starts). */
	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	int32 Round = 0;

	/** Enemies of this round the party killed. */
	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	int32 Kills = 0;

	/** Cash from this round's pickups (the round-clear bonus is not included). */
	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	int32 CashCollected = 0;

	/** XP granted to players from this round's orbs (after XPGain). */
	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	int32 XPEarned = 0;

	/** Health players lost while this round was open. */
	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	float DamageTaken = 0.f;

	/** Size of the round's wave. */
	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	int32 WaveEnemies = 0;

	/** Server world time when the round's wave started; < 0 until it does. */
	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	double CombatStartTime = -1.0;

	/** Still running: damage taken counts for it, its clear is still to come. */
	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	bool bOpen = false;

	/** Its last enemy died (bonus paid). */
	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	bool bCleared = false;

	/** Server world time of the clear; < 0 until then. */
	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	double ClearedAt = -1.0;

	/** The bonus paid at its clear (Round 0 = none). */
	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	FGSRoundClearPayout Payout;

	/** Health orbs this round's enemies dropped, orbs collected, and the health they healed (overheal not counted). */
	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	int32 HealthOrbsDropped = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	int32 HealthOrbsCollected = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	float HealthHealedByOrbs = 0.f;

	/** Damage the players dealt to this round's enemies, by source (EGSDamageSource). */
	float DamageBySource[GSDamageSource::Num] = {};

	float GetDamageBy(EGSDamageSource Source) const { return DamageBySource[static_cast<int32>(Source)]; }

	// --- Prompt 89: the run log (not replicated, TODO(co-op)) ---

	/** The round's crowd (light guards) and its specials by on-screen type name ("Armed Guard 3, Shield 1"). */
	int32 CrowdSize = 0;
	int32 SpecialsSize = 0;
	FString SpecialsByType;
	/** Its enemies killed: light guards and specials; and every kill by the source of the killing blow. */
	int32 LightKills = 0;
	int32 SpecialKills = 0;
	int32 KillsBySource[GSDamageSource::Num] = {};
	/** Damage taken while it was open, by who dealt it ("crowd touch", "Armed Guard"): adds up to DamageTaken. */
	FGSNamedAmounts DamageTakenBySource;
	/** Hits a Floating Shield stopped while it was open. */
	int32 ShieldBlocks = 0;
	/** The lowest Health seen while it was open, and Health, level and run cash when it cleared (or the run ended); < 0 = not yet. */
	float MinHealth = -1.f;
	float EndHealth = -1.f;
	int32 EndLevel = 0;
	int32 EndRunCash = -1;
	/** Healing while it was open, by source (EGSHealSource). */
	float HealBySource[GSHealSource::Num] = {};
	/** Cards picked, gambles and items won while it was the newest round ("Damage (Rare)", "Slots $150: item", "Dash (Common, slots)"). */
	TArray<FString> Cards;
	TArray<FString> Gambles;
	TArray<FString> Items;

	float GetHealBy(EGSHealSource Source) const { return HealBySource[static_cast<int32>(Source)]; }
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FGSOnRunStatsChanged);

/**
 * Party-wide stats for the current run, on AGSGameState (replicated). Written only by AGSGameMode on the
 * server: rounds cleared, kills (total + per enemy type), cash earned/spent, damage dealt/taken, XP earned,
 * highest player level, best kill combo, run time.
 * Also a record per round (FGSRoundStats: kills, cash collected, XP, damage taken, start, clear, bonus): rounds roll
 * over into each other (Prompt 59), so several can be open at once. And the last round-clear payout
 * (FGSRoundClearPayout), for the round-clear pop-up.
 * Damage is the health actually removed (overkill not counted).
 */
UCLASS(ClassGroup = (BanditBaller), meta = (BlueprintSpawnableComponent))
class BANDITBALLER_API UGSRunStats : public UActorComponent
{
	GENERATED_BODY()

public:
	UGSRunStats();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// --- Server-only mutations (AGSGameMode) ---

	// Round = the round the enemy / pickup belonged to; 0 (or a round with no record) = the newest round.

	void ResetStats(double InRunStartTime);
	/** Round's last enemy died: it counts as cleared and closes (no more damage taken counts for it). */
	void RecordRoundCleared(int32 Round);
	void RecordKill(FName EnemyType, int32 Round = 0);
	/** Cash from pickups: run CashEarned and that round's CashCollected. */
	void AddCashEarned(int32 Amount, int32 Round = 0);
	void AddCashSpent(int32 Amount);
	/** Prompt 77: the run cash added to the bank when the run ended. */
	void RecordCashBanked(int32 Amount);
	/** Prompt 79: one slot machine spin: its price, the cash it paid back (0 if none) and whether it gave an item. */
	void RecordSlotSpin(int32 Price, int32 CashWon, bool bItem);
	/** Prompt 85: run cash put on a blackjack stake (bNewDeal: a deal's first stake, else a double or a split). */
	void RecordBlackjackStake(int32 Amount, bool bNewDeal);
	/** Prompt 85: a blackjack deal paid CashWon back (pushes and naturals) and ItemsWon items. */
	void RecordBlackjackPayout(int32 CashWon, int32 ItemsWon);
	/** Prompt 86: a bookie bet was taken for Stake. */
	void RecordBookieBet(int32 Stake);
	/** Prompt 86: a bookie bet ended, won or lost. */
	void RecordBookieResult(bool bWon);
	/** Prompt 87: a poker hand was handed in (Hand: an EGSPokerHand value). */
	void RecordPokerHandIn(int32 Hand);
	/** Prompt 88: a roulette spin was paid for (its price). */
	void RecordRouletteSpin(int32 Stake);
	/** Prompt 88: a roulette spin ended and gave ItemsWon items (0 = nothing). */
	void RecordRouletteResult(int32 ItemsWon);
	/** Health the players removed from enemies, from Source (run total, by source, and that round by source). */
	void AddDamageDealt(float Amount, EGSDamageSource Source = EGSDamageSource::Other, int32 Round = 0);
	/** An enemy dropped a health orb (run and round). */
	void RecordHealthOrbDropped(int32 Round = 0);
	/** Health a player lost: the run total and every open round (a hit while two rounds overlap counts for both). */
	void AddDamageTaken(float Amount);
	void AddXPEarned(int32 Amount, int32 Round = 0);
	/** Highest player level reached this run (keeps the max). */
	void RecordLevelReached(int32 Level);
	/** A player's kill combo reached Count kills (keeps the max). */
	void RecordCombo(int32 Count);
	/** A health orb was collected and healed Healed (0 if the player was already full, e.g. from the vacuum). */
	void RecordHealthOrbCollected(float Healed, int32 Round = 0);
	/** A round opens (round 1 at its PreRound, the others when they start): a fresh record (an old one is replaced). */
	void BeginRound(int32 Round);
	/** Round's wave started at server time Time with WaveEnemies enemies (the fast-clear clock starts). */
	void RecordCombatStarted(int32 Round, double Time, int32 WaveEnemies);
	/** Every open round closes without a clear (gs.Round.Set, the run ended). */
	void CloseOpenRounds();
	/** A round's clear bonus was paid: kept in its record and as the last payout; its total goes to CashEarned. */
	void RecordRoundClearPayout(const FGSRoundClearPayout& Payout);
	/** Freezes the run timer (game over). */
	void EndRun(double InRunEndTime);

	// --- Prompt 89: the run log (server; not replicated, TODO(co-op)) ---

	/** Round's crowd size and its specials by type, when its wave starts. */
	void RecordRoundEnemies(int32 Round, int32 CrowdSize, int32 SpecialsSize, const FString& SpecialsByType);
	/** A kill's kind (a light guard or a special) and the source of its killing blow, for the enemy's round and the run. */
	void RecordKillSource(bool bLight, EGSDamageSource Source, int32 Round = 0);
	/**
	 * Health a player lost from Source ("crowd touch", "Armed Guard", "other"): AddDamageTaken plus the run's and every open
	 * round's damage taken by source, the open rounds' lowest Health (HealthAfter >= 0) and the last seconds' record.
	 */
	void AddDamageTakenFrom(float Amount, const FString& Source, float HealthAfter);
	/** A Floating Shield stopped a hit on a player (run and every open round). */
	void RecordShieldBlock();
	/** A player healed Amount from Source (run and every open round). */
	void AddHealing(EGSHealSource Source, float Amount);
	/** A player's Health now: the open rounds' lowest Health and the last seconds' record (the run log samples it). */
	void NoteHealth(float Health);
	/** Round ended (cleared, or the run ended with it open): Health, level and run cash at that moment. */
	void RecordRoundEnd(int32 Round, float Health, int32 Level, int32 RunCash);
	/** A level-up card was picked (the newest round). */
	void RecordCardPicked(const FString& Name, const FString& Rarity);
	/** An item was won (or granted) from Game (the newest round). */
	void RecordItemWon(const FString& Name, const FString& Rarity, const FString& Game);
	/** A console command or cvar that changes play was used (once per name; later uses count up). */
	void RecordCheat(const FString& Name, bool bCountUse = true);
	/** Items won by game ("slot machine 3, roulette 3"). */
	const FGSNamedAmounts& GetItemsByGame() const { return ItemsByGame; }
	/** RecordCheat on the run stats of WorldContext's world (nothing outside a run). */
	static void NoteCheat(const UObject* WorldContext, const FString& Name, bool bCountUse = true);
	/** The automatic player (gs.Debug.AutoPlay) played Seconds more of the run. */
	void AddAutoPlayTime(float Seconds) { AutoPlaySeconds += FMath::Max(Seconds, 0.f); }
	/** One row of the run log every 30 s. */
	void AddSample(const FGSRunLogSample& Sample) { Samples.Add(Sample); }
	/** The run ended in death: guards and specials within 5 m and the rounds open then. */
	void RecordDeath(int32 GuardsNear, int32 SpecialsNear, const FString& OpenRounds);

	int32 GetLightKills() const { return LightKills; }
	int32 GetSpecialKills() const { return SpecialKills; }
	int32 GetKillsBy(EGSDamageSource Source) const { return KillsBySource[static_cast<int32>(Source)]; }
	const int32* GetKillsBySourceArray() const { return KillsBySource; }
	const FGSNamedAmounts& GetDamageTakenBySource() const { return DamageTakenBySource; }
	int32 GetShieldBlocks() const { return ShieldBlocks; }
	float GetHealBy(EGSHealSource Source) const { return HealBySource[static_cast<int32>(Source)]; }
	const TArray<FString>& GetCheatsUsed() const { return CheatsUsed; }
	/** "none" or "gs.God, gs.KillAll x3". */
	FString DescribeCheats() const;
	float GetAutoPlaySeconds() const { return AutoPlaySeconds; }
	const TArray<FGSRunLogSample>& GetSamples() const { return Samples; }
	/** Hits that reached Health in the last seconds (about 10 s kept). */
	const TArray<FGSDamageTakenEvent>& GetRecentDamageTaken() const { return RecentDamageTaken; }
	/** (time, Health) samples of the last seconds (about 10 s kept). */
	const TArray<TPair<double, float>>& GetRecentHealth() const { return RecentHealth; }
	bool HasDied() const { return bDied; }
	int32 GetDeathGuardsNear() const { return DeathGuardsNear; }
	int32 GetDeathSpecialsNear() const { return DeathSpecialsNear; }
	const FString& GetDeathOpenRounds() const { return DeathOpenRounds; }
	double GetRunStartTime() const { return RunStartTime; }
	/** Server world time now (the run's clock). */
	double GetNow() const;
	/** "rifle/pistol 50, Dynamite 20" (sources with kills only). */
	static FString DescribeKillsBySource(const int32* BySource);
	/** The seven automatic weapons' share (0..1) of the damage in BySource, and the gun's. */
	static float GetAutoWeaponShare(const float* BySource);
	static float GetGunShare(const float* BySource);
	static float SumDamage(const float* BySource);

	// --- Queries ---

	UFUNCTION(BlueprintPure, Category = "Stats")
	int32 GetRoundsCleared() const { return RoundsCleared; }

	UFUNCTION(BlueprintPure, Category = "Stats")
	int32 GetTotalKills() const { return TotalKills; }

	UFUNCTION(BlueprintPure, Category = "Stats")
	int32 GetKillsOf(FName EnemyType) const;

	UFUNCTION(BlueprintPure, Category = "Stats")
	const TArray<FGSEnemyKillCount>& GetKillsByType() const { return KillsByType; }

	UFUNCTION(BlueprintPure, Category = "Stats")
	int32 GetCashEarned() const { return CashEarned; }

	UFUNCTION(BlueprintPure, Category = "Stats")
	int32 GetCashSpent() const { return CashSpent; }

	/** Prompt 77: run cash added to the bank at the run's end (TODO(co-op): not replicated). */
	int32 GetCashBanked() const { return CashBanked; }

	/** Prompt 79: slot machine spins this run, the run cash they took, the cash they paid back and the items they gave (TODO(co-op): not replicated). */
	int32 GetSlotSpins() const { return SlotSpins; }
	int32 GetSlotCashSpent() const { return SlotCashSpent; }
	int32 GetSlotCashWon() const { return SlotCashWon; }
	int32 GetSlotItemsWon() const { return SlotItemsWon; }

	/** Prompt 85: blackjack deals this run, the run cash staked (doubles and splits included), the cash paid back and the items won (TODO(co-op): not replicated). */
	int32 GetBlackjackDeals() const { return BlackjackDeals; }
	int32 GetBlackjackCashStaked() const { return BlackjackCashStaked; }
	int32 GetBlackjackCashWon() const { return BlackjackCashWon; }
	int32 GetBlackjackItemsWon() const { return BlackjackItemsWon; }

	/** Prompt 86: bookie bets taken this run, won, and the run cash staked on them (TODO(co-op): not replicated). */
	int32 GetBookieBets() const { return BookieBets; }
	int32 GetBookieBetsWon() const { return BookieBetsWon; }
	int32 GetBookieCashStaked() const { return BookieCashStaked; }

	/** Prompt 87: poker hands handed in this run and the best of them (an EGSPokerHand value; 0 = none) (TODO(co-op): not replicated). */
	int32 GetPokerHands() const { return PokerHands; }
	int32 GetBestPokerHand() const { return BestPokerHand; }

	/** Prompt 88: roulette spins this run, the run cash staked on them and the items won (TODO(co-op): not replicated). */
	int32 GetRouletteSpins() const { return RouletteSpins; }
	int32 GetRouletteCashStaked() const { return RouletteCashStaked; }
	int32 GetRouletteItemsWon() const { return RouletteItemsWon; }

	UFUNCTION(BlueprintPure, Category = "Stats")
	float GetDamageDealt() const { return DamageDealt; }

	/** Damage dealt this run from one source. */
	float GetDamageDealtBy(EGSDamageSource Source) const { return DamageDealtBySource[static_cast<int32>(Source)]; }
	const float* GetDamageDealtBySourceArray() const { return DamageDealtBySource; }

	/** "rifle/pistol 1200, Floating Gun 300, ..." (sources with damage only). */
	FString DescribeDamageBySource(const float* BySource) const;

	/** Health orbs enemies dropped this run. */
	int32 GetHealthOrbsDropped() const { return HealthOrbsDropped; }

	UFUNCTION(BlueprintPure, Category = "Stats")
	float GetDamageTaken() const { return DamageTaken; }

	/** XP granted to players this run (all players, after XPGain). */
	UFUNCTION(BlueprintPure, Category = "Stats")
	int32 GetXPEarned() const { return XPEarned; }

	/** Highest level any player reached this run. */
	UFUNCTION(BlueprintPure, Category = "Stats")
	int32 GetLevelReached() const { return LevelReached; }

	/** Longest kill combo any player reached this run (0 = no kills). */
	UFUNCTION(BlueprintPure, Category = "Stats")
	int32 GetBestCombo() const { return BestCombo; }

	/** Health orbs collected this run (all players). */
	UFUNCTION(BlueprintPure, Category = "Stats")
	int32 GetHealthOrbsCollected() const { return HealthOrbsCollected; }

	/** Health the orbs actually healed this run (overheal not counted). */
	UFUNCTION(BlueprintPure, Category = "Stats")
	float GetHealthHealedByOrbs() const { return HealthHealedByOrbs; }

	/** The newest round's record (an empty record before the first round). */
	UFUNCTION(BlueprintPure, Category = "Stats")
	const FGSRoundStats& GetCurrentRound() const;

	/** Round's record, or nullptr if it never started this run. */
	const FGSRoundStats* FindRound(int32 Round) const;

	/** Every round record this run, in the order the rounds started. */
	const TArray<FGSRoundStats>& GetRounds() const { return Rounds; }

	/** Rounds still open (started, not cleared), oldest first. */
	TArray<int32> GetOpenRounds() const;

	/** The record Round's stats go to: Round if it has one, else the newest round (0 if none). */
	int32 ResolveRound(int32 Round) const;

	/** Fires on the server when a round's clear bonus has been paid (the HUD's round-clear pop-up). */
	DECLARE_MULTICAST_DELEGATE_OneParam(FGSOnRoundClearPaid, const FGSRoundClearPayout&);
	FGSOnRoundClearPaid OnRoundClearPaid;

	/** The last round-clear payout this run (Round 0 = none yet). */
	UFUNCTION(BlueprintPure, Category = "Stats")
	const FGSRoundClearPayout& GetLastRoundClearPayout() const { return LastRoundClearPayout; }

	/** Seconds since the run started (server clock), frozen once the run ends. */
	UFUNCTION(BlueprintPure, Category = "Stats")
	float GetRunTime() const;

	/** Multi-line summary for gs.Run.Stats. */
	FString ToDebugString() const;

	/** Fires on server and clients whenever any stat changes. */
	UPROPERTY(BlueprintAssignable, Category = "Stats")
	FGSOnRunStatsChanged OnStatsChanged;

protected:
	UPROPERTY(VisibleInstanceOnly, ReplicatedUsing = OnRep_Stats, Category = "Stats")
	int32 RoundsCleared = 0;

	UPROPERTY(VisibleInstanceOnly, ReplicatedUsing = OnRep_Stats, Category = "Stats")
	int32 TotalKills = 0;

	UPROPERTY(VisibleInstanceOnly, ReplicatedUsing = OnRep_Stats, Category = "Stats")
	TArray<FGSEnemyKillCount> KillsByType;

	UPROPERTY(VisibleInstanceOnly, ReplicatedUsing = OnRep_Stats, Category = "Stats")
	int32 CashEarned = 0;

	UPROPERTY(VisibleInstanceOnly, ReplicatedUsing = OnRep_Stats, Category = "Stats")
	int32 CashSpent = 0;

	/** Not replicated (TODO(co-op)): the summary reads it on the server's machine. */
	int32 CashBanked = 0;

	/** Prompt 79 (not replicated, TODO(co-op)). */
	int32 SlotSpins = 0;
	int32 SlotCashSpent = 0;
	int32 SlotCashWon = 0;
	int32 SlotItemsWon = 0;

	/** Prompt 85 (not replicated, TODO(co-op)). */
	int32 BlackjackDeals = 0;
	int32 BlackjackCashStaked = 0;
	int32 BlackjackCashWon = 0;
	int32 BlackjackItemsWon = 0;

	/** Prompt 86 (not replicated, TODO(co-op)). */
	int32 BookieBets = 0;
	int32 BookieBetsWon = 0;
	int32 BookieCashStaked = 0;

	/** Prompt 87 (not replicated, TODO(co-op)). */
	int32 PokerHands = 0;
	int32 BestPokerHand = 0;

	/** Prompt 88 (not replicated, TODO(co-op)). */
	int32 RouletteSpins = 0;
	int32 RouletteCashStaked = 0;
	int32 RouletteItemsWon = 0;

	UPROPERTY(VisibleInstanceOnly, ReplicatedUsing = OnRep_Stats, Category = "Stats")
	float DamageDealt = 0.f;

	UPROPERTY(VisibleInstanceOnly, ReplicatedUsing = OnRep_Stats, Category = "Stats")
	float DamageTaken = 0.f;

	UPROPERTY(VisibleInstanceOnly, ReplicatedUsing = OnRep_Stats, Category = "Stats")
	int32 XPEarned = 0;

	UPROPERTY(VisibleInstanceOnly, ReplicatedUsing = OnRep_Stats, Category = "Stats")
	int32 LevelReached = 1;

	/** TODO(co-op): not replicated yet (single-player first); replicate it like the stats above in M6. */
	UPROPERTY(VisibleInstanceOnly, Category = "Stats")
	int32 BestCombo = 0;

	/** TODO(co-op): not replicated yet (single-player first). */
	UPROPERTY(VisibleInstanceOnly, Category = "Stats")
	int32 HealthOrbsCollected = 0;

	/** TODO(co-op): not replicated yet (single-player first). */
	UPROPERTY(VisibleInstanceOnly, Category = "Stats")
	float HealthHealedByOrbs = 0.f;

	/** TODO(co-op): not replicated yet (single-player first). */
	UPROPERTY(VisibleInstanceOnly, Category = "Stats")
	int32 HealthOrbsDropped = 0;

	/** Damage dealt by source (EGSDamageSource). TODO(co-op): not replicated yet (single-player first). */
	float DamageDealtBySource[GSDamageSource::Num] = {};

	/** Every round this run, in start order. TODO(co-op): not replicated yet; clients' round-clear pop-up needs it in M6. */
	UPROPERTY(VisibleInstanceOnly, Category = "Stats")
	TArray<FGSRoundStats> Rounds;

	/** TODO(co-op): not replicated yet (single-player first); clients' round-clear pop-up needs it in M6. */
	UPROPERTY(VisibleInstanceOnly, Category = "Stats")
	FGSRoundClearPayout LastRoundClearPayout;

	/** Server world time when the run started / ended (0 = still running). */
	UPROPERTY(VisibleInstanceOnly, Replicated, Category = "Stats")
	double RunStartTime = 0.0;

	UPROPERTY(VisibleInstanceOnly, ReplicatedUsing = OnRep_Stats, Category = "Stats")
	double RunEndTime = 0.0;

	// --- Prompt 89: the run log (not replicated, TODO(co-op)) ---
	int32 LightKills = 0;
	int32 SpecialKills = 0;
	int32 KillsBySource[GSDamageSource::Num] = {};
	FGSNamedAmounts DamageTakenBySource;
	int32 ShieldBlocks = 0;
	float HealBySource[GSHealSource::Num] = {};
	TArray<FString> CheatsUsed;
	TArray<int32> CheatCounts;
	FGSNamedAmounts ItemsByGame;
	float AutoPlaySeconds = 0.f;
	TArray<FGSRunLogSample> Samples;
	TArray<FGSDamageTakenEvent> RecentDamageTaken;
	TArray<TPair<double, float>> RecentHealth;
	/** The blackjack deal being played: its stakes so far (doubles and splits included). */
	int32 BlackjackDealStake = 0;
	/** The running bookie bet's and roulette spin's gamble lines (round, index), filled in when they end. */
	int32 PendingBookieRound = 0;
	int32 PendingBookieIndex = INDEX_NONE;
	int32 PendingRouletteRound = 0;
	int32 PendingRouletteIndex = INDEX_NONE;
	bool bDied = false;
	int32 DeathGuardsNear = 0;
	int32 DeathSpecialsNear = 0;
	FString DeathOpenRounds;

private:
	/** Add a gamble line to the newest round; returns its index there (INDEX_NONE before round 1). */
	int32 AddGamble(const FString& Line);
	/** Append Text to the gamble line Index of Round. */
	void FinishGamble(int32 Round, int32 Index, const FString& Text);
	/** Drop the last seconds' records older than the keep window. */
	void PruneRecent(double Now);

	UFUNCTION()
	void OnRep_Stats();

	bool CanWrite() const;
	void Changed();
	/** The record Round's stats go to (ResolveRound), or nullptr before the first round. */
	FGSRoundStats* FindRoundForStats(int32 Round);
};
