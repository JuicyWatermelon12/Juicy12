// BanditBaller

#include "GSAttributeSet.h"
#include "GSCriticalHit.h"
#include "GameFramework/PlayerState.h"
#include "GameplayEffectExtension.h"
#include "GSEnemyCharacter.h"
#include "GSEnemyShieldComponent.h"
#include "GSGameMode.h"
#include "GSGameplayTags.h"
#include "GSPlayerController.h"
#include "GSPlayerState.h"
#include "GSSecondWindComponent.h"
#include "GSShieldComponent.h"
#include "Net/UnrealNetwork.h"

UGSAttributeSet::UGSAttributeSet()
{
	// Neutral default so enemies and players without GE_InitPlayerStats still gain x1 XP.
	InitXPGain(1.f);
	InitReloadSpeed(1.f);
	InitExtraJumps(0.f);
	InitExtraDashCharges(0.f);
	InitMagazineSizeMultiplier(1.f);
	InitHealthOnKill(0.f);
	InitCritChance(0.f);
	InitPierce(0.f);
	InitPowderKeg(0.f);
	InitShields(0.f);
	InitSecondWinds(0.f);
	InitFloatingGunLevel(0.f);
	InitFloatingGunPower(0.f);
	InitRazorCardsLevel(0.f);
	InitRazorCardsPower(0.f);
	InitBarbedWireLevel(0.f);
	InitBarbedWirePower(0.f);
	InitDynamiteLevel(0.f);
	InitDynamitePower(0.f);
	InitLuckyCoinLevel(0.f);
	InitLuckyCoinPower(0.f);
	InitMolotovLevel(0.f);
	InitMolotovPower(0.f);
	InitTomahawkLevel(0.f);
	InitTomahawkPower(0.f);
	InitHealthRegen(0.f);
	InitArmor(0.f);
	InitLuck(0.f);
	InitKillCashMultiplier(1.f);
	InitProjectileCount(0.f);
	InitSize(1.f);
	InitRaiseTheStakes(0.f);
	InitSpikedJacket(0.f);
	InitWallKicks(0.f);
	InitWallRunTime(0.f);
	InitWallRuns(0.f);
	InitMomentum(0.f);
	InitTrample(0.f);
}

void UGSAttributeSet::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION_NOTIFY(UGSAttributeSet, Health, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UGSAttributeSet, MaxHealth, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UGSAttributeSet, MoveSpeed, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UGSAttributeSet, Damage, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UGSAttributeSet, FireRate, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UGSAttributeSet, PickupRadius, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UGSAttributeSet, XPGain, COND_None, REPNOTIFY_Always);
}

void UGSAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);

	if (Attribute == GetHealthAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.f, GetMaxHealth());
	}
	else if (Attribute == GetMaxHealthAttribute())
	{
		NewValue = FMath::Max(NewValue, 1.f);
	}
	else if (Attribute == GetMoveSpeedAttribute()
		|| Attribute == GetDamageAttribute()
		|| Attribute == GetFireRateAttribute()
		|| Attribute == GetPickupRadiusAttribute()
		|| Attribute == GetXPGainAttribute()
		|| Attribute == GetExtraJumpsAttribute()
		|| Attribute == GetExtraDashChargesAttribute()
		|| Attribute == GetHealthOnKillAttribute()
		|| Attribute == GetPierceAttribute()
		|| Attribute == GetPowderKegAttribute()
		|| Attribute == GetShieldsAttribute()
		|| Attribute == GetSecondWindsAttribute()
		|| Attribute == GetFloatingGunLevelAttribute()
		|| Attribute == GetFloatingGunPowerAttribute()
		|| Attribute == GetRazorCardsLevelAttribute()
		|| Attribute == GetRazorCardsPowerAttribute()
		|| Attribute == GetBarbedWireLevelAttribute()
		|| Attribute == GetBarbedWirePowerAttribute()
		|| Attribute == GetDynamiteLevelAttribute()
		|| Attribute == GetDynamitePowerAttribute()
		|| Attribute == GetLuckyCoinLevelAttribute()
		|| Attribute == GetLuckyCoinPowerAttribute()
		|| Attribute == GetMolotovLevelAttribute()
		|| Attribute == GetMolotovPowerAttribute()
		|| Attribute == GetTomahawkLevelAttribute()
		|| Attribute == GetTomahawkPowerAttribute()
		|| Attribute == GetHealthRegenAttribute()
		|| Attribute == GetLuckAttribute()
		|| Attribute == GetKillCashMultiplierAttribute()
		|| Attribute == GetProjectileCountAttribute()
		|| Attribute == GetRaiseTheStakesAttribute()
		|| Attribute == GetSpikedJacketAttribute()
		|| Attribute == GetWallKicksAttribute()
		|| Attribute == GetWallRunTimeAttribute()
		|| Attribute == GetWallRunsAttribute()
		|| Attribute == GetMomentumAttribute()
		|| Attribute == GetTrampleAttribute())
	{
		NewValue = FMath::Max(NewValue, 0.f);
	}
	else if (Attribute == GetReloadSpeedAttribute())
	{
		NewValue = FMath::Max(NewValue, MinReloadSpeed);
	}
	else if (Attribute == GetMagazineSizeMultiplierAttribute())
	{
		NewValue = FMath::Max(NewValue, MinMagazineSizeMultiplier);
	}
	else if (Attribute == GetSizeAttribute())
	{
		NewValue = FMath::Max(NewValue, 0.01f);
	}
	else if (Attribute == GetArmorAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.f, MaxArmor);
	}
	else if (Attribute == GetCritChanceAttribute())
	{
		NewValue = FMath::Max(NewValue, 0.f); // no cap: past 1, the rest is the triple-hit chance
	}
}

