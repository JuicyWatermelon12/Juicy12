// BanditBaller

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GSEventSpot.h"
#include "GSPoker.h"
#include "GSUpgradeData.h"
#include "GSPokerSettings.generated.h"

class AGSPokerCard;
class AGSPokerHandIn;

/** Prompt 87: what a poker hand pays when handed in. */
USTRUCT(BlueprintType)
struct FGSPokerPrize
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Prize")
	EGSPokerHand Hand = EGSPokerHand::HighCard;

	/** The items' rarity (each picked by UGSItemPool::PickPrize). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Prize")
	EGSUpgradeRarity Rarity = EGSUpgradeRarity::Common;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Prize", meta = (ClampMin = "0"))
	int32 Count = 1;
};

/**
 * Prompt 87: the poker hand of a run (DA_PokerSettings, set as PokerSettings on BP_GSGameMode): the cards dealt across the
 * Strip (CardsPerQuarter in each suit quarter on event spots no other event uses, from one shuffled deck on the run stream),
 * the hand-in places (HandInCount in HandInQuarter), how near the player must be, the hand size and the prizes.
 */
UCLASS(BlueprintType, Const)
class BANDITBALLER_API UGSPokerSettings : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UGSPokerSettings();

	/** The card actor (BP_GSPokerCard). None = no cards. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cards")
	TSubclassOf<AGSPokerCard> CardClass;

	/** Cards dealt in each suit quarter (Diamonds, Hearts, Clubs, Spades): 2 x 4 = 8 a deal. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cards", meta = (ClampMin = "0"))
	int32 CardsPerQuarter = 2;

	/** A quarter's cards lie at least this far apart where the spots allow (cm). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cards", meta = (ClampMin = "0", Units = "cm"))
	float CardMinSpacing = 4000.f;

	/** The most cards the player holds. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cards", meta = (ClampMin = "1"))
	int32 HandSize = 5;

	/** The hand-in place actor (BP_GSPokerHandIn). None = none. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hand-in")
	TSubclassOf<AGSPokerHandIn> HandInClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hand-in", meta = (ClampMin = "0"))
	int32 HandInCount = 2;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hand-in")
	EGSQuarter HandInQuarter = EGSQuarter::Hearts;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hand-in", meta = (ClampMin = "0", Units = "cm"))
	float HandInMinSpacing = 4000.f;

	/** The player can pick up a card or hand in within this distance (cm, flat) ... */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Use", meta = (ClampMin = "0", Units = "cm"))
	float UseRadius = 250.f;

	/** ... and within this height (cm). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Use", meta = (ClampMin = "0", Units = "cm"))
	float UseHeight = 200.f;

	/** What each hand pays (a hand not listed pays nothing). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Prizes")
	TArray<FGSPokerPrize> Prizes;

	/** A prize item that can't be given (every item at its limit) pays this much run cash instead. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Prizes", meta = (ClampMin = "0"))
	int32 NoItemCash = 300;

	/** The prize for Hand (null if none). */
	const FGSPokerPrize* GetPrize(EGSPokerHand Hand) const;
};
