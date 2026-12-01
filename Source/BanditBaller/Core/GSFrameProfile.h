// BanditBaller

#pragma once

#include "CoreMinimal.h"

/**
 * Prompt 61i: a small frame profiler for the crowd measurements (gs.Crowd.Stats). It does nothing unless a stats window
 * is sampling (GSFrameProfile::IsEnabled), so the scopes cost one bool check in normal play.
 *
 * - FScope(Bucket): the time inside adds to that bucket. A scope of the bucket already on top adds nothing (no double
 *   count when an attack calls back into its own weapon). Times are inclusive: a weapon's time includes the kills it causes.
 * - FQueryScope: the time inside a crowd query (TraceCops, Gather*) adds to the query time of the bucket on top.
 * Game thread only.
 */
namespace GSFrameProfile
{
	enum class EBucket : uint8
	{
		Gun,
		FloatingGun,
		RazorCards,
		BarbedWire,
		Dynamite,
		LuckyCoin,
		Molotov,
		Tomahawk,
		PowderKeg,
		Projectiles,
		KillPath,
		Pickups,
		Placement,
		Count
	};

	BANDITBALLER_API const TCHAR* GetBucketName(EBucket Bucket);

	/** Per-bucket cycles since the last TakeFrame. */
	struct FFrame
	{
		uint64 Total[static_cast<int32>(EBucket::Count)] = {};
		uint64 Query[static_cast<int32>(EBucket::Count)] = {};
		/** Query time with no bucket on the stack (debug commands, tests). */
		uint64 QueryOther = 0;
	};

	BANDITBALLER_API bool IsEnabled();
	BANDITBALLER_API void SetEnabled(bool bEnabled);
	/** The cycles since the last call, then zero. */
	BANDITBALLER_API FFrame TakeFrame();

	struct BANDITBALLER_API FScope
	{
		explicit FScope(EBucket InBucket);
		~FScope();
	private:
		uint64 Start = 0;
		EBucket Bucket = EBucket::Count;
		bool bActive = false;
	};

	struct BANDITBALLER_API FQueryScope
	{
		FQueryScope();
		~FQueryScope();
	private:
		uint64 Start = 0;
		bool bActive = false;
	};
}
