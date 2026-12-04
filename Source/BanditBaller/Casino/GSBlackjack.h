// BanditBaller

#pragma once

#include "CoreMinimal.h"
#include "GSUpgradeData.h"
#include "GSBlackjack.generated.h"

/** Prompt 85: what one blackjack hand came to. */
UENUM(BlueprintType)
enum class EGSBlackjackOutcome : uint8
{
	/** Still being played (or waiting for the dealer). */
	Pending,
	/** Beat the dealer: an item (two if doubled). */
	Win,
	/** An ace and a ten-value card as the first two cards (not after a split): an item and the stake back doubled. */
	Natural,
	/** The same total as the dealer (or both naturals): the hand's stake back. */
	Push,
	/** Below the dealer, or the dealer's natural: the stake is gone. */
	Lose,
	/** Over 21: the stake is gone. */
	Bust
};

/** Prompt 85: where a table's deal stands. */
UENUM(BlueprintType)
enum class EGSBlackjackPhase : uint8
{
	/** No deal yet at this table. */
	None,
	/** The player's hands are being played. The deal can't be left. */
	PlayerTurn,
	/** Played out and paid; a new deal or leaving is next. */
	Finished
};

/** Prompt 85: the player's moves on the hand being played. */
UENUM(BlueprintType)
enum class EGSBlackjackMove : uint8
{
	Hit,
	Stand,
	/** The stake again, exactly one more card, then the hand stands (first two cards only). */
	Double,
	/** The stake again: two cards of the same rank become two hands (once per deal). */
	Split
};

/** Prompt 85: an item a hand won. */
USTRUCT(BlueprintType)
struct FGSBlackjackPrize
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Blackjack")
	TObjectPtr<const UGSUpgradeData> Item;

	UPROPERTY(BlueprintReadOnly, Category = "Blackjack")
	EGSUpgradeRarity Rarity = EGSUpgradeRarity::Common;

	/** What the grant added. */
	UPROPERTY(BlueprintReadOnly, Category = "Blackjack")
	float Value = 0.f;

	/** The run's first item (Dash or Extra Jump). */
	UPROPERTY(BlueprintReadOnly, Category = "Blackjack")
	bool bFirstItem = false;
};

/** Prompt 85: one of the player's hands in a deal (two after a split). */
USTRUCT(BlueprintType)
struct FGSBlackjackHand
{
	GENERATED_BODY()

	/** Cards (GSBlackjack card numbers 0..51), in the order dealt. */
	UPROPERTY(BlueprintReadOnly, Category = "Blackjack")
	TArray<uint8> Cards;

	/** Run cash paid for this hand (the stake, twice it if doubled). */
	UPROPERTY(BlueprintReadOnly, Category = "Blackjack")
	int32 Stake = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Blackjack")
	bool bDoubled = false;

	/** One of the two hands of a split (a 21 on it is not a natural). */
	UPROPERTY(BlueprintReadOnly, Category = "Blackjack")
	bool bFromSplit = false;

	/** No more moves on it (stood, doubled, bust, 21, split aces). */
	UPROPERTY(BlueprintReadOnly, Category = "Blackjack")
	bool bDone = false;

	UPROPERTY(BlueprintReadOnly, Category = "Blackjack")
	EGSBlackjackOutcome Outcome = EGSBlackjackOutcome::Pending;

	/** Run cash paid back (a push: the stake; a natural: twice the stake; else 0). */
	UPROPERTY(BlueprintReadOnly, Category = "Blackjack")
	int32 CashBack = 0;

	/** The items it won (one for a win or a natural, two for a doubled win). */
	UPROPERTY(BlueprintReadOnly, Category = "Blackjack")
	TArray<FGSBlackjackPrize> Prizes;
};

