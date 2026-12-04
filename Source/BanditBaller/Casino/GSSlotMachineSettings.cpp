// BanditBaller

#include "GSSlotMachineSettings.h"
#include "GSSlotMachine.h"
#include "GSUpgradePool.h"

namespace
{
	FGSSlotBet MakeSlotBetDefaults(const TCHAR* Name, int32 Price, float Nothing, float Common, float Rare, float Epic, float Legendary)
	{
		FGSSlotBet Bet;
		Bet.Name = FText::FromString(Name);
		Bet.StartPrice = Price;
		Bet.CashChance = 0.18f;
		Bet.NothingChance = Nothing;
		Bet.CommonWeight = Common;
		Bet.RareWeight = Rare;
		Bet.EpicWeight = Epic;
		Bet.LegendaryWeight = Legendary;
		return Bet;
	}
}

float FGSSlotBet::GetRarityWeight(EGSUpgradeRarity Rarity, float Luck) const
{
	const float LuckScale = 1.f + FMath::Max(Luck, 0.f);
	switch (Rarity)
	{
	case EGSUpgradeRarity::Common: return FMath::Max(CommonWeight, 0.f);
	case EGSUpgradeRarity::Rare: return FMath::Max(RareWeight, 0.f) * LuckScale;
	case EGSUpgradeRarity::Epic: return FMath::Max(EpicWeight, 0.f) * LuckScale;
	case EGSUpgradeRarity::Legendary: return FMath::Max(LegendaryWeight, 0.f) * LuckScale;
	default: return 0.f;
	}
}

float FGSSlotBet::GetRarityShare(EGSUpgradeRarity Rarity, float Luck) const
{
	float Total = 0.f;
	for (const EGSUpgradeRarity R : UGSUpgradePool::GetAllRarities())
	{
		Total += GetRarityWeight(R, Luck);
	}
	return Total > 0.f ? GetRarityWeight(Rarity, Luck) / Total : 0.f;
}

UGSSlotMachineSettings::UGSSlotMachineSettings()
{
	MachineClass = AGSSlotMachine::StaticClass();
	Bets = {
		MakeSlotBetDefaults(TEXT("Low"), 150, 0.02f, 70.f, 22.f, 7.f, 1.f),
		MakeSlotBetDefaults(TEXT("Mid"), 400, 0.01f, 35.f, 40.f, 20.f, 5.f),
		MakeSlotBetDefaults(TEXT("High"), 1000, 0.0025f, 0.f, 0.f, 80.f, 20.f),
	};
}

int32 UGSSlotMachineSettings::GetRaisedPrice(int32 Price) const
{
	const double Raised = FMath::RoundToDouble(static_cast<double>(Price) * (1.0 + FMath::Max(PriceRaisePerSpin, 0.f)));
	return static_cast<int32>(FMath::Clamp(Raised, static_cast<double>(Price), 1000000000.0)); // no overflow after many spins
}

EGSUpgradeRarity UGSSlotMachineSettings::RollRarity(FRandomStream& Stream, int32 BetIndex, float Luck) const
{
	const FGSSlotBet* Bet = GetBet(BetIndex);
	if (!Bet)
	{
		return EGSUpgradeRarity::Common;
	}
	const TArray<EGSUpgradeRarity> Rarities = UGSUpgradePool::GetAllRarities();
	float Total = 0.f;
	for (const EGSUpgradeRarity Rarity : Rarities)
	{
		Total += Bet->GetRarityWeight(Rarity, Luck);
	}
	if (Total <= 0.f)
	{
		return EGSUpgradeRarity::Common;
	}
	const float Roll = Stream.FRandRange(0.f, Total);
	float Cumulative = 0.f;
	EGSUpgradeRarity Last = EGSUpgradeRarity::Common;
	for (const EGSUpgradeRarity Rarity : Rarities)
	{
		const float Weight = Bet->GetRarityWeight(Rarity, Luck);
		if (Weight <= 0.f)
		{
			continue;
		}
		Last = Rarity;
		Cumulative += Weight;
		if (Roll < Cumulative)
		{
			return Rarity;
		}
	}
	return Last;
}

FGSSlotRoll UGSSlotMachineSettings::RollSpin(FRandomStream& Stream, int32 BetIndex, int32 Price, float Luck) const
{
	FGSSlotRoll Result;
	const FGSSlotBet* Bet = GetBet(BetIndex);
	if (!Bet)
	{
		return Result;
	}
	// One roll for the outcome: cash, then nothing, then an item (the rest). Luck plays no part here.
	const float Roll = Stream.FRand();
	if (Roll < Bet->CashChance)
	{
		Result.Outcome = EGSSlotOutcome::Cash;
		Result.bJackpot = Stream.FRand() < JackpotChance;
		const float Multiplier = Result.bJackpot ? JackpotMultiplier : Stream.FRandRange(CashWinMin, FMath::Max(CashWinMin, CashWinMax));
		Result.CashWon = FMath::Max(FMath::RoundToInt(static_cast<float>(Price) * Multiplier), 0);
	}
	else if (Roll < Bet->CashChance + Bet->NothingChance)
	{
		Result.Outcome = EGSSlotOutcome::Nothing;
	}
	else
	{
		Result.Outcome = EGSSlotOutcome::Item;
		Result.Rarity = RollRarity(Stream, BetIndex, Luck);
	}
	return Result;
}

int32 UGSSlotMachineSettings::FindBet(const FString& Name) const
{
	const FString Trimmed = Name.TrimStartAndEnd();
	if (Trimmed.IsNumeric())
	{
		const int32 Index = FCString::Atoi(*Trimmed) - 1;
		return Bets.IsValidIndex(Index) ? Index : INDEX_NONE;
	}
	for (int32 i = 0; i < Bets.Num(); ++i)
	{
		if (Bets[i].Name.ToString().Equals(Trimmed, ESearchCase::IgnoreCase))
		{
			return i;
		}
	}
	// Aliases for the three bets.
	if (Trimmed.Equals(TEXT("low"), ESearchCase::IgnoreCase)) { return Bets.Num() > 0 ? 0 : INDEX_NONE; }
	if (Trimmed.Equals(TEXT("mid"), ESearchCase::IgnoreCase) || Trimmed.Equals(TEXT("middle"), ESearchCase::IgnoreCase)) { return Bets.Num() > 1 ? 1 : INDEX_NONE; }
	if (Trimmed.Equals(TEXT("high"), ESearchCase::IgnoreCase)) { return Bets.Num() > 2 ? 2 : INDEX_NONE; }
	return INDEX_NONE;
}
