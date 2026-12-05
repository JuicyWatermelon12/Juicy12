// BanditBaller

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/DataTable.h"
#include "GSWaveDirector.generated.h"

class AGSEnemyCharacter;
class AGSSpawnTelegraph;
class UGSEnemyData;
class UGSRoundSettings;
class UGSWaveSettings;

/** One enemy type in a wave. */
USTRUCT(BlueprintType)
struct FGSWaveEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wave")
	TObjectPtr<UGSEnemyData> EnemyData;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wave", meta = (ClampMin = "0"))
	int32 Count = 1;
};

/**
 * DT_Waves row, one per round ("Round1", "Round2", ...). Rounds past the last row are generated from a budget.
 * (The spawn interval and batch size were removed in Prompt 59: a round's enemies now arrive one at a time over
 * DA_RoundSettings RoundSpawnWindow.)
 */
USTRUCT(BlueprintType)
struct FGSWaveRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wave")
	TArray<FGSWaveEntry> Enemies;
};

/** A spawn point that is showing its telegraph; the enemy appears at SpawnAt and belongs to Round. */
USTRUCT()
struct FGSPendingSpawn
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<UGSEnemyData> EnemyData;

	FVector Location = FVector::ZeroVector;
	FVector FaceTowards = FVector::ZeroVector;
	double SpawnAt = 0.0;
	int32 Round = 0;
	TWeakObjectPtr<AGSSpawnTelegraph> Telegraph;
};

/** One open round's wave (several can be open at once: rounds roll over, Prompt 59). */
USTRUCT()
struct FGSRoundWave
{
	GENERATED_BODY()

	int32 Round = 0;

	/** Enemies still to place, shuffled (taken from the back). */
	UPROPERTY()
	TArray<TObjectPtr<UGSEnemyData>> Queue;

	/**
	 * The queue in arrivals (Prompt 61), also taken from the back: each entry is how many of the queue's last enemies
	 * arrive together (1, or a pack's size). Sums to Queue.Num(). A pack cut short by a cap keeps its rest here.
	 */
	TArray<int32> ArrivalSizes;

	/** Arrivals in the whole wave (a pack counts once); the spawn gap is the window / this. */
	int32 Arrivals = 0;

	/** Special enemies (full AGSEnemyCharacters) in the round. */
	int32 Total = 0;
	int32 Spawned = 0;
	int32 Killed = 0;
	/** Removed without dying (fell out of the world, debug removal, the safety guard). */
	int32 Lost = 0;
	/** Its spawns showing a telegraph. */
	int32 Pending = 0;

	/** Its spawned enemies still alive. */
	TArray<TWeakObjectPtr<AGSEnemyCharacter>> Enemies;

	/** Server world time the round started, its spawn gap and when its next enemy is due. */
	double StartTime = 0.0;
	float Gap = 1.f;
	double NextSpawnAt = 0.0;
	/** World time each of its spawns started its telegraph (tests: the spacing). */
	TArray<double> SpawnTimes;

	/** OnRollOverReady was sent for it. */
	bool bRollOverSent = false;

	/**
	 * Prompt 64c: OnRoundCleared was sent for it: its crowd is gone (or, in a round with no crowd, every enemy). It stays
	 * open while its specials are alive or still to arrive, and leaves once they are gone too.
	 */
	bool bCleared = false;

	// Spawn-point bookkeeping for the round's log line and tests.
	int32 OnScreenSpawns = 0;
	int32 FallbackSpawns = 0;
	int32 PeakAlive = 0;
	float MinSpawnDistance = TNumericLimits<float>::Max();
	float MaxSpawnDistance = 0.f;

	// --- The crowd (Prompt 61h): light cops, placed by UGSCrowdSubsystem ---

	/** Light cops still to arrive (type indices into DA_CrowdSettings Types, shuffled; taken from the back). */
	TArray<uint8> CrowdQueue;
	int32 CrowdTotal = 0;
	/** Prompt 76: the Raise the Stakes share the round started with (its crowd is CopsByRound x (1 + this)). */
	float StakesBonus = 0.f;
	int32 CrowdSpawned = 0;
	int32 CrowdKilled = 0;
	/** Removed without dying (skip, gs.Round.Set). */
	int32 CrowdLost = 0;
	/** Light cops per type in the round (Types order). */
	TArray<int32> CrowdByType;
	/** The crowd arrives evenly over the window: one cop every CrowdGap, the next due at CrowdNextAt. */
	float CrowdGap = 0.f;
	double CrowdNextAt = 0.0;
	/** Held back by the crowd cap: when room appears one comes and the next is due one gap later (nothing banked). */
	bool bCrowdHeld = false;