void UGSAttributeSet::PostAttributeChange(const FGameplayAttribute& Attribute, float OldValue, float NewValue)
{
	Super::PostAttributeChange(Attribute, OldValue, NewValue);

	// MaxHealth went down (e.g. level-up MaxHealth stacks removed on a new run): Health may not stay above it.
	if (Attribute == GetMaxHealthAttribute() && NewValue < OldValue && GetHealth() > NewValue)
	{
		const AActor* Owner = GetOwningActor();
		UAbilitySystemComponent* ASC = GetOwningAbilitySystemComponent();
		if (ASC && Owner && Owner->HasAuthority())
		{
			ASC->ApplyModToAttribute(GetHealthAttribute(), EGameplayModOp::Override, NewValue);
		}
	}
}

void UGSAttributeSet::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);

	if (Data.EvaluatedData.Attribute == GetIncomingDamageAttribute())
	{
		float LocalDamage = GetIncomingDamage();
		SetIncomingDamage(0.f);

		// Damage order: dash invulnerability (State.Invulnerable keeps GE_Damage from applying at all, so it never gets
		// here) -> a ready Floating Shield cancels the whole hit -> Armor takes its share of what reaches Health (Prompt 74)
		// -> Health -> Second Wind if the hit would kill.
		const AGSPlayerState* OwnerPS = Cast<AGSPlayerState>(GetOwningActor());
		// Prompt 82, Momentum: the attacker's speed over running speed at this moment, on every source of a player's damage
		// (1 for enemies, who have no Momentum, and for damage to oneself). On top of the Damage stat already in the amount.
		const UAbilitySystemComponent* AttackerASC = Data.EffectSpec.GetContext().GetInstigatorAbilitySystemComponent();
		if (LocalDamage > 0.f && AttackerASC && AttackerASC != &Data.Target)
		{
			LocalDamage *= GSCombat::GetMomentumMultiplier(AttackerASC);
		}
		if (LocalDamage > 0.f)
		{
			UGSShieldComponent* ShieldComponent = OwnerPS ? OwnerPS->GetShieldComponent() : nullptr;
			if (ShieldComponent && ShieldComponent->TryAbsorbHit(LocalDamage, Data.EffectSpec.GetEffectContext().GetOriginalInstigator()))
			{
				if (AGSGameMode* BlockGameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AGSGameMode>() : nullptr)
				{
					BlockGameMode->HandlePlayerHitBlocked(Data.Target.GetAvatarActor()); // Prompt 89: the run log
				}
				return; // blocked: no Health lost (no damage taken, combo and no-damage bonus unaffected)
			}
			// Prompt 62: an enemy's riot shield takes a single-target hit from the front instead of the body.
			const AGSEnemyCharacter* Enemy = Cast<AGSEnemyCharacter>(GetOwningActor());
			UGSEnemyShieldComponent* RiotShield = Enemy ? Enemy->GetShieldComponent() : nullptr;
			if (RiotShield && RiotShield->TryBlockHit(Data.EffectSpec, LocalDamage))
			{
				return; // the shield took it: no Health lost
			}
			// Prompt 74: Armor (0 for enemies and a player without the card).
			LocalDamage *= 1.f - FMath::Clamp(GetArmor(), 0.f, MaxArmor);
		}

		if (LocalDamage > 0.f)
		{
			// Record the attacker before Health changes so health listeners (death) can read it.
			const FGameplayEffectContextHandle& Context = Data.EffectSpec.GetEffectContext();
			AActor* Causer = Context.GetEffectCauser();
			LastDamageInstigator = Causer ? Causer : Context.GetOriginalInstigator();

			const float OldHealth = GetHealth();
			const float NewHealth = FMath::Clamp(OldHealth - LocalDamage, 0.f, GetMaxHealth());

			// Second Wind: a killing blow takes the Health the player had, but Health goes straight to the restored share
			// (it never reaches 0, so nothing dies), then the component uses one up and makes the player invulnerable.
			UGSSecondWindComponent* SecondWind = OwnerPS ? OwnerPS->GetSecondWindComponent() : nullptr;
			const bool bSecondWind = OldHealth > 0.f && NewHealth <= 0.f && SecondWind && SecondWind->CanSave();
			{
				// Prompt 89: a death inside SetHealth counts this hit's source as its killing blow (the run log).
				const FGSKillSourceScope KillSource(GetWorld(), GSDamageSource::FromTags(Data.EffectSpec.GetDynamicAssetTags()));
				SetHealth(bSecondWind ? SecondWind->GetRestoredHealth(GetMaxHealth()) : NewHealth);
			}
			if (bSecondWind)
			{
				SecondWind->UseSecondWind(OldHealth, LastDamageInstigator.Get());
			}

			// Run stats: health actually removed by the hit (no overkill; a Second Wind's hit removed all the old Health).
			const float Applied = bSecondWind ? OldHealth : OldHealth - GetHealth();
			const UWorld* World = GetWorld();
			if (AGSGameMode* GameMode = World ? World->GetAuthGameMode<AGSGameMode>() : nullptr)
			{
				GameMode->HandleDamageApplied(Data.Target.GetAvatarActor(), LastDamageInstigator.Get(), Applied,
					GSDamageSource::FromTags(Data.EffectSpec.GetDynamicAssetTags()));
			}

			// A critical hit carries SetByCaller Data.Critical = 1, a triple hit 2 (GSCombat::RollCriticalHit; its damage is
			// already multiplied).
			const uint8 CritLevel = static_cast<uint8>(FMath::Clamp(FMath::RoundToInt(Data.EffectSpec.GetSetByCallerMagnitude(GSGameplayTags::Data_Critical, /*WarnIfNotFound*/ false, 0.f)), 0, 2));
			const bool bKilled = OldHealth > 0.f && GetHealth() <= 0.f;
			NotifyDamageDealt(Data, LocalDamage, CritLevel, bKilled);
		}
	}
	else if (Data.EvaluatedData.Attribute == GetHealthAttribute())
	{
		// PreAttributeChange only clamps the current value; clamp the base value too.
		SetHealth(FMath::Clamp(GetHealth(), 0.f, GetMaxHealth()));
	}
}

