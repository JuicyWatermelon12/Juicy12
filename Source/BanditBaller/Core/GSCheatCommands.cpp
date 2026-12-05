// BanditBaller
//
// Tuning console commands (non-Shipping). They act on the local player; on a client they are
// forwarded to the server (AGSPlayerController::ServerExecDebugCommand), so state stays server-authoritative.
//
//   gs.Spawn <Name> [Count=1]                           Bouncer / Runner = light ones; ArmedGuard, Shield, DA_Enemy_BeatCop = full enemies
//   gs.Debug.Spawns 1                                   draw the spawn ring and chosen points
//   gs.God [0|1]                                        toggle / set damage immunity
//   gs.KillAll                                          kill every living enemy (credited to you; drops cash + XP orbs)
//   gs.GiveWeapon <WeaponDataName>                      e.g. gs.GiveWeapon Pistol
//   gs.SetAttr <Attribute> <Value>                      e.g. gs.SetAttr MoveSpeed 900
//   gs.Perf [Seconds=5]                                 log avg/max frame, game, render and GPU time
//   gs.Market.Teleport / gs.Market.Return               open the hub map (from a run) / start a run (from the hub)
//   gs.Round.Skip / gs.Round.Set <N>                    round loop control (AGSGameMode)
//   gs.Debug.Round 1                                    on-screen round / phase / time left (AGSGameState)
//   gs.Run.Seed [N]                                     town: print seed / restart the run with seed N;
//                                                       hub: print / set the next run's seed
//   gs.Run.Stats                                        print run stats (local replicated copy)
//   gs.Run.AddCash <N>                                  add to the local player's run cash (Prompt 77)
//   gs.XP.Add <N> / gs.XP.SetLevel <N>                  grant raw XP / jump to a level (UGSProgressionComponent)
//   gs.HealthOrb.Spawn [N]                              drop health orbs around the player (AGSGameMode)
//   gs.Molotov.Patches [N]                              light Molotov fire patches around the player (UGSMolotovComponent)
//   gs.Upgrade.Grant <Name> [N] [Rarity] / gs.Upgrade.List  add upgrade picks / list upgrades (UGSUpgradeComponent)
//   gs.Debug.Boundary 1                                 draw the map boundary (AGSMapBoundary)
//   gs.Upgrade.Offer / Choose <0-2> / Reroll            queue, pick from and reroll level-up offers (AGSGameMode)
//   gs.Profile.AddCash <N> / Reset / Save / Print       permanent cash (UGSProfileSubsystem; local, not forwarded)
//   gs.Crowd.Test <N> / gs.Crowd.Stats [Seconds]        crowd test: light cops (UGSCrowdSubsystem, Prompt 61f);
//   gs.Crowd.RunCircle <S> [R] / gs.Crowd.Look          measuring aids; cvars gs.Crowd.Shadows, gs.Crowd.Draw
//   gs.Crowd.RunRoute <S> X1 Y1 X2 Y2 ...               measuring aid: run a looped route (Prompt 67b)
//   gs.Crowd.Hold <N> [Round]                           keep N light cops alive (Prompt 61i, measuring); cvar gs.Debug.AutoFire
//   gs.Slots.Show [0|1] / gs.Slots.Spin <low|mid|high> [N]  mark the slot machines / spin at the nearest (Prompt 79)
//   gs.Blackjack.Show [0|1] / gs.Blackjack.Deck <cards>  mark the blackjack tables / set the next deal's cards (Prompt 85)
//   gs.Bookie.Show [0|1] / gs.Bookie.Take <easy|medium|hard> / gs.Bookie.Finish <win|lose>  the bookies (Prompt 86)
//   gs.Poker.Show [0|1] / gs.Poker.Give <card> / gs.Poker.HandIn             the poker hand (Prompt 87)
//   gs.Roulette.Show / gs.Roulette.Spin [pocket]        the roulette plaza (Prompt 88)
//   gs.Balance.StandardRound <N> [S] / gs.Balance.Window [S]  measuring (Prompt 89); cvar gs.Debug.AutoPlay 0|1|2

