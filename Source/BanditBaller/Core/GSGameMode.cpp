// BanditBaller

#include "GSGameMode.h"
#include "GSFrameProfile.h"
#include "GSEffects.h"
#include "BanditBaller.h"
#include "GSCharacter.h"
#include "GSGameState.h"
#include "GSHealthComponent.h"
#include "GSPlayerController.h"
#include "GSPlayerState.h"
#include "GSItemComponent.h"
#include "GSItemPool.h"
#include "GSBlackjackSettings.h"
#include "GSBlackjackTable.h"
#include "GSBookie.h"
#include "GSBookieBetComponent.h"
#include "GSBookieSettings.h"
#include "GSPoker.h"
#include "GSPokerCard.h"
#include "GSPokerHandComponent.h"
#include "GSPokerHandIn.h"
#include "GSPokerSettings.h"
#include "GSRouletteSettings.h"
#include "GSRouletteWheel.h"
#include "Engine/StaticMeshActor.h"
#include "GSBlackjack.h"
#include "GSSlotMachine.h"
#include "GSSlotMachineSettings.h"
#include "GSEventSpot.h"
#include "GSTarget.h"
#include "GSRoundSettings.h"
#include "GSEnemyCharacter.h"
#include "GSEnemyData.h"
#include "GSRunRandom.h"
#include "GSRunStats.h"
#include "GSProjectileSubsystem.h"
#include "GSThrownSubsystem.h"
#include "GSSecondWindComponent.h"
#include "GSShieldComponent.h"
#include "GSRunSummaryWidget.h"
#include "GSWaveDirector.h"
#include "GSTarget.h"
#include "GSCrowdSettings.h"
#include "GSCrowdSubsystem.h"
#include "GameFramework/PlayerState.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "TimerManager.h"
#include "AbilitySystemComponent.h"
#include "GameplayEffect.h"
#include "GSAttributeSet.h"
#include "GSCashPickupSubsystem.h"
#include "GSCashSettings.h"
#include "GSComboComponent.h"
#include "GSComboSettings.h"
#include "GSCombatSettings.h"
#include "GSCriticalHit.h"
#include "GSDifficultyCurve.h"
#include "GSGameplayEffects.h"
#include "GSGameplayTags.h"
#include "GSWeaponDebug.h"
#include "DrawDebugHelpers.h"
#include "NiagaraFunctionLibrary.h"
#include "GSProgressionComponent.h"
#include "GSUpgradeComponent.h"
#include "Kismet/GameplayStatics.h"
#include "GSProfileSubsystem.h"
#include "GSRoundClearSettings.h"
#include "GSXPCurve.h"
#include "GSDebugLibrary.h"
#include "GSLevelRewards.h"
#include "GSRunLog.h"
#include "Containers/Ticker.h"
#include "Misc/Paths.h"

const TCHAR* AGSGameMode::RunSeedOption = TEXT("GSSeed");

AGSGameMode::AGSGameMode()
{
	// Native defaults; BP_GSGameMode overrides these with the Blueprint subclasses.
	GameStateClass = AGSGameState::StaticClass();
	PlayerStateClass = AGSPlayerState::StaticClass();
	PlayerControllerClass = AGSPlayerController::StaticClass();
	DefaultPawnClass = AGSCharacter::StaticClass();

	WaveDirector = CreateDefaultSubobject<UGSWaveDirector>(TEXT("WaveDirector"));
	HealthOnKillEffect = UGSHealthOnKillEffect::StaticClass();
}

namespace
{
	/** A player pawn or player state (damage instigators can be either). */
	bool IsPlayerActor(const AActor* Actor)
	{
		if (const APawn* Pawn = Cast<APawn>(Actor))
		{
			return Pawn->IsPlayerControlled();
		}
		return Actor && Actor->IsA<APlayerState>();
	}

	/** The AGSPlayerState of a player pawn, or Actor itself if it is one (damage instigators can be either). */
	AGSPlayerState* GetGSPlayerStateOf(AActor* Actor)
	{
		if (const APawn* Pawn = Cast<APawn>(Actor))
		{
			return Pawn->GetPlayerState<AGSPlayerState>();
		}
		return Cast<AGSPlayerState>(Actor);
	}

	/** "BeatCop" from DA_Enemy_BeatCop; class name for anything without enemy data. */
	FName GetEnemyTypeName(const AActor* Enemy)
	{
		if (const AGSEnemyCharacter* EnemyCharacter = Cast<AGSEnemyCharacter>(Enemy))
		{
			if (const UGSEnemyData* Data = EnemyCharacter->GetEnemyData())
			{
				FString Name = Data->GetName();
				Name.RemoveFromStart(TEXT("DA_Enemy_"));
				return FName(*Name);
			}
		}
		return Enemy ? Enemy->GetClass()->GetFName() : NAME_None;
	}
}

const UGSCombatSettings* AGSGameMode::GetCombatSettings() const
{
	return CombatSettingsOverride ? CombatSettingsOverride.Get() : CombatSettings.Get();
}

void AGSGameMode::HandleEnemyKilled(AActor* Enemy, AActor* Killer)
{
	GSFrameProfile::FScope ProfileScope(GSFrameProfile::EBucket::KillPath); // Prompt 61i: gs.Crowd.Stats
	UE_LOG(LogBanditBaller, Log, TEXT("OnEnemyKilled: %s killed by %s"), *GetNameSafe(Enemy), *GetNameSafe(Killer));

	const AGSEnemyCharacter* EnemyCharacter = Cast<AGSEnemyCharacter>(Enemy);
	const UGSEnemyData* EnemyData = EnemyCharacter ? EnemyCharacter->GetEnemyData() : nullptr;
	FGSKillInfo Kill;
	Kill.Enemy = Enemy;
	Kill.Killer = Killer;
	Kill.Location = Enemy ? Enemy->GetActorLocation() : FVector::ZeroVector;
	// Prompt 66: a flying enemy's drops (and a Powder Keg blast) start on the ground under it.
	float GroundZ = 0.f;
	if (EnemyCharacter && EnemyCharacter->IsFlying() && AGSEnemyCharacter::FindGroundBelow(GetWorld(), Kill.Location, 0.f, GroundZ, Enemy))
	{
		Kill.Location.Z = GroundZ + 50.f;
	}
	Kill.TypeName = GetEnemyTypeName(Enemy);
	Kill.Round = GetEnemyStatsRound(Enemy);
	Kill.CashValue = EnemyData ? EnemyData->CashValue : 0;
	Kill.XPValue = EnemyData ? EnemyData->XPValue : 0;
	Kill.bEnemy = EnemyCharacter != nullptr;
	Kill.GuaranteedHealthOrbs = EnemyData ? EnemyData->GuaranteedHealthOrbs : 0;
	HandleKill(Kill);
}

void AGSGameMode::HandleCrowdKill(const FVector& Location, AActor* Killer, int32 Round, int32 Type)
{
	const UGSCrowdSettings* Crowd = GetCrowdSettings();
	const FGSCrowdCopType* CopType = Crowd ? Crowd->GetType(Type) : nullptr;
	UE_LOG(LogBanditBaller, Verbose, TEXT("OnCrowdKilled: a light %s of round %d at %s killed by %s"), CopType ? *CopType->Name.ToString() : TEXT("cop"),
		Round, *Location.ToCompactString(), *GetNameSafe(Killer));
	FGSKillInfo Kill;
	Kill.Killer = Killer;
	Kill.Location = Location;
	Kill.TypeName = CopType ? CopType->Name : FName(TEXT("BeatCop"));
	const UGSRunStats* Stats = GetRunStats();
	Kill.Round = Stats ? Stats->ResolveRound(Round) : 0; // its own round (no round: the newest)
	Kill.WaveRound = Round;
	Kill.CashValue = CopType ? CopType->CashPerKill : 0;
	Kill.XPValue = CopType ? CopType->XPPerKill : 0;
	Kill.bEnemy = true;
	Kill.bCrowd = true;
	HandleKill(Kill);
}

void AGSGameMode::HandleCrowdDamage(float Amount, EGSDamageSource Source, AActor* DamageInstigator, int32 Round)
{
	UGSRunStats* Stats = GetRunStats();
	if (Stats && Amount > 0.f && IsPlayerActor(DamageInstigator))
	{
		Stats->AddDamageDealt(Amount, Source, Stats->ResolveRound(Round)); // by source and by the cop's own round
	}
}

void AGSGameMode::HandleKill(const FGSKillInfo& Kill)
{
	// Run stats count enemies the party killed, for the round the enemy belonged to.
	UGSRunStats* Stats = GetRunStats();
	if (Stats && IsPlayerActor(Kill.Killer))
	{
		Stats->RecordKill(Kill.TypeName, Kill.Round);
		if (Kill.bEnemy)
		{
			Stats->RecordKillSource(Kill.bCrowd, CurrentKillSource, Kill.Round); // Prompt 89: the run log
		}
	}

	// Prompt 86: the killer's bookie bet hears the kill (Body count, Headhunter, Hands off).
	if (AGSPlayerState* Bettor = IsPlayerActor(Kill.Killer) ? GetGSPlayerStateOf(Kill.Killer) : nullptr)
	{
		if (UGSBookieBetComponent* Bets = Bettor->GetBookieBetComponent())
		{
			Bets->NotifyKill(Kill);
		}
	}

	// Kill combo: enemy kills (not target dummies) count for the player who made them. Counted before the drops, so
	// this kill already pays at the step it reaches, and the drop keeps that multiplier however late it is collected.
	AGSPlayerState* KillerState = Kill.bEnemy ? GetGSPlayerStateOf(Kill.Killer) : nullptr;
	UGSComboComponent* Combo = KillerState ? KillerState->GetComboComponent() : nullptr;
	const int32 ComboCount = Combo ? Combo->RegisterKill() : 0;
	const float ComboMultiplier = ComboCount > 0 ? Combo->GetCashMultiplier() : 1.f;
	if (Stats && ComboCount > 0)
	{
		Stats->RecordCombo(ComboCount);
	}

	// Leech: the killer heals its HealthOnKill (enemy kills only, like the combo; never above MaxHealth, never if dead).
	// A light cop counts toward it: every KillsPerLeechHeal-th crowd kill heals once (the rest carries over).
	if (UAbilitySystemComponent* KillerASC = KillerState ? KillerState->GetAbilitySystemComponent() : nullptr)
	{
		const float HealthOnKill = KillerASC->GetNumericAttribute(UGSAttributeSet::GetHealthOnKillAttribute());
		const UGSCrowdSettings* Crowd = GetCrowdSettings();
		const bool bHeal = !Kill.bCrowd || KillerState->CountCrowdKillForLeech(Crowd ? Crowd->KillsPerLeechHeal : 1);
		if (bHeal && HealthOnKill > 0.f && HealthOnKillEffect && !KillerASC->HasMatchingGameplayTag(GSGameplayTags::State_Dead))
		{
			const float Before = KillerASC->GetNumericAttribute(UGSAttributeSet::GetHealthAttribute());
			KillerASC->ApplyGameplayEffectToSelf(HealthOnKillEffect->GetDefaultObject<UGameplayEffect>(), 1.f, KillerASC->MakeEffectContext());
			RecordHeal(EGSHealSource::Leech, KillerASC->GetNumericAttribute(UGSAttributeSet::GetHealthAttribute()) - Before);
			UE_LOG(LogBanditBaller, Log, TEXT("[upgrade] %s: Leech +%.0f on %s -> Health %.0f -> %.0f"), *GetNameSafe(KillerState), HealthOnKill,
				Kill.bCrowd ? TEXT("crowd kills") : TEXT("kill"), Before, KillerASC->GetNumericAttribute(UGSAttributeSet::GetHealthAttribute()));
		}
	}

	// Drops before the broadcast: if this kill clears its round, the clear's vacuum includes them. Cash and XP per
	// enemy are flat (the same every round); only the combo multiplies them. No XP on the kill itself: it comes from
	// the orb, at pickup. Each pickup remembers the enemy's round, so its stats go to that round when collected.
	// A light cop's cash and XP go into piles (a pile within PileMergeRadius, else a new one; at the cap, the nearest).
	UGSCashPickupSubsystem* Pickups = GetWorld()->GetSubsystem<UGSCashPickupSubsystem>();
	if (Pickups)
	{
		Pickups->SetDropRound(Kill.Round);
	}
	if ((Kill.CashValue > 0 || Kill.XPValue > 0) && Pickups && CashSettings)
	{
		const UGSComboSettings* Combos = GetComboSettings();
		int32 Cash = FMath::RoundToInt(Kill.CashValue * ComboMultiplier);
		// Prompt 74, Sticky Fingers: the killer's KillCashMultiplier adds a share on top; its fractions carry to the next kill.
		const UAbilitySystemComponent* CashASC = KillerState ? KillerState->GetAbilitySystemComponent() : nullptr;
		const float KillCashMultiplier = CashASC ? CashASC->GetNumericAttribute(UGSAttributeSet::GetKillCashMultiplierAttribute()) : 1.f;
		if (Cash > 0 && KillCashMultiplier > 1.f)
		{
			Cash += KillerState->TakeKillCashBonus(Cash * (KillCashMultiplier - 1.f));
		}
		const int32 XP = (Combos && Combos->bApplyComboToXP) ? FMath::RoundToInt(Kill.XPValue * ComboMultiplier) : Kill.XPValue;
		if (ComboCount > 0 && !Kill.bCrowd)
		{
			UE_LOG(LogBanditBaller, Log, TEXT("[combo] %s: combo %d (x%.2f): cash $%d -> $%d, XP %d"), *GetNameSafe(KillerState), ComboCount,
				ComboMultiplier, Kill.CashValue, Cash, XP);
		}
		if (Kill.bCrowd)
		{
			const UGSCrowdSettings* Crowd = GetCrowdSettings();
			const float MergeRadius = Crowd ? Crowd->PileMergeRadius : 200.f;
			const float MaxScale = Crowd ? Crowd->MaxPileScale : 3.f;
			const float MergeHeight = Crowd ? Crowd->SameLevelHeight : 220.f; // Prompt 67b: a roof's piles stay on the roof
			if (Cash > 0)
			{
				Pickups->AddToPile(CashSettings, EGSPickupKind::Cash, Kill.Location, Cash, MergeRadius, Crowd ? Crowd->MaxCashPiles : 300, MaxScale, MergeHeight);
			}
			if (XP > 0)
			{
				Pickups->AddToPile(CashSettings, EGSPickupKind::XP, Kill.Location, XP, MergeRadius, Crowd ? Crowd->MaxXPPiles : 300, MaxScale, MergeHeight);
			}
		}
		else
		{
			if (Cash > 0)
			{
				Pickups->SpawnCashDrop(CashSettings, Kill.Location, Cash);
			}
			if (XP > 0)
			{
				Pickups->SpawnXPDrop(CashSettings, Kill.Location, XP);
			}
		}
		// Health orb: only enemies the player killed (shots, weapons, Powder Keg blasts). Light cops have their own chance.
		if (KillerState)
		{
			const UGSCrowdSettings* Crowd = GetCrowdSettings();
			RollHealthOrbDrop(Kill.Location, Kill.bCrowd ? (Crowd ? FMath::Clamp(Crowd->HealthOrbDropChance, 0.f, 1.f) : 0.f) : GetHealthOrbDropChance());
		}
	}
	// Prompt 63: some types always drop health orbs (the Heavy: one), on top of the roll, whoever killed them.
	for (int32 Orb = 0; Pickups && CashSettings && Orb < Kill.GuaranteedHealthOrbs; ++Orb)
	{
		if (Pickups->SpawnHealthDrop(CashSettings, Kill.Location))
		{
			if (UGSRunStats* OrbStats = GetRunStats())
			{
				OrbStats->RecordHealthOrbDropped(Pickups->GetDropRound());
			}
		}
	}
	if (Pickups)
	{
		Pickups->SetDropRound(0);
	}

	if (Kill.bCrowd)
	{
		OnCrowdKilled.Broadcast(Kill.Location, Kill.Killer, Kill.WaveRound);
	}
	else
	{
		OnEnemyKilled.Broadcast(Kill.Enemy, Kill.Killer);
	}

	// Powder Keg: an enemy the player killed may explode where it died (after the kill is fully counted).
	if (KillerState && Kill.bEnemy)
	{
		TriggerPowderKeg(Kill.Location, KillerState);
	}
}

