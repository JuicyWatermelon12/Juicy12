// BanditBaller

#include "GSBookieSettings.h"
#include "GSBookie.h"

namespace
{
	FGSBookieTier MakeBookieTierDefaults(const TCHAR* Name, int32 Price, EGSUpgradeRarity Rarity)
	{
		FGSBookieTier Tier;
		Tier.Name = FText::FromString(Name);
		Tier.StartPrice = Price;
		Tier.Rarity = Rarity;
		return Tier;
	}

	FGSBookieChallengeNumbers MakeBookieNumbers(float Amount, int32 MinCount, float TimeLimit)
	{
		FGSBookieChallengeNumbers Numbers;
		Numbers.Amount = Amount;
		Numbers.MinCount = MinCount;
		Numbers.TimeLimit = TimeLimit;
		return Numbers;
	}

	FGSBookieChallengeDef MakeBookieChallengeDefaults(const TCHAR* Id, const TCHAR* Name, const TCHAR* Description, const TCHAR* Unit,
		TSubclassOf<UGSBookieChallenge> Class, int32 MinRound, float Param, TArray<FGSBookieChallengeNumbers> Numbers)
	{
		FGSBookieChallengeDef Def;
		Def.Id = Id;
		Def.DisplayName = FText::FromString(Name);
		Def.Description = FText::FromString(Description);
		Def.ProgressUnit = FText::FromString(Unit);
		Def.ChallengeClass = Class;
		Def.MinRound = MinRound;
		Def.Param = Param;
		Def.Numbers = MoveTemp(Numbers);
		return Def;
	}
}

UGSBookieSettings::UGSBookieSettings()
{
	BookieClass = AGSBookie::StaticClass();
	Tiers = {
		MakeBookieTierDefaults(TEXT("Easy"), 150, EGSUpgradeRarity::Rare),
		MakeBookieTierDefaults(TEXT("Medium"), 400, EGSUpgradeRarity::Epic),
		MakeBookieTierDefaults(TEXT("Hard"), 1000, EGSUpgradeRarity::Legendary),
	};
	Challenges = {
		MakeBookieChallengeDefaults(TEXT("BodyCount"), TEXT("Body count"), TEXT("Kill {Target} enemies in {Time} s"), TEXT("kills"),
			UGSBookieChallenge_BodyCount::StaticClass(), 1, 0.f,
			{ MakeBookieNumbers(0.05f, 10, 30.f), MakeBookieNumbers(0.10f, 20, 30.f), MakeBookieNumbers(0.15f, 30, 30.f) }),
		MakeBookieChallengeDefaults(TEXT("Untouchable"), TEXT("Untouchable"), TEXT("Take no damage for {Time} s"), TEXT("s"),
			UGSBookieChallenge_Untouchable::StaticClass(), 1, 0.f,
			{ MakeBookieNumbers(0.f, 0, 20.f), MakeBookieNumbers(0.f, 0, 30.f), MakeBookieNumbers(0.f, 0, 45.f) }),
		MakeBookieChallengeDefaults(TEXT("Headhunter"), TEXT("Headhunter"), TEXT("Kill {Target} special enemies in {Time} s"), TEXT("specials"),
			UGSBookieChallenge_Headhunter::StaticClass(), 5, 0.f,
			{ MakeBookieNumbers(1.f, 0, 30.f), MakeBookieNumbers(2.f, 0, 30.f), MakeBookieNumbers(3.f, 0, 30.f) }),
		MakeBookieChallengeDefaults(TEXT("Speed"), TEXT("Speed"), TEXT("Spend {Target} s above {Param}x running speed within {Time} s"), TEXT("s"),
			UGSBookieChallenge_Speed::StaticClass(), 1, 1.5f,
			{ MakeBookieNumbers(8.f, 0, 30.f), MakeBookieNumbers(12.f, 0, 30.f), MakeBookieNumbers(18.f, 0, 30.f) }),
		MakeBookieChallengeDefaults(TEXT("HandsOff"), TEXT("Hands off"), TEXT("Kill {Target} enemies in {Time} s without firing your gun"), TEXT("kills"),
			UGSBookieChallenge_HandsOff::StaticClass(), 1, 0.f,
			{ MakeBookieNumbers(0.04f, 8, 30.f), MakeBookieNumbers(0.08f, 16, 30.f), MakeBookieNumbers(0.12f, 24, 30.f) }),
	};
}

int32 UGSBookieSettings::FindChallenge(FName Id) const
{
	return Challenges.IndexOfByPredicate([Id](const FGSBookieChallengeDef& Def) { return Def.Id == Id; });
}

int32 UGSBookieSettings::FindTier(const FString& Name) const
{
	const FString Trimmed = Name.TrimStartAndEnd();
	if (Trimmed.IsNumeric())
	{
		const int32 Index = FCString::Atoi(*Trimmed) - 1;
		return Tiers.IsValidIndex(Index) ? Index : INDEX_NONE;
	}
	for (int32 i = 0; i < Tiers.Num(); ++i)
	{
		if (Tiers[i].Name.ToString().Equals(Trimmed, ESearchCase::IgnoreCase))
		{
			return i;
		}
	}
	if (Trimmed.Equals(TEXT("easy"), ESearchCase::IgnoreCase)) { return Tiers.Num() > 0 ? 0 : INDEX_NONE; }
	if (Trimmed.Equals(TEXT("medium"), ESearchCase::IgnoreCase) || Trimmed.Equals(TEXT("mid"), ESearchCase::IgnoreCase)) { return Tiers.Num() > 1 ? 1 : INDEX_NONE; }
	if (Trimmed.Equals(TEXT("hard"), ESearchCase::IgnoreCase)) { return Tiers.Num() > 2 ? 2 : INDEX_NONE; }
	return INDEX_NONE;
}

int32 UGSBookieSettings::GetRaisedPrice(int32 Price) const
{
	const double Raised = FMath::RoundToDouble(static_cast<double>(Price) * (1.0 + FMath::Max(PriceRaisePerBet, 0.f)));
	return static_cast<int32>(FMath::Clamp(Raised, static_cast<double>(Price), 1000000000.0));
}