	/** Prompt 89: its specials by on-screen type name as bought ("Armed Guard 3, Shield 1"; the run log). */
	FString SpecialsByType;

	int32 GetCrowdAlive() const { return FMath::Max(0, CrowdSpawned - CrowdKilled - CrowdLost); }
	/** Every enemy of the round: specials and light cops. */
	int32 GetTotalAll() const { return Total + CrowdTotal; }
	bool HasCrowd() const { return CrowdTotal > 0; }
	/** Light cops not yet killed (alive + still to arrive). */
	int32 GetCrowdRemaining() const { return FMath::Max(0, CrowdTotal - CrowdKilled - CrowdLost); }
	/** Specials not yet killed (alive + telegraphing + still to spawn). */
	int32 GetSpecialsRemaining() const { return FMath::Max(0, Total - Killed - Lost); }
	/**
	 * Prompt 64c: what the round's clear and roll-over count: its light cops (the specials no longer count), or its
	 * specials in a round with no crowd (tests).
	 */
	int32 GetRuleTotal() const { return HasCrowd() ? CrowdTotal : Total; }
	/** The round's "enemies left": not yet killed of GetRuleTotal. */
	int32 GetRemaining() const { return HasCrowd() ? GetCrowdRemaining() : GetSpecialsRemaining(); }
	/** Specials alive. */
	int32 GetAlive() const { return Enemies.Num(); }
	/** Every enemy has spawned and none is alive: the round is over and leaves the open rounds. */
	bool IsFinished() const { return Queue.IsEmpty() && Pending == 0 && Enemies.IsEmpty() && CrowdQueue.IsEmpty() && GetCrowdAlive() == 0; }
	/** Prompt 64c: the round clears: all of its light cops have arrived and none is alive (no crowd: IsFinished). */
	bool IsClearReached() const { return HasCrowd() ? CrowdQueue.IsEmpty() && GetCrowdAlive() == 0 : IsFinished(); }
	float GetClosestSpawnDistance() const { return MinSpawnDistance < TNumericLimits<float>::Max() ? MinSpawnDistance : 0.f; }
};

DECLARE_MULTICAST_DELEGATE_OneParam(FGSOnRoundWaveEvent, int32 /*Round*/);

/**
 * Server-only component on AGSGameMode that runs the waves of the open rounds (Prompt 59: rounds overlap).
 *
 * Wave contents (Prompt 61h): a crowd of light cops (DA_CrowdSettings CopsByRound: Beat Cops, and Rushers from their
 * MinRound at a rolled share) and special enemies bought from DA_WaveSettings EnemyPool with a budget of the crowd count /
 * CrowdPerBudgetPoint (UGSEnemyData SpawnCost and MinRound; Prompt 64b: at most MaxRangedShare of the specials ranged, at
 * most MaxAliveOfType of a type). The counts,
 * shares, order and purchase use a stream made from the run seed and the round (UGSRunRandom::MakeRoundStream), so the
 * same seed gives the same rounds however fast the player kills. DT_Waves is no longer read (Prompt 61h).
 *
 * Spawning: the light cops arrive evenly over DA_RoundSettings RoundSpawnWindow, many a frame (UGSCrowdSubsystem places
 * them 35-60 m out, no markers); light cops alive (every round) are capped at the newest round's crowd count. The
 * specials come one at a time, the next one gap after the last (RoundSpawnWindow / arrivals, kept between MinSpawnGap
 * and MaxSpawnGap), at UGSSpawnLocationFinder points with a telegraph first, within MaxAliveEnemies. Older rounds first.
 * At a cap nothing is banked: when room appears one comes and the next is due one gap later. Every enemy carries its round.
 *
 * Events: OnRollOverReady(Round) once, when a round has RollOverShare (10%) of its light cops or fewer left or
 * RoundTimeLimit (45 s) has passed since it started; OnRoundCleared(Round) once, when its last light cop is gone (Prompt
 * 64c: its specials no longer count; a round with no crowd: its last enemy). A cleared round stays open while its specials
 * are alive or still to arrive. Both are broadcast after the director's state is consistent, so a handler may start the
 * next round. Mirrors the newest round's counts and every round's alive enemies onto AGSGameState.
 */