float AGSGameMode::GetPowderKegChance(const AGSPlayerState* Player) const
{
	const UAbilitySystemComponent* ASC = Player ? Player->GetAbilitySystemComponent() : nullptr;
	const float Stacks = ASC ? ASC->GetNumericAttribute(UGSAttributeSet::GetPowderKegAttribute()) : 0.f;
	const UGSCombatSettings* Settings = GetCombatSettings() ? GetCombatSettings() : GetDefault<UGSCombatSettings>();
	return Settings->GetExplodeChance(Stacks);
}

bool AGSGameMode::RollPowderKegChance(const AGSPlayerState* Player)
{
	const float Chance = GetPowderKegChance(Player);
	if (Chance <= 0.f)
	{
		return false; // no stacks: no roll (the run stream is untouched)
	}
	return Chance >= 1.f || UGSRunRandom::RollChance(this, Chance); // 100%: no dice either
}

bool AGSGameMode::RollPowderKegDoubleSize(const AGSPlayerState* Player)
{
	const UAbilitySystemComponent* ASC = Player ? Player->GetAbilitySystemComponent() : nullptr;
	const float Stacks = ASC ? ASC->GetNumericAttribute(UGSAttributeSet::GetPowderKegAttribute()) : 0.f;
	const UGSCombatSettings* Settings = GetCombatSettings() ? GetCombatSettings() : GetDefault<UGSCombatSettings>();
	const float Chance = Settings->GetDoubleBlastChance(Stacks);
	return Chance > 0.f && (Chance >= 1.f || UGSRunRandom::RollChance(this, Chance)); // no dice below 100% or from 200%
}

void AGSGameMode::TriggerPowderKeg(const FVector& Location, const AGSPlayerState* Player)
{
	GSFrameProfile::FScope ProfileScope(GSFrameProfile::EBucket::PowderKeg); // Prompt 61i: gs.Crowd.Stats
	// Prompt 61g: a chain stops after MaxChainLinks blasts. A kill made by blast link N would set off link N + 1; past the
	// limit there is no roll at all (the run stream is untouched).
	const UGSCombatSettings* Settings = GetCombatSettings() ? GetCombatSettings() : GetDefault<UGSCombatSettings>();
	const int32 Link = PowderKegLinkApplying + 1;
	if (Link > FMath::Max(Settings->MaxChainLinks, 1))
	{
		return;
	}
	// Every kill rolls its own chance at the moment it dies (chain kills too, so the order of rolls follows the kills).
	if (!RollPowderKegChance(Player))
	{
		return;
	}
	if (PowderKegLinkApplying == 0)
	{
		ExplodePowderKeg(Location, Player, Link);
		return;
	}

	// Killed by a blast: explode a moment later, so a chain ripples outwards instead of happening in one frame.
	PendingPowderKegs.RemoveAll([this](const FTimerHandle& Handle) { return !GetWorldTimerManager().IsTimerActive(Handle); });
	FTimerHandle& Handle = PendingPowderKegs.AddDefaulted_GetRef();
	const TWeakObjectPtr<const AGSPlayerState> WeakPlayer(Player);
	GetWorldTimerManager().SetTimer(Handle, FTimerDelegate::CreateWeakLambda(this, [this, Location, WeakPlayer, Link]()
	{
		if (const AGSPlayerState* PlayerState = WeakPlayer.Get())
		{
			ExplodePowderKeg(Location, PlayerState, Link);
		}
	}), FMath::Max(Settings->ChainDelay, 0.001f), false);
}

int32 AGSGameMode::GetPendingPowderKegs() const
{
	int32 Count = 0;
	for (const FTimerHandle& Handle : PendingPowderKegs)
	{
		Count += GetWorldTimerManager().IsTimerActive(Handle) ? 1 : 0;
	}
	return Count;
}

int32 AGSGameMode::ExplodePowderKeg(const FVector& Location, const AGSPlayerState* Player, int32 Link)
{
	GSFrameProfile::FScope ProfileScope(GSFrameProfile::EBucket::PowderKeg); // Prompt 61i: gs.Crowd.Stats
	UAbilitySystemComponent* SourceASC = Player ? Player->GetAbilitySystemComponent() : nullptr;
	const float Stacks = SourceASC ? SourceASC->GetNumericAttribute(UGSAttributeSet::GetPowderKegAttribute()) : 0.f;
	if (Stacks <= 0)
	{
		return 0;
	}
	const UGSCombatSettings* Settings = GetCombatSettings() ? GetCombatSettings() : GetDefault<UGSCombatSettings>();
	// The same blast at every stack count (stacks only raise the chance); the player's Damage scales it. Past 100% the
	// rest of the chance is rolled per blast for a double-size one (twice the radius, the same damage). Below 100% there
	// is no roll, so the run stream is used as before; from 200% every blast is double size without dice.
	const bool bDouble = RollPowderKegDoubleSize(Player);
	// Prompt 75: x the player's Size too (the effect is drawn at the same scale).
	const float SizeMultiplier = (bDouble ? Settings->DoubleBlastRadiusMultiplier : 1.f) * GSCombat::GetSize(SourceASC);
	const float Radius = Settings->BlastRadius * SizeMultiplier;
	const float Damage = Settings->BlastDamage * SourceASC->GetNumericAttribute(UGSAttributeSet::GetDamageAttribute());
	++PowderKegBlasts;
	DoublePowderKegBlasts += bDouble ? 1 : 0;
	LastPowderKegRadius = Radius;

	// Every living enemy and light cop in the radius (no line of sight); players are never targets.
	TArray<FGSTarget> Targets;
	GSTargets::GatherInSphere(GetWorld(), Location, Radius, Targets);

	int32 Killed = 0;
	if (Settings->BlastDamageEffect && Damage > 0.f)
	{
		// Enemies this blast kills come back through the kill path as the player's kills; their own blasts are the next
		// link, after ChainDelay.
		TGuardValue<int32> ApplyingBlast(PowderKegLinkApplying, Link);
		GSTargets::FAreaHitScope Area(GetWorld(), Location); // one damage number for the light cops it hits
		for (const FGSTarget& Target : Targets)
		{
			FGSTargetHit Hit;
			Hit.SourceASC = SourceASC;
			Hit.DamageEffect = Settings->BlastDamageEffect;
			Hit.Amount = Damage; // blasts don't crit
			Hit.SourceTag = GSGameplayTags::Damage_Source_PowderKeg; // run stats by source
			GSTargets::DamageTarget(GetWorld(), Target, Hit);
			Killed += GSTargets::IsAlive(GetWorld(), Target) ? 0 : 1;
		}
	}
	else if (!Settings->BlastDamageEffect)
	{
		UE_LOG(LogBanditBaller, Warning, TEXT("[blast] DA_CombatSettings has no BlastDamageEffect; the Powder Keg blast did no damage."));
	}

	// Placeholder explosion (local: single-player). TODO(co-op): multicast the effect and sound.
	if (Settings->BlastEffect)
	{
		GSEffects::SpawnOneShot(GetWorld(), Settings->BlastEffect, Location, FRotator::ZeroRotator, FVector(SizeMultiplier)); // its size at scale 1 matches BlastRadius
	}
	if (Settings->BlastSound)
	{
		UGameplayStatics::PlaySoundAtLocation(GetWorld(), Settings->BlastSound, Location);
	}
	if (GSWeaponDebug::IsEnabled())
	{
		DrawDebugSphere(GetWorld(), Location, Radius, 16, FColor::Orange, false, GSWeaponDebug::DrawDuration);
	}

	UE_LOG(LogBanditBaller, Log, TEXT("[blast] Powder Keg x%g (%.1f%% chance per kill) at %s: link %d of %d, %sradius %.0f, damage %.0f, %d enemies hit, %d killed (blast %d this run)"),
		Stacks, Settings->GetRawExplodeChance(Stacks) * 100.f, *Location.ToCompactString(), Link, Settings->MaxChainLinks, bDouble ? TEXT("DOUBLE SIZE, ") : TEXT(""), Radius, Damage,
		Targets.Num(), Killed, PowderKegBlasts);
	return Targets.Num();
}

int32 AGSGameMode::AwardXP(AGSPlayerState* Player, float BaseXP, bool bApplyXPGain, int32 SourceRound)
{
	UGSProgressionComponent* Progression = Player ? Player->GetProgressionComponent() : nullptr;
	if (!Progression || BaseXP <= 0.f)
	{
		return 0;
	}
	float Gain = 1.f;
	if (bApplyXPGain)
	{
		const UAbilitySystemComponent* ASC = Player->GetAbilitySystemComponent();
		Gain = ASC ? FMath::Max(0.f, ASC->GetNumericAttribute(UGSAttributeSet::GetXPGainAttribute())) : 1.f;
	}
	const int32 Amount = FMath::RoundToInt(BaseXP * Gain);
	if (Amount <= 0)
	{
		return 0;
	}
	Progression->AddXP(Amount);
	if (UGSRunStats* Stats = GetRunStats())
	{
		Stats->AddXPEarned(Amount, SourceRound);
		Stats->RecordLevelReached(Progression->GetLevel());
	}
	return Amount;
}

bool AGSGameMode::ChooseUpgrade(AGSPlayerState* Player, int32 Index)
{
	UGSUpgradeComponent* Upgrades = Player ? Player->GetUpgradeComponent() : nullptr;
	return Upgrades && Upgrades->ChooseUpgrade(Index);
}

bool AGSGameMode::RerollUpgradeOffer(AGSPlayerState* Player)
{
	UGSUpgradeComponent* Upgrades = Player ? Player->GetUpgradeComponent() : nullptr;
	return Upgrades && Upgrades->RerollOffer();
}

bool AGSGameMode::BanishUpgradeCard(AGSPlayerState* Player, int32 Index)
{
	UGSUpgradeComponent* Upgrades = Player ? Player->GetUpgradeComponent() : nullptr;
	return Upgrades && Upgrades->BanishCard(Index);
}

void AGSGameMode::QueueUpgradeOfferForDebug(AGSPlayerState* Player)
{
	if (UGSUpgradeComponent* Upgrades = Player ? Player->GetUpgradeComponent() : nullptr)
	{
		Upgrades->QueueOffer(TEXT("debug"));
	}
}

void AGSGameMode::UpdateUpgradeChoicePause()
{
	bool bAnyOfferOpen = false;
	if (const AGSGameState* GS = GetGameState<AGSGameState>())
	{
		for (APlayerState* PS : GS->PlayerArray)
		{
			const AGSPlayerState* GSPS = Cast<AGSPlayerState>(PS);
			const UGSUpgradeComponent* Upgrades = GSPS ? GSPS->GetUpgradeComponent() : nullptr;
			bAnyOfferOpen |= Upgrades && Upgrades->HasOpenOffer();
		}
	}
	// Debug (gs.Debug.AutoPickUpgrades): take the open offers a frame later by a fixed policy (playtest reports).
	if (bAnyOfferOpen)
	{
		UGSDebugLibrary::ScheduleAutoPickUpgrades(this);
	}

	// TODO(co-op): M6 shows the other players who is choosing while the party is paused.
	// Prompt 79: an open slot machine screen pauses the game too (always).
	const bool bWantPause = (bPauseDuringUpgradeChoice && bAnyOfferOpen) || IsAnySlotMachineOpen() || IsAnyBlackjackTableOpen() || IsAnyBookieOpen() || IsAnyPokerScreenOpen(); // Prompt 85: a table too; 86: a bookie; 87: poker
	if (bWantPause == bPausedForUpgradeChoice)
	{
		return;
	}
	if (bWantPause)
	{
		bPausedForUpgradeChoice = UGameplayStatics::SetGamePaused(this, true);
	}
	else
	{
		UGameplayStatics::SetGamePaused(this, false);
		bPausedForUpgradeChoice = false;
	}
	UE_LOG(LogBanditBaller, Log, TEXT("[upgrade] Game %s for the upgrade choice%s."), bPausedForUpgradeChoice ? TEXT("paused") : TEXT("unpaused"),
		IsAnySlotMachineOpen() ? TEXT(" / a slot machine") : IsAnyBlackjackTableOpen() ? TEXT(" / a blackjack table") : IsAnyBookieOpen() ? TEXT(" / a bookie") : IsAnyPokerScreenOpen() ? TEXT(" / a poker screen") : TEXT(""));
}

void AGSGameMode::SetPlayerLevelForDebug(AGSPlayerState* Player, int32 Level)
{
	UGSProgressionComponent* Progression = Player ? Player->GetProgressionComponent() : nullptr;
	if (!Progression || !XPCurve)
	{
		UE_LOG(LogBanditBaller, Warning, TEXT("gs.XP.SetLevel: no progression component or no XPCurve on the GameMode."));
		return;
	}
	// No level cap. XP amounts are int32, so the one limit is the highest level whose total XP still fits in one.
	int32 Target = FMath::Max(Level, 1);
	if (XPCurve->GetTotalXPToReachLevel(Target) > MAX_int32)
	{
		int32 Low = 1, High = Target;
		while (Low < High)
		{
			const int32 Mid = Low + (High - Low + 1) / 2;
			if (XPCurve->GetTotalXPToReachLevel(Mid) <= MAX_int32)
			{
				Low = Mid;
			}
			else
			{
				High = Mid - 1;
			}
		}
		UE_LOG(LogBanditBaller, Warning, TEXT("gs.XP.SetLevel: level %d needs more XP than fits in an int32; using level %d."), Level, Low);
		Target = Low;
	}
	Progression->ResetProgression();
	const int64 Total = XPCurve->GetTotalXPToReachLevel(Target);
	if (Total > 0)
	{
		Progression->AddXP(static_cast<int32>(Total));
	}
	if (UGSRunStats* Stats = GetRunStats())
	{
		Stats->RecordLevelReached(Progression->GetLevel());
	}
}

