// BanditBaller

#include "GSBlackjack.h"

int32 FGSBlackjackDeal::GetTotalStaked() const
{
	int32 Total = 0;
	for (const FGSBlackjackHand& Hand : Hands)
	{
		Total += Hand.Stake;
	}
	return Total;
}

int32 FGSBlackjackDeal::GetTotalCashBack() const
{
	int32 Total = 0;
	for (const FGSBlackjackHand& Hand : Hands)
	{
		Total += Hand.CashBack;
	}
	return Total;
}

int32 FGSBlackjackDeal::GetTotalItems() const
{
	int32 Total = 0;
	for (const FGSBlackjackHand& Hand : Hands)
	{
		Total += Hand.Prizes.Num();
	}
	return Total;
}

namespace GSBlackjack
{
	int32 GetRank(uint8 Card)
	{
		return (Card % 13) + 1;
	}

	int32 GetSuit(uint8 Card)
	{
		return (Card / 13) % 4;
	}

	uint8 MakeCard(int32 Rank, int32 Suit)
	{
		return static_cast<uint8>(FMath::Clamp(Suit, 0, 3) * 13 + FMath::Clamp(Rank, 1, 13) - 1);
	}

	int32 GetCardValue(uint8 Card)
	{
		return FMath::Min(GetRank(Card), 10);
	}

	int32 GetTotal(const TArray<uint8>& Cards, bool* bOutSoft)
	{
		int32 Total = 0;
		bool bAce = false;
		for (const uint8 Card : Cards)
		{
			Total += GetCardValue(Card);
			bAce |= GetRank(Card) == 1;
		}
		const bool bSoft = bAce && Total + 10 <= 21;
		if (bOutSoft)
		{
			*bOutSoft = bSoft;
		}
		return bSoft ? Total + 10 : Total;
	}

	bool IsNaturalPair(const TArray<uint8>& Cards)
	{
		return Cards.Num() == 2 && GetTotal(Cards) == 21;
	}

	FString GetCardName(uint8 Card)
	{
		static const TCHAR* const Ranks[] = { TEXT("A"), TEXT("2"), TEXT("3"), TEXT("4"), TEXT("5"), TEXT("6"), TEXT("7"), TEXT("8"), TEXT("9"), TEXT("10"), TEXT("J"), TEXT("Q"), TEXT("K") };
		static const TCHAR* const Suits[] = { TEXT("♠"), TEXT("♥"), TEXT("♦"), TEXT("♣") };
		return FString(Ranks[GetRank(Card) - 1]) + Suits[GetSuit(Card)];
	}

	bool IsRedCard(uint8 Card)
	{
		const int32 Suit = GetSuit(Card);
		return Suit == 1 || Suit == 2;
	}

	TArray<uint8> MakeDeck()
	{
		TArray<uint8> Deck;
		Deck.Reserve(52);
		for (int32 Card = 0; Card < 52; ++Card)
		{
			Deck.Add(static_cast<uint8>(Card));
		}
		return Deck;
	}

	void Shuffle(TArray<uint8>& Deck, FRandomStream& Stream)
	{
		for (int32 i = Deck.Num() - 1; i > 0; --i)
		{
			Deck.Swap(i, Stream.RandRange(0, i));
		}
	}

	bool ParseCards(const FString& Text, TArray<uint8>& OutCards)
	{
		TArray<FString> Words;
		Text.Replace(TEXT(","), TEXT(" ")).ParseIntoArrayWS(Words);
		TArray<uint8> Parsed;
		for (FString Word : Words)
		{
			Word = Word.ToUpper();
			int32 Suit = 0;
			const TCHAR Last = Word.Len() > 1 ? Word[Word.Len() - 1] : TEXT('\0');
			if (Last == TEXT('S') || Last == TEXT('H') || Last == TEXT('D') || Last == TEXT('C'))
			{
				Suit = Last == TEXT('S') ? 0 : Last == TEXT('H') ? 1 : Last == TEXT('D') ? 2 : 3;
				Word.LeftChopInline(1);
			}
			int32 Rank = 0;
			if (Word == TEXT("A")) { Rank = 1; }
			else if (Word == TEXT("J")) { Rank = 11; }
			else if (Word == TEXT("Q")) { Rank = 12; }
			else if (Word == TEXT("K")) { Rank = 13; }
			else if (Word.IsNumeric()) { Rank = FCString::Atoi(*Word); }
			if (Rank < 1 || Rank > 13 || (Word.IsNumeric() && Rank == 1))
			{
				return false;
			}
			Parsed.Add(MakeCard(Rank, Suit));
		}
		OutCards.Append(Parsed);
		return true;
	}

	EGSUpgradeRarity RaiseRarity(EGSUpgradeRarity Rarity, int32 Steps)
	{
		const int32 Raised = FMath::Clamp(static_cast<int32>(Rarity) + FMath::Max(Steps, 0), 0, static_cast<int32>(EGSUpgradeRarity::Legendary));
		return static_cast<EGSUpgradeRarity>(Raised);
	}

	FString GetOutcomeName(EGSBlackjackOutcome Outcome)
	{
		switch (Outcome)
		{
		case EGSBlackjackOutcome::Win: return TEXT("Win");
		case EGSBlackjackOutcome::Natural: return TEXT("Blackjack");
		case EGSBlackjackOutcome::Push: return TEXT("Push");
		case EGSBlackjackOutcome::Lose: return TEXT("Lose");
		case EGSBlackjackOutcome::Bust: return TEXT("Bust");
		default: return FString();
		}
	}
}
