// BanditBaller

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GSGameState.h"
#include "GSRunStats.h"
#include "GSGameMode.generated.h"

class UGSRoundSettings;
class UGSRunStats;
class UGSSpawnSettings;
class UGSWaveDirector;
class UGSDifficultyCurve;
class UGSCashSettings;
class UGSFloatingGunSettings;
class UGSRazorCardsSettings;
class UGSBarbedWireSettings;
class UGSDynamiteSettings;
class UGSLuckyCoinSettings;
class UGSMolotovSettings;
class UGSTomahawkSettings;
class UGSCrowdSettings;
class UGSComboSettings;
class UGSCombatSettings;
class UGSRoundClearSettings;
class UGSXPCurve;
class UGSLevelRewards;
class UGSUpgradePool;
class UGSItemPool;
class UGSSlotMachineSettings;
class AGSSlotMachine;
class UGSBlackjackSettings;
class AGSBlackjackTable;
class UGSBookieSettings;
class AGSBookie;
class UGSPokerSettings;
class AGSPokerCard;
class AGSPokerHandIn;
struct FGSPokerHandInResult;
class UGSRouletteSettings;
class AGSRouletteWheel;
struct FGSSlotResult;
class AGSPlayerState;
class AGSPlayerState;
class UGameplayEffect;
class AGSEnemyCharacter;
class UGSRunSummaryWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FGSOnEnemyKilledSignature, AActor*, Enemy, AActor*, Killer);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FGSOnPlayerDiedSignature, APawn*, Player, AActor*, Killer);
/** Prompt 61g: a light cop of the crowd died (it has no actor: Location is its body centre). */
DECLARE_MULTICAST_DELEGATE_ThreeParams(FGSOnCrowdKilledNative, const FVector& /*Location*/, AActor* /*Killer*/, int32 /*Round: the cop's wave round, 0 = none*/);

/** Everything one kill needs (HandleEnemyKilled for an actor, HandleCrowdKill for a light cop). */
struct FGSKillInfo
{
	/** The actor that died (null for a light cop). */
	AActor* Enemy = nullptr;
	AActor* Killer = nullptr;
	/** Where it died (an actor: its location; a light cop: its body centre). Drops, health orbs and Powder Keg go here. */
	FVector Location = FVector::ZeroVector;
	FName TypeName = NAME_None;
	int32 Round = 0;
	/** The wave round it belonged to (0 = none, e.g. gs.Spawn): the director counts the kill for it. */
	int32 WaveRound = 0;
	/** Cash and XP before the combo (0 = no drop). */
	int32 CashValue = 0;
	int32 XPValue = 0;
	/** An enemy (not a target dummy): it counts for the combo, Leech, the health orb roll and Powder Keg. */
	bool bEnemy = false;
	/** A light cop: drops go into piles, Leech counts every KillsPerLeechHeal-th kill, its own health orb chance. */
	bool bCrowd = false;
	/** Prompt 63: health orbs dropped whoever killed it, on top of the usual roll (UGSEnemyData::GuaranteedHealthOrbs; the Heavy 1). */
	int32 GuaranteedHealthOrbs = 0;
};

/**
 * Server-only game rules of the town map (L_Town_Graybox; the global default GameMode). A run starts when the map
 * loads (StartPlay: seed from ?GSSeed=N, -GSSeed=N or random; run stats; round 1). Runs the round loop as a state
 * machine over EGSRoundPhase (SetPhase / AdvancePhase). The hub is its own map with AGSHubGameMode.
 * Replicated round state lives in AGSGameState.
 * Receives deaths from UGSHealthComponent: an enemy kill counts towards the killer's combo (UGSComboComponent), the
 * enemy drops cash (x the combo's multiplier) and an XP orb (UGSCashPickupSubsystem) and OnEnemyKilled is broadcast;
 * a player's death ends the run (GameOver, run summary, then back to the hub).
 */
