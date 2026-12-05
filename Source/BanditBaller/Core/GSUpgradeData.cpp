// BanditBaller

#include "GSUpgradeData.h"
#include "GameplayEffect.h"
#include "GSGameplayEffects.h"

const FPrimaryAssetType UGSUpgradeData::PrimaryAssetType(TEXT("Upgrade"));

FPrimaryAssetId UGSUpgradeData::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(PrimaryAssetType, GetFName());
}

bool UGSUpgradeData::IsPercentUpgrade() const
{
	const UGSUpgradeEffect* GE = Effect ? Cast<UGSUpgradeEffect>(Effect->GetDefaultObject()) : nullptr;
	return GE && GE->IsPercentUpgrade();
}

FString UGSUpgradeData::FormatValue(float Value) const
{
	if (!ValueText.IsEmpty())
	{
		return FormatValueText(Value).ToString();
	}
	const float Shown = ToDisplayValue(Value);
	FString Number = FString::SanitizeFloat(Shown, 0);
	return FString::Printf(TEXT("%s%s%s"), Shown >= 0.f ? TEXT("+") : TEXT(""), *Number, IsPercentUpgrade() ? TEXT("%") : TEXT(""));
}

FText UGSUpgradeData::FormatValueText(float Value) const
{
	const float Shown = ToDisplayValue(Value);
	const bool bWhole = FMath::IsNearlyEqual(Shown, FMath::RoundToFloat(Shown), 0.001f);
	// A whole number as an integer, so "1 dash charge" picks the singular; otherwise one decimal ("4.5").
	const FFormatArgumentValue Number = bWhole ? FFormatArgumentValue(FMath::RoundToInt(Shown)) : FFormatArgumentValue(Shown);
	if (ValueText.IsEmpty())
	{
		FNumberFormattingOptions Options;
		Options.MaximumFractionalDigits = 2;
		return FText::AsNumber(Shown, &Options);
	}
	FFormatNamedArguments Args;
	Args.Add(TEXT("Value"), Number);
	if (SecondaryDisplayScale > 0.f)
	{
		const float Second = FMath::RoundToFloat(Value * SecondaryDisplayScale * 10.f) / 10.f;
		const bool bSecondWhole = FMath::IsNearlyEqual(Second, FMath::RoundToFloat(Second), 0.001f);
		Args.Add(TEXT("Value2"), bSecondWhole ? FFormatArgumentValue(FMath::RoundToInt(Second)) : FFormatArgumentValue(Second));
	}
	return FText::Format(ValueText, Args);
}

float UGSUpgradeData::GetOverflow(float Total) const
{
	return OverflowText.IsEmpty() ? 0.f : FMath::Clamp(ToDisplayValue(Total) - 100.f, 0.f, 100.f);
}

FText UGSUpgradeData::FormatNowText(float Total) const
{
	const FText Value = FormatValueText(Total);
	const float Overflow = GetOverflow(Total);
	if (Overflow <= 0.f)
	{
		return Value;
	}
	const float Rounded = FMath::RoundToFloat(Overflow * 10.f) / 10.f;
	const bool bWhole = FMath::IsNearlyEqual(Rounded, FMath::RoundToFloat(Rounded), 0.001f);
	FFormatNamedArguments Args;
	Args.Add(TEXT("Overflow"), bWhole ? FFormatArgumentValue(FMath::RoundToInt(Rounded)) : FFormatArgumentValue(Rounded));
	return FText::Format(NSLOCTEXT("GSUpgradeData", "NowWithOverflow", "{0} ({1})"), Value, FText::Format(OverflowText, Args));
}

FText UGSUpgradeData::GetFormattedDescription(int32 OwnedStacks) const
{
	const FText& Text = DescriptionsByOwnedStacks.IsEmpty() ? Description
		: DescriptionsByOwnedStacks[FMath::Clamp(OwnedStacks, 0, DescriptionsByOwnedStacks.Num() - 1)];
	FNumberFormattingOptions Options;
	Options.MaximumFractionalDigits = 1;
	FFormatNamedArguments Args;
	Args.Add(TEXT("PerStack"), FText::AsNumber(GetPerStackValue(), &Options));
	// For additive fractions such as a chance: 0.05 -> "5".
	Args.Add(TEXT("PerStackPercent"), FText::AsNumber(GetPerStackValue() * 100.f, &Options));
	return FText::Format(Text, Args);
}

FString UGSUpgradeData::GetRarityName(EGSUpgradeRarity InRarity)
{
	return StaticEnum<EGSUpgradeRarity>()->GetNameStringByValue(static_cast<int64>(InRarity));
}

FString UGSUpgradeData::GetCategoryName() const
{
	switch (Category)
	{
	case EGSUpgradeCategory::StatBoost: return TEXT("Stat Boost");
	case EGSUpgradeCategory::Ability: return TEXT("Ability");
	case EGSUpgradeCategory::Weapon: return TEXT("Weapon");
	case EGSUpgradeCategory::Item: return bLegendaryOnly ? TEXT("Legendary item") : (bMovementItem ? TEXT("Movement item") : TEXT("Item"));
	}
	return TEXT("?");
}

bool UGSUpgradeData::ParseRarity(const FString& Text, EGSUpgradeRarity& OutRarity)
{
	const UEnum* Enum = StaticEnum<EGSUpgradeRarity>();
	for (int32 Index = 0; Index < Enum->NumEnums() - 1; ++Index) // last entry is the generated _MAX
	{
		const FString Name = Enum->GetNameStringByIndex(Index);
		if (Name.Equals(Text, ESearchCase::IgnoreCase) || (Text.Len() == 1 && Name.StartsWith(Text, ESearchCase::IgnoreCase)))
		{
			OutRarity = static_cast<EGSUpgradeRarity>(Enum->GetValueByIndex(Index));
			return true;
		}
	}
	return false;
}

float UGSUpgradeData::GetAppearanceWeight(int32 Picks) const
{
	const float Base = FMath::Max(AppearanceWeight, 0.f);
	if (ChanceFalloffPerPick <= 0.f || Picks <= 0)
	{
		return Base;
	}
	const float Share = FMath::Pow(1.f - FMath::Clamp(ChanceFalloffPerPick, 0.f, 1.f), static_cast<float>(Picks));
	return Base * FMath::Max(Share, FMath::Clamp(MinChanceShare, 0.f, 1.f));
}
