// BanditBaller

#include "GSPoker.h"
#include "GSBlackjack.h"

namespace GSPoker
{
	EGSPokerHand EvaluateHand(const TArray<uint8>& Cards)
	{
		if (Cards.IsEmpty())
		{
			return EGSPokerHand::None;
		}
		int32 RankCounts[15] = {}; // by value 2..14 (an ace is 14)
		TSet<int32> Suits;
		for (const uint8 Card : Cards)
		{
			const int32 Rank = GSBlackjack::GetRank(Card);
			++RankCounts[Rank == 1 ? 14 : Rank];
			Suits.Add(GSBlackjack::GetSuit(Card));
		}
		int32 Pairs = 0, Trips = 0, Quads = 0, Distinct = 0, Low = 15, High = 0;
		for (int32 Value = 2; Value <= 14; ++Value)
		{
			const int32 Count = RankCounts[Value];
			if (Count == 0)
			{
				continue;
			}
			++Distinct;
			Low = FMath::Min(Low, Value);
			High = FMath::Max(High, Value);
			Pairs += Count == 2 ? 1 : 0;
			Trips += Count == 3 ? 1 : 0;
			Quads += Count >= 4 ? 1 : 0;
		}
		const bool bFive = Cards.Num() == 5;
		const bool bFlush = bFive && Suits.Num() == 1;
		// Five different ranks in a row, the ace high (10-J-Q-K-A) or low (A-2-3-4-5).
		const bool bWheel = Distinct == 5 && RankCounts[14] == 1 && RankCounts[2] == 1 && RankCounts[3] == 1 && RankCounts[4] == 1 && RankCounts[5] == 1;
		const bool bStraight = bFive && Distinct == 5 && (High - Low == 4 || bWheel);
		if (bStraight && bFlush) { return EGSPokerHand::StraightFlush; }
		if (Quads > 0) { return EGSPokerHand::FourOfAKind; }
		if (Trips > 0 && Pairs > 0) { return EGSPokerHand::FullHouse; }
		if (bFlush) { return EGSPokerHand::Flush; }
		if (bStraight) { return EGSPokerHand::Straight; }
		if (Trips > 0) { return EGSPokerHand::ThreeOfAKind; }
		if (Pairs >= 2) { return EGSPokerHand::TwoPair; }
		if (Pairs == 1) { return EGSPokerHand::OnePair; }
		return EGSPokerHand::HighCard;
	}

	FString GetHandName(EGSPokerHand Hand)
	{
		switch (Hand)
		{
		case EGSPokerHand::HighCard: return TEXT("High card");
		case EGSPokerHand::OnePair: return TEXT("One pair");
		case EGSPokerHand::TwoPair: return TEXT("Two pair");
		case EGSPokerHand::ThreeOfAKind: return TEXT("Three of a kind");
		case EGSPokerHand::Straight: return TEXT("Straight");
		case EGSPokerHand::Flush: return TEXT("Flush");
		case EGSPokerHand::FullHouse: return TEXT("Full house");
		case EGSPokerHand::FourOfAKind: return TEXT("Four of a kind");
		case EGSPokerHand::StraightFlush: return TEXT("Straight flush");
		default: return TEXT("Nothing");
		}
	}

	FString GetCardLongName(uint8 Card, bool bWithArticle)
	{
		static const TCHAR* const Ranks[] = { TEXT("ace"), TEXT("2"), TEXT("3"), TEXT("4"), TEXT("5"), TEXT("6"), TEXT("7"), TEXT("8"), TEXT("9"), TEXT("10"),
			TEXT("jack"), TEXT("queen"), TEXT("king") };
		static const TCHAR* const Suits[] = { TEXT("spades"), TEXT("hearts"), TEXT("diamonds"), TEXT("clubs") };
		const FString Name = FString::Printf(TEXT("%s of %s"), Ranks[GSBlackjack::GetRank(Card) - 1], Suits[GSBlackjack::GetSuit(Card)]);
		return bWithArticle ? TEXT("the ") + Name : Name;
	}
}