UCLASS()
class BANDITBALLER_API AGSGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AGSGameMode();

	/** Called by UGSHealthComponent when a non-player actor dies. */
	void HandleEnemyKilled(AActor* Enemy, AActor* Killer);

	/**
	 * Prompt 61g: a light cop died (UGSCrowdSubsystem). The same kill path as an enemy, at a position: combo, cash (x the
	 * combo) and XP into piles, the crowd health orb chance, Leech (every KillsPerLeechHeal-th crowd kill), Powder Keg,
	 * run stats, OnCrowdKilled.
	 */
	void HandleCrowdKill(const FVector& Location, AActor* Killer, int32 Round = 0, int32 Type = 0);

	/** Prompt 61g: a light cop lost Amount health to Instigator (UGSCrowdSubsystem::DamageCop): run stats by source. */
	void HandleCrowdDamage(float Amount, EGSDamageSource Source, AActor* DamageInstigator, int32 Round = 0);

	/** Server-only: a light cop died (Prompt 61g). */
	FGSOnCrowdKilledNative OnCrowdKilled;

	/**
	 * Called by UGSHealthComponent when a player-controlled pawn dies: the run is over. Enters GameOver (stops the wave:
	 * nothing more spawns and no round-clear bonus is paid), freezes the run timer, saves the profile and shows that
	 * player the run summary (RunSummaryWidgetClass). TODO(co-op): end the run when the whole party is dead (M6).
	 */
	void HandlePlayerDeath(APawn* Player, AActor* Killer);

	/**
	 * A dead player chose "Return to Market" on the run summary (button, R, gamepad): fade everyone out over
	 * ReturnToHubFadeTime, then open the hub map (OpenHubMap), where the next run starts from the portal. Nothing from the
	 * run carries over; the cash is in the profile, saved at death. Falls back to ?Restart only if HubMap is unset.
	 * Refused while the requester is alive or a return is already under way. Returns true if it started.
	 */
	bool RequestReturnToHub(AController* Requester);

	/** A return to the hub is fading out (RequestReturnToHub). */
	bool IsReturningToHub() const { return bReturningToHub; }

	/** Server-only: an enemy (anything with a health component that isn't a player) died. */
	UPROPERTY(BlueprintAssignable, Category = "Events")
	FGSOnEnemyKilledSignature OnEnemyKilled;

	UPROPERTY(BlueprintAssignable, Category = "Events")
	FGSOnPlayerDiedSignature OnPlayerDied;

	// --- Round loop (server; Prompt 59: roll-over rounds) ---
	//
	//   WaitingToStart -> PreRound (round 1's countdown) -> Combat
	//   Combat: round N runs; when it has RollOverShare (10%) of its enemies left or RoundTimeLimit (45 s) has passed, round N + 1
	//           starts at once (no countdown; N's leftovers stay and still belong to N). A round clears when its own last
	//           enemy dies: its bonus is paid, the pickups fly in and the profile is saved (once that vacuum has landed).
	//   After every BreatherEveryRounds-th round nothing rolls over: at that point (the same rule) -> Breather
	//   (BreatherDuration, nothing spawns; the leftovers stay and chase) -> Combat with the next round (Prompt 61h).
	//
	//   any phase -> GameOver (the player died; final): nothing more spawns, no bonus for a round that wasn't cleared.

	virtual void StartPlay() override;
	/** Prompt 77: leaving the run any other way (map change, quitting) banks the run cash left. */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** The only way the phase changes: logs, writes AGSGameState (phase + end time) and arms the phase timer. */
	void SetPhase(EGSRoundPhase NewPhase);

	/**
	 * Debug (gs.Round.Skip): PreRound -> Combat; in Combat, remove what is left of every open round so each clears now
	 * (bonus, vacuum), then the run goes on (the next round, or the breather); Breather -> the next round.
	 */
	void AdvancePhase();

	/** Jump to round N (>= 1): every open round stops (leftovers removed, no bonus), then N's countdown (gs.Round.Set). */
	void SetRound(int32 NewRound);

	/** Debug / tuning (gs.Round.Pause): freeze the phase timers (countdown, breather) and hold roll-over. */
	void SetRoundTimerPaused(bool bPaused);
	bool IsRoundTimerPaused() const { return bRoundTimerPaused; }

	/** Timer length for a phase; 0 = untimed (Combat runs until its rounds are cleared). */
	float GetPhaseDuration(EGSRoundPhase Phase) const;

	/** Round timing, roll-over and breather settings (DA_RoundSettings, or the class defaults). */
	const UGSRoundSettings& GetRoundSettings() const;

	/** Tests: use Settings instead of DA_RoundSettings until cleared (nullptr), e.g. a copy with a shorter RoundTimeLimit. */
	void SetRoundSettingsOverride(const UGSRoundSettings* Settings) { RoundSettingsOverride = Settings; }

	/** After Round the next round doesn't roll over but waits for a breather (every BreatherEveryRounds rounds). */
	bool IsBreatherRound(int32 Round) const;

	/** Round-clear saves of the profile so far (tests). */
	int32 GetRoundClearSaves() const { return RoundClearSaves; }

	/** A round-clear save is waiting for its vacuum to land (tests). */
	bool IsClearSavePending() const;

	/** "open rounds 9 (2 left, 1 alive), 10 (...) | roll-over at 3 | ..." for gs.Debug.Round. */
	FString DescribeRoundLoop() const;

	const UGSSpawnSettings* GetSpawnSettings() const { return SpawnSettings; }

	/** Runs each round's wave during Combat (DT_Waves). */
	UGSWaveDirector* GetWaveDirector() const { return WaveDirector; }

	// --- Enemy difficulty scaling ---

	/** Multipliers from DifficultyCurve for Round (x1 if no curve asset). */
	float GetEnemyHealthMultiplier(int32 Round) const;
	float GetEnemyDamageMultiplier(int32 Round) const;

	/**
	 * Server: apply GE_EnemyRoundScaling to a freshly initialized enemy using the current round's multipliers,
	 * then fill Health to the scaled MaxHealth. Called from AGSEnemyCharacter stat initialization.
	 */
	void ApplyEnemyRoundScaling(AGSEnemyCharacter& Enemy) const;

	// --- Run (seed + stats) ---

	/** The run's seeded stream. Use it through UGSRunRandom, never directly with FMath::Rand. */
	FRandomStream& GetRunStream() { return RunStream; }
	int32 GetRunSeed() const { return RunSeed; }

	/** Reseed the run stream and reset run stats. Source is logged ("random", "-GSSeed", "gs.Run.Seed"). */
	void StartRun(int32 Seed, const TCHAR* Source);

	/** gs.Run.Seed <N>: start a fresh run with Seed (stream + stats reset) from round 1. */
	void RestartRunWithSeed(int32 Seed);

	/** A non-zero positive seed from the clock (used when no fixed seed is given). */
	static int32 MakeRandomSeed();

	/** Called by UGSAttributeSet when damage actually removed Health (server): feeds run stats. */
	void HandleDamageApplied(AActor* Victim, AActor* DamageInstigator, float Amount, EGSDamageSource Source = EGSDamageSource::Other);

	// --- Prompt 89: the run log (always on; one file per run in Saved/RunLogs/) ---

	/** A Floating Shield stopped a hit on Victim (a player): run stats (the run log). */
	void HandlePlayerHitBlocked(AActor* Victim);

	/** A player healed Amount from Source: run stats (the run log). */
	void RecordHeal(EGSHealSource Source, float Amount);

	/** The source of the killing blow being applied now (FGSKillSourceScope; Other outside one): a kill's source in run stats. */
	EGSDamageSource GetKillSource() const { return CurrentKillSource; }
	void SetKillSource(EGSDamageSource Source) { CurrentKillSource = Source; }

	/** Who dealt a hit to a player: "crowd touch" (a light guard's touch), a special's on-screen name ("Armed Guard"), or "other". */
	FString DescribeDamageTakenSource(AActor* DamageInstigator) const;

	/** This run's log file (Saved/RunLogs/RunLog_<date>_<time>_seed<N>.txt; automation tests: Saved/RunLogs/Tests/). */
	const FString& GetRunLogPath() const { return RunLogPath; }

	/** The run log as it stands (Ending: how the run ended, or "still running"). */
	FString BuildRunLogText(const FString& Ending) const;

	/**
	 * Write the run log now (it is rewritten at every round clear and written when the run ends). bFinal: the run is over;
	 * later writes are skipped. Returns false if the file couldn't be written.
	 */
	bool WriteRunLog(const FString& Ending, bool bFinal);

	/** The run log's file was written for the run's end (death, a restart, leaving). */
	bool IsRunLogFinal() const { return bRunLogFinal; }

	/** The local time the run started (the run log's head and file name). */
	const FDateTime& GetRunStartedAt() const { return RunStartedAt; }

	// --- Cash (server) ---

	/** Cash pickup tuning (DA_CashSettings). Enemies drop no cash if unset. */
	const UGSCashSettings* GetCashSettings() const { return CashSettings; }

	/**
	 * A cash pickup reached Player: its PlayerState's run cash (AGSPlayerState::AddRunCash; Prompt 77), run stats
	 * CashEarned (for SourceRound, the round of the enemy that dropped it; 0 = the newest), and the "+$N" popup on that
	 * player's screen (Location = where it was collected).
	 */
	void AwardCash(APlayerController* Player, int32 Amount, const FVector& Location, int32 SourceRound = 0);

	/**
	 * Prompt 77: the run is over for PlayerState: the run cash left goes into the profile once (UGSProfileSubsystem::AddCash,
	 * then a save), and run stats record it. A second call banks nothing. Returns the amount banked. bAlwaysSave saves
	 * the profile even when nothing was left (death). TODO(co-op): only the local player's run cash reaches this
	 * machine's profile.
	 */
	int32 BankRunCash(AGSPlayerState* PlayerState, const TCHAR* Why, bool bAlwaysSave = false);
	/** BankRunCash for every player in the run (death, a restart in place, leaving for the hub, the world ending). */
	void BankAllRunCash(const TCHAR* Why, bool bAlwaysSave = false);

	/**
	 * An XP orb reached Player: AwardXP for that player (XPGain applies; level-ups, rewards and upgrade offers happen
	 * now), with the "+N XP" popup at Location (where it was collected). Returns the XP granted.
	 */
	int32 AwardXPPickup(APlayerController* Player, int32 BaseXP, const FVector& Location, int32 SourceRound = 0);

	/**
	 * A health orb reached Player: heals HealAmount through the instant heal effect (DA_CashSettings HealthOrbHealEffect,
	 * else UGSHealEffect), never above MaxHealth (the rest is lost; nothing for a dead player). Records run stats
	 * (orbs collected, health healed), plays the orb sound and shows the "+N" popup at Location. Returns the health
	 * actually healed. TODO(co-op): it heals whoever collects it.
	 */
	float AwardHealthPickup(APlayerController* Player, int32 HealAmount, const FVector& Location, int32 SourceRound = 0);

	/** The round an enemy's stats count for: its wave round, or the newest round (gs.Spawn enemies, dummies). */
	int32 GetEnemyStatsRound(const AActor* Enemy) const;

	/** Chance an enemy the player kills drops a health orb: the test override if set (>= 0), else DA_CashSettings. */
	float GetHealthOrbDropChance() const;

	/** Tests / debug: use Chance (0..1) instead of DA_CashSettings HealthOrbDropChance; negative clears it. */
	void SetHealthOrbDropChanceOverride(float Chance) { HealthOrbDropChanceOverride = Chance; }

	/** gs.HealthOrb.Spawn: drop Count health orbs around Player's pawn (no chance roll). Returns how many dropped. */
	int32 SpawnHealthOrbsForDebug(APlayerController* Player, int32 Count);

	// --- Kill combo (server; state on the player's UGSComboComponent) ---

	/** Combo window, cash multiplier steps, end on damage, XP option (DA_ComboSettings, or the test override). */
	const UGSComboSettings* GetComboSettings() const;

	/** DA_CombatSettings (crit multiplier); may be null (callers fall back to the class defaults). */
	const UGSCombatSettings* GetCombatSettings() const;

	/** Crowd test tuning (DA_CrowdSettings, Prompt 61f); gs.Crowd.Test refuses if unset. */
	const UGSCrowdSettings* GetCrowdSettings() const { return CrowdSettingsOverride ? CrowdSettingsOverride.Get() : CrowdSettings.Get(); }

	/** Tests: use Settings instead of DA_CrowdSettings until cleared (nullptr). */
	void SetCrowdSettingsOverride(const UGSCrowdSettings* Settings) { CrowdSettingsOverride = Settings; }

	/** Floating Gun tuning (DA_FloatingGunSettings); no guns if unset. */
	const UGSFloatingGunSettings* GetFloatingGunSettings() const { return FloatingGunSettings; }

	/** Razor Cards tuning (DA_RazorCardsSettings); nothing is thrown if unset. */
	const UGSRazorCardsSettings* GetRazorCardsSettings() const { return RazorCardsSettings; }

	/** Barbed Wire tuning (DA_BarbedWireSettings); no ring if unset. */
	const UGSBarbedWireSettings* GetBarbedWireSettings() const { return BarbedWireSettings; }

	/** Dynamite tuning (DA_DynamiteSettings, or the test override); nothing is thrown if unset. */
	const UGSDynamiteSettings* GetDynamiteSettings() const { return DynamiteSettingsOverride ? DynamiteSettingsOverride.Get() : DynamiteSettings.Get(); }

	/** Lucky Coin tuning (DA_LuckyCoinSettings, or the test override); nothing is flipped if unset. */
	const UGSLuckyCoinSettings* GetLuckyCoinSettings() const { return LuckyCoinSettingsOverride ? LuckyCoinSettingsOverride.Get() : LuckyCoinSettings.Get(); }

	/** Molotov tuning (DA_MolotovSettings, or the test override); nothing is thrown if unset. */
	const UGSMolotovSettings* GetMolotovSettings() const { return MolotovSettingsOverride ? MolotovSettingsOverride.Get() : MolotovSettings.Get(); }

	/** Tomahawk tuning (DA_TomahawkSettings, or the test override); nothing is thrown if unset. */
	const UGSTomahawkSettings* GetTomahawkSettings() const { return TomahawkSettingsOverride ? TomahawkSettingsOverride.Get() : TomahawkSettings.Get(); }

	/**
	 * Tests: use Settings instead of the weapon's settings asset until cleared (nullptr), e.g. a copy with a shorter
	 * interval or another LeadFactor. Lives as long as this world.
	 */
	void SetDynamiteSettingsOverride(const UGSDynamiteSettings* Settings) { DynamiteSettingsOverride = Settings; }
	void SetLuckyCoinSettingsOverride(const UGSLuckyCoinSettings* Settings) { LuckyCoinSettingsOverride = Settings; }
	void SetMolotovSettingsOverride(const UGSMolotovSettings* Settings) { MolotovSettingsOverride = Settings; }
	void SetTomahawkSettingsOverride(const UGSTomahawkSettings* Settings) { TomahawkSettingsOverride = Settings; }

	// --- Powder Keg (server) ---

	/**
	 * Blast at Location for Player's Powder Keg: damages every living enemy within BlastRadius (no line of sight, never a
	 * player) through the blast damage effect, as the player's damage (kills are theirs). BlastDamage x the player's
	 * Damage attribute; the same at every stack count. Enemies it kills roll their own chance and, if it hits, explode
	 * ChainDelay later. Returns how many enemies it damaged. Does nothing without stacks.
	 */
	int32 ExplodePowderKeg(const FVector& Location, const AGSPlayerState* Player, int32 Link = 1);

	/** The chain link of the blast now applying its damage (0 = none): kills it makes set off link + 1, up to the limit. */
	int32 GetPowderKegLinkApplying() const { return PowderKegLinkApplying; }

	/** Chance (0..1) that an enemy Player kills explodes: PowderKeg stacks x DA_CombatSettings ChancePerStack, clamped. */
	float GetPowderKegChance(const AGSPlayerState* Player) const;

	/**
	 * One kill's Powder Keg roll for Player on the run stream: false without stacks (no roll), true at 100% (no roll).
	 * Every enemy the player kills calls it once; tests call it directly to measure the rate.
	 */
	bool RollPowderKegChance(const AGSPlayerState* Player);

	/**
	 * One blast's double-size roll for Player on the run stream: the explode chance past 100% (130% -> 30%). False below
	 * 100% and true from 200%, both without a roll. ExplodePowderKeg calls it once per blast.
	 */
	bool RollPowderKegDoubleSize(const AGSPlayerState* Player);

	/** Chain blasts scheduled and not yet fired (tests). */
	int32 GetPendingPowderKegs() const;

	/** Blasts so far this run (tests / debug). */
	int32 GetPowderKegBlasts() const { return PowderKegBlasts; }

	/** Double-size blasts so far this run (Powder Keg past 100%), and the radius of the last blast (tests / debug). */
	int32 GetDoublePowderKegBlasts() const { return DoublePowderKegBlasts; }
	float GetLastPowderKegRadius() const { return LastPowderKegRadius; }

	/** Tests / debug: use Settings instead of DA_ComboSettings until cleared (nullptr). Lives as long as this world. */
	void SetComboSettingsOverride(const UGSComboSettings* Settings) { ComboSettingsOverride = Settings; }

	/** Tests: use Settings instead of DA_CombatSettings until cleared (nullptr). */
	void SetCombatSettingsOverride(const UGSCombatSettings* Settings) { CombatSettingsOverride = Settings; }

	// --- Round-clear bonus (server) ---

	/** Base / no-damage / fast-clear bonus amounts and the fast-clear time (DA_RoundClearSettings, or the override). */
	const UGSRoundClearSettings* GetRoundClearSettings() const;

	/** Tests / debug: use Settings instead of DA_RoundClearSettings until cleared (nullptr). */
	void SetRoundClearSettingsOverride(const UGSRoundClearSettings* Settings) { RoundClearSettingsOverride = Settings; }

	// --- XP / levels (server) ---

	/** Player level curve (DA_XPCurve). Levels don't advance if unset. */
	const UGSXPCurve* GetXPCurve() const { return XPCurve; }

	/** Level-up rewards (DA_LevelRewards). Level-ups grant nothing if unset. */
	const UGSLevelRewards* GetLevelRewards() const { return LevelRewards; }

	/**
	 * Grant XP to a player: round(BaseXP x XPGain attribute) when bApplyXPGain, else round(BaseXP). Goes through
	 * UGSProgressionComponent::AddXP and feeds run stats (XP earned, level reached). Returns the XP granted.
	 */
	int32 AwardXP(AGSPlayerState* Player, float BaseXP, bool bApplyXPGain = true, int32 SourceRound = 0);

	/** Debug (gs.XP.SetLevel): reset Player to level 1, then AddXP exactly the total XP for Level. */
	void SetPlayerLevelForDebug(AGSPlayerState* Player, int32 Level);

	// --- Level-up upgrade offers (server; state on the player's UGSUpgradeComponent) ---

	/** Upgrade pool for level-up offers (DA_UpgradePool, or the test override). Level-ups offer nothing if unset. */
	const UGSUpgradePool* GetUpgradePool() const { return UpgradePoolOverride ? UpgradePoolOverride.Get() : UpgradePool.Get(); }

	/** Tests: use Pool instead of DA_UpgradePool until cleared (nullptr), e.g. a copy with a lower MaxWeapons. */
	void SetUpgradePoolOverride(const UGSUpgradePool* Pool) { UpgradePoolOverride = Pool; }

	/** Prompt 78: every item a run can win (DA_ItemPool). */
	const UGSItemPool* GetItemPool() const { return ItemPool; }

	/**
	 * Prompt 78, Spiked Jacket: the player (PlayerState) lost Health to Attacker's hit: the attacker (a full enemy, or the
	 * light guard whose touch landed it) takes the player's SpikedJacket x their Damage, from the player (its kill is the
	 * player's). Called from HandleDamageApplied, so a hit a shield or dash invulnerability stopped never sets it off.
	 */
	void TriggerSpikedJacket(AActor* PlayerActor, AActor* Attacker);
	/** Spiked Jacket hits this run (tests). */
	int32 GetSpikedJacketHits() const { return SpikedJacketHits; }

	/** Player takes choice Index of their open offer; the next queued offer opens. False if refused. */
	bool ChooseUpgrade(AGSPlayerState* Player, int32 Index);

	/** Player spends a reroll on their open offer. False with no open offer or no rerolls left. */
	bool RerollUpgradeOffer(AGSPlayerState* Player);

	/** Prompt 73: Player banishes card Index of their open offer (replaced by a new roll). False if refused. */
	bool BanishUpgradeCard(AGSPlayerState* Player, int32 Index);

	/** Debug (gs.Upgrade.Offer): queue an offer for Player as a level-up would, without the level. */
	void QueueUpgradeOfferForDebug(AGSPlayerState* Player);

	// --- Slot machines (Prompt 79) ---

	/** The slot machines' settings (DA_SlotMachineSettings, or the test override); null = no machines. */
	const UGSSlotMachineSettings* GetSlotMachineSettings() const { return SlotMachineSettingsOverride ? SlotMachineSettingsOverride.Get() : SlotMachineSettings.Get(); }

	/** Tests: use Settings instead of DA_SlotMachineSettings until cleared (nullptr). */
	void SetSlotMachineSettingsOverride(const UGSSlotMachineSettings* Settings) { SlotMachineSettingsOverride = Settings; }

	/**
	 * Remove the last run's machines and put this run's on the map's event spots (AGSSlotMachine::PickSpots on the run
	 * stream: one in each suit quarter, the rest anywhere, MinSpacing apart where possible). StartRun calls it right after
	 * seeding the stream, so the same seed gives the same machines. A map without event spots gets none.
	 */
	void PlaceSlotMachines();

	/** Player opens Machine's screen (in range, alive, not in GameOver): the game pauses until CloseSlotMachine. */
	bool OpenSlotMachine(AGSPlayerState* Player, AGSSlotMachine* Machine);

	/** Player's machine screen closes (the game unpauses unless something else holds it). */
	void CloseSlotMachine(AGSPlayerState* Player);

	/** One spin of BetIndex at Player's open machine (AGSSlotMachine::Spin). False if none is open or it was refused. */
	bool SpinSlotMachine(AGSPlayerState* Player, int32 BetIndex, FGSSlotResult& OutResult);

	/** True while any player has a machine's screen open. */
	bool IsAnySlotMachineOpen() const;

	// --- Blackjack tables (Prompt 85) ---

	/** The blackjack tables' settings (DA_BlackjackSettings, or the test override); null = no tables. */
	const UGSBlackjackSettings* GetBlackjackSettings() const { return BlackjackSettingsOverride ? BlackjackSettingsOverride.Get() : BlackjackSettings.Get(); }

	/** Tests: use Settings instead of DA_BlackjackSettings until cleared (nullptr). */
	void SetBlackjackSettingsOverride(const UGSBlackjackSettings* Settings) { BlackjackSettingsOverride = Settings; }

	/**
	 * Remove the last run's tables and put this run's on the event spots of the settings' quarter (Diamonds) that no slot
	 * machine stands on (AGSBlackjackTable::PickSpots on the run stream). StartRun calls it right after PlaceSlotMachines, so
	 * the same seed gives the same tables.
	 */
	void PlaceBlackjackTables();

	/** Player opens Table's screen (in range, alive, not in GameOver, no other casino screen open): the game pauses until CloseBlackjackTable. */
	bool OpenBlackjackTable(AGSPlayerState* Player, AGSBlackjackTable* Table);

	/**
	 * Player's table screen closes (the game unpauses unless something else holds it). Refused (false) while a deal is half
	 * played, unless bForce (the run ended: the deal is dropped).
	 */
	bool CloseBlackjackTable(AGSPlayerState* Player, bool bForce = false);

	/** True while any player has a table's screen open. */
	bool IsAnyBlackjackTableOpen() const;

	// --- Bookies (Prompt 86) ---

	/** The bookies' settings (DA_BookieSettings, or the test override); null = no bookies. */
	const UGSBookieSettings* GetBookieSettings() const { return BookieSettingsOverride ? BookieSettingsOverride.Get() : BookieSettings.Get(); }

	/** Tests: use Settings instead of DA_BookieSettings until cleared (nullptr). */
	void SetBookieSettingsOverride(const UGSBookieSettings* Settings) { BookieSettingsOverride = Settings; }

	/**
	 * Remove the last run's bookies and put this run's on the event spots of the settings' quarter (Clubs) that no slot
	 * machine or blackjack table stands on (AGSEventSpot::PickFreeInQuarter on the run stream). StartRun calls it right after
	 * PlaceBlackjackTables, so the same seed gives the same bookies.
	 */
	void PlaceBookies();

	/** Player opens Bookie's screen (in range, alive, not in GameOver, no other casino screen open): his offers are rolled if
	 * he has none, and the game pauses until CloseBookie. */
	bool OpenBookie(AGSPlayerState* Player, AGSBookie* Bookie);

	/** Player's bookie screen closes (the game unpauses unless something else holds it). */
	void CloseBookie(AGSPlayerState* Player);

	/** True while any player has a bookie's screen open. */
	bool IsAnyBookieOpen() const;

	/** True while any player's bookie bet runs (only one runs in the whole run). */
	bool IsAnyBookieBetRunning() const;

	/** The current round's light guards: the newest round's crowd count (Raise the Stakes included), or before round 1's wave
	 * the count it will have. */
	int32 GetCurrentRoundCrowdCount() const;

	/** Prompt 86: the player's gun fired a shot (GA_Fire, authority): the bettor's challenge hears it (Hands off). */
	void NotifyGunFired(AActor* Shooter);

	// --- The poker hand (Prompt 87) ---

	/** The poker hand's settings (DA_PokerSettings, or the test override); null = no poker hand. */
	const UGSPokerSettings* GetPokerSettings() const { return PokerSettingsOverride ? PokerSettingsOverride.Get() : PokerSettings.Get(); }
	void SetPokerSettingsOverride(const UGSPokerSettings* Settings) { PokerSettingsOverride = Settings; }

	/**
	 * Remove the last run's hand-in places and put this run's on the event spots of HandInQuarter (Hearts) no other event
	 * uses (run stream). StartRun calls it right after PlaceBookies, then DealPokerCards.
	 */
	void PlacePokerHandIns();

	/**
	 * Remove every card on the map and deal CardsPerQuarter new ones in each suit quarter, from a fresh 52-card deck shuffled
	 * on the run stream, on event spots no other event uses (the run's start and after every hand-in).
	 */
	void DealPokerCards();

	/** Player takes Card into the hand (a free place in it; Card leaves the map). False if the hand is full or Card is gone. */
	bool PickUpPokerCard(AGSPlayerState* Player, AGSPokerCard* Card);

	/** Player has a full hand and uses Card: the swap screen opens (paused) for it. */
	bool OpenPokerSwap(AGSPlayerState* Player, AGSPokerCard* Card);

	/** On the swap screen: drop the hand's card at DropIndex for the screen's card, which takes its place; the dropped card
	 * lies where the new one was. The screen closes. False if no swap screen is open. */
	bool SwapPokerCard(AGSPlayerState* Player, int32 DropIndex);

	/** Player has a full hand at Place: the hand-in screen opens (paused). */
	bool OpenPokerHandIn(AGSPlayerState* Player, AGSPokerHandIn* Place);

	/**
	 * Hand in Player's full hand (on the hand-in screen, or from gs.Poker.HandIn): the prize for its hand (DA_PokerSettings
	 * Prizes: items by the shared pick at that rarity), then an empty hand and a new deal. False if the hand isn't full.
	 */
	bool HandInPokerHand(AGSPlayerState* Player, FGSPokerHandInResult& OutResult);

	/** Close Player's poker screen (backing out changes nothing). */
	void ClosePokerScreen(AGSPlayerState* Player);

	/** True while any player has a poker screen open. */
	bool IsAnyPokerScreenOpen() const;

	// --- The roulette plaza (Prompt 88) ---

	/** The roulette's settings (DA_RouletteSettings, or the test override); null = no roulette. */
	const UGSRouletteSettings* GetRouletteSettings() const { return RouletteSettingsOverride ? RouletteSettingsOverride.Get() : RouletteSettings.Get(); }
	void SetRouletteSettingsOverride(const UGSRouletteSettings* Settings) { RouletteSettingsOverride = Settings; }

	/**
	 * Remove the last run's roulette and put this run's on the map's wheel (the static mesh actor showing the settings'
	 * WheelMesh; none on a map without it). StartRun calls it after the poker deal; it rolls nothing.
	 */
	void PlaceRouletteWheel();

	/** Tests: remove any roulette and put one at Transform (its centre on the ground). */
	AGSRouletteWheel* PlaceRouletteWheelAt(const FTransform& Transform);

	/**
	 * Player starts a spin at Wheel (alive, not in GameOver, no casino screen open; AGSRouletteWheel::StartSpin: paid from run
	 * cash, one at a time). ForcedPocket (an index round the wheel) sets the winner (gs.Roulette.Spin, tests). The game doesn't pause.
	 */
	bool StartRouletteSpin(AGSPlayerState* Player, AGSRouletteWheel* Wheel, int32 ForcedPocket = INDEX_NONE);

	/**
	 * Pause the game while any player has an open upgrade offer or a slot machine's screen open (Prompt 79), unpause when
	 * none is left (called by UGSUpgradeComponent on every offer change and by Open/CloseSlotMachine). Only undoes a pause it
	 * made itself.
	 */
	void UpdateUpgradeChoicePause();

	bool IsPausedForUpgradeChoice() const { return bPausedForUpgradeChoice; }

	// --- Map travel ---

	/**
	 * Leave the run for the hub map (HubMap) now. Single-player: OpenLevel. Used by the run summary's return (after its
	 * fade) and by gs.Market.Teleport. TODO(co-op): ServerTravel so the whole party goes (M6).
	 */
	bool OpenHubMap();

	/** URL option (?GSSeed=N) the hub's Start Run portal passes when gs.Run.Seed chose the next run's seed. */
	static const TCHAR* RunSeedOption;