void AGSGameMode::AwardCash(APlayerController* Player, int32 Amount, const FVector& Location, int32 SourceRound)
{
	if (!Player || Amount <= 0)
	{
		return;
	}
	// Prompt 77: a run's cash is the run's own (on the PlayerState); it reaches the profile when the run ends (BankRunCash).
	AGSPlayerState* PS = Player->GetPlayerState<AGSPlayerState>();
	if (!PS || !PS->AddRunCash(Amount, TEXT("Pickup")))
	{
		return;
	}
	if (UGSRunStats* Stats = GetRunStats())
	{
		Stats->AddCashEarned(Amount, SourceRound);
	}
	if (AGSPlayerController* PC = Cast<AGSPlayerController>(Player))
	{
		PC->ClientNotifyCashCollected(Location, Amount);
	}
}

int32 AGSGameMode::AwardXPPickup(APlayerController* Player, int32 BaseXP, const FVector& Location, int32 SourceRound)
{
	AGSPlayerState* PS = Player ? Player->GetPlayerState<AGSPlayerState>() : nullptr;
	if (!PS || BaseXP <= 0)
	{
		return 0;
	}
	// TODO(co-op): XP goes to whoever collects the orb (not shared with the party). The popup position reaches only
	// the local HUD; remote clients' "+N XP" falls back to above their pawn until M6 adds an RPC.
	if (AGSPlayerController* PC = Cast<AGSPlayerController>(Player))
	{
		PC->NotifyXPCollected(Location); // before AwardXP, so the popup pairs with this XP gain at once
	}
	return AwardXP(PS, static_cast<float>(BaseXP), true, SourceRound); // XPGain applies here; level-ups, rewards and offers follow
}

float AGSGameMode::GetHealthOrbDropChance() const
{
	if (HealthOrbDropChanceOverride >= 0.f)
	{
		return FMath::Clamp(HealthOrbDropChanceOverride, 0.f, 1.f);
	}
	return CashSettings ? FMath::Clamp(CashSettings->HealthOrbDropChance, 0.f, 1.f) : 0.f;
}

void AGSGameMode::RollHealthOrbDrop(const FVector& Location, float Chance)
{
	UGSCashPickupSubsystem* Pickups = GetWorld()->GetSubsystem<UGSCashPickupSubsystem>();
	if (!Pickups || !CashSettings || Chance <= 0.f)
	{
		return; // no dice: a 0 chance leaves the run stream untouched
	}
	if ((Chance >= 1.f || UGSRunRandom::RollChance(this, Chance)) && Pickups->SpawnHealthDrop(CashSettings, Location))
	{
		if (UGSRunStats* Stats = GetRunStats())
		{
			Stats->RecordHealthOrbDropped(Pickups->GetDropRound());
		}
	}
}

int32 AGSGameMode::SpawnHealthOrbsForDebug(APlayerController* Player, int32 Count)
{
	UGSCashPickupSubsystem* Pickups = GetWorld()->GetSubsystem<UGSCashPickupSubsystem>();
	const APawn* Pawn = Player ? Player->GetPawn() : nullptr;
	if (!Pickups || !CashSettings || !Pawn)
	{
		return 0;
	}
	int32 Dropped = 0;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		Dropped += Pickups->SpawnHealthDrop(CashSettings, Pawn->GetActorLocation()) ? 1 : 0;
	}
	return Dropped;
}

float AGSGameMode::AwardHealthPickup(APlayerController* Player, int32 HealAmount, const FVector& Location, int32 SourceRound)
{
	const AGSPlayerState* PS = Player ? Player->GetPlayerState<AGSPlayerState>() : nullptr;
	UAbilitySystemComponent* ASC = PS ? PS->GetAbilitySystemComponent() : nullptr;
	if (!ASC || HealAmount <= 0 || ASC->HasMatchingGameplayTag(GSGameplayTags::State_Dead))
	{
		return 0.f;
	}
	// TODO(co-op): the orb heals whoever collects it (not shared with the party). The popup reaches only the local HUD.
	const TSubclassOf<UGameplayEffect> HealEffect = (CashSettings && CashSettings->HealthOrbHealEffect)
		? CashSettings->HealthOrbHealEffect : TSubclassOf<UGameplayEffect>(UGSHealEffect::StaticClass());
	const float Before = ASC->GetNumericAttribute(UGSAttributeSet::GetHealthAttribute());
	FGameplayEffectSpecHandle Spec = ASC->MakeOutgoingSpec(HealEffect, 1.f, ASC->MakeEffectContext());
	if (!Spec.IsValid())
	{
		return 0.f;
	}
	Spec.Data->SetSetByCallerMagnitude(GSGameplayTags::Data_Heal, static_cast<float>(HealAmount));
	ASC->ApplyGameplayEffectSpecToSelf(*Spec.Data);
	const float Healed = FMath::Max(0.f, ASC->GetNumericAttribute(UGSAttributeSet::GetHealthAttribute()) - Before);

	if (UGSRunStats* Stats = GetRunStats())
	{
		Stats->RecordHealthOrbCollected(Healed, SourceRound);
		Stats->AddHealing(EGSHealSource::Orb, Healed); // Prompt 89: the run log
	}
	// Placeholder sound (local: single-player). TODO(co-op): play it on the collecting player's machine.
	if (CashSettings && CashSettings->HealthOrbSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, CashSettings->HealthOrbSound, Location);
	}
	if (AGSPlayerController* PC = Cast<AGSPlayerController>(Player))
	{
		PC->NotifyHealthCollected(Location, Healed);
	}
	UE_LOG(LogBanditBaller, Log, TEXT("[heal] %s: health orb +%d -> Health %.0f -> %.0f (healed %.0f)"), *GetNameSafe(PS), HealAmount, Before,
		ASC->GetNumericAttribute(UGSAttributeSet::GetHealthAttribute()), Healed);
	return Healed;
}

void AGSGameMode::HandleDamageApplied(AActor* Victim, AActor* DamageInstigator, float Amount, EGSDamageSource Source)
{
	if (Amount <= 0.f)
	{
		return;
	}
	UGSRunStats* Stats = GetRunStats();
	if (IsPlayerActor(Victim))
	{
		const AGSPlayerState* VictimState = GetGSPlayerStateOf(Victim);
		if (Stats)
		{
			// Prompt 89: by who dealt it, with the Health left (the run log).
			const UAbilitySystemComponent* VictimASC = VictimState ? VictimState->GetAbilitySystemComponent() : nullptr;
			Stats->AddDamageTakenFrom(Amount, DescribeDamageTakenSource(DamageInstigator),
				VictimASC ? VictimASC->GetNumericAttribute(UGSAttributeSet::GetHealthAttribute()) : -1.f);
		}
		// Health lost (blocked damage never gets here) can end the player's combo (bEndComboOnDamage).
		if (UGSComboComponent* Combo = VictimState ? VictimState->GetComboComponent() : nullptr)
		{
			Combo->HandleDamageTaken(Amount);
		}
		TriggerSpikedJacket(Victim, DamageInstigator); // Prompt 78: only hits that reached Health get here
		// Prompt 86: Untouchable hears every hit that reached Armor and Health (a shield or the dash's i-frames stop it before here).
		if (UGSBookieBetComponent* Bets = VictimState ? VictimState->GetBookieBetComponent() : nullptr)
		{
			Bets->NotifyDamageTaken(Amount);
		}
	}
	else if (Stats && IsPlayerActor(DamageInstigator))
	{
		Stats->AddDamageDealt(Amount, Source, GetEnemyStatsRound(Victim)); // by source and by the enemy's round
	}
}

void AGSGameMode::TriggerSpikedJacket(AActor* PlayerActor, AActor* Attacker)
{
	const AGSPlayerState* PS = GetGSPlayerStateOf(PlayerActor);
	UAbilitySystemComponent* ASC = PS ? PS->GetAbilitySystemComponent() : nullptr;
	const float PerHit = ASC ? ASC->GetNumericAttribute(UGSAttributeSet::GetSpikedJacketAttribute()) : 0.f;
	if (PerHit <= 0.f)
	{
		return;
	}
	// Who landed the hit: a light guard's touch (the crowd names it while it applies the touch), else a full enemy (the
	// instigator, or the enemy that owns the shot or grenade that hit).
	FGSTarget Target;
	UGSCrowdSubsystem* Crowd = UGSCrowdSubsystem::Get(this);
	if (Crowd && Crowd->GetTouchHitCopId() != INDEX_NONE)
	{
		Target = FGSTarget::FromCrowd(Crowd->GetTouchHitCopId());
	}
	else
	{
		AActor* Candidate = Attacker;
		for (int32 Hop = 0; Candidate && Hop < 3 && !Cast<AGSEnemyCharacter>(Candidate); ++Hop)
		{
			Candidate = Candidate->GetInstigator() ? Candidate->GetInstigator() : Candidate->GetOwner();
		}
		Target = FGSTarget::FromEnemy(Cast<AGSEnemyCharacter>(Candidate));
	}
	if (!Target.IsSet() || !GSTargets::IsAlive(GetWorld(), Target))
	{
		return;
	}
	FGSTargetHit Hit;
	Hit.SourceASC = ASC; // the player's: its kills are the player's (cash, XP orb, combo)
	Hit.DamageEffect = GetCombatSettings() ? GetCombatSettings()->BlastDamageEffect : nullptr; // GE_Damage (as Powder Keg's blast)
	if (!Hit.DamageEffect && !Target.IsCrowd())
	{
		return;
	}
	Hit.Amount = PerHit * FMath::Max(ASC->GetNumericAttribute(UGSAttributeSet::GetDamageAttribute()), 0.f); // no crit
	Hit.SourceTag = GSGameplayTags::Damage_Source_SpikedJacket;
	GSTargets::DamageTarget(GetWorld(), Target, Hit);
	++SpikedJacketHits;
	UE_LOG(LogBanditBaller, Verbose, TEXT("[item] Spiked Jacket: %s took %.1f"), *GSTargets::Describe(Target), Hit.Amount);
}

FString AGSGameMode::DescribeDamageTakenSource(AActor* DamageInstigator) const
{
	// A light guard's touch: the crowd names the guard while it applies the hit (the player's own ASC applies it).
	if (const UGSCrowdSubsystem* Crowd = UGSCrowdSubsystem::Get(this); Crowd && Crowd->GetTouchHitCopId() != INDEX_NONE)
	{
		return TEXT("crowd touch");
	}
	// A special: the instigator, or the enemy that owns the shot or grenade that hit (as Spiked Jacket finds it).
	AActor* Candidate = DamageInstigator;
	for (int32 Hop = 0; Candidate && Hop < 3 && !Cast<AGSEnemyCharacter>(Candidate); ++Hop)
	{
		Candidate = Candidate->GetInstigator() ? Candidate->GetInstigator() : Candidate->GetOwner();
	}
	if (const AGSEnemyCharacter* Enemy = Cast<AGSEnemyCharacter>(Candidate))
	{
		const UGSEnemyData* Data = Enemy->GetEnemyData();
		const FString Name = Data ? Data->DisplayName.ToString() : FString();
		return Name.IsEmpty() ? GetEnemyTypeName(Enemy).ToString() : Name;
	}
	return TEXT("other");
}

void AGSGameMode::HandlePlayerHitBlocked(AActor* Victim)
{
	if (UGSRunStats* Stats = IsPlayerActor(Victim) ? GetRunStats() : nullptr)
	{
		Stats->RecordShieldBlock();
	}
}

void AGSGameMode::RecordHeal(EGSHealSource Source, float Amount)
{
	if (UGSRunStats* Stats = Amount > 0.f ? GetRunStats() : nullptr)
	{
		Stats->AddHealing(Source, Amount);
	}
}

FGSKillSourceScope::FGSKillSourceScope(const UWorld* World, EGSDamageSource Source)
{
	if (AGSGameMode* Mode = World ? World->GetAuthGameMode<AGSGameMode>() : nullptr)
	{
		GameMode = Mode;
		Previous = Mode->GetKillSource();
		Mode->SetKillSource(Source);
	}
}

FGSKillSourceScope::~FGSKillSourceScope()
{
	if (AGSGameMode* Mode = GameMode.Get())
	{
		Mode->SetKillSource(Previous);
	}
}

const UGSComboSettings* AGSGameMode::GetComboSettings() const
{
	return ComboSettingsOverride ? ComboSettingsOverride.Get() : ComboSettings.Get();
}

const UGSRoundClearSettings* AGSGameMode::GetRoundClearSettings() const
{
	return RoundClearSettingsOverride ? RoundClearSettingsOverride.Get() : RoundClearSettings.Get();
}

void AGSGameMode::PayRoundClearBonus(int32 RoundNumber)
{
	const AGSGameState* GS = GetGameState<AGSGameState>();
	UGSRunStats* Stats = GetRunStats();
	const UGSRoundClearSettings* Settings = GetRoundClearSettings();
	const FGSRoundStats* Round = Stats ? Stats->FindRound(RoundNumber) : nullptr;
	if (!GS || !Stats || !Round)
	{
		return;
	}
	if (!Settings)
	{
		UE_LOG(LogBanditBaller, Warning, TEXT("[cash] %s has no RoundClearSettings; no round-clear bonus."), *GetName());
		return;
	}

	// The same amounts every round (flat economy): nothing here depends on the round number.  Each round is judged on its own: its start to its clear, the damage taken while it
	// was open (a hit while two rounds overlap counts for both).
	FGSRoundClearPayout Payout;
	Payout.Round = RoundNumber;
	Payout.ClearTime = Round->CombatStartTime >= 0.0 ? static_cast<float>(GS->GetServerWorldTimeSeconds() - Round->CombatStartTime) : 0.f;
	Payout.FastClearTime = GetRoundSettings().RoundTimeLimit; // Prompt 61h: cleared within its time limit
	Payout.bNoDamage = Round->DamageTaken <= 0.f;
	Payout.bFastClear = Payout.ClearTime <= Payout.FastClearTime;
	Payout.BaseBonus = Settings->BaseBonus;
	Payout.NoDamageBonus = Payout.bNoDamage ? Settings->NoDamageBonus : 0;
	Payout.FastClearBonus = Payout.bFastClear ? Settings->FastClearBonus : 0;
	const float DamageTaken = Round->DamageTaken;

	// Prompt 77: the bonus goes to run cash, every player's (single player: the one). TODO(co-op): one party-wide payout.
	const int32 Total = Payout.GetTotal();
	if (Total > 0)
	{
		for (APlayerState* PlayerState : GS->PlayerArray)
		{
			if (AGSPlayerState* PS = Cast<AGSPlayerState>(PlayerState))
			{
				PS->AddRunCash(Total, TEXT("RoundClear"));
			}
		}
	}
	Stats->RecordRoundClearPayout(Payout);
	UE_LOG(LogBanditBaller, Log, TEXT("[cash] Round %d clear bonus: $%d (base %d, no damage %d, fast clear %d; cleared in %.1f s of %.1f s, %.0f damage taken)"),
		Payout.Round, Total, Payout.BaseBonus, Payout.NoDamageBonus, Payout.FastClearBonus, Payout.ClearTime, Payout.FastClearTime, DamageTaken);
}

