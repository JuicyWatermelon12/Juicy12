// BanditBaller

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "GSBookieChallenge.generated.h"

class APawn;
class UGSBookieChallenge;
struct FGSKillInfo;

/** Prompt 86: one difficulty's numbers for a bookie challenge (easy, medium, hard). */
USTRUCT(BlueprintType)
struct FGSBookieChallengeNumbers
{
	GENERATED_BODY()

	/** What the challenge asks: a share of the round's crowd count (0.05 = 5%), a count, or seconds (by challenge). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Challenge", meta = (ClampMin = "0"))
	float Amount = 0.f;

	/** The least a share of the crowd can ask (Body count, Hands off). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Challenge", meta = (ClampMin = "0"))
	int32 MinCount = 0;

	/** Seconds the bet runs (game time; it stops while the game is paused). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Challenge", meta = (ClampMin = "1", Units = "s"))
	float TimeLimit = 30.f;
};

/**
 * Prompt 86: a bookie challenge in DA_BookieSettings: its name and text, the code that judges it (ChallengeClass, a
 * UGSBookieChallenge subclass) and its numbers per difficulty. A new challenge is a row here and a small subclass.
 */
USTRUCT(BlueprintType)
struct FGSBookieChallengeDef
{
	GENERATED_BODY()

	/** "BodyCount", "Untouchable", ... (debug, tests). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Challenge")
	FName Id;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Challenge")
	FText DisplayName;

	/** The challenge on the screen and the HUD: {Target}, {Time} and {Param} are filled in. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Challenge")
	FText Description;

	/** The progress line's unit ("kills", "s"). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Challenge")
	FText ProgressUnit;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Challenge")
	TSubclassOf<UGSBookieChallenge> ChallengeClass;

	/** Offered from this round on. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Challenge", meta = (ClampMin = "1"))
	int32 MinRound = 1;

	/** A number of the challenge's own (Speed: the share of running speed to stay above, 1.5). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Challenge")
	float Param = 0.f;

	/** Easy, medium, hard. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Challenge")
	TArray<FGSBookieChallengeNumbers> Numbers;

	const FGSBookieChallengeNumbers* GetNumbers(int32 Tier) const { return Numbers.IsValidIndex(Tier) ? &Numbers[Tier] : nullptr; }
};

/** Prompt 86: what a challenge's target depends on when it is shown or taken. */
struct FGSBookieContext
{
	int32 Round = 1;
	/** The current round's light guards (its crowd count, Raise the Stakes included). */
	int32 RoundCrowdCount = 0;
};

/**
 * Prompt 86: the code that judges one bookie challenge while its bet runs (UGSBookieBetComponent makes one per bet).
 * Subclasses compute their target and react to the events they care about; the bet component asks IsMet / IsFailed after
 * each event and each tick, and at the time limit (WinsWhenTimeRunsOut: Untouchable).
 */
UCLASS(Abstract)
class BANDITBALLER_API UGSBookieChallenge : public UObject
{
	GENERATED_BODY()

public:
	/** The target for Numbers in Context (the CDO answers this for the screen before a bet is taken). */
	virtual float ComputeTarget(const FGSBookieChallengeDef& InDef, const FGSBookieChallengeNumbers& Numbers, const FGSBookieContext& Context) const;

	/** Offered now (MinRound by default). */
	virtual bool IsAvailable(const FGSBookieChallengeDef& InDef, int32 Round) const { return Round >= InDef.MinRound; }

	/** True if the time running out wins (survive challenges) instead of losing. */
	virtual bool WinsWhenTimeRunsOut() const { return false; }

	/** Whole numbers on the screen (counts) or seconds with one decimal. */
	virtual bool IsCountTarget() const { return true; }

	void Begin(const FGSBookieChallengeDef& InDef, int32 InTier, float InTarget);

	// --- Events (only the bettor's) ---
	virtual void OnKill(const FGSKillInfo& Kill) {}
	virtual void OnDamageTaken(float Amount) {}
	virtual void OnGunFired() {}
	virtual void OnTick(float DeltaSeconds, const APawn* Pawn, float RunningSpeed) {}

	float GetProgress() const { return Progress; }
	float GetTarget() const { return Target; }
	bool IsMet() const { return !WinsWhenTimeRunsOut() && Progress >= Target; }
	bool IsFailed() const { return bFailed; }
	const FString& GetFailReason() const { return FailReason; }
	const FGSBookieChallengeDef& GetDef() const { return Def; }

	/** Def's description for Target and Numbers ("Kill 10 enemies in 30 s"). */
	static FText Describe(const FGSBookieChallengeDef& InDef, const FGSBookieChallengeNumbers& Numbers, float InTarget);

protected:
	void Fail(const FString& Reason);

	FGSBookieChallengeDef Def;
	int32 Tier = 0;
	float Target = 0.f;
	float Progress = 0.f;
	bool bFailed = false;
	FString FailReason;
};

/** Body count: kill a share of the round's crowd count (at least MinCount) in the time. Any enemy kill counts. */
UCLASS()
class BANDITBALLER_API UGSBookieChallenge_BodyCount : public UGSBookieChallenge
{
	GENERATED_BODY()

public:
	virtual float ComputeTarget(const FGSBookieChallengeDef& InDef, const FGSBookieChallengeNumbers& Numbers, const FGSBookieContext& Context) const override;
	virtual void OnKill(const FGSKillInfo& Kill) override;
};

/** Untouchable: take no damage for the time (a hit a Floating Shield or the dash's invulnerability stops doesn't count). */
UCLASS()
class BANDITBALLER_API UGSBookieChallenge_Untouchable : public UGSBookieChallenge
{
	GENERATED_BODY()

public:
	virtual float ComputeTarget(const FGSBookieChallengeDef& InDef, const FGSBookieChallengeNumbers& Numbers, const FGSBookieContext& Context) const override;
	virtual bool WinsWhenTimeRunsOut() const override { return true; }
	virtual bool IsCountTarget() const override { return false; }
	virtual void OnDamageTaken(float Amount) override;
	virtual void OnTick(float DeltaSeconds, const APawn* Pawn, float RunningSpeed) override;
};

/** Headhunter: kill Amount special enemies (full enemy characters, not light guards) in the time. */
UCLASS()
class BANDITBALLER_API UGSBookieChallenge_Headhunter : public UGSBookieChallenge
{
	GENERATED_BODY()

public:
	virtual void OnKill(const FGSKillInfo& Kill) override;
};

/** Speed: spend Amount seconds above Param x running speed (the current MoveSpeed) within the time. */
UCLASS()
class BANDITBALLER_API UGSBookieChallenge_Speed : public UGSBookieChallenge
{
	GENERATED_BODY()

public:
	virtual bool IsCountTarget() const override { return false; }
	virtual void OnTick(float DeltaSeconds, const APawn* Pawn, float RunningSpeed) override;
};

/** Hands off: Body count without firing the gun (the automatic weapons' kills count); a shot loses the bet. */
UCLASS()
class BANDITBALLER_API UGSBookieChallenge_HandsOff : public UGSBookieChallenge_BodyCount
{
	GENERATED_BODY()

public:
	virtual void OnGunFired() override;
};
