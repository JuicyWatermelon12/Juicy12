// BanditBaller

#include "GSPokerSettings.h"
#include "GSPokerCard.h"
#include "GSPokerHandIn.h"

namespace
{
	FGSPokerPrize MakePokerPrizeDefaults(EGSPokerHand Hand, EGSUpgradeRarity Rarity, int32 Count)
	{
		FGSPokerPrize Prize;
		Prize.Hand = Hand;
		Prize.Rarity = Rarity;
		Prize.Count = Count;
		return Prize;
	}
}

UGSPokerSettings::UGSPokerSettings()
{
	CardClass = AGSPokerCard::StaticClass();
	HandInClass = AGSPokerHandIn::StaticClass();
	Prizes = {
		MakePokerPrizeDefaults(EGSPokerHand::HighCard, EGSUpgradeRarity::Common, 1),
		MakePokerPrizeDefaults(EGSPokerHand::OnePair, EGSUpgradeRarity::Rare, 1),
		MakePokerPrizeDefaults(EGSPokerHand::TwoPair, EGSUpgradeRarity::Epic, 1),
		MakePokerPrizeDefaults(EGSPokerHand::ThreeOfAKind, EGSUpgradeRarity::Epic, 1),
		MakePokerPrizeDefaults(EGSPokerHand::Straight, EGSUpgradeRarity::Legendary, 1),
		MakePokerPrizeDefaults(EGSPokerHand::Flush, EGSUpgradeRarity::Legendary, 1),
		MakePokerPrizeDefaults(EGSPokerHand::FullHouse, EGSUpgradeRarity::Legendary, 2),
		MakePokerPrizeDefaults(EGSPokerHand::FourOfAKind, EGSUpgradeRarity::Legendary, 2),
		MakePokerPrizeDefaults(EGSPokerHand::StraightFlush, EGSUpgradeRarity::Legendary, 2),
	};
}

const FGSPokerPrize* UGSPokerSettings::GetPrize(EGSPokerHand Hand) const
{
	return Prizes.FindByPredicate([Hand](const FGSPokerPrize& Prize) { return Prize.Hand == Hand; });
}