void AGSGameMode::LogRoundSummary(int32 RoundNumber, const TCHAR* Ending) const
{
	const AGSGameState* GS = GetGameState<AGSGameState>();
	const UGSRunStats* Stats = GetRunStats();
	const FGSRoundStats* Round = Stats ? Stats->FindRound(RoundNumber) : nullptr;
	if (!GS || !Round)
	{
		return;
	}
	const FGSRoundClearPayout& Payout = Round->Payout;
	const bool bPaid = Payout.Round == Round->Round && Round->Round > 0;
	const float Time = bPaid ? Payout.ClearTime
		: (Round->CombatStartTime >= 0.0 ? static_cast<float>(GS->GetServerWorldTimeSeconds() - Round->CombatStartTime) : 0.f);
	const FGSRoundWave* Wave = WaveDirector ? WaveDirector->FindRoundWave(RoundNumber) : nullptr;
	UE_LOG(LogBanditBaller, Log, TEXT("[round] Round %d %s: %.1f s from its start, wave %d, %d kills, $%d collected + $%d bonus, %d XP, %.0f damage taken, level %d, fallback spawns %d, health orbs %d dropped / %d collected / %.0f healed, damage dealt: %s"),
		Round->Round, Ending, Time, Round->WaveEnemies, Round->Kills, Round->CashCollected, bPaid ? Payout.GetTotal() : 0, Round->XPEarned, Round->DamageTaken,
		Stats->GetLevelReached(), Wave ? Wave->FallbackSpawns : (WaveDirector ? WaveDirector->GetFallbackSpawns() : 0), Round->HealthOrbsDropped,
		Round->HealthOrbsCollected, Round->HealthHealedByOrbs, *Stats->DescribeDamageBySource(Round->DamageBySource));
}

UGSRunStats* AGSGameMode::GetRunStats() const
{
	const AGSGameState* GS = GetGameState<AGSGameState>();
	return GS ? GS->GetRunStats() : nullptr;
}

// ---------------------------------------------------------------------------
// Run seed
// ---------------------------------------------------------------------------

int32 AGSGameMode::MakeRandomSeed()
{
	const uint64 Mixed = FPlatformTime::Cycles64() ^ static_cast<uint64>(FDateTime::Now().GetTicks());
	const int32 Seed = static_cast<int32>(GetTypeHash(Mixed) & 0x7FFFFFFF);
	return Seed != 0 ? Seed : 1;
}

int32 AGSGameMode::BankRunCash(AGSPlayerState* PlayerState, const TCHAR* Why, bool bAlwaysSave)
{
	if (!PlayerState)
	{
		return 0;
	}
	const bool bAlreadyBanked = PlayerState->IsRunCashBanked();
	const int32 Amount = PlayerState->TakeRunCashForBank();
	if (bAlreadyBanked)
	{
		return 0;
	}
	UGSProfileSubsystem* Profile = UGSProfileSubsystem::Get(this);
	const APlayerController* PC = Cast<APlayerController>(PlayerState->GetOwner());
	if (PC && !PC->IsLocalController())
	{
		// TODO(co-op): the host's save holds every player's cash (decided design); remote players' run cash is lost today.
		if (!bWarnedRemoteCash)
		{
			bWarnedRemoteCash = true;
			UE_LOG(LogBanditBaller, Warning, TEXT("[cash] %s's run cash ($%d) isn't banked: remote players aren't credited yet (co-op TODO)."), *GetNameSafe(PlayerState), Amount);
		}
		return 0;
	}
	if (Profile && Amount > 0)
	{
		Profile->AddCash(Amount, TEXT("RunBank"));
	}
	if (UGSRunStats* Stats = GetRunStats())
	{
		Stats->RecordCashBanked(Amount);
	}
	if (Profile && (Amount > 0 || bAlwaysSave))
	{
		Profile->Save(Why);
	}
	if (Amount > 0 || bAlwaysSave)
	{
		UE_LOG(LogBanditBaller, Log, TEXT("[cash] %s: banked $%d of run cash (%s) -> bank $%d"), *GetNameSafe(PlayerState), Amount, Why, Profile ? Profile->GetCash() : 0);
	}
	else
	{
		UE_LOG(LogBanditBaller, Verbose, TEXT("[cash] %s: no run cash to bank (%s)"), *GetNameSafe(PlayerState), Why);
	}
	return Amount;
}

void AGSGameMode::BankAllRunCash(const TCHAR* Why, bool bAlwaysSave)
{
	// The players by actor, not the GameState's PlayerArray: this also runs while the world ends (EndPlay).
	for (TActorIterator<AGSPlayerState> It(GetWorld()); It; ++It)
	{
		BankRunCash(*It, Why, bAlwaysSave);
	}
}

void AGSGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	BankAllRunCash(TEXT("LeftRun")); // nothing if the run's cash was banked already (death)
	// Prompt 89: the run log of a run left without dying (the hub, quitting, the end of PIE); a death wrote it already.
	if (!bRunLogFinal && RunSeed != 0)
	{
		const AGSGameState* GS = GetGameState<AGSGameState>();
		if (UGSRunStats* Stats = GS ? GetRunStats() : nullptr)
		{
			Stats->EndRun(GS->GetServerWorldTimeSeconds());
		}
		const TCHAR* How = EndPlayReason == EEndPlayReason::LevelTransition ? TEXT("left the run for the hub")
			: EndPlayReason == EEndPlayReason::EndPlayInEditor ? TEXT("play in the editor stopped")
			: EndPlayReason == EEndPlayReason::Quit ? TEXT("the game quit") : TEXT("the world ended");
		WriteRunLog(FString::Printf(TEXT("%s in round %d"), How, GS ? GS->GetRoundNumber() : 0), true);
	}
	GetWorldTimerManager().ClearTimer(RunLogTimer);
	Super::EndPlay(EndPlayReason);
}

void AGSGameMode::StartRun(int32 Seed, const TCHAR* Source)
{
	// Prompt 89: a run restarted in place (gs.Run.Seed) ends the old one: its log is written first.
	if (RunSeed != 0 && !bRunLogFinal)
	{
		const AGSGameState* OldGS = GetGameState<AGSGameState>();
		WriteRunLog(FString::Printf(TEXT("restarted in round %d (gs.Run.Seed)"), OldGS ? OldGS->GetRoundNumber() : 0), true);
	}
	// Prompt 77: a run restarted in place (gs.Run.Seed) ends the old one: its run cash goes to the bank first.
	BankAllRunCash(TEXT("RunRestart"));
	PendingRoundLogs.Reset(); // the last run's waiting lines (its stats are about to reset)
	RunSeed = Seed;
	RunStream.Initialize(Seed);

	// Prompt 89: this run's log file (named by the local start time and the seed).
	RunStartedAt = FDateTime::Now();
	RunLogPath = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("RunLogs"), GIsAutomationTesting ? TEXT("Tests") : TEXT(""),
		FString::Printf(TEXT("RunLog_%s_seed%d.txt"), *RunStartedAt.ToString(TEXT("%Y-%m-%d_%H-%M-%S")), Seed));
	RunLogPath = FPaths::ConvertRelativePathToFull(RunLogPath);
	FPaths::NormalizeFilename(RunLogPath);
	bRunLogFinal = false;
	NextRunLogSampleAt = 30.f;
	LastSampleKills = 0;
	LastSampleDamageDealt = 0.f;
	LastSampleDamageTaken = 0.f;

	// Chain blasts from the last run don't carry into this one.
	for (FTimerHandle& Handle : PendingPowderKegs)
	{
		GetWorldTimerManager().ClearTimer(Handle);
	}
	PendingPowderKegs.Reset();
	PowderKegBlasts = 0;
	DoublePowderKegBlasts = 0;
	LastPowderKegRadius = 0.f;

	// A fresh run starts with no cash on the ground and no Floating Gun shots in flight.
	if (UGSCashPickupSubsystem* Cash = GetWorld()->GetSubsystem<UGSCashPickupSubsystem>())
	{
		Cash->ReleaseAll();
	}
	if (UGSProjectileSubsystem* Projectiles = GetWorld()->GetSubsystem<UGSProjectileSubsystem>())
	{
		Projectiles->ReleaseAll();
	}
	if (UGSThrownSubsystem* Thrown = GetWorld()->GetSubsystem<UGSThrownSubsystem>())
	{
		Thrown->ReleaseAll(); // Dynamite sticks in the air
	}

	if (AGSGameState* GS = GetGameState<AGSGameState>())
	{
		GS->SetRunSeed(Seed);
		if (UGSRunStats* Stats = GS->GetRunStats())
		{
			Stats->ResetStats(GS->GetServerWorldTimeSeconds());
		}
		// Levels, upgrades and combos are per run.
		for (APlayerState* PS : GS->PlayerArray)
		{
			const AGSPlayerState* GSPS = Cast<AGSPlayerState>(PS);
			if (UGSProgressionComponent* Progression = GSPS ? GSPS->GetProgressionComponent() : nullptr)
			{
				Progression->ResetProgression();
			}
			if (UGSUpgradeComponent* Upgrades = GSPS ? GSPS->GetUpgradeComponent() : nullptr)
			{
				Upgrades->ResetUpgrades();
			}
			if (UGSItemComponent* Items = GSPS ? GSPS->GetItemComponent() : nullptr)
			{
				Items->ResetItems(); // Prompt 78: items are per run too
			}
			if (UGSComboComponent* Combo = GSPS ? GSPS->GetComboComponent() : nullptr)
			{
				Combo->EndCombo(EGSComboEndReason::Reset);
			}
			if (UGSShieldComponent* Shields = GSPS ? GSPS->GetShieldComponent() : nullptr)
			{
				Shields->ResetShields(); // after the upgrades reset: no shields left, no recharges running
			}
			if (UGSSecondWindComponent* SecondWind = GSPS ? GSPS->GetSecondWindComponent() : nullptr)
			{
				SecondWind->ResetSecondWind();
			}
			if (AGSPlayerState* MutablePS = Cast<AGSPlayerState>(PS))
			{
				MutablePS->ResetCrowdLeech();
				MutablePS->ResetKillCashCarry();
				MutablePS->ResetRunCash();
				if (UGSBookieBetComponent* Bets = MutablePS->GetBookieBetComponent())
				{
					Bets->DropBet(); // Prompt 86: a running bet doesn't outlive its run
				}
				if (UGSPokerHandComponent* Poker = MutablePS->GetPokerHandComponent())
				{
					Poker->ResetForRun(); // Prompt 87: a new run starts with an empty hand
				}
			}
		}
	}
	// Prompt 79: this run's slot machines (first rolls on the fresh stream, so the same seed gives the same five), placed
	// before the crowd's grid is built.
	PlaceSlotMachines();
	// Prompt 85: this run's blackjack tables, on Diamonds spots the machines left free (the stream's next rolls).
	PlaceBlackjackTables();
	// Prompt 86: this run's bookies, on Clubs spots the machines and tables left free.
	PlaceBookies();
	// Prompt 87: the poker hand's hand-in places (Hearts) and the first deal of cards, on the spots left free.
	PlacePokerHandIns();
	DealPokerCards();
	// Prompt 88: the roulette plaza's bet on the map's wheel (rolls nothing at placing).
	PlaceRouletteWheel();
	// The light cops don't outlive a run (Prompt 61g); the crowd's grid is built now (Prompt 61h: not in the frame round 1
	// starts, ~130 ms in the town).
	if (UGSCrowdSubsystem* Crowd = UGSCrowdSubsystem::Get(this))
	{
		Crowd->ClearCrowd();
		Crowd->PrepareForRun(GetCrowdSettings());
	}
	UE_LOG(LogBanditBaller, Log, TEXT("Run started: seed %d (%s). Replay with -GSSeed=%d or gs.Run.Seed %d"), Seed, Source, Seed, Seed);
}

void AGSGameMode::RestartRunWithSeed(int32 Seed)
{
	StartRun(Seed, TEXT("gs.Run.Seed"));
	SetRound(1);
}

void AGSGameMode::HandlePlayerDeath(APawn* Player, AActor* Killer)
{
	UE_LOG(LogBanditBaller, Log, TEXT("Player %s died (killer: %s)"), *GetNameSafe(Player), *GetNameSafe(Killer));
	OnPlayerDied.Broadcast(Player, Killer);

	// The run is over. TODO(co-op): only once the whole party is dead (M6, with revives).
	AGSGameState* GS = GetGameState<AGSGameState>();
	// Prompt 89: the run log's end: who stood within 5 m, which rounds were open and how each open round ended.
	if (UGSRunStats* DeathStats = (GS && GS->GetRoundPhase() != EGSRoundPhase::GameOver) ? GetRunStats() : nullptr)
	{
		const FVector Where = Player ? Player->GetActorLocation() : FVector::ZeroVector;
		TArray<FGSTarget> Near;
		GSTargets::GatherInSphere(GetWorld(), Where, 500.f, Near);
		const int32 GuardsNear = Near.FilterByPredicate([](const FGSTarget& Target) { return Target.IsCrowd(); }).Num();
		FString Open;
		float Health = 0.f, MaxHealth = 0.f;
		int32 Level = 0, RunCash = 0;
		GetRunLogPlayerState(Health, MaxHealth, Level, RunCash);
		for (const int32 Round : DeathStats->GetOpenRounds())
		{
			Open += FString::Printf(TEXT("%s%d"), Open.IsEmpty() ? TEXT("") : TEXT(", "), Round);
			DeathStats->RecordRoundEnd(Round, 0.f, Level, RunCash);
		}
		DeathStats->RecordDeath(GuardsNear, Near.Num() - GuardsNear, Open.IsEmpty() ? FString(TEXT("none")) : Open);
	}
	if (GS && GS->GetRoundPhase() != EGSRoundPhase::GameOver)
	{
		// Stops the waves and the phase timers: nothing more spawns and no round clears (or pays its bonus) after this.
		SetPhase(EGSRoundPhase::GameOver);
	}
	// No upgrade picks after the run: close open offers (which lifts their pause; the return to the hub runs on a world
	// timer) before the summary takes input. GameOver also refuses new offers (UGSUpgradeComponent::QueueOffer).
	if (GS)
	{
		for (APlayerState* PS : GS->PlayerArray)
		{
			const AGSPlayerState* GSPS = Cast<AGSPlayerState>(PS);
			if (UGSUpgradeComponent* Upgrades = GSPS ? GSPS->GetUpgradeComponent() : nullptr)
			{
				Upgrades->DropOffers(TEXT("run over"));
			}
			if (AGSPlayerState* MutablePS = Cast<AGSPlayerState>(PS))
			{
				CloseSlotMachine(MutablePS); // Prompt 79: no spins after the run
				CloseBlackjackTable(MutablePS, true); // Prompt 85: nor deals
				CloseBookie(MutablePS); // Prompt 86
				ClosePokerScreen(MutablePS); // Prompt 87
				if (UGSBookieBetComponent* Bets = MutablePS->GetBookieBetComponent())
				{
					Bets->EndBet(false, TEXT("died")); // dying loses the bet
				}
			}
		}
	}
	UGSRunStats* Stats = GetRunStats();
	if (Stats && GS)
	{
		Stats->EndRun(GS->GetServerWorldTimeSeconds()); // freezes the run time for the summary
	}

	// Run end: the run cash left goes into the bank, once, and the profile saves (Prompt 77).
	// TODO(co-op): bank each player when the party's run ends.
	BankAllRunCash(TEXT("RunEnd"), /*bAlwaysSave*/ true);
	if (Stats && GS)
	{
		UE_LOG(LogBanditBaller, Log, TEXT("Run over in round %d (seed %d): %d rounds cleared, level %d, %d kills, best combo %d, $%d earned, %.1f s; damage dealt %.0f (%s); health orbs %d dropped / %d collected / %.0f healed."),
			GS->GetRoundNumber(), GS->GetRunSeed(), Stats->GetRoundsCleared(), Stats->GetLevelReached(), Stats->GetTotalKills(), Stats->GetBestCombo(),
			Stats->GetCashEarned(), Stats->GetRunTime(), Stats->GetDamageDealt(), *Stats->DescribeDamageBySource(Stats->GetDamageDealtBySourceArray()),
			Stats->GetHealthOrbsDropped(), Stats->GetHealthOrbsCollected(), Stats->GetHealthHealedByOrbs());
	}

	if (AGSPlayerController* PC = Player ? Cast<AGSPlayerController>(Player->GetController()) : nullptr)
	{
		PC->ClientShowRunSummary(RunSummaryWidgetClass);
	}

	// Prompt 89: the run log, a frame later: the death happens inside the killing hit, which is counted after it.
	TWeakObjectPtr<AGSGameMode> WeakThis(this);
	FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([WeakThis](float) -> bool
	{
		if (AGSGameMode* Mode = WeakThis.Get())
		{
			Mode->WriteDeathRunLog();
		}
		return false;
	}));
}