UCLASS(ClassGroup = (BanditBaller), meta = (BlueprintSpawnableComponent))
class BANDITBALLER_API UGSWaveDirector : public UActorComponent
{
	GENERATED_BODY()

public:
	UGSWaveDirector();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Start Round's wave (its first enemy is due now). An open wave of the same round is replaced. */
	void StartRoundWave(int32 Round);

	/**
	 * Stop every open round without clearing it (no events): cancel the telegraphs and what is left to spawn.
	 * bDespawnLeftovers removes their living enemies (gs.Round.Set); otherwise they stay (death: GameOver).
	 */
	void StopAll(bool bDespawnLeftovers);

	/**
	 * Remove what is left of every open round (unspawned, telegraphing and living enemies, counted as lost) so each one
	 * clears now (OnRoundCleared; a round already cleared just leaves). gs.Round.Skip. Returns the rounds newly cleared.
	 */
	int32 ForceClearOpenRounds(const TCHAR* Why);

	/** Any round open. */
	bool IsWaveActive() const { return !ActiveRounds.IsEmpty(); }
	const TArray<FGSRoundWave>& GetActiveRounds() const { return ActiveRounds; }
	const FGSRoundWave* FindRoundWave(int32 Round) const;
	/** Highest open round (0 if none). */
	int32 GetNewestRound() const;

	/** Round is open and has RollOverShare of its light cops or fewer left (GetRuleTotal), or RoundTimeLimit has passed since it started. */
	bool IsRollOverReady(int32 Round) const;

	// --- The newest open round (or, with none open, the last one that finished) ---
	int32 GetTotal() const;
	int32 GetSpawned() const;
	int32 GetKilled() const;
	/** Not yet killed (alive + telegraphing + still to spawn). */
	int32 GetRemaining() const;
	int32 GetFallbackSpawns() const;
	int32 GetOnScreenSpawns() const;
	/** Closest / farthest chosen spawn point from its player (cm); 0 before the first spawn of the round. */
	float GetClosestSpawnDistance() const;
	float GetFarthestSpawnDistance() const;

	// --- Every open round together (what the alive cap counts) ---
	/** Special enemies alive. */
	int32 GetAlive() const;
	/** Light cops of every open round alive (what the crowd cap counts). */
	int32 GetCrowdAlive() const;
	/** The crowd cap in effect: the newest round's crowd count, at most DA_CrowdSettings MaxRoundCopsAlive (Prompt 76). */
	int32 GetCrowdCap() const;

	/**
	 * Prompt 76: the players' Raise the Stakes share now (the RaiseTheStakes attribute; the highest of the players).
	 * A round that starts takes it. TODO(co-op): one share for the party.
	 */
	float GetStakesBonus() const;

	/** The breather: nothing spawns while paused (queues kept); on resume what is due comes from then on. */
	void SetSpawningPaused(bool bPaused);
	bool IsSpawningPaused() const { return bSpawningPaused; }
	/** Spawn points currently showing a telegraph. */
	int32 GetPending() const { return PendingSpawns.Num(); }

	/** Alive cap in effect (gs.Wave.MaxAlive overrides DA_WaveSettings), for every round together. */
	int32 GetMaxAlive() const;

	/** Wave enemies of this type alive or telegraphing, every open round together (UGSEnemyData::MaxAliveOfType). */
	int32 GetAliveOfType(const UGSEnemyData* Data) const;

	// --- Tests (seed replays) ---

	/** The newest round's enemies not yet telegraphed (shuffled; taken from the back). */
	const TArray<TObjectPtr<UGSEnemyData>>& GetSpawnQueue() const;

	/** Spawns currently telegraphing (every round): enemy type, location and round. */
	const TArray<FGSPendingSpawn>& GetPendingSpawns() const { return PendingSpawns; }

	/** Telegraph the newest round's next enemy now instead of when it is due (same rules: alive cap, finder, run stream). */
	void SpawnNextBatchNow();

	/** Tests (Prompt 63b): put one Data at the far end of Round's specials line (one arrival; the round's counts follow). */
	bool AddToQueueBackForTest(int32 Round, UGSEnemyData* Data);

	/** Tests (seed replays): place the newest round's next Count light cops now (same rules: the crowd cap, its stream). */
	int32 SpawnNextCrowdNow(int32 Count);

	/** DT_Waves row "RoundN"; nullptr if there is none (the round is generated). */
	const FGSWaveRow* FindWaveRow(int32 Round) const;

