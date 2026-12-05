// BanditBaller

#include "GSPokerHandComponent.h"

EGSPokerHand UGSPokerHandComponent::GetHandAfterSwap(int32 DropIndex, uint8 NewCard) const
{
	TArray<uint8> After = Cards;
	if (After.IsValidIndex(DropIndex))
	{
		After[DropIndex] = NewCard;
	}
	return GSPoker::EvaluateHand(After);
}

uint8 UGSPokerHandComponent::ReplaceCard(int32 Index, uint8 NewCard)
{
	if (!Cards.IsValidIndex(Index))
	{
		return NewCard;
	}
	const uint8 Old = Cards[Index];
	Cards[Index] = NewCard;
	return Old;
}

void UGSPokerHandComponent::ResetForRun()
{
	Cards.Reset();
	OpenScreen = EGSPokerScreen::None;
	ScreenTarget.Reset();
	LastHandIn = FGSPokerHandInResult();
	HandIns = 0;
}
