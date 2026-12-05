// BanditBaller

#pragma once

#include "CoreMinimal.h"

class AGSGameMode;
class UGSRunStats;

/**
 * Prompt 89: the run log, one text file per run in Saved/RunLogs/ (automation tests: Saved/RunLogs/Tests/), always on in
 * every build. AGSGameMode writes it at every round clear (so a crash keeps what was there) and when the run ends (death,
 * a restart, leaving for the hub, quitting); its counting lives in UGSRunStats. The text: a head (date, seed, map, who
 * played, "CHEATS USED: ..."), a summary, the last 5 s before the end, one block per round started and one row every 30 s.
 */
namespace GSRunLog
{
	/** "m:ss" for Seconds (negative: "-"). */
	BANDITBALLER_API FString FormatTime(double Seconds);

	/**
	 * The cheats that show in the world's state rather than as a command: god mode, a held round timer, time dilation, a
	 * held crowd, ghost, and play-changing cvars away from their defaults (gs.Wave.MaxAlive, gs.Cash.Lifetime, and
	 * gs.Debug.AutoFire / gs.Debug.AutoPickUpgrades while the automatic player is off). Noted in Stats (AGSGameMode calls
	 * it every 0.5 s of a run).
	 */
	void CheckCheatState(const AGSGameMode& GameMode, UGSRunStats& Stats);

	/** The console name of a debug command ("God" -> "gs.God"), or empty for one that doesn't change play (Show, List, Stats). */
	BANDITBALLER_API FString GetCheatName(const FString& Command, const TArray<FString>& Args);
}
