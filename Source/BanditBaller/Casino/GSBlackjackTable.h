// BanditBaller

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GSBlackjack.h"
#include "GSBlackjackSettings.h"
#include "GSEventSpot.h"
#include "GSUsable.h"
#include "GSBlackjackTable.generated.h"

class AGSPlayerState;
class UBoxComponent;
class UGSSlotMachineSettings;
class UPointLightComponent;
class UStaticMeshComponent;

/**
 * Prompt 85: a blackjack table on the run map, the second gambling event after the slot machines. AGSGameMode::
 * PlaceBlackjackTables spawns UGSBlackjackSettings::TableCount of them on AGSEventSpot markers of the Diamonds quarter that
 * no slot machine uses (PickSpots, on the run stream, after the machines) and removes the last run's.
 *
 * A deal (StartDeal): the stake's price from run cash (that stake's price at this table then rises PriceRaisePerDeal); a
 * fresh 52-card deck shuffled on the run stream (or the test's deck, SetNextDeckForTest); two cards each, the dealer's second
 * face down. A dealer natural ends the deal at once; so does a player natural. Then the player's moves (MakeMove: Hit, Stand,
 * Double, Split; CanMove says which are allowed and paid for), hand by hand; the dealer draws to DealerStandsOn (17, soft 17
 * included) unless every hand is bust; each hand is paid on its own (Settle): a win one item (a doubled win two), its rarity a
 * slot spin's roll at the same stake raised RarityStepsUp; a natural the item and the stake back doubled; a push the stake
 * back. Items come from UGSItemPool::PickPrize. Luck only touches the items' rarity, never the cards.
 *
 * The look: SM_BlackjackTable and SM_BlackjackDealer (a box blocks pawns; the dealer can't be hurt), a tall ice-white neon
 * column (SM_SlotBeacon with MI_Blackjack_Neon) with a turning diamond (SM_BlackjackDiamond) on top and an ice-white light.
 * gs.Blackjack.Show marks the tables.
 *
 * Authority only (the GameMode spawns it). TODO(co-op): not replicated; the screen calls the table directly.
 */
UCLASS()
class BANDITBALLER_API AGSBlackjackTable : public AActor, public IGSUsable
{
	GENERATED_BODY()

public:
	AGSBlackjackTable();

	virtual void Tick(float DeltaSeconds) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Set up on a spot (prices from Settings, its number and quarter). */
	void InitTable(const UGSBlackjackSettings* InSettings, const AGSEventSpot* InSpot, int32 InIndex);

	const UGSBlackjackSettings* GetSettings() const { return Settings.Get(); }
	int32 GetTableIndex() const { return TableIndex; }
	EGSQuarter GetQuarter() const { return Quarter; }
	const AGSEventSpot* GetSpot() const { return Spot.Get(); }
	/** "Table 2 (Diamonds)". */
	FString Describe() const;

	int32 GetNumStakes() const { return StakePrices.Num(); }
	/** The stake's price now at this table (0 if no such stake). */
	int32 GetStakePrice(int32 StakeIndex) const { return StakePrices.IsValidIndex(StakeIndex) ? StakePrices[StakeIndex] : 0; }
	/** Deals of the stake at this table. */
	int32 GetStakeDeals(int32 StakeIndex) const { return StakeDeals.IsValidIndex(StakeIndex) ? StakeDeals[StakeIndex] : 0; }

	// --- IGSUsable ---
	virtual bool IsInUseRange(const APawn* Pawn) const override;
	/** Open this table's screen (AGSPlayerController::UseBlackjackTable). */
	virtual bool UseBy(AGSPlayerController* Controller) override;

	// --- The deal ---
	const FGSBlackjackDeal& GetDeal() const { return Deal; }
	bool IsDealInProgress() const { return Deal.IsInProgress(); }
	/** The dealer's total: every card once the hole card is shown, else the face-up card only. */
	int32 GetDealerShownTotal() const;

	/** True if Player can deal StakeIndex now (no deal in progress, the price in run cash). */
	bool CanStartDeal(const AGSPlayerState* Player, int32 StakeIndex) const;

	/** A new deal at StakeIndex for Player (see the class comment). False and nothing changes if CanStartDeal says no. */
	bool StartDeal(AGSPlayerState* Player, int32 StakeIndex);

	/** True if Move is allowed on the hand being played and, for Double and Split, the price is in Player's run cash. */
	bool CanMove(const AGSPlayerState* Player, EGSBlackjackMove Move) const;