#include "BanditBaller.h"
#include "Containers/Ticker.h"
#include "DynamicRHI.h"
#include "EngineUtils.h"
#include "GSDebugLibrary.h"
#include "Engine/Engine.h"
#include "GSEnemyCharacter.h"
#include "GSGameState.h"
#include "GSRunStats.h"
#include "GSHealthComponent.h"
#include "GSPlayerController.h"
#include "GSProfileSubsystem.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "RenderTimer.h"

#if !UE_BUILD_SHIPPING
namespace GSCheats
{
	void Run(const TCHAR* Command, const TArray<FString>& Args, UWorld* World)
	{
		UWorld* GameWorld = UGSDebugLibrary::FindGameWorld(World);
		AGSPlayerController* PC = GameWorld ? Cast<AGSPlayerController>(GameWorld->GetFirstPlayerController()) : nullptr;
		if (!PC)
		{
			UE_LOG(LogBanditBaller, Warning, TEXT("gs.%s: no local AGSPlayerController (is the game running?)"), Command);
			return;
		}

		if (PC->HasAuthority())
		{
			UGSDebugLibrary::ExecuteDebugCommand(PC, Command, Args);
		}
		else
		{
			PC->ServerExecDebugCommand(Command, Args);
		}
	}

	FAutoConsoleCommandWithWorldAndArgs SpawnCommand(
		TEXT("gs.Spawn"),
		TEXT("Spawn enemies around the player by their on-screen names. Usage: gs.Spawn <Name> [Count=1]. Bouncer / Runner: light ones (the crowd, 35-60 m out, in no round); a full enemy by its on-screen name without spaces or its asset name, e.g. gs.Spawn ArmedGuard 3, gs.Spawn Heavy or gs.Spawn DA_Enemy_BeatCop (DA_SpawnSettings: ring, NavMesh, off-screen, fallback)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World) { Run(TEXT("Spawn"), Args, World); }),
		ECVF_Cheat);

	FAutoConsoleCommandWithWorldAndArgs GodCommand(
		TEXT("gs.God"),
		TEXT("Toggle damage immunity (State.Invulnerable) for the local player. Usage: gs.God [0|1]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World) { Run(TEXT("God"), Args, World); }),
		ECVF_Cheat);

	FAutoConsoleCommandWithWorldAndArgs KillAllCommand(
		TEXT("gs.KillAll"),
		TEXT("Kill every living enemy through GE_Damage (credited to the local player). They drop cash and XP orbs; no XP until the orbs are collected."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World) { Run(TEXT("KillAll"), Args, World); }),
		ECVF_Cheat);

	FAutoConsoleCommandWithWorldAndArgs GiveWeaponCommand(
		TEXT("gs.GiveWeapon"),
		TEXT("Equip a weapon by data asset name (replaces the equipped one if both slots are full). Usage: gs.GiveWeapon Pistol"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World) { Run(TEXT("GiveWeapon"), Args, World); }),
		ECVF_Cheat);

	FAutoConsoleCommandWithWorldAndArgs SetAttrCommand(
		TEXT("gs.SetAttr"),
		TEXT("Set a player attribute's base value. Usage: gs.SetAttr <Health|MaxHealth|MoveSpeed|Damage|FireRate|PickupRadius|XPGain|ReloadSpeed> <Value>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World) { Run(TEXT("SetAttr"), Args, World); }),
		ECVF_Cheat);

	// --- Prompt 61f crowd test (light cops, UGSCrowdSubsystem) ---

	FAutoConsoleCommandWithWorldAndArgs CrowdTestCommand(
		TEXT("gs.Crowd.Test"),
		TEXT("Crowd test: replace the light-cop crowd with <Count> cops on walkable ground 20-60 m around the player (0 removes them all). Usage: gs.Crowd.Test 500"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World) { Run(TEXT("CrowdTest"), Args, World); }),
		ECVF_Cheat);

