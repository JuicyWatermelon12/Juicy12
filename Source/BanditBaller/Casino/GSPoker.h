// BanditBaller

#pragma once

#include "CoreMinimal.h"
#include "GSPoker.generated.h"

/** Prompt 87: what a poker hand makes, low to high (the order matters: a higher value is a better hand). */
UENUM(BlueprintType)
enum class EGSPokerHand : uint8
{
	/** No cards. */
	None,
	HighCard,
	OnePair,
	TwoPair,
	ThreeOfAKind,
	/** Five ranks in a row; an ace is high or low (A-2-3-4-5 and 10-J-Q-K-A). */
	Straight,
	Flush,
	FullHouse,
	FourOfAKind,
	StraightFlush
};

/**
 * Prompt 87: poker hands. Cards are GSBlackjack's numbers (0..51: suit * 13 + rank - 1, rank 1 = ace .. 13 = king; suits
 * 0 spades, 1 hearts, 2 diamonds, 3 clubs; GSBlackjack::GetRank / GetSuit / MakeCard / ParseCards / GetCardName).
 */
namespace GSPoker
{
	/**
	 * The best hand 0..5 cards make. Pairs, trips, two pair, a full house and quads count with any number of cards; a
	 * straight and a flush need five.
	 */
	BANDITBALLER_API EGSPokerHand EvaluateHand(const TArray<uint8>& Cards);

	/** "High card", "One pair", ..., "Straight flush"; "Nothing" for None. */
	BANDITBALLER_API FString GetHandName(EGSPokerHand Hand);

	/** "the 7 of spades", "the ace of hearts" (bWithArticle false: "7 of spades"). */
	BANDITBALLER_API FString GetCardLongName(uint8 Card, bool bWithArticle = true);
}
