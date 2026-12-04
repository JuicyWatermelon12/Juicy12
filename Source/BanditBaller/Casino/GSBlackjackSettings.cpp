// BanditBaller

#include "GSBlackjackSettings.h"
#include "GSBlackjackTable.h"

namespace
{
	FGSBlackjackStake MakeBlackjackStakeDefaults(const TCHAR* Name, int32 Price, int32 SlotBet)
	{
		FGSBlackjackStake Stake;
		Stake.Name = FText::FromString(Name);
		Stake.StartPrice = Price;
		Stake.SlotBetForRarity = SlotBet;
		return Stake;
	}
}

UGSBlackjackSettings::UGSBlackjackSettings()
{
	TableClass = AGSBlackjackTable::StaticClass();
	Stakes = {
		MakeBlackjackStakeDefaults(TEXT("Low"), 150, 0),
		MakeBlackjackStakeDefaults(TEXT("Mid"), 400, 1),
		MakeBlackjackStakeDefaults(TEXT("High"), 1000, 2),
	};
}

int32 UGSBlackjackSettings::GetRaisedPrice(int32 Price) const
{
	const double Raised = FMath::RoundToDouble(static_cast<double>(Price) * (1.0 + FMath::Max(PriceRaisePerDeal, 0.f)));
	return static_cast<int32>(FMath::Clamp(Raised, static_cast<double>(Price), 1000000000.0)); // no overflow after many deals
}

int32 UGSBlackjackSettings::FindStake(const FString& Name) const
{
	const FString Trimmed = Name.TrimStartAndEnd();
	if (Trimmed.IsNumeric())
	{
		const int32 Index = FCString::Atoi(*Trimmed) - 1;
		return Stakes.IsValidIndex(Index) ? Index : INDEX_NONE;
	}
	for (int32 i = 0; i < Stakes.Num(); ++i)
	{
		if (Stakes[i].Name.ToString().Equals(Trimmed, ESearchCase::IgnoreCase))
		{
			return i;
		}
	}
	if (Trimmed.Equals(TEXT("low"), ESearchCase::IgnoreCase)) { return Stakes.Num() > 0 ? 0 : INDEX_NONE; }
	if (Trimmed.Equals(TEXT("mid"), ESearchCase::IgnoreCase) || Trimmed.Equals(TEXT("middle"), ESearchCase::IgnoreCase)) { return Stakes.Num() > 1 ? 1 : INDEX_NONE; }
	if (Trimmed.Equals(TEXT("high"), ESearchCase::IgnoreCase)) { return Stakes.Num() > 2 ? 2 : INDEX_NONE; }
	return INDEX_NONE;
}