	/** Make Move on the hand being played. False and nothing changes if CanMove says no. */
	bool MakeMove(AGSPlayerState* Player, EGSBlackjackMove Move);

	/** Drop an unfinished deal without paying anything back (only when the run ends under it: a new run, GameOver). */
	void AbandonDeal();

	// --- Static helpers ---

	/**
	 * Tests and gs.Blackjack.Deck: the next deal at any table deals Cards first, in order (player, dealer face up, player,
	 * dealer face down, then every card drawn), then the rest of a shuffled deck. Used once. Empty clears it.
	 */
	static void SetNextDeckForTest(const TArray<uint8>& Cards);
	static bool HasNextDeckForTest();

	/**
	 * A won item's rarity: SlotSettings' roll for bet SlotBet with Luck (as a slot spin's item at that bet), raised StepsUp
	 * steps. Common raised if there are no slot settings.
	 */
	static EGSUpgradeRarity RollPrizeRarity(FRandomStream& Stream, const UGSSlotMachineSettings* SlotSettings, int32 SlotBet, float Luck, int32 StepsUp);

	/**
	 * Count spots of Quarter from Spots that aren't in Used (the slot machines' spots), from Stream: random, each at least
	 * MinSpacing from those already picked where the spots allow, else the farthest. The same spots and stream give the same picks.
	 */
	static TArray<AGSEventSpot*> PickSpots(TArray<AGSEventSpot*> Spots, const TArray<const AGSEventSpot*>& Used, FRandomStream& Stream, int32 Count,
		float MinSpacing, EGSQuarter InQuarter);

	/** Every table in World, by number. */
	static TArray<AGSBlackjackTable*> GetAll(const UWorld* World);
	/** The table nearest Location (null if none). */
	static AGSBlackjackTable* FindNearest(const UWorld* World, const FVector& Location);

	/** gs.Blackjack.Show: draw a marker over every table. */
	static void SetShowMarkers(bool bShow);
	static bool AreMarkersShown();

	/** "Low $150: [8♠ 8♥] / [3♣ 10♦ = 21] vs dealer [10♠ 6♥ 10♣ = 26]" (logs). */
	FString DescribeDeal() const;

protected:
	UPROPERTY(VisibleAnywhere, Category = "Blackjack")
	TObjectPtr<USceneComponent> Root;

	/** SM_BlackjackTable (no collision: Blocker blocks). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Blackjack")
	TObjectPtr<UStaticMeshComponent> TableMesh;

	/** SM_BlackjackDealer behind the table (no collision; can't be hurt). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Blackjack")
	TObjectPtr<UStaticMeshComponent> DealerMesh;

	/** Blocks pawns round the table and the dealer. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Blackjack")
	TObjectPtr<UBoxComponent> Blocker;

	/** The neon column behind the dealer (SM_SlotBeacon with MI_Blackjack_Neon; no collision). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Blackjack")
	TObjectPtr<UStaticMeshComponent> BeaconMesh;

	/** SM_BlackjackDiamond on top of the column; turns at DiamondTurnSpeed (cosmetic). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Blackjack")
	TObjectPtr<UStaticMeshComponent> DiamondMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Blackjack")
	TObjectPtr<UPointLightComponent> Glow;

	/** Degrees a second the diamond turns. */
	UPROPERTY(EditDefaultsOnly, Category = "Blackjack")
	float DiamondTurnSpeed = 60.f;

private:
	uint8 DrawCard();
	/** The hand being played is done: the next one, or the dealer and the payout. */
	void AdvanceHand(AGSPlayerState* Player);
	/** Show the hole card, draw to DealerStandsOn (unless every hand is bust or bDrawCards is false), pay every hand. */
	void FinishDeal(AGSPlayerState* Player, bool bDrawCards);
	/** Pay a double or a split's stake (the deal's price) from Player's run cash. */
	bool PayExtraStake(AGSPlayerState* Player, const TCHAR* What);
	/** After a card to Hand: bust or 21 ends it. */
	static void CheckHandAfterCard(FGSBlackjackHand& Hand);

	UPROPERTY(Transient)
	TObjectPtr<const UGSBlackjackSettings> Settings;

	TWeakObjectPtr<const AGSEventSpot> Spot;
	TArray<int32> StakePrices;
	TArray<int32> StakeDeals;
	int32 TableIndex = 0;
	EGSQuarter Quarter = EGSQuarter::Diamonds;

	UPROPERTY(Transient)
	FGSBlackjackDeal Deal;
};