AGSPlayerController* UGSAttributeSet::FindAttackerController(const FGameplayEffectContextHandle& Context)
{
	// The effect causer (pawn) first, then the instigator (pawn or PlayerState).
	if (const APawn* CauserPawn = Cast<APawn>(Context.GetEffectCauser()))
	{
		if (AGSPlayerController* PC = Cast<AGSPlayerController>(CauserPawn->GetController()))
		{
			return PC;
		}
	}
	AActor* Instigator = Context.GetOriginalInstigator();
	if (const APlayerState* InstigatorPS = Cast<APlayerState>(Instigator))
	{
		return Cast<AGSPlayerController>(InstigatorPS->GetPlayerController());
	}
	if (const APawn* InstigatorPawn = Cast<APawn>(Instigator))
	{
		return Cast<AGSPlayerController>(InstigatorPawn->GetController());
	}
	return nullptr;
}

void UGSAttributeSet::NotifyDamageDealt(const FGameplayEffectModCallbackData& Data, float DamageAmount, uint8 CritLevel, bool bKilled) const
{
	const FGameplayEffectContextHandle& Context = Data.EffectSpec.GetEffectContext();
	AActor* TargetAvatar = Data.Target.GetAvatarActor();
	AGSPlayerController* AttackerPC = FindAttackerController(Context);

	// No feedback for self-damage (e.g. gs.Damage.Self).
	if (!AttackerPC || !TargetAvatar || AttackerPC->GetPawn() == TargetAvatar)
	{
		return;
	}

	const FHitResult* Hit = Context.GetHitResult();
	const FVector Location = Hit ? FVector(Hit->ImpactPoint) : TargetAvatar->GetActorLocation() + FVector(0.f, 0.f, 80.f);
	AttackerPC->ClientNotifyDamageDealt(Location, DamageAmount, CritLevel, bKilled);
}

void UGSAttributeSet::OnRep_Health(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UGSAttributeSet, Health, OldValue);
}

void UGSAttributeSet::OnRep_MaxHealth(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UGSAttributeSet, MaxHealth, OldValue);
}

void UGSAttributeSet::OnRep_MoveSpeed(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UGSAttributeSet, MoveSpeed, OldValue);
}

void UGSAttributeSet::OnRep_Damage(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UGSAttributeSet, Damage, OldValue);
}

void UGSAttributeSet::OnRep_FireRate(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UGSAttributeSet, FireRate, OldValue);
}

void UGSAttributeSet::OnRep_PickupRadius(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UGSAttributeSet, PickupRadius, OldValue);
}

void UGSAttributeSet::OnRep_XPGain(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UGSAttributeSet, XPGain, OldValue);
}