	/** Highest N with a "RoundN" row in DT_Waves (0 if none). */
	int32 GetLastTableRound() const;

	const UGSWaveSettings& GetSettings() const;

	/** Tests: use Settings instead of DA_WaveSettings until cleared (nullptr), e.g. a copy with another pool. */
	void SetWaveSettingsOverride(const UGSWaveSettings* Settings) { WaveSettingsOverride = Settings; }

	/**
	 * What Round's wave is made of, in spawn order reversed (the queue is taken from the back), from the round stream:
	 * the DT_Waves row or the bought wave, shuffled. Same seed and round, same wave. OutSource describes it for logs.
	 */
	void BuildRoundWave(int32 Round, TArray<TObjectPtr<UGSEnemyData>>& OutQueue, FString* OutSource = nullptr,
		TArray<int32>* OutArrivalSizes = nullptr, TArray<uint8>* OutCrowd = nullptr, float StakesBonus = -1.f, float* OutSpecialsBudget = nullptr) const;

	/**
	 * The light cops of Round (type indices, shuffled; the queue is taken from the back), and how many per type. The count
	 * is CopsByRound x (1 + StakesBonus) (Prompt 76; BuildRoundWave passes GetStakesBonus() unless given one).
	 */
	void BuildRoundCrowd(int32 Round, FRandomStream& Stream, TArray<uint8>& OutCrowd, TArray<int32>* OutByType = nullptr, float StakesBonus = 0.f) const;

	/**
	 * Buy enemies for a generated wave: repeatedly pick (run stream) a random pool enemy that is unlocked
	 * (MinRound <= Round) and affordable, until nothing fits the budget or MaxCount is reached.
	 * Ranged cap: a ranged enemy (bRanged) can only be picked while (ranged + 1) <= MaxRangedShare x (count + 1), so the
	 * wave never ends above that share; otherwise the pick is among the other affordable types. 1 = no cap.
	 * Packs (Prompt 61): a pack type (UGSEnemyData::PackMax > 1) is bought PackMin..PackMax at a time, its size rolled on
	 * the same stream after the pick; it needs room for a whole PackMin pack. OutArrivalSizes gets one entry per pick (1,
	 * or the pack's size), in buying order.
	 * Per-type cap (Prompt 61c): a type with UGSEnemyData::MaxWaveShare can only be picked while (its count + n) <= share x
	 * (count + n) for the n it adds (a pack is cut to fit; below PackMin it isn't offered), together with the ranged cap.
	 * Prompt 64b: the caps count the bought enemies only (a round's specials, not its light cops); the ranged cap holds only
	 * while a non-ranged type is unlocked; a type with MaxAliveOfType > 0 is bought at most that many times.
	 */
	static void PurchaseWave(const UObject* WorldContextObject, const TArray<TObjectPtr<UGSEnemyData>>& Pool, float Budget, int32 Round,
		int32 MaxCount, TArray<UGSEnemyData*>& OutEnemies, float* OutBudgetLeft = nullptr, float MaxRangedShare = 1.f,
		TArray<int32>* OutArrivalSizes = nullptr);

	/** The same purchase drawing from Stream (a round's own stream). */
	static void PurchaseWaveFromStream(FRandomStream& Stream, const TArray<TObjectPtr<UGSEnemyData>>& Pool, float Budget, int32 Round,
		int32 MaxCount, TArray<UGSEnemyData*>& OutEnemies, float* OutBudgetLeft = nullptr, float MaxRangedShare = 1.f,
		TArray<int32>* OutArrivalSizes = nullptr);

	/** Share of Enemies that is ranged (0..1; 0 for an empty list). */
	static float GetRangedShare(const TArray<UGSEnemyData*>& Enemies);

	/** Share of Enemies that is Type (0..1; 0 for an empty list). */
	static float GetTypeShare(const TArray<UGSEnemyData*>& Enemies, const UGSEnemyData* Type);

	/**
	 * Server: Enemy just became a ragdoll corpse (any enemy, wave or not). Keeps at most DA_WaveSettings MaxCorpses: the
	 * oldest corpses are destroyed first.
	 */
	void RegisterCorpse(AGSEnemyCharacter* Enemy);

	/** Ragdoll corpses in the world now (tests), and how many the limit removed early this session. */
	int32 GetCorpseCount() const;
	int32 GetCorpsesRemovedByLimit() const { return CorpsesRemovedByLimit; }

	/** A round is down to its roll-over point (see IsRollOverReady). */
	FGSOnRoundWaveEvent OnRollOverReady;

