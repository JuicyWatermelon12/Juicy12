// BanditBaller

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GSEventSpot.h"
#include "GSBlackjackSettings.generated.h"

class AGSBlackjackTable;

/** Prompt 85: one of a table's three stakes (low, middle, high). */
USTRUCT(BlueprintType)
struct FGSBlackjackStake
{
	GENERATED_BODY()

	/** "Low", "Mid", "High" (the screen). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stake")
	FText Name;

	/** The stake's price at a fresh table (run cash). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stake", meta = (ClampMin = "1"))
	int32 StartPrice = 150;

	/**
	 * The slot machine bet (DA_SlotMachineSettings.Bets) whose rarity weights a won item rolls on before it is raised
	 * (RarityStepsUp). Low 0, Mid 1, High 2.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stake", meta = (ClampMin = "0"))
	int32 SlotBetForRarity = 0;
};

/**
 * Prompt 85: the blackjack tables of a run (DA_BlackjackSettings, set as BlackjackSettings on BP_GSGameMode). Where they
 * stand (TableCount on the run map's AGSEventSpot markers in Quarter that no slot machine uses), how near the player must be
 * to use one, the three stakes, the price raise per deal, the dealer's rule and what a hand pays.
 */
UCLASS(BlueprintType, Const)
class BANDITBALLER_API UGSBlackjackSettings : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UGSBlackjackSettings();

	/** The table actor (BP_GSBlackjackTable). None = no tables. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Placement")
	TSubclassOf<AGSBlackjackTable> TableClass;

	/** Tables per run. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Placement", meta = (ClampMin = "0"))
	int32 TableCount = 3;

	/** The quarter the tables stand in (Diamonds). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Placement")
	EGSQuarter Quarter = EGSQuarter::Diamonds;

	/** Tables stand at least this far apart where the spots allow (cm). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Placement", meta = (ClampMin = "0", Units = "cm"))
	float MinSpacing = 4000.f;

	/** The player can use a table within this distance of it (cm, flat). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Use", meta = (ClampMin = "0", Units = "cm"))
	float UseRadius = 250.f;

	/** ... and within this height of it (cm). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Use", meta = (ClampMin = "0", Units = "cm"))
	float UseHeight = 200.f;

	/** The stakes, low to high. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stakes")
	TArray<FGSBlackjackStake> Stakes;

	/** Each deal of a stake raises that stake's price at that table by this share (0.2 = 20%), rounded to whole dollars. A split or a double doesn't. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stakes", meta = (ClampMin = "0"))
	float PriceRaisePerDeal = 0.2f;

	/** The dealer draws below this total and stands on it or more (soft totals included). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rules", meta = (ClampMin = "2", ClampMax = "21"))
	int32 DealerStandsOn = 17;

	/** A won item's rarity is the slot bet's roll raised this many steps (Legendary stays Legendary). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Payout", meta = (ClampMin = "0"))
	int32 RarityStepsUp = 1;

	/** Items for a won hand; a doubled won hand gets DoubledWinItems, each rolled on its own. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Payout", meta = (ClampMin = "0"))
	int32 WinItems = 1;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Payout", meta = (ClampMin = "0"))
	int32 DoubledWinItems = 2;

	/** A natural pays its item and the stake back times this (2 = the stake back doubled). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Payout", meta = (ClampMin = "0"))
	float NaturalCashMultiplier = 2.f;

	/** When no item can be given (every item at its limit), a prize pays the deal's price times this in run cash instead. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Payout", meta = (ClampMin = "0"))
	float NoItemCashMultiplier = 2.f;

	/** The price after one more deal of a stake that cost Price. */
	int32 GetRaisedPrice(int32 Price) const;

	/** Stakes[StakeIndex] (null if out of range). */
	const FGSBlackjackStake* GetStake(int32 StakeIndex) const { return Stakes.IsValidIndex(StakeIndex) ? &Stakes[StakeIndex] : nullptr; }

	/** "low" / "mid" / "high" (or a stake's name, or its number from 1) -> its index; INDEX_NONE if none. */
	int32 FindStake(const FString& Name) const;
};