protected:
	/** Shown to a player when they die: the run summary with "Return to Market" (WBP_RunSummary). */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UGSRunSummaryWidget> RunSummaryWidgetClass;

	/** Seconds the screen fades to black between "Return to Market" and opening the hub map. */
	UPROPERTY(EditDefaultsOnly, Category = "Travel", meta = (ClampMin = "0", Units = "s"))
	float ReturnToHubFadeTime = 0.5f;

	/** Round timing (DA_RoundSettings). Falls back to UGSRoundSettings defaults if unset. */
	UPROPERTY(EditDefaultsOnly, Category = "Round")
	TObjectPtr<UGSRoundSettings> RoundSettings;

	/** Enemy Health / Damage multipliers by round (DA_DifficultyCurve). */
	UPROPERTY(EditDefaultsOnly, Category = "Difficulty")
	TObjectPtr<UGSDifficultyCurve> DifficultyCurve;

	/** GE_EnemyRoundScaling (UGSEnemyRoundScalingEffect child); SetByCaller Data.HealthMultiplier / Data.DamageMultiplier. */
	UPROPERTY(EditDefaultsOnly, Category = "Difficulty")
	TSubclassOf<UGameplayEffect> EnemyRoundScalingEffect;

	/** Leech: instant heal of the killer's own HealthOnKill, applied for each enemy kill (UGSHealthOnKillEffect). */
	UPROPERTY(EditDefaultsOnly, Category = "Upgrades")
	TSubclassOf<UGameplayEffect> HealthOnKillEffect;

	/** Enemy drops: cash split, scatter, lifetime, magnet, looks; XP and health orbs (DA_CashSettings). */
	UPROPERTY(EditDefaultsOnly, Category = "Economy")
	TObjectPtr<UGSCashSettings> CashSettings;

	/** Kill combo: window, cash multiplier steps, end on damage, XP option (DA_ComboSettings). No combos if unset. */
	UPROPERTY(EditDefaultsOnly, Category = "Economy")
	TObjectPtr<UGSComboSettings> ComboSettings;

	/** Player combat tuning: crit multiplier (DA_CombatSettings). The class defaults apply if unset. */
	UPROPERTY(EditDefaultsOnly, Category = "Combat")
	TObjectPtr<UGSCombatSettings> CombatSettings;

	/** Floating Gun: damage, fire rate, range, projectile, placement, crosshair clearance, look (DA_FloatingGunSettings). */
	UPROPERTY(EditDefaultsOnly, Category = "Combat")
	TObjectPtr<UGSFloatingGunSettings> FloatingGunSettings;

	/** Razor Cards: damage, fire rate, range, the homing card, look (DA_RazorCardsSettings). */
	UPROPERTY(EditDefaultsOnly, Category = "Combat")
	TObjectPtr<UGSRazorCardsSettings> RazorCardsSettings;

	/** Barbed Wire: radius, damage, tick, power bonuses, look (DA_BarbedWireSettings). */
	UPROPERTY(EditDefaultsOnly, Category = "Combat")
	TObjectPtr<UGSBarbedWireSettings> BarbedWireSettings;

	/** Dynamite: damage, blast radius, throw interval, range, the lobbed stick, power bonuses, look (DA_DynamiteSettings). */
	UPROPERTY(EditDefaultsOnly, Category = "Combat")
	TObjectPtr<UGSDynamiteSettings> DynamiteSettings;

	/** Lucky Coin: damage, flip interval, range, bounces, the homing coin, power bonuses, look (DA_LuckyCoinSettings). */
	UPROPERTY(EditDefaultsOnly, Category = "Combat")
	TObjectPtr<UGSLuckyCoinSettings> LuckyCoinSettings;

	/** Molotov: throw interval, range, the lobbed bottle, the fire patch, power bonuses, look (DA_MolotovSettings). */
	UPROPERTY(EditDefaultsOnly, Category = "Combat")
	TObjectPtr<UGSMolotovSettings> MolotovSettings;

	/** Tomahawk: damage, throw interval, range, flight, tomahawks per throw, power bonuses, look (DA_TomahawkSettings). */
	UPROPERTY(EditDefaultsOnly, Category = "Combat")
	TObjectPtr<UGSTomahawkSettings> TomahawkSettings;

	/** Prompt 61f crowd test (light cops, UGSCrowdSubsystem): grid, steering, touch damage, look (DA_CrowdSettings). */
	UPROPERTY(EditDefaultsOnly, Category = "Crowd")
	TObjectPtr<UGSCrowdSettings> CrowdSettings;

	/** Round-clear bonus: base, no damage, fast clear (DA_RoundClearSettings). No bonus if unset. */
	UPROPERTY(EditDefaultsOnly, Category = "Economy")
	TObjectPtr<UGSRoundClearSettings> RoundClearSettings;

	/** XP needed per player level + max level (DA_XPCurve). */
	UPROPERTY(EditDefaultsOnly, Category = "Progression")
	TObjectPtr<UGSXPCurve> XPCurve;

	/** Gameplay Effects granted on level-up and the 10% heal per level (DA_LevelRewards). */
	UPROPERTY(EditDefaultsOnly, Category = "Progression")
	TObjectPtr<UGSLevelRewards> LevelRewards;

	/** Upgrades, rarity weights, choices per offer and rerolls per run for level-up offers (DA_UpgradePool). */
	UPROPERTY(EditDefaultsOnly, Category = "Progression")
	TObjectPtr<UGSUpgradePool> UpgradePool;

	/** Prompt 78: the items a run can win (DA_ItemPool). */
	UPROPERTY(EditDefaultsOnly, Category = "Progression")
	TObjectPtr<UGSItemPool> ItemPool;

	/** Prompt 79: the slot machines (DA_SlotMachineSettings). */
	UPROPERTY(EditDefaultsOnly, Category = "Casino")
	TObjectPtr<UGSSlotMachineSettings> SlotMachineSettings;

	UPROPERTY(Transient)
	TObjectPtr<const UGSSlotMachineSettings> SlotMachineSettingsOverride;

	/** Prompt 85: the blackjack tables (DA_BlackjackSettings). */
	UPROPERTY(EditDefaultsOnly, Category = "Casino")
	TObjectPtr<UGSBlackjackSettings> BlackjackSettings;

	UPROPERTY(Transient)
	TObjectPtr<const UGSBlackjackSettings> BlackjackSettingsOverride;

	/** Prompt 86: the bookies (DA_BookieSettings). */
	UPROPERTY(EditDefaultsOnly, Category = "Casino")
	TObjectPtr<UGSBookieSettings> BookieSettings;

	UPROPERTY(Transient)
	TObjectPtr<const UGSBookieSettings> BookieSettingsOverride;

	/** Prompt 87: the poker hand (DA_PokerSettings). */
	UPROPERTY(EditDefaultsOnly, Category = "Casino")
	TObjectPtr<UGSPokerSettings> PokerSettings;

	UPROPERTY(Transient)
	TObjectPtr<const UGSPokerSettings> PokerSettingsOverride;

	/** Prompt 88: the roulette plaza (DA_RouletteSettings). */
	UPROPERTY(EditDefaultsOnly, Category = "Casino")
	TObjectPtr<UGSRouletteSettings> RouletteSettings;

	UPROPERTY(Transient)
	TObjectPtr<const UGSRouletteSettings> RouletteSettingsOverride;

	/** Pause the game while an upgrade is being chosen (design rule; the choice screen relies on it). */
	UPROPERTY(EditDefaultsOnly, Category = "Progression")
	bool bPauseDuringUpgradeChoice = true;

	/** Spawn ring / spacing / attempts for UGSSpawnLocationFinder (DA_SpawnSettings). Class defaults if unset. */
	UPROPERTY(EditDefaultsOnly, Category = "Round")
	TObjectPtr<UGSSpawnSettings> SpawnSettings;

	/** Spawns and tracks each round's enemies; Combat ends when its wave is cleared. Set WavesTable on BP_GSGameMode. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Round")
	TObjectPtr<UGSWaveDirector> WaveDirector;

	/** Start round 1 automatically when play begins. */
	UPROPERTY(EditDefaultsOnly, Category = "Round")
	bool bAutoStartRounds = true;

	/** The hub map (L_Hub_Graybox) the run returns to. */
	UPROPERTY(EditDefaultsOnly, Category = "Travel")
	TSoftObjectPtr<UWorld> HubMap;