void AGSGameMode::WriteDeathRunLog()
{
	if (bRunLogFinal)
	{
		return;
	}
	const AGSGameState* GS = GetGameState<AGSGameState>();
	const UGSRunStats* Stats = GetRunStats();
	WriteRunLog(FString::Printf(TEXT("died in round %d at %s run time"), GS ? GS->GetRoundNumber() : 0,
		Stats ? *FString::Printf(TEXT("%d:%02d"), FMath::FloorToInt(Stats->GetRunTime() / 60.f), FMath::FloorToInt(FMath::Fmod(Stats->GetRunTime(), 60.f))) : TEXT("?")), true);
}

bool AGSGameMode::RequestReturnToHub(AController* Requester)
{
	// Only a dead player may leave the run. TODO(co-op): "all players dead" instead (M6).
	const APawn* Pawn = Requester ? Requester->GetPawn() : nullptr;
	const UGSHealthComponent* Health = UGSHealthComponent::FindHealthComponent(Pawn);
	if (bReturningToHub || !Health || !Health->IsDead())
	{
		return false;
	}
	bReturningToHub = true;

	// The run is over: back to the hub (the market), where the next run starts from the portal. Nothing from the run
	// carries over (the next run rebuilds the town); the cash is in the profile, saved at death.
	UE_LOG(LogBanditBaller, Log, TEXT("Run over: %s returns to the hub (fade %.2f s)."), *GetNameSafe(Requester), ReturnToHubFadeTime);
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		if (APlayerController* PC = It->Get())
		{
			PC->ClientSetCameraFade(true, FColor::Black, FVector2D(0.f, 1.f), ReturnToHubFadeTime, /*bFadeAudio*/ true, /*bHoldWhenFinished*/ true);
		}
	}
	if (ReturnToHubFadeTime > 0.f)
	{
		GetWorldTimerManager().SetTimer(ReturnToHubTimer, this, &AGSGameMode::FinishReturnToHub, ReturnToHubFadeTime, false);
	}
	else
	{
		FinishReturnToHub();
	}
	return true;
}

void AGSGameMode::FinishReturnToHub()
{
	if (!OpenHubMap())
	{
		GetWorld()->ServerTravel(TEXT("?Restart")); // no HubMap set: at least start over in this map
	}
}

// ---------------------------------------------------------------------------
// Map travel
// ---------------------------------------------------------------------------

bool AGSGameMode::OpenHubMap()
{
	if (HubMap.IsNull())
	{
		UE_LOG(LogBanditBaller, Error, TEXT("%s has no HubMap; can't leave for the hub."), *GetName());
		return false;
	}
	// Single-player: the new map rebuilds everything; only the profile (GameInstance) carries over.
	// TODO(co-op): ServerTravel so the whole party goes together (M6).
	BankAllRunCash(TEXT("LeftRun")); // leaving the run (gs.Market.Teleport): what is left is banked; nothing after a death
	UE_LOG(LogBanditBaller, Log, TEXT("Opening the hub map %s."), *HubMap.ToSoftObjectPath().GetLongPackageName());
	UGameplayStatics::OpenLevelBySoftObjectPtr(this, HubMap);
	return true;
}

// ---------------------------------------------------------------------------
// Round loop
// ---------------------------------------------------------------------------

namespace
{
	FString PhaseName(EGSRoundPhase Phase)
	{
		return StaticEnum<EGSRoundPhase>()->GetNameStringByValue(static_cast<int64>(Phase));
	}
}

void AGSGameMode::StartPlay()
{
	Super::StartPlay();

	// Prompt 74: Regen heals on a world timer (it pauses with the game; only the run map has this GameMode).
	const UGSCombatSettings* RegenSettings = GetCombatSettings();
	const float RegenInterval = RegenSettings ? RegenSettings->RegenInterval : 0.5f;
	GetWorldTimerManager().SetTimer(RegenTimer, this, &AGSGameMode::TickRegen, FMath::Max(RegenInterval, 0.05f), /*bLoop*/ true);
	// Prompt 89: the run log's sampler (game time: it pauses with the game).
	GetWorldTimerManager().SetTimer(RunLogTimer, this, &AGSGameMode::TickRunLog, 0.5f, /*bLoop*/ true);

	if (!RoundSettings)
	{
		UE_LOG(LogBanditBaller, Warning, TEXT("%s has no RoundSettings; using UGSRoundSettings defaults."), *GetName());
	}

	// A run starts when the town map loads. Seed: ?GSSeed=N from the hub's portal (gs.Run.Seed there), else -GSSeed=N
	// on the command line, else random. Logged so any run can be replayed.
	const int32 UrlSeed = FCString::Atoi(*UGameplayStatics::ParseOption(OptionsString, RunSeedOption));
	int32 Seed = 0;
	if (UrlSeed > 0)
	{
		StartRun(UrlSeed, TEXT("hub gs.Run.Seed"));
	}
	else if (FParse::Value(FCommandLine::Get(), TEXT("GSSeed="), Seed))
	{
		StartRun(Seed, TEXT("-GSSeed"));
	}
	else
	{
		StartRun(MakeRandomSeed(), TEXT("random"));
	}

	WaveDirector->OnRoundCleared.AddUObject(this, &AGSGameMode::HandleRoundCleared);
	WaveDirector->OnRollOverReady.AddUObject(this, &AGSGameMode::HandleRollOverReady);

	// Clients describe level-up rewards from this (HUD banner).
	if (AGSGameState* GS = GetGameState<AGSGameState>())
	{
		GS->SetLevelRewards(LevelRewards);
	}

	if (bAutoStartRounds)
	{
		StartNextRound();
	}
}

const UGSRoundSettings& AGSGameMode::GetRoundSettings() const
{
	if (RoundSettingsOverride)
	{
		return *RoundSettingsOverride;
	}
	return RoundSettings ? *RoundSettings : *GetDefault<UGSRoundSettings>();
}

bool AGSGameMode::IsBreatherRound(int32 Round) const
{
	return GetRoundSettings().IsBreatherRound(Round);
}

float AGSGameMode::GetPhaseDuration(EGSRoundPhase Phase) const
{
	const UGSRoundSettings& Settings = GetRoundSettings();
	switch (Phase)
	{
	case EGSRoundPhase::PreRound: return Settings.PreRoundDuration;
	case EGSRoundPhase::Breather: return Settings.BreatherDuration;
	default:                      return 0.f; // WaitingToStart, Combat (runs until its rounds are cleared), GameOver
	}
}

bool AGSGameMode::IsClearSavePending() const
{
	return GetWorldTimerManager().IsTimerActive(ClearSaveTimer);
}

void AGSGameMode::SetPhase(EGSRoundPhase NewPhase)
{
	AGSGameState* GS = GetGameState<AGSGameState>();
	if (!GS)
	{
		UE_LOG(LogBanditBaller, Error, TEXT("SetPhase(%s): no AGSGameState."), *PhaseName(NewPhase));
		return;
	}

	GetWorldTimerManager().ClearTimer(PhaseTimer);
	const EGSRoundPhase OldPhase = GS->GetRoundPhase();

	// A death ends every open round without a clear: one "[round] ... died" line each.
	UGSRunStats* Stats = GetRunStats();
	if (NewPhase == EGSRoundPhase::GameOver && OldPhase != EGSRoundPhase::GameOver && Stats)
	{
		FlushPendingRoundLogs(); // rounds cleared just before the death
		for (const int32 Open : Stats->GetOpenRounds())
		{
			LogRoundSummary(Open, TEXT("died"));
		}
	}
	const float Duration = GetPhaseDuration(NewPhase);
	const double EndTime = Duration > 0.f ? GS->GetServerWorldTimeSeconds() + Duration : 0.0;

	UE_LOG(LogBanditBaller, Log, TEXT("Round %d: %s -> %s (%s) at t=%.2fs"), GS->GetRoundNumber(), *PhaseName(OldPhase), *PhaseName(NewPhase),
		Duration > 0.f ? *FString::Printf(TEXT("%.1f s"), Duration) : TEXT("untimed"), GetWorld()->GetTimeSeconds());

	GS->SetRoundPhase(NewPhase, EndTime);
	GS->SetEnemyRoundMultipliers(GetEnemyHealthMultiplier(GS->GetRoundNumber()), GetEnemyDamageMultiplier(GS->GetRoundNumber()));

	// Round 1's record opens with its countdown (damage taken during it counts for round 1, as before).
	if (NewPhase == EGSRoundPhase::PreRound && Stats)
	{
		Stats->BeginRound(GS->GetRoundNumber());
	}
	if (Duration > 0.f)
	{
		GetWorldTimerManager().SetTimer(PhaseTimer, this, &AGSGameMode::HandlePhaseTimerExpired, Duration, false);
		if (bRoundTimerPaused)
		{
			GetWorldTimerManager().PauseTimer(PhaseTimer);
		}
	}
	// The breather: nothing spawns (the open rounds keep their queues; their leftovers stay and chase).
	WaveDirector->SetSpawningPaused(NewPhase == EGSRoundPhase::Breather);

	// GameOver (the player died) stops spawning and cancels telegraphs but leaves the living enemies where they are;
	// their rounds close without a clear, so killing them afterwards pays nothing.
	if (NewPhase == EGSRoundPhase::GameOver)
	{
		WaveDirector->StopAll(/*bDespawnLeftovers*/ false);
		if (Stats)
		{
			Stats->CloseOpenRounds();
		}
		GetWorldTimerManager().ClearTimer(ClearSaveTimer); // the death saves the profile itself
	}
	else if (NewPhase == EGSRoundPhase::Combat && OldPhase == EGSRoundPhase::PreRound)
	{
		StartRound(GS->GetRoundNumber());
	}
	else if (NewPhase == EGSRoundPhase::Combat && OldPhase == EGSRoundPhase::Breather)
	{
		StartRound(GS->GetRoundNumber() + 1);
	}
}

void AGSGameMode::StartRound(int32 Round)
{
	AGSGameState* GS = GetGameState<AGSGameState>();
	if (!GS || Round < 1)
	{
		return;
	}
	if (GS->GetRoundNumber() != Round)
	{
		GS->SetRoundNumber(Round); // the HUD's "ROUND N" banner
	}
	GS->SetEnemyRoundMultipliers(GetEnemyHealthMultiplier(Round), GetEnemyDamageMultiplier(Round));
	UGSRunStats* Stats = GetRunStats();
	if (Stats)
	{
		Stats->BeginRound(Round); // keeps round 1's record from its countdown
	}
	WaveDirector->StartRoundWave(Round);
	const FGSRoundWave* Wave = WaveDirector->FindRoundWave(Round);
	if (Stats)
	{
		Stats->RecordCombatStarted(Round, GS->GetServerWorldTimeSeconds(), Wave ? Wave->GetTotalAll() : 0); // the fast-clear clock
		// Prompt 89: the round's crowd and its specials by type, as bought (the run log).
		Stats->RecordRoundEnemies(Round, Wave ? Wave->CrowdTotal : 0, Wave ? Wave->Total : 0, Wave ? Wave->SpecialsByType : FString());
	}
	UE_LOG(LogBanditBaller, Log, TEXT("Round %d starts at t=%.2fs (%d light cops, %d specials; %d round(s) open)%s"), Round, GetWorld()->GetTimeSeconds(),
		Wave ? Wave->CrowdTotal : 0, Wave ? Wave->Total : 0, WaveDirector->GetActiveRounds().Num(), IsBreatherRound(Round) ? TEXT(", a breather follows it") : TEXT(""));
}

void AGSGameMode::TryRollOver()
{
	const AGSGameState* GS = GetGameState<AGSGameState>();
	if (!GS || GS->GetRoundPhase() != EGSRoundPhase::Combat || bRoundTimerPaused)
	{
		return;
	}
	const int32 Newest = GS->GetRoundNumber();
	const bool bNewestOpen = WaveDirector->FindRoundWave(Newest) != nullptr;
	// Prompt 61h: the newest round is ready at RollOverShare left or RoundTimeLimit after its start. After a breather round
	// nothing rolls over: the breather begins by the same rule (its leftovers stay and keep chasing).
	if (!bNewestOpen || WaveDirector->IsRollOverReady(Newest))
	{
		if (IsBreatherRound(Newest))
		{
			SetPhase(EGSRoundPhase::Breather);
		}
		else
		{
			StartRound(Newest + 1);
		}
	}
}

void AGSGameMode::HandleRollOverReady(int32 Round)
{
	const AGSGameState* GS = GetGameState<AGSGameState>();
	if (GS && Round == GS->GetRoundNumber())
	{
		TryRollOver(); // only the newest round rolls over
	}
}

void AGSGameMode::HandleRoundCleared(int32 Round)
{
	const AGSGameState* GS = GetGameState<AGSGameState>();
	if (!GS || GS->GetRoundPhase() == EGSRoundPhase::GameOver)
	{
		return;
	}
	if (UGSRunStats* Stats = GetRunStats())
	{
		Stats->RecordRoundCleared(Round);
		float Health = 0.f, MaxHealth = 0.f;
		int32 Level = 0, RunCash = 0;
		if (GetRunLogPlayerState(Health, MaxHealth, Level, RunCash))
		{
			Stats->RecordRoundEnd(Round, Health, Level, RunCash); // Prompt 89 (run cash before this round's bonus)
		}
	}
	PayRoundClearBonus(Round);
	PendingRoundLogs.AddUnique(Round); // logged with the save, once the vacuum below has paid out (as before Prompt 59)

	// Round won: every pickup on the ground flies to the party, and the profile is saved once they have landed.
	if (UGSCashPickupSubsystem* Cash = GetWorld()->GetSubsystem<UGSCashPickupSubsystem>())
	{
		Cash->VacuumAll();
	}
	ScheduleClearSave();
	TryRollOver();
}

