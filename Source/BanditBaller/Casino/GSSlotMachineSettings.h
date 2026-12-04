// BanditBaller

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GSUpgradeData.h"
#include "GSSlotMachineSettings.generated.h"

class AGSSlotMachine;

/** Prompt 79: what one spin of a slot machine gives. */
UENUM(BlueprintType)
enum class EGSSlotOutcome : uint8
{
	Nothing,
	Cash,
	Item
};

/** Prompt 79: one of a machine's three bets (low, middle, high). */
USTRUCT(BlueprintType)
struct FGSSlotBet
{
	GENERATED_BODY()

	/** "Low", "Mid", "High" (the screen and gs.Slots.Spin). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bet")
	FText Name;

	/** The bet's price on a fresh machine (run cash). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bet", meta = (ClampMin = "1"))
	int32 StartPrice = 150;

	/** Chance (0..1) a spin pays cash back. Luck never changes it. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bet", meta = (ClampMin = "0", ClampMax = "1"))
	float CashChance = 0.18f;

	/** Chance (0..1) a spin gives nothing. Everything else is an item. Luck never changes it. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bet", meta = (ClampMin = "0", ClampMax = "1"))
	float NothingChance = 0.02f;

	/** An item's rarity weights (Luck multiplies Rare, Epic and Legendary by 1 + Luck, as for cards). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bet|Rarity", meta = (ClampMin = "0"))
	float CommonWeight = 70.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bet|Rarity", meta = (ClampMin = "0"))
	float RareWeight = 22.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bet|Rarity", meta = (ClampMin = "0"))
	float EpicWeight = 7.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bet|Rarity", meta = (ClampMin = "0"))
	float LegendaryWeight = 1.f;

	/** The chance an item is the item's share (1 - cash - nothing). */
	float GetItemChance() const { return FMath::Max(1.f - CashChance - NothingChance, 0.f); }

	/** A rarity's weight with Luck (Common unchanged). */
	float GetRarityWeight(EGSUpgradeRarity Rarity, float Luck = 0.f) const;

	/** A rarity's share of the items (0..1) with Luck. */
	float GetRarityShare(EGSUpgradeRarity Rarity, float Luck = 0.f) const;
};

/** Prompt 79: the dice of one spin (no item picked yet). */
struct FGSSlotRoll
{
	EGSSlotOutcome Outcome = EGSSlotOutcome::Nothing;
	/** Cash paid back (Cash only): the bet x a random multiplier, or x JackpotMultiplier on a jackpot. */
	int32 CashWon = 0;
	bool bJackpot = false;
	/** The item's rarity (Item only). */
	EGSUpgradeRarity Rarity = EGSUpgradeRarity::Common;
};

/**
 * Prompt 79: the slot machines of a run (DA_SlotMachineSettings, set as SlotMachineSettings on BP_GSGameMode). Where they
 * stand (MachineCount on the run map's AGSEventSpot markers: one in each suit quarter first, at least MinSpacing apart where
 * the spots allow), how near the player must be to use one, the three bets (price, odds, rarity weights), the price raise per
 * spin, the cash wins and the reels' time.
 */
UCLASS(BlueprintType, Const)
class BANDITBALLER_API UGSSlotMachineSettings : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UGSSlotMachineSettings();

	/** The machine actor (BP_GSSlotMachine). None = no machines. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Placement")
	TSubclassOf<AGSSlotMachine> MachineClass;

	/** Machines per run (one in each suit quarter first, the rest anywhere, the plaza too). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Placement", meta = (ClampMin = "0"))
	int32 MachineCount = 5;

	/** Machines stand at least this far apart where the spots allow (cm). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Placement", meta = (ClampMin = "0", Units = "cm"))
	float MinSpacing = 8000.f;

	/** The player can use a machine within this distance of it (cm, flat). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Use", meta = (ClampMin = "0", Units = "cm"))
	float UseRadius = 250.f;

	/** ... and within this height of it (cm). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Use", meta = (ClampMin = "0", Units = "cm"))
	float UseHeight = 200.f;

	/** The bets, low to high. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bets")
	TArray<FGSSlotBet> Bets;

	/** Each spin of a bet raises that bet's price on that machine by this share (0.2 = 20%), rounded to whole dollars. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bets", meta = (ClampMin = "0"))
	float PriceRaisePerSpin = 0.2f;

	/** A cash win pays the bet x a random multiplier in [CashWinMin, CashWinMax]. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cash", meta = (ClampMin = "0"))
	float CashWinMin = 1.25f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cash", meta = (ClampMin = "0"))
	float CashWinMax = 2.5f;

	/** Chance (0..1) a cash win is a jackpot instead: the bet x JackpotMultiplier. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cash", meta = (ClampMin = "0", ClampMax = "1"))
	float JackpotChance = 0.05f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cash", meta = (ClampMin = "0"))
	float JackpotMultiplier = 5.f;

	/** On a Legendary item, the chance (0..1) it is a Legendary-only item (Second Wind) when one can be given. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Items", meta = (ClampMin = "0", ClampMax = "1"))
	float LegendaryOnlyChance = 0.25f;

	/** The first item of a run is one of FirstItemChoices (Dash or Extra Jump), each equally likely. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Items")
	bool bFirstItemIsMovement = true;

	/** Prompt 80: the items the run's first item is picked from (Dash, Extra Jump). Empty = every movement item (bMovementItem). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Items")
	TArray<TObjectPtr<UGSUpgradeData>> FirstItemChoices;

	/** Real seconds the reels spin before the result shows (the game is paused). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Screen", meta = (ClampMin = "0", Units = "s"))
	float SpinDuration = 1.5f;

	/** The price after one more spin of a bet that cost Price. */
	int32 GetRaisedPrice(int32 Price) const;

	/** The dice of one spin of Bets[BetIndex] at Price, from Stream (the run stream; a private one for simulations). */
	FGSSlotRoll RollSpin(FRandomStream& Stream, int32 BetIndex, int32 Price, float Luck) const;

	/** A rarity for Bets[BetIndex]'s weights with Luck. */
	EGSUpgradeRarity RollRarity(FRandomStream& Stream, int32 BetIndex, float Luck) const;

	/** Bets[BetIndex] (null if out of range). */
	const FGSSlotBet* GetBet(int32 BetIndex) const { return Bets.IsValidIndex(BetIndex) ? &Bets[BetIndex] : nullptr; }

	/** "low" / "mid" / "high" (or a bet's name, or its number from 1) -> its index; INDEX_NONE if none. */
	int32 FindBet(const FString& Name) const;
};
