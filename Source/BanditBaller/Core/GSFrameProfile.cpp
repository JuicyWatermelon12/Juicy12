// BanditBaller

#include "GSFrameProfile.h"

namespace GSFrameProfile
{
	namespace
	{
		bool bProfileEnabled = false;
		FFrame ProfileFrame;
		TArray<EBucket, TInlineAllocator<16>> ProfileStack;
		int32 ProfileQueryDepth = 0;
	}

	const TCHAR* GetBucketName(EBucket Bucket)
	{
		switch (Bucket)
		{
		case EBucket::Gun: return TEXT("rifle/pistol");
		case EBucket::FloatingGun: return TEXT("Floating Gun");
		case EBucket::RazorCards: return TEXT("Razor Cards");
		case EBucket::BarbedWire: return TEXT("Barbed Wire");
		case EBucket::Dynamite: return TEXT("Dynamite");
		case EBucket::LuckyCoin: return TEXT("Lucky Coin");
		case EBucket::Molotov: return TEXT("Molotov");
		case EBucket::Tomahawk: return TEXT("Tomahawk");
		case EBucket::PowderKeg: return TEXT("Powder Keg");
		case EBucket::Projectiles: return TEXT("projectiles");
		case EBucket::KillPath: return TEXT("kill path");
		case EBucket::Pickups: return TEXT("pickups");
		case EBucket::Placement: return TEXT("placement");
		default: return TEXT("?");
		}
	}

	bool IsEnabled()
	{
		return bProfileEnabled;
	}

	void SetEnabled(bool bEnabled)
	{
		bProfileEnabled = bEnabled;
		ProfileFrame = FFrame();
		ProfileStack.Reset();
		ProfileQueryDepth = 0;
	}

	FFrame TakeFrame()
	{
		const FFrame Out = ProfileFrame;
		ProfileFrame = FFrame();
		return Out;
	}

	FScope::FScope(EBucket InBucket)
	{
		if (!bProfileEnabled || !IsInGameThread() || (ProfileStack.Num() > 0 && ProfileStack.Last() == InBucket))
		{
			return;
		}
		bActive = true;
		Bucket = InBucket;
		ProfileStack.Add(Bucket);
		Start = FPlatformTime::Cycles64();
	}

	FScope::~FScope()
	{
		if (!bActive)
		{
			return;
		}
		ProfileFrame.Total[static_cast<int32>(Bucket)] += FPlatformTime::Cycles64() - Start;
		if (ProfileStack.Num() > 0)
		{
			ProfileStack.Pop(EAllowShrinking::No);
		}
	}

	FQueryScope::FQueryScope()
	{
		// Only the outermost query counts (a query can call another).
		if (!bProfileEnabled || !IsInGameThread() || ProfileQueryDepth++ > 0)
		{
			return;
		}
		bActive = true;
		Start = FPlatformTime::Cycles64();
	}

	FQueryScope::~FQueryScope()
	{
		if (!bProfileEnabled || !IsInGameThread())
		{
			return;
		}
		ProfileQueryDepth = FMath::Max(ProfileQueryDepth - 1, 0);
		if (!bActive)
		{
			return;
		}
		const uint64 Cycles = FPlatformTime::Cycles64() - Start;
		if (ProfileStack.Num() > 0)
		{
			ProfileFrame.Query[static_cast<int32>(ProfileStack.Last())] += Cycles;
		}
		else
		{
			ProfileFrame.QueryOther += Cycles;
		}
	}
}