	/** A round's last light cop is gone (killed, or removed by ForceClearOpenRounds); a round with no crowd: its last enemy. */
	FGSOnRoundWaveEvent OnRoundCleared;

protected:
	virtual void BeginPlay() override;

	/** DT_Waves (row struct FGSWaveRow). */
	UPROPERTY(EditDefaultsOnly, Category = "Waves", meta = (RequiredAssetDataTags = "RowStructure=/Script/BanditBaller.GSWaveRow"))
	TObjectPtr<UDataTable> WavesTable;

	/** Budget, pool, ranged cap, alive cap and telegraph (DA_WaveSettings). Class defaults if unset. */
	UPROPERTY(EditDefaultsOnly, Category = "Waves")
	TObjectPtr<UGSWaveSettings> WaveSettings;

	UPROPERTY(Transient)
	TObjectPtr<const UGSWaveSettings> WaveSettingsOverride;

private:
	const UGSRoundSettings& GetRoundSettings() const;
	FGSRoundWave* FindRoundWaveMutable(int32 Round);
	/** The newest open round, else the last finished one (for the "current wave" getters). */
	const FGSRoundWave* GetReportedRound() const;

	/** Place every enemy that is due (older rounds first), within the alive caps. */
	void SpawnDueEnemies();
	/** Place Wave's light cops that are due, within the crowd cap. */
	void SpawnDueCrowd(FGSRoundWave& Wave, double Now, int32& InOutRoom);
	void HandleCrowdKilled(const FVector& Location, AActor* Killer, int32 Round);
	APlayerController* PickLivingPlayer() const;
	/**
	 * Telegraph Wave's next arrival at a ring point: one enemy, or a pack placed around the point. At most Room of it
	 * (the caps' room); the rest of a pack stays as the next arrival. DueTime is when it was due (for the even spacing).
	 * Returns how many were placed; bOutWholeArrival is false when a pack was cut short.
	 */
	int32 SpawnOne(FGSRoundWave& Wave, double DueTime, int32 Room, bool& bOutWholeArrival);

	/** Room for Wave's next arrival: the alive cap's, and its type's MaxAliveOfType. */
	int32 GetRoomForNext(const FGSRoundWave& Wave, bool* bOutTypeLimited = nullptr) const;

	/**
	 * Prompt 63b: when Wave's next arrival is at its type's MaxAliveOfType (and the alive cap has room), move the nearest
	 * arrival further back whose type has room to the front of the line (a pack as one block); the others keep their
	 * order. Returns true if one was moved. Nothing moves when no type in the queue has room.
	 */
	bool BringForwardArrivalWithRoom(FGSRoundWave& Wave);

	/** Rounds that logged a moved arrival (one Log line per round, Verbose after). */
	TSet<int32> RoundsLoggedBroughtForward;
	void ResolvePendingSpawns();
	/** Check Wave for roll-over and clear (events queued, sent by FlushEvents). */
	void CheckRound(FGSRoundWave& Wave);
	/** Remove the finished rounds, push the counts and send the queued events. */
	void FlushEvents();
	void PushCounts() const;
	void UpdateTickEnabled();
	void LogRoundFinished(const FGSRoundWave& Wave) const;

	UFUNCTION()
	void HandleEnemyKilled(AActor* Enemy, AActor* Killer);

	UFUNCTION()
	void HandleEnemyDestroyed(AActor* DestroyedActor);

	UPROPERTY(Transient)
	TArray<FGSRoundWave> ActiveRounds;

	UPROPERTY(Transient)
	TArray<FGSPendingSpawn> PendingSpawns;

	/** The last round that finished (the "current wave" getters with no round open). */
	UPROPERTY(Transient)
	FGSRoundWave LastFinished;

	/** Corpses oldest first. */
	TArray<TWeakObjectPtr<AGSEnemyCharacter>> Corpses;
	int32 CorpsesRemovedByLimit = 0;

	TArray<int32> QueuedRollOvers;
	TArray<int32> QueuedClears;
	/** Prompt 64c: cleared rounds whose specials are all gone too: they leave the open rounds. */
	TArray<int32> QueuedRetires;
	bool bFlushing = false;
	bool bLoggedCap = false;
	bool bLoggedCrowdCap = false;
	bool bSpawningPaused = false;
	/** Light cop placement stream per round (from the run seed and the round). */
	TMap<int32, FRandomStream> CrowdStreams;
};
