// BanditBaller

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GSBookieChallenge.h"
#include "GSEventSpot.h"
#include "GSUpgradeData.h"
#include "GSBookieSettings.generated.h"

class AGSBookie;

/** Prompt 86: one of a bookie's three bets (easy, medium, hard). */
USTRUCT(BlueprintType)
struct FGSBookieTier
{
	GENERATED_BODY()

	/** "Easy", "Medium", "Hard". */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tier")
	FText Name;

	/** The stake at a fresh bookie (run cash). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tier", meta = (ClampMin = "1"))
	int32 StartPrice = 150;

	/** The rarity of the item the bet wins. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tier")
	EGSUpgradeRarity Rarity = EGSUpgradeRarity::Rare;
};

/**
 * Prompt 86: the bookies of a run (DA_BookieSettings, set as BookieSettings on BP_GSGameMode). Where they stand
 * (BookieCount on the run map's AGSEventSpot markers in Quarter that no other event uses), how near the player must be to
 * talk to one, the three bets (stake, item rarity), the price raise per bet, and the challenges.
 */
UCLASS(BlueprintType, Const)
class BANDITBALLER_API UGSBookieSettings : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UGSBookieSettings();

	/** The bookie actor (BP_GSBookie). None = no bookies. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Placement")
	TSubclassOf<AGSBookie> BookieClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Placement", meta = (ClampMin = "0"))
	int32 BookieCount = 2;

	/** The quarter the bookies stand in (Clubs). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Placement")
	EGSQuarter Quarter = EGSQuarter::Clubs;

	/** Bookies stand at least this far apart where the spots allow (cm). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Placement", meta = (ClampMin = "0", Units = "cm"))
	float MinSpacing = 4000.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Use", meta = (ClampMin = "0", Units = "cm"))
	float UseRadius = 250.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Use", meta = (ClampMin = "0", Units = "cm"))
	float UseHeight = 200.f;

	/** Easy, medium, hard. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bets")
	TArray<FGSBookieTier> Tiers;

	/** Taking a bet raises that bet's price at that bookie by this share (0.2 = 20%), rounded to whole dollars. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bets", meta = (ClampMin = "0"))
	float PriceRaisePerBet = 0.2f;

	/** A won bet whose item can't be given any more (at its limit since the offer) pays the stake times this instead. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bets", meta = (ClampMin = "0"))
	float NoItemCashMultiplier = 2.f;

	/** The challenges an offer is drawn from (three different ones per bookie). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Challenges")
	TArray<FGSBookieChallengeDef> Challenges;

	/** Real seconds the won / lost pop-up stays. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Screen", meta = (ClampMin = "0", Units = "s"))
	float ResultPopupTime = 3.f;

	const FGSBookieTier* GetTier(int32 Tier) const { return Tiers.IsValidIndex(Tier) ? &Tiers[Tier] : nullptr; }
	const FGSBookieChallengeDef* GetChallenge(int32 Index) const { return Challenges.IsValidIndex(Index) ? &Challenges[Index] : nullptr; }
	/** The challenge with Id (INDEX_NONE if none). */
	int32 FindChallenge(FName Id) const;
	/** "easy" / "medium" / "hard" (or a tier's name, or its number from 1) -> its index; INDEX_NONE if none. */
	int32 FindTier(const FString& Name) const;
	int32 GetRaisedPrice(int32 Price) const;
};
