// BanditBaller

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GSBookieChallenge.h"
#include "GSUpgradeData.h"
#include "GSBookieBetComponent.generated.h"

class AGSBookie;
class AGSPlayerState;

/** Prompt 86: one of a bookie's three offers: the bet (tier), its challenge and the item it wins. */
USTRUCT(BlueprintType)
struct FGSBookieOffer
{
	GENERATED_BODY()

	/** Easy 0, medium 1, hard 2 (DA_BookieSettings Tiers). */
	UPROPERTY(BlueprintReadOnly, Category = "Bookie")
	int32 Tier = INDEX_NONE;

	/** Index into DA_BookieSettings Challenges. */
	UPROPERTY(BlueprintReadOnly, Category = "Bookie")
	int32 Challenge = INDEX_NONE;

	/** The item the bet wins (exactly this, at Rarity). Null if none could be offered. */
	UPROPERTY(BlueprintReadOnly, Category = "Bookie")
	TObjectPtr<const UGSUpgradeData> Item;

	UPROPERTY(BlueprintReadOnly, Category = "Bookie")
	EGSUpgradeRarity Rarity = EGSUpgradeRarity::Rare;

	/** Rolled while the player had no item: Dash or Extra Jump (what a first win gives). */
	UPROPERTY(BlueprintReadOnly, Category = "Bookie")
	bool bFirstItem = false;

	bool IsValid() const { return Item != nullptr && Challenge != INDEX_NONE && Tier != INDEX_NONE; }
	bool operator==(const FGSBookieOffer& Other) const
	{
		return Tier == Other.Tier && Challenge == Other.Challenge && Item == Other.Item && Rarity == Other.Rarity;
	}
};

/** Prompt 86: how a bet ended (the HUD's pop-up, logs, tests). */
USTRUCT(BlueprintType)
struct FGSBookieBetResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Bookie")
	bool bWon = false;

	UPROPERTY(BlueprintReadOnly, Category = "Bookie")
	FGSBookieOffer Offer;

	/** What the item's grant added (0 if lost, or if it paid cash instead). */
	UPROPERTY(BlueprintReadOnly, Category = "Bookie")
	float ItemValue = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Bookie")
	int32 Stake = 0;

	/** Cash paid instead of an item that can't be given any more. */
	UPROPERTY(BlueprintReadOnly, Category = "Bookie")
	int32 CashWon = 0;

	/** "met", "time ran out", "fired the gun", "died", ... */
	UPROPERTY(BlueprintReadOnly, Category = "Bookie")
	FString Reason;
};

DECLARE_MULTICAST_DELEGATE_OneParam(FGSOnBookieBetEnded, const FGSBookieBetResult& /*Result*/);

/**
 * Prompt 86: the player's bookie bet (run state on the PlayerState; at most one runs in the whole run: AGSGameMode::
 * IsAnyBookieBetRunning). AGSBookie::TakeBet starts it; it ticks in game time (so it stops whenever the game is paused),
 * hears the bettor's kills, damage and gun shots from AGSGameMode, and ends as won (the offer's item, given at once) or
 * lost (time out, the condition broken, death: the stake is gone). The bookie then rolls new offers.
 * TODO(co-op): not replicated; the HUD reads it locally.
 */
UCLASS(ClassGroup = (BanditBaller))
class BANDITBALLER_API UGSBookieBetComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UGSBookieBetComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	bool IsBetRunning() const { return bRunning; }

	/** Start a bet (Bookie has taken the stake already). False if one is running or the challenge has no class. */
	bool StartBet(AGSBookie* InBookie, const FGSBookieOffer& InOffer, int32 InStake, const FGSBookieChallengeDef& Def, float Target, float TimeLimit,
		float InNoItemCashMultiplier);

	/** End the running bet: won gives the offer's item at once; lost keeps nothing. The bookie rolls new offers. */
	void EndBet(bool bWon, const FString& Reason);

	/** A new run: drop a running bet without paying or counting it. */
	void DropBet();

	// --- Events from AGSGameMode (only this player's) ---
	void NotifyKill(const FGSKillInfo& Kill);
	void NotifyDamageTaken(float Amount);
	void NotifyGunFired();

	const FGSBookieOffer& GetOffer() const { return Offer; }
	int32 GetStake() const { return Stake; }
	float GetTimeLeft() const { return TimeLeft; }
	float GetTimeLimit() const { return TimeLimit; }
	const UGSBookieChallenge* GetChallenge() const { return Challenge; }
	AGSBookie* GetBookie() const { return Bookie.Get(); }
	const FGSBookieBetResult& GetLastResult() const { return LastResult; }
	/** Bets ended this run (won or lost). */
	int32 GetBetsEnded() const { return BetsEnded; }

	FGSOnBookieBetEnded OnBetEnded;

private:
	/** After an event or a tick: a broken condition loses, a met one wins. */
	void CheckChallenge();
	AGSPlayerState* GetPlayerState() const;

	UPROPERTY(Transient)
	TObjectPtr<UGSBookieChallenge> Challenge;

	TWeakObjectPtr<AGSBookie> Bookie;
	FGSBookieOffer Offer;
	int32 Stake = 0;
	float TimeLeft = 0.f;
	float TimeLimit = 0.f;
	float NoItemCashMultiplier = 2.f;
	bool bRunning = false;
	int32 BetsEnded = 0;
	FGSBookieBetResult LastResult;
};