void AGSGameMode::HandlePhaseTimerExpired()
{
	AdvancePhase();
}

void AGSGameMode::ScheduleClearSave()
{
	ClearSaveStartTime = GetWorld()->GetTimeSeconds();
	if (!GetWorldTimerManager().IsTimerActive(ClearSaveTimer))
	{
		GetWorldTimerManager().SetTimer(ClearSaveTimer, this, &AGSGameMode::CheckClearSave, 0.1f, true);
	}
	CheckClearSave();
}

void AGSGameMode::CheckClearSave()
{
	const UGSCashPickupSubsystem* Cash = GetWorld()->GetSubsystem<UGSCashPickupSubsystem>();
	const bool bLanded = !Cash || Cash->GetNumForcedInFlight() == 0;
	const bool bWaitedEnough = GetWorld()->GetTimeSeconds() - ClearSaveStartTime >= GetRoundSettings().ClearSaveMaxWait;
	if (!bLanded && !bWaitedEnough)
	{
		return;
	}
	FlushPendingRoundLogs();
	GetWorldTimerManager().ClearTimer(ClearSaveTimer);
	if (UGSProfileSubsystem* Profile = UGSProfileSubsystem::Get(this))
	{
		Profile->Save(TEXT("RoundClear"));
		++RoundClearSaves;
	}
	// Prompt 89: the run log is rewritten at every round clear (with the save), so a crash keeps what was there.
	WriteRunLog(TEXT("still running"), false);
}

void AGSGameMode::FlushPendingRoundLogs()
{
	const TArray<int32> Rounds = MoveTemp(PendingRoundLogs);
	PendingRoundLogs.Reset();
	for (const int32 Round : Rounds)
	{
		LogRoundSummary(Round, TEXT("cleared"));
	}
}

void AGSGameMode::AdvancePhase()
{
	const AGSGameState* GS = GetGameState<AGSGameState>();
	if (!GS)
	{
		return;
	}

	switch (GS->GetRoundPhase())
	{
	case EGSRoundPhase::WaitingToStart: StartNextRound(); break;
	case EGSRoundPhase::PreRound:       SetPhase(EGSRoundPhase::Combat); break;
	case EGSRoundPhase::Combat:
		// Debug skip: what is left of every open round goes, so each clears now; the clears move the run on.
		if (WaveDirector->ForceClearOpenRounds(TEXT("gs.Round.Skip")) == 0)
		{
			TryRollOver();
		}
		break;
	case EGSRoundPhase::Breather:       SetPhase(EGSRoundPhase::Combat); break;
	case EGSRoundPhase::GameOver:
		UE_LOG(LogBanditBaller, Log, TEXT("AdvancePhase: GameOver is final."));
		break;
	}
}

void AGSGameMode::StartNextRound()
{
	AGSGameState* GS = GetGameState<AGSGameState>();
	if (!GS)
	{
		return;
	}
	GS->SetRoundNumber(GS->GetRoundNumber() + 1);
	SetPhase(EGSRoundPhase::PreRound);
}

void AGSGameMode::SetRound(int32 NewRound)
{
	AGSGameState* GS = GetGameState<AGSGameState>();
	if (!GS || NewRound < 1)
	{
		UE_LOG(LogBanditBaller, Warning, TEXT("gs.Round.Set: round must be >= 1."));
		return;
	}
	// Every open round stops without a bonus (its leftovers removed); then the countdown for NewRound.
	WaveDirector->StopAll(/*bDespawnLeftovers*/ true);
	if (UGSRunStats* Stats = GetRunStats())
	{
		Stats->CloseOpenRounds();
	}
	WaveDirector->SetSpawningPaused(false);
	GS->SetRoundNumber(NewRound);
	SetPhase(EGSRoundPhase::PreRound);
}

FString AGSGameMode::DescribeRoundLoop() const
{
	const UGSRoundSettings& Settings = GetRoundSettings();
	FString Open;
	for (const FGSRoundWave& Wave : WaveDirector->GetActiveRounds())
	{
		// Prompt 64c: a round's "enemies left" is its light cops; its specials are shown apart and don't hold its clear.
		Open += FString::Printf(TEXT("%s%d (%d of %d guards left, %d specials left; %.0f s%s%s)"), Open.IsEmpty() ? TEXT("") : TEXT(", "), Wave.Round,
			Wave.GetRemaining(), Wave.GetRuleTotal(), Wave.GetSpecialsRemaining(), GetWorld()->GetTimeSeconds() - Wave.StartTime,
			WaveDirector->IsRollOverReady(Wave.Round) ? TEXT(", ready") : TEXT(""), Wave.bCleared ? TEXT(", cleared") : TEXT(""));
	}
	return FString::Printf(TEXT("open rounds: %s | guards alive %d (cap %d), specials alive %d (cap %d) | roll-over at %.0f%% of the guards left or %.0f s | breather after every %d (%.0f s), by the same rule%s"),
		Open.IsEmpty() ? TEXT("none") : *Open, WaveDirector->GetCrowdAlive(), WaveDirector->GetCrowdCap(), WaveDirector->GetAlive(), WaveDirector->GetMaxAlive(),
		Settings.RollOverShare * 100.f, Settings.RoundTimeLimit, Settings.BreatherEveryRounds, Settings.BreatherDuration,
		bRoundTimerPaused ? TEXT(" | PAUSED (gs.Round.Pause)") : TEXT(""));
}

// ---------------------------------------------------------------------------
// Enemy difficulty scaling
// ---------------------------------------------------------------------------

float AGSGameMode::GetEnemyHealthMultiplier(int32 Round) const
{
	return DifficultyCurve ? DifficultyCurve->GetHealthMultiplier(Round) : 1.f;
}

float AGSGameMode::GetEnemyDamageMultiplier(int32 Round) const
{
	return DifficultyCurve ? DifficultyCurve->GetDamageMultiplier(Round) : 1.f;
}

void AGSGameMode::ApplyEnemyRoundScaling(AGSEnemyCharacter& Enemy) const
{
	UAbilitySystemComponent* ASC = Enemy.GetAbilitySystemComponent();
	const AGSGameState* GS = GetGameState<AGSGameState>();
	if (!ASC || !GS)
	{
		return;
	}
	if (!EnemyRoundScalingEffect)
	{
		UE_LOG(LogBanditBaller, Warning, TEXT("%s has no EnemyRoundScalingEffect; enemies are not scaled by round."), *GetName());
		return;
	}

	// A wave enemy is scaled for its own round (an older round's late spawns keep their round's numbers); others for the
	// newest round.
	const int32 Round = FMath::Max(Enemy.GetWaveRound() > 0 ? Enemy.GetWaveRound() : GS->GetRoundNumber(), 1);
	const float HealthMultiplier = GetEnemyHealthMultiplier(Round);
	const float DamageMultiplier = GetEnemyDamageMultiplier(Round);

	FGameplayEffectSpecHandle Spec = ASC->MakeOutgoingSpec(EnemyRoundScalingEffect, static_cast<float>(Round), ASC->MakeEffectContext());
	if (!Spec.IsValid())
	{
		return;
	}
	Spec.Data->SetSetByCallerMagnitude(GSGameplayTags::Data_HealthMultiplier, HealthMultiplier);
	Spec.Data->SetSetByCallerMagnitude(GSGameplayTags::Data_DamageMultiplier, DamageMultiplier);
	ASC->ApplyGameplayEffectSpecToSelf(*Spec.Data);

	// Spawn at full (scaled) health.
	ASC->SetNumericAttributeBase(UGSAttributeSet::GetHealthAttribute(), ASC->GetNumericAttribute(UGSAttributeSet::GetMaxHealthAttribute()));
}

void AGSGameMode::SetRoundTimerPaused(bool bPaused)
{
	bRoundTimerPaused = bPaused;
	if (bPaused)
	{
		GetWorldTimerManager().PauseTimer(PhaseTimer);
	}
	else
	{
		GetWorldTimerManager().UnPauseTimer(PhaseTimer);
	}
	UE_LOG(LogBanditBaller, Log, TEXT("gs.Round.Pause: phase timers and roll-over %s"), bPaused ? TEXT("PAUSED") : TEXT("running"));
	if (!bPaused)
	{
		TryRollOver(); // a roll-over (or the breather) held back while paused happens now
	}
}

int32 AGSGameMode::GetEnemyStatsRound(const AActor* Enemy) const
{
	const AGSEnemyCharacter* EnemyCharacter = Cast<AGSEnemyCharacter>(Enemy);
	const UGSRunStats* Stats = GetRunStats();
	return Stats ? Stats->ResolveRound(EnemyCharacter ? EnemyCharacter->GetWaveRound() : 0) : 0;
}

void AGSGameMode::TickRegen()
{
	// Prompt 74, Regen: HealthRegen health a second, in steps; never while dead, nothing banked at full health.
	const UGSCombatSettings* Settings = GetCombatSettings();
	const float Interval = Settings ? FMath::Max(Settings->RegenInterval, 0.05f) : 0.5f;
	const AGameStateBase* GS = GetGameState<AGameStateBase>();
	if (!GS)
	{
		return;
	}
	for (APlayerState* PS : GS->PlayerArray)
	{
		const AGSPlayerState* GSPS = Cast<AGSPlayerState>(PS);
		UAbilitySystemComponent* ASC = GSPS ? GSPS->GetAbilitySystemComponent() : nullptr;
		if (!ASC || ASC->HasMatchingGameplayTag(GSGameplayTags::State_Dead))
		{
			continue;
		}
		const float Regen = ASC->GetNumericAttribute(UGSAttributeSet::GetHealthRegenAttribute());
		const float Health = ASC->GetNumericAttribute(UGSAttributeSet::GetHealthAttribute());
		const float MaxHealth = ASC->GetNumericAttribute(UGSAttributeSet::GetMaxHealthAttribute());
		if (Regen <= 0.f || Health <= 0.f || Health >= MaxHealth)
		{
			continue;
		}
		const FGameplayEffectSpecHandle Heal = ASC->MakeOutgoingSpec(UGSHealEffect::StaticClass(), 1.f, ASC->MakeEffectContext());
		if (Heal.IsValid())
		{
			Heal.Data->SetSetByCallerMagnitude(GSGameplayTags::Data_Heal, Regen * Interval);
			ASC->ApplyGameplayEffectSpecToSelf(*Heal.Data);
			RecordHeal(EGSHealSource::Regen, ASC->GetNumericAttribute(UGSAttributeSet::GetHealthAttribute()) - Health); // Prompt 89
		}
	}
}

// ---------------------------------------------------------------------------
// Slot machines (Prompt 79)
// ---------------------------------------------------------------------------

void AGSGameMode::PlaceSlotMachines()
{
	UWorld* World = GetWorld();
	// The last run's machines go (their screens close first).
	if (const AGSGameState* GS = GetGameState<AGSGameState>())
	{
		for (APlayerState* PS : GS->PlayerArray)
		{
			if (AGSPlayerState* GSPS = Cast<AGSPlayerState>(PS); GSPS && GSPS->GetActiveSlotMachine())
			{
				CloseSlotMachine(GSPS);
			}
		}
	}
	for (AGSSlotMachine* Old : AGSSlotMachine::GetAll(World))
	{
		Old->Destroy();
	}

	const UGSSlotMachineSettings* Settings = GetSlotMachineSettings();
	const TArray<AGSEventSpot*> Spots = AGSEventSpot::GetAll(World);
	if (!Settings || !Settings->MachineClass || Settings->MachineCount <= 0 || Spots.IsEmpty())
	{
		return; // no settings, or a map without event spots (the hub, the tests' town)
	}
	const TArray<AGSEventSpot*> Picked = AGSSlotMachine::PickSpots(Spots, RunStream, Settings->MachineCount, Settings->MinSpacing);
	FString Placed;
	for (int32 i = 0; i < Picked.Num(); ++i)
	{
		const AGSEventSpot* Spot = Picked[i];
		FVector Location = Spot->GetActorLocation();
		// Stand on the ground under the spot (spots sit on flat open ground).
		FHitResult Hit;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(GSSlotMachineGround), false);
		if (World->LineTraceSingleByObjectType(Hit, Location + FVector(0.f, 0.f, 300.f), Location - FVector(0.f, 0.f, 500.f),
			FCollisionObjectQueryParams(ECC_WorldStatic), Params))
		{
			Location = Hit.ImpactPoint;
		}
		// Face the plaza (the map's centre); a spot in the middle keeps its own facing.
		const FVector ToCentre = FVector(-Location.X, -Location.Y, 0.f);
		const FRotator Rotation = ToCentre.SizeSquared() > FMath::Square(500.f) ? ToCentre.Rotation() : Spot->GetActorRotation();
		AGSSlotMachine* Machine = World->SpawnActorDeferred<AGSSlotMachine>(Settings->MachineClass, FTransform(Rotation, Location), nullptr, nullptr,
			ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (!Machine)
		{
			continue;
		}
		Machine->InitMachine(Settings, Spot, i + 1);
		Machine->FinishSpawning(FTransform(Rotation, Location));
		Placed += FString::Printf(TEXT("%s%s at (%.0f, %.0f)"), Placed.IsEmpty() ? TEXT("") : TEXT(", "), *Machine->Describe(), Location.X, Location.Y);
	}
	UE_LOG(LogBanditBaller, Log, TEXT("[slots] %d slot machine(s) on %d event spots: %s"), Picked.Num(), Spots.Num(), *Placed);
}

bool AGSGameMode::OpenSlotMachine(AGSPlayerState* Player, AGSSlotMachine* Machine)
{
	const AGSGameState* GS = GetGameState<AGSGameState>();
	const AController* Controller = Player ? Player->GetOwningController() : nullptr;
	const APawn* Pawn = Controller ? Controller->GetPawn() : nullptr;
	const UGSHealthComponent* Health = UGSHealthComponent::FindHealthComponent(Pawn);
	if (!Player || !IsValid(Machine) || !Pawn || (Health && Health->IsDead()) || !Machine->IsInUseRange(Pawn)
		|| (GS && GS->GetRoundPhase() == EGSRoundPhase::GameOver) || Player->IsAnyCasinoScreenOpen())
	{
		return false;
	}
	const UGSUpgradeComponent* Upgrades = Player->GetUpgradeComponent();
	if (Upgrades && Upgrades->HasOpenOffer())
	{
		return false; // the level-up pick comes first
	}
	Player->SetActiveSlotMachine(Machine);
	UE_LOG(LogBanditBaller, Log, TEXT("[slots] %s opened %s (run cash $%d)."), *Player->GetName(), *Machine->Describe(), Player->GetRunCash());
	UpdateUpgradeChoicePause();
	return true;
}

void AGSGameMode::CloseSlotMachine(AGSPlayerState* Player)
{
	if (!Player || !Player->GetActiveSlotMachine())
	{
		return;
	}
	UE_LOG(LogBanditBaller, Log, TEXT("[slots] %s closed %s."), *Player->GetName(), *Player->GetActiveSlotMachine()->Describe());
	Player->SetActiveSlotMachine(nullptr);
	UpdateUpgradeChoicePause();
}

