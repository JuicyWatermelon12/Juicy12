// BanditBaller

#include "GSRouletteSettings.h"
#include "GSRouletteWheel.h"

UGSRouletteSettings::UGSRouletteSettings()
{
	WheelClass = AGSRouletteWheel::StaticClass();
	PocketNumbers = { 0, 32, 15, 19, 4, 21, 2, 25, 17, 34, 6, 27, 13, 36, 11, 30, 8, 23, 10, 5, 24, 16, 33, 1, 20, 14, 31, 9, 22, 18, 29, 7, 28, 12, 35, 3, 26 };
	RedNumbers = { 1, 3, 5, 7, 9, 12, 14, 16, 18, 19, 21, 23, 25, 27, 30, 32, 34, 36 };
}

EGSRouletteColor UGSRouletteSettings::GetPocketColor(int32 Index) const
{
	const int32 Number = GetPocketNumber(Index);
	if (Number <= 0)
	{
		return EGSRouletteColor::Green;
	}
	return RedNumbers.Contains(Number) ? EGSRouletteColor::Red : EGSRouletteColor::Black;
}

FString UGSRouletteSettings::DescribePocket(int32 Index) const
{
	if (!PocketNumbers.IsValidIndex(Index))
	{
		return TEXT("no pocket");
	}
	return FString::Printf(TEXT("%d %s"), GetPocketNumber(Index), *GetColorName(GetPocketColor(Index)).ToLower());
}

float UGSRouletteSettings::GetPocketYaw(int32 Index) const
{
	const int32 Count = FMath::Max(GetPocketCount(), 1);
	return FRotator::NormalizeAxis(FirstPocketYaw + static_cast<float>(PocketDirection >= 0 ? 1 : -1) * 360.f * static_cast<float>(Index) / static_cast<float>(Count));
}

int32 UGSRouletteSettings::GetPocketAtYaw(float Yaw) const
{
	const int32 Count = GetPocketCount();
	if (Count <= 0)
	{
		return INDEX_NONE;
	}
	const float Step = 360.f / static_cast<float>(Count);
	const float Along = FRotator::NormalizeAxis(Yaw - FirstPocketYaw) * static_cast<float>(PocketDirection >= 0 ? 1 : -1);
	const int32 Index = FMath::RoundToInt(Along / Step);
	return ((Index % Count) + Count) % Count;
}

int32 UGSRouletteSettings::GetRaisedPrice(int32 Price) const
{
	const double Raised = FMath::RoundToDouble(static_cast<double>(Price) * (1.0 + FMath::Max(PriceRaisePerSpin, 0.f)));
	return static_cast<int32>(FMath::Clamp(Raised, static_cast<double>(Price), 1000000000.0));
}

FString UGSRouletteSettings::GetColorName(EGSRouletteColor Color)
{
	switch (Color)
	{
	case EGSRouletteColor::Red: return TEXT("Red");
	case EGSRouletteColor::Black: return TEXT("Black");
	default: return TEXT("Green");
	}
}