/** Prompt 85: a table's current (or last) deal. */
USTRUCT(BlueprintType)
struct FGSBlackjackDeal
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Blackjack")
	EGSBlackjackPhase Phase = EGSBlackjackPhase::None;

	UPROPERTY(BlueprintReadOnly, Category = "Blackjack")
	int32 StakeIndex = INDEX_NONE;

	/** The stake's price for this deal (a double or a split costs it again). */
	UPROPERTY(BlueprintReadOnly, Category = "Blackjack")
	int32 Price = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Blackjack")
	TArray<FGSBlackjackHand> Hands;

	/** The hand being played (PlayerTurn). */
	UPROPERTY(BlueprintReadOnly, Category = "Blackjack")
	int32 ActiveHand = 0;

	/** The dealer's cards; the second is face down until bHoleRevealed. */
	UPROPERTY(BlueprintReadOnly, Category = "Blackjack")
	TArray<uint8> DealerCards;

	UPROPERTY(BlueprintReadOnly, Category = "Blackjack")
	bool bHoleRevealed = false;

	UPROPERTY(BlueprintReadOnly, Category = "Blackjack")
	bool bSplitUsed = false;

	/** The dealer had a natural (the deal ended at once). */
	UPROPERTY(BlueprintReadOnly, Category = "Blackjack")
	bool bDealerNatural = false;

	/** The deck, in dealing order, and the next card's index. */
	TArray<uint8> Deck;
	int32 NextCard = 0;

	bool IsInProgress() const { return Phase == EGSBlackjackPhase::PlayerTurn; }
	/** Run cash paid for every hand of the deal. */
	int32 GetTotalStaked() const;
	/** Run cash paid back for every hand. */
	int32 GetTotalCashBack() const;
	/** Items won by every hand. */
	int32 GetTotalItems() const;
};

/** Prompt 85: blackjack's cards and totals. A card is 0..51: suit * 13 + (rank - 1), rank 1 = ace .. 13 = king. */
namespace GSBlackjack
{
	/** 1 (ace) .. 13 (king). */
	BANDITBALLER_API int32 GetRank(uint8 Card);
	/** 0 spades, 1 hearts, 2 diamonds, 3 clubs. */
	BANDITBALLER_API int32 GetSuit(uint8 Card);
	/** The card for Rank (1..13) and Suit (0..3). */
	BANDITBALLER_API uint8 MakeCard(int32 Rank, int32 Suit = 0);
	/** Ace 1 (counted 11 by GetTotal where it fits), 2..10, face cards 10. */
	BANDITBALLER_API int32 GetCardValue(uint8 Card);
	/** The best total (an ace counts 11 if that doesn't pass 21); bOutSoft: an ace counted as 11. */
	BANDITBALLER_API int32 GetTotal(const TArray<uint8>& Cards, bool* bOutSoft = nullptr);
	/** Two cards: an ace and a ten-value card. */
	BANDITBALLER_API bool IsNaturalPair(const TArray<uint8>& Cards);
	/** "A♠", "10♥", "K♣". */
	BANDITBALLER_API FString GetCardName(uint8 Card);
	/** Hearts and diamonds. */
	BANDITBALLER_API bool IsRedCard(uint8 Card);
	/** A fresh 52-card deck in order. */
	BANDITBALLER_API TArray<uint8> MakeDeck();
	/** Shuffle Deck on Stream (Fisher-Yates). */
	BANDITBALLER_API void Shuffle(TArray<uint8>& Deck, FRandomStream& Stream);
	/**
	 * Cards from text, for tests and gs.Blackjack.Deck: "A K 8 8 10h Qd" (rank A, 2..10, J, Q, K; optional suit s / h / d / c,
	 * spades if none). False and nothing added on a word it can't read.
	 */
	BANDITBALLER_API bool ParseCards(const FString& Text, TArray<uint8>& OutCards);
	/** Rarity raised Steps steps, Legendary staying Legendary. */
	BANDITBALLER_API EGSUpgradeRarity RaiseRarity(EGSUpgradeRarity Rarity, int32 Steps);
	/** "Win", "Blackjack", "Push", "Lose", "Bust" or "". */
	BANDITBALLER_API FString GetOutcomeName(EGSBlackjackOutcome Outcome);
}