	FAutoConsoleCommandWithWorldAndArgs CrowdHoldCommand(
		TEXT("gs.Crowd.Hold"),
		TEXT("Measuring (Prompt 61i): keep <Count> light cops alive around the player (30% Rushers), at the health and touch damage of <Round> (default 1). Every cop that dies is replaced 35-60 m out. They are in no round. 0 turns it off and removes them; a new run turns it off. Usage: gs.Crowd.Hold 1000 30"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World) { Run(TEXT("CrowdHold"), Args, World); }),
		ECVF_Cheat);

	FAutoConsoleCommandWithWorldAndArgs CrowdStatsCommand(
		TEXT("gs.Crowd.Stats"),
		TEXT("Crowd test: 0 / no argument = print a snapshot; N = sample N seconds and log fps, frame / game / render / GPU times, cops alive and in view, flow field / separation / move / instance times and memory. Usage: gs.Crowd.Stats 20"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World) { Run(TEXT("CrowdStats"), Args, World); }),
		ECVF_Cheat);

	FAutoConsoleCommandWithWorldAndArgs CrowdRunCircleCommand(
		TEXT("gs.Crowd.RunCircle"),
		TEXT("Crowd test measuring aid: the player runs a circle (through where they stand, centre to the camera's right) for <Seconds> while the camera stays on the crowd. Usage: gs.Crowd.RunCircle <Seconds=20> [RadiusM=15]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World) { Run(TEXT("CrowdRunCircle"), Args, World); }),
		ECVF_Cheat);

	FAutoConsoleCommandWithWorldAndArgs CrowdRunRouteCommand(
		TEXT("gs.Crowd.RunRoute"),
		TEXT("Measuring aid (Prompt 67b): the player runs straight to each point in turn, looping, for <Seconds>; the camera turns with the run. Usage: gs.Crowd.RunRoute <Seconds> X1 Y1 X2 Y2 ... (world metres)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World) { Run(TEXT("CrowdRunRoute"), Args, World); }),
		ECVF_Cheat);

	FAutoConsoleCommandWithWorldAndArgs CrowdLookCommand(
		TEXT("gs.Crowd.Look"),
		TEXT("Crowd test measuring aid: turn the camera toward the crowd's centre. Usage: gs.Crowd.Look [Pitch=-35]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World) { Run(TEXT("CrowdLook"), Args, World); }),
		ECVF_Cheat);

	// --- Hub <-> run map travel (debug shortcuts; the portal is the real way in) ---

	FAutoConsoleCommandWithWorldAndArgs MarketTeleportCommand(
		TEXT("gs.Market.Teleport"),
		TEXT("Leave the run: open the hub map (L_Hub_Graybox, AGSGameMode::OpenHubMap). Only in a run."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World) { Run(TEXT("MarketTeleport"), Args, World); }),
		ECVF_Cheat);

	FAutoConsoleCommandWithWorldAndArgs MarketReturnCommand(
		TEXT("gs.Market.Return"),
		TEXT("Start a run from the hub, like the Start Run portal (AGSHubGameMode::StartRun). Only in the hub."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World) { Run(TEXT("MarketReturn"), Args, World); }),
		ECVF_Cheat);

	// --- Round loop ---

	FAutoConsoleCommandWithWorldAndArgs RoundSkipCommand(
		TEXT("gs.Round.Skip"),
		TEXT("Debug skip: PreRound -> Combat; in Combat, remove what is left of every open round so each clears now (bonus, vacuum) and the run goes on; Breather -> the next round."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World) { Run(TEXT("RoundSkip"), Args, World); }),
		ECVF_Cheat);

	FAutoConsoleCommandWithWorldAndArgs RoundSetCommand(
		TEXT("gs.Round.Set"),
		TEXT("Jump to round N: every open round stops (leftovers removed, no bonus), then N's countdown. Usage: gs.Round.Set <N>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World) { Run(TEXT("RoundSet"), Args, World); }),
		ECVF_Cheat);

	FAutoConsoleCommandWithWorldAndArgs RoundPauseCommand(
		TEXT("gs.Round.Pause"),
		TEXT("Freeze / resume the round timers (countdown, breather, safety guard) and hold / release roll-over into the next round. Usage: gs.Round.Pause [0|1]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World) { Run(TEXT("RoundPause"), Args, World); }),
		ECVF_Cheat);

	// --- Run ---

	FAutoConsoleCommandWithWorldAndArgs RunSeedCommand(
		TEXT("gs.Run.Seed"),
		TEXT("Town: print the run seed, or restart the run (stream + stats, round 1) with seed N. Hub: print / set the next run's seed (0 = random). Usage: gs.Run.Seed [N]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World) { Run(TEXT("RunSeed"), Args, World); }),
		ECVF_Cheat);

	// --- XP / levels ---

	FAutoConsoleCommandWithWorldAndArgs XPAddCommand(
		TEXT("gs.XP.Add"),
		TEXT("Grant raw XP to the local player (XPGain not applied; may level up several times). Usage: gs.XP.Add <N>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World) { Run(TEXT("XPAdd"), Args, World); }),
		ECVF_Cheat);

	FAutoConsoleCommandWithWorldAndArgs RunAddCashCommand(
		TEXT("gs.Run.AddCash"),
		TEXT("Add N to the local player's run cash (Prompt 77; banked when the run ends; gs.Profile.AddCash is the bank). Usage: gs.Run.AddCash <N>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World) { Run(TEXT("RunAddCash"), Args, World); }),
		ECVF_Cheat);

	FAutoConsoleCommandWithWorldAndArgs XPSetLevelCommand(
		TEXT("gs.XP.SetLevel"),
		TEXT("Reset the local player to level 1 and add exactly the XP for level N (0 XP into it). Usage: gs.XP.SetLevel <N>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World) { Run(TEXT("XPSetLevel"), Args, World); }),
		ECVF_Cheat);

	// --- Health orbs ---

	FAutoConsoleCommandWithWorldAndArgs HealthOrbSpawnCommand(
		TEXT("gs.HealthOrb.Spawn"),
		TEXT("Drop health orbs around the local player (no chance roll). At full health they wait until you are hurt. Usage: gs.HealthOrb.Spawn [Count=1]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World) { Run(TEXT("HealthOrbSpawn"), Args, World); }),
		ECVF_Cheat);

	// --- Molotov (frame-time checks) ---

	FAutoConsoleCommandWithWorldAndArgs MolotovPatchesCommand(
		TEXT("gs.Molotov.Patches"),
		TEXT("Light Molotov fire patches 4 m around the local player at the current Molotov power (they burn for the usual duration). Usage: gs.Molotov.Patches [Count=4]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World) { Run(TEXT("MolotovPatches"), Args, World); }),
		ECVF_Cheat);

	// --- Level-up upgrades (per run) ---

	FAutoConsoleCommandWithWorldAndArgs UpgradeGrantCommand(
		TEXT("gs.Upgrade.Grant"),
		TEXT("Add picks of an upgrade to the local player. Usage: gs.Upgrade.Grant <UpgradeName> [Count=1] [Rarity=Common], e.g. gs.Upgrade.Grant Damage, gs.Upgrade.Grant ExtraJump 45, gs.Upgrade.Grant Damage 2 Epic (whole-unit upgrades have no Rare)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World) { Run(TEXT("UpgradeGrant"), Args, World); }),
		ECVF_Cheat);

	FAutoConsoleCommandWithWorldAndArgs UpgradeListCommand(
		TEXT("gs.Upgrade.List"),
		TEXT("List every upgrade by category (Stat Boosts, Weapons; items: gs.Item.List) with this run's picks by rarity, total value and description, plus the stats they change."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World) { Run(TEXT("UpgradeList"), Args, World); }),
		ECVF_Cheat);

	FAutoConsoleCommandWithWorldAndArgs ItemGrantCommand(
		TEXT("gs.Item.Grant"),
		TEXT("Prompt 78: grant an item (DA_ItemPool: Dash, ExtraJump, WallKick, WallRun, Momentum, Trample, FloatingShield, PiercingRounds, Leech, PowderKeg, SecondWind, SpikedJacket) at a rarity (a limit cuts it; Second Wind and Trample only as Legendary). Usage: gs.Item.Grant <Name> [Rarity=Common]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World) { Run(TEXT("ItemGrant"), Args, World); }),
		ECVF_Cheat);

	FAutoConsoleCommandWithWorldAndArgs ItemListCommand(
		TEXT("gs.Item.List"),
		TEXT("Prompt 78: list every item with this run's grants, totals and limits."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World) { Run(TEXT("ItemList"), Args, World); }),
		ECVF_Cheat);

	FAutoConsoleCommandWithWorldAndArgs SlotsShowCommand(
		TEXT("gs.Slots.Show"),
		TEXT("Prompt 79: mark this run's slot machines (a tall cylinder in the quarter's colour, the machine's number, quarter and bet prices) and list them with their distance. Usage: gs.Slots.Show [0|1] (no argument toggles)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World) { Run(TEXT("SlotsShow"), Args, World); }),
		ECVF_Cheat);

	FAutoConsoleCommandWithWorldAndArgs SlotsSpinCommand(
		TEXT("gs.Slots.Spin"),
		TEXT("Prompt 79: spin a bet at the slot machine nearest the player (any distance; pays from run cash, as the screen does). Usage: gs.Slots.Spin <low|mid|high> [Count=1]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World) { Run(TEXT("SlotsSpin"), Args, World); }),
		ECVF_Cheat);

	FAutoConsoleCommandWithWorldAndArgs BlackjackShowCommand(
		TEXT("gs.Blackjack.Show"),
		TEXT("Prompt 85: mark this run's blackjack tables (a tall ice-white cylinder, the table's number, quarter and stake prices) and list them with their distance. Usage: gs.Blackjack.Show [0|1] (no argument toggles)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World) { Run(TEXT("BlackjackShow"), Args, World); }),
		ECVF_Cheat);

	FAutoConsoleCommandWithWorldAndArgs BlackjackDeckCommand(
		TEXT("gs.Blackjack.Deck"),
		TEXT("Prompt 85 (tests and checks): the next deal at any table deals these cards first, in order (player, dealer face up, player, dealer face down, then every draw), then a shuffled deck. Ranks A 2..10 J Q K, optional suit s h d c. Usage: gs.Blackjack.Deck 8 8 10 6 3 10 10 (no cards clears it)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World) { Run(TEXT("BlackjackDeck"), Args, World); }),
		ECVF_Cheat);

	FAutoConsoleCommandWithWorldAndArgs BookieShowCommand(
		TEXT("gs.Bookie.Show"),
		TEXT("Prompt 86: mark this run's bookies (a tall cylinder in the quarter's colour, the bookie's number and prices) and list them with their distance and offers. Usage: gs.Bookie.Show [0|1] (no argument toggles)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World) { Run(TEXT("BookieShow"), Args, World); }),
		ECVF_Cheat);

	FAutoConsoleCommandWithWorldAndArgs BookieTakeCommand(
		TEXT("gs.Bookie.Take"),
		TEXT("Prompt 86: take a bet at the bookie nearest the player (any distance, no screen; pays from run cash as the screen does). Usage: gs.Bookie.Take <easy|medium|hard>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World) { Run(TEXT("BookieTake"), Args, World); }),
		ECVF_Cheat);

	FAutoConsoleCommandWithWorldAndArgs BookieFinishCommand(
		TEXT("gs.Bookie.Finish"),
		TEXT("Prompt 86: end the player's running bookie bet now, won (the item) or lost. Usage: gs.Bookie.Finish <win|lose>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World) { Run(TEXT("BookieFinish"), Args, World); }),
		ECVF_Cheat);

	FAutoConsoleCommandWithWorldAndArgs PokerShowCommand(
		TEXT("gs.Poker.Show"),
		TEXT("Prompt 87: mark the poker cards on the map and the hand-in places, and list them with the hand. Usage: gs.Poker.Show [0|1] (no argument toggles)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World) { Run(TEXT("PokerShow"), Args, World); }),
		ECVF_Cheat);

	FAutoConsoleCommandWithWorldAndArgs PokerGiveCommand(
		TEXT("gs.Poker.Give"),
		TEXT("Prompt 87: put a card into the poker hand (a free place needed; the same card on the map goes). Usage: gs.Poker.Give <card> (AS, 10H, QD, 7C)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World) { Run(TEXT("PokerGive"), Args, World); }),
		ECVF_Cheat);

	FAutoConsoleCommandWithWorldAndArgs PokerHandInCommand(
		TEXT("gs.Poker.HandIn"),
		TEXT("Prompt 87: hand in a full poker hand now, anywhere (the prize, an empty hand, a new deal)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World) { Run(TEXT("PokerHandIn"), Args, World); }),
		ECVF_Cheat);

	FAutoConsoleCommandWithWorldAndArgs RouletteShowCommand(
		TEXT("gs.Roulette.Show"),
		TEXT("Prompt 88: name the roulette pocket under the player, the wheel's next price and its spin."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World) { Run(TEXT("RouletteShow"), Args, World); }),
		ECVF_Cheat);

	FAutoConsoleCommandWithWorldAndArgs RouletteSpinCommand(
		TEXT("gs.Roulette.Spin"),
		TEXT("Prompt 88: start a roulette spin from anywhere, paid from run cash as at the post. Usage: gs.Roulette.Spin [pocket] (the number on the wheel, 0-36, sets the winner)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World) { Run(TEXT("RouletteSpin"), Args, World); }),
		ECVF_Cheat);

	// --- Prompt 89: measuring the balance ---

	FAutoConsoleCommandWithWorldAndArgs BalanceStandardRoundCommand(
		TEXT("gs.Balance.StandardRound"),
		TEXT("Prompt 89 (measuring): the standard build for round N (the level of every guard of the rounds before it killed; Dynamite, Razor Cards and Barbed Wire share a third of the picks, the rest spread over the number cards, all Common, no items), MaxHealth 10,000,000 (god mode that counts damage), then round N and a balance window of Seconds from its Combat (a [balance] log line). Pair with gs.Debug.AutoPlay 2. Usage: gs.Balance.StandardRound <Round> [Seconds=60]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World) { Run(TEXT("BalanceStandardRound"), Args, World); }),
		ECVF_Cheat);

	FAutoConsoleCommandWithWorldAndArgs BalanceWindowCommand(
		TEXT("gs.Balance.Window"),
		TEXT("Prompt 89 (measuring): from the next Combat moment for Seconds of game time, then a [balance] log line: kills and guards arriving a second, guards alive, damage taken a second by source, damage dealt and the gun's share. Usage: gs.Balance.Window [Seconds=60]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World) { Run(TEXT("BalanceWindow"), Args, World); }),
		ECVF_Cheat);

	FAutoConsoleCommandWithWorldAndArgs UpgradeOfferCommand(
		TEXT("gs.Upgrade.Offer"),
		TEXT("Queue a level-up upgrade offer without the level (opens at once if none is open), then print the open offer."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World) { Run(TEXT("UpgradeOffer"), Args, World); }),
		ECVF_Cheat);

	FAutoConsoleCommandWithWorldAndArgs UpgradeChooseCommand(
		TEXT("gs.Upgrade.Choose"),
		TEXT("Take a choice of the open upgrade offer; the next queued offer opens. Usage: gs.Upgrade.Choose <0-2>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World) { Run(TEXT("UpgradeChoose"), Args, World); }),
		ECVF_Cheat);

	FAutoConsoleCommandWithWorldAndArgs UpgradeBanishCommand(
		TEXT("gs.Upgrade.Banish"),
		TEXT("Banish a card of the open upgrade offer (one of this run's banishes): its upgrade is offered no more this run and the card is replaced by a new roll. Usage: gs.Upgrade.Banish <card index 0-2>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World) { Run(TEXT("UpgradeBanish"), Args, World); }),
		ECVF_Cheat);

	FAutoConsoleCommandWithWorldAndArgs UpgradeRerollCommand(
		TEXT("gs.Upgrade.Reroll"),
		TEXT("Reroll the open upgrade offer for one of this run's rerolls."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World) { Run(TEXT("UpgradeReroll"), Args, World); }),
		ECVF_Cheat);

	/** Reads the local (replicated) GameState, so it also works on clients. */
	void RunStatsCommand(const TArray<FString>& Args, UWorld* World)
	{
		UWorld* GameWorld = UGSDebugLibrary::FindGameWorld(World);
		const AGSGameState* GS = GameWorld ? GameWorld->GetGameState<AGSGameState>() : nullptr;
		const UGSRunStats* Stats = GS ? GS->GetRunStats() : nullptr;
		if (!Stats)
		{
			UE_LOG(LogBanditBaller, Warning, TEXT("gs.Run.Stats: no AGSGameState / run stats (is the game running?)"));
			return;
		}

		const FString Header = FString::Printf(TEXT("Run stats [%s] | seed %d | %s"),
			GS->HasAuthority() ? TEXT("server") : TEXT("client"), GS->GetRunSeed(), *GS->GetRoundDebugString());
		TArray<FString> Lines;
		Stats->ToDebugString().ParseIntoArrayLines(Lines);

		UE_LOG(LogBanditBaller, Log, TEXT("%s"), *Header);
		for (const FString& Line : Lines)
		{
			UE_LOG(LogBanditBaller, Log, TEXT("  %s"), *Line);
		}
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 10.f, FColor::Cyan, Header + TEXT("\n") + Stats->ToDebugString());
		}
	}

	FAutoConsoleCommandWithWorldAndArgs RunStatsConsoleCommand(
		TEXT("gs.Run.Stats"),
		TEXT("Print run stats (rounds cleared, kills by type, cash, damage dealt/taken, XP, level reached, run time) to the log and screen."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunStatsCommand));

	// --- Profile (permanent cash): this machine's UGSProfileSubsystem, so these run locally (not forwarded) ---

	UGSProfileSubsystem* FindProfile(UWorld* World, const TCHAR* Command)
	{
		UWorld* GameWorld = UGSDebugLibrary::FindGameWorld(World);
		UGSProfileSubsystem* Profile = UGSProfileSubsystem::Get(GameWorld);
		if (!Profile)
		{
			UE_LOG(LogBanditBaller, Warning, TEXT("%s: no profile subsystem (is the game running?)"), Command);
		}
		return Profile;
	}

	void ProfilePrint(UGSProfileSubsystem& Profile)
	{
		TArray<FString> Lines;
		Profile.ToDebugString().ParseIntoArrayLines(Lines);
		UE_LOG(LogBanditBaller, Log, TEXT("Profile:"));
		for (const FString& Line : Lines)
		{
			UE_LOG(LogBanditBaller, Log, TEXT("  %s"), *Line);
		}
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 8.f, FColor::Green, TEXT("Profile\n") + Profile.ToDebugString());
		}
	}

	FAutoConsoleCommandWithWorldAndArgs ProfileAddCashCommand(
		TEXT("gs.Profile.AddCash"),
		TEXT("Add N to the permanent cash balance (not saved until the next save). Usage: gs.Profile.AddCash <N>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			UGSProfileSubsystem* Profile = FindProfile(World, TEXT("gs.Profile.AddCash"));
			const int32 Amount = Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 0;
			if (Profile && !Profile->AddCash(Amount, TEXT("Debug")))
			{
				UE_LOG(LogBanditBaller, Warning, TEXT("Usage: gs.Profile.AddCash <N> (N > 0)"));
			}
			else if (Profile)
			{
				UE_LOG(LogBanditBaller, Log, TEXT("gs.Profile.AddCash: +%d -> %d"), Amount, Profile->GetCash());
			}
		}),
		ECVF_Cheat);

	FAutoConsoleCommandWithWorldAndArgs ProfileResetCommand(
		TEXT("gs.Profile.Reset"),
		TEXT("Wipe the profile: delete the save file and start over with cash 0."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (UGSProfileSubsystem* Profile = FindProfile(World, TEXT("gs.Profile.Reset")))
			{
				Profile->ResetProfile();
			}
		}),
		ECVF_Cheat);

	FAutoConsoleCommandWithWorldAndArgs ProfileSaveCommand(
		TEXT("gs.Profile.Save"),
		TEXT("Save the profile now."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (UGSProfileSubsystem* Profile = FindProfile(World, TEXT("gs.Profile.Save")))
			{
				Profile->Save(TEXT("Debug"));
			}
		}),
		ECVF_Cheat);

	FAutoConsoleCommandWithWorldAndArgs ProfilePrintCommand(
		TEXT("gs.Profile.Print"),
		TEXT("Print the profile (slot, save version, cash, owned items) to the log and screen."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (UGSProfileSubsystem* Profile = FindProfile(World, TEXT("gs.Profile.Print")))
			{
				ProfilePrint(*Profile);
			}
		}),
		ECVF_Cheat);

	// --- gs.Perf: sample frame timing over a window and log one summary line ---

	struct FPerfSample
	{
		double EndTime = 0.0;
		int32 Frames = 0;
		double FrameSum = 0.0, FrameMax = 0.0;
		double GameSum = 0.0, GameMax = 0.0;
		double RenderSum = 0.0, RenderMax = 0.0;
		double GPUSum = 0.0, GPUMax = 0.0;
		TArray<double> FrameTimes;
	};

	void PerfCommand(const TArray<FString>& Args, UWorld* World)
	{
		const float Seconds = Args.Num() > 0 ? FMath::Max(FCString::Atof(*Args[0]), 0.5f) : 5.f;
		TSharedRef<FPerfSample> Sample = MakeShared<FPerfSample>();
		Sample->EndTime = FPlatformTime::Seconds() + Seconds;
		UE_LOG(LogBanditBaller, Log, TEXT("gs.Perf: sampling for %.1fs..."), Seconds);

		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Sample](float) -> bool
		{
			const double FrameMs = FApp::GetDeltaTime() * 1000.0;
			const double GameMs = FPlatformTime::ToMilliseconds(GGameThreadTime);
			const double RenderMs = FPlatformTime::ToMilliseconds(GRenderThreadTime);
			const double GPUMs = FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles(0));

			++Sample->Frames;
			Sample->FrameTimes.Add(FrameMs);
			Sample->FrameSum += FrameMs;   Sample->FrameMax = FMath::Max(Sample->FrameMax, FrameMs);
			Sample->GameSum += GameMs;     Sample->GameMax = FMath::Max(Sample->GameMax, GameMs);
			Sample->RenderSum += RenderMs; Sample->RenderMax = FMath::Max(Sample->RenderMax, RenderMs);
			Sample->GPUSum += GPUMs;       Sample->GPUMax = FMath::Max(Sample->GPUMax, GPUMs);

			if (FPlatformTime::Seconds() < Sample->EndTime)
			{
				return true;
			}

			int32 Enemies = 0;
			if (UWorld* GameWorld = UGSDebugLibrary::FindGameWorld(nullptr))
			{
				for (TActorIterator<AGSEnemyCharacter> It(GameWorld); It; ++It)
				{
					const UGSHealthComponent* Health = It->GetHealthComponent();
					Enemies += (!Health || !Health->IsDead()) ? 1 : 0;
				}
			}

			Sample->FrameTimes.Sort();
			const double P95 = Sample->FrameTimes[FMath::Clamp(FMath::FloorToInt(Sample->FrameTimes.Num() * 0.95), 0, Sample->FrameTimes.Num() - 1)];
			const double N = FMath::Max(Sample->Frames, 1);
			UE_LOG(LogBanditBaller, Log,
				TEXT("gs.Perf: %d frames, %d enemies alive | frame avg %.2f ms (%.0f fps) p95 %.2f max %.2f | game avg %.2f max %.2f | render avg %.2f max %.2f | gpu avg %.2f max %.2f"),
				Sample->Frames, Enemies, Sample->FrameSum / N, 1000.0 / FMath::Max(Sample->FrameSum / N, 0.001), P95, Sample->FrameMax,
				Sample->GameSum / N, Sample->GameMax, Sample->RenderSum / N, Sample->RenderMax, Sample->GPUSum / N, Sample->GPUMax);
			return false;
		}));
	}

	FAutoConsoleCommandWithWorldAndArgs PerfConsoleCommand(
		TEXT("gs.Perf"),
		TEXT("Log average/p95/max frame time plus game/render/GPU time over a window. Usage: gs.Perf [Seconds=5]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&PerfCommand));
}
#endif