bool AGSGameMode::SpinSlotMachine(AGSPlayerState* Player, int32 BetIndex, FGSSlotResult& OutResult)
{
	AGSSlotMachine* Machine = Player ? Player->GetActiveSlotMachine() : nullptr;
	return Machine && Machine->Spin(Player, BetIndex, OutResult);
}

bool AGSGameMode::IsAnySlotMachineOpen() const
{
	if (const AGSGameState* GS = GetGameState<AGSGameState>())
	{
		for (APlayerState* PS : GS->PlayerArray)
		{
			const AGSPlayerState* GSPS = Cast<AGSPlayerState>(PS);
			if (GSPS && GSPS->GetActiveSlotMachine())
			{
				return true;
			}
		}
	}
	return false;
}

// ---------------------------------------------------------------------------
// Blackjack tables (Prompt 85)
// ---------------------------------------------------------------------------

void AGSGameMode::PlaceBlackjackTables()
{
	UWorld* World = GetWorld();
	// The last run's tables go (their screens close first; a half-played deal is dropped).
	if (const AGSGameState* GS = GetGameState<AGSGameState>())
	{
		for (APlayerState* PS : GS->PlayerArray)
		{
			if (AGSPlayerState* GSPS = Cast<AGSPlayerState>(PS); GSPS && GSPS->GetActiveBlackjackTable())
			{
				CloseBlackjackTable(GSPS, true);
			}
		}
	}
	for (AGSBlackjackTable* Old : AGSBlackjackTable::GetAll(World))
	{
		Old->Destroy();
	}

	const UGSBlackjackSettings* Settings = GetBlackjackSettings();
	const TArray<AGSEventSpot*> Spots = AGSEventSpot::GetAll(World);
	if (!Settings || !Settings->TableClass || Settings->TableCount <= 0 || Spots.IsEmpty())
	{
		return; // no settings, or a map without event spots (the hub, the tests' town)
	}
	TArray<const AGSEventSpot*> Used;
	for (const AGSSlotMachine* Machine : AGSSlotMachine::GetAll(World))
	{
		Used.Add(Machine->GetSpot());
	}
	const TArray<AGSEventSpot*> Picked = AGSBlackjackTable::PickSpots(Spots, Used, RunStream, Settings->TableCount, Settings->MinSpacing, Settings->Quarter);
	FString Placed;
	for (int32 i = 0; i < Picked.Num(); ++i)
	{
		const AGSEventSpot* Spot = Picked[i];
		FVector Location = Spot->GetActorLocation();
		FHitResult Hit;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(GSBlackjackGround), false);
		if (World->LineTraceSingleByObjectType(Hit, Location + FVector(0.f, 0.f, 300.f), Location - FVector(0.f, 0.f, 500.f),
			FCollisionObjectQueryParams(ECC_WorldStatic), Params))
		{
			Location = Hit.ImpactPoint;
		}
		// The player's side faces the plaza (the map's centre), as the machines do.
		const FVector ToCentre = FVector(-Location.X, -Location.Y, 0.f);
		const FRotator Rotation = ToCentre.SizeSquared() > FMath::Square(500.f) ? ToCentre.Rotation() : Spot->GetActorRotation();
		AGSBlackjackTable* Table = World->SpawnActorDeferred<AGSBlackjackTable>(Settings->TableClass, FTransform(Rotation, Location), nullptr, nullptr,
			ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (!Table)
		{
			continue;
		}
		Table->InitTable(Settings, Spot, i + 1);
		Table->FinishSpawning(FTransform(Rotation, Location));
		Placed += FString::Printf(TEXT("%s%s at (%.0f, %.0f)"), Placed.IsEmpty() ? TEXT("") : TEXT(", "), *Table->Describe(), Location.X, Location.Y);
	}
	UE_LOG(LogBanditBaller, Log, TEXT("[blackjack] %d blackjack table(s) on %d free %s spots: %s"), Picked.Num(),
		Spots.FilterByPredicate([&Used, Settings](const AGSEventSpot* S) { return S->GetQuarter() == Settings->Quarter && !Used.Contains(S); }).Num(),
		*AGSEventSpot::GetQuarterName(Settings->Quarter), *Placed);
}

bool AGSGameMode::OpenBlackjackTable(AGSPlayerState* Player, AGSBlackjackTable* Table)
{
	const AGSGameState* GS = GetGameState<AGSGameState>();
	const AController* Controller = Player ? Player->GetOwningController() : nullptr;
	const APawn* Pawn = Controller ? Controller->GetPawn() : nullptr;
	const UGSHealthComponent* Health = UGSHealthComponent::FindHealthComponent(Pawn);
	if (!Player || !IsValid(Table) || !Pawn || (Health && Health->IsDead()) || !Table->IsInUseRange(Pawn)
		|| (GS && GS->GetRoundPhase() == EGSRoundPhase::GameOver) || Player->IsAnyCasinoScreenOpen())
	{
		return false;
	}
	const UGSUpgradeComponent* Upgrades = Player->GetUpgradeComponent();
	if (Upgrades && Upgrades->HasOpenOffer())
	{
		return false; // the level-up pick comes first
	}
	Player->SetActiveBlackjackTable(Table);
	UE_LOG(LogBanditBaller, Log, TEXT("[blackjack] %s opened %s (run cash $%d)."), *Player->GetName(), *Table->Describe(), Player->GetRunCash());
	UpdateUpgradeChoicePause();
	return true;
}

bool AGSGameMode::CloseBlackjackTable(AGSPlayerState* Player, bool bForce)
{
	AGSBlackjackTable* Table = Player ? Player->GetActiveBlackjackTable() : nullptr;
	if (!Table)
	{
		return true;
	}
	if (Table->IsDealInProgress())
	{
		if (!bForce)
		{
			return false; // a deal can't be left half-played
		}
		Table->AbandonDeal();
	}
	UE_LOG(LogBanditBaller, Log, TEXT("[blackjack] %s closed %s."), *Player->GetName(), *Table->Describe());
	Player->SetActiveBlackjackTable(nullptr);
	UpdateUpgradeChoicePause();
	return true;
}

bool AGSGameMode::IsAnyBlackjackTableOpen() const
{
	if (const AGSGameState* GS = GetGameState<AGSGameState>())
	{
		for (APlayerState* PS : GS->PlayerArray)
		{
			const AGSPlayerState* GSPS = Cast<AGSPlayerState>(PS);
			if (GSPS && GSPS->GetActiveBlackjackTable())
			{
				return true;
			}
		}
	}
	return false;
}

// ---------------------------------------------------------------------------
// Bookies (Prompt 86)
// ---------------------------------------------------------------------------

void AGSGameMode::PlaceBookies()
{
	UWorld* World = GetWorld();
	if (const AGSGameState* GS = GetGameState<AGSGameState>())
	{
		for (APlayerState* PS : GS->PlayerArray)
		{
			if (AGSPlayerState* GSPS = Cast<AGSPlayerState>(PS); GSPS && GSPS->GetActiveBookie())
			{
				CloseBookie(GSPS);
			}
		}
	}
	for (AGSBookie* Old : AGSBookie::GetAll(World))
	{
		Old->Destroy();
	}

	const UGSBookieSettings* Settings = GetBookieSettings();
	const TArray<AGSEventSpot*> Spots = AGSEventSpot::GetAll(World);
	if (!Settings || !Settings->BookieClass || Settings->BookieCount <= 0 || Spots.IsEmpty())
	{
		return; // no settings, or a map without event spots (the hub, the tests' town)
	}
	// Spots another event already stands on: the slot machines and the blackjack tables.
	TArray<const AGSEventSpot*> Used;
	for (const AGSSlotMachine* Machine : AGSSlotMachine::GetAll(World))
	{
		Used.Add(Machine->GetSpot());
	}
	for (const AGSBlackjackTable* Table : AGSBlackjackTable::GetAll(World))
	{
		Used.Add(Table->GetSpot());
	}
	const TArray<AGSEventSpot*> Picked = AGSEventSpot::PickFreeInQuarter(Spots, Used, RunStream, Settings->BookieCount, Settings->MinSpacing, Settings->Quarter);
	FString Placed;
	for (int32 i = 0; i < Picked.Num(); ++i)
	{
		const AGSEventSpot* Spot = Picked[i];
		FVector Location = Spot->GetActorLocation();
		FHitResult Hit;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(GSBookieGround), false);
		if (World->LineTraceSingleByObjectType(Hit, Location + FVector(0.f, 0.f, 300.f), Location - FVector(0.f, 0.f, 500.f),
			FCollisionObjectQueryParams(ECC_WorldStatic), Params))
		{
			Location = Hit.ImpactPoint;
		}
		const FVector ToCentre = FVector(-Location.X, -Location.Y, 0.f);
		const FRotator Rotation = ToCentre.SizeSquared() > FMath::Square(500.f) ? ToCentre.Rotation() : Spot->GetActorRotation();
		AGSBookie* Bookie = World->SpawnActorDeferred<AGSBookie>(Settings->BookieClass, FTransform(Rotation, Location), nullptr, nullptr,
			ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (!Bookie)
		{
			continue;
		}
		Bookie->InitBookie(Settings, Spot, i + 1);
		Bookie->FinishSpawning(FTransform(Rotation, Location));
		Placed += FString::Printf(TEXT("%s%s at (%.0f, %.0f)"), Placed.IsEmpty() ? TEXT("") : TEXT(", "), *Bookie->Describe(), Location.X, Location.Y);
	}
	UE_LOG(LogBanditBaller, Log, TEXT("[bookie] %d bookie(s) on %d free %s spots: %s"), Picked.Num(),
		Spots.FilterByPredicate([&Used, Settings](const AGSEventSpot* S) { return S->GetQuarter() == Settings->Quarter && !Used.Contains(S); }).Num(),
		*AGSEventSpot::GetQuarterName(Settings->Quarter), *Placed);
}

bool AGSGameMode::OpenBookie(AGSPlayerState* Player, AGSBookie* Bookie)
{
	const AGSGameState* GS = GetGameState<AGSGameState>();
	const AController* Controller = Player ? Player->GetOwningController() : nullptr;
	const APawn* Pawn = Controller ? Controller->GetPawn() : nullptr;
	const UGSHealthComponent* Health = UGSHealthComponent::FindHealthComponent(Pawn);
	if (!Player || !IsValid(Bookie) || !Pawn || (Health && Health->IsDead()) || !Bookie->IsInUseRange(Pawn)
		|| (GS && GS->GetRoundPhase() == EGSRoundPhase::GameOver) || Player->IsAnyCasinoScreenOpen())
	{
		return false;
	}
	const UGSUpgradeComponent* Upgrades = Player->GetUpgradeComponent();
	if (Upgrades && Upgrades->HasOpenOffer())
	{
		return false; // the level-up pick comes first
	}
	Bookie->EnsureOffers(Player);
	Player->SetActiveBookie(Bookie);
	UE_LOG(LogBanditBaller, Log, TEXT("[bookie] %s opened %s (run cash $%d%s)."), *Player->GetName(), *Bookie->Describe(), Player->GetRunCash(),
		IsAnyBookieBetRunning() ? TEXT(", a bet is running") : TEXT(""));
	UpdateUpgradeChoicePause();
	return true;
}

void AGSGameMode::CloseBookie(AGSPlayerState* Player)
{
	if (!Player || !Player->GetActiveBookie())
	{
		return;
	}
	UE_LOG(LogBanditBaller, Log, TEXT("[bookie] %s closed %s."), *Player->GetName(), *Player->GetActiveBookie()->Describe());
	Player->SetActiveBookie(nullptr);
	UpdateUpgradeChoicePause();
}

bool AGSGameMode::IsAnyBookieOpen() const
{
	if (const AGSGameState* GS = GetGameState<AGSGameState>())
	{
		for (APlayerState* PS : GS->PlayerArray)
		{
			const AGSPlayerState* GSPS = Cast<AGSPlayerState>(PS);
			if (GSPS && GSPS->GetActiveBookie())
			{
				return true;
			}
		}
	}
	return false;
}

bool AGSGameMode::IsAnyBookieBetRunning() const
{
	if (const AGSGameState* GS = GetGameState<AGSGameState>())
	{
		for (APlayerState* PS : GS->PlayerArray)
		{
			const AGSPlayerState* GSPS = Cast<AGSPlayerState>(PS);
			const UGSBookieBetComponent* Bets = GSPS ? GSPS->GetBookieBetComponent() : nullptr;
			if (Bets && Bets->IsBetRunning())
			{
				return true;
			}
		}
	}
	return false;
}

int32 AGSGameMode::GetCurrentRoundCrowdCount() const
{
	const UGSWaveDirector* Director = GetWaveDirector();
	if (Director)
	{
		if (const FGSRoundWave* Wave = Director->FindRoundWave(Director->GetNewestRound()))
		{
			if (Wave->CrowdTotal > 0)
			{
				return Wave->CrowdTotal;
			}
		}
	}
	// Before the round's wave is built (round 1's PreRound): the count it will have.
	const AGSGameState* GS = GetGameState<AGSGameState>();
	const UGSCrowdSettings* Crowd = GetCrowdSettings();
	return Crowd ? Crowd->GetCopsForRound(GS ? FMath::Max(GS->GetRoundNumber(), 1) : 1, Director ? Director->GetStakesBonus() : 0.f) : 0;
}

void AGSGameMode::NotifyGunFired(AActor* Shooter)
{
	if (AGSPlayerState* Bettor = IsPlayerActor(Shooter) ? GetGSPlayerStateOf(Shooter) : nullptr)
	{
		if (UGSBookieBetComponent* Bets = Bettor->GetBookieBetComponent())
		{
			Bets->NotifyGunFired();
		}
	}
}

// ---------------------------------------------------------------------------
// The poker hand (Prompt 87)
// ---------------------------------------------------------------------------

namespace
{
	/** The spots every placed event stands on (the slot machines, the blackjack tables, the bookies, the hand-in places). */
	TArray<const AGSEventSpot*> GetPokerUsedSpots(const UWorld* World)
	{
		TArray<const AGSEventSpot*> Used;
		for (const AGSSlotMachine* Machine : AGSSlotMachine::GetAll(World)) { Used.Add(Machine->GetSpot()); }
		for (const AGSBlackjackTable* Table : AGSBlackjackTable::GetAll(World)) { Used.Add(Table->GetSpot()); }
		for (const AGSBookie* Bookie : AGSBookie::GetAll(World)) { Used.Add(Bookie->GetSpot()); }
		for (const AGSPokerHandIn* Place : AGSPokerHandIn::GetAll(World)) { Used.Add(Place->GetSpot()); }
		return Used;
	}

	/** Spot's ground (spots sit on flat open ground) and a facing toward the plaza. */
	FTransform GetPokerSpotTransform(const UWorld* World, const AGSEventSpot* Spot)
	{
		FVector Location = Spot->GetActorLocation();
		FHitResult Hit;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(GSPokerGround), false);
		if (World->LineTraceSingleByObjectType(Hit, Location + FVector(0.f, 0.f, 300.f), Location - FVector(0.f, 0.f, 500.f),
			FCollisionObjectQueryParams(ECC_WorldStatic), Params))
		{
			Location = Hit.ImpactPoint;
		}
		const FVector ToCentre = FVector(-Location.X, -Location.Y, 0.f);
		const FRotator Rotation = ToCentre.SizeSquared() > FMath::Square(500.f) ? ToCentre.Rotation() : Spot->GetActorRotation();
		return FTransform(Rotation, Location);
	}
}