private:
	/** Round 1: round number 1, its PreRound countdown. */
	void StartNextRound();
	/** Round starts now (Combat): the round number, its stats record and its wave. */
	void StartRound(int32 Round);
	/** Start the next round if the newest one is ready to roll over (or cleared), or the breather if it is due. */
	void TryRollOver();
	void HandleRollOverReady(int32 Round);
	void HandleRoundCleared(int32 Round);
	/** PreRound / Breather timer expiry. */
	void HandlePhaseTimerExpired();
	/** Save the profile once the round-clear vacuum has landed (at most ClearSaveMaxWait). */
	void ScheduleClearSave();
	void CheckClearSave();

	FTimerHandle PhaseTimer;
	FTimerHandle ClearSaveTimer;
	double ClearSaveStartTime = 0.0;
	int32 RoundClearSaves = 0;
	/** Rounds cleared whose "[round] ... cleared" line waits for their vacuum to land (written with the clear's save). */
	TArray<int32> PendingRoundLogs;
	/** Write the waiting "[round] ... cleared" lines now. */
	void FlushPendingRoundLogs();
	bool bRoundTimerPaused = false;

	/** SetRoundSettingsOverride (tests). */
	UPROPERTY(Transient)
	TObjectPtr<const UGSRoundSettings> RoundSettingsOverride;

	/** Logged once: remote players' cash pickups are not credited yet (co-op TODO). */
	bool bWarnedRemoteCash = false;
	int32 SpikedJacketHits = 0;

	/** SetHealthOrbDropChanceOverride (tests); < 0 = use DA_CashSettings. */
	float HealthOrbDropChanceOverride = -1.f;

	/** An enemy the player killed at Location: roll the health orb chance (run stream; none at 0, no dice at 1). */
	void RollHealthOrbDrop(const FVector& Location, float Chance);

	/** The shared kill path (HandleEnemyKilled, HandleCrowdKill). */
	void HandleKill(const FGSKillInfo& Kill);

	UPROPERTY(Transient)
	TObjectPtr<const UGSCrowdSettings> CrowdSettingsOverride;

	/** This GameMode paused the game for an upgrade choice (so it only unpauses its own pause). */
	bool bPausedForUpgradeChoice = false;

	/** Chain blasts waiting for their ChainDelay (cleared when a run starts). */
	TArray<FTimerHandle> PendingPowderKegs;

	int32 PowderKegBlasts = 0;
	int32 DoublePowderKegBlasts = 0;
	float LastPowderKegRadius = 0.f;

	/** Player killed an enemy at Location: roll the chance; on a hit, blast now, or after ChainDelay if a blast made the kill. */
	void TriggerPowderKeg(const FVector& Location, const AGSPlayerState* Player);

	/** The chain link of the blast now applying its damage (0 = none). Replaces the old bApplyingPowderKeg. */
	int32 PowderKegLinkApplying = 0;

	/** SetComboSettingsOverride (tests). */
	UPROPERTY(Transient)
	TObjectPtr<const UGSComboSettings> ComboSettingsOverride;

	/** SetCombatSettingsOverride (tests). */
	UPROPERTY(Transient)
	TObjectPtr<const UGSCombatSettings> CombatSettingsOverride;

	/** SetUpgradePoolOverride (tests). */
	UPROPERTY(Transient)
	TObjectPtr<const UGSUpgradePool> UpgradePoolOverride;

	/** SetRoundClearSettingsOverride (tests). */
	UPROPERTY(Transient)
	TObjectPtr<const UGSRoundClearSettings> RoundClearSettingsOverride;

	/** Set<Weapon>SettingsOverride (tests). */
	UPROPERTY(Transient)
	TObjectPtr<const UGSDynamiteSettings> DynamiteSettingsOverride;

	UPROPERTY(Transient)
	TObjectPtr<const UGSLuckyCoinSettings> LuckyCoinSettingsOverride;

	UPROPERTY(Transient)
	TObjectPtr<const UGSMolotovSettings> MolotovSettingsOverride;

	UPROPERTY(Transient)
	TObjectPtr<const UGSTomahawkSettings> TomahawkSettingsOverride;

	/** Round was cleared: work out its bonus (its own start, clear and damage taken), pay it and record it. */
	void PayRoundClearBonus(int32 Round);

	/** The return-to-hub fade finished: open the hub (or ?Restart without a HubMap). */
	void FinishReturnToHub();

	/** "[round] Round N cleared|died: time, wave, kills, cash + bonus, XP, damage, level, fallback spawns". */
	void LogRoundSummary(int32 Round, const TCHAR* Ending) const;

	FTimerHandle ReturnToHubTimer;

	/** Prompt 74 (Regen): every DA_CombatSettings RegenInterval, each living player heals HealthRegen x the interval. */
	FTimerHandle RegenTimer;
	void TickRegen();
	bool bReturningToHub = false;

	FRandomStream RunStream;
	int32 RunSeed = 0;

	UGSRunStats* GetRunStats() const;

	// --- Prompt 89: the run log ---
	EGSDamageSource CurrentKillSource = EGSDamageSource::Other;
	FString RunLogPath;
	FDateTime RunStartedAt;
	bool bRunLogFinal = false;
	/** Every 0.5 s of game time: Health samples, the cheat checks, the automatic player's time and the 30 s rows. */
	FTimerHandle RunLogTimer;
	void TickRunLog();
	/** Run time of the next 30 s row, and the run totals at the last row (its deltas). */
	float NextRunLogSampleAt = 30.f;
	int32 LastSampleKills = 0;
	float LastSampleDamageDealt = 0.f;
	float LastSampleDamageTaken = 0.f;
	/** Ending of the run's log on a death (written a frame later, once the killing hit is counted). */
	void WriteDeathRunLog();
	/** Health, level and run cash of the (first) player, for the run log; false if there is none. */
	bool GetRunLogPlayerState(float& OutHealth, float& OutMaxHealth, int32& OutLevel, int32& OutRunCash) const;
};

/**
 * Prompt 89: while alive, a kill counts its killing blow as Source in run stats (the run log's kills by source). Set around
 * the Health change of a hit (UGSAttributeSet) and a light guard's killing hit (UGSCrowdSubsystem::DamageCop).
 */
struct BANDITBALLER_API FGSKillSourceScope
{
	FGSKillSourceScope(const UWorld* World, EGSDamageSource Source);
	~FGSKillSourceScope();
	FGSKillSourceScope(const FGSKillSourceScope&) = delete;
	FGSKillSourceScope& operator=(const FGSKillSourceScope&) = delete;
private:
	TWeakObjectPtr<AGSGameMode> GameMode;
	EGSDamageSource Previous = EGSDamageSource::Other;
};