void AGSGameMode::PlacePokerHandIns()
{
	UWorld* World = GetWorld();
	if (const AGSGameState* GS = GetGameState<AGSGameState>())
	{
		for (APlayerState* PS : GS->PlayerArray)
		{
			ClosePokerScreen(Cast<AGSPlayerState>(PS));
		}
	}
	for (AGSPokerHandIn* Old : AGSPokerHandIn::GetAll(World))
	{
		Old->Destroy();
	}
	const UGSPokerSettings* Settings = GetPokerSettings();
	const TArray<AGSEventSpot*> Spots = AGSEventSpot::GetAll(World);
	if (!Settings || !Settings->HandInClass || Settings->HandInCount <= 0 || Spots.IsEmpty())
	{
		return;
	}
	const TArray<AGSEventSpot*> Picked = AGSEventSpot::PickFreeInQuarter(Spots, GetPokerUsedSpots(World), RunStream, Settings->HandInCount,
		Settings->HandInMinSpacing, Settings->HandInQuarter);
	FString Placed;
	for (int32 i = 0; i < Picked.Num(); ++i)
	{
		const FTransform Transform = GetPokerSpotTransform(World, Picked[i]);
		AGSPokerHandIn* Place = World->SpawnActorDeferred<AGSPokerHandIn>(Settings->HandInClass, Transform, nullptr, nullptr,
			ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (!Place)
		{
			continue;
		}
		Place->InitHandIn(Settings, Picked[i], i + 1);
		Place->FinishSpawning(Transform);
		Placed += FString::Printf(TEXT("%s%s at (%.0f, %.0f)"), Placed.IsEmpty() ? TEXT("") : TEXT(", "), *Place->Describe(), Transform.GetLocation().X,
			Transform.GetLocation().Y);
	}
	UE_LOG(LogBanditBaller, Log, TEXT("[poker] %d hand-in place(s): %s"), Picked.Num(), *Placed);
}

void AGSGameMode::DealPokerCards()
{
	UWorld* World = GetWorld();
	for (AGSPokerCard* Old : AGSPokerCard::GetAll(World))
	{
		Old->Destroy();
	}
	const UGSPokerSettings* Settings = GetPokerSettings();
	const TArray<AGSEventSpot*> Spots = AGSEventSpot::GetAll(World);
	if (!Settings || !Settings->CardClass || Settings->CardsPerQuarter <= 0 || Spots.IsEmpty())
	{
		return;
	}
	// One fresh deck on the run stream; the cards are drawn from its top, so a deal never repeats a card.
	TArray<uint8> Deck = GSBlackjack::MakeDeck();
	GSBlackjack::Shuffle(Deck, RunStream);
	TArray<const AGSEventSpot*> Used = GetPokerUsedSpots(World);
	int32 Next = 0;
	FString Dealt;
	for (const EGSQuarter Suit : { EGSQuarter::Diamonds, EGSQuarter::Hearts, EGSQuarter::Clubs, EGSQuarter::Spades })
	{
		const TArray<AGSEventSpot*> Picked = AGSEventSpot::PickFreeInQuarter(Spots, Used, RunStream, Settings->CardsPerQuarter, Settings->CardMinSpacing, Suit);
		for (AGSEventSpot* Spot : Picked)
		{
			Used.Add(Spot);
			if (!Deck.IsValidIndex(Next))
			{
				break;
			}
			const FTransform Transform = GetPokerSpotTransform(World, Spot);
			AGSPokerCard* Card = World->SpawnActorDeferred<AGSPokerCard>(Settings->CardClass, Transform, nullptr, nullptr,
				ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
			if (!Card)
			{
				continue;
			}
			Card->InitCard(Settings, Spot, Deck[Next++]);
			Card->FinishSpawning(Transform);
			Dealt += FString::Printf(TEXT("%s%s at (%.0f, %.0f)"), Dealt.IsEmpty() ? TEXT("") : TEXT(", "), *Card->Describe(), Transform.GetLocation().X,
				Transform.GetLocation().Y);
		}
	}
	UE_LOG(LogBanditBaller, Log, TEXT("[poker] dealt %d card(s): %s"), Next, *Dealt);
}

bool AGSGameMode::PickUpPokerCard(AGSPlayerState* Player, AGSPokerCard* Card)
{
	const UGSPokerSettings* Settings = GetPokerSettings();
	UGSPokerHandComponent* Hand = Player ? Player->GetPokerHandComponent() : nullptr;
	if (!Settings || !Hand || !IsValid(Card) || Hand->GetCards().Num() >= Settings->HandSize)
	{
		return false;
	}
	const uint8 Value = Card->GetCard();
	Hand->AddCard(Value);
	UE_LOG(LogBanditBaller, Log, TEXT("[poker] %s picked up %s: %d card(s), %s."), *Player->GetName(), *Card->Describe(), Hand->GetCards().Num(),
		*GSPoker::GetHandName(Hand->GetBestHand()));
	Card->Destroy();
	return true;
}

bool AGSGameMode::OpenPokerSwap(AGSPlayerState* Player, AGSPokerCard* Card)
{
	const UGSPokerSettings* Settings = GetPokerSettings();
	UGSPokerHandComponent* Hand = Player ? Player->GetPokerHandComponent() : nullptr;
	const AGSGameState* GS = GetGameState<AGSGameState>();
	if (!Settings || !Hand || !IsValid(Card) || Hand->GetCards().Num() < Settings->HandSize || Player->IsAnyCasinoScreenOpen()
		|| (GS && GS->GetRoundPhase() == EGSRoundPhase::GameOver))
	{
		return false;
	}
	const UGSUpgradeComponent* Upgrades = Player->GetUpgradeComponent();
	if (Upgrades && Upgrades->HasOpenOffer())
	{
		return false;
	}
	Hand->SetOpenScreen(EGSPokerScreen::Swap, Card);
	UE_LOG(LogBanditBaller, Log, TEXT("[poker] %s: swap screen for %s."), *Player->GetName(), *Card->Describe());
	UpdateUpgradeChoicePause();
	return true;
}

bool AGSGameMode::SwapPokerCard(AGSPlayerState* Player, int32 DropIndex)
{
	UGSPokerHandComponent* Hand = Player ? Player->GetPokerHandComponent() : nullptr;
	AGSPokerCard* Card = Hand && Hand->GetOpenScreen() == EGSPokerScreen::Swap ? Cast<AGSPokerCard>(Hand->GetScreenTarget()) : nullptr;
	if (!Card || !Hand->GetCards().IsValidIndex(DropIndex))
	{
		return false;
	}
	const FString Taken = Card->Describe();
	const uint8 Dropped = Hand->ReplaceCard(DropIndex, Card->GetCard());
	Card->SetCard(Dropped); // the dropped card lies where the new one was
	UE_LOG(LogBanditBaller, Log, TEXT("[poker] %s swapped: took %s, left %s there; %s."), *Player->GetName(), *Taken, *Card->Describe(),
		*GSPoker::GetHandName(Hand->GetBestHand()));
	ClosePokerScreen(Player);
	return true;
}

bool AGSGameMode::OpenPokerHandIn(AGSPlayerState* Player, AGSPokerHandIn* Place)
{
	const UGSPokerSettings* Settings = GetPokerSettings();
	UGSPokerHandComponent* Hand = Player ? Player->GetPokerHandComponent() : nullptr;
	const AGSGameState* GS = GetGameState<AGSGameState>();
	if (!Settings || !Hand || !IsValid(Place) || Hand->GetCards().Num() < Settings->HandSize || Player->IsAnyCasinoScreenOpen()
		|| (GS && GS->GetRoundPhase() == EGSRoundPhase::GameOver))
	{
		return false;
	}
	const UGSUpgradeComponent* Upgrades = Player->GetUpgradeComponent();
	if (Upgrades && Upgrades->HasOpenOffer())
	{
		return false;
	}
	Hand->SetOpenScreen(EGSPokerScreen::HandIn, Place);
	UE_LOG(LogBanditBaller, Log, TEXT("[poker] %s: hand-in screen at %s (%s)."), *Player->GetName(), *Place->Describe(), *GSPoker::GetHandName(Hand->GetBestHand()));
	UpdateUpgradeChoicePause();
	return true;
}

bool AGSGameMode::HandInPokerHand(AGSPlayerState* Player, FGSPokerHandInResult& OutResult)
{
	OutResult = FGSPokerHandInResult();
	const UGSPokerSettings* Settings = GetPokerSettings();
	UGSPokerHandComponent* Hand = Player ? Player->GetPokerHandComponent() : nullptr;
	if (!Settings || !Hand || Hand->GetCards().Num() < Settings->HandSize)
	{
		return false;
	}
	OutResult.Cards = Hand->GetCards();
	OutResult.Hand = Hand->GetBestHand();
	UGSItemComponent* Items = Player->GetItemComponent();
	const UGSItemPool* Pool = GetItemPool();
	FString Given;
	if (const FGSPokerPrize* Prize = Settings->GetPrize(OutResult.Hand))
	{
		for (int32 i = 0; i < Prize->Count; ++i)
		{
			const UGSUpgradeData* Item = Pool && Items ? Pool->PickPrize(RunStream, *Items, Prize->Rarity) : nullptr;
			const float Value = Item ? Items->GrantItem(Item, Prize->Rarity, TEXT("Poker")) : 0.f;
			if (Item && Value > 0.f)
			{
				OutResult.Items.Add(Item);
				OutResult.Rarities.Add(Prize->Rarity);
				Given += FString::Printf(TEXT("%s%s %s (%s)"), Given.IsEmpty() ? TEXT("") : TEXT(", "), *UGSUpgradeData::GetRarityName(Prize->Rarity),
					*GetNameSafe(Item), *Item->FormatValue(Value));
			}
			else
			{
				OutResult.Cash += Settings->NoItemCash; // every item at its limit
			}
		}
	}
	if (OutResult.Cash > 0)
	{
		Player->AddRunCash(OutResult.Cash, TEXT("Poker"));
	}
	if (UGSRunStats* Stats = GetRunStats())
	{
		Stats->RecordPokerHandIn(static_cast<int32>(OutResult.Hand));
	}
	FString Cards;
	for (const uint8 Card : OutResult.Cards)
	{
		Cards += GSBlackjack::GetCardName(Card) + TEXT(" ");
	}
	UE_LOG(LogBanditBaller, Log, TEXT("[poker] %s handed in %s(%s) -> %s%s"), *Player->GetName(), *Cards, *GSPoker::GetHandName(OutResult.Hand),
		Given.IsEmpty() ? TEXT("no item") : *Given, OutResult.Cash > 0 ? *FString::Printf(TEXT(", $%d"), OutResult.Cash) : TEXT(""));
	Hand->ClearCards();
	Hand->RecordHandIn(OutResult);
	DealPokerCards(); // every card still on the map goes; eight new ones from a fresh deck
	return true;
}

void AGSGameMode::ClosePokerScreen(AGSPlayerState* Player)
{
	UGSPokerHandComponent* Hand = Player ? Player->GetPokerHandComponent() : nullptr;
	if (!Hand || Hand->GetOpenScreen() == EGSPokerScreen::None)
	{
		return;
	}
	Hand->SetOpenScreen(EGSPokerScreen::None, nullptr);
	UpdateUpgradeChoicePause();
}

bool AGSGameMode::IsAnyPokerScreenOpen() const
{
	if (const AGSGameState* GS = GetGameState<AGSGameState>())
	{
		for (APlayerState* PS : GS->PlayerArray)
		{
			const AGSPlayerState* GSPS = Cast<AGSPlayerState>(PS);
			const UGSPokerHandComponent* Hand = GSPS ? GSPS->GetPokerHandComponent() : nullptr;
			if (Hand && Hand->GetOpenScreen() != EGSPokerScreen::None)
			{
				return true;
			}
		}
	}
	return false;
}

// ---------------------------------------------------------------------------
// The roulette plaza (Prompt 88)
// ---------------------------------------------------------------------------

void AGSGameMode::PlaceRouletteWheel()
{
	UWorld* World = GetWorld();
	for (AGSRouletteWheel* Old : AGSRouletteWheel::GetAll(World))
	{
		Old->Destroy(); // a running spin doesn't outlive its run
	}
	const UGSRouletteSettings* Settings = GetRouletteSettings();
	const UStaticMesh* WheelMesh = Settings ? Settings->WheelMesh.LoadSynchronous() : nullptr;
	if (!Settings || !Settings->WheelClass || !WheelMesh)
	{
		return;
	}
	for (TActorIterator<AStaticMeshActor> It(World); It; ++It)
	{
		const UStaticMeshComponent* MeshComponent = It->GetStaticMeshComponent();
		if (MeshComponent && MeshComponent->GetStaticMesh() == WheelMesh)
		{
			const FTransform Transform(FRotator(0.f, It->GetActorRotation().Yaw, 0.f), It->GetActorLocation());
			PlaceRouletteWheelAt(Transform);
			return;
		}
	}
	UE_LOG(LogBanditBaller, Verbose, TEXT("[roulette] no roulette wheel on this map."));
}

AGSRouletteWheel* AGSGameMode::PlaceRouletteWheelAt(const FTransform& Transform)
{
	UWorld* World = GetWorld();
	for (AGSRouletteWheel* Old : AGSRouletteWheel::GetAll(World))
	{
		Old->Destroy();
	}
	const UGSRouletteSettings* Settings = GetRouletteSettings();
	if (!Settings || !Settings->WheelClass)
	{
		return nullptr;
	}
	AGSRouletteWheel* Wheel = World->SpawnActorDeferred<AGSRouletteWheel>(Settings->WheelClass, Transform, nullptr, nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Wheel)
	{
		return nullptr;
	}
	Wheel->InitWheel(Settings);
	Wheel->FinishSpawning(Transform);
	UE_LOG(LogBanditBaller, Log, TEXT("[roulette] %s, %d pockets, a spin $%d."), *Wheel->Describe(), Settings->GetPocketCount(), Wheel->GetPrice());
	return Wheel;
}

bool AGSGameMode::StartRouletteSpin(AGSPlayerState* Player, AGSRouletteWheel* Wheel, int32 ForcedPocket)
{
	const AGSGameState* GS = GetGameState<AGSGameState>();
	if (!Player || !IsValid(Wheel) || Player->IsAnyCasinoScreenOpen() || (GS && GS->GetRoundPhase() == EGSRoundPhase::GameOver))
	{
		return false;
	}
	const UGSHealthComponent* Health = UGSHealthComponent::FindHealthComponent(Player->GetPawn());
	if (!Player->GetPawn() || (Health && Health->IsDead()))
	{
		return false;
	}
	const UGSUpgradeComponent* Upgrades = Player->GetUpgradeComponent();
	if (Upgrades && Upgrades->HasOpenOffer())
	{
		return false;
	}
	return Wheel->StartSpin(Player, ForcedPocket);
}
