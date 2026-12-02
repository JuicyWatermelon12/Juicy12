// BanditBaller
//
// Gameplay automation tests. Each test opens L_Town_Graybox in the editor if needed (the startup map is the hub,
// L_Hub_Graybox; Map.Hub opens that instead), starts PIE, waits for the local player, removes placed enemies so
// nothing interferes, runs its checks against the real GAS / weapon setup, and ends PIE.
//
// Run: Session Frontend > Automation > "BanditBaller", or `Automation RunTests BanditBaller`.
// Stop PIE before running.

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "AbilitySystemComponent.h"
#include "BanditBaller.h"
#include "Editor.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameplayEffect.h"
#include "GSAbilitySystemComponent.h"
#include "GSAttributeSet.h"
#include "GSCharacter.h"
#include "GSDebugLibrary.h"
#include "GSEnemyCharacter.h"
#include "Engine/GameViewportClient.h"
#include "Misc/PackageName.h"
#include "Camera/PlayerCameraManager.h"
#include "GSStartRunPortal.h"
#include "GSEnemyData.h"
#include "GSEnemyShieldComponent.h"
#include "GSGameplayAbility_EnemyFire.h"
#include "GSGameplayAbility_GrenadeThrow.h"
#include "GSGameplayAbility_SniperShot.h"
#include "GSGroundMarker.h"
#include "GSGameMode.h"
#include "GSGameplayTags.h"
#include "GSGameState.h"
#include "GSRoundSettings.h"
#include "GSRunRandom.h"
#include "GSRunStats.h"
#include "GSSpawnLocationFinder.h"
#include "GSSpawnSettings.h"
#include "GSWaveDirector.h"
#include "GSWaveSettings.h"
#include "GSCashPickup.h"
#include "GSCashPickupSubsystem.h"
#include "GSCashSettings.h"
#include "GSComboComponent.h"
#include "GSComboSettings.h"
#include "GSCrowdSettings.h"
#include "GSCrowdSubsystem.h"
#include "GSTarget.h"
#include "GSComboSettings.h"
#include "GSCombatSettings.h"
#include "GSRoundClearSettings.h"

#include "GSRunSummaryWidget.h"
#include "Components/Button.h"
#include "GSHubGameMode.h"
#include "GSTargetDummy.h"
#include "AbilitySystemGlobals.h"
#include "GSHUDWidget.h"
#include "GSSpawnTelegraph.h"
#include "HAL/IConsoleManager.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Materials/Material.h"
#include "AIController.h"
#include "BrainComponent.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "NavMesh/NavMeshBoundsVolume.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/WorldSettings.h"
#include "GSHealthComponent.h"
#include "GSPlayerController.h"
#include "GSPlayerState.h"
#include "GSProgressionComponent.h"
#include "GSXPCurve.h"
#include "GSLevelRewards.h"
#include "GSProfileSaveGame.h"
#include "GSProfileSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "GSGameplayEffects.h"
#include "GSGameplayAbility_Dash.h"
#include "GSGameplayAbility_Reload.h"
#include "GSGameplayAbility_Slide.h"
#include "GSAbilityIconWidget.h"
#include "GSCombatSettings.h"
#include "GSCriticalHit.h"
#include "GSGameplayAbility_Fire.h"
#include "GSWeapon.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/Skeleton.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "Blueprint/WidgetTree.h"
#include "GSMovementAbilitySettings.h"
#include "GSMovementSettings.h"
#include "Editor/EditorPerformanceSettings.h"
#include "GSFloatingGun.h"
#include "GSFloatingGunComponent.h"
#include "GSFloatingGunSettings.h"
#include "GSRazorCardsComponent.h"
#include "GSRazorCardsSettings.h"
#include "GSBarbedWireComponent.h"
#include "GSBarbedWireSettings.h"
#include "GSDynamiteComponent.h"
#include "GSDynamiteSettings.h"
#include "GSLobbedThrow.h"
#include "GSLuckyCoinComponent.h"
#include "GSLuckyCoinSettings.h"
#include "GSFirePatch.h"
#include "GSMolotovComponent.h"
#include "GSMolotovSettings.h"
#include "GSTomahawk.h"
#include "GSTomahawkComponent.h"
#include "GSTomahawkSettings.h"
#include "GSThrownSubsystem.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "GSFloatingShieldsComponent.h"
#include "GSProjectileSubsystem.h"
#include "GSSecondWindComponent.h"
#include "GSShieldComponent.h"
#include "GSUpgradeComponent.h"
#include "GSUpgradeData.h"
#include "GSUpgradePool.h"
#include "GSCollisionChannels.h"
#include "GSMapBoundary.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "GSUpgradeCardWidget.h"
#include "GSUpgradeChoiceWidget.h"
#include "GSUpgradeIconWidget.h"
#include "GSWeaponComponent.h"
#include "GSWeaponData.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationEditorCommon.h"

namespace GSTests
{
	constexpr EAutomationTestFlags TestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;
	constexpr double DefaultTimeout = 15.0;

	UWorld* GetPIEWorld()
	{
		return GEditor ? GEditor->PlayWorld.Get() : nullptr;
	}

	AGSPlayerController* GetPC()
	{
		UWorld* World = GetPIEWorld();
		return World ? Cast<AGSPlayerController>(World->GetFirstPlayerController()) : nullptr;
	}

	AGSCharacter* GetPlayer()
	{
		const AGSPlayerController* PC = GetPC();
		return PC ? Cast<AGSCharacter>(PC->GetPawn()) : nullptr;
	}

	UGSAbilitySystemComponent* GetPlayerASC()
	{
		const AGSPlayerController* PC = GetPC();
		const AGSPlayerState* PS = PC ? PC->GetPlayerState<AGSPlayerState>() : nullptr;
		return PS ? PS->GetGSAbilitySystemComponent() : nullptr;
	}

	float GetHealth(const UAbilitySystemComponent* ASC)
	{
		return ASC ? ASC->GetNumericAttribute(UGSAttributeSet::GetHealthAttribute()) : -1.f;
	}

	float GetMaxHealth(const UAbilitySystemComponent* ASC)
	{
		return ASC ? ASC->GetNumericAttribute(UGSAttributeSet::GetMaxHealthAttribute()) : -1.f;
	}

	/** Player spawned, stats initialized, weapon equipped and standing on the ground. */
	bool IsPlayerReady()
	{
		const AGSCharacter* Player = GetPlayer();
		const UGSAbilitySystemComponent* ASC = GetPlayerASC();
		const UGSWeaponComponent* Weapons = Player ? Player->GetWeaponComponent() : nullptr;
		return Player && ASC && GetMaxHealth(ASC) > 0.f && GetHealth(ASC) > 0.f
			&& Weapons && Weapons->GetCurrentWeaponData()
			&& !Player->GetCharacterMovement()->IsFalling();
	}

	void RemoveAllEnemies(UWorld* World)
	{
		TArray<AActor*> ToDestroy;
		for (TActorIterator<AGSEnemyCharacter> It(World); It; ++It)
		{
			ToDestroy.Add(*It);
		}
		for (AActor* Actor : ToDestroy)
		{
			if (AController* Controller = Cast<APawn>(Actor)->GetController())
			{
				Controller->Destroy();
			}
			Actor->Destroy();
		}
	}

	TSubclassOf<UGameplayEffect> GetDamageEffect()
	{
		return LoadClass<UGameplayEffect>(nullptr, TEXT("/Game/BanditBaller/Abilities/GE_Damage.GE_Damage_C"));
	}

	/** GE_Damage with SetByCaller Data.Damage = Amount, from Source (defaults to the target itself). */
	void ApplyDamage(UAbilitySystemComponent* Target, float Amount, UAbilitySystemComponent* Source = nullptr)
	{
		Source = Source ? Source : Target;
		const TSubclassOf<UGameplayEffect> DamageEffect = GetDamageEffect();
		if (!Target || !Source || !DamageEffect)
		{
			return;
		}
		FGameplayEffectSpecHandle Spec = Source->MakeOutgoingSpec(DamageEffect, 1.f, Source->MakeEffectContext());
		Spec.Data->SetSetByCallerMagnitude(GSGameplayTags::Data_Damage, Amount);
		Source->ApplyGameplayEffectSpecToTarget(*Spec.Data, Target);
	}

	/** Instant +Amount to Health (bypasses IncomingDamage) to exercise the MaxHealth clamp. */
	void ApplyHeal(UAbilitySystemComponent* Target, float Amount)
	{
		UGameplayEffect* Heal = NewObject<UGameplayEffect>(GetTransientPackage(), NAME_None, RF_Transient);
		Heal->DurationPolicy = EGameplayEffectDurationType::Instant;
		FGameplayModifierInfo& Mod = Heal->Modifiers.AddDefaulted_GetRef();
		Mod.Attribute = UGSAttributeSet::GetHealthAttribute();
		Mod.ModifierOp = EGameplayModOp::Additive;
		Mod.ModifierMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(Amount));
		Target->ApplyGameplayEffectToSelf(Heal, 1.f, Target->MakeEffectContext());
	}

	/**
	 * Level-ups open upgrade offers, and an open offer pauses the game. Tests that need the world to keep running after
	 * a level-up take the first choice of every offer (which unpauses). Returns how many were picked.
	 */
	int32 PickAllUpgradeOffers()
	{
		AGSGameMode* GameMode = GetPIEWorld() ? GetPIEWorld()->GetAuthGameMode<AGSGameMode>() : nullptr;
		AGSPlayerState* PS = GetPC() ? GetPC()->GetPlayerState<AGSPlayerState>() : nullptr;
		int32 Picked = 0;
		while (GameMode && PS && PS->GetUpgradeComponent()->HasOpenOffer() && GameMode->ChooseUpgrade(PS, 0))
		{
			++Picked;
		}
		return Picked;
	}

	/** Spawns one enemy near the player (server) for target-side tests. */
	AGSEnemyCharacter* SpawnTestEnemy()
	{
		UGSEnemyData* Data = UGSDebugLibrary::FindEnemyData(TEXT("BeatCop"));
		TArray<AGSEnemyCharacter*> Spawned = UGSDebugLibrary::SpawnEnemiesAround(GetPC(), Data, 1);
		return Spawned.Num() > 0 ? Spawned[0] : nullptr;
	}

	/** Spawns a BeatCop near the player and kills it as the player (it drops cash and an XP orb). */
	AGSEnemyCharacter* KillTestEnemyAsPlayer(FAutomationTestBase* Test)
	{
		AGSEnemyCharacter* Enemy = SpawnTestEnemy();
		UAbilitySystemComponent* EnemyASC = Enemy ? Enemy->GetAbilitySystemComponent() : nullptr;
		if (Test->TestNotNull(TEXT("Spawned enemy"), EnemyASC))
		{
			ApplyDamage(EnemyASC, GetMaxHealth(EnemyASC) + 100.f, GetPlayerASC());
		}
		return Enemy;
	}

	/** Enqueue: poll Predicate every frame until true; fail the test after Timeout seconds. */
	void WaitUntil(FAutomationTestBase* Test, const FString& What, TFunction<bool()> Predicate, double Timeout = DefaultTimeout)
	{
		TSharedRef<double> Start = MakeShared<double>(-1.0);
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([Test, What, Predicate, Timeout, Start]() -> bool
		{
			if (*Start < 0.0)
			{
				*Start = FPlatformTime::Seconds();
			}
			if (Predicate())
			{
				return true;
			}
			if (FPlatformTime::Seconds() - *Start > Timeout)
			{
				Test->AddError(FString::Printf(TEXT("Timed out after %.0fs waiting for: %s"), Timeout, *What));
				return true;
			}
			return false;
		}));
	}

	/** Enqueue a one-shot step. */
	void Step(TFunction<void()> Body)
	{
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([Body]() -> bool { Body(); return true; }));
	}

	/** The run map most tests play in, and the hub (the editor's startup map). */
	const FString TownMap = TEXT("/Game/BanditBaller/Maps/L_Town_Graybox");
	const FString HubMap = TEXT("/Game/BanditBaller/Maps/L_Hub_Graybox");

	/** Enqueue: open MapPath in the editor unless it already is the editor's map. */
	void OpenEditorMap(const FString& MapPath)
	{
		Step([MapPath]()
		{
			const UWorld* EditorWorld = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
			if (!EditorWorld || EditorWorld->GetOutermost()->GetName() != MapPath)
			{
				FAutomationEditorCommonUtils::LoadMap(MapPath);
			}
		});
	}

	/** Open MapPath (the town by default; the startup map is the hub), start PIE and wait for the player. */
	void BeginPIE(FAutomationTestBase* Test, const FString& MapPath = TownMap)
	{
		OpenEditorMap(MapPath);
		ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
		WaitUntil(Test, TEXT("PIE player ready (pawn, ASC, weapon, grounded)"), &IsPlayerReady, 30.0);
		// Prompt 61h: the run map builds the crowd's grid a few rows a frame during the countdown; tests start once it is done.
		WaitUntil(Test, TEXT("the crowd grid built (run map)"), []()
		{
			const UGSCrowdSubsystem* Crowd = GetPIEWorld() ? GetPIEWorld()->GetSubsystem<UGSCrowdSubsystem>() : nullptr;
			const AGSGameMode* RunMode = GetPIEWorld() ? GetPIEWorld()->GetAuthGameMode<AGSGameMode>() : nullptr;
			return !RunMode || !Crowd || Crowd->IsGridBuilt();
		}, 10.0);
		Step([]() { if (UWorld* World = GetPIEWorld()) { RemoveAllEnemies(World); } });
	}

	void EndPIE()
	{
		ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	}

	/** Enqueue: wait Seconds of PIE world time (defined with the economy helpers below). */
	void WaitWorldSeconds(FAutomationTestBase* Test, double Seconds);

	/** Enqueue: wait Seconds of real time (defined with the HUD helpers below). */
	void WaitRealSeconds(FAutomationTestBase* Test, double Seconds);

	/** Camera cvars (Prompt 61b; defined with the camera tests at the end). */
	void SetCameraCVar(const TCHAR* Name, float Value);
	void ResetCameraCVars();

	/** The PIE world's round GameMode (defined with the map helpers below). */
	AGSGameMode* GetGameMode();

	// --- Test speed (test-only; nothing here changes game rules or tuning assets) ---

	/** Editor throttling saved by SpeedUpWorld, put back by RestoreWorldSpeed. */
	bool GSavedThrottle = true;
	bool GThrottleSaved = false;

	/**
	 * Run the PIE world's game time Dilation x faster (world timers, phases, spawns, pickups, movement) and keep the
	 * frame rate up with the editor in the background (no CPU throttling), so each game-time step stays short. Rules
	 * are checked in game time, so they don't change. Real-time parts (widget animations, input locks) aren't sped up.
	 * Call RestoreWorldSpeed at the end of the test.
	 */
	void SpeedUpWorld(float Dilation)
	{
		UEditorPerformanceSettings* Perf = GetMutableDefault<UEditorPerformanceSettings>();
		if (!GThrottleSaved)
		{
			GSavedThrottle = Perf->bThrottleCPUWhenNotForeground;
			GThrottleSaved = true;
		}
		Perf->bThrottleCPUWhenNotForeground = false;
		if (UWorld* World = GetPIEWorld())
		{
			World->GetWorldSettings()->SetTimeDilation(Dilation);
		}
	}

	void RestoreWorldSpeed()
	{
		if (GThrottleSaved)
		{
			GetMutableDefault<UEditorPerformanceSettings>()->bThrottleCPUWhenNotForeground = GSavedThrottle;
			GThrottleSaved = false;
		}
		if (UWorld* World = GetPIEWorld())
		{
			World->GetWorldSettings()->SetTimeDilation(1.f);
		}
	}

	/** Set a float tuning property (EditDefaultsOnly, often protected) on one object, e.g. a widget's durations. */
	bool SetFloatProperty(UObject* Object, FName Name, float Value)
	{
		FFloatProperty* Property = Object ? FindFProperty<FFloatProperty>(Object->GetClass(), Name) : nullptr;
		if (Property)
		{
			Property->SetPropertyValue_InContainer(Object, Value);
		}
		return Property != nullptr;
	}

	/**
	 * Prompt 59: a copy of the GameMode's round settings, set as its override (cleared by the next PIE's new GameMode).
	 * Tests that check one round alone use RollOverShare 0 (and no time limit), so the next round starts only at the full
	 * clear (Prompt 61h: the roll-over rule is a share of the round and a time limit).
	 */
	UGSRoundSettings* OverrideRoundSettings(float RollOverShare, float RoundTimeLimit = 100000.f)
	{
		AGSGameMode* GameMode = GetGameMode();
		if (!GameMode)
		{
			return nullptr;
		}
		UGSRoundSettings* Copy = DuplicateObject<UGSRoundSettings>(&GameMode->GetRoundSettings(), GetTransientPackage());
		Copy->RollOverShare = RollOverShare;
		Copy->RoundTimeLimit = RoundTimeLimit;
		GameMode->SetRoundSettingsOverride(Copy);
		return Copy;
	}

	/** Send every pickup on the ground to the player now (what a round's clear does; was "enter RoundClear"). */
	void VacuumAllPickups()
	{
		if (UWorld* World = GetPIEWorld())
		{
			if (UGSCashPickupSubsystem* Pickups = World->GetSubsystem<UGSCashPickupSubsystem>())
			{
				Pickups->VacuumAll();
			}
		}
	}
}

using namespace GSTests;

// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSDamageReducesHealthTest, "BanditBaller.GAS.DamageReducesHealth", GSTests::TestFlags)
bool FGSDamageReducesHealthTest::RunTest(const FString& Parameters)
{
	BeginPIE(this);
	Step([this]()
	{
		UGSAbilitySystemComponent* ASC = GetPlayerASC();
		if (!TestNotNull(TEXT("Player ASC"), ASC))
		{
			return;
		}
		const float Before = GetHealth(ASC);
		ApplyDamage(ASC, 25.f);
		TestEqual(TEXT("Health after 25 damage"), GetHealth(ASC), Before - 25.f, 0.01f);
	});
	EndPIE();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSHealthClampsTest, "BanditBaller.GAS.HealthClampsToZeroAndMax", GSTests::TestFlags)
bool FGSHealthClampsTest::RunTest(const FString& Parameters)
{
	BeginPIE(this);
	Step([this]()
	{
		AGSEnemyCharacter* Enemy = SpawnTestEnemy();
		UAbilitySystemComponent* ASC = Enemy ? Enemy->GetAbilitySystemComponent() : nullptr;
		if (!TestNotNull(TEXT("Spawned enemy ASC"), ASC))
		{
			return;
		}
		const float Max = GetMaxHealth(ASC);
		TestTrue(TEXT("Enemy MaxHealth initialized"), Max > 0.f);

		// Heal well past MaxHealth from below it.
		ApplyDamage(ASC, Max * 0.5f);
		ApplyHeal(ASC, Max * 10.f);
		TestEqual(TEXT("Health clamps at MaxHealth after overheal"), GetHealth(ASC), Max, 0.01f);
		TestEqual(TEXT("Health base value clamps at MaxHealth"), ASC->GetNumericAttributeBase(UGSAttributeSet::GetHealthAttribute()), Max, 0.01f);

		// Overkill damage stops at zero.
		ApplyDamage(ASC, Max * 10.f);
		TestEqual(TEXT("Health clamps at 0 after overkill"), GetHealth(ASC), 0.f, 0.01f);
	});
	EndPIE();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSDeathAddsDeadTagTest, "BanditBaller.GAS.DeathAddsStateDead", GSTests::TestFlags)
bool FGSDeathAddsDeadTagTest::RunTest(const FString& Parameters)
{
	BeginPIE(this);
	Step([this]()
	{
		AGSEnemyCharacter* Enemy = SpawnTestEnemy();
		UAbilitySystemComponent* ASC = Enemy ? Enemy->GetAbilitySystemComponent() : nullptr;
		if (!TestNotNull(TEXT("Spawned enemy ASC"), ASC))
		{
			return;
		}
		TestFalse(TEXT("Alive enemy has no State.Dead"), ASC->HasMatchingGameplayTag(GSGameplayTags::State_Dead));

		ApplyDamage(ASC, GetMaxHealth(ASC) + 100.f, GetPlayerASC());
		TestTrue(TEXT("State.Dead added on death"), ASC->HasMatchingGameplayTag(GSGameplayTags::State_Dead));
		TestTrue(TEXT("Health component reports dead"), Enemy->GetHealthComponent() && Enemy->GetHealthComponent()->IsDead());

		// Damage effects are blocked once dead (GE requirement ignores State.Dead).
		ApplyDamage(ASC, 10.f);
		TestEqual(TEXT("Dead enemy stays at 0 health"), GetHealth(ASC), 0.f, 0.01f);
	});
	EndPIE();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSFireAndReloadTest, "BanditBaller.Weapons.FireConsumesAmmoReloadRefills", GSTests::TestFlags)
bool FGSFireAndReloadTest::RunTest(const FString& Parameters)
{
	BeginPIE(this);

	TSharedRef<int32> AmmoBefore = MakeShared<int32>(0);
	Step([this, AmmoBefore]()
	{
		const AGSCharacter* Player = GetPlayer();
		UGSWeaponComponent* Weapons = Player ? Player->GetWeaponComponent() : nullptr;
		UGSAbilitySystemComponent* ASC = GetPlayerASC();
		if (!TestNotNull(TEXT("Weapon component"), Weapons) || !TestNotNull(TEXT("Player ASC"), ASC))
		{
			return;
		}
		*AmmoBefore = Weapons->GetCurrentAmmo();
		TestEqual(TEXT("Magazine starts full"), *AmmoBefore, Weapons->GetCurrentWeaponData()->MagazineSize);

		// One tap of the fire input.
		ASC->AbilityInputTagPressed(GSGameplayTags::Ability_Fire);
		ASC->AbilityInputTagReleased(GSGameplayTags::Ability_Fire);
	});
	WaitUntil(this, TEXT("ammo to drop after firing"), [AmmoBefore]()
	{
		const AGSCharacter* Player = GetPlayer();
		return Player && Player->GetWeaponComponent()->GetCurrentAmmo() < *AmmoBefore;
	});
	// Reload is blocked by State.Firing (the refire window), so wait for it to clear first.
	WaitUntil(this, TEXT("State.Firing to clear after the shot"), []()
	{
		return !GetPlayerASC()->HasMatchingGameplayTag(GSGameplayTags::State_Firing);
	}, 5.0);
	Step([this, AmmoBefore]()
	{
		UGSWeaponComponent* Weapons = GetPlayer()->GetWeaponComponent();
		TestEqual(TEXT("One tap consumes one round"), Weapons->GetCurrentAmmo(), *AmmoBefore - 1);

		UGSAbilitySystemComponent* ASC = GetPlayerASC();
		ASC->AbilityInputTagPressed(GSGameplayTags::Ability_Reload);
		ASC->AbilityInputTagReleased(GSGameplayTags::Ability_Reload);
		TestTrue(TEXT("Reload started (State.Reloading)"), ASC->HasMatchingGameplayTag(GSGameplayTags::State_Reloading));
	});
	WaitUntil(this, TEXT("reload to refill the magazine"), []()
	{
		const AGSCharacter* Player = GetPlayer();
		const UGSWeaponComponent* Weapons = Player ? Player->GetWeaponComponent() : nullptr;
		return Weapons && Weapons->GetCurrentAmmo() == Weapons->GetCurrentWeaponData()->MagazineSize;
	});
	Step([this]()
	{
		TestFalse(TEXT("State.Reloading cleared after reload"), GetPlayerASC()->HasMatchingGameplayTag(GSGameplayTags::State_Reloading));
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// Held fire: a full-auto burst keeps an exact shot schedule inside GA_Fire
// ---------------------------------------------------------------------------

namespace GSTests
{
	int32 GetPlayerAmmo()
	{
		const AGSCharacter* Player = GetPlayer();
		const UGSWeaponComponent* Weapons = Player ? Player->GetWeaponComponent() : nullptr;
		return Weapons ? Weapons->GetCurrentAmmo() : -1;
	}

	/** The equipped weapon's magazine for the player (MagazineSize x MagazineSizeMultiplier, rounded up). */
	int32 GetPlayerMagazineSize()
	{
		const AGSCharacter* Player = GetPlayer();
		return Player ? Player->GetWeaponComponent()->GetCurrentMagazineSize() : -1;
	}

	bool IsPlayerFiring()
	{
		const UGSAbilitySystemComponent* ASC = GetPlayerASC();
		return ASC && ASC->HasMatchingGameplayTag(GSGameplayTags::State_Firing);
	}

	bool IsPlayerReloading()
	{
		const UGSAbilitySystemComponent* ASC = GetPlayerASC();
		return ASC && ASC->HasMatchingGameplayTag(GSGameplayTags::State_Reloading);
	}

	/** The equipped weapon's refire interval at the player's FireRate now (game time). */
	double GetPlayerRefireInterval()
	{
		const AGSCharacter* Player = GetPlayer();
		const UGSWeaponData* Data = Player ? Player->GetWeaponComponent()->GetCurrentWeaponData() : nullptr;
		const UGSAbilitySystemComponent* ASC = GetPlayerASC();
		return Data && ASC ? Data->GetRefireInterval(ASC->GetNumericAttribute(UGSAttributeSet::GetFireRateAttribute())) : 0.0;
	}

	void TapInput(const FGameplayTag& InputTag)
	{
		GetPlayerASC()->AbilityInputTagPressed(InputTag);
		GetPlayerASC()->AbilityInputTagReleased(InputTag);
	}

	void ReleaseFire()
	{
		GetPlayerASC()->AbilityInputTagReleased(GSGameplayTags::Ability_Fire);
	}

	/**
	 * A held burst, watched once a frame. The first shot fires on the press; GA_Fire then schedules each shot one refire
	 * interval after the previous shot's scheduled time. So by world time T the burst has fired exactly
	 * ScheduleShots + floor((T - ScheduleStart) / Interval) shots, whatever the frame rate.
	 */
	struct FHeldBurst
	{
		int32 StartAmmo = 0;
		int32 Shots = 0;
		double PressTime = 0.0;
		/** Scheduled time of shot number ScheduleShots (the press, or the last shot before an interval change). */
		double ScheduleStart = 0.0;
		int32 ScheduleShots = 1;
		double Interval = 0.0;
		/** World time of the frame the latest shot was seen in. */
		double LastSeen = 0.0;
		double LastPoll = 0.0;
		/** Longest frame (game time) seen while watching. */
		double MaxFrame = 0.0;
		int32 MaxShotsInOneFrame = 0;
		int32 OffSchedule = 0;
		FString FirstOffSchedule;

		/** Shots the schedule allows by Now (a shot due within 1 ms of Now may or may not have fired yet). */
		void GetExpectedShots(double Now, int32& OutLow, int32& OutHigh) const
		{
			OutLow = ScheduleShots + FMath::FloorToInt((Now - ScheduleStart - 1e-3) / Interval);
			OutHigh = ScheduleShots + FMath::FloorToInt((Now - ScheduleStart + 1e-3) / Interval);
		}

		/** When the next shot is due. */
		double GetNextDue() const { return ScheduleStart + (Shots - ScheduleShots + 1) * Interval; }

		/** Average interval from ScheduleStart's shot to the frame the latest shot was seen in. */
		double GetAverageInterval() const
		{
			const int32 Count = Shots - ScheduleShots;
			return Count > 0 ? (LastSeen - ScheduleStart) / Count : 0.0;
		}

		/** The latest shot is seen at most one frame late, spread over the measured intervals. */
		double GetAverageTolerance() const { return MaxFrame / FMath::Max(Shots - ScheduleShots, 1) + 1e-4; }

		/** FireRate changed after the latest shot: later shots follow NewInterval from that shot's scheduled time. */
		void ChangeInterval(double NewInterval)
		{
			ScheduleStart += (Shots - ScheduleShots) * Interval;
			ScheduleShots = Shots;
			Interval = NewInterval;
		}
	};

	/** Once a frame while the burst runs: count new shots and check the count against the schedule. */
	void PollBurst(FHeldBurst& Burst)
	{
		const double Now = GetPIEWorld()->GetTimeSeconds();
		Burst.MaxFrame = FMath::Max(Burst.MaxFrame, Now - Burst.LastPoll);
		Burst.LastPoll = Now;
		const int32 Shots = Burst.StartAmmo - GetPlayerAmmo();
		if (Shots > Burst.Shots)
		{
			Burst.MaxShotsInOneFrame = FMath::Max(Burst.MaxShotsInOneFrame, Shots - Burst.Shots);
			Burst.LastSeen = Now;
		}
		Burst.Shots = Shots;

		int32 Low = 0, High = 0;
		Burst.GetExpectedShots(Now, Low, High);
		if ((Shots < Low || Shots > High) && Burst.OffSchedule++ == 0)
		{
			Burst.FirstOffSchedule = FString::Printf(TEXT("%d shots %.4f s after the press, expected %d-%d"), Shots, Now - Burst.PressTime, Low, High);
		}
	}

	/** Press and hold fire (the first shot fires on the press) and start watching the burst. */
	void PressAndHoldFire(FHeldBurst& Burst)
	{
		const double Now = GetPIEWorld()->GetTimeSeconds();
		Burst = FHeldBurst();
		Burst.StartAmmo = GetPlayerAmmo();
		Burst.Interval = GetPlayerRefireInterval();
		Burst.PressTime = Burst.ScheduleStart = Burst.LastPoll = Now;
		GetPlayerASC()->AbilityInputTagPressed(GSGameplayTags::Ability_Fire);
		PollBurst(Burst);
	}

	void EnqueueHoldFire(TSharedRef<FHeldBurst> Burst)
	{
		Step([Burst]() { PressAndHoldFire(*Burst); });
	}

	/** Enqueue: keep fire held until the burst has fired Shots shots, checking the schedule every frame. */
	void EnqueueWaitShots(FAutomationTestBase* Test, TSharedRef<FHeldBurst> Burst, int32 Shots)
	{
		WaitUntil(Test, FString::Printf(TEXT("%d shots with fire held"), Shots), [Burst, Shots]()
		{
			PollBurst(*Burst);
			return Burst->Shots >= Shots;
		});
	}

	/** The burst kept to its schedule every frame, and its average interval is Expected (within a frame over the burst). */
	void CheckBurst(FAutomationTestBase* Test, const FHeldBurst& Burst, const FString& What, double Expected)
	{
		Test->TestEqual(*FString::Printf(TEXT("%s: the shot count matched the schedule in every frame%s%s"), *What,
			Burst.OffSchedule > 0 ? TEXT("; first miss: ") : TEXT(""), *Burst.FirstOffSchedule), Burst.OffSchedule, 0);
		const double Average = Burst.GetAverageInterval();
		Test->AddInfo(FString::Printf(TEXT("%s: %d shots, %.4f s apart on average (refire %.4f s; longest frame %.4f s, up to %d shots in one frame)"),
			*What, Burst.Shots, Average, Expected, Burst.MaxFrame, Burst.MaxShotsInOneFrame));
		Test->TestEqual(*FString::Printf(TEXT("%s: average interval over the burst"), *What), Average, Expected, Burst.GetAverageTolerance());
	}

	/** State a held-fire step waits on: when firing ended, and the last frame it was still on. */
	struct FFireEnd
	{
		double Due = 0.0;
		double LastFiring = 0.0;
		double Ended = -1.0;
		int32 Ammo = 0;
	};

	/** Enqueue: wait until State.Firing ends, remembering the frame it ended in and the last frame before it. */
	void EnqueueWaitFireEnd(FAutomationTestBase* Test, const FString& What, TSharedRef<FFireEnd> End, TFunction<void()> OnEnded = nullptr)
	{
		WaitUntil(Test, What, [End, OnEnded]()
		{
			const double Now = GetPIEWorld()->GetTimeSeconds();
			if (IsPlayerFiring())
			{
				End->LastFiring = Now;
				return false;
			}
			End->Ended = Now;
			if (OnEnded)
			{
				OnEnded();
			}
			return true;
		});
	}

	/** Firing ended in the first frame at or after End.Due (it was still on in the frame before). */
	void CheckEndedAtDue(FAutomationTestBase* Test, const FFireEnd& End, const FString& What)
	{
		Test->AddInfo(FString::Printf(TEXT("%s: due %.4f, still firing at %.4f, ended at %.4f"), *What, End.Due, End.LastFiring, End.Ended));
		Test->TestTrue(*FString::Printf(TEXT("%s: State.Firing lasted until the next shot's due time, not longer"), *What),
			End.LastFiring < End.Due + 1e-3 && End.Ended >= End.Due - 1e-3);
	}

	/** Enqueue: once firing has ended, reload the magazine to full. */
	void EnqueueReloadToFull(FAutomationTestBase* Test)
	{
		WaitUntil(Test, TEXT("firing to end before reloading"), []() { return !IsPlayerFiring(); });
		Step([]()
		{
			if (GetPlayerAmmo() < GetPlayerMagazineSize())
			{
				TapInput(GSGameplayTags::Ability_Reload);
			}
		});
		WaitUntil(Test, TEXT("a full magazine"), []() { return !IsPlayerReloading() && GetPlayerAmmo() == GetPlayerMagazineSize(); });
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSHeldFireTest, "BanditBaller.Weapons.HeldFire", GSTests::TestFlags)
bool FGSHeldFireTest::RunTest(const FString& Parameters)
{
	BeginPIE(this);

	struct FState
	{
		double Interval = 0.0;
		int32 AmmoBefore = 0;
		bool bReloadRefusedWhileFiring = false;
		bool bReloadRightAfter = false;
		double PausedTime = 0.0;
		int32 PausedAmmo = 0;
	};
	TSharedRef<FState> S = MakeShared<FState>();
	TSharedRef<FHeldBurst> Burst = MakeShared<FHeldBurst>();
	TSharedRef<FFireEnd> End = MakeShared<FFireEnd>();

	// The rifle at FireRate 1. Game time runs x4: the schedule is checked in game time, so that changes nothing.
	Step([this, S]()
	{
		SpeedUpWorld(4.f);
		GetGameMode()->SetRoundTimerPaused(true); // stay in PreRound: no enemies
		UGSDebugLibrary::SetGodMode(GetPC(), true);
		UGSDebugLibrary::GiveWeaponTo(GetPC(), UGSDebugLibrary::FindWeaponData(TEXT("Rifle"))); // Prompt 66b: a run starts with the pistol only

		const UGSWeaponData* Rifle = GetPlayer()->GetWeaponComponent()->GetCurrentWeaponData();
		if (!TestNotNull(TEXT("A weapon is equipped"), Rifle))
		{
			return;
		}
		TestTrue(TEXT("The rifle is full auto"), Rifle->FireMode == EGSFireMode::FullAuto);
		TestEqual(TEXT("The rifle fires 600 rounds a minute"), Rifle->FireRateRPM, 600.f);
		S->Interval = GetPlayerRefireInterval();
		TestEqual(TEXT("Rifle refire interval at FireRate 1: 0.100 s"), S->Interval, 0.1, 1e-6);
		TestEqual(TEXT("Magazine full"), GetPlayerAmmo(), Rifle->MagazineSize);
	});

	// 1) Hold for 6 shots: exact schedule, reload refused while firing. Release: no further shot, State.Firing lasts
	//    until the 7th shot would have been due, and a reload works in that very frame.
	EnqueueHoldFire(Burst);
	Step([S]()
	{
		TapInput(GSGameplayTags::Ability_Reload);
		S->bReloadRefusedWhileFiring = IsPlayerFiring() && !IsPlayerReloading();
	});
	EnqueueWaitShots(this, Burst, 6);
	Step([Burst, End]()
	{
		PollBurst(*Burst);
		ReleaseFire();
		End->Due = Burst->GetNextDue();
		End->Ammo = GetPlayerAmmo();
	});
	EnqueueWaitFireEnd(this, TEXT("State.Firing to end after the release"), End, [S]()
	{
		TapInput(GSGameplayTags::Ability_Reload);
		S->bReloadRightAfter = IsPlayerReloading();
	});
	Step([this, S, Burst, End]()
	{
		TestTrue(TEXT("Reload is refused during a burst (State.Firing)"), S->bReloadRefusedWhileFiring);
		CheckBurst(this, *Burst, TEXT("Held rifle burst"), S->Interval);
		TestEqual(TEXT("Released after 6 shots"), Burst->Shots, 6);
		TestEqual(TEXT("Release: no shot after the release"), GetPlayerAmmo(), End->Ammo);
		CheckEndedAtDue(this, *End, TEXT("Release"));
		TestTrue(TEXT("Reload starts in the frame firing ends"), S->bReloadRightAfter);
	});
	WaitUntil(this, TEXT("the reload to refill the magazine"), []() { return !IsPlayerReloading() && GetPlayerAmmo() == GetPlayerMagazineSize(); });

	// 2) Hold through the whole magazine: exact schedule to the last round; the auto-reload starts when the next shot
	//    would have been due; with fire still held, firing resumes after the reload.
	EnqueueHoldFire(Burst);
	WaitUntil(this, TEXT("the magazine to run empty with fire held"), [Burst]()
	{
		PollBurst(*Burst);
		return GetPlayerAmmo() == 0;
	});
	Step([Burst, End]() { End->Due = Burst->GetNextDue(); End->Ammo = 0; });
	EnqueueWaitFireEnd(this, TEXT("the empty burst to end"), End);
	Step([this, Burst, End, S]()
	{
		CheckBurst(this, *Burst, TEXT("A whole magazine held"), S->Interval);
		TestEqual(TEXT("Empty: every round fired"), Burst->Shots, GetPlayerMagazineSize());
		CheckEndedAtDue(this, *End, TEXT("Empty magazine"));
		TestTrue(TEXT("Empty magazine: the auto-reload started"), IsPlayerReloading());
	});
	WaitUntil(this, TEXT("held fire to resume after the auto-reload"), []()
	{
		const int32 Ammo = GetPlayerAmmo();
		return !IsPlayerReloading() && Ammo > 0 && Ammo < GetPlayerMagazineSize();
	});
	Step([]() { ReleaseFire(); });
	EnqueueReloadToFull(this);

	// 3) A FireRate change mid-burst applies from the next shot: 4 shots at FireRate 1, Fire Rate x10 (1.8), 12 more.
	EnqueueHoldFire(Burst);
	EnqueueWaitShots(this, Burst, 4);
	Step([this, S, Burst]()
	{
		PollBurst(*Burst);
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("FireRate"), TEXT("10") });
		TestEqual(TEXT("FireRate 1.8 mid-burst"), GetPlayerASC()->GetNumericAttribute(UGSAttributeSet::GetFireRateAttribute()), 1.8f, 0.001f);
		Burst->ChangeInterval(GetPlayerRefireInterval());
	});
	EnqueueWaitShots(this, Burst, 16);
	Step([this, S, Burst]()
	{
		ReleaseFire();
		CheckBurst(this, *Burst, TEXT("After a mid-burst FireRate change to 1.8"), S->Interval / 1.8);
	});
	EnqueueReloadToFull(this);

	// 4) Slow frames: game time x16 makes every frame longer than the 0.0556 s interval. Each frame fires the shots it
	//    owes, so the count still matches the schedule and the average stays exact.
	Step([]() { SpeedUpWorld(16.f); });
	EnqueueHoldFire(Burst);
	EnqueueWaitShots(this, Burst, 20);
	Step([this, S, Burst]()
	{
		ReleaseFire();
		SpeedUpWorld(4.f);
		CheckBurst(this, *Burst, TEXT("Frames longer than the refire interval"), S->Interval / 1.8);
		TestTrue(FString::Printf(TEXT("Setup: frames (up to %.3f s) longer than the interval"), Burst->MaxFrame), Burst->MaxFrame > Burst->Interval);
		TestTrue(TEXT("A slow frame fired more than one shot (catch-up)"), Burst->MaxShotsInOneFrame >= 2);
	});

	// Back to FireRate 1 for the rest (a new run removes the upgrade).
	WaitUntil(this, TEXT("firing to end"), []() { return !IsPlayerFiring(); });
	Step([this]()
	{
		GetGameMode()->RestartRunWithSeed(77);
		GetGameMode()->SetRoundTimerPaused(true);
		TestEqual(TEXT("New run: FireRate 1"), GetPlayerASC()->GetNumericAttribute(UGSAttributeSet::GetFireRateAttribute()), 1.f, 0.001f);
	});
	EnqueueReloadToFull(this);

	// 5) The game pause pauses a burst: no shot and no game time while paused; the schedule carries on after.
	EnqueueHoldFire(Burst);
	EnqueueWaitShots(this, Burst, 3);
	Step([S, Burst]()
	{
		PollBurst(*Burst);
		UGameplayStatics::SetGamePaused(GetPIEWorld(), true);
		S->PausedTime = GetPIEWorld()->GetTimeSeconds();
		S->PausedAmmo = GetPlayerAmmo();
	});
	WaitRealSeconds(this, 0.3);
	Step([this, S, Burst]()
	{
		TestTrue(TEXT("Pause: the game is paused"), GetPIEWorld()->IsPaused());
		TestEqual(TEXT("Pause: no shot while paused"), GetPlayerAmmo(), S->PausedAmmo);
		TestEqual(TEXT("Pause: game time stood still"), GetPIEWorld()->GetTimeSeconds(), S->PausedTime, 1e-6);
		TestTrue(TEXT("Pause: the burst is still on"), IsPlayerFiring());
		UGameplayStatics::SetGamePaused(GetPIEWorld(), false);
		Burst->LastPoll = GetPIEWorld()->GetTimeSeconds();
	});
	EnqueueWaitShots(this, Burst, 8);
	Step([this, S, Burst]()
	{
		ReleaseFire();
		CheckBurst(this, *Burst, TEXT("A burst across a pause"), S->Interval);
	});
	EnqueueReloadToFull(this);

	// 6) A safe zone starting mid-burst stops it when the next shot is due; leaving it with fire still held resumes.
	EnqueueHoldFire(Burst);
	EnqueueWaitShots(this, Burst, 3);
	Step([S, Burst, End]()
	{
		PollBurst(*Burst);
		GetPlayerASC()->AddLooseGameplayTag(GSGameplayTags::State_SafeZone);
		End->Due = Burst->GetNextDue();
		End->Ammo = GetPlayerAmmo();
	});
	EnqueueWaitFireEnd(this, TEXT("the burst to stop in the safe zone"), End);
	WaitWorldSeconds(this, 0.5);
	Step([this, End]()
	{
		CheckEndedAtDue(this, *End, TEXT("Safe zone"));
		TestEqual(TEXT("Safe zone: no shot after it started"), GetPlayerAmmo(), End->Ammo);
		TestFalse(TEXT("Safe zone: held fire doesn't start a new burst"), IsPlayerFiring());
		TestFalse(TEXT("Safe zone: no reload"), IsPlayerReloading());
		GetPlayerASC()->RemoveLooseGameplayTag(GSGameplayTags::State_SafeZone);
	});
	WaitUntil(this, TEXT("held fire to resume after the safe zone"), [End]() { return GetPlayerAmmo() < End->Ammo; });
	Step([]() { ReleaseFire(); });

	// 7) Semi-auto (pistol): one shot per press however long it is held; a second press inside the refire interval
	//    does nothing; the next press after it fires.
	WaitUntil(this, TEXT("firing to end"), []() { return !IsPlayerFiring(); });
	Step([this, S]()
	{
		UGSDebugLibrary::GiveWeaponTo(GetPC(), UGSDebugLibrary::FindWeaponData(TEXT("Pistol")));
		const UGSWeaponData* Pistol = GetPlayer()->GetWeaponComponent()->GetCurrentWeaponData();
		TestTrue(TEXT("The pistol is semi-auto"), Pistol && Pistol->FireMode == EGSFireMode::SemiAuto);
		S->AmmoBefore = GetPlayerAmmo();
		GetPlayerASC()->AbilityInputTagPressed(GSGameplayTags::Ability_Fire);
	});
	WaitWorldSeconds(this, 0.7); // more than three pistol refire intervals, fire held
	Step([this, S]()
	{
		TestEqual(TEXT("Semi-auto held: one shot"), GetPlayerAmmo(), S->AmmoBefore - 1);
		TestFalse(TEXT("Semi-auto held: firing ended after the refire interval"), IsPlayerFiring());
		ReleaseFire();
		TapInput(GSGameplayTags::Ability_Fire);
		TapInput(GSGameplayTags::Ability_Fire);
		TestEqual(TEXT("Semi-auto double tap: one shot"), GetPlayerAmmo(), S->AmmoBefore - 2);
	});
	WaitUntil(this, TEXT("firing to end"), []() { return !IsPlayerFiring(); });
	Step([this, S]()
	{
		TapInput(GSGameplayTags::Ability_Fire);
		TestEqual(TEXT("Semi-auto: the next press after the interval fires"), GetPlayerAmmo(), S->AmmoBefore - 3);
	});
	WaitUntil(this, TEXT("firing to end"), []() { return !IsPlayerFiring(); });

	// 8) Death during a burst ends it at once: no shot, no reload.
	Step([this]()
	{
		UGSDebugLibrary::GiveWeaponTo(GetPC(), UGSDebugLibrary::FindWeaponData(TEXT("Rifle")));
		TestTrue(TEXT("The rifle again"), GetPlayer()->GetWeaponComponent()->GetCurrentWeaponData()->FireMode == EGSFireMode::FullAuto);
		UGSDebugLibrary::SetGodMode(GetPC(), false);
	});
	EnqueueHoldFire(Burst);
	EnqueueWaitShots(this, Burst, 3);
	Step([this, S, Burst]()
	{
		PollBurst(*Burst);
		S->AmmoBefore = GetPlayerAmmo();
		ApplyDamage(GetPlayerASC(), 100000.f);
		TestTrue(TEXT("Death: the player is dead"), GetPlayerASC()->HasMatchingGameplayTag(GSGameplayTags::State_Dead));
		TestFalse(TEXT("Death: the burst ended at once"), IsPlayerFiring());
	});
	WaitWorldSeconds(this, 0.5);
	Step([this, S]()
	{
		TestEqual(TEXT("Death: no shot after death"), GetPlayerAmmo(), S->AmmoBefore);
		TestFalse(TEXT("Death: no reload"), IsPlayerReloading());
		ReleaseFire();
		RestoreWorldSpeed();
	});
	EndPIE();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSDashInvulnerabilityTest, "BanditBaller.Abilities.DashInvulnerabilityBlocksDamage", GSTests::TestFlags)
bool FGSDashInvulnerabilityTest::RunTest(const FString& Parameters)
{
	BeginPIE(this);
	Step([]()
	{
		// Prompt 61d: the dash is earned; one Dash Charge pick gives the charge this test dashes with.
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("DashCharge") });
		UGSAbilitySystemComponent* ASC = GetPlayerASC();
		ASC->AbilityInputTagPressed(GSGameplayTags::Ability_Dash);
		ASC->AbilityInputTagReleased(GSGameplayTags::Ability_Dash);
	});
	WaitUntil(this, TEXT("dash to grant State.Invulnerable"), []()
	{
		return GetPlayerASC()->HasMatchingGameplayTag(GSGameplayTags::State_Invulnerable);
	}, 3.0);
	Step([this]()
	{
		UGSAbilitySystemComponent* ASC = GetPlayerASC();
		if (!ASC->HasMatchingGameplayTag(GSGameplayTags::State_Invulnerable))
		{
			return;
		}
		const float Before = GetHealth(ASC);
		ApplyDamage(ASC, 25.f);
		TestEqual(TEXT("Damage during dash i-frames is ignored"), GetHealth(ASC), Before, 0.01f);
	});
	WaitUntil(this, TEXT("i-frames to expire"), []()
	{
		return !GetPlayerASC()->HasMatchingGameplayTag(GSGameplayTags::State_Invulnerable);
	}, 5.0);
	Step([this]()
	{
		// Control: the same damage lands once the window is over.
		UGSAbilitySystemComponent* ASC = GetPlayerASC();
		const float Before = GetHealth(ASC);
		ApplyDamage(ASC, 25.f);
		TestEqual(TEXT("Damage after i-frames applies"), GetHealth(ASC), Before - 25.f, 0.01f);
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// Map: town tags, Market District sublevel and area travel
// ---------------------------------------------------------------------------

namespace GSTests
{
	int32 CountTagged(const UWorld* World, FName Tag)
	{
		int32 Count = 0;
		for (TActorIterator<AActor> It(World); It; ++It)
		{
			Count += It->ActorHasTag(Tag) ? 1 : 0;
		}
		return Count;
	}

	bool IsOnNavMesh(const UWorld* World, const FVector& Location)
	{
		const UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
		FNavLocation Out;
		return NavSys && NavSys->ProjectPointToNavigation(Location, Out, FVector(500.f, 500.f, 1000.f));
	}

	/** First actor with Tag in World (nullptr if none). */
	const AActor* FindTagged(const UWorld* World, FName Tag)
	{
		for (TActorIterator<AActor> It(World); It; ++It)
		{
			if (It->ActorHasTag(Tag))
			{
				return *It;
			}
		}
		return nullptr;
	}

	AGSGameMode* GetGameMode() { return GetPIEWorld() ? GetPIEWorld()->GetAuthGameMode<AGSGameMode>() : nullptr; }
	AGSGameState* GetGameState() { return GetPIEWorld() ? GetPIEWorld()->GetGameState<AGSGameState>() : nullptr; }
	AGSHubGameMode* GetHubGameMode() { return GetPIEWorld() ? GetPIEWorld()->GetAuthGameMode<AGSHubGameMode>() : nullptr; }

	UGSHUDWidget* GetHUD()
	{
		return GetPC() ? GetPC()->GetGSHUD() : nullptr;
	}

	/** Enqueue: wait until PIE has moved to a new world of MapPath (map travel) with a ready player. */
	void WaitForMapTravel(FAutomationTestBase* Test, TSharedRef<TWeakObjectPtr<UWorld>> FromWorld, const FString& MapPath)
	{
		WaitUntil(Test, FString::Printf(TEXT("PIE to open %s with a ready player"), *MapPath), [FromWorld, MapPath]()
		{
			const UWorld* World = GetPIEWorld();
			return World && World != FromWorld->Get() && World->GetOutermost()->GetName().EndsWith(FPackageName::GetShortName(MapPath)) && IsPlayerReady();
		}, 30.0);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSMapTownTest, "BanditBaller.Map.Town", GSTests::TestFlags)
bool FGSMapTownTest::RunTest(const FString& Parameters)
{
	TSharedRef<TWeakObjectPtr<UWorld>> PreviousWorld = MakeShared<TWeakObjectPtr<UWorld>>();

	BeginPIE(this);

	// The town: the run's map. Spawns and NavMesh, no hub content, no sublevels, no market travel points.
	Step([this, PreviousWorld]()
	{
		UWorld* World = GetPIEWorld();
		AGSGameMode* GameMode = GetGameMode();
		AGSGameState* GameState = GetGameState();
		if (!TestNotNull(TEXT("AGSGameMode (BP_GSGameMode, the global default)"), GameMode) || !TestNotNull(TEXT("AGSGameState"), GameState))
		{
			return;
		}
		TestTrue(TEXT("PIE runs the town map"), World->GetOutermost()->GetName().EndsWith(TEXT("L_Town_Graybox")));
		TestNull(TEXT("No hub GameMode in the town"), GetHubGameMode());
		TestTrue(TEXT("Area is the town"), GameState->GetCurrentArea() == EGSArea::Town);
		TestTrue(TEXT("The run started (round 1 or later)"), GameState->GetRoundNumber() >= 1);
		TestEqual(TEXT("No sublevels (the Market District is the hub map now)"), World->GetStreamingLevels().Num(), 0);
		for (const TCHAR* Tag : { TEXT("TownReturn"), TEXT("MarketPortalSpot"), TEXT("MarketArrival"), TEXT("MarketExitPortalSpot"),
			TEXT("Casino"), TEXT("MarketStall"), TEXT("Market") })
		{
			TestEqual(FString::Printf(TEXT("No '%s' actor in the town"), Tag), CountTagged(World, Tag), 0);
		}
		TestTrue(TEXT("Town has EnemySpawn points"), CountTagged(World, TEXT("EnemySpawn")) > 0);
		for (TActorIterator<AActor> It(World); It; ++It)
		{
			if (It->ActorHasTag(TEXT("EnemySpawn")))
			{
				TestTrue(FString::Printf(TEXT("%s is on the town navmesh"), *It->GetActorNameOrLabel()), IsOnNavMesh(World, It->GetActorLocation()));
			}
		}
		TestTrue(TEXT("NavMesh under the player"), GetPlayer() && IsOnNavMesh(World, GetPlayer()->GetActorLocation()));
		TestNotNull(TEXT("Town has its AGSMapBoundary"), AGSMapBoundary::Find(World));
		TestFalse(TEXT("No safe zone in the town"), GetPlayerASC()->HasMatchingGameplayTag(GSGameplayTags::State_SafeZone));
		TestFalse(TEXT("HUD: not a safe area"), GetHUD() && GetHUD()->IsInSafeArea());

		// gs.Market.Teleport (repointed): leave the run for the hub map.
		*PreviousWorld = World;
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("MarketTeleport"), {});
	});
	WaitForMapTravel(this, PreviousWorld, HubMap);
	Step([this, PreviousWorld]()
	{
		TestNotNull(TEXT("gs.Market.Teleport opened the hub (AGSHubGameMode)"), GetHubGameMode());
		TestTrue(TEXT("Hub area"), GetGameState() && GetGameState()->GetCurrentArea() == EGSArea::MarketDistrict);

		// gs.Market.Return (repointed): start a run from the hub, as the portal does.
		*PreviousWorld = GetPIEWorld();
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("MarketReturn"), {});
		TestTrue(TEXT("gs.Market.Return starts a run"), GetHubGameMode() && GetHubGameMode()->IsStartingRun());
	});
	WaitForMapTravel(this, PreviousWorld, TownMap);
	Step([this]()
	{
		TestNotNull(TEXT("gs.Market.Return opened the town (AGSGameMode)"), GetGameMode());
		TestTrue(TEXT("A fresh run: round 1"), GetGameState() && GetGameState()->GetRoundNumber() == 1);
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// Round loop state machine
// ---------------------------------------------------------------------------

namespace GSTests
{
	bool IsPhase(EGSRoundPhase Phase)
	{
		const AGSGameState* GameState = GetGameState();
		return GameState && GameState->GetRoundPhase() == Phase;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSRoundPhaseLoopTest, "BanditBaller.Round.PhaseLoop", GSTests::TestFlags)
bool FGSRoundPhaseLoopTest::RunTest(const FString& Parameters)
{
	BeginPIE(this);

	// Play starts round 1 in PreRound with a running timer.
	Step([this]()
	{
		AGSGameMode* GameMode = GetGameMode();
		AGSGameState* GameState = GetGameState();
		if (!TestNotNull(TEXT("AGSGameMode"), GameMode) || !TestNotNull(TEXT("AGSGameState"), GameState))
		{
			return;
		}
		// The phase timers run in game time: let it run 4x faster.
		SpeedUpWorld(4.f);
		TestEqual(TEXT("Round 1 at start"), GameState->GetRoundNumber(), 1);
		TestTrue(TEXT("Starts in PreRound"), IsPhase(EGSRoundPhase::PreRound));
		TestTrue(TEXT("PreRound has an end time"), GameState->GetPhaseEndTime() > 0.0);
		TestTrue(TEXT("PreRound time left within its duration"),
			GameState->GetPhaseTimeRemaining() > 0.f && GameState->GetPhaseTimeRemaining() <= GameMode->GetPhaseDuration(EGSRoundPhase::PreRound) + 0.01f);
	});

	// The PreRound timer advances to Combat on its own.
	WaitUntil(this, TEXT("PreRound timer to start Combat"), []() { return IsPhase(EGSRoundPhase::Combat); },
		GetDefault<UGSRoundSettings>()->PreRoundDuration + 10.0);

	// The phases: no market phases and no RoundClear pause any more (Prompt 59); a Breather instead.
	Step([this]()
	{
		const UEnum* PhaseEnum = StaticEnum<EGSRoundPhase>();
		TestEqual(TEXT("No MarketDecision phase"), PhaseEnum->GetIndexByNameString(TEXT("MarketDecision")), static_cast<int32>(INDEX_NONE));
		TestEqual(TEXT("No MarketVisit phase"), PhaseEnum->GetIndexByNameString(TEXT("MarketVisit")), static_cast<int32>(INDEX_NONE));
		TestEqual(TEXT("No RoundClear phase"), PhaseEnum->GetIndexByNameString(TEXT("RoundClear")), static_cast<int32>(INDEX_NONE));
		TestTrue(TEXT("A Breather phase"), PhaseEnum->GetIndexByNameString(TEXT("Breather")) != INDEX_NONE);

		AGSGameMode* GameMode = GetGameMode();
		AGSGameState* GameState = GetGameState();
		TestTrue(TEXT("Combat is untimed (it runs until its rounds are cleared)"), GameState->GetPhaseEndTime() <= 0.0);
		TestTrue(TEXT("Round 1's wave runs"), GameMode->GetWaveDirector()->FindRoundWave(1) != nullptr);

		// A skip clears round 1 at once and round 2 starts with no countdown.
		GameMode->AdvancePhase();
		TestEqual(TEXT("Skip: round 1 cleared"), GameState->GetRunStats()->GetRoundsCleared(), 1);
		TestEqual(TEXT("Skip: round 2 started"), GameState->GetRoundNumber(), 2);
		TestTrue(TEXT("Skip: still Combat (no PreRound for round 2)"), IsPhase(EGSRoundPhase::Combat));
		TestTrue(TEXT("Round 2's wave runs"), GameMode->GetWaveDirector()->FindRoundWave(2) != nullptr);
		GameMode->AdvancePhase();
		TestEqual(TEXT("Skip again: round 3"), GameState->GetRoundNumber(), 3);
		TestTrue(TEXT("Skip again: Combat"), IsPhase(EGSRoundPhase::Combat));

		// Round 10 is a breather round: its clear leads into the Breather, which has its own timer.
		GameMode->SetRound(10);
		TestTrue(TEXT("gs.Round.Set restarts at PreRound"), IsPhase(EGSRoundPhase::PreRound));
		TestEqual(TEXT("gs.Round.Set jumps to round 10"), GameState->GetRoundNumber(), 10);
		TestFalse(TEXT("gs.Round.Set stops the open rounds"), GameMode->GetWaveDirector()->IsWaveActive());
		GameMode->AdvancePhase(); // Combat
		GameMode->AdvancePhase(); // skip: round 10 cleared
		TestTrue(TEXT("Round 10 cleared -> Breather"), IsPhase(EGSRoundPhase::Breather));
		TestEqual(TEXT("Still round 10 in the Breather"), GameState->GetRoundNumber(), 10);
		TestTrue(TEXT("The Breather has an end time"), GameState->GetPhaseEndTime() > 0.0);
		TestTrue(TEXT("The Breather lasts BreatherDuration"),
			FMath::IsNearlyEqual(GameState->GetPhaseTimeRemaining(), GameMode->GetPhaseDuration(EGSRoundPhase::Breather), 0.1f));
	});

	// The Breather timer starts round 11.
	WaitUntil(this, TEXT("the Breather timer to start round 11"), []()
	{
		return GetGameState() && GetGameState()->GetRoundNumber() == 11 && IsPhase(EGSRoundPhase::Combat);
	}, GetDefault<UGSRoundSettings>()->BreatherDuration + 10.0);

	Step([this]()
	{
		AGSGameMode* GameMode = GetGameMode();
		AGSGameState* GameState = GetGameState();
		TestTrue(TEXT("Round 11's wave runs"), GameMode->GetWaveDirector()->FindRoundWave(11) != nullptr);

		GameMode->SetRound(5);
		TestEqual(TEXT("gs.Round.Set jumps to round 5"), GameState->GetRoundNumber(), 5);
		TestTrue(TEXT("gs.Round.Set restarts at PreRound"), IsPhase(EGSRoundPhase::PreRound));

		// The loop stops on death: GameOver, with no timer to leave it.
		ApplyDamage(GetPlayerASC(), 100000.f);
		TestTrue(TEXT("Death -> GameOver"), IsPhase(EGSRoundPhase::GameOver));
		TestTrue(TEXT("GameOver has no end time"), GameState->GetPhaseEndTime() <= 0.0);
		GameMode->AdvancePhase();
		TestTrue(TEXT("A skip doesn't leave GameOver"), IsPhase(EGSRoundPhase::GameOver));
	});
	// Longer than the PreRound it interrupted: still GameOver in round 5.
	WaitWorldSeconds(this, GetDefault<UGSRoundSettings>()->PreRoundDuration + 1.0);
	Step([this]()
	{
		TestTrue(TEXT("Still GameOver after the PreRound time"), IsPhase(EGSRoundPhase::GameOver));
		TestEqual(TEXT("No new round after death"), GetGameState()->GetRoundNumber(), 5);
		RestoreWorldSpeed();
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// Death -> run summary -> R -> the hub gives back control
// ---------------------------------------------------------------------------

namespace GSTests
{
	bool IsViewportIgnoringInput()
	{
		const UWorld* World = GetPIEWorld();
		UGameViewportClient* Viewport = World ? World->GetGameViewport() : nullptr;
		return Viewport && Viewport->IgnoreInput();
	}

	UGSRunSummaryWidget* GetRunSummary()
	{
		return GetPC() ? GetPC()->GetRunSummaryWidget() : nullptr;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSReturnToHubRestoresInputTest, "BanditBaller.Player.ReturnToHubRestoresInput", GSTests::TestFlags)
bool FGSReturnToHubRestoresInputTest::RunTest(const FString& Parameters)
{
	BeginPIE(this);

	TSharedRef<TWeakObjectPtr<UWorld>> OldWorld = MakeShared<TWeakObjectPtr<UWorld>>();
	Step([this, OldWorld]()
	{
		TestFalse(TEXT("Game input active at start"), IsViewportIgnoringInput());
		TestFalse(TEXT("No cursor at start"), GetPC()->ShouldShowMouseCursor());

		// Die for real: the server shows the run summary (UI-only input with the cursor).
		*OldWorld = GetPIEWorld();
		ApplyDamage(GetPlayerASC(), 100000.f);
	});
	WaitUntil(this, TEXT("run summary to take input"), []() { return IsViewportIgnoringInput(); }, 5.0);
	Step([this]()
	{
		TestNotNull(TEXT("Run summary shown"), GetRunSummary());
		TestTrue(TEXT("Cursor shown for the button"), GetPC()->ShouldShowMouseCursor());
	});
	// R on the summary once its input lock is over (the key path the widget's NativeOnKeyDown takes).
	WaitUntil(this, TEXT("run summary input lock to end"), []() { return GetRunSummary() && !GetRunSummary()->IsInputLocked(); }, 5.0);
	Step([this]()
	{
		UGSRunSummaryWidget* Summary = GetRunSummary();
		TestTrue(TEXT("R is a return key"), Summary && Summary->HandleReturnKey(EKeys::R));
		TestTrue(TEXT("R asks to return to the hub"), Summary && Summary->IsReturnRequested());
		TestTrue(TEXT("The GameMode is returning to the hub"), GetGameMode() && GetGameMode()->IsReturningToHub());
	});
	WaitForMapTravel(this, OldWorld, HubMap);
	Step([this]()
	{
		TestNotNull(TEXT("Return to Market goes back to the hub (the market)"), GetHubGameMode());
		TestNull(TEXT("No run running in the hub"), GetGameMode());
		TestFalse(TEXT("Viewport accepts game input in the hub"), IsViewportIgnoringInput());
		TestFalse(TEXT("No cursor in the hub"), GetPC()->ShouldShowMouseCursor());
		TestNull(TEXT("No run summary in the hub"), GetRunSummary());
		const APawn* Player = GetPlayer();
		TestTrue(TEXT("The hub's pawn takes input"), Player && Player->InputEnabled());
		TestFalse(TEXT("The hub's player is not dead"), GetPlayerASC()->HasMatchingGameplayTag(GSGameplayTags::State_Dead));
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// Run seed + run stats
// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSRunSeedAndStatsTest, "BanditBaller.Run.SeedAndStats", GSTests::TestFlags)
bool FGSRunSeedAndStatsTest::RunTest(const FString& Parameters)
{
	BeginPIE(this);
	Step([this]()
	{
		AGSGameMode* GameMode = GetGameMode();
		AGSGameState* GameState = GetGameState();
		UGSRunStats* Stats = GameState ? GameState->GetRunStats() : nullptr;
		AGSPlayerController* PC = GetPC();
		if (!TestNotNull(TEXT("AGSGameMode"), GameMode) || !TestNotNull(TEXT("Run stats"), Stats) || !TestNotNull(TEXT("Player"), PC))
		{
			return;
		}
		TestTrue(TEXT("A seed was chosen at run start"), GameMode->GetRunSeed() != 0);

		// Same seed -> same rolls through the helper.
		auto Roll = [PC]()
		{
			TArray<int32> Values;
			for (int32 Index = 0; Index < 8; ++Index)
			{
				Values.Add(UGSRunRandom::RandRange(PC, 0, 1000000));
			}
			return Values;
		};
		GameMode->RestartRunWithSeed(4242);
		const TArray<int32> First = Roll();
		GameMode->RestartRunWithSeed(4242);
		const TArray<int32> Second = Roll();
		TestTrue(TEXT("Same seed replays the same rolls"), First == Second);
		TestEqual(TEXT("Seed replicated on GameState"), GameState->GetRunSeed(), 4242);
		GameMode->RestartRunWithSeed(4243);
		TestFalse(TEXT("A different seed gives different rolls"), Roll() == First);

		// Restart resets stats.
		GameMode->RestartRunWithSeed(4242);
		TestEqual(TEXT("Kills reset"), Stats->GetTotalKills(), 0);
		TestEqual(TEXT("Rounds cleared reset"), Stats->GetRoundsCleared(), 0);
		TestEqual(TEXT("Round restarts at 1"), GameState->GetRoundNumber(), 1);

		// Kill + damage dealt (player is the source).
		AGSEnemyCharacter* Enemy = SpawnTestEnemy();
		UAbilitySystemComponent* EnemyASC = Enemy ? Enemy->GetAbilitySystemComponent() : nullptr;
		if (TestNotNull(TEXT("Spawned enemy"), EnemyASC))
		{
			const float EnemyMax = GetMaxHealth(EnemyASC);
			ApplyDamage(EnemyASC, EnemyMax + 100.f, GetPlayerASC());
			TestEqual(TEXT("Kill counted"), Stats->GetTotalKills(), 1);
			TestEqual(TEXT("Kill counted per type"), Stats->GetKillsOf(TEXT("BeatCop")), 1);
			TestEqual(TEXT("Damage dealt = health removed (no overkill)"), Stats->GetDamageDealt(), EnemyMax, 0.01f);
		}

		// Damage taken.
		ApplyDamage(GetPlayerASC(), 10.f);
		TestEqual(TEXT("Damage taken"), Stats->GetDamageTaken(), 10.f, 0.01f);

		// Ending combat clears the round (Prompt 59: a skip in Combat clears the open rounds; there is no RoundClear phase).
		GameMode->AdvancePhase(); // PreRound -> Combat
		GameMode->AdvancePhase(); // skip: round 1 cleared, round 2 starts
		TestEqual(TEXT("Round cleared counted"), Stats->GetRoundsCleared(), 1);
		TestTrue(TEXT("Run time is running"), Stats->GetRunTime() >= 0.f);
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// Spawn location finder
// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSSpawnLocationFinderTest, "BanditBaller.Spawn.LocationFinder", GSTests::TestFlags)
bool FGSSpawnLocationFinderTest::RunTest(const FString& Parameters)
{
	// The forced fallback below must be logged (at least once; the open-center search may log its own).
	AddExpectedMessage(TEXT("using EnemySpawn fallback"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 0, /*IsRegex*/ false);
	BeginPIE(this);
	Step([this]()
	{
		UWorld* World = GetPIEWorld();
		AGSPlayerController* PC = GetPC();
		const APawn* Player = GetPlayer();
		const UGSSpawnSettings& Settings = UGSSpawnLocationFinder::GetSettings(World);
		UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
		if (!TestNotNull(TEXT("Player"), Player) || !TestNotNull(TEXT("NavSys"), NavSys))
		{
			return;
		}

		FGSSpawnSearchStats Stats;
		const TArray<FGSSpawnPoint> Points = UGSSpawnLocationFinder::FindSpawnLocations(PC, 12, &Stats);
		TestEqual(TEXT("All 12 points found at the town center"), Points.Num(), 12);
		TestEqual(TEXT("Stats add up"), Stats.Ring + Stats.Fallback + Stats.Failed, 12);
		TestTrue(TEXT("Open town center mostly uses the ring"), Stats.Ring >= 10);

		const AGSMapBoundary* Boundary = AGSMapBoundary::Find(World);
		if (!TestNotNull(TEXT("Map boundary"), Boundary))
		{
			return;
		}
		FNavLocation PlayerNav;
		NavSys->ProjectPointToNavigation(Player->GetActorLocation(), PlayerNav, FVector(300.f, 300.f, 1000.f));
		for (int32 Index = 0; Index < Points.Num(); ++Index)
		{
			const FGSSpawnPoint& Point = Points[Index];
			const FString Name = FString::Printf(TEXT("Point %d"), Index);
			FNavLocation OnNav;
			TestTrue(Name + TEXT(" is on the NavMesh"), NavSys->ProjectPointToNavigation(Point.Location, OnNav, FVector(10.f, 10.f, 100.f)));
			TestTrue(Name + TEXT(" is inside the map boundary"), Boundary->IsInside(Point.Location, 60.f));
			const UNavigationPath* Path = UNavigationSystemV1::FindPathToLocationSynchronously(World, Point.Location, PlayerNav.Location);
			TestTrue(Name + TEXT(" is reachable"), Path && Path->IsValid() && !Path->IsPartial());
			if (!Point.bFallback)
			{
				const float Distance = FVector::Dist2D(Point.Location, Player->GetActorLocation());
				TestTrue(Name + TEXT(" is inside the ring"), Distance >= Settings.MinRadius - 1.f && Distance <= Settings.MaxRadius + 1.f);
			}
			for (int32 Other = 0; Other < Index; ++Other)
			{
				TestTrue(Name + TEXT(" keeps MinSpacing"), FVector::Dist2D(Point.Location, Points[Other].Location) >= Settings.MinSpacing - 1.f);
			}
		}

		// Same seed -> same points.
		GetGameMode()->RestartRunWithSeed(99);
		const TArray<FGSSpawnPoint> A = UGSSpawnLocationFinder::FindSpawnLocations(PC, 5);
		GetGameMode()->RestartRunWithSeed(99);
		const TArray<FGSSpawnPoint> B = UGSSpawnLocationFinder::FindSpawnLocations(PC, 5);
		bool bSame = A.Num() == B.Num();
		for (int32 Index = 0; bSame && Index < A.Num(); ++Index)
		{
			bSame = A[Index].Location.Equals(B[Index].Location, 0.1);
		}
		TestTrue(TEXT("Same run seed picks the same points"), bSame);
		// (No spawn points in the Market District: covered by Map.Hub, the hub map.)

		// No valid ring point (the player 50 m up: the ring has no NavMesh there) -> logged EnemySpawn fallbacks,
		// still on the NavMesh, spaced and inside the boundary.
		APawn* MutablePlayer = GetPlayer();
		const FVector Home = MutablePlayer->GetActorLocation();
		MutablePlayer->SetActorLocation(Home + FVector(0.f, 0.f, 5000.f), false, nullptr, ETeleportType::TeleportPhysics);
		FGSSpawnSearchStats FallbackStats;
		const TArray<FGSSpawnPoint> Fallbacks = UGSSpawnLocationFinder::FindSpawnLocations(PC, 2, &FallbackStats);
		MutablePlayer->SetActorLocation(Home, false, nullptr, ETeleportType::TeleportPhysics);
		TestEqual(TEXT("Fallback: 2 points"), Fallbacks.Num(), 2);
		TestEqual(TEXT("Fallback: counted as fallbacks, not ring points"), FallbackStats.Fallback, 2);
		TestEqual(TEXT("Fallback: no ring point"), FallbackStats.Ring, 0);
		for (int32 Index = 0; Index < Fallbacks.Num(); ++Index)
		{
			const FGSSpawnPoint& Point = Fallbacks[Index];
			const FString Name = FString::Printf(TEXT("Fallback %d"), Index);
			FNavLocation OnNav;
			TestTrue(Name + TEXT(" is flagged"), Point.bFallback);
			TestTrue(Name + TEXT(" is on the NavMesh"), NavSys->ProjectPointToNavigation(Point.Location, OnNav, FVector(10.f, 10.f, 100.f)));
			TestTrue(Name + TEXT(" is inside the map boundary"), Boundary->IsInside(Point.Location, 60.f));
		}
		TestTrue(TEXT("Fallbacks keep MinSpacing"), Fallbacks.Num() < 2 || FVector::Dist2D(Fallbacks[0].Location, Fallbacks[1].Location) >= Settings.MinSpacing - 1.f);
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// Wave director
// ---------------------------------------------------------------------------

namespace GSTests
{
	/** Kill every living enemy with the player as the source (counts as player kills). */
	int32 KillAllEnemiesAsPlayer()
	{
		int32 Count = 0;
		TArray<AGSEnemyCharacter*> Targets;
		for (TActorIterator<AGSEnemyCharacter> It(GetPIEWorld()); It; ++It)
		{
			const UGSHealthComponent* Health = It->GetHealthComponent();
			if (!Health || !Health->IsDead())
			{
				Targets.Add(*It);
			}
		}
		for (AGSEnemyCharacter* Enemy : Targets)
		{
			ApplyDamage(Enemy->GetAbilitySystemComponent(), 100000.f, GetPlayerASC());
			++Count;
		}
		// Prompt 61h: the light cops too (every Beat Cop and Rusher of a round is one), as the player's kills.
		if (UGSCrowdSubsystem* Crowd = UGSCrowdSubsystem::Get(GetPIEWorld()))
		{
			Count += Crowd->KillAllCops(GetPlayer());
		}
		return Count;
	}

	/** Prompt 61h: kill (as the player) every living enemy of Round only: its light cops and its full enemies. */
	int32 KillRoundAsPlayer(int32 Round)
	{
		int32 Count = 0;
		TArray<AGSEnemyCharacter*> Targets;
		for (TActorIterator<AGSEnemyCharacter> It(GetPIEWorld()); It; ++It)
		{
			const UGSHealthComponent* Health = It->GetHealthComponent();
			if ((!Health || !Health->IsDead()) && It->GetWaveRound() == Round)
			{
				Targets.Add(*It);
			}
		}
		for (AGSEnemyCharacter* Enemy : Targets)
		{
			ApplyDamage(Enemy->GetAbilitySystemComponent(), 100000.f, GetPlayerASC());
			++Count;
		}
		if (UGSCrowdSubsystem* Crowd = UGSCrowdSubsystem::Get(GetPIEWorld()))
		{
			TArray<int32> Ids;
			for (int32 i = 0; i < Crowd->GetPositions().Num(); ++i)
			{
				const int32 Id = Crowd->GetCopId(i);
				if (Crowd->IsCopAlive(Id) && Crowd->GetCopRound(Id) == Round)
				{
					Ids.Add(Id);
				}
			}
			for (const int32 Id : Ids)
			{
				Count += Crowd->KillCop(Id, GetPlayer()) ? 1 : 0;
			}
		}
		return Count;
	}

	/** Light cops alive (every round and none). */
	int32 CountAllLivingCops()
	{
		const UGSCrowdSubsystem* Crowd = UGSCrowdSubsystem::Get(GetPIEWorld());
		return Crowd ? Crowd->GetNumCops() : 0;
	}

	int32 CountLivingEnemies()
	{
		int32 Count = 0;
		for (TActorIterator<AGSEnemyCharacter> It(GetPIEWorld()); It; ++It)
		{
			const UGSHealthComponent* Health = It->GetHealthComponent();
			Count += (!Health || !Health->IsDead()) ? 1 : 0;
		}
		return Count;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSWaveDirectorTest, "BanditBaller.Round.WaveDirector", GSTests::TestFlags)
bool FGSWaveDirectorTest::RunTest(const FString& Parameters)
{
	BeginPIE(this);
	TSharedRef<int32> Expected = MakeShared<int32>(0);
	Step([this, Expected]()
	{
		AGSGameMode* GameMode = GetGameMode();
		UGSWaveDirector* Director = GameMode ? GameMode->GetWaveDirector() : nullptr;
		if (!TestNotNull(TEXT("Wave director"), Director))
		{
			return;
		}
		// Prompt 61h: a round is its crowd of light cops (DA_CrowdSettings CopsByRound) plus its bought specials; DT_Waves
		// is no longer read. Round 1: 50 light cops, and a specials budget of 1 buys no Patrol Officer (cost 2).
		const UGSCrowdSettings* CrowdSettings = GameMode->GetCrowdSettings();
		if (!TestNotNull(TEXT("DA_CrowdSettings on the GameMode"), CrowdSettings))
		{
			return;
		}
		TArray<TObjectPtr<UGSEnemyData>> Specials;
		TArray<uint8> Crowd;
		Director->BuildRoundWave(1, Specials, nullptr, nullptr, &Crowd);
		TestEqual(TEXT("Round 1's crowd is CopsByRound(1) = 50 light cops"), Crowd.Num(), 50);
		TestEqual(TEXT("Round 1 has no specials (none is unlocked before round 2)"), Specials.Num(), 0);
		*Expected = Crowd.Num() + Specials.Num();

		// Prompt 59: round 1 alone (no roll-over until it is fully cleared), so its wave can be checked by itself.
		// Prompt 61i: faster (game time x4, its light cops over 5 s instead of 20 on this copy of the round settings); the
		// checks are about which round clears and starts, not about the spawn window.
		SpeedUpWorld(4.f);
		UGSRoundSettings* Fast = OverrideRoundSettings(/*RollOverShare*/ 0.f);
		Fast->RoundSpawnWindow = 5.f;
		GameMode->RestartRunWithSeed(5);   // round 1, PreRound
		GameMode->AdvancePhase();          // -> Combat: wave starts
		TestTrue(TEXT("Combat started a wave"), Director->IsWaveActive());
		const FGSRoundWave* Round1 = Director->FindRoundWave(1);
		TestTrue(TEXT("Round 1's wave is open"), Round1 != nullptr);
		TestEqual(TEXT("Wave size = round 1's crowd + specials"), Director->GetTotal(), *Expected);
		TestTrue(TEXT("First light cop placed at once"), Round1 && Round1->CrowdSpawned > 0);
		TestEqual(TEXT("GameState mirrors the wave total"), GetGameState()->GetWaveEnemiesTotal(), *Expected);
	});

	// Killing the first arrivals while the rest of the wave is still to come doesn't clear the round.
	WaitUntil(this, TEXT("first wave enemies alive"), []() { return GetGameMode()->GetWaveDirector()->GetCrowdAlive() > 0; }, 10.0);
	Step([this, Expected]()
	{
		const int32 Killed = KillAllEnemiesAsPlayer();
		const UGSWaveDirector* Director = GetGameMode()->GetWaveDirector();
		TestTrue(TEXT("Some of the wave killed"), Killed > 0 && Killed < *Expected);
		TestTrue(TEXT("Enemies still to come"), Director->GetRemaining() > 0);
		TestTrue(TEXT("Round 1 stays open while its enemies remain"), Director->FindRoundWave(1) != nullptr);
		TestEqual(TEXT("No new round while round 1 has enemies left (RollOverShare 0)"), GetGameState()->GetRoundNumber(), 1);
		TestTrue(TEXT("Still Combat"), IsPhase(EGSRoundPhase::Combat));
	});

	// Kill enemies as they arrive; round 1 must clear on its own once its whole wave is dead.
	WaitUntil(this, TEXT("round 1 cleared"), []()
	{
		KillAllEnemiesAsPlayer();
		const FGSRoundStats* Round1 = GetGameState()->GetRunStats()->FindRound(1);
		return Round1 && Round1->bCleared;
	}, 60.0);
	Step([this, Expected]()
	{
		UGSWaveDirector* Director = GetGameMode()->GetWaveDirector();
		const UGSRunStats* Stats = GetGameState()->GetRunStats();
		TestTrue(TEXT("Round 1's wave finished"), Director->FindRoundWave(1) == nullptr);
		TestEqual(TEXT("Every round 1 enemy was killed (its record)"), Stats->FindRound(1) ? Stats->FindRound(1)->Kills : -1, *Expected);
		TestEqual(TEXT("Kills recorded in run stats"), Stats->GetTotalKills(), *Expected);
		TestEqual(TEXT("Round 2 started at round 1's full clear"), GetGameState()->GetRoundNumber(), 2);
		const FGSRoundWave* Round2 = Director->FindRoundWave(2);
		TestTrue(TEXT("Round 2's wave is open"), Round2 != nullptr);
		TestEqual(TEXT("GameState counts are round 2's now"), GetGameState()->GetWaveEnemiesTotal(), Round2 ? Round2->GetTotalAll() : -1);

		// A skip mid-wave removes the leftovers and clears the round.
		TestTrue(TEXT("Round 2 started its first enemy"), Round2 && (Round2->CrowdSpawned > 0 || Director->GetPending() > 0));
		GetGameMode()->AdvancePhase(); // skip: round 2 cleared, round 3 starts
	});
	WaitUntil(this, TEXT("leftovers removed after skipping"), []()
	{
		const UGSCrowdSubsystem* Crowd = UGSCrowdSubsystem::Get(GetPIEWorld());
		return CountLivingEnemies() == 0 && (!Crowd || Crowd->GetAliveInRound(2) == 0);
	}, 5.0);
	Step([this]()
	{
		const UGSWaveDirector* Director = GetGameMode()->GetWaveDirector();
		TestTrue(TEXT("Round 2's wave stopped by the skip"), Director->FindRoundWave(2) == nullptr);
		const FGSRoundStats* Round2 = GetGameState()->GetRunStats()->FindRound(2);
		TestTrue(TEXT("Round 2 cleared by the skip"), Round2 && Round2->bCleared);
		TestEqual(TEXT("Round 3 started"), GetGameState()->GetRoundNumber(), 3);
		int32 Round2Telegraphs = 0;
		for (const FGSPendingSpawn& Pending : Director->GetPendingSpawns())
		{
			Round2Telegraphs += Pending.Round == 2 ? 1 : 0;
		}
		TestEqual(TEXT("No telegraph of round 2 left"), Round2Telegraphs, 0);
		RestoreWorldSpeed();
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// Wave budget, alive cap, spawn telegraph
// ---------------------------------------------------------------------------

namespace GSTests
{
	int32 CountTelegraphs()
	{
		int32 Count = 0;
		for (TActorIterator<AGSSpawnTelegraph> It(GetPIEWorld()); It; ++It)
		{
			++Count;
		}
		return Count;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSWaveBudgetTest, "BanditBaller.Round.WaveBudget", GSTests::TestFlags)
bool FGSWaveBudgetTest::RunTest(const FString& Parameters)
{
	BeginPIE(this);
	Step([this]()
	{
		AGSGameMode* GameMode = GetGameMode();
		UGSWaveDirector* Director = GameMode->GetWaveDirector();
		const UGSWaveSettings& Settings = Director->GetSettings();
		if (!TestTrue(TEXT("DA_WaveSettings has an enemy pool"), Settings.EnemyPool.Num() > 0))
		{
			return;
		}
		// Prompt 61h: the specials of a round are bought with its crowd count / CrowdPerBudgetPoint (Prompt 64b: 25, so
		// round 12: 700 / 25 = 28).
		const UGSCrowdSettings* CrowdSettings = GameMode->GetCrowdSettings();
		if (!TestNotNull(TEXT("DA_CrowdSettings"), CrowdSettings))
		{
			return;
		}
		TestEqual(TEXT("A specials budget point per 25 light cops"), Settings.CrowdPerBudgetPoint, 25.f);

		// Purchase respects the budget, unlocks and the seed.
		const int32 Round = 12;
		const float Budget = Settings.GetSpecialsBudget(CrowdSettings->GetCopsForRound(Round));
		TestEqual(TEXT("Round 12's specials budget is 700 / 25"), Budget, 28.f, 0.001f);
		// The cheapest thing a wave can buy is one arrival: a single enemy, or a pack of PackMin (Prompt 61: the Rusher).
		float CheapestUnlocked = TNumericLimits<float>::Max();
		for (const UGSEnemyData* Data : Settings.EnemyPool)
		{
			if (Data && Data->MinRound <= Round)
			{
				CheapestUnlocked = FMath::Min(CheapestUnlocked, Data->GetMinArrivalCost());
			}
		}

		TArray<UGSEnemyData*> First, Second;
		float Left = 0.f;
		GameMode->RestartRunWithSeed(31);
		UGSWaveDirector::PurchaseWave(GetPC(), Settings.EnemyPool, Budget, Round, Settings.MaxGeneratedEnemies, First, &Left);
		GameMode->RestartRunWithSeed(31);
		UGSWaveDirector::PurchaseWave(GetPC(), Settings.EnemyPool, Budget, Round, Settings.MaxGeneratedEnemies, Second);
		TestTrue(TEXT("Same seed buys the same wave"), First == Second);
		TestTrue(TEXT("Generated wave is not empty"), First.Num() > 0);

		float Spent = 0.f;
		for (const UGSEnemyData* Data : First)
		{
			Spent += Data->SpawnCost;
			TestTrue(TEXT("Only unlocked enemies are bought"), Data->MinRound <= Round);
		}
		TestTrue(TEXT("Spending stays within the budget"), Spent <= Budget + 0.01f);
		TestTrue(TEXT("Leftover budget can't buy anything else"), Left < CheapestUnlocked);

		// MinRound: round 1 can't buy anything locked behind later rounds.
		TArray<UGSEnemyData*> RoundOne;
		UGSWaveDirector::PurchaseWave(GetPC(), Settings.EnemyPool, 100.f, 1, 200, RoundOne);
		for (const UGSEnemyData* Data : RoundOne)
		{
			TestTrue(TEXT("Round 1 purchase only uses MinRound 1 enemies"), Data->MinRound <= 1);
		}

		// Alive cap + telegraph on a generated round, with a small cap so it is hit quickly. God mode keeps the
		// player alive (spawning needs a living player).
		UGSDebugLibrary::SetGodMode(GetPC(), true);
		IConsoleManager::Get().FindConsoleVariable(TEXT("gs.Wave.MaxAlive"))->Set(4);
		GameMode->SetRound(Round);
		GameMode->AdvancePhase(); // Combat
		const FGSRoundWave* Started = Director->FindRoundWave(Round);
		TestTrue(TEXT("Generated wave started with more than 4 specials"), Director->IsWaveActive() && Started && Started->Total > 4);
		TestTrue(TEXT("First batch shows telegraphs before spawning"), Director->GetPending() > 0 && CountTelegraphs() > 0);
		TestEqual(TEXT("Nothing spawned during the telegraph"), Director->GetSpawned(), 0);
	});

	// Run for a while: alive + pending never exceeds the cap; the cap is reached and holds.
	TSharedRef<bool> bCapRespected = MakeShared<bool>(true);
	WaitUntil(this, TEXT("alive cap reached"), [bCapRespected]()
	{
		UGSWaveDirector* Director = GetGameMode()->GetWaveDirector();
		if (Director->GetAlive() + Director->GetPending() > Director->GetMaxAlive())
		{
			*bCapRespected = false;
		}
		return Director->GetAlive() == Director->GetMaxAlive();
	}, 30.0);
	Step([this, bCapRespected]()
	{
		UGSWaveDirector* Director = GetGameMode()->GetWaveDirector();
		TestTrue(TEXT("Alive + telegraphing never exceeded the cap"), *bCapRespected);
		TestEqual(TEXT("Alive enemies at the cap"), Director->GetAlive(), 4);
		const FGSRoundWave* Wave = Director->FindRoundWave(GetGameState()->GetRoundNumber());
		TestTrue(TEXT("Remaining specials are waiting"), Wave && Director->GetSpawned() < Wave->Total);
		TestEqual(TEXT("Telegraphs are cleaned up after spawning"), CountTelegraphs(), Director->GetPending());

		// Killing frees room for the waiting spawns.
		KillAllEnemiesAsPlayer();
	});
	WaitUntil(this, TEXT("waiting spawns fill the freed room"), []()
	{
		return GetGameMode()->GetWaveDirector()->GetAlive() > 0;
	}, 30.0);
	Step([]()
	{
		IConsoleManager::Get().FindConsoleVariable(TEXT("gs.Wave.MaxAlive"))->Set(0);
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// Enemy difficulty scaling
// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSDifficultyScalingTest, "BanditBaller.Round.DifficultyScaling", GSTests::TestFlags)
bool FGSDifficultyScalingTest::RunTest(const FString& Parameters)
{
	BeginPIE(this);
	Step([this]()
	{
		AGSGameMode* GameMode = GetGameMode();
		AGSGameState* GameState = GetGameState();
		UGSEnemyData* Melee = UGSDebugLibrary::FindEnemyData(TEXT("BeatCop"));
		UGSEnemyData* Ranged = UGSDebugLibrary::FindEnemyData(TEXT("PatrolOfficer"));
		if (!TestNotNull(TEXT("BeatCop data"), Melee) || !TestNotNull(TEXT("PatrolOfficer data"), Ranged))
		{
			return;
		}

		auto CheckEnemy = [this](const FString& What, UGSEnemyData* Data, float HealthMult, float DamageMult)
		{
			TArray<AGSEnemyCharacter*> Spawned = UGSDebugLibrary::SpawnEnemiesAround(GetPC(), Data, 1);
			UAbilitySystemComponent* ASC = Spawned.Num() > 0 ? Spawned[0]->GetAbilitySystemComponent() : nullptr;
			if (!TestNotNull(What + TEXT(" spawned"), ASC))
			{
				return;
			}
			const float ExpectedMax = Data->MaxHealth * HealthMult;
			TestEqual(What + TEXT(" MaxHealth = base x curve"), GetMaxHealth(ASC), ExpectedMax, 0.01f);
			TestEqual(What + TEXT(" spawns at full health"), GetHealth(ASC), ExpectedMax, 0.01f);
			TestEqual(What + TEXT(" Damage = base x curve"), ASC->GetNumericAttribute(UGSAttributeSet::GetDamageAttribute()), Data->DamageMultiplier * DamageMult, 0.001f);
			// Base values untouched: the scaling lives in the GE modifier, not in overwritten stats.
			TestEqual(What + TEXT(" MaxHealth base value unchanged"), ASC->GetNumericAttributeBase(UGSAttributeSet::GetMaxHealthAttribute()), Data->MaxHealth, 0.01f);
		};

		// Round 1.
		GameMode->SetRound(1);
		const float Health1 = GameMode->GetEnemyHealthMultiplier(1);
		const float Damage1 = GameMode->GetEnemyDamageMultiplier(1);
		TestEqual(TEXT("GameState shows round 1 HP multiplier"), GameState->GetEnemyHealthMultiplier(), Health1, 0.001f);
		CheckEnemy(TEXT("Round 1 melee"), Melee, Health1, Damage1);

		// Round 10: tougher.
		GameMode->SetRound(10);
		const float Health10 = GameMode->GetEnemyHealthMultiplier(10);
		const float Damage10 = GameMode->GetEnemyDamageMultiplier(10);
		TestTrue(TEXT("DA_DifficultyCurve ramps health by round 10"), Health10 > Health1);
		TestTrue(TEXT("DA_DifficultyCurve ramps damage by round 10"), Damage10 > Damage1);
		TestEqual(TEXT("GameState shows round 10 HP multiplier"), GameState->GetEnemyHealthMultiplier(), Health10, 0.001f);
		TestEqual(TEXT("GameState shows round 10 DMG multiplier"), GameState->GetEnemyDamageMultiplier(), Damage10, 0.001f);
		CheckEnemy(TEXT("Round 10 melee"), Melee, Health10, Damage10);
		CheckEnemy(TEXT("Round 10 ranged"), Ranged, Health10, Damage10);
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// Balance report: time-to-kill through the real weapon fire path
// ---------------------------------------------------------------------------

namespace GSTests
{
	struct FTTKCase
	{
		int32 Round = 1;
		FString Enemy;
		FString Weapon;
	};

	struct FTTKState
	{
		TArray<FTTKCase> Cases;
		int32 CaseIndex = 0;
		enum class EStep : uint8 { Setup, Aim, Fire } Step = EStep::Setup;
		TWeakObjectPtr<AGSEnemyCharacter> Target;
		int32 AimFrames = 0;
		int32 AmmoBefore = 0;
		float TargetMaxHealth = 0.f;
		double CaseStartTime = 0.0;
		double FirstHitTime = -1.0;
		TArray<FString> Report;
	};

	/** Point the local player's view at Target's chest. */
	void AimAt(const AActor& Target)
	{
		// Solved on the boom (Prompt 61b), so the crosshair meets the chest once the camera has swung round.
		GetPC()->SetControlRotation(GetPlayer()->GetControlRotationToAim(Target.GetActorLocation() + FVector(0.f, 0.f, 30.f)));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSTimeToKillTest, "BanditBaller.Balance.TimeToKill", GSTests::TestFlags)
bool FGSTimeToKillTest::RunTest(const FString& Parameters)
{
	BeginPIE(this);

	TSharedRef<FTTKState> State = MakeShared<FTTKState>();
	for (const int32 Round : { 1, 5, 10 })
	{
		for (const TCHAR* Enemy : { TEXT("BeatCop"), TEXT("PatrolOfficer") })
		{
			for (const TCHAR* Weapon : { TEXT("Rifle"), TEXT("Pistol") })
			{
				State->Cases.Add({ Round, Enemy, Weapon });
			}
		}
	}

	Step([]()
	{
		UGSDebugLibrary::SetGodMode(GetPC(), true);
		// No XP from the kills: a level-up would pause the game for an upgrade choice (and a pick could change Damage).
		UGSDebugLibrary::SetAttributeOn(GetPC(), TEXT("XPGain"), 0.f);
	});

	// One case at a time: freeze a cop 4 m in front of the player, aim at it every frame and press fire every
	// frame (the weapon's own refire limit sets the pace). Measures shots fired and first-hit-to-death time.
	WaitUntil(this, TEXT("all time-to-kill cases"), [this, State]()
	{
		UWorld* World = GetPIEWorld();
		AGSGameMode* GameMode = GetGameMode();
		AGSCharacter* Player = GetPlayer();
		if (!World || !GameMode || !Player)
		{
			return false;
		}
		const double Now = World->GetTimeSeconds();
		if (State->CaseIndex >= State->Cases.Num())
		{
			return true;
		}
		const FTTKCase& Case = State->Cases[State->CaseIndex];
		UGSWeaponComponent* Weapons = Player->GetWeaponComponent();

		switch (State->Step)
		{
		case FTTKState::EStep::Setup:
		{
			GameMode->SetRound(Case.Round);
			GameMode->SetRoundTimerPaused(true);
			RemoveAllEnemies(World);

			UGSWeaponData* WeaponData = UGSDebugLibrary::FindWeaponData(Case.Weapon);
			UGSDebugLibrary::GiveWeaponTo(GetPC(), WeaponData);

			Player->TeleportTo(FVector(0.f, 0.f, 100.f), FRotator::ZeroRotator);
			const FVector EnemyNav(400.f, 0.f, 0.f);
			AGSEnemyCharacter* Enemy = AGSEnemyCharacter::SpawnEnemy(World, UGSDebugLibrary::FindEnemyData(Case.Enemy), EnemyNav, Player->GetActorLocation());
			if (!TestNotNull(FString::Printf(TEXT("Spawned %s"), *Case.Enemy), Enemy))
			{
				++State->CaseIndex;
				return false;
			}
			// Freeze it: no AI, no movement.
			if (AAIController* AIC = Cast<AAIController>(Enemy->GetController()))
			{
				if (UBrainComponent* Brain = AIC->GetBrainComponent())
				{
					Brain->StopLogic(TEXT("TTK test"));
				}
				AIC->StopMovement();
			}
			Enemy->GetCharacterMovement()->DisableMovement();

			State->Target = Enemy;
			State->TargetMaxHealth = GetMaxHealth(Enemy->GetAbilitySystemComponent());
			State->AimFrames = 0;
			State->FirstHitTime = -1.0;
			State->CaseStartTime = Now;
			State->Step = FTTKState::EStep::Aim;
			return false;
		}

		case FTTKState::EStep::Aim:
		{
			AGSEnemyCharacter* Enemy = State->Target.Get();
			if (!Enemy)
			{
				State->Step = FTTKState::EStep::Setup;
				++State->CaseIndex;
				return false;
			}
			AimAt(*Enemy);
			if (++State->AimFrames >= 5) // let the camera settle on the new view
			{
				State->AmmoBefore = Weapons->GetCurrentAmmo();
				State->Step = FTTKState::EStep::Fire;
			}
			return false;
		}

		case FTTKState::EStep::Fire:
		{
			AGSEnemyCharacter* Enemy = State->Target.Get();
			UAbilitySystemComponent* EnemyASC = Enemy ? Enemy->GetAbilitySystemComponent() : nullptr;
			const bool bDead = !Enemy || !EnemyASC || Enemy->GetHealthComponent()->IsDead();
			if (!bDead)
			{
				AimAt(*Enemy);
				UGSAbilitySystemComponent* ASC = GetPlayerASC();
				ASC->AbilityInputTagPressed(GSGameplayTags::Ability_Fire);
				ASC->AbilityInputTagReleased(GSGameplayTags::Ability_Fire);
				if (State->FirstHitTime < 0.0 && GetHealth(EnemyASC) < State->TargetMaxHealth)
				{
					State->FirstHitTime = Now;
				}
			}

			const bool bNowDead = !Enemy || Enemy->GetHealthComponent()->IsDead();
			const bool bTimedOut = Now - State->CaseStartTime > 10.0;
			if (bNowDead || bTimedOut)
			{
				const UGSWeaponData* WeaponData = Weapons->GetCurrentWeaponData();
				const int32 Shots = State->AmmoBefore - Weapons->GetCurrentAmmo();
				const int32 Expected = FMath::CeilToInt(State->TargetMaxHealth / WeaponData->Damage);
				const float IdealTime = (Expected - 1) * WeaponData->GetRefireInterval(1.f);
				const float Measured = State->FirstHitTime >= 0.0 ? static_cast<float>(Now - State->FirstHitTime) : -1.f;

				const FString Line = FString::Printf(TEXT("[ttk] Round %2d  %-12s %5.0f HP  %-6s (%2.0f dmg): %d shots (expected %d), %.2f s measured, %.2f s ideal%s"),
					Case.Round, *Case.Enemy, State->TargetMaxHealth, *Case.Weapon, WeaponData->Damage, Shots, Expected, Measured, IdealTime,
					bTimedOut ? TEXT("  TIMED OUT") : TEXT(""));
				UE_LOG(LogBanditBaller, Log, TEXT("%s"), *Line);
				AddInfo(Line);
				TestFalse(FString::Printf(TEXT("Round %d %s vs %s did not time out"), Case.Round, *Case.Enemy, *Case.Weapon), bTimedOut);
				TestEqual(FString::Printf(TEXT("Round %d %s vs %s: shots to kill"), Case.Round, *Case.Enemy, *Case.Weapon), Shots, Expected);

				++State->CaseIndex;
				State->Step = FTTKState::EStep::Setup;
			}
			return false;
		}
		}
		return false;
	}, 180.0);

	Step([]()
	{
		GetGameMode()->SetRoundTimerPaused(false);
		UGSDebugLibrary::SetGodMode(GetPC(), false);
	});
	EndPIE();
	return true;
}


// ---------------------------------------------------------------------------
// Economy: cash pickups
// ---------------------------------------------------------------------------

namespace GSTests
{
	UGSCashPickupSubsystem* GetCashSubsystem()
	{
		UWorld* World = GetPIEWorld();
		return World ? World->GetSubsystem<UGSCashPickupSubsystem>() : nullptr;
	}

	/** The permanent cash balance (UGSProfileSubsystem of the PIE GameInstance). */
	int32 GetPlayerCash()
	{
		const UGSProfileSubsystem* Profile = UGSProfileSubsystem::Get(GetPIEWorld());
		return Profile ? Profile->GetCash() : -1;
	}

	int32 GetCashEarnedStat()
	{
		const AGSGameState* GS = GetGameState();
		return GS && GS->GetRunStats() ? GS->GetRunStats()->GetCashEarned() : -1;
	}

	int32 SumActiveCash()
	{
		int32 Sum = 0;
		for (const AGSCashPickup* Pickup : GetCashSubsystem()->GetActivePickups())
		{
			Sum += (Pickup && Pickup->IsCash()) ? Pickup->GetValue() : 0;
		}
		return Sum;
	}

	UGSComboComponent* GetPlayerCombo()
	{
		const AGSPlayerState* PS = GetPC() ? GetPC()->GetPlayerState<AGSPlayerState>() : nullptr;
		return PS ? PS->GetComboComponent() : nullptr;
	}

	int32 CountMagnetizedCash()
	{
		int32 Count = 0;
		for (const AGSCashPickup* Pickup : GetCashSubsystem()->GetActivePickups())
		{
			Count += (Pickup && Pickup->IsCash() && Pickup->IsMagnetized()) ? 1 : 0;
		}
		return Count;
	}

	/** Spawn a frozen BeatCop at Location and kill it as the player, so it drops its CashValue. */
	bool KillEnemyForCash(FAutomationTestBase* Test, const FVector& Location, FVector& OutDropOrigin, int32& OutCashValue)
	{
		UGSEnemyData* Data = UGSDebugLibrary::FindEnemyData(TEXT("BeatCop"));
		AGSEnemyCharacter* Enemy = Data ? AGSEnemyCharacter::SpawnEnemy(GetPIEWorld(), Data, Location, GetPlayer()->GetActorLocation()) : nullptr;
		if (!Test->TestNotNull(TEXT("Spawned a BeatCop to drop cash"), Enemy))
		{
			return false;
		}
		if (AAIController* AIC = Cast<AAIController>(Enemy->GetController()))
		{
			if (UBrainComponent* Brain = AIC->GetBrainComponent())
			{
				Brain->StopLogic(TEXT("Cash test"));
			}
			AIC->StopMovement();
		}
		Enemy->GetCharacterMovement()->DisableMovement();

		OutDropOrigin = Enemy->GetActorLocation();
		OutCashValue = Data->CashValue;
		// The drop is worth exactly CashValue: end any kill combo an earlier kill of the test started.
		if (UGSComboComponent* Combo = GetPlayerCombo())
		{
			Combo->EndCombo(EGSComboEndReason::Reset);
		}
		ApplyDamage(Enemy->GetAbilitySystemComponent(), 100000.f, GetPlayerASC());
		return Test->TestTrue(TEXT("Cash test enemy died"), Enemy->GetHealthComponent()->IsDead());
	}

	/** Enqueue: wait Seconds of PIE world time. */
	void WaitWorldSeconds(FAutomationTestBase* Test, double Seconds)
	{
		TSharedRef<double> End = MakeShared<double>(-1.0);
		WaitUntil(Test, FString::Printf(TEXT("%.1f s of game time"), Seconds), [End, Seconds]()
		{
			const UWorld* World = GetPIEWorld();
			if (!World)
			{
				return true;
			}
			if (*End < 0.0)
			{
				*End = World->GetTimeSeconds() + Seconds;
			}
			return World->GetTimeSeconds() >= *End;
		});
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSCashPickupsTest, "BanditBaller.Economy.CashPickups", GSTests::TestFlags)
bool FGSCashPickupsTest::RunTest(const FString& Parameters)
{
	struct FCashState
	{
		FVector PlayerHome = FVector(0.f, 0.f, 100.f);
		FVector EnemyAt = FVector(1000.f, 0.f, 0.f);
		FVector DropOrigin = FVector::ZeroVector;
		int32 CashValue = 0;
		int32 Pieces = 0;
		int32 CashBefore = 0;
		int32 EarnedBefore = 0;
		int32 CollectedBefore = 0;
		int32 CreatedBefore = 0;
		int32 ExpiredBefore = 0;
		bool bSawBlinking = false;
	};
	TSharedRef<FCashState> State = MakeShared<FCashState>();

	BeginPIE(this);

	// 1) Split rules + a drop that lands out of reach.
	Step([this, State]()
	{
		AGSGameMode* GameMode = GetGameMode();
		UGSCashPickupSubsystem* Cash = GetCashSubsystem();
		const UGSCashSettings* Settings = GameMode ? GameMode->GetCashSettings() : nullptr;
		if (!TestNotNull(TEXT("Cash subsystem"), Cash) || !TestNotNull(TEXT("BP_GSGameMode has CashSettings (DA_CashSettings)"), Settings))
		{
			return;
		}
		GameMode->SetRound(1);
		GameMode->SetRoundTimerPaused(true);
		RemoveAllEnemies(GetPIEWorld());
		UGSDebugLibrary::SetGodMode(GetPC(), true);
		GetPlayer()->TeleportTo(State->PlayerHome, FRotator::ZeroRotator);

		for (const int32 Total : { 1, 3, 10, 15, 37, 500 })
		{
			TArray<int32> Pieces;
			UGSCashPickupSubsystem::SplitValue(*Settings, Total, Pieces);
			int32 Sum = 0;
			bool bAllPositive = true;
			for (const int32 Piece : Pieces)
			{
				Sum += Piece;
				bAllPositive &= Piece >= 1;
			}
			TestEqual(FString::Printf(TEXT("Split $%d: pieces sum to the value"), Total), Sum, Total);
			TestTrue(FString::Printf(TEXT("Split $%d: every piece worth >= 1"), Total), bAllPositive);
			TestTrue(FString::Printf(TEXT("Split $%d: %d pieces within [min(%d, value), %d]"), Total, Pieces.Num(), Settings->MinPieces, Settings->MaxPieces),
				Pieces.Num() >= FMath::Min(Settings->MinPieces, Total) && Pieces.Num() <= Settings->MaxPieces);
		}

		const float Radius = GetPlayerASC()->GetNumericAttribute(UGSAttributeSet::GetPickupRadiusAttribute());
		TestTrue(FString::Printf(TEXT("Player starts with a PickupRadius (%.0f cm)"), Radius), Radius > 0.f);
		TestTrue(TEXT("Test drop lands outside the pickup radius"), Radius < 1000.f - Settings->ScatterRadiusMax - 100.f);

		State->CashBefore = GetPlayerCash();
		State->EarnedBefore = GetCashEarnedStat();
		State->CollectedBefore = Cash->GetNumCollected();

		if (!KillEnemyForCash(this, State->EnemyAt, State->DropOrigin, State->CashValue))
		{
			return;
		}
		TArray<int32> Expected;
		UGSCashPickupSubsystem::SplitValue(*Settings, State->CashValue, Expected);
		State->Pieces = Expected.Num();
		TestTrue(TEXT("Enemy has a CashValue"), State->CashValue > 0);
		TestEqual(TEXT("Drop spawned the split's piece count"), Cash->GetNumActiveOfKind(EGSPickupKind::Cash), State->Pieces);
		TestEqual(TEXT("Drop pieces add up to the enemy's CashValue"), SumActiveCash(), State->CashValue);
		TestTrue(TEXT("Pool prewarmed at least PoolPrewarm pickups"), Cash->GetNumCreated() >= Settings->PoolPrewarm);
	});
	WaitWorldSeconds(this, 1.0);
	Step([this, State]()
	{
		UGSCashPickupSubsystem* Cash = GetCashSubsystem();
		const UGSCashSettings* Settings = GetGameMode()->GetCashSettings();
		TestEqual(TEXT("Out of reach: pieces stay on the ground"), Cash->GetNumActiveOfKind(EGSPickupKind::Cash), State->Pieces);
		TestEqual(TEXT("Out of reach: nothing flies to the player"), CountMagnetizedCash(), 0);
		TestEqual(TEXT("Out of reach: no cash yet"), GetPlayerCash(), State->CashBefore);
		for (const AGSCashPickup* Pickup : Cash->GetActivePickups())
		{
			const float Flat = FVector::Dist2D(Pickup->GetActorLocation(), State->DropOrigin);
			TestTrue(FString::Printf(TEXT("Piece scattered within %.0f cm of the body (%.0f)"), Settings->ScatterRadiusMax, Flat), Flat <= Settings->ScatterRadiusMax + 1.f);
			TestTrue(TEXT("Piece is visible"), !Pickup->IsHidden());
		}

		// 2) Walk into range (beside the corpse): everything flies in and pays out.
		GetPlayer()->TeleportTo(State->DropOrigin - FVector(120.f, 0.f, 0.f), FRotator::ZeroRotator);
	});
	WaitUntil(this, TEXT("pieces in range to be collected"), []() { return GetCashSubsystem()->GetNumActiveOfKind(EGSPickupKind::Cash) == 0; }, 10.0);
	Step([this, State]()
	{
		UGSCashPickupSubsystem* Cash = GetCashSubsystem();
		TestEqual(TEXT("Collected: player cash += CashValue"), GetPlayerCash(), State->CashBefore + State->CashValue);
		TestEqual(TEXT("Collected: run stats CashEarned += CashValue"), GetCashEarnedStat(), State->EarnedBefore + State->CashValue);
		TestEqual(TEXT("Collected: every piece counted"), Cash->GetNumCollected(), State->CollectedBefore + State->Pieces);
		if (const UGSHUDWidget* HUD = GetPC()->GetGSHUD())
		{
			TestEqual(TEXT("HUD cash counter follows OnCashChanged"), HUD->GetDisplayedCash(), GetPlayerCash());
			TestTrue(TEXT("HUD shows a +$N popup"), HUD->GetActiveCashPopupTotal() > 0);
		}
		else
		{
			AddError(TEXT("No UGSHUDWidget on the player controller"));
		}

		// 3) Pool reuse + the round-clear vacuum.
		GetPlayer()->TeleportTo(State->PlayerHome, FRotator::ZeroRotator);
		State->CreatedBefore = Cash->GetNumCreated();
		State->CashBefore = GetPlayerCash();
		KillEnemyForCash(this, State->EnemyAt, State->DropOrigin, State->CashValue);
		TestEqual(TEXT("Second drop reuses pooled pickups (none created)"), Cash->GetNumCreated(), State->CreatedBefore);
	});
	WaitWorldSeconds(this, 1.0);
	Step([this, State]()
	{
		TestEqual(TEXT("Before the vacuum: pieces wait on the ground"), CountMagnetizedCash(), 0);
		VacuumAllPickups(); // what a round's clear does (Prompt 59: no RoundClear phase)
		TestEqual(TEXT("Vacuum: every piece flies to the player"), CountMagnetizedCash(), GetCashSubsystem()->GetNumActiveOfKind(EGSPickupKind::Cash));
	});
	WaitUntil(this, TEXT("vacuumed pieces to arrive"), []() { return GetCashSubsystem()->GetNumActiveOfKind(EGSPickupKind::Cash) == 0; }, 10.0);
	Step([this, State]()
	{
		TestEqual(TEXT("The vacuum paid the whole drop"), GetPlayerCash(), State->CashBefore + State->CashValue);

		// 4) Expiry: short lifetime, out of reach.
		IConsoleManager::Get().FindConsoleVariable(TEXT("gs.Cash.Lifetime"))->Set(2.f, ECVF_SetByCode);
		UGSCashPickupSubsystem* Cash = GetCashSubsystem();
		State->ExpiredBefore = Cash->GetNumExpired();
		State->CashBefore = GetPlayerCash();
		KillEnemyForCash(this, State->EnemyAt, State->DropOrigin, State->CashValue);
	});
	WaitUntil(this, TEXT("uncollected pieces to expire"), [State]()
	{
		for (const AGSCashPickup* Pickup : GetCashSubsystem()->GetActivePickups())
		{
			State->bSawBlinking |= Pickup && Pickup->IsBlinking();
		}
		return GetCashSubsystem()->GetNumActiveOfKind(EGSPickupKind::Cash) == 0;
	}, 10.0);
	Step([this, State]()
	{
		UGSCashPickupSubsystem* Cash = GetCashSubsystem();
		TestEqual(TEXT("Expired: every piece counted"), Cash->GetNumExpired(), State->ExpiredBefore + State->Pieces);
		TestEqual(TEXT("Expired: no cash paid"), GetPlayerCash(), State->CashBefore);
		TestTrue(TEXT("Pieces blink before they vanish"), State->bSawBlinking);
		// The kills' XP orbs (and any health orbs) never expire, so they are still out; everything else is back in the pool.
		TestEqual(TEXT("Expired pickups are back in the pool (orbs stay)"),
			Cash->GetNumPooled() + Cash->GetNumActiveOfKind(EGSPickupKind::XP) + Cash->GetNumActiveOfKind(EGSPickupKind::Health), Cash->GetNumCreated());

		IConsoleManager::Get().FindConsoleVariable(TEXT("gs.Cash.Lifetime"))->Set(0.f, ECVF_SetByCode);
		GetGameMode()->SetRoundTimerPaused(false);
		UGSDebugLibrary::SetGodMode(GetPC(), false);
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// XP orbs
// ---------------------------------------------------------------------------

namespace GSTests
{
	AGSCashPickup* FindActiveXPOrb()
	{
		for (AGSCashPickup* Pickup : GetCashSubsystem()->GetActivePickups())
		{
			if (Pickup && Pickup->IsXPOrb())
			{
				return Pickup;
			}
		}
		return nullptr;
	}

	int32 GetPlayerTotalXP()
	{
		const AGSPlayerState* PS = GetPC() ? GetPC()->GetPlayerState<AGSPlayerState>() : nullptr;
		return PS ? PS->GetProgressionComponent()->GetTotalXP() : -1;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSXPOrbsTest, "BanditBaller.Economy.XPOrbs", GSTests::TestFlags)
bool FGSXPOrbsTest::RunTest(const FString& Parameters)
{
	struct FOrbState
	{
		FVector PlayerHome = FVector(0.f, 0.f, 100.f);
		FVector EnemyAt = FVector(1000.f, 0.f, 0.f);
		FVector DropOrigin = FVector::ZeroVector;
		int32 CashValue = 0;
		int32 XPValue = 0;
		int32 ExpectedXP = 0;
		int32 TotalBefore = 0;
		int32 EarnedBefore = 0;
		int32 CollectedBefore = 0;
	};
	TSharedRef<FOrbState> S = MakeShared<FOrbState>();

	BeginPIE(this);

	// A kill drops one orb out of reach; no XP yet.
	Step([this, S]()
	{
		AGSGameMode* GameMode = GetGameMode();
		const UGSCashSettings* Settings = GameMode->GetCashSettings();
		if (!TestNotNull(TEXT("Pickup settings (DA_CashSettings)"), Settings))
		{
			return;
		}
		GameMode->SetRoundTimerPaused(true);
		GameMode->RestartRunWithSeed(41);
		RemoveAllEnemies(GetPIEWorld());
		UGSDebugLibrary::SetGodMode(GetPC(), true);
		GetPlayer()->TeleportTo(S->PlayerHome, FRotator::ZeroRotator);
		GetPlayerASC()->SetNumericAttributeBase(UGSAttributeSet::GetXPGainAttribute(), 1.5f);
		IConsoleManager::Get().FindConsoleVariable(TEXT("gs.Cash.Lifetime"))->Set(1.5f, ECVF_SetByCode);
		TestEqual(TEXT("XP orbs never expire by default"), Settings->XPOrbLifetime, 0.f);

		const UGSEnemyData* Data = UGSDebugLibrary::FindEnemyData(TEXT("BeatCop"));
		S->XPValue = Data ? Data->XPValue : 0;
		S->ExpectedXP = FMath::RoundToInt(S->XPValue * 1.5f);
		S->TotalBefore = GetPlayerTotalXP();
		S->EarnedBefore = GetGameState()->GetRunStats()->GetXPEarned();
		S->CollectedBefore = GetCashSubsystem()->GetNumXPOrbsCollected();
		if (!KillEnemyForCash(this, S->EnemyAt, S->DropOrigin, S->CashValue))
		{
			return;
		}
		TestEqual(TEXT("Kill grants no XP"), GetPlayerTotalXP(), S->TotalBefore);
		TestEqual(TEXT("One XP orb"), GetCashSubsystem()->GetNumActiveOfKind(EGSPickupKind::XP), 1);
		const AGSCashPickup* Orb = FindActiveXPOrb();
		if (TestNotNull(TEXT("XP orb"), Orb))
		{
			TestEqual(TEXT("Orb worth the enemy's XPValue"), Orb->GetValue(), S->XPValue);
			TestEqual(TEXT("Orb has no expiry"), Orb->GetExpireAtServerTime(), 0.0);
			TestTrue(TEXT("Orb uses the XP orb mesh"), Settings->XPOrbLook.Mesh && Orb->GetMesh()->GetStaticMesh() == Settings->XPOrbLook.Mesh);
			TestTrue(TEXT("Orb uses the XP orb material"), Settings->XPOrbLook.Material && Orb->GetMesh()->GetMaterial(0) == Settings->XPOrbLook.Material);
			TestFalse(TEXT("Orb is visible"), Orb->IsHidden());
		}
	});

	// Cash expires (1.5 s); the orb stays and doesn't blink.
	WaitWorldSeconds(this, 2.5);
	Step([this, S]()
	{
		TestEqual(TEXT("Cash expired"), GetCashSubsystem()->GetNumActiveOfKind(EGSPickupKind::Cash), 0);
		const AGSCashPickup* Orb = FindActiveXPOrb();
		TestTrue(TEXT("Orb still on the ground"), Orb && !Orb->IsMagnetized());
		TestFalse(TEXT("Orb doesn't blink"), Orb && Orb->IsBlinking());
		TestEqual(TEXT("Still no XP"), GetPlayerTotalXP(), S->TotalBefore);
		if (Orb)
		{
			GetPlayer()->TeleportTo(Orb->GetActorLocation() + FVector(-60.f, 0.f, 60.f), FRotator::ZeroRotator);
		}
	});
	WaitUntil(this, TEXT("orb in range to be collected"), []() { return GetCashSubsystem()->GetNumActiveOfKind(EGSPickupKind::XP) == 0; }, 10.0);

	// XP at pickup with XPGain; popup where it was collected; then the round-clear vacuum.
	Step([this, S]()
	{
		TestEqual(TEXT("Collected: XPValue x XPGain"), GetPlayerTotalXP() - S->TotalBefore, S->ExpectedXP);
		TestEqual(TEXT("Run stats XP earned at pickup"), GetGameState()->GetRunStats()->GetXPEarned() - S->EarnedBefore, S->ExpectedXP);
		TestEqual(TEXT("Orb counted as collected"), GetCashSubsystem()->GetNumXPOrbsCollected(), S->CollectedBefore + 1);
		const UGSHUDWidget* HUD = GetPC()->GetGSHUD();
		TestTrue(TEXT("+N XP popup shown"), HUD && HUD->GetActiveXPPopupTotal() >= S->ExpectedXP);
		TestTrue(TEXT("Popup where the orb was collected"), HUD && HUD->GetLastXPPopupAnchor().Equals(GetCashSubsystem()->GetLastXPCollectLocation(), 1.f));

		GetPlayer()->TeleportTo(S->PlayerHome, FRotator::ZeroRotator);
		S->TotalBefore = GetPlayerTotalXP();
		KillEnemyForCash(this, S->EnemyAt, S->DropOrigin, S->CashValue);
	});
	WaitWorldSeconds(this, 1.0);
	Step([this]()
	{
		TestTrue(TEXT("Out of reach: orb waits"), FindActiveXPOrb() && !FindActiveXPOrb()->IsMagnetized());
		VacuumAllPickups(); // what a round's clear does (Prompt 59: no RoundClear phase)
		TestTrue(TEXT("Vacuum: orb flies to the player"), FindActiveXPOrb() && FindActiveXPOrb()->IsMagnetized());
	});
	WaitUntil(this, TEXT("vacuumed orb to arrive"), []() { return GetCashSubsystem()->GetNumActiveOfKind(EGSPickupKind::XP) == 0; }, 10.0);

	// gs.XP.Add stays instant; a new run clears orbs on the ground.
	Step([this, S]()
	{
		TestEqual(TEXT("The vacuum paid the orb"), GetPlayerTotalXP() - S->TotalBefore, S->ExpectedXP);

		const int32 Before = GetPlayerTotalXP();
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("XPAdd"), { TEXT("5") });
		TestEqual(TEXT("gs.XP.Add is instant"), GetPlayerTotalXP() - Before, 5);

		AGSGameMode* GameMode = GetGameMode();
		GameMode->SetRound(1);
		GameMode->SetRoundTimerPaused(true);
		KillEnemyForCash(this, S->EnemyAt, S->DropOrigin, S->CashValue);
		TestEqual(TEXT("Orb on the ground before the new run"), GetCashSubsystem()->GetNumActiveOfKind(EGSPickupKind::XP), 1);
		GameMode->RestartRunWithSeed(42);
		TestEqual(TEXT("New run clears XP orbs"), GetCashSubsystem()->GetNumActiveOfKind(EGSPickupKind::XP), 0);
		TestEqual(TEXT("New run: XP 0"), GetPlayerTotalXP(), 0);

		// A dead player collects nothing.
		KillEnemyForCash(this, S->EnemyAt, S->DropOrigin, S->CashValue);
		const AGSCashPickup* Orb = FindActiveXPOrb();
		UGSDebugLibrary::SetGodMode(GetPC(), false);
		ApplyDamage(GetPlayerASC(), 100000.f);
		TestTrue(TEXT("Player is dead"), GetPlayerASC()->HasMatchingGameplayTag(GSGameplayTags::State_Dead));
		if (Orb)
		{
			GetPlayer()->SetActorLocation(Orb->GetActorLocation() + FVector(-60.f, 0.f, 60.f), false, nullptr, ETeleportType::TeleportPhysics);
		}
	});
	WaitWorldSeconds(this, 1.5);
	Step([this]()
	{
		TestEqual(TEXT("Dead player: orb stays"), GetCashSubsystem()->GetNumActiveOfKind(EGSPickupKind::XP), 1);
		TestEqual(TEXT("Dead player: no XP"), GetPlayerTotalXP(), 0);
		IConsoleManager::Get().FindConsoleVariable(TEXT("gs.Cash.Lifetime"))->Set(0.f, ECVF_SetByCode);
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// XP and player levels
// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSXPAndLevelsTest, "BanditBaller.Progression.XPAndLevels", GSTests::TestFlags)
bool FGSXPAndLevelsTest::RunTest(const FString& Parameters)
{
	struct FXPState
	{
		int32 TotalBefore = 0;
		int32 OrbsBefore = 0;
		int32 MeleeXP = 0;
	};
	TSharedRef<FXPState> S = MakeShared<FXPState>();

	BeginPIE(this);
	Step([this, S]()
	{
		AGSGameMode* GameMode = GetGameMode();
		AGSGameState* GameState = GetGameState();
		UGSRunStats* Stats = GameState ? GameState->GetRunStats() : nullptr;
		AGSPlayerController* PC = GetPC();
		AGSPlayerState* PS = PC ? PC->GetPlayerState<AGSPlayerState>() : nullptr;
		UGSProgressionComponent* Progression = PS ? PS->GetProgressionComponent() : nullptr;
		const UGSXPCurve* Curve = GameMode ? GameMode->GetXPCurve() : nullptr;
		UAbilitySystemComponent* ASC = GetPlayerASC();
		if (!TestNotNull(TEXT("Run stats"), Stats) || !TestNotNull(TEXT("Progression component"), Progression)
			|| !TestNotNull(TEXT("XPCurve on the GameMode (DA_XPCurve)"), Curve) || !TestNotNull(TEXT("Player ASC"), ASC))
		{
			return;
		}

		// Curve (DA_XPCurve): level 2 = 100 XP, then +30 more for each level after that. No cap.
		TestEqual(TEXT("DA_XPCurve BaseXP"), Curve->BaseXP, 100);
		TestEqual(TEXT("DA_XPCurve XPIncreasePerLevel"), Curve->XPIncreasePerLevel, 30);
		TestEqual(TEXT("XP to reach level 1"), Curve->GetXPToReachLevel(1), 0);
		TestEqual(TEXT("XP to reach level 2"), Curve->GetXPToReachLevel(2), 100);
		TestEqual(TEXT("XP to reach level 3 (+30)"), Curve->GetXPToReachLevel(3), 130);
		TestEqual(TEXT("XP to reach level 10"), Curve->GetXPToReachLevel(10), 340);
		TestEqual(TEXT("XP to reach level 51 (past the old cap)"), Curve->GetXPToReachLevel(51), 1570);
		TestEqual(TEXT("XP to reach level 1000"), Curve->GetXPToReachLevel(1000), 30040);
		bool bStepsEqual = true;
		int64 Sum = 0;
		for (int32 Level = 2; Level <= 300; ++Level)
		{
			bStepsEqual &= Level == 2 || Curve->GetXPToReachLevel(Level) - Curve->GetXPToReachLevel(Level - 1) == 30;
			Sum += Curve->GetXPToReachLevel(Level);
			bStepsEqual &= Curve->GetTotalXPToReachLevel(Level) == Sum;
		}
		TestTrue(TEXT("Each level needs exactly 30 more, and the totals match the per-level sum (to level 300)"), bStepsEqual);
		FString Table;
		for (const int32 Level : { 2, 3, 4, 5, 6, 7, 8, 9, 10, 25, 50, 100 })
		{
			Table += FString::Printf(TEXT(" L%d=%d (total %lld)"), Level, Curve->GetXPToReachLevel(Level), Curve->GetTotalXPToReachLevel(Level));
		}
		AddInfo(FString::Printf(TEXT("[xp] XP needed:%s"), *Table));

		// Fresh run: level 1, nothing earned; XPGain starts at 1 (GE_InitPlayerStats).
		GameMode->SetRoundTimerPaused(true);
		GameMode->RestartRunWithSeed(777);
		TestEqual(TEXT("Start level"), Progression->GetLevel(), 1);
		TestEqual(TEXT("Start XP"), Progression->GetCurrentXP(), 0);
		TestEqual(TEXT("XP for level 2"), Progression->GetXPForNextLevel(), 100);
		TestEqual(TEXT("XPGain default"), ASC->GetNumericAttribute(UGSAttributeSet::GetXPGainAttribute()), 1.f, 0.001f);

		// Partial XP, then one big gain: two level-ups in a row with the remainder carried over.
		GameMode->AwardXP(PS, 60.f, false);
		TestEqual(TEXT("60 XP stays in level 1"), Progression->GetLevel(), 1);
		TestEqual(TEXT("60 XP into level 1"), Progression->GetCurrentXP(), 60);
		GameMode->AwardXP(PS, 200.f, false);
		TestEqual(TEXT("260 XP -> level 3"), Progression->GetLevel(), 3);
		TestEqual(TEXT("Leftover carries over (260 - 100 - 130)"), Progression->GetCurrentXP(), 30);
		TestEqual(TEXT("XP for level 4"), Progression->GetXPForNextLevel(), Curve->GetXPToReachLevel(4));
		if (const UGSHUDWidget* HUD = PC->GetGSHUD())
		{
			TestEqual(TEXT("HUD level follows OnLevelUp"), HUD->GetDisplayedLevel(), 3);
			TestEqual(TEXT("HUD XP bar fill"), HUD->GetDisplayedXPPercent(), 30.f / Curve->GetXPToReachLevel(4), 0.001f);
			TestEqual(TEXT("HUD level label"), HUD->GetLevelLabelText(), FString(TEXT("LV 3")));
			TestEqual(TEXT("HUD XP text"), HUD->GetXPLabelText(), FString(TEXT("30 / 160 XP")));
		}
		else
		{
			AddError(TEXT("No HUD widget on the player controller"));
		}

		// The two level-ups queued one offer each (one open, one waiting; game paused); take them so orbs can fly.
		const UGSUpgradeComponent* Upgrades = PS->GetUpgradeComponent();
		TestTrue(TEXT("Two level-ups: an offer open"), Upgrades->HasOpenOffer());
		TestEqual(TEXT("Two level-ups: one more offer queued"), Upgrades->GetQueuedOffers(), 1);
		TestEqual(TEXT("Two upgrade offers"), PickAllUpgradeOffers(), 2);

		// A kill grants no XP itself; it drops one orb worth XPValue.
		S->TotalBefore = Progression->GetTotalXP();
		S->OrbsBefore = GetCashSubsystem()->GetNumXPOrbsDropped();
		KillTestEnemyAsPlayer(this);
		TestEqual(TEXT("Kill grants no XP by itself"), Progression->GetTotalXP(), S->TotalBefore);
		TestEqual(TEXT("Kill drops one XP orb"), GetCashSubsystem()->GetNumXPOrbsDropped(), S->OrbsBefore + 1);
		GetCashSubsystem()->VacuumAll();
	});
	WaitUntil(this, TEXT("XP orb 1 collected"), []() { return GetCashSubsystem()->GetNumActiveOfKind(EGSPickupKind::XP) == 0; }, 10.0);
	Step([this, S]()
	{
		UGSProgressionComponent* Progression = GetPC()->GetPlayerState<AGSPlayerState>()->GetProgressionComponent();
		const UGSEnemyData* MeleeData = UGSDebugLibrary::FindEnemyData(TEXT("BeatCop"));
		S->MeleeXP = MeleeData ? MeleeData->XPValue : 0;
		TestTrue(TEXT("Beat Cop has an XPValue"), S->MeleeXP > 0);
		TestEqual(TEXT("Collected orb grants XPValue"), Progression->GetTotalXP() - S->TotalBefore, S->MeleeXP);

		// XPGain applies at pickup.
		GetPlayerASC()->SetNumericAttributeBase(UGSAttributeSet::GetXPGainAttribute(), 2.f);
		S->TotalBefore = Progression->GetTotalXP();
		KillTestEnemyAsPlayer(this);
		GetCashSubsystem()->VacuumAll();
	});
	WaitUntil(this, TEXT("XP orb 2 collected"), []() { return GetCashSubsystem()->GetNumActiveOfKind(EGSPickupKind::XP) == 0; }, 10.0);
	Step([this, S]()
	{
		AGSGameMode* GameMode = GetGameMode();
		UGSRunStats* Stats = GetGameState()->GetRunStats();
		AGSPlayerState* PS = GetPC()->GetPlayerState<AGSPlayerState>();
		UGSProgressionComponent* Progression = PS->GetProgressionComponent();
		const UGSXPCurve* Curve = GameMode->GetXPCurve();
		TestEqual(TEXT("Orb grants XPValue x XPGain (2) at pickup"), Progression->GetTotalXP() - S->TotalBefore, S->MeleeXP * 2);
		GetPlayerASC()->SetNumericAttributeBase(UGSAttributeSet::GetXPGainAttribute(), 1.f);

		// Run stats.
		const int32 MeleeXP = S->MeleeXP;
		TestEqual(TEXT("Run stats XP earned"), Stats->GetXPEarned(), 260 + MeleeXP * 3);
		TestEqual(TEXT("Run stats level reached"), Stats->GetLevelReached(), Progression->GetLevel());

		// Debug set level: exactly level N with 0 XP into it.
		GameMode->SetPlayerLevelForDebug(PS, 10);
		TestEqual(TEXT("SetLevel 10"), Progression->GetLevel(), 10);
		TestEqual(TEXT("SetLevel leaves 0 XP"), Progression->GetCurrentXP(), 0);
		TestEqual(TEXT("XP for level 11"), Progression->GetXPForNextLevel(), Curve->GetXPToReachLevel(11));
		TestEqual(TEXT("Level reached follows SetLevel"), Stats->GetLevelReached(), 10);

		// A big gain past the old cap of 50: from level 10 to level 60 and 7 XP into it, one offer per level gained.
		PickAllUpgradeOffers(); // SetLevel 10 queued 9 offers
		const UGSUpgradeComponent* Upgrades = PS->GetUpgradeComponent();
		TestFalse(TEXT("No offer before the big gain"), Upgrades->HasOpenOffer());
		const int64 Gain = Curve->GetTotalXPToReachLevel(60) - Curve->GetTotalXPToReachLevel(10) + 7;
		GameMode->AwardXP(PS, static_cast<float>(Gain), false);
		TestTrue(TEXT("Big gain: an offer open"), Upgrades->HasOpenOffer());
		TestEqual(TEXT("Big gain: one offer per level gained (50)"), Upgrades->GetQueuedOffers() + 1, 50);
		TestEqual(TEXT("No cap: level 60"), Progression->GetLevel(), 60);
		TestEqual(TEXT("Leftover carries over past 50"), Progression->GetCurrentXP(), 7);
		TestEqual(TEXT("A next level is always there"), Progression->GetXPForNextLevel(), Curve->GetXPToReachLevel(61));
		PickAllUpgradeOffers();

		// A new run resets levels and XP stats.
		GameMode->RestartRunWithSeed(778);
		TestEqual(TEXT("New run: level 1"), Progression->GetLevel(), 1);
		TestEqual(TEXT("New run: total XP 0"), Progression->GetTotalXP(), 0);
		TestEqual(TEXT("New run: XP earned 0"), Stats->GetXPEarned(), 0);
		TestEqual(TEXT("New run: level reached 1"), Stats->GetLevelReached(), 1);
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// Level-up rewards
// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSLevelUpRewardsTest, "BanditBaller.Progression.LevelUpRewards", GSTests::TestFlags)
bool FGSLevelUpRewardsTest::RunTest(const FString& Parameters)
{
	struct FState
	{
		float BaseMaxHealth = 0.f;
		float PerStack = 0.f;
		TSubclassOf<UGameplayEffect> StackEffect;
	};
	TSharedRef<FState> State = MakeShared<FState>();

	struct FContext
	{
		AGSGameMode* GameMode = nullptr;
		AGSPlayerState* PS = nullptr;
		UGSProgressionComponent* Progression = nullptr;
		UGSAbilitySystemComponent* ASC = nullptr;
		const UGSHUDWidget* HUD = nullptr;
		bool IsValid() const { return GameMode && PS && Progression && ASC; }
	};
	auto GetContext = []()
	{
		FContext C;
		C.GameMode = GetGameMode();
		AGSPlayerController* PC = GetPC();
		C.PS = PC ? PC->GetPlayerState<AGSPlayerState>() : nullptr;
		C.Progression = C.PS ? C.PS->GetProgressionComponent() : nullptr;
		C.ASC = GetPlayerASC();
		C.HUD = PC ? PC->GetGSHUD() : nullptr;
		return C;
	};

	// Damage, level up once (XP for exactly the next level), check +1 stack and full health (and the HUD).
	auto LevelUpOnceDamaged = [this, State, GetContext](const TCHAR* Where, float Damage, int32 ExpectedStacks)
	{
		const FContext C = GetContext();
		if (!C.IsValid())
		{
			AddError(FString::Printf(TEXT("%s: missing GameMode / PlayerState / progression / ASC"), Where));
			return;
		}
		ApplyDamage(C.ASC, Damage);
		TestTrue(FString::Printf(TEXT("%s: damaged before the level-up"), Where), GetHealth(C.ASC) < GetMaxHealth(C.ASC));
		const int32 LevelBefore = C.Progression->GetLevel();
		C.GameMode->AwardXP(C.PS, static_cast<float>(C.Progression->GetXPForNextLevel()), false);
		TestEqual(FString::Printf(TEXT("%s: one level gained"), Where), C.Progression->GetLevel(), LevelBefore + 1);
		TestEqual(FString::Printf(TEXT("%s: MaxHealth +%d stacks"), Where, ExpectedStacks), GetMaxHealth(C.ASC), State->BaseMaxHealth + ExpectedStacks * State->PerStack, 0.01f);
		TestEqual(FString::Printf(TEXT("%s: fully healed"), Where), GetHealth(C.ASC), GetMaxHealth(C.ASC), 0.01f);
		if (C.HUD)
		{
			TestEqual(FString::Printf(TEXT("%s: HUD MaxHealth"), Where), C.HUD->GetDisplayedMaxHealth(), GetMaxHealth(C.ASC), 0.01f);
			TestEqual(FString::Printf(TEXT("%s: HUD Health"), Where), C.HUD->GetDisplayedHealth(), GetHealth(C.ASC), 0.01f);
			TestEqual(FString::Printf(TEXT("%s: HUD level"), Where), C.HUD->GetDisplayedLevel(), C.Progression->GetLevel());
		}
		TestEqual(FString::Printf(TEXT("%s: one upgrade offer"), Where), PickAllUpgradeOffers(), 1);
	};

	BeginPIE(this);
	Step([this, State, GetContext]()
	{
		const FContext C = GetContext();
		const UGSLevelRewards* Rewards = C.GameMode ? C.GameMode->GetLevelRewards() : nullptr;
		const UGSXPCurve* Curve = C.GameMode ? C.GameMode->GetXPCurve() : nullptr;
		if (!TestTrue(TEXT("Context"), C.IsValid()) || !TestNotNull(TEXT("LevelRewards on the GameMode (DA_LevelRewards)"), Rewards)
			|| !TestNotNull(TEXT("XP curve"), Curve) || !TestTrue(TEXT("At least one every-level reward"), Rewards->EveryLevelEffects.Num() > 0)
			|| !TestNotNull(TEXT("Full heal effect"), Rewards->FullHealEffect.Get()))
		{
			return;
		}
		TestEqual(TEXT("No level-specific rewards yet"), Rewards->LevelSpecificRewards.Num(), 0);

		C.GameMode->SetRoundTimerPaused(true);
		C.GameMode->RestartRunWithSeed(901);

		State->StackEffect = Rewards->EveryLevelEffects[0];
		const UGameplayEffect* StackCDO = State->StackEffect->GetDefaultObject<UGameplayEffect>();
		TestTrue(TEXT("Every-level reward is GE_LevelUp_MaxHealth (UGSLevelUpMaxHealthEffect)"), StackCDO->IsA<UGSLevelUpMaxHealthEffect>());
		TestTrue(TEXT("MaxHealth reward is infinite"), StackCDO->DurationPolicy == EGameplayEffectDurationType::Infinite);
		if (StackCDO->Modifiers.Num() > 0)
		{
			StackCDO->Modifiers[0].ModifierMagnitude.GetStaticMagnitudeIfPossible(1.f, State->PerStack);
		}
		TestEqual(TEXT("+10 MaxHealth per stack"), State->PerStack, 10.f, 0.001f);
		State->BaseMaxHealth = GetMaxHealth(C.ASC);

		// Damaged, then two level-ups from one XP gain: +20 MaxHealth, full health.
		ApplyDamage(C.ASC, 30.f);
		TestEqual(TEXT("Took 30 damage"), GetHealth(C.ASC), State->BaseMaxHealth - 30.f, 0.01f);
		C.GameMode->AwardXP(C.PS, static_cast<float>(Curve->GetTotalXPToReachLevel(3)), false);
		TestEqual(TEXT("Two level-ups -> level 3"), C.Progression->GetLevel(), 3);
		TestEqual(TEXT("MaxHealth +20 after two level-ups"), GetMaxHealth(C.ASC), State->BaseMaxHealth + 20.f, 0.01f);
		TestEqual(TEXT("Health full after level-ups"), GetHealth(C.ASC), GetMaxHealth(C.ASC), 0.01f);
		TestEqual(TEXT("Two MaxHealth stacks"), C.ASC->GetGameplayEffectCount(State->StackEffect, nullptr), 2);
		if (TestNotNull(TEXT("HUD"), C.HUD))
		{
			TestEqual(TEXT("HUD MaxHealth follows"), C.HUD->GetDisplayedMaxHealth(), State->BaseMaxHealth + 20.f, 0.01f);
			TestEqual(TEXT("HUD Health follows"), C.HUD->GetDisplayedHealth(), State->BaseMaxHealth + 20.f, 0.01f);
			TestEqual(TEXT("HUD level still follows"), C.HUD->GetDisplayedLevel(), 3);
			TestEqual(TEXT("HUD XP bar still follows (0 XP into level 3)"), C.HUD->GetDisplayedXPPercent(), 0.f, 0.001f);
		}
		TestEqual(TEXT("Two level-ups -> two upgrade offers"), PickAllUpgradeOffers(), 2);

		// Right after a round's clear it works the same (Prompt 59: the clear is a moment in Combat, not a RoundClear phase).
		C.GameMode->AdvancePhase(); // PreRound -> Combat
		C.GameMode->AdvancePhase(); // skip: round 1 cleared (the paused round timer holds the roll-over)
		const FGSRoundStats* Round1 = GetGameState()->GetRunStats()->FindRound(1);
		TestTrue(TEXT("Round 1 cleared"), Round1 && Round1->bCleared);
		TestTrue(TEXT("Still Combat after the clear"), GetGameState()->GetRoundPhase() == EGSRoundPhase::Combat);
	});
	Step([LevelUpOnceDamaged]() { LevelUpOnceDamaged(TEXT("After a round clear"), 25.f, 3); });
	// (The in-town Market District visit is gone: the hub is its own map with no XP.)

	Step([this, State, GetContext]()
	{
		const FContext C = GetContext();
		if (!C.IsValid())
		{
			return;
		}
		// A new run removes the stacks; Health is clamped to the lower MaxHealth.
		C.GameMode->RestartRunWithSeed(902);
		TestEqual(TEXT("New run: level 1"), C.Progression->GetLevel(), 1);
		TestEqual(TEXT("New run: no MaxHealth stacks"), C.ASC->GetGameplayEffectCount(State->StackEffect, nullptr), 0);
		TestEqual(TEXT("New run: base MaxHealth"), GetMaxHealth(C.ASC), State->BaseMaxHealth, 0.01f);
		TestEqual(TEXT("New run: Health clamped to MaxHealth"), GetHealth(C.ASC), State->BaseMaxHealth, 0.01f);

		// A dead player still gets the stat reward but is not healed back up.
		ApplyDamage(C.ASC, 10000.f);
		TestTrue(TEXT("Player is dead"), C.ASC->HasMatchingGameplayTag(GSGameplayTags::State_Dead));
		C.GameMode->AwardXP(C.PS, static_cast<float>(C.Progression->GetXPForNextLevel()), false);
		TestEqual(TEXT("Dead: MaxHealth reward applied"), GetMaxHealth(C.ASC), State->BaseMaxHealth + State->PerStack, 0.01f);
		TestEqual(TEXT("Dead: no heal"), GetHealth(C.ASC), 0.f, 0.01f);
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// Level-up feedback (HUD banner, XP popups, pulses, glow, sound)
// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSLevelUpFeedbackTest, "BanditBaller.Progression.LevelUpFeedback", GSTests::TestFlags)
bool FGSLevelUpFeedbackTest::RunTest(const FString& Parameters)
{
	TSharedRef<int32> NonKillXP = MakeShared<int32>(0);
	TSharedRef<int32> PopupsBefore = MakeShared<int32>(0);
	TSharedRef<int32> KillXP = MakeShared<int32>(0);

	BeginPIE(this);
	Step([this, PopupsBefore, KillXP]()
	{
		AGSGameMode* GameMode = GetGameMode();
		AGSPlayerController* PC = GetPC();
		AGSPlayerState* PS = PC ? PC->GetPlayerState<AGSPlayerState>() : nullptr;
		UGSProgressionComponent* Progression = PS ? PS->GetProgressionComponent() : nullptr;
		const UGSHUDWidget* HUD = PC ? PC->GetGSHUD() : nullptr;
		const AGSCharacter* Player = GetPlayer();
		const UGSLevelRewards* Rewards = GetGameState() ? GetGameState()->GetLevelRewards() : nullptr;
		if (!TestNotNull(TEXT("GameMode"), GameMode) || !TestNotNull(TEXT("Progression"), Progression) || !TestNotNull(TEXT("HUD"), HUD)
			|| !TestNotNull(TEXT("Player"), Player) || !TestNotNull(TEXT("Level rewards replicated on GameState"), Rewards))
		{
			return;
		}
		GameMode->SetRoundTimerPaused(true);
		GameMode->RestartRunWithSeed(903);

		// Reward text comes from the reward effects (no second copy of the +10).
		TestEqual(TEXT("Describe one level"), Rewards->DescribeRewards(2, 2).ToString(), FString(TEXT("+10 Max Health")));
		TestEqual(TEXT("Describe two levels"), Rewards->DescribeRewards(2, 3).ToString(), FString(TEXT("+20 Max Health")));
		TestFalse(TEXT("Banner hidden before any level-up"), HUD->IsLevelUpBannerShowing());

		// Kill: no "+N XP" yet (no XP on the kill); the orb's XP pops where the orb is collected.
		*PopupsBefore = HUD->GetActiveXPPopupTotal();
		const AGSEnemyCharacter* Enemy = KillTestEnemyAsPlayer(this);
		*KillXP = Enemy && Enemy->GetEnemyData() ? Enemy->GetEnemyData()->XPValue : 0;
		TestEqual(TEXT("Kill alone shows no XP popup"), HUD->GetActiveXPPopupTotal(), *PopupsBefore);
		GetCashSubsystem()->VacuumAll();
	});
	WaitUntil(this, TEXT("the kill's XP orb to be collected"), []() { return GetCashSubsystem()->GetNumActiveOfKind(EGSPickupKind::XP) == 0; }, 10.0);
	Step([this, NonKillXP, PopupsBefore, KillXP]()
	{
		AGSGameMode* GameMode = GetGameMode();
		AGSPlayerState* PS = GetPC()->GetPlayerState<AGSPlayerState>();
		UGSProgressionComponent* Progression = PS->GetProgressionComponent();
		const UGSHUDWidget* HUD = GetPC()->GetGSHUD();
		const AGSCharacter* Player = GetPlayer();
		TestEqual(TEXT("Collected orb shows +XPValue XP popup"), HUD->GetActiveXPPopupTotal() - *PopupsBefore, *KillXP);
		TestTrue(TEXT("Popup anchored where the orb was collected"),
			HUD->GetLastXPPopupAnchor().Equals(GetCashSubsystem()->GetLastXPCollectLocation(), 1.f));

		// Two level-ups from one gain: banner "Level 3" + "+20 Max Health", pulse, one sound, glow.
		const int32 SoundsBefore = HUD->GetLevelUpSoundsPlayed();
		*NonKillXP = static_cast<int32>(GameMode->GetXPCurve()->GetTotalXPToReachLevel(3)) - Progression->GetTotalXP();
		GameMode->AwardXP(PS, static_cast<float>(*NonKillXP), false);
		TestEqual(TEXT("Level 3"), Progression->GetLevel(), 3);
		TestTrue(TEXT("Banner showing"), HUD->IsLevelUpBannerShowing());
		TestEqual(TEXT("Banner shows the new level"), HUD->GetLevelUpBannerLevel(), 3);
		TestEqual(TEXT("Banner rewards for both levels"), HUD->GetLevelUpRewardText().ToString(), FString(TEXT("+20 Max Health")));
		TestEqual(TEXT("Level label follows"), HUD->GetDisplayedLevel(), 3);
		TestTrue(TEXT("XP bar pulses"), HUD->IsXPBarPulsing());
		TestEqual(TEXT("One level-up sound for both levels"), HUD->GetLevelUpSoundsPlayed() - SoundsBefore, 1);
		TestTrue(TEXT("Player glows"), Player->IsLevelUpGlowActive());
	});

	// XP with no source (AwardXP directly, gs.XP.Add) pops above the player after the pairing window.
	WaitUntil(this, TEXT("+N XP popup for the non-kill XP"), [NonKillXP]()
	{
		const UGSHUDWidget* HUD = GetPC() ? GetPC()->GetGSHUD() : nullptr;
		return HUD && HUD->GetActiveXPPopupTotal() >= *NonKillXP;
	}, 3.0);

	Step([this]()
	{
		// Another level-up while the banner is up merges into it.
		AGSPlayerController* PC = GetPC();
		AGSPlayerState* PS = PC->GetPlayerState<AGSPlayerState>();
		UGSProgressionComponent* Progression = PS->GetProgressionComponent();
		const UGSHUDWidget* HUD = PC->GetGSHUD();
		GetGameMode()->AwardXP(PS, static_cast<float>(Progression->GetXPForNextLevel()), false);
		TestEqual(TEXT("Merged banner: level 4"), HUD->GetLevelUpBannerLevel(), 4);
		TestEqual(TEXT("Merged banner: rewards for levels 2-4"), HUD->GetLevelUpRewardText().ToString(), FString(TEXT("+30 Max Health")));

		// The three level-ups opened upgrade offers (game paused); take them so the glow can play out.
		TestEqual(TEXT("Three upgrade offers"), PickAllUpgradeOffers(), 3);
	});

	// Everything fades out again.
	WaitUntil(this, TEXT("banner, pulse and glow to finish"), []()
	{
		const UGSHUDWidget* HUD = GetPC() ? GetPC()->GetGSHUD() : nullptr;
		const AGSCharacter* Player = GetPlayer();
		return HUD && Player && !HUD->IsLevelUpBannerShowing() && !HUD->IsXPBarPulsing() && !Player->IsLevelUpGlowActive();
	}, 8.0);
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// Profile: permanent cash
// ---------------------------------------------------------------------------

namespace GSTests
{
	UGSProfileSubsystem* GetProfile()
	{
		return UGSProfileSubsystem::Get(GetPIEWorld());
	}

	/** Cash in the profile's save file on disk (-1 if there is no file). */
	int32 GetSavedCash(const UGSProfileSubsystem& Profile)
	{
		const UGSProfileSaveGame* Saved = Cast<UGSProfileSaveGame>(UGameplayStatics::LoadGameFromSlot(Profile.GetSlotName(), 0));
		return Saved ? Saved->Cash : -1;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSProfileCashTest, "BanditBaller.Profile.PermanentCash", GSTests::TestFlags)
bool FGSProfileCashTest::RunTest(const FString& Parameters)
{
	TSharedRef<TWeakObjectPtr<UWorld>> OldWorld = MakeShared<TWeakObjectPtr<UWorld>>();
	TSharedRef<int32> Bonus = MakeShared<int32>(0); // the round-clear bonus paid on the way

	BeginPIE(this);
	Step([this, OldWorld, Bonus]()
	{
		UGSProfileSubsystem* Profile = GetProfile();
		AGSGameMode* GameMode = GetGameMode();
		AGSPlayerController* PC = GetPC();
		UGSRunStats* Stats = GetGameState() ? GetGameState()->GetRunStats() : nullptr;
		const UGSHUDWidget* HUD = PC ? PC->GetGSHUD() : nullptr;
		if (!TestNotNull(TEXT("Profile subsystem"), Profile) || !TestNotNull(TEXT("GameMode"), GameMode) || !TestNotNull(TEXT("Run stats"), Stats)
			|| !TestNotNull(TEXT("HUD"), HUD))
		{
			return;
		}
		GameMode->SetRoundTimerPaused(true);

		// Tests never touch the real profile.
		TestEqual(TEXT("Automation tests use the test slot"), Profile->GetSlotName(), FString(UGSProfileSubsystem::AutomationSlotName));
		Profile->ResetProfile();
		TestEqual(TEXT("Reset: cash 0"), Profile->GetCash(), 0);
		TestEqual(TEXT("Reset: save file deleted"), GetSavedCash(*Profile), -1);
		TestEqual(TEXT("Reset: HUD shows 0"), HUD->GetDisplayedCash(), 0);

		// A pickup goes into the profile; the HUD follows OnCashChanged; CashEarned counts it for this run.
		const int32 EarnedBefore = Stats->GetCashEarned();
		GameMode->AwardCash(PC, 25, PC->GetPawn() ? PC->GetPawn()->GetActorLocation() : FVector::ZeroVector);
		TestEqual(TEXT("Pickup -> profile"), Profile->GetCash(), 25);
		TestEqual(TEXT("Pickup -> HUD"), HUD->GetDisplayedCash(), 25);
		TestEqual(TEXT("Pickup -> run stats CashEarned"), Stats->GetCashEarned() - EarnedBefore, 25);

		// Spending.
		TestTrue(TEXT("Spend 10"), Profile->TrySpendCash(10, TEXT("Test")));
		TestEqual(TEXT("After spending"), Profile->GetCash(), 15);
		TestEqual(TEXT("HUD after spending"), HUD->GetDisplayedCash(), 15);
		TestFalse(TEXT("Can't overspend"), Profile->TrySpendCash(100, TEXT("Test")));
		TestEqual(TEXT("Overspend changes nothing"), Profile->GetCash(), 15);
		TestEqual(TEXT("Not saved on change"), GetSavedCash(*Profile), -1);

		// A round's clear pays its bonus into the profile and saves (Prompt 59: at the clear, once its vacuum has landed;
		// nothing is on the ground here, so at once).
		GameMode->AdvancePhase(); // PreRound -> Combat
		const int32 SavesBefore = GameMode->GetRoundClearSaves();
		TestEqual(TEXT("Not saved before the clear"), GetSavedCash(*Profile), -1);
		GameMode->AdvancePhase(); // skip: round 1 cleared
		*Bonus = Stats->GetLastRoundClearPayout().GetTotal();
		TestTrue(TEXT("The clear paid a bonus"), *Bonus > 0);
		TestEqual(TEXT("Round-clear bonus -> profile"), Profile->GetCash(), 15 + *Bonus);
		TestEqual(TEXT("One round-clear save"), GameMode->GetRoundClearSaves(), SavesBefore + 1);
		TestEqual(TEXT("Saved at the clear (bonus included)"), GetSavedCash(*Profile), 15 + *Bonus);
		if (const UGSProfileSaveGame* Saved = Cast<UGSProfileSaveGame>(UGameplayStatics::LoadGameFromSlot(Profile->GetSlotName(), 0)))
		{
			TestEqual(TEXT("Save has the current version"), Saved->SaveVersion, UGSProfileSaveGame::CurrentVersion);
			TestEqual(TEXT("No owned items yet"), Saved->OwnedItems.Num(), 0);
		}

		// A new run resets the run's CashEarned but keeps the permanent balance.
		GameMode->RestartRunWithSeed(906);
		TestEqual(TEXT("New run: CashEarned back to 0"), Stats->GetCashEarned(), 0);
		TestEqual(TEXT("New run: balance kept"), Profile->GetCash(), 15 + *Bonus);

		// Run end (death) saves.
		Profile->AddCash(5, TEXT("Test"));
		TestEqual(TEXT("Unsaved change"), GetSavedCash(*Profile), 15 + *Bonus);
		*OldWorld = GetPIEWorld();
		ApplyDamage(GetPlayerASC(), 100000.f);
		TestTrue(TEXT("Player died"), GetPlayerASC()->HasMatchingGameplayTag(GSGameplayTags::State_Dead));
		TestEqual(TEXT("Saved at run end (death)"), GetSavedCash(*Profile), 20 + *Bonus);
	});

	// Going back to the hub after death keeps the balance (the profile lives on the GameInstance).
	Step([]() { GetPC()->ServerRequestReturnToHub(); });
	WaitForMapTravel(this, OldWorld, HubMap);
	Step([this, Bonus]()
	{
		UGSProfileSubsystem* Profile = GetProfile();
		if (!TestNotNull(TEXT("Profile in the hub"), Profile))
		{
			return;
		}
		TestNotNull(TEXT("Death + R leads to the hub"), GetHubGameMode());
		TestEqual(TEXT("Balance survives death + return to the hub"), Profile->GetCash(), 20 + *Bonus);
		if (const UGSHUDWidget* HUD = GetPC() ? GetPC()->GetGSHUD() : nullptr)
		{
			TestEqual(TEXT("New HUD shows the balance"), HUD->GetDisplayedCash(), 20 + *Bonus);
		}

		// A known balance for the next session: quitting (end of PIE) saves it.
		Profile->ResetProfile();
		Profile->AddCash(321, TEXT("Test"));
	});
	EndPIE();
	// Ending PIE is only requested above; wait until it is over before the next session.
	WaitUntil(this, TEXT("PIE to end"), []() { return GetPIEWorld() == nullptr; }, 15.0);

	// A new session (new GameInstance) loads the balance from the save.
	BeginPIE(this);
	Step([this]()
	{
		UGSProfileSubsystem* Profile = GetProfile();
		if (!TestNotNull(TEXT("Profile in the next session"), Profile))
		{
			return;
		}
		TestEqual(TEXT("Quit saved the balance"), GetSavedCash(*Profile), 321);
		TestEqual(TEXT("Next session loads the balance"), Profile->GetCash(), 321);
		if (const UGSHUDWidget* HUD = GetPC() ? GetPC()->GetGSHUD() : nullptr)
		{
			TestEqual(TEXT("Loaded balance on the HUD"), HUD->GetDisplayedCash(), 321);
		}

		// gs.Profile.Reset (the console command) clears it and deletes the save.
		GEngine->Exec(GetPIEWorld(), TEXT("gs.Profile.Reset"));
		TestEqual(TEXT("gs.Profile.Reset: cash 0"), Profile->GetCash(), 0);
		TestEqual(TEXT("gs.Profile.Reset: save deleted"), GetSavedCash(*Profile), -1);
		if (const UGSHUDWidget* HUD = GetPC() ? GetPC()->GetGSHUD() : nullptr)
		{
			TestEqual(TEXT("gs.Profile.Reset: HUD shows 0"), HUD->GetDisplayedCash(), 0);
		}
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// Upgrades: data, stacking stat effects, cap, reset
// ---------------------------------------------------------------------------

namespace GSTests
{
	UGSUpgradeComponent* GetPlayerUpgrades()
	{
		const AGSPlayerController* PC = GetPC();
		const AGSPlayerState* PS = PC ? PC->GetPlayerState<AGSPlayerState>() : nullptr;
		return PS ? PS->GetUpgradeComponent() : nullptr;
	}

	float GetAttr(const FGameplayAttribute& Attribute)
	{
		const UGSAbilitySystemComponent* ASC = GetPlayerASC();
		return ASC ? ASC->GetNumericAttribute(Attribute) : -1.f;
	}

	/** Active effects of Upgrade's GE on the player (one per picked upgrade, whatever the number of picks). */
	int32 GetActiveUpgradeEffectCount(const UGSUpgradeData* Upgrade)
	{
		const UGSAbilitySystemComponent* ASC = GetPlayerASC();
		return ASC && Upgrade && Upgrade->Effect ? ASC->GetGameplayEffectCount(Upgrade->Effect, nullptr) : 0;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSStatUpgradesTest, "BanditBaller.Upgrades.StatUpgrades", GSTests::TestFlags)
bool FGSStatUpgradesTest::RunTest(const FString& Parameters)
{
	BeginPIE(this);

	struct FState
	{
		float BaseMoveSpeed = 0.f;
		float ExpectedReload = 0.f;
		float BaseReload = 0.f;
		int32 AmmoBefore = 0;
		double ReloadStart = 0.0;
	};
	TSharedRef<FState> S = MakeShared<FState>();

	// Data assets.
	Step([this, S]()
	{
		struct FExpect { const TCHAR* Name; const TCHAR* Text; };
		for (const FExpect& E : { FExpect{ TEXT("ReloadSpeed"), TEXT("+10%") }, FExpect{ TEXT("Damage"), TEXT("+10%") }, FExpect{ TEXT("MoveSpeed"), TEXT("+8%") } })
		{
			const UGSUpgradeData* Upgrade = UGSDebugLibrary::FindUpgradeData(E.Name);
			if (!TestNotNull(FString::Printf(TEXT("DA_Upgrade_%s exists"), E.Name), Upgrade))
			{
				continue;
			}
			TestTrue(FString::Printf(TEXT("%s is a Stat Boost"), E.Name), Upgrade->Category == EGSUpgradeCategory::StatBoost);
			TestFalse(FString::Printf(TEXT("%s has a display name"), E.Name), Upgrade->DisplayName.IsEmpty());
			TestTrue(FString::Printf(TEXT("%s effect is an upgrade effect"), E.Name), Upgrade->Effect && Upgrade->Effect->IsChildOf(UGSUpgradeEffect::StaticClass()));
			const FString Description = Upgrade->FormatValueText(Upgrade->BaseValue).ToString(); // a Common pick's card line
			TestTrue(FString::Printf(TEXT("%s description '%s' shows %s"), E.Name, *Description, E.Text), Description.Contains(E.Text));
		}

		TestEqual(TEXT("ReloadSpeed starts at 1"), GetAttr(UGSAttributeSet::GetReloadSpeedAttribute()), 1.f, 0.001f);
		TestEqual(TEXT("Damage starts at 1"), GetAttr(UGSAttributeSet::GetDamageAttribute()), 1.f, 0.001f);
		S->BaseMoveSpeed = GetAttr(UGSAttributeSet::GetMoveSpeedAttribute());
		TestTrue(TEXT("MoveSpeed initialized"), S->BaseMoveSpeed > 0.f);
		TestEqual(TEXT("No picks at start"), GetPlayerUpgrades() ? GetPlayerUpgrades()->GetTotalPicks() : -1, 0);
	});

	// Reload Speed x5 (through gs.Upgrade.Grant) -> 1.5, and the real reload gets shorter.
	Step([this, S]()
	{
		for (int32 i = 0; i < 5; ++i)
		{
			UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("ReloadSpeed") });
		}
		const UGSUpgradeData* Reload = UGSDebugLibrary::FindUpgradeData(TEXT("ReloadSpeed"));
		TestEqual(TEXT("ReloadSpeed stacks tracked"), GetPlayerUpgrades()->GetStacks(Reload), 5);
		TestEqual(TEXT("ReloadSpeed: one active GE for all 5 picks"), GetActiveUpgradeEffectCount(Reload), 1);
		TestEqual(TEXT("ReloadSpeed total value 5 x 0.1"), GetPlayerUpgrades()->GetTotalValue(Reload), 0.5f, 0.0001f);
		TestEqual(TEXT("ReloadSpeed = 1 + 5 x 10%"), GetAttr(UGSAttributeSet::GetReloadSpeedAttribute()), 1.5f, 0.001f);

		UGSWeaponComponent* Weapons = GetPlayer()->GetWeaponComponent();
		S->BaseReload = Weapons->GetCurrentWeaponData()->ReloadTime;
		S->ExpectedReload = UGSGameplayAbility_Reload::GetReloadDuration(S->BaseReload, 1.5f);
		TestEqual(TEXT("Reload duration = ReloadTime / ReloadSpeed"), S->ExpectedReload, S->BaseReload / 1.5f, 0.001f);

		S->AmmoBefore = Weapons->GetCurrentAmmo();
		GetPlayerASC()->AbilityInputTagPressed(GSGameplayTags::Ability_Fire);
		GetPlayerASC()->AbilityInputTagReleased(GSGameplayTags::Ability_Fire);
	});
	WaitUntil(this, TEXT("a shot to spend ammo"), [S]() { return GetPlayer()->GetWeaponComponent()->GetCurrentAmmo() < S->AmmoBefore; });
	WaitUntil(this, TEXT("State.Firing to clear"), []() { return !GetPlayerASC()->HasMatchingGameplayTag(GSGameplayTags::State_Firing); }, 5.0);
	Step([this, S]()
	{
		S->ReloadStart = GetPIEWorld()->GetTimeSeconds();
		GetPlayerASC()->AbilityInputTagPressed(GSGameplayTags::Ability_Reload);
		GetPlayerASC()->AbilityInputTagReleased(GSGameplayTags::Ability_Reload);
		TestTrue(TEXT("Reload started"), GetPlayerASC()->HasMatchingGameplayTag(GSGameplayTags::State_Reloading));
	});
	WaitUntil(this, TEXT("faster reload to refill"), []()
	{
		const UGSWeaponComponent* Weapons = GetPlayer()->GetWeaponComponent();
		return Weapons->GetCurrentAmmo() == Weapons->GetCurrentWeaponData()->MagazineSize;
	});
	Step([this, S]()
	{
		const double Elapsed = GetPIEWorld()->GetTimeSeconds() - S->ReloadStart;
		AddInfo(FString::Printf(TEXT("Reload with ReloadSpeed 1.5 took %.2f s (expected %.2f, base %.2f)"), Elapsed, S->ExpectedReload, S->BaseReload));
		TestTrue(TEXT("Reload took at least the scaled time"), Elapsed >= S->ExpectedReload - 0.05);
		TestTrue(TEXT("Reload was shorter than the base time"), Elapsed < S->BaseReload);

		// Damage x3 -> 1.3 (GA_Fire multiplies weapon damage by it).
		const UGSUpgradeData* Damage = UGSDebugLibrary::FindUpgradeData(TEXT("Damage"));
		UGSUpgradeComponent* Upgrades = GetPlayerUpgrades();
		for (int32 i = 0; i < 3; ++i)
		{
			TestTrue(TEXT("Damage granted"), Upgrades->GrantUpgrade(Damage, TEXT("Test")));
		}
		TestEqual(TEXT("Damage = 1 + 3 x 10%"), GetAttr(UGSAttributeSet::GetDamageAttribute()), 1.3f, 0.001f);
		TestEqual(TEXT("Damage: one active GE for all 3 picks"), GetActiveUpgradeEffectCount(Damage), 1);

		// Move Speed x2 -> base x 1.16, and the movement component follows.
		const UGSUpgradeData* Move = UGSDebugLibrary::FindUpgradeData(TEXT("MoveSpeed"));
		Upgrades->GrantUpgrade(Move, TEXT("Test"));
		Upgrades->GrantUpgrade(Move, TEXT("Test"));
		const float ExpectedSpeed = S->BaseMoveSpeed * 1.16f;
		TestEqual(TEXT("MoveSpeed = base x (1 + 2 x 8%)"), GetAttr(UGSAttributeSet::GetMoveSpeedAttribute()), ExpectedSpeed, 0.5f);
		TestEqual(TEXT("MaxWalkSpeed follows MoveSpeed"), GetPlayer()->GetCharacterMovement()->MaxWalkSpeed, ExpectedSpeed, 0.5f);

		TestEqual(TEXT("Total picks"), Upgrades->GetTotalPicks(), 10);
		TestEqual(TEXT("Three upgrades tracked"), Upgrades->GetUpgradeStacks().Num(), 3);

		// No pick cap: 50 more Damage picks are all granted and keep adding.
		for (int32 i = 0; i < 50; ++i)
		{
			Upgrades->GrantUpgrade(Damage, TEXT("Test"));
		}
		TestEqual(TEXT("No cap: 53 Damage picks"), Upgrades->GetStacks(Damage), 53);
		TestEqual(TEXT("Damage = 1 + 53 x 10%"), GetAttr(UGSAttributeSet::GetDamageAttribute()), 6.3f, 0.001f);

		TestEqual(TEXT("Unknown upgrade name is refused"), UGSDebugLibrary::GrantUpgradeTo(GetPC(), TEXT("NoSuchUpgrade")), 0);

		// A new run removes every upgrade.
		GetGameMode()->RestartRunWithSeed(4242);
		TestEqual(TEXT("New run: no picks"), Upgrades->GetTotalPicks(), 0);
		TestEqual(TEXT("New run: no stacks"), Upgrades->GetStacks(Damage), 0);
		TestEqual(TEXT("New run: ReloadSpeed back to 1"), GetAttr(UGSAttributeSet::GetReloadSpeedAttribute()), 1.f, 0.001f);
		TestEqual(TEXT("New run: Damage back to 1"), GetAttr(UGSAttributeSet::GetDamageAttribute()), 1.f, 0.001f);
		TestEqual(TEXT("New run: MoveSpeed back to base"), GetAttr(UGSAttributeSet::GetMoveSpeedAttribute()), S->BaseMoveSpeed, 0.5f);
		TestEqual(TEXT("New run: MaxWalkSpeed back to base"), GetPlayer()->GetCharacterMovement()->MaxWalkSpeed, S->BaseMoveSpeed, 0.5f);
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// Fire Rate and Magnet: Common upgrades on existing attributes (exact held-fire interval, real pickup reach)
// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSFireRateAndMagnetTest, "BanditBaller.Upgrades.FireRateAndMagnet", GSTests::TestFlags)
bool FGSFireRateAndMagnetTest::RunTest(const FString& Parameters)
{
	BeginPIE(this);

	struct FState
	{
		double BaseInterval = 0.0;
		float BaseRadius = 0.f;
		int32 CashBefore = 0;
		int32 XPBefore = 0;
		int32 CashValue = 0;
		int32 XPValue = 0;
		FVector DropOrigin = FVector::ZeroVector;
	};
	TSharedRef<FState> S = MakeShared<FState>();
	TSharedRef<FHeldBurst> BaseBurst = MakeShared<FHeldBurst>();
	TSharedRef<FHeldBurst> FastBurst = MakeShared<FHeldBurst>();

	// Data, and the base values. Shots run at normal game speed without editor throttling, so frames stay short and the
	// measured average is within a millisecond (the shot count is checked against the exact schedule every frame).
	Step([this, S]()
	{
		SpeedUpWorld(1.f);
		GetGameMode()->SetRoundTimerPaused(true); // stay in PreRound: no enemies
		UGSDebugLibrary::SetGodMode(GetPC(), true);

		const UGSUpgradePool* Pool = GetGameMode()->GetUpgradePool();
		struct FExpect { const TCHAR* Name; const TCHAR* Text; UClass* EffectClass; };
		for (const FExpect& E : { FExpect{ TEXT("FireRate"), TEXT("+8%"), UGSUpgradeEffect_FireRate::StaticClass() },
			FExpect{ TEXT("Magnet"), TEXT("+15%"), UGSUpgradeEffect_Magnet::StaticClass() } })
		{
			const UGSUpgradeData* Upgrade = UGSDebugLibrary::FindUpgradeData(E.Name);
			if (!TestNotNull(FString::Printf(TEXT("DA_Upgrade_%s exists"), E.Name), Upgrade))
			{
				continue;
			}
			TestTrue(FString::Printf(TEXT("%s is a Stat Boost"), E.Name), Upgrade->Category == EGSUpgradeCategory::StatBoost);
			TestFalse(FString::Printf(TEXT("%s has a display name"), E.Name), Upgrade->DisplayName.IsEmpty());
			TestTrue(FString::Printf(TEXT("%s effect is GE_Upgrade_%s"), E.Name, E.Name), Upgrade->Effect && Upgrade->Effect->IsChildOf(E.EffectClass));
			const FString Description = Upgrade->FormatValueText(Upgrade->BaseValue).ToString(); // a Common pick's card line
			TestTrue(FString::Printf(TEXT("%s description '%s' shows %s"), E.Name, *Description, E.Text), Description.Contains(E.Text));
			TestTrue(FString::Printf(TEXT("%s is in DA_UpgradePool"), E.Name), Pool && Pool->Upgrades.Contains(Upgrade));
		}

		TestEqual(TEXT("FireRate starts at 1"), GetAttr(UGSAttributeSet::GetFireRateAttribute()), 1.f, 0.001f);
		S->BaseRadius = GetAttr(UGSAttributeSet::GetPickupRadiusAttribute());
		TestEqual(TEXT("PickupRadius starts at 300 (GE_InitPlayerStats)"), S->BaseRadius, 300.f, 0.5f);

		UGSDebugLibrary::GiveWeaponTo(GetPC(), UGSDebugLibrary::FindWeaponData(TEXT("Rifle"))); // Prompt 66b: a run starts with the pistol only
		const UGSWeaponData* Rifle = GetPlayer()->GetWeaponComponent()->GetCurrentWeaponData();
		if (TestNotNull(TEXT("A weapon is equipped"), Rifle))
		{
			TestTrue(TEXT("The equipped weapon is full auto (rifle)"), Rifle->FireMode == EGSFireMode::FullAuto);
			TestTrue(TEXT("Magazine holds both bursts (12 + 16 shots)"), GetPlayer()->GetWeaponComponent()->GetCurrentAmmo() >= 28);
			S->BaseInterval = Rifle->GetRefireInterval(1.f);
			TestEqual(TEXT("Rifle refire interval at FireRate 1: 0.100 s (600 rounds a minute)"), S->BaseInterval, 0.1, 1e-6);
		}
	});

	// Fire Rate: hold fire for 12 shots, then again with 10 stacks (x1.8) for 16 shots.
	EnqueueHoldFire(BaseBurst);
	EnqueueWaitShots(this, BaseBurst, 12);
	Step([]() { ReleaseFire(); });
	WaitUntil(this, TEXT("State.Firing to clear"), []() { return !IsPlayerFiring(); });
	Step([this]()
	{
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("FireRate"), TEXT("10") });
		TestEqual(TEXT("Fire Rate: 10 stacks tracked"), GetPlayerUpgrades()->GetStacks(UGSDebugLibrary::FindUpgradeData(TEXT("FireRate"))), 10);
		TestEqual(TEXT("FireRate = 1 + 10 x 8%"), GetAttr(UGSAttributeSet::GetFireRateAttribute()), 1.8f, 0.001f);
	});
	EnqueueHoldFire(FastBurst);
	EnqueueWaitShots(this, FastBurst, 16);
	Step([]() { ReleaseFire(); });
	WaitUntil(this, TEXT("State.Firing to clear"), []() { return !IsPlayerFiring(); });
	Step([this, S, BaseBurst, FastBurst]()
	{
		const double Expected = GetPlayerRefireInterval();
		TestEqual(TEXT("Refire interval = base / 1.8 (0.0556 s)"), Expected, S->BaseInterval / 1.8, 1e-6);

		// Exact: one shot per refire interval, no frame lost per shot.
		CheckBurst(this, *BaseBurst, TEXT("FireRate 1 (rifle)"), 0.1);
		CheckBurst(this, *FastBurst, TEXT("FireRate 1.8"), 0.1 / 1.8);
		const double Base = BaseBurst->GetAverageInterval();
		const double Fast = FMath::Max(FastBurst->GetAverageInterval(), 1e-6);
		const double RatioTolerance = 1.8 * (BaseBurst->GetAverageTolerance() / Base + FastBurst->GetAverageTolerance() / Fast);
		TestEqual(TEXT("Fire Rate x10 fires 1.8 times as fast"), Base / Fast, 1.8, RatioTolerance);
	});

	// Magnet: a drop beyond the base radius stays put; with 10 stacks (x2.5) its cash and its XP orb both fly in.
	Step([this, S]()
	{
		SpeedUpWorld(4.f); // the toss, the waits and the magnet flight run in game time
		GetPlayer()->TeleportTo(FVector(0.f, 0.f, 100.f), FRotator::ZeroRotator);
		S->CashBefore = GetPlayerCash();
		S->XPBefore = GetPlayerTotalXP();
		const UGSEnemyData* Data = UGSDebugLibrary::FindEnemyData(TEXT("BeatCop"));
		S->XPValue = Data ? Data->XPValue : 0;
		KillEnemyForCash(this, FVector(1000.f, 0.f, 0.f), S->DropOrigin, S->CashValue);
	});
	WaitWorldSeconds(this, 1.0);
	Step([S]() { GetPlayer()->TeleportTo(S->DropOrigin - FVector(520.f, 0.f, 0.f), FRotator::ZeroRotator); });
	WaitWorldSeconds(this, 1.0);
	Step([this, S]()
	{
		UGSCashPickupSubsystem* Cash = GetCashSubsystem();
		TestTrue(TEXT("The drop has cash pieces"), Cash->GetNumActiveOfKind(EGSPickupKind::Cash) > 0);
		TestEqual(TEXT("The drop has one XP orb"), Cash->GetNumActiveOfKind(EGSPickupKind::XP), 1);
		float Nearest = TNumericLimits<float>::Max(), Farthest = 0.f;
		for (const AGSCashPickup* Pickup : Cash->GetActivePickups())
		{
			const float Distance = FVector::Dist(Pickup->GetActorLocation(), GetPlayer()->GetActorLocation());
			Nearest = FMath::Min(Nearest, Distance);
			Farthest = FMath::Max(Farthest, Distance);
			TestFalse(TEXT("Base radius: nothing flies to the player"), Pickup->IsMagnetized());
		}
		AddInfo(FString::Printf(TEXT("Pickups %.0f-%.0f cm from the player (base radius %.0f, with Magnet x10 %.0f)"), Nearest, Farthest, S->BaseRadius, S->BaseRadius * 2.5f));
		TestTrue(TEXT("Setup: every pickup lies beyond the base radius"), Nearest > S->BaseRadius + 20.f);
		TestTrue(TEXT("Setup: every pickup lies inside the Magnet x10 radius"), Farthest < S->BaseRadius * 2.5f - 20.f);
		TestEqual(TEXT("Base radius: no cash yet"), GetPlayerCash(), S->CashBefore);
		TestEqual(TEXT("Base radius: no XP yet"), GetPlayerTotalXP(), S->XPBefore);

		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("Magnet"), TEXT("10") });
		TestEqual(TEXT("Magnet: 10 stacks tracked"), GetPlayerUpgrades()->GetStacks(UGSDebugLibrary::FindUpgradeData(TEXT("Magnet"))), 10);
		TestEqual(TEXT("PickupRadius = base x (1 + 10 x 15%)"), GetAttr(UGSAttributeSet::GetPickupRadiusAttribute()), S->BaseRadius * 2.5f, 0.5f);
	});
	WaitUntil(this, TEXT("the cash and the XP orb to fly in"), []()
	{
		const UGSCashPickupSubsystem* Cash = GetCashSubsystem();
		return Cash->GetNumActiveOfKind(EGSPickupKind::Cash) == 0 && Cash->GetNumActiveOfKind(EGSPickupKind::XP) == 0;
	}, 10.0);
	Step([this, S]()
	{
		TestEqual(TEXT("Magnet: the drop's cash was collected"), GetPlayerCash(), S->CashBefore + S->CashValue);
		TestEqual(TEXT("Magnet: the XP orb was collected"), GetPlayerTotalXP(), S->XPBefore + S->XPValue);

		// A new run removes both upgrades.
		GetGameMode()->RestartRunWithSeed(31);
		TestEqual(TEXT("New run: FireRate back to 1"), GetAttr(UGSAttributeSet::GetFireRateAttribute()), 1.f, 0.001f);
		TestEqual(TEXT("New run: PickupRadius back to base"), GetAttr(UGSAttributeSet::GetPickupRadiusAttribute()), S->BaseRadius, 0.5f);
		TestEqual(TEXT("New run: no picks"), GetPlayerUpgrades()->GetTotalPicks(), 0);
		RestoreWorldSpeed();
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// Bigger Mags and Leech: magazine size x multiplier (rounded up, no refill, HUD), heal per credited kill
// ---------------------------------------------------------------------------

namespace GSTests
{
	FString GetHUDAmmoText()
	{
		const UGSHUDWidget* HUD = GetHUD();
		return HUD ? HUD->GetAmmoText() : FString(TEXT("<no HUD>"));
	}

	/** Enqueue: wait until the HUD's ammo line reads Expected (it's read every frame). */
	void WaitHUDAmmo(FAutomationTestBase* Test, const FString& Expected)
	{
		WaitUntil(Test, FString::Printf(TEXT("the HUD ammo to read \"%s\""), *Expected), [Expected]() { return GetHUDAmmoText() == Expected; }, 5.0);
	}

	/** Kill a fresh BeatCop with damage from Source (the player's ASC credits the kill to the player). */
	void KillEnemyWithSource(FAutomationTestBase* Test, UAbilitySystemComponent* Source)
	{
		AGSEnemyCharacter* Enemy = SpawnTestEnemy();
		UAbilitySystemComponent* EnemyASC = Enemy ? Enemy->GetAbilitySystemComponent() : nullptr;
		if (Test->TestNotNull(TEXT("Spawned an enemy to kill"), EnemyASC))
		{
			ApplyDamage(EnemyASC, GetMaxHealth(EnemyASC) + 100.f, Source ? Source : EnemyASC);
			Test->TestTrue(TEXT("The enemy died"), Enemy->GetHealthComponent()->IsDead());
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSBiggerMagsAndLeechTest, "BanditBaller.Upgrades.BiggerMagsAndLeech", GSTests::TestFlags)
bool FGSBiggerMagsAndLeechTest::RunTest(const FString& Parameters)
{
	BeginPIE(this);

	// Data and base values.
	Step([this]()
	{
		SpeedUpWorld(4.f);
		GetGameMode()->SetRoundTimerPaused(true); // stay in PreRound: no wave
		UGSDebugLibrary::SetGodMode(GetPC(), true);

		const UGSUpgradePool* Pool = GetGameMode()->GetUpgradePool();
		struct FExpect { const TCHAR* Name; EGSUpgradeCategory Category; const TCHAR* Text; UClass* EffectClass; };
		for (const FExpect& E : { FExpect{ TEXT("BiggerMags"), EGSUpgradeCategory::StatBoost, TEXT("+15%"), UGSUpgradeEffect_BiggerMags::StaticClass() },
			FExpect{ TEXT("Leech"), EGSUpgradeCategory::Ability, TEXT("+1"), UGSUpgradeEffect_Leech::StaticClass() } })
		{
			const UGSUpgradeData* Upgrade = UGSDebugLibrary::FindUpgradeData(E.Name);
			if (!TestNotNull(FString::Printf(TEXT("DA_Upgrade_%s exists"), E.Name), Upgrade))
			{
				continue;
			}
			TestTrue(FString::Printf(TEXT("%s category"), E.Name), Upgrade->Category == E.Category);
			TestFalse(FString::Printf(TEXT("%s has a display name"), E.Name), Upgrade->DisplayName.IsEmpty());
			TestTrue(FString::Printf(TEXT("%s effect is GE_Upgrade_%s"), E.Name, E.Name), Upgrade->Effect && Upgrade->Effect->IsChildOf(E.EffectClass));
			const FString Description = Upgrade->FormatValueText(Upgrade->BaseValue).ToString(); // a Common pick's card line
			TestTrue(FString::Printf(TEXT("%s description '%s' shows %s"), E.Name, *Description, E.Text), Description.Contains(E.Text));
			TestTrue(FString::Printf(TEXT("%s is in DA_UpgradePool"), E.Name), Pool && Pool->Upgrades.Contains(Upgrade));
		}

		TestEqual(TEXT("MagazineSizeMultiplier starts at 1"), GetAttr(UGSAttributeSet::GetMagazineSizeMultiplierAttribute()), 1.f, 0.001f);
		TestEqual(TEXT("HealthOnKill starts at 0"), GetAttr(UGSAttributeSet::GetHealthOnKillAttribute()), 0.f, 0.001f);
		UGSDebugLibrary::GiveWeaponTo(GetPC(), UGSDebugLibrary::FindWeaponData(TEXT("Rifle"))); // Prompt 66b: a run starts with the pistol only
		const UGSWeaponData* Rifle = GetPlayer()->GetWeaponComponent()->GetCurrentWeaponData();
		TestTrue(TEXT("The rifle is equipped"), Rifle && Rifle->MagazineSize == 30);
		TestEqual(TEXT("Rifle magazine 30"), GetPlayerMagazineSize(), 30);
		TestEqual(TEXT("Pistol data magazine 12"), UGSDebugLibrary::FindWeaponData(TEXT("Pistol"))->MagazineSize, 12);
	});
	WaitHUDAmmo(this, TEXT("30 / 30"));

	// Bigger Mags: spend 2 rounds, then one stack: magazine ceil(30 x 1.15) = 35, the 28 rounds stay (no refill), the HUD
	// follows at once. A reload fills to 35.
	// Two taps, one round each (a held burst could catch up several shots in one long frame).
	for (int32 Tap = 0; Tap < 2; ++Tap)
	{
		Step([]() { TapInput(GSGameplayTags::Ability_Fire); });
		WaitUntil(this, TEXT("firing to end"), []() { return !IsPlayerFiring(); });
	}
	Step([this]()
	{
		TestEqual(TEXT("2 rounds spent"), GetPlayerAmmo(), 28);
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("BiggerMags") });
		TestEqual(TEXT("MagazineSizeMultiplier = 1.15"), GetAttr(UGSAttributeSet::GetMagazineSizeMultiplierAttribute()), 1.15f, 0.001f);
		TestEqual(TEXT("Rifle magazine ceil(30 x 1.15) = 35"), GetPlayerMagazineSize(), 35);
		TestEqual(TEXT("The pick doesn't refill"), GetPlayerAmmo(), 28);
		TestFalse(TEXT("The magazine isn't full any more"), GetPlayer()->GetWeaponComponent()->IsCurrentMagazineFull());
	});
	WaitHUDAmmo(this, TEXT("28 / 35"));
	Step([]() { TapInput(GSGameplayTags::Ability_Reload); });
	WaitUntil(this, TEXT("the reload to fill 35 rounds"), []() { return !IsPlayerReloading() && GetPlayerAmmo() == 35; });
	WaitHUDAmmo(this, TEXT("35 / 35"));

	// Four stacks: x1.6. Rifle 30 x 1.6 = 48 exactly (no extra round from float noise), pistol ceil(12 x 1.6) = 20.
	Step([this]()
	{
		TestTrue(TEXT("Full at 35: a reload is refused"), GetPlayer()->GetWeaponComponent()->IsCurrentMagazineFull());
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("BiggerMags"), TEXT("3") });
		TestEqual(TEXT("4 stacks"), GetPlayerUpgrades()->GetStacks(UGSDebugLibrary::FindUpgradeData(TEXT("BiggerMags"))), 4);
		TestEqual(TEXT("MagazineSizeMultiplier = 1 + 4 x 15%"), GetAttr(UGSAttributeSet::GetMagazineSizeMultiplierAttribute()), 1.6f, 0.001f);
		TestEqual(TEXT("Rifle magazine 30 x 1.6 = 48"), GetPlayerMagazineSize(), 48);
		TestEqual(TEXT("Still no refill"), GetPlayerAmmo(), 35);
		TestEqual(TEXT("Pistol magazine ceil(12 x 1.6) = 20"),
			GetPlayer()->GetWeaponComponent()->GetMagazineSize(UGSDebugLibrary::FindWeaponData(TEXT("Pistol"))), 20);
	});
	WaitHUDAmmo(this, TEXT("35 / 48"));
	Step([this]()
	{
		UGSDebugLibrary::GiveWeaponTo(GetPC(), UGSDebugLibrary::FindWeaponData(TEXT("Pistol")));
		TestEqual(TEXT("Pistol equipped with its bigger magazine"), GetPlayerAmmo(), 20);
		TestEqual(TEXT("Pistol magazine 20"), GetPlayerMagazineSize(), 20);
	});
	WaitHUDAmmo(this, TEXT("20 / 20"));
	Step([this]()
	{
		UGSDebugLibrary::GiveWeaponTo(GetPC(), UGSDebugLibrary::FindWeaponData(TEXT("Rifle")));
		TestEqual(TEXT("Rifle again: magazine 48"), GetPlayerMagazineSize(), 48);
	});

	// Leech: no heal without it; +1 per stack per kill credited to the player; never above MaxHealth; kills that aren't
	// the player's don't heal.
	Step([this]()
	{
		UGSDebugLibrary::SetGodMode(GetPC(), false);
		UGSAbilitySystemComponent* ASC = GetPlayerASC();
		ApplyDamage(ASC, 30.f);
		TestEqual(TEXT("Damaged to 70"), GetHealth(ASC), 70.f, 0.01f);

		KillEnemyWithSource(this, ASC);
		TestEqual(TEXT("No Leech: a kill heals nothing"), GetHealth(ASC), 70.f, 0.01f);

		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("Leech") });
		TestEqual(TEXT("HealthOnKill = 1"), GetAttr(UGSAttributeSet::GetHealthOnKillAttribute()), 1.f, 0.001f);
		KillEnemyWithSource(this, ASC);
		TestEqual(TEXT("Leech x1: a kill heals 1"), GetHealth(ASC), 71.f, 0.01f);

		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("Leech"), TEXT("4") });
		TestEqual(TEXT("HealthOnKill = 5"), GetAttr(UGSAttributeSet::GetHealthOnKillAttribute()), 5.f, 0.001f);
		KillEnemyWithSource(this, ASC);
		TestEqual(TEXT("Leech x5: a kill heals 5"), GetHealth(ASC), 76.f, 0.01f);

		KillEnemyWithSource(this, nullptr); // the enemy's own damage: not the player's kill
		TestEqual(TEXT("A kill that isn't the player's heals nothing"), GetHealth(ASC), 76.f, 0.01f);

		ApplyHeal(ASC, 100.f);
		ApplyDamage(ASC, 2.f);
		TestEqual(TEXT("Damaged to 98"), GetHealth(ASC), 98.f, 0.01f);
		KillEnemyWithSource(this, ASC);
		TestEqual(TEXT("Leech stops at MaxHealth"), GetHealth(ASC), GetMaxHealth(ASC), 0.01f);
		TestEqual(TEXT("MaxHealth unchanged"), GetMaxHealth(ASC), 100.f, 0.01f);

		// A new run removes both upgrades.
		GetGameMode()->RestartRunWithSeed(91);
		TestEqual(TEXT("New run: MagazineSizeMultiplier 1"), GetAttr(UGSAttributeSet::GetMagazineSizeMultiplierAttribute()), 1.f, 0.001f);
		TestEqual(TEXT("New run: rifle magazine 30"), GetPlayerMagazineSize(), 30);
		TestEqual(TEXT("New run: HealthOnKill 0"), GetAttr(UGSAttributeSet::GetHealthOnKillAttribute()), 0.f, 0.001f);
		RestoreWorldSpeed();
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// Loaded Dice: CritChance, the crit roll on the run stream, double damage, critical damage numbers
// ---------------------------------------------------------------------------

namespace GSTests
{
	/** Spawn a BeatCop at Location facing the player, with its AI and movement stopped. */
	AGSEnemyCharacter* SpawnFrozenCop(const FVector& Location)
	{
		AGSEnemyCharacter* Enemy = AGSEnemyCharacter::SpawnEnemy(GetPIEWorld(), UGSDebugLibrary::FindEnemyData(TEXT("BeatCop")), Location,
			GetPlayer()->GetActorLocation());
		if (!Enemy)
		{
			return nullptr;
		}
		if (AAIController* AIC = Cast<AAIController>(Enemy->GetController()))
		{
			if (UBrainComponent* Brain = AIC->GetBrainComponent())
			{
				Brain->StopLogic(TEXT("Crit test"));
			}
			AIC->StopMovement();
		}
		Enemy->GetCharacterMovement()->DisableMovement();
		return Enemy;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSLoadedDiceTest, "BanditBaller.Upgrades.LoadedDice", GSTests::TestFlags)
bool FGSLoadedDiceTest::RunTest(const FString& Parameters)
{
	BeginPIE(this);

	struct FState
	{
		TWeakObjectPtr<AGSEnemyCharacter> Target;
		float HealthBefore = 0.f;
		int32 CritNumbersBefore = 0;
	};
	TSharedRef<FState> S = MakeShared<FState>();

	// Data, the clamp, and the roll itself (GSCombat::RollCriticalHit) on the run stream.
	Step([this]()
	{
		GetGameMode()->SetRoundTimerPaused(true); // stay in PreRound: no wave
		UGSDebugLibrary::SetGodMode(GetPC(), true);

		const UGSUpgradeData* Upgrade = UGSDebugLibrary::FindUpgradeData(TEXT("LoadedDice"));
		if (TestNotNull(TEXT("DA_Upgrade_LoadedDice exists"), Upgrade))
		{
			TestTrue(TEXT("Loaded Dice is a Stat Boost"), Upgrade->Category == EGSUpgradeCategory::StatBoost);
			TestEqual(TEXT("Overflow: 30% of crits deal triple damage at 130%"), Upgrade->FormatNowText(1.3f).ToString(),
				FString(TEXT("+130% critical hit chance (30% of crits deal triple damage)")));
			TestEqual(TEXT("No overflow at 100%"), Upgrade->FormatNowText(1.f).ToString(), FString(TEXT("+100% critical hit chance")));
			TestTrue(TEXT("Loaded Dice effect is GE_Upgrade_LoadedDice"), Upgrade->Effect && Upgrade->Effect->IsChildOf(UGSUpgradeEffect_LoadedDice::StaticClass()));
			const FString Description = Upgrade->FormatValueText(Upgrade->BaseValue).ToString(); // a Common pick's card line
			TestTrue(FString::Printf(TEXT("Description '%s' shows +5%%"), *Description), Description.Contains(TEXT("+5%")));
			const UGSUpgradePool* Pool = GetGameMode()->GetUpgradePool();
			TestTrue(TEXT("Loaded Dice is in DA_UpgradePool"), Pool && Pool->Upgrades.Contains(Upgrade));
		}
		const UGSCombatSettings* Combat = GetGameMode()->GetCombatSettings();
		if (TestNotNull(TEXT("CombatSettings (DA_CombatSettings) set on the GameMode"), Combat))
		{
			TestEqual(TEXT("CritMultiplier 2"), Combat->CritMultiplier, 2.f);
			TestEqual(TEXT("TripleCritMultiplier 3"), Combat->TripleCritMultiplier, 3.f);
		}
		TestEqual(TEXT("Triple chance at 100%"), GSCombat::GetTripleCritChance(1.f), 0.f);
		TestEqual(TEXT("Triple chance at 130%"), GSCombat::GetTripleCritChance(1.3f), 0.3f, 0.0001f);
		TestEqual(TEXT("Triple chance at 250%: all"), GSCombat::GetTripleCritChance(2.5f), 1.f);

		UGSAbilitySystemComponent* ASC = GetPlayerASC();
		FRandomStream& Stream = GetGameMode()->GetRunStream();
		TestEqual(TEXT("CritChance starts at 0"), GetAttr(UGSAttributeSet::GetCritChanceAttribute()), 0.f, 0.0001f);
		const int32 SeedBefore = Stream.GetCurrentSeed();
		bool bAnyCrit = false;
		for (int32 i = 0; i < 100; ++i)
		{
			const FGSCritRoll Roll = GSCombat::RollCriticalHit(ASC);
			bAnyCrit |= Roll.bCritical || Roll.DamageMultiplier != 1.f;
		}
		TestFalse(TEXT("CritChance 0: never a crit"), bAnyCrit);
		TestEqual(TEXT("CritChance 0: the run stream is untouched"), Stream.GetCurrentSeed(), SeedBefore);

		// 10 stacks: 50%. Rolls use the run stream: the same stream state gives the same crits.
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("LoadedDice"), TEXT("10") });
		TestEqual(TEXT("10 stacks: CritChance 0.5"), GetAttr(UGSAttributeSet::GetCritChanceAttribute()), 0.5f, 0.0001f);
		const FRandomStream Saved = Stream;
		TArray<bool> First, Second;
		int32 Crits = 0;
		bool bMultiplierRight = true;
		for (int32 i = 0; i < 2000; ++i)
		{
			const FGSCritRoll Roll = GSCombat::RollCriticalHit(ASC);
			First.Add(Roll.bCritical);
			Crits += Roll.bCritical ? 1 : 0;
			bMultiplierRight &= Roll.DamageMultiplier == (Roll.bCritical ? 2.f : 1.f);
		}
		TestTrue(TEXT("CritChance 0.5: the rolls used the run stream"), Stream.GetCurrentSeed() != Saved.GetCurrentSeed());
		Stream = Saved;
		for (int32 i = 0; i < 2000; ++i)
		{
			Second.Add(GSCombat::RollCriticalHit(ASC).bCritical);
		}
		TestTrue(TEXT("Same run stream state -> same crits"), First == Second);
		AddInfo(FString::Printf(TEXT("CritChance 0.5: %d crits in 2000 rolls"), Crits));
		TestTrue(TEXT("CritChance 0.5: about half the rolls crit"), FMath::Abs(Crits / 2000.0 - 0.5) < 0.04);
		TestTrue(TEXT("A crit multiplies damage by 2, a normal hit by 1"), bMultiplierRight);

		// 20 stacks: 100%, always a crit without dice and never a triple.
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("LoadedDice"), TEXT("10") });
		TestEqual(TEXT("20 stacks: CritChance 1"), GetAttr(UGSAttributeSet::GetCritChanceAttribute()), 1.f, 0.0001f);
		const int32 SeedAtFull = Stream.GetCurrentSeed();
		bool bAllCrit = true, bNoTriple = true;
		for (int32 i = 0; i < 100; ++i)
		{
			const FGSCritRoll Roll = GSCombat::RollCriticalHit(ASC);
			bAllCrit &= Roll.bCritical && Roll.DamageMultiplier == 2.f;
			bNoTriple &= !Roll.bTriple;
		}
		TestTrue(TEXT("CritChance 1: every hit is a double-damage crit"), bAllCrit);
		TestTrue(TEXT("CritChance 1: no triple hit"), bNoTriple);
		TestEqual(TEXT("CritChance 1: the run stream is untouched"), Stream.GetCurrentSeed(), SeedAtFull);

		// No cap: 30 stacks = 150%. Every hit crits, half of them triple (x3), on the run stream; replayable.
		TestEqual(TEXT("A 21st stack is granted (no cap)"), UGSDebugLibrary::GrantUpgradeTo(GetPC(), TEXT("LoadedDice"), 10), 10);
		TestEqual(TEXT("30 stacks: CritChance 1.5 (no clamp)"), GetAttr(UGSAttributeSet::GetCritChanceAttribute()), 1.5f, 0.0001f);
		const FRandomStream SavedTriple = Stream;
		TArray<bool> FirstTriples, SecondTriples;
		int32 Triples = 0;
		bool bCritAlways = true, bTripleMultiplier = true;
		for (int32 i = 0; i < 2000; ++i)
		{
			const FGSCritRoll Roll = GSCombat::RollCriticalHit(ASC);
			bCritAlways &= Roll.bCritical;
			Triples += Roll.bTriple ? 1 : 0;
			FirstTriples.Add(Roll.bTriple);
			bTripleMultiplier &= Roll.DamageMultiplier == (Roll.bTriple ? 3.f : 2.f) && Roll.GetLevel() == (Roll.bTriple ? 2 : 1);
		}
		TestTrue(TEXT("150%: every hit crits"), bCritAlways);
		AddInfo(FString::Printf(TEXT("CritChance 1.5: %d triple hits in 2000 rolls"), Triples));
		TestTrue(TEXT("150%: about half the crits are triple"), FMath::Abs(Triples / 2000.0 - 0.5) < 0.04);
		TestTrue(TEXT("A triple hit multiplies damage by 3 (level 2), a crit by 2 (level 1)"), bTripleMultiplier);
		TestTrue(TEXT("150%: the triple roll used the run stream"), Stream.GetCurrentSeed() != SavedTriple.GetCurrentSeed());
		Stream = SavedTriple;
		for (int32 i = 0; i < 2000; ++i)
		{
			SecondTriples.Add(GSCombat::RollCriticalHit(ASC).bTriple);
		}
		TestTrue(TEXT("Same run stream state -> same triple hits"), FirstTriples == SecondTriples);

		// 40 stacks = 200%: every hit triple, no dice at all.
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("LoadedDice"), TEXT("10") });
		const int32 SeedAtDouble = Stream.GetCurrentSeed();
		bool bAllTriple = true;
		for (int32 i = 0; i < 100; ++i)
		{
			bAllTriple &= GSCombat::RollCriticalHit(ASC).bTriple;
		}
		TestTrue(TEXT("200%: every hit is a triple"), bAllTriple);
		TestEqual(TEXT("200%: the run stream is untouched"), Stream.GetCurrentSeed(), SeedAtDouble);

		// The attribute has no upper clamp, only >= 0.
		UGSDebugLibrary::SetAttributeOn(GetPC(), TEXT("CritChance"), -3.f);
		TestTrue(TEXT("CritChance clamped to at least 0"), GetAttr(UGSAttributeSet::GetCritChanceAttribute()) >= -0.0001f);

		// A new run removes the stacks (and the debug base value goes back with the restart's reset below).
		UGSDebugLibrary::SetAttributeOn(GetPC(), TEXT("CritChance"), 0.f);
		GetGameMode()->RestartRunWithSeed(23);
		GetGameMode()->SetRoundTimerPaused(true);
		TestEqual(TEXT("New run: CritChance 0"), GetAttr(UGSAttributeSet::GetCritChanceAttribute()), 0.f, 0.0001f);
	});

	// Real rifle shots at a frozen cop 4 m ahead: a normal hit deals 20 with a plain damage number; with 20 stacks a
	// hit deals 40 and shows a critical number (bigger, another colour).
	Step([S]()
	{
		UGSDebugLibrary::GiveWeaponTo(GetPC(), UGSDebugLibrary::FindWeaponData(TEXT("Rifle"))); // Prompt 66b: a run starts with the pistol only
		GetPlayer()->TeleportTo(FVector(0.f, 0.f, 100.f), FRotator::ZeroRotator);
		S->Target = SpawnFrozenCop(FVector(400.f, 0.f, 0.f));
	});
	TSharedRef<int32> AimFrames = MakeShared<int32>(0);
	WaitUntil(this, TEXT("aim at the cop"), [S, AimFrames]()
	{
		if (!S->Target.IsValid())
		{
			return true;
		}
		AimAt(*S->Target);
		return ++(*AimFrames) >= 6; // let the camera settle on the new view
	});
	Step([this, S]()
	{
		if (!TestTrue(TEXT("The cop is there"), S->Target.IsValid()))
		{
			return;
		}
		S->HealthBefore = GetHealth(S->Target->GetAbilitySystemComponent());
		TestEqual(TEXT("Round 1 cop at 60"), S->HealthBefore, 60.f, 0.01f);
		AimAt(*S->Target);
		TapInput(GSGameplayTags::Ability_Fire);
		const float Dealt = S->HealthBefore - GetHealth(S->Target->GetAbilitySystemComponent());
		TestEqual(TEXT("No Loaded Dice: a rifle hit deals 20"), Dealt, 20.f, 0.01f);
		const UGSHUDWidget* HUD = GetHUD();
		if (TestNotNull(TEXT("HUD"), HUD))
		{
			TestEqual(TEXT("Damage number 20"), HUD->GetLastDamageNumber(), 20.f, 0.01f);
			TestFalse(TEXT("A plain damage number"), HUD->WasLastDamageNumberCritical());
			S->CritNumbersBefore = HUD->GetCriticalDamageNumbersAdded();
			TestTrue(TEXT("Critical numbers are bigger"), HUD->GetCritFontSize() > HUD->GetDamageNumberFontSize());
			TestFalse(TEXT("Critical numbers have another colour"), HUD->GetCritColor().Equals(HUD->GetDamageNumberColor()));
		}
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("LoadedDice"), TEXT("20") });
		S->HealthBefore = GetHealth(S->Target->GetAbilitySystemComponent());
	});
	WaitUntil(this, TEXT("firing to end"), []() { return !IsPlayerFiring(); });
	Step([this, S]()
	{
		if (!S->Target.IsValid())
		{
			AddError(TEXT("The cop is gone"));
			return;
		}
		AimAt(*S->Target);
		TapInput(GSGameplayTags::Ability_Fire);
		const float Dealt = S->HealthBefore - GetHealth(S->Target->GetAbilitySystemComponent());
		TestEqual(TEXT("Loaded Dice x20: the hit is critical and deals 40"), Dealt, 40.f, 0.01f);
		TestTrue(TEXT("The crit killed the 40 HP cop"), S->Target->GetHealthComponent()->IsDead());
		const UGSHUDWidget* HUD = GetHUD();
		if (HUD)
		{
			TestEqual(TEXT("Damage number 40"), HUD->GetLastDamageNumber(), 40.f, 0.01f);
			TestTrue(TEXT("A critical damage number"), HUD->WasLastDamageNumberCritical());
			TestEqual(TEXT("Crit level 1"), static_cast<int32>(HUD->GetLastDamageNumberCritLevel()), 1);
			TestEqual(TEXT("One more critical number"), HUD->GetCriticalDamageNumbersAdded(), S->CritNumbersBefore + 1);
			S->CritNumbersBefore = HUD->GetTripleDamageNumbersAdded();
			TestTrue(TEXT("Triple numbers are bigger than critical ones"), HUD->GetTripleCritFontSize() > HUD->GetCritFontSize());
			TestFalse(TEXT("Triple numbers have their own colour"), HUD->GetTripleCritColor().Equals(HUD->GetCritColor()));
		}
		// 40 stacks (200%): every hit is a triple hit.
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("LoadedDice"), TEXT("20") });
		S->Target = SpawnFrozenCop(FVector(400.f, 0.f, 0.f));
	});
	WaitUntil(this, TEXT("firing to end before the triple shot"), []() { return !IsPlayerFiring(); });
	TSharedRef<int32> TripleAimFrames = MakeShared<int32>(0);
	WaitUntil(this, TEXT("aim at the second cop"), [S, TripleAimFrames]()
	{
		if (!S->Target.IsValid())
		{
			return true;
		}
		AimAt(*S->Target);
		return ++(*TripleAimFrames) >= 6;
	});
	Step([this, S]()
	{
		if (!S->Target.IsValid())
		{
			AddError(TEXT("The second cop is gone"));
			return;
		}
		S->HealthBefore = GetHealth(S->Target->GetAbilitySystemComponent());
		AimAt(*S->Target);
		TapInput(GSGameplayTags::Ability_Fire);
		const float Dealt = S->HealthBefore - GetHealth(S->Target->GetAbilitySystemComponent());
		TestEqual(TEXT("Loaded Dice x40 (200%): the hit is a triple and deals 60"), Dealt, 60.f, 0.01f);
		const UGSHUDWidget* HUD = GetHUD();
		if (HUD)
		{
			TestEqual(TEXT("Damage number 60"), HUD->GetLastDamageNumber(), 60.f, 0.01f);
			TestEqual(TEXT("Crit level 2 (triple)"), static_cast<int32>(HUD->GetLastDamageNumberCritLevel()), 2);
			TestEqual(TEXT("One more triple number"), HUD->GetTripleDamageNumbersAdded(), S->CritNumbersBefore + 1);
		}
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// Piercing Rounds: Pierce, the shot trace through targets (once each, stops at walls), full damage, a crit roll each
// ---------------------------------------------------------------------------

namespace GSTests
{
	float GetActorHealth(const AActor* Actor)
	{
		const AGSEnemyCharacter* Enemy = Cast<AGSEnemyCharacter>(Actor);
		return Enemy ? GetHealth(Enemy->GetAbilitySystemComponent()) : -1.f;
	}

	/** Names of the trace's target hits, in order (for messages). */
	FString DescribeShot(const FGSShotTrace& Shot)
	{
		FString Text = FString::JoinBy(Shot.TargetHits, TEXT(", "), [](const FHitResult& Hit) { return GetNameSafe(Hit.GetActor()); });
		if (Shot.BlockingHit.bBlockingHit)
		{
			Text += FString::Printf(TEXT(" | stopped by %s"), *GetNameSafe(Shot.BlockingHit.GetActor()));
		}
		return Text;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSPiercingRoundsTest, "BanditBaller.Upgrades.PiercingRounds", GSTests::TestFlags)
bool FGSPiercingRoundsTest::RunTest(const FString& Parameters)
{
	BeginPIE(this);

	struct FState
	{
		TArray<TWeakObjectPtr<AGSEnemyCharacter>> Line;
		TArray<float> HealthBefore;
		int32 NumbersBefore = 0;
		int32 CritNumbersBefore = 0;
		FRandomStream StreamBefore;
	};
	TSharedRef<FState> S = MakeShared<FState>();

	// The trace on its own, along an exact line behind the start point (-X): 4 frozen cops 1.5 m apart.
	Step([this, S]()
	{
		GetGameMode()->SetRoundTimerPaused(true); // stay in PreRound: no wave
		UGSDebugLibrary::SetGodMode(GetPC(), true);
		GetPlayer()->TeleportTo(FVector(0.f, 0.f, 100.f), FRotator(0.f, 180.f, 0.f));

		const UGSUpgradeData* Upgrade = UGSDebugLibrary::FindUpgradeData(TEXT("PiercingRounds"));
		if (TestNotNull(TEXT("DA_Upgrade_PiercingRounds exists"), Upgrade))
		{
			TestTrue(TEXT("Piercing Rounds is an Ability"), Upgrade->Category == EGSUpgradeCategory::Ability);
			TestTrue(TEXT("Effect is GE_Upgrade_PiercingRounds"), Upgrade->Effect && Upgrade->Effect->IsChildOf(UGSUpgradeEffect_PiercingRounds::StaticClass()));
			const FString Description = Upgrade->FormatValueText(Upgrade->BaseValue).ToString(); // a Common pick's card line
			TestTrue(FString::Printf(TEXT("Description '%s' shows +1"), *Description), Description.Contains(TEXT("+1")));
			const UGSUpgradePool* Pool = GetGameMode()->GetUpgradePool();
			TestTrue(TEXT("Piercing Rounds is in DA_UpgradePool"), Pool && Pool->Upgrades.Contains(Upgrade));
		}
		TestEqual(TEXT("Pierce starts at 0"), GetAttr(UGSAttributeSet::GetPierceAttribute()), 0.f, 0.001f);

		for (const float X : { -400.f, -550.f, -700.f, -850.f })
		{
			S->Line.Add(SpawnFrozenCop(FVector(X, 0.f, 0.f)));
		}
		for (int32 i = 0; i < S->Line.Num(); ++i)
		{
			if (!TestTrue(FString::Printf(TEXT("Cop %d spawned"), i + 1), S->Line[i].IsValid()))
			{
				return;
			}
		}
		const float Z = S->Line[0]->GetActorLocation().Z + 30.f;
		const FVector Start(-250.f, 0.f, Z), End(-1100.f, 0.f, Z);
		FCollisionQueryParams Params(SCENE_QUERY_STAT(GSPierceTest), false);
		Params.AddIgnoredActor(GetPlayer());
		auto HitActor = [](const FGSShotTrace& Shot, int32 Index) { return Shot.TargetHits.IsValidIndex(Index) ? Shot.TargetHits[Index].GetActor() : nullptr; };

		const FGSShotTrace Zero = UGSGameplayAbility_Fire::TraceShot(GetPIEWorld(), Start, End, 0, Params);
		AddInfo(FString::Printf(TEXT("Pierce 0: %s"), *DescribeShot(Zero)));
		TestEqual(TEXT("Pierce 0: one target"), Zero.TargetHits.Num(), 1);
		TestTrue(TEXT("Pierce 0: the nearest cop"), HitActor(Zero, 0) == S->Line[0].Get());
		TestTrue(TEXT("Pierce 0: the shot ends in it"), Zero.End.Equals(Zero.TargetHits.IsValidIndex(0) ? FVector(Zero.TargetHits[0].ImpactPoint) : FVector::ZeroVector, 1.f));

		const FGSShotTrace Two = UGSGameplayAbility_Fire::TraceShot(GetPIEWorld(), Start, End, 2, Params);
		AddInfo(FString::Printf(TEXT("Pierce 2: %s"), *DescribeShot(Two)));
		TestEqual(TEXT("Pierce 2: three targets"), Two.TargetHits.Num(), 3);
		TestTrue(TEXT("Pierce 2: cops 1, 2, 3 in order"), HitActor(Two, 0) == S->Line[0].Get() && HitActor(Two, 1) == S->Line[1].Get() && HitActor(Two, 2) == S->Line[2].Get());
		TestTrue(TEXT("Pierce 2: the line ends in the third"), Two.TargetHits.Num() == 3 && Two.End.Equals(FVector(Two.TargetHits[2].ImpactPoint), 1.f));

		const FGSShotTrace Ten = UGSGameplayAbility_Fire::TraceShot(GetPIEWorld(), Start, End, 10, Params);
		AddInfo(FString::Printf(TEXT("Pierce 10: %s"), *DescribeShot(Ten)));
		TestEqual(TEXT("Pierce 10: all four cops, each once"), Ten.TargetHits.Num(), 4);
		TSet<AActor*> Unique;
		for (const FHitResult& Hit : Ten.TargetHits)
		{
			Unique.Add(Hit.GetActor());
		}
		TestEqual(TEXT("Pierce 10: every enemy at most once"), Unique.Num(), Ten.TargetHits.Num());
		TestFalse(TEXT("Setup: nothing else on the line"), Ten.BlockingHit.bBlockingHit);
		TestTrue(TEXT("Pierce 10: the line runs to the last thing hit (cop 4)"), Ten.TargetHits.Num() == 4 && Ten.End.Equals(FVector(Ten.TargetHits[3].ImpactPoint), 1.f));
		const FGSShotTrace Empty = UGSGameplayAbility_Fire::TraceShot(GetPIEWorld(), FVector(-250.f, 300.f, Z), FVector(-1100.f, 300.f, Z), 10, Params);
		TestTrue(TEXT("A line that hits nothing runs to its end"), Empty.TargetHits.Num() == 0 && !Empty.BlockingHit.bBlockingHit && Empty.End.Equals(FVector(-1100.f, 300.f, Z), 1.f));

		// A wall between cops 2 and 3 stops even a big pierce.
		AStaticMeshActor* Wall = GetPIEWorld()->SpawnActor<AStaticMeshActor>(FVector(-625.f, 0.f, 150.f), FRotator::ZeroRotator);
		if (TestNotNull(TEXT("Spawned a wall"), Wall))
		{
			Wall->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
			Wall->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
			Wall->GetStaticMeshComponent()->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
			Wall->SetActorScale3D(FVector(0.2f, 3.f, 3.f));
			const FGSShotTrace Walled = UGSGameplayAbility_Fire::TraceShot(GetPIEWorld(), Start, End, 10, Params);
			AddInfo(FString::Printf(TEXT("Pierce 10 with a wall: %s"), *DescribeShot(Walled)));
			TestEqual(TEXT("Wall: only the two cops before it"), Walled.TargetHits.Num(), 2);
			TestTrue(TEXT("Wall: it stops the shot"), Walled.BlockingHit.bBlockingHit && Walled.BlockingHit.GetActor() == Wall);
			TestTrue(TEXT("Wall: the shot ends at the wall"), Walled.End.Equals(FVector(Walled.BlockingHit.ImpactPoint), 1.f));
			Wall->Destroy();
		}

		// A dead target is passed without using up the pierce.
		ApplyDamage(S->Line[0]->GetAbilitySystemComponent(), 1000.f);
		const FGSShotTrace PastDead = UGSGameplayAbility_Fire::TraceShot(GetPIEWorld(), Start, End, 0, Params);
		TestTrue(TEXT("Dead cop 1: Pierce 0 hits cop 2"), HitActor(PastDead, 0) == S->Line[1].Get() && PastDead.TargetHits.Num() == 1);

		RemoveAllEnemies(GetPIEWorld());
		S->Line.Reset();
	});

	// A real rifle shot (a zero-spread copy of the rifle, so the line is exact) with Piercing Rounds x2 and Loaded Dice
	// x10 (50%): three cops on the shot's line each take one full hit, each with its own crit roll and damage number.
	Step([this, S]()
	{
		const UGSWeaponData* Rifle = UGSDebugLibrary::FindWeaponData(TEXT("Rifle"));
		UGSWeaponData* Exact = DuplicateObject<UGSWeaponData>(Rifle, GetTransientPackage());
		Exact->HipSpread = 0.f;
		Exact->ADSSpread = 0.f;
		UGSDebugLibrary::GiveWeaponTo(GetPC(), Exact);
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("PiercingRounds"), TEXT("2") });
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("LoadedDice"), TEXT("10") });
		TestEqual(TEXT("Pierce 2"), GetAttr(UGSAttributeSet::GetPierceAttribute()), 2.f, 0.001f);
		GetPlayer()->TeleportTo(FVector(0.f, 0.f, 100.f), FRotator(0.f, 180.f, 0.f));
		for (int32 i = 0; i < 4; ++i)
		{
			S->Line.Add(SpawnFrozenCop(FVector(-400.f - 150.f * i, 0.f, 0.f)));
		}
	});
	TSharedRef<int32> AimFrames = MakeShared<int32>(0);
	WaitUntil(this, TEXT("aim at the first cop"), [S, AimFrames]()
	{
		if (S->Line.Num() == 0 || !S->Line[0].IsValid())
		{
			return true;
		}
		AimAt(*S->Line[0]);
		return ++(*AimFrames) >= 6;
	});
	Step([this, S]()
	{
		for (const TWeakObjectPtr<AGSEnemyCharacter>& Cop : S->Line)
		{
			if (!TestTrue(TEXT("Cops are there"), Cop.IsValid()))
			{
				return;
			}
		}
		// Put cops 2-4 on the shot's exact line: muzzle -> where the camera ray meets cop 1 (what GA_Fire does).
		AimAt(*S->Line[0]);
		FVector ViewLocation;
		FRotator ViewRotation;
		GetPC()->GetPlayerViewPoint(ViewLocation, ViewRotation);
		FCollisionQueryParams Params(SCENE_QUERY_STAT(GSPierceAim), false);
		Params.AddIgnoredActor(GetPlayer());
		Params.AddIgnoredActor(GetPlayer()->GetWeaponComponent()->GetCurrentWeapon());
		FHitResult CameraHit;
		GetPIEWorld()->LineTraceSingleByChannel(CameraHit, ViewLocation, ViewLocation + ViewRotation.Vector() * 5000.f, ECC_Visibility, Params);
		if (!TestTrue(TEXT("The camera ray meets cop 1"), CameraHit.GetActor() == S->Line[0].Get()))
		{
			return;
		}
		const FVector Muzzle = GetPlayer()->GetWeaponComponent()->GetCurrentWeapon()->GetMuzzleLocation();
		const FVector AimPoint = CameraHit.ImpactPoint;
		const FVector Direction = (AimPoint - Muzzle).GetSafeNormal();
		const float HeightOnCop = AimPoint.Z - S->Line[0]->GetActorLocation().Z;
		for (int32 i = 1; i < S->Line.Num(); ++i)
		{
			const FVector OnLine = AimPoint + Direction * (60.f + 150.f * i);
			S->Line[i]->SetActorLocation(OnLine - FVector(0.f, 0.f, HeightOnCop), false, nullptr, ETeleportType::TeleportPhysics);
		}

		S->HealthBefore.Reset();
		for (const TWeakObjectPtr<AGSEnemyCharacter>& Cop : S->Line)
		{
			S->HealthBefore.Add(GetActorHealth(Cop.Get()));
		}
		const UGSHUDWidget* HUD = GetHUD();
		S->NumbersBefore = HUD ? HUD->GetDamageNumbersAdded() : 0;
		S->CritNumbersBefore = HUD ? HUD->GetCriticalDamageNumbersAdded() : 0;
		S->StreamBefore = GetGameMode()->GetRunStream();

		TapInput(GSGameplayTags::Ability_Fire);

		int32 Hits = 0, Crits = 0;
		for (int32 i = 0; i < S->Line.Num(); ++i)
		{
			const float Dealt = S->HealthBefore[i] - GetActorHealth(S->Line[i].Get());
			AddInfo(FString::Printf(TEXT("Cop %d took %.0f"), i + 1, Dealt));
			if (i < 3)
			{
				TestTrue(FString::Printf(TEXT("Cop %d took one full hit (20, or 40 on a crit)"), i + 1), FMath::IsNearlyEqual(Dealt, 20.f, 0.01f) || FMath::IsNearlyEqual(Dealt, 40.f, 0.01f));
				Hits += Dealt > 0.f ? 1 : 0;
				Crits += FMath::IsNearlyEqual(Dealt, 40.f, 0.01f) ? 1 : 0;
			}
			else
			{
				TestEqual(TEXT("Cop 4 is past the pierce: untouched"), Dealt, 0.f, 0.01f);
			}
		}
		TestEqual(TEXT("Three cops hit by one shot"), Hits, 3);
		if (HUD)
		{
			TestEqual(TEXT("One damage number per cop hit"), HUD->GetDamageNumbersAdded() - S->NumbersBefore, 3);
			TestEqual(TEXT("Critical numbers match the crits"), HUD->GetCriticalDamageNumbersAdded() - S->CritNumbersBefore, Crits);
		}
		// Each hit rolled its own crit: exactly three draws from the run stream (no kills, so nothing else rolled).
		FRandomStream Expected = S->StreamBefore;
		Expected.FRand();
		Expected.FRand();
		Expected.FRand();
		TestEqual(TEXT("Three crit rolls on the run stream, one per hit"), GetGameMode()->GetRunStream().GetCurrentSeed(), Expected.GetCurrentSeed());

		// A new run removes the upgrade.
		GetGameMode()->RestartRunWithSeed(57);
		TestEqual(TEXT("New run: Pierce 0"), GetAttr(UGSAttributeSet::GetPierceAttribute()), 0.f, 0.001f);
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// Powder Keg: a chance per stack that a kill explodes (run stream), a fixed blast (x Damage), never the player, chains
// roll again after a delay, kill credit
// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSPowderKegTest, "BanditBaller.Upgrades.PowderKeg", GSTests::TestFlags)
bool FGSPowderKegTest::RunTest(const FString& Parameters)
{
	BeginPIE(this);

	struct FState
	{
		TArray<TWeakObjectPtr<AGSEnemyCharacter>> Cops;
		float PlayerHealth = 0.f;
		int32 ComboBefore = 0;
		int32 CashPickupsBefore = 0;
		int32 OrbsBefore = 0;
		int32 KillsBefore = 0;
		TStrongObjectPtr<UGSCombatSettings> SettingsCopy;
	};
	TSharedRef<FState> S = MakeShared<FState>();
	auto Health = [](const TWeakObjectPtr<AGSEnemyCharacter>& Cop) { return Cop.IsValid() ? GetHealth(Cop->GetAbilitySystemComponent()) : -1.f; };
	auto GetPS = []() { return GetPC() ? GetPC()->GetPlayerState<AGSPlayerState>() : nullptr; };

	// Data; at 0 stacks a kill never explodes and nothing is rolled.
	Step([this, S, Health, GetPS]()
	{
		SpeedUpWorld(4.f);
		AGSGameMode* GameMode = GetGameMode();
		GameMode->SetRoundTimerPaused(true); // stay in PreRound: no wave
		GameMode->SetHealthOrbDropChanceOverride(0.f); // no health orbs: the player's health is checked exactly
		GetPlayer()->TeleportTo(FVector(-400.f, 0.f, 100.f), FRotator(0.f, 180.f, 0.f));

		const UGSCombatSettings* Combat = GameMode->GetCombatSettings();
		if (!TestNotNull(TEXT("DA_CombatSettings"), Combat))
		{
			return;
		}
		TestEqual(TEXT("3% chance per stack"), Combat->ChancePerStack, 0.03f, 0.0001f);
		TestEqual(TEXT("Blast damage 30"), Combat->BlastDamage, 30.f);
		TestEqual(TEXT("Blast radius 3 m"), Combat->BlastRadius, 300.f);
		TestEqual(TEXT("Chain delay 0.1 s"), Combat->ChainDelay, 0.1f);
		TestEqual(TEXT("Chance at 0 stacks"), Combat->GetExplodeChance(0), 0.f);
		TestEqual(TEXT("Chance at 1 stack"), Combat->GetExplodeChance(1), 0.03f, 0.0001f);
		TestEqual(TEXT("Chance at 10 stacks"), Combat->GetExplodeChance(10), 0.3f, 0.0001f);
		TestEqual(TEXT("Chance at 33 stacks"), Combat->GetExplodeChance(33), 0.99f, 0.0001f);
		TestEqual(TEXT("Chance at 34 stacks: 100%"), Combat->GetExplodeChance(34), 1.f);
		TestEqual(TEXT("Explode chance clamped to 100%"), Combat->GetExplodeChance(50), 1.f);
		TestEqual(TEXT("The raw chance isn't (50 stacks: 150%)"), Combat->GetRawExplodeChance(50), 1.5f, 0.0001f);
		TestEqual(TEXT("Double-size chance at 34 stacks (34 x 3% = 102%): 2%"), Combat->GetDoubleBlastChance(34), 0.02f, 0.0001f);
		TestEqual(TEXT("Double-size chance at 33 stacks (99%): 0"), Combat->GetDoubleBlastChance(33), 0.f);
		TestEqual(TEXT("Double-size chance at 40 stacks (120%): 20%"), Combat->GetDoubleBlastChance(40), 0.2f, 0.0001f);
		TestEqual(TEXT("Double-size chance at 67 stacks (201%): all"), Combat->GetDoubleBlastChance(67), 1.f);
		TestEqual(TEXT("A double-size blast has twice the radius"), Combat->DoubleBlastRadiusMultiplier, 2.f);
		TestNotNull(TEXT("Blast damage effect set"), Combat->BlastDamageEffect.Get());
		TestNotNull(TEXT("Placeholder blast effect set"), Combat->BlastEffect.Get());
		TestNotNull(TEXT("Placeholder blast sound set"), Combat->BlastSound.Get());

		const UGSUpgradeData* Upgrade = UGSDebugLibrary::FindUpgradeData(TEXT("PowderKeg"));
		if (TestNotNull(TEXT("DA_Upgrade_PowderKeg exists"), Upgrade))
		{
			TestTrue(TEXT("Powder Keg is an Ability"), Upgrade->Category == EGSUpgradeCategory::Ability);
			TestEqual(TEXT("Overflow shown past 100% (40 stacks)"), Upgrade->FormatNowText(40.f).ToString(),
				FString(TEXT("+120% chance that a kill explodes (20% of blasts are double size)")));
			TestEqual(TEXT("No overflow at 99%"), Upgrade->FormatNowText(33.f).ToString(), FString(TEXT("+99% chance that a kill explodes")));
			// The card shows stacks x DisplayScale as the chance, so DisplayScale must be ChancePerStack in percent.
			TestEqual(TEXT("DisplayScale = ChancePerStack in percent"), Upgrade->GetDisplayScale(), Combat->ChancePerStack * 100.f, 0.0001f);
			const FString Card = Upgrade->FormatValueText(Upgrade->BaseValue).ToString();
			const FString PerStack = FString::Printf(TEXT("+%d%% chance"), FMath::RoundToInt(Combat->ChancePerStack * 100.f));
			TestTrue(FString::Printf(TEXT("A Common pick's card line matches ChancePerStack (%s): %s"), *PerStack, *Card), Card.StartsWith(PerStack));
			TestTrue(TEXT("A Rare pick (1.5 stacks) reads +4.5%"), Upgrade->FormatValueText(1.5f).ToString().StartsWith(TEXT("+4.5% chance")));
			TestTrue(TEXT("Effect is GE_Upgrade_PowderKeg"), Upgrade->Effect && Upgrade->Effect->IsChildOf(UGSUpgradeEffect_PowderKeg::StaticClass()));
			const UGSUpgradePool* Pool = GameMode->GetUpgradePool();
			TestTrue(TEXT("Powder Keg is in DA_UpgradePool"), Pool && Pool->Upgrades.Contains(Upgrade));
		}
		TestEqual(TEXT("PowderKeg starts at 0"), GetAttr(UGSAttributeSet::GetPowderKegAttribute()), 0.f, 0.001f);

		// 0 stacks: no roll at all (the stream is untouched), never an explosion.
		const int32 SeedBefore = GameMode->GetRunStream().GetCurrentSeed();
		int32 Explosions = 0;
		for (int32 i = 0; i < 100; ++i)
		{
			Explosions += GameMode->RollPowderKegChance(GetPS()) ? 1 : 0;
		}
		TestEqual(TEXT("0 stacks: 100 kill rolls, no explosion"), Explosions, 0);
		TestEqual(TEXT("0 stacks: nothing rolled on the run stream"), GameMode->GetRunStream().GetCurrentSeed(), SeedBefore);

		// A (dies) at -500, B 2 m away: a real kill at 0 stacks doesn't explode.
		for (const FVector& At : { FVector(-500.f, 0.f, 0.f), FVector(-700.f, 0.f, 0.f) })
		{
			S->Cops.Add(SpawnFrozenCop(At));
		}
		ApplyDamage(S->Cops[0]->GetAbilitySystemComponent(), 1000.f, GetPlayerASC());
		TestTrue(TEXT("No Powder Keg: the kill"), S->Cops[0]->GetHealthComponent()->IsDead());
		TestEqual(TEXT("No Powder Keg: no blast"), GameMode->GetPowderKegBlasts(), 0);
		TestEqual(TEXT("No Powder Keg: B untouched"), Health(S->Cops[1]), 60.f, 0.01f);
		RemoveAllEnemies(GetPIEWorld());
		S->Cops.Reset();
	});

	// 34 stacks (100%): every kill explodes, with no roll. 30 damage within 3 m, never the player (standing 1 m from the
	// blast, god mode off). B (20 HP) dies in it, rolls its own 100% and explodes 0.1 s later, which reaches C (out of
	// the first blast's reach). The kills are the player's.
	Step([this, S, Health, GetPS]()
	{
		AGSGameMode* GameMode = GetGameMode();
		UGSDebugLibrary::SetGodMode(GetPC(), false);
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("PowderKeg"), TEXT("34") });
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("Leech") });
		TestEqual(TEXT("PowderKeg 34"), GetAttr(UGSAttributeSet::GetPowderKegAttribute()), 34.f, 0.001f);
		// 34 stacks is 102%: a 2% double-size roll per blast. This part checks the normal blast's reach, so it uses a copy of
		// the settings where a double-size blast has the same size.
		UGSCombatSettings* SameSize = DuplicateObject<UGSCombatSettings>(GameMode->GetCombatSettings(), GetTransientPackage());
		SameSize->DoubleBlastRadiusMultiplier = 1.f;
		S->SettingsCopy.Reset(SameSize);
		GameMode->SetCombatSettingsOverride(SameSize);
		TestEqual(TEXT("34 stacks: 100% chance"), GameMode->GetPowderKegChance(GetPS()), 1.f);

		const int32 SeedBefore = GameMode->GetRunStream().GetCurrentSeed();
		int32 Explosions = 0;
		for (int32 i = 0; i < 100; ++i)
		{
			Explosions += GameMode->RollPowderKegChance(GetPS()) ? 1 : 0;
		}
		TestEqual(TEXT("34 stacks: 100 kill rolls, 100 explosions"), Explosions, 100);
		TestEqual(TEXT("100%: no dice on the run stream"), GameMode->GetRunStream().GetCurrentSeed(), SeedBefore);

		for (const FVector& At : { FVector(-500.f, 0.f, 0.f), FVector(-700.f, 0.f, 0.f), FVector(-950.f, 0.f, 0.f), FVector(-500.f, -400.f, 0.f) })
		{
			S->Cops.Add(SpawnFrozenCop(At));
		}
		for (int32 i = 0; i < S->Cops.Num(); ++i)
		{
			if (!TestTrue(FString::Printf(TEXT("Cop %d spawned"), i), S->Cops[i].IsValid()))
			{
				return;
			}
		}
		S->Cops[1]->GetAbilitySystemComponent()->SetNumericAttributeBase(UGSAttributeSet::GetHealthAttribute(), 20.f);

		ApplyDamage(GetPlayerASC(), 10.f); // so Leech has room to heal
		S->PlayerHealth = GetHealth(GetPlayerASC());
		UGSComboComponent* Combo = GetPlayerCombo();
		Combo->EndCombo(EGSComboEndReason::Reset);
		S->ComboBefore = Combo->GetComboCount();
		S->CashPickupsBefore = GetCashSubsystem()->GetNumActiveOfKind(EGSPickupKind::Cash);
		S->OrbsBefore = GetCashSubsystem()->GetNumActiveOfKind(EGSPickupKind::XP);
		S->KillsBefore = GetGameState()->GetRunStats()->GetTotalKills();

		// Kill A as the player: it explodes at once.
		ApplyDamage(S->Cops[0]->GetAbilitySystemComponent(), 1000.f, GetPlayerASC());
		TestEqual(TEXT("One blast at once"), GameMode->GetPowderKegBlasts(), 1);
		TestTrue(TEXT("B (20 HP, 2 m) died in the blast"), S->Cops[1]->GetHealthComponent()->IsDead());
		TestEqual(TEXT("C (4.5 m) is out of reach"), Health(S->Cops[2]), 60.f, 0.01f);
		TestEqual(TEXT("D (4 m) is out of reach"), Health(S->Cops[3]), 60.f, 0.01f);
		TestEqual(TEXT("B's blast waits for the chain delay"), GameMode->GetPendingPowderKegs(), 1);
		// The player is 1 m from A: never hurt by it; Leech healed the two kills (A by the gun, B by the blast).
		TestEqual(TEXT("The player isn't hurt and Leech healed both kills"), GetHealth(GetPlayerASC()), S->PlayerHealth + 2.f, 0.01f);
		TestEqual(TEXT("Blast kill counts for the combo (A + B)"), Combo->GetComboCount(), S->ComboBefore + 2);
		TestEqual(TEXT("Both kills in run stats"), GetGameState()->GetRunStats()->GetTotalKills(), S->KillsBefore + 2);
		TestTrue(TEXT("The blast kill dropped cash"), GetCashSubsystem()->GetNumActiveOfKind(EGSPickupKind::Cash) > S->CashPickupsBefore);
		TestEqual(TEXT("Two XP orbs (A and B)"), GetCashSubsystem()->GetNumActiveOfKind(EGSPickupKind::XP), S->OrbsBefore + 2);
	});
	// Wait on the chain itself (a fixed 0.2 s wait could end on a long first frame before the timer ticked).
	WaitUntil(this, TEXT("B's chain blast"), []() { return GetGameMode()->GetPendingPowderKegs() == 0; }, 10.0);
	Step([this, S, Health, GetPS]()
	{
		AGSGameMode* GameMode = GetGameMode();
		TestEqual(TEXT("B exploded 0.1 s later: two blasts"), GameMode->GetPowderKegBlasts(), 2);
		TestEqual(TEXT("B's blast hit C (2.5 m from B) for 30"), Health(S->Cops[2]), 30.f, 0.01f);
		TestEqual(TEXT("D (4.7 m from B) still untouched"), Health(S->Cops[3]), 60.f, 0.01f);
		TestEqual(TEXT("Nothing pending"), GameMode->GetPendingPowderKegs(), 0);

		// A kill that isn't the player's doesn't explode, even at 100%.
		const int32 Blasts = GameMode->GetPowderKegBlasts();
		ApplyDamage(S->Cops[2]->GetAbilitySystemComponent(), 1000.f);
		TestTrue(TEXT("C died to its own damage"), S->Cops[2]->GetHealthComponent()->IsDead());
		TestEqual(TEXT("A kill by someone else: no blast"), GameMode->GetPowderKegBlasts(), Blasts);
		RemoveAllEnemies(GetPIEWorld());
		S->Cops.Reset();

		// The blast is the same size at 1 and at 20 stacks: 30 damage at 2.9 m, nothing at 3.1 m.
		GameMode->SetCombatSettingsOverride(nullptr); // the real settings from here on
		GameMode->RestartRunWithSeed(61);
		GameMode->SetRoundTimerPaused(true);
		const FVector Ground(-500.f, 0.f, 0.f);
		FVector Center = Ground;
		for (const int32 Stacks : { 1, 20 })
		{
			const int32 Have = FMath::RoundToInt(GetAttr(UGSAttributeSet::GetPowderKegAttribute()));
			UGSDebugLibrary::GrantUpgradeTo(GetPC(), TEXT("PowderKeg"), Stacks - Have);
			TestEqual(FString::Printf(TEXT("PowderKeg %d"), Stacks), GetAttr(UGSAttributeSet::GetPowderKegAttribute()), static_cast<float>(Stacks), 0.001f);
			const TWeakObjectPtr<AGSEnemyCharacter> Inside = SpawnFrozenCop(Ground + FVector(0.f, -290.f, 0.f));
			const TWeakObjectPtr<AGSEnemyCharacter> Outside = SpawnFrozenCop(Ground + FVector(0.f, 310.f, 0.f));
			if (!Inside.IsValid() || !Outside.IsValid())
			{
				AddError(TEXT("Blast-size cops didn't spawn"));
				return;
			}
			// The blast is measured in 3D: center it at the cops' own height (where a dead enemy's blast starts).
			Center = Inside->GetActorLocation() + FVector(0.f, 290.f, 0.f);
			AddInfo(FString::Printf(TEXT("[blast] %d stack(s): cops %.0f and %.0f cm from the blast"), Stacks,
				FVector::Dist(Inside->GetActorLocation(), Center), FVector::Dist(Outside->GetActorLocation(), Center)));
			GameMode->ExplodePowderKeg(Center, GetPS());
			TestEqual(FString::Printf(TEXT("%d stack(s): 30 damage at 2.9 m"), Stacks), Health(Inside), 30.f, 0.01f);
			TestEqual(FString::Printf(TEXT("%d stack(s): nothing at 3.1 m (radius 3 m)"), Stacks), Health(Outside), 60.f, 0.01f);
			RemoveAllEnemies(GetPIEWorld());
		}

		// The player's Damage still scales it: x1.1 -> 33.
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("Damage") });
		const TWeakObjectPtr<AGSEnemyCharacter> Scaled = SpawnFrozenCop(Ground + FVector(0.f, -290.f, 0.f));
		GameMode->ExplodePowderKeg(Center, GetPS());
		TestEqual(TEXT("Damage x1.1: 33"), Health(Scaled), 27.f, 0.01f);
		RemoveAllEnemies(GetPIEWorld());
		TestEqual(TEXT("Below 100%: no double-size blast"), GameMode->GetDoublePowderKegBlasts(), 0);

		// No cap: 67 stacks (201%). Every blast is double size without a roll: twice the radius (6 m), the same damage.
		GameMode->RestartRunWithSeed(64);
		GameMode->SetRoundTimerPaused(true);
		TestEqual(TEXT("67 picks granted (no cap)"), UGSDebugLibrary::GrantUpgradeTo(GetPC(), TEXT("PowderKeg"), 67), 67);
		{
			const TWeakObjectPtr<AGSEnemyCharacter> Inside = SpawnFrozenCop(Ground + FVector(0.f, -590.f, 0.f));
			const TWeakObjectPtr<AGSEnemyCharacter> Outside = SpawnFrozenCop(Ground + FVector(0.f, 610.f, 0.f));
			if (!Inside.IsValid() || !Outside.IsValid())
			{
				AddError(TEXT("Double-size cops didn't spawn"));
				return;
			}
			const int32 SeedBefore = GameMode->GetRunStream().GetCurrentSeed(); // after spawning: spawns use the run stream
			const FVector DoubleCenter = Inside->GetActorLocation() + FVector(0.f, 590.f, 0.f);
			GameMode->ExplodePowderKeg(DoubleCenter, GetPS());
			TestEqual(TEXT("201%: a double-size blast"), GameMode->GetDoublePowderKegBlasts(), 1);
			TestEqual(TEXT("201%: radius 6 m"), GameMode->GetLastPowderKegRadius(), 600.f, 0.01f);
			TestEqual(TEXT("201%: the same damage, 30 at 5.9 m"), Health(Inside), 30.f, 0.01f);
			TestEqual(TEXT("201%: nothing at 6.1 m"), Health(Outside), 60.f, 0.01f);
			TestEqual(TEXT("201%: no dice on the run stream"), GameMode->GetRunStream().GetCurrentSeed(), SeedBefore);
			RemoveAllEnemies(GetPIEWorld());
		}

		// 40 stacks (120%): every kill explodes, and 1,000 blasts' size rolls come out close to 20% double, replayable.
		GameMode->RestartRunWithSeed(65);
		GameMode->SetRoundTimerPaused(true);
		UGSDebugLibrary::GrantUpgradeTo(GetPC(), TEXT("PowderKeg"), 40);
		TestEqual(TEXT("40 stacks: every kill explodes"), GameMode->GetPowderKegChance(GetPS()), 1.f);
		{
			const FRandomStream SavedSize = GameMode->GetRunStream();
			auto CountDoubles = [GameMode, GetPS]()
			{
				int32 Count = 0;
				for (int32 i = 0; i < 1000; ++i)
				{
					Count += GameMode->RollPowderKegDoubleSize(GetPS()) ? 1 : 0;
				}
				return Count;
			};
			const int32 Doubles = CountDoubles();
			AddInfo(FString::Printf(TEXT("[blast] 40 stacks: %d double-size blasts in 1000 rolls"), Doubles));
			TestTrue(FString::Printf(TEXT("40 stacks: ~20%% double size (%d)"), Doubles), Doubles >= 160 && Doubles <= 240);
			GameMode->GetRunStream() = SavedSize;
			TestEqual(TEXT("The same stream state replays the same sizes"), CountDoubles(), Doubles);
		}

		// 10 stacks: 1,000 kill rolls on the run stream come out close to 30%, and the same stream state replays them.
		GameMode->RestartRunWithSeed(62);
		GameMode->SetRoundTimerPaused(true);
		UGSDebugLibrary::GrantUpgradeTo(GetPC(), TEXT("PowderKeg"), 10);
		TestEqual(TEXT("10 stacks: 30% chance"), GameMode->GetPowderKegChance(GetPS()), 0.3f, 0.0001f);
		const FRandomStream Saved = GameMode->GetRunStream();
		auto CountExplosions = [GameMode, GetPS]()
		{
			int32 Count = 0;
			for (int32 i = 0; i < 1000; ++i)
			{
				Count += GameMode->RollPowderKegChance(GetPS()) ? 1 : 0;
			}
			return Count;
		};
		const int32 Explosions = CountExplosions();
		AddInfo(FString::Printf(TEXT("[blast] 10 stacks: %d explosions in 1000 kill rolls (%.1f%%)"), Explosions, Explosions / 10.f));
		TestTrue(FString::Printf(TEXT("10 stacks: ~30%% of 1000 kills explode (%d)"), Explosions), Explosions >= 260 && Explosions <= 340);
		TestTrue(TEXT("The rolls advanced the run stream"), GameMode->GetRunStream().GetCurrentSeed() != Saved.GetCurrentSeed());
		GameMode->GetRunStream() = Saved;
		TestEqual(TEXT("The same stream state replays the same explosions"), CountExplosions(), Explosions);

		GameMode->RestartRunWithSeed(63);
		TestEqual(TEXT("New run: PowderKeg 0"), GetAttr(UGSAttributeSet::GetPowderKegAttribute()), 0.f, 0.001f);
		GameMode->SetHealthOrbDropChanceOverride(-1.f);
		RestoreWorldSpeed();
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// Extra Jump: JumpMaxCount sync, consistent air jumps, coyote / slide-hop / dash, landing reset
// ---------------------------------------------------------------------------

namespace GSTests
{
	/** Enqueue: let Frames frames pass. */
	void WaitFrames(FAutomationTestBase* Test, int32 Frames)
	{
		TSharedRef<int32> Left = MakeShared<int32>(Frames);
		WaitUntil(Test, FString::Printf(TEXT("%d frames"), Frames), [Left]() { return --(*Left) < 0; });
	}

	/** Enqueue: press jump, release it on the next frame (like a key tap). */
	void TapJump(FAutomationTestBase* Test)
	{
		Step([]() { GetPlayer()->Jump(); });
		WaitFrames(Test, 1);
		Step([]() { GetPlayer()->StopJumping(); });
	}

	bool IsFalling()
	{
		const AGSCharacter* Player = GetPlayer();
		return Player && Player->GetCharacterMovement()->IsFalling();
	}

	/** Enqueue: wait until the player stands on the ground again with its jumps reset. */
	void WaitLanded(FAutomationTestBase* Test)
	{
		WaitUntil(Test, TEXT("player to land"), []()
		{
			const AGSCharacter* Player = GetPlayer();
			return Player && Player->GetCharacterMovement()->IsMovingOnGround() && Player->JumpCurrentCount == 0;
		});
	}

	/** Enqueue: teleport the player Height cm up (like walking off a ledge) and wait until it is falling. */
	void LiftPlayer(FAutomationTestBase* Test, float Height, TSharedRef<double> FallStart)
	{
		Step([Height]() { GetPlayer()->SetActorLocation(GetPlayer()->GetActorLocation() + FVector(0.f, 0.f, Height), false, nullptr, ETeleportType::TeleportPhysics); });
		WaitUntil(Test, TEXT("player to start falling"), [FallStart]()
		{
			if (IsFalling())
			{
				*FallStart = GetPIEWorld()->GetTimeSeconds();
				return true;
			}
			return false;
		});
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSExtraJumpTest, "BanditBaller.Upgrades.ExtraJump", GSTests::TestFlags)
bool FGSExtraJumpTest::RunTest(const FString& Parameters)
{
	BeginPIE(this);

	struct FState
	{
		float AirJumpZ = 0.f;
		float JumpZ = 0.f;
		float Coyote = 0.f;
		int32 FeedbackBefore = 0;
	};
	TSharedRef<FState> S = MakeShared<FState>();
	TSharedRef<double> FallStart = MakeShared<double>(0.0);

	// Data, defaults, and timing that doesn't depend on the editor being in front. Jumps, falls and dashes run in game
	// time, 3x faster (each step stays shorter than a 60 fps frame; the 0.12 s coyote window still spans several).
	Step([this, S]()
	{
		SpeedUpWorld(3.f);
		GetGameMode()->SetRoundTimerPaused(true); // stay in PreRound: no enemies

		const UGSUpgradeData* Upgrade = UGSDebugLibrary::FindUpgradeData(TEXT("ExtraJump"));
		if (TestNotNull(TEXT("DA_Upgrade_ExtraJump exists"), Upgrade))
		{
			TestTrue(TEXT("Extra Jump is an Ability"), Upgrade->Category == EGSUpgradeCategory::Ability);
			TestTrue(TEXT("Extra Jump effect is an upgrade effect"), Upgrade->Effect && Upgrade->Effect->IsChildOf(UGSUpgradeEffect::StaticClass()));
			const FString Description = Upgrade->FormatValueText(Upgrade->BaseValue).ToString(); // a Common pick's card line
			TestTrue(FString::Printf(TEXT("Description '%s' shows +1"), *Description), Description.Contains(TEXT("+1")));
		}

		const AGSCharacter* Player = GetPlayer();
		const UGSMovementSettings* Settings = Player->GetMovementSettings();
		if (TestNotNull(TEXT("Movement settings"), Settings))
		{
			S->AirJumpZ = Settings->AirJumpZVelocity;
			S->JumpZ = Settings->JumpZVelocity;
			S->Coyote = Settings->CoyoteTime;
		}
		TestEqual(TEXT("ExtraJumps starts at 0"), GetAttr(UGSAttributeSet::GetExtraJumpsAttribute()), 0.f, 0.001f);
		TestEqual(TEXT("JumpMaxCount starts at 1"), Player->JumpMaxCount, 1);
		S->FeedbackBefore = Player->GetAirJumpFeedbackCount();
	});

	// Without the upgrade there is no air jump.
	TapJump(this);
	WaitUntil(this, TEXT("ground jump"), []() { return IsFalling() && GetPlayer()->JumpCurrentCount == 1; });
	TapJump(this);
	WaitFrames(this, 5);
	Step([this]() { TestEqual(TEXT("No air jump without the upgrade"), GetPlayer()->GetAirJumpsSinceLanded(), 0); });
	WaitLanded(this);

	// Three stacks: JumpMaxCount 4.
	Step([this]()
	{
		for (int32 i = 0; i < 3; ++i)
		{
			UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("ExtraJump") });
		}
		TestEqual(TEXT("ExtraJumps = 3"), GetAttr(UGSAttributeSet::GetExtraJumpsAttribute()), 3.f, 0.001f);
		TestEqual(TEXT("JumpMaxCount = 1 + 3"), GetPlayer()->JumpMaxCount, 4);
		TestEqual(TEXT("Stacks tracked"), GetPlayerUpgrades()->GetStacks(UGSDebugLibrary::FindUpgradeData(TEXT("ExtraJump"))), 3);
	});

	// Ground jump, then three air jumps: one while still rising, two while falling ever faster. Each sets the same Z.
	TapJump(this);
	WaitUntil(this, TEXT("rising after the ground jump"), [S]() { return IsFalling() && GetPlayer()->JumpCurrentCount == 1 && GetPlayer()->GetVelocity().Z < S->JumpZ * 0.6f; });
	TapJump(this);
	WaitUntil(this, TEXT("air jump 1 (rising)"), []() { return GetPlayer()->GetAirJumpsSinceLanded() == 1; });
	Step([this, S]() { TestEqual(TEXT("Air jump 1 sets AirJumpZVelocity"), GetPlayer()->GetLastAirJumpZVelocity(), S->AirJumpZ, 0.5f); });
	WaitUntil(this, TEXT("falling after air jump 1"), []() { return GetPlayer()->GetVelocity().Z < -300.f; });
	TapJump(this);
	WaitUntil(this, TEXT("air jump 2 (falling)"), []() { return GetPlayer()->GetAirJumpsSinceLanded() == 2; });
	Step([this, S]() { TestEqual(TEXT("Air jump 2 sets the same Z"), GetPlayer()->GetLastAirJumpZVelocity(), S->AirJumpZ, 0.5f); });
	WaitUntil(this, TEXT("falling fast after air jump 2"), []() { return GetPlayer()->GetVelocity().Z < -700.f; });
	TapJump(this);
	WaitUntil(this, TEXT("air jump 3 (falling fast)"), []() { return GetPlayer()->GetAirJumpsSinceLanded() == 3; });
	Step([this, S]() { TestEqual(TEXT("Air jump 3 sets the same Z"), GetPlayer()->GetLastAirJumpZVelocity(), S->AirJumpZ, 0.5f); });
	TapJump(this);
	WaitFrames(this, 5);
	Step([this, S]()
	{
		TestEqual(TEXT("A 4th air jump is refused"), GetPlayer()->GetAirJumpsSinceLanded(), 3);
		TestEqual(TEXT("JumpCurrentCount at the max"), GetPlayer()->JumpCurrentCount, 4);
		TestEqual(TEXT("One puff/sound per air jump"), GetPlayer()->GetAirJumpFeedbackCount() - S->FeedbackBefore, 3);
	});
	WaitLanded(this);
	Step([this]() { TestEqual(TEXT("Landing resets air jumps"), GetPlayer()->GetAirJumpsSinceLanded(), 0); });

	// Coyote time: walking off a ledge and jumping right away is still the ground jump; air jumps remain.
	LiftPlayer(this, 300.f, FallStart);
	TapJump(this);
	WaitUntil(this, TEXT("coyote jump"), []() { return GetPlayer()->JumpCurrentCount >= 1 && GetPlayer()->GetVelocity().Z > 0.f; });
	Step([this, S, FallStart]()
	{
		AddInfo(FString::Printf(TEXT("Coyote jump %.3f s after leaving the ground (window %.2f s)"), GetPIEWorld()->GetTimeSeconds() - *FallStart, S->Coyote));
		TestEqual(TEXT("Coyote jump counts as the ground jump"), GetPlayer()->JumpCurrentCount, 1);
		TestEqual(TEXT("Coyote jump is not an air jump"), GetPlayer()->GetAirJumpsSinceLanded(), 0);
	});
	TapJump(this);
	WaitUntil(this, TEXT("air jump after the coyote jump"), []() { return GetPlayer()->GetAirJumpsSinceLanded() == 1; });
	WaitLanded(this);

	// Past the coyote window the first press is an air jump.
	LiftPlayer(this, 600.f, FallStart);
	WaitUntil(this, TEXT("coyote window to pass"), [S, FallStart]() { return GetPIEWorld()->GetTimeSeconds() - *FallStart > S->Coyote + 0.05f; });
	TapJump(this);
	WaitUntil(this, TEXT("air jump after walking off"), []() { return GetPlayer()->GetAirJumpsSinceLanded() == 1; });
	Step([this, S]()
	{
		TestEqual(TEXT("Late jump after walking off uses an air jump"), GetPlayer()->JumpCurrentCount, 2);
		TestEqual(TEXT("Late jump sets AirJumpZVelocity"), GetPlayer()->GetLastAirJumpZVelocity(), S->AirJumpZ, 0.5f);
	});
	WaitLanded(this);

	// Slide-hop keeps the slide speed, then air jumps work as usual.
	Step([this]()
	{
		const UGSSlideSettings* Slide = LoadObject<UGSSlideSettings>(nullptr, TEXT("/Game/BanditBaller/Data/DA_SlideSettings.DA_SlideSettings"));
		if (TestNotNull(TEXT("DA_SlideSettings"), Slide))
		{
			GetPlayer()->StartSlide(*Slide);
		}
		TestTrue(TEXT("Sliding"), GetPlayer()->IsSliding());
	});
	WaitFrames(this, 3);
	TapJump(this);
	WaitUntil(this, TEXT("slide-hop"), []() { return IsFalling() && GetPlayer()->JumpCurrentCount == 1; });
	Step([this]()
	{
		TestFalse(TEXT("Slide-hop ends the slide"), GetPlayer()->IsSliding());
		AddInfo(FString::Printf(TEXT("Slide-hop horizontal speed %.0f"), GetPlayer()->GetVelocity().Size2D()));
		TestTrue(TEXT("Slide-hop keeps the slide speed"), GetPlayer()->GetVelocity().Size2D() > 300.f);
	});
	WaitFrames(this, 5);
	TapJump(this);
	WaitUntil(this, TEXT("air jump after the slide-hop"), []() { return GetPlayer()->GetAirJumpsSinceLanded() == 1; });
	Step([this, S]() { TestEqual(TEXT("Air jump after slide-hop sets AirJumpZVelocity"), GetPlayer()->GetLastAirJumpZVelocity(), S->AirJumpZ, 0.5f); });
	WaitLanded(this);

	// Jump during an air dash: queued, then the air jump happens when the dash ends.
	TSharedRef<const UGSDashSettings*> Dash = MakeShared<const UGSDashSettings*>(nullptr);
	LiftPlayer(this, 400.f, FallStart);
	WaitUntil(this, TEXT("coyote window to pass"), [S, FallStart]() { return GetPIEWorld()->GetTimeSeconds() - *FallStart > S->Coyote + 0.05f; });
	Step([this, Dash]()
	{
		*Dash = LoadObject<UGSDashSettings>(nullptr, TEXT("/Game/BanditBaller/Data/DA_DashSettings.DA_DashSettings"));
		if (!TestNotNull(TEXT("DA_DashSettings"), *Dash))
		{
			return;
		}
		AGSCharacter* Player = GetPlayer();
		Player->StartDash(Player->GetActorForwardVector(), **Dash);
		TestTrue(TEXT("Dashing"), Player->IsDashing());
		Player->Jump();
		TestTrue(TEXT("Jump during the dash is queued"), Player->IsJumpQueuedAfterDash());
		TestEqual(TEXT("No jump spent during the dash"), Player->GetAirJumpsSinceLanded(), 0);
	});
	WaitUntil(this, TEXT("dash to end and the queued air jump to happen"), []() { return !GetPlayer()->IsDashing() && GetPlayer()->GetAirJumpsSinceLanded() == 1; });
	Step([this, S]()
	{
		GetPlayer()->StopJumping();
		TestFalse(TEXT("Queue cleared"), GetPlayer()->IsJumpQueuedAfterDash());
		TestEqual(TEXT("Air jump after the dash sets AirJumpZVelocity"), GetPlayer()->GetLastAirJumpZVelocity(), S->AirJumpZ, 0.5f);
	});
	WaitLanded(this);

	// Jump during a ground dash: the ground jump happens when the dash ends.
	Step([this, Dash]()
	{
		AGSCharacter* Player = GetPlayer();
		if (*Dash)
		{
			Player->StartDash(Player->GetActorForwardVector(), **Dash);
		}
		Player->Jump();
		TestTrue(TEXT("Ground dash: jump queued"), Player->IsJumpQueuedAfterDash());
	});
	WaitUntil(this, TEXT("ground jump after the dash"), []() { return !GetPlayer()->IsDashing() && IsFalling() && GetPlayer()->JumpCurrentCount == 1; });
	Step([this]()
	{
		GetPlayer()->StopJumping();
		TestEqual(TEXT("Ground dash jump is the ground jump"), GetPlayer()->GetAirJumpsSinceLanded(), 0);
	});
	WaitLanded(this);

	// No cap: many more stacks keep JumpMaxCount = 1 + stacks.
	Step([this]()
	{
		const UGSUpgradeData* Upgrade = UGSDebugLibrary::FindUpgradeData(TEXT("ExtraJump"));
		const int32 Before = GetPlayerUpgrades()->GetStacks(Upgrade);
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("ExtraJump"), TEXT("25") });
		const int32 Stacks = GetPlayerUpgrades()->GetStacks(Upgrade);
		TestEqual(TEXT("No cap: 25 more stacks granted"), Stacks, Before + 25);
		TestEqual(TEXT("No cap: ExtraJumps = stacks"), GetAttr(UGSAttributeSet::GetExtraJumpsAttribute()), static_cast<float>(Stacks), 0.001f);
		TestEqual(TEXT("No cap: JumpMaxCount = 1 + stacks"), GetPlayer()->JumpMaxCount, 1 + Stacks);
	});

	// A new run removes the extra jumps.
	Step([this, S]()
	{
		GetGameMode()->RestartRunWithSeed(5150);
		TestEqual(TEXT("New run: ExtraJumps 0"), GetAttr(UGSAttributeSet::GetExtraJumpsAttribute()), 0.f, 0.001f);
		TestEqual(TEXT("New run: JumpMaxCount 1"), GetPlayer()->JumpMaxCount, 1);
		RestoreWorldSpeed();
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// Dash Charge: ExtraDashCharges -> GA_Dash max charges, one charge to start, recharge one after another, HUD icon
// ---------------------------------------------------------------------------

namespace GSTests
{
	const UGSUpgradeData* GetDashChargeUpgrade()
	{
		return UGSDebugLibrary::FindUpgradeData(TEXT("DashCharge"));
	}

	const UGSGameplayAbility_Dash* GetPlayerDash()
	{
		return UGSGameplayAbility_Dash::FindGrantedDash(GetPlayerASC());
	}

	int32 GetDashMaxCharges()
	{
		const UGSGameplayAbility_Dash* Dash = GetPlayerDash();
		const UGSAbilitySystemComponent* ASC = GetPlayerASC();
		return Dash && ASC ? Dash->GetMaxCharges(ASC->AbilityActorInfo.Get()) : -1;
	}

	int32 GetDashChargesReady()
	{
		const UGSGameplayAbility_Dash* Dash = GetPlayerDash();
		const UGSAbilitySystemComponent* ASC = GetPlayerASC();
		return Dash && ASC ? Dash->GetAvailableCharges(ASC->AbilityActorInfo.Get()) : -1;
	}

	bool IsDashActive()
	{
		const UGSAbilitySystemComponent* ASC = GetPlayerASC();
		return ASC && ASC->HasMatchingGameplayTag(GSGameplayTags::State_Dashing);
	}

	/** Press and release the dash input (the real GA_Dash path, with charges). Returns whether a dash started. */
	bool TapDash()
	{
		UGSAbilitySystemComponent* ASC = GetPlayerASC();
		if (!ASC || IsDashActive())
		{
			return false;
		}
		ASC->AbilityInputTagPressed(GSGameplayTags::Ability_Dash);
		ASC->AbilityInputTagReleased(GSGameplayTags::Ability_Dash);
		return IsDashActive();
	}

	/** The HUD's dash icon: the WBP_AbilityIcon whose AbilityTag is Ability.Dash. */
	const UGSAbilityIconWidget* GetDashIcon()
	{
		const UGSHUDWidget* HUD = GetHUD();
		if (!HUD || !HUD->WidgetTree)
		{
			return nullptr;
		}
		const UGSAbilityIconWidget* Found = nullptr;
		HUD->WidgetTree->ForEachWidget([&Found](UWidget* Widget)
		{
			const UGSAbilityIconWidget* Icon = Cast<UGSAbilityIconWidget>(Widget);
			if (!Found && Icon && Icon->GetAbilityTag() == GSGameplayTags::Ability_Dash)
			{
				Found = Icon;
			}
		});
		return Found;
	}

	FString GetDashIconStatus()
	{
		const UGSAbilityIconWidget* Icon = GetDashIcon();
		return Icon ? Icon->GetStatusString() : FString(TEXT("<no dash icon>"));
	}

	/** Prompt 61d: the dash icon is hidden (fully transparent) while the player has no dash charge at all. */
	bool IsDashIconShown()
	{
		const UGSAbilityIconWidget* Icon = GetDashIcon();
		return Icon && Icon->IsIconShown() && Icon->GetRenderOpacity() > 0.f;
	}

	/**
	 * Prompt 61d: the dash is earned. Tests that use the real dash input give the player a dash charge first (one Common
	 * Dash Charge pick); before the pick they check the player had none.
	 */
	void GrantFirstDashCharge(FAutomationTestBase* Test)
	{
		Test->TestEqual(TEXT("No dash charge before the pick (the dash is earned)"), GetDashMaxCharges(), 0);
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("DashCharge") });
		Test->TestEqual(TEXT("One Dash Charge pick: one dash charge"), GetDashMaxCharges(), 1);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSDashChargeTest, "BanditBaller.Upgrades.DashCharge", GSTests::TestFlags)
bool FGSDashChargeTest::RunTest(const FString& Parameters)
{
	BeginPIE(this);

	struct FState
	{
		double RechargeTime = 0.0;
		double FirstDashTime = 0.0;
		double FirstChargeBack = 0.0;
		double SecondChargeBack = 0.0;
		int32 Failures = 0;
		bool bFailureHadTags = false;
		FDelegateHandle FailedHandle;
	};
	TSharedRef<FState> S = MakeShared<FState>();

	// Data and the start with no dash (Prompt 61d: the dash is earned). Dashes and recharges run in game time, 4x faster.
	Step([this, S]()
	{
		SpeedUpWorld(4.f);
		GetGameMode()->SetRoundTimerPaused(true); // stay in PreRound: no enemies

		const UGSGameplayAbility_Dash* Dash = GetPlayerDash();
		if (!TestNotNull(TEXT("GA_Dash granted"), Dash) || !TestNotNull(TEXT("GA_Dash settings"), Dash->GetSettings()))
		{
			return;
		}
		TestEqual(TEXT("DA_DashSettings: the player starts with 0 charges (the dash is earned)"), Dash->GetSettings()->MaxCharges, 0);
		S->RechargeTime = Dash->GetSettings()->RechargeTime;
		TestEqual(TEXT("Recharge time 3 s"), S->RechargeTime, 3.0, 0.0001);

		const UGSUpgradeData* Upgrade = GetDashChargeUpgrade();
		if (TestNotNull(TEXT("DA_Upgrade_DashCharge exists"), Upgrade))
		{
			TestTrue(TEXT("Dash Charge is an Ability"), Upgrade->Category == EGSUpgradeCategory::Ability);
			TestTrue(TEXT("Dash Charge effect is GE_Upgrade_DashCharge"), Upgrade->Effect && Upgrade->Effect->IsChildOf(UGSUpgradeEffect_DashCharge::StaticClass()));
			const FString Description = Upgrade->FormatValueText(Upgrade->BaseValue).ToString(); // a Common pick's card line
			TestTrue(FString::Printf(TEXT("Description '%s' shows +1"), *Description), Description.Contains(TEXT("+1")));
			const UGSUpgradePool* Pool = GetGameMode()->GetUpgradePool();
			TestTrue(TEXT("Dash Charge is in DA_UpgradePool"), Pool && Pool->Upgrades.Contains(Upgrade));

			// The card text by picks owned (the Floating Gun's per-owned-picks text): with none it unlocks the dash, after
			// that it reads as before (the Description).
			TestEqual(TEXT("Two card texts: before and after the dash is unlocked"), Upgrade->DescriptionsByOwnedStacks.Num(), 2);
			const FString Unlock = Upgrade->GetFormattedDescription(0).ToString();
			TestTrue(FString::Printf(TEXT("No dash yet: the card unlocks the dash ('%s')"), *Unlock),
				Unlock.Contains(TEXT("unlock"), ESearchCase::IgnoreCase) && Unlock.Contains(TEXT("dash"), ESearchCase::IgnoreCase));
			const FString Usual = Upgrade->GetFormattedDescription(1).ToString();
			TestEqual(TEXT("One owned: the card reads as before (the Description)"), Usual, Upgrade->Description.ToString());
			TestEqual(TEXT("Five owned: the same"), Upgrade->GetFormattedDescription(5).ToString(), Usual);
			TestFalse(TEXT("The unlock text isn't the usual one"), Unlock == Usual);
		}

		TestEqual(TEXT("ExtraDashCharges starts at 0"), GetAttr(UGSAttributeSet::GetExtraDashChargesAttribute()), 0.f, 0.001f);
		TestEqual(TEXT("0 max charges"), GetDashMaxCharges(), 0);
		TestEqual(TEXT("0 charges ready"), GetDashChargesReady(), 0);

		// Watch for activation failures reported with tags (a cooldown failure would carry the cooldown tag).
		S->FailedHandle = GetPlayerASC()->AbilityFailedCallbacks.AddLambda([S](const UGameplayAbility*, const FGameplayTagContainer& Tags)
		{
			++S->Failures;
			S->bFailureHadTags |= !Tags.IsEmpty();
		});
	});
	WaitFrames(this, 2);
	Step([this, S]()
	{
		TestFalse(TEXT("No dash: the dash icon is hidden"), IsDashIconShown());

		// The dash input does nothing: no dash, no i-frames, no move, no cooldown, nothing reported but a plain refusal.
		const FVector Before = GetPlayer()->GetActorLocation();
		TestFalse(TEXT("No dash: the dash input does nothing"), TapDash());
		TestFalse(TEXT("No dash: not dashing"), GetPlayer()->IsDashing());
		TestFalse(TEXT("No dash: no i-frames"), GetPlayerASC()->HasMatchingGameplayTag(GSGameplayTags::State_Invulnerable));
		TestEqual(TEXT("No dash: no charge used (still 0 of 0)"), GetDashChargesReady(), 0);
		TestTrue(TEXT("No dash: the player didn't move"), FVector::Dist2D(Before, GetPlayer()->GetActorLocation()) < 1.f);
		TestFalse(TEXT("No dash: the refusal carries no cooldown or failure tags"), S->bFailureHadTags);
	});
	WaitFrames(this, 2);
	Step([this, S]()
	{
		TestFalse(TEXT("No dash: still not dashing a moment later"), IsDashActive());
		TestFalse(TEXT("No dash: the icon is still hidden"), IsDashIconShown());
		GetPlayerASC()->AbilityFailedCallbacks.Remove(S->FailedHandle);

		// The first Common pick gives the first charge.
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("DashCharge") });
		TestEqual(TEXT("First pick: ExtraDashCharges 1"), GetAttr(UGSAttributeSet::GetExtraDashChargesAttribute()), 1.f, 0.001f);
		TestEqual(TEXT("First pick: 1 max charge"), GetDashMaxCharges(), 1);
		TestEqual(TEXT("First pick: 1 charge ready"), GetDashChargesReady(), 1);
		TestEqual(TEXT("First pick: 1 stack"), GetPlayerUpgrades()->GetStacks(GetDashChargeUpgrade()), 1);
	});
	WaitFrames(this, 2);
	Step([this]()
	{
		TestTrue(TEXT("One charge: the icon is shown"), IsDashIconShown());
		TestEqual(TEXT("One charge: the icon shows READY"), GetDashIconStatus(), FString(TEXT("READY")));
	});

	// One dash uses the only charge; a second press during the recharge is refused.
	Step([this, S]()
	{
		TestTrue(TEXT("Dash 1 starts"), TapDash());
		S->FirstDashTime = GetPIEWorld()->GetTimeSeconds();
		TestEqual(TEXT("No charge left after dash 1"), GetDashChargesReady(), 0);
	});
	WaitUntil(this, TEXT("dash 1 to end"), []() { return !IsDashActive(); });
	Step([this, S]()
	{
		TestTrue(TEXT("Still inside the recharge"), GetPIEWorld()->GetTimeSeconds() - S->FirstDashTime < S->RechargeTime);
		TestFalse(TEXT("A second dash within the recharge is refused"), TapDash());
		TestEqual(TEXT("The refused dash used nothing"), GetDashChargesReady(), 0);
	});
	WaitFrames(this, 2);
	Step([this]()
	{
		const FString Status = GetDashIconStatus();
		TestTrue(FString::Printf(TEXT("One charge recharging: the icon shows the countdown, no count ('%s')"), *Status),
			Status.EndsWith(TEXT("s"), ESearchCase::CaseSensitive) && !Status.Contains(TEXT("/")));
	});

	// A pick during the recharge adds a charge at once: it is ready right away, and the icon switches to the count.
	Step([this]()
	{
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("DashCharge") });
		TestEqual(TEXT("ExtraDashCharges = 2"), GetAttr(UGSAttributeSet::GetExtraDashChargesAttribute()), 2.f, 0.001f);
		TestEqual(TEXT("Max charges = 0 + 2 at once"), GetDashMaxCharges(), 2);
		TestEqual(TEXT("The new charge is ready at once"), GetDashChargesReady(), 1);
		TestEqual(TEXT("Stacks tracked"), GetPlayerUpgrades()->GetStacks(GetDashChargeUpgrade()), 2);
	});
	WaitFrames(this, 1);
	Step([this]()
	{
		const FString Status = GetDashIconStatus();
		TestTrue(FString::Printf(TEXT("A frame after the pick the icon shows 1/2 ('%s')"), *Status), Status.StartsWith(TEXT("1/2")));
		TestTrue(TEXT("Dash 2 starts with the new charge"), TapDash());
		TestEqual(TEXT("Both charges used"), GetDashChargesReady(), 0);
	});
	WaitUntil(this, TEXT("dash 2 to end"), []() { return !IsDashActive(); });

	// Recharge stays one after another: the first charge comes back one recharge after dash 1, the second one recharge
	// after that.
	WaitUntil(this, TEXT("first charge back"), [S]()
	{
		if (GetDashChargesReady() >= 1)
		{
			S->FirstChargeBack = GetPIEWorld()->GetTimeSeconds();
			return true;
		}
		return false;
	}, 10.0);
	Step([this]() { TestEqual(TEXT("Charges come back one at a time"), GetDashChargesReady(), 1); });
	WaitUntil(this, TEXT("second charge back"), [S]()
	{
		if (GetDashChargesReady() >= 2)
		{
			S->SecondChargeBack = GetPIEWorld()->GetTimeSeconds();
			return true;
		}
		return false;
	}, 10.0);
	Step([this, S]()
	{
		const double First = S->FirstChargeBack - S->FirstDashTime;
		const double Second = S->SecondChargeBack - S->FirstChargeBack;
		AddInfo(FString::Printf(TEXT("Charges back %.2f s after dash 1, then %.2f s later (recharge %.2f s, game time)"), First, Second, S->RechargeTime));
		TestEqual(TEXT("First charge back one recharge after dash 1"), First, S->RechargeTime, 0.25);
		TestEqual(TEXT("Second charge back one recharge after the first"), Second, S->RechargeTime, 0.25);
	});

	// gs.Upgrade.Grant DashCharge 2: 4 stacks, 4 charges, all ready. Four dashes in a row, the fifth refused.
	Step([this]()
	{
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("DashCharge"), TEXT("2") });
		TestEqual(TEXT("4 stacks"), GetPlayerUpgrades()->GetStacks(GetDashChargeUpgrade()), 4);
		TestEqual(TEXT("ExtraDashCharges = 4"), GetAttr(UGSAttributeSet::GetExtraDashChargesAttribute()), 4.f, 0.001f);
		TestEqual(TEXT("Max charges = 0 + 4"), GetDashMaxCharges(), 4);
		TestEqual(TEXT("All 4 ready"), GetDashChargesReady(), 4);
	});
	WaitFrames(this, 1);
	Step([this]() { TestEqual(TEXT("The icon shows 4/4"), GetDashIconStatus(), FString(TEXT("4/4"))); });
	for (int32 i = 0; i < 4; ++i)
	{
		Step([this, i]() { TestTrue(FString::Printf(TEXT("Dash %d of 4 starts"), i + 1), TapDash()); });
		WaitUntil(this, TEXT("dash to end"), []() { return !IsDashActive(); });
	}
	Step([this]()
	{
		TestEqual(TEXT("All 4 charges used"), GetDashChargesReady(), 0);
		TestFalse(TEXT("A 5th dash is refused"), TapDash());
	});
	WaitFrames(this, 1);
	Step([this]()
	{
		const FString Status = GetDashIconStatus();
		TestTrue(FString::Printf(TEXT("All used: the icon shows 0/4 and the countdown ('%s')"), *Status), Status.StartsWith(TEXT("0/4")));
	});

	// New run: the stacks are removed and the player has no dash again.
	Step([this]()
	{
		GetGameMode()->RestartRunWithSeed(5);
		TestEqual(TEXT("New run: ExtraDashCharges 0"), GetAttr(UGSAttributeSet::GetExtraDashChargesAttribute()), 0.f, 0.001f);
		TestEqual(TEXT("New run: 0 max charges"), GetDashMaxCharges(), 0);
		TestEqual(TEXT("New run: no Dash Charge stacks"), GetPlayerUpgrades()->GetStacks(GetDashChargeUpgrade()), 0);
	});
	// The four charges spent before the restart recharge one after another (up to 4 x 3 s); once they are back the new
	// run still has no dash.
	WaitWorldSeconds(this, 12.5);
	Step([this]()
	{
		TestEqual(TEXT("New run: still 0 max charges"), GetDashMaxCharges(), 0);
		TestFalse(TEXT("New run: the dash input does nothing"), TapDash());
		TestFalse(TEXT("New run: the dash icon is hidden"), IsDashIconShown());

		// An Epic first pick gives 2 charges.
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("DashCharge"), TEXT("Epic") });
		TestEqual(TEXT("Epic first pick: 2 max charges"), GetDashMaxCharges(), 2);
		TestEqual(TEXT("Epic first pick: both ready"), GetDashChargesReady(), 2);
		TestEqual(TEXT("Epic first pick: 1 pick"), GetPlayerUpgrades()->GetStacks(GetDashChargeUpgrade()), 1);
	});
	WaitFrames(this, 2);
	Step([this]()
	{
		TestTrue(TEXT("Epic first pick: the icon is shown"), IsDashIconShown());
		TestEqual(TEXT("Epic first pick: the icon shows 2/2"), GetDashIconStatus(), FString(TEXT("2/2")));
		TestTrue(TEXT("Epic first pick: it dashes"), TapDash());

		// A Legendary first pick gives 3.
		GetGameMode()->RestartRunWithSeed(6);
		TestEqual(TEXT("New run: 0 max charges again"), GetDashMaxCharges(), 0);
	});
	WaitUntil(this, TEXT("the Epic dash to end"), []() { return !IsDashActive(); });
	WaitWorldSeconds(this, 3.5);
	Step([this]()
	{
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("DashCharge"), TEXT("Legendary") });
		TestEqual(TEXT("Legendary first pick: 3 max charges"), GetDashMaxCharges(), 3);
		TestEqual(TEXT("Legendary first pick: all 3 ready"), GetDashChargesReady(), 3);
		RestoreWorldSpeed();
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// Upgrade offers: pool, roll rules, queue, choose, reroll, reset, simulator
// ---------------------------------------------------------------------------

namespace GSTests
{
	UGSUpgradePool* MakeTestPool(const TArray<UGSUpgradeData*>& Upgrades)
	{
		UGSUpgradePool* Pool = NewObject<UGSUpgradePool>(GetTransientPackage(), NAME_None, RF_Transient);
		for (UGSUpgradeData* Upgrade : Upgrades)
		{
			Pool->Upgrades.Add(Upgrade);
		}
		return Pool;
	}

	UGSUpgradeData* MakeTestUpgrade(const TCHAR* Name, EGSUpgradeCategory Category = EGSUpgradeCategory::StatBoost,
		bool bWholeUnits = false, bool bLegendaryAbility = false)
	{
		// Unique name: a fixed one would collide when the tests run again in the same editor session.
		UGSUpgradeData* Upgrade = NewObject<UGSUpgradeData>(GetTransientPackage(),
			MakeUniqueObjectName(GetTransientPackage(), UGSUpgradeData::StaticClass(), FName(Name)), RF_Transient);
		Upgrade->Effect = UGSUpgradeEffect_Damage::StaticClass();
		Upgrade->BaseValue = 0.1f;
		Upgrade->Category = Category;
		Upgrade->bWholeUnits = bWholeUnits;
		Upgrade->bLegendaryAbility = bLegendaryAbility;
		return Upgrade;
	}

	bool AllDifferent(const TArray<UGSUpgradeData*>& Offer)
	{
		return TSet<UGSUpgradeData*>(Offer).Num() == Offer.Num() && !Offer.Contains(nullptr);
	}

	bool AllDifferent(const TArray<FGSUpgradeChoice>& Offer)
	{
		TArray<UGSUpgradeData*> Upgrades;
		for (const FGSUpgradeChoice& Choice : Offer)
		{
			Upgrades.Add(Choice.Upgrade);
		}
		return AllDifferent(Upgrades);
	}

	bool OfferContains(const TArray<FGSUpgradeChoice>& Offer, const UGSUpgradeData* Upgrade)
	{
		return Offer.ContainsByPredicate([Upgrade](const FGSUpgradeChoice& C) { return C.Upgrade == Upgrade; });
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSUpgradeOffersTest, "BanditBaller.Upgrades.Offers", GSTests::TestFlags)
bool FGSUpgradeOffersTest::RunTest(const FString& Parameters)
{
	BeginPIE(this);

	struct FState
	{
		TArray<EGSUpgradeOfferChange> Changes;
		TArray<int32> Rerolls;
		float MaxHealthAtOpen = -1.f;
		float HealthAtOpen = -1.f;
		float BaseMaxHealth = 0.f;
		TArray<FGSUpgradeChoice> FirstOffer;
	};
	TSharedRef<FState> S = MakeShared<FState>();

	// Pool data and the pure roll rules.
	Step([this, S]()
	{
		GetGameMode()->SetRoundTimerPaused(true); // stay in PreRound: no kills, nothing else uses the run stream

		const UGSUpgradePool* Pool = GetGameMode()->GetUpgradePool();
		if (!TestNotNull(TEXT("UpgradePool set on the GameMode"), Pool))
		{
			return;
		}
		TestEqual(TEXT("Pool asset"), Pool->GetName(), FString(TEXT("DA_UpgradePool")));
		TestEqual(TEXT("Pool has the 21 upgrades"), Pool->Upgrades.Num(), 21);
		const float StatWeights[] = { 100.f, 20.f, 6.f, 1.f };
		const float AbilityWeights[] = { 100.f, 10.f, 3.f, 0.5f };
		for (const EGSUpgradeRarity Rarity : UGSUpgradePool::GetAllRarities())
		{
			const int32 R = static_cast<int32>(Rarity);
			const FString Name = UGSUpgradeData::GetRarityName(Rarity);
			TestEqual(FString::Printf(TEXT("Stat Boost %s weight"), *Name), Pool->GetRarityWeight(EGSUpgradeCategory::StatBoost, Rarity), StatWeights[R]);
			TestEqual(FString::Printf(TEXT("Weapon %s weight"), *Name), Pool->GetRarityWeight(EGSUpgradeCategory::Weapon, Rarity), StatWeights[R]);
			TestEqual(FString::Printf(TEXT("Ability %s weight"), *Name), Pool->GetRarityWeight(EGSUpgradeCategory::Ability, Rarity), AbilityWeights[R]);
		}
		TestEqual(TEXT("Legendary ability chance 0.8%"), Pool->LegendaryAbilityChance, 0.008f, 0.00001f);
		TestEqual(TEXT("3 choices per offer"), Pool->ChoicesPerOffer, 3);
		TestEqual(TEXT("3 rerolls per run"), Pool->RerollsPerRun, 3);
		TestEqual(TEXT("Four rarities"), UGSUpgradePool::GetAllRarities().Num(), 4);
		TestEqual(TEXT("Epic after Rare"), static_cast<int32>(EGSUpgradeRarity::Epic), 2);
		TestEqual(TEXT("Legendary last"), static_cast<int32>(EGSUpgradeRarity::Legendary), 3);

		const UGSUpgradeComponent* Upgrades = GetPlayerUpgrades();
		TestEqual(TEXT("Run starts with 3 rerolls"), Upgrades->GetRerollsLeft(), 3);
		TestFalse(TEXT("No offer at start"), Upgrades->HasOpenOffer());
		TestEqual(TEXT("Nothing queued at start"), Upgrades->GetQueuedOffers(), 0);

		auto NoStacks = [](const UGSUpgradeData*) { return 0; };

		// Real pool, 30,000 offers (90,000 cards): always 3 different upgrades; Legendary ability cards at the 0.8% chance
		// (always "Legendary"); the other cards spread evenly over the 14 upgrades (AppearanceWeight 1 each) with their
		// category's rarity split; a whole-unit upgrade never comes up Rare (its Rare roll counts as Common).
		FRandomStream Stream(7);
		constexpr int32 NumOffers = 30000;
		bool bAllFull = true, bAllDifferent = true, bLegendaryCardsLegendary = true, bWholeNeverRare = true;
		int32 Cards = 0, LegendaryCards = 0, NormalCards = 0;
		TMap<const UGSUpgradeData*, int32> PerUpgrade;
		// [kind][rarity]: 0 stat boosts, 1 abilities (not whole units: Powder Keg), 2 whole-unit abilities, 3 weapons
		int32 Split[4][4] = {};
		for (int32 i = 0; i < NumOffers; ++i)
		{
			const TArray<FGSUpgradeChoice> Offer = Pool->RollOffer(Stream, NoStacks);
			bAllFull &= Offer.Num() == 3;
			bAllDifferent &= AllDifferent(Offer);
			for (const FGSUpgradeChoice& Choice : Offer)
			{
				++Cards;
				if (Choice.Upgrade->bLegendaryAbility)
				{
					++LegendaryCards;
					bLegendaryCardsLegendary &= Choice.Rarity == EGSUpgradeRarity::Legendary;
					continue;
				}
				++NormalCards;
				++PerUpgrade.FindOrAdd(Choice.Upgrade);
				bWholeNeverRare &= !(Choice.Upgrade->bWholeUnits && Choice.Rarity == EGSUpgradeRarity::Rare);
				const int32 Kind = Choice.Upgrade->Category == EGSUpgradeCategory::StatBoost ? 0
					: Choice.Upgrade->Category == EGSUpgradeCategory::Weapon ? 3 : (Choice.Upgrade->bWholeUnits ? 2 : 1);
				++Split[Kind][static_cast<int32>(Choice.Rarity)];
			}
		}
		TestTrue(TEXT("Every offer has 3 choices"), bAllFull);
		TestTrue(TEXT("Choices in an offer are different"), bAllDifferent);
		TestTrue(TEXT("Legendary ability cards are Legendary"), bLegendaryCardsLegendary);
		TestTrue(TEXT("A whole-unit upgrade is never Rare"), bWholeNeverRare);
		const double LegendaryShare = static_cast<double>(LegendaryCards) / Cards;
		AddInfo(FString::Printf(TEXT("Legendary ability cards: %d of %d (%.3f%%, chance 0.8%% per card)"), LegendaryCards, Cards, 100.0 * LegendaryShare));
		TestTrue(TEXT("Legendary ability cards at about 0.8% of cards"), FMath::Abs(LegendaryShare - 0.008) < 0.0015);
		bool bEven = PerUpgrade.Num() == 20;
		for (const TPair<const UGSUpgradeData*, int32>& Entry : PerUpgrade)
		{
			bEven &= FMath::Abs(static_cast<double>(Entry.Value) / NormalCards - 1.0 / 20.0) < 0.01;
		}
		TestTrue(TEXT("The 20 other upgrades come up evenly (AppearanceWeight 1 each)"), bEven);
		auto Share = [&Split](int32 Kind, EGSUpgradeRarity Rarity)
		{
			const int32 Total = Split[Kind][0] + Split[Kind][1] + Split[Kind][2] + Split[Kind][3];
			return Total > 0 ? static_cast<double>(Split[Kind][static_cast<int32>(Rarity)]) / Total : 0.0;
		};
		const TCHAR* KindNames[] = { TEXT("Stat Boost"), TEXT("Ability (Powder Keg)"), TEXT("Whole-unit ability"), TEXT("Weapon") };
		for (int32 Kind = 0; Kind < 4; ++Kind)
		{
			AddInfo(FString::Printf(TEXT("%s cards: Common %.2f%%, Rare %.2f%%, Epic %.2f%%, Legendary %.2f%%"), KindNames[Kind],
				100.0 * Share(Kind, EGSUpgradeRarity::Common), 100.0 * Share(Kind, EGSUpgradeRarity::Rare),
				100.0 * Share(Kind, EGSUpgradeRarity::Epic), 100.0 * Share(Kind, EGSUpgradeRarity::Legendary)));
		}
		// Expected: 100 / 20 / 6 / 1 of 127; 100 / 10 / 3 / 0.5 of 113.5; whole units (100 + 10) / 0 / 3 / 0.5 of 113.5.
		TestTrue(TEXT("Stat Boost Rare 15.7%"), FMath::Abs(Share(0, EGSUpgradeRarity::Rare) - 20.0 / 127.0) < 0.01);
		TestTrue(TEXT("Stat Boost Epic 4.7%"), FMath::Abs(Share(0, EGSUpgradeRarity::Epic) - 6.0 / 127.0) < 0.006);
		TestTrue(TEXT("Stat Boost Legendary 0.8%"), FMath::Abs(Share(0, EGSUpgradeRarity::Legendary) - 1.0 / 127.0) < 0.003);
		TestTrue(TEXT("Ability Rare 8.8%"), FMath::Abs(Share(1, EGSUpgradeRarity::Rare) - 10.0 / 113.5) < 0.02);
		TestTrue(TEXT("Whole-unit ability Common 96.9% (Rare counts as Common)"), FMath::Abs(Share(2, EGSUpgradeRarity::Common) - 110.0 / 113.5) < 0.006);
		TestTrue(TEXT("Whole-unit ability Epic 2.6%"), FMath::Abs(Share(2, EGSUpgradeRarity::Epic) - 3.0 / 113.5) < 0.005);
		TestTrue(TEXT("Weapon Rare 15.7%"), FMath::Abs(Share(3, EGSUpgradeRarity::Rare) - 20.0 / 127.0) < 0.02);

		// Same seed -> same offers (upgrades and rarities).
		FRandomStream A(99), B(99);
		bool bSame = true;
		for (int32 i = 0; i < 20; ++i)
		{
			bSame &= Pool->RollOffer(A, NoStacks) == Pool->RollOffer(B, NoStacks);
		}
		TestTrue(TEXT("Same seed rolls the same offers"), bSame);

		// Fewer upgrades than choices: offer what's left.
		UGSUpgradePool* Small = MakeTestPool({ MakeTestUpgrade(TEXT("TestUp_A")), MakeTestUpgrade(TEXT("TestUp_B")) });
		const TArray<FGSUpgradeChoice> SmallOffer = Small->RollOffer(Stream, NoStacks);
		TestEqual(TEXT("Two upgrades -> offer of 2"), SmallOffer.Num(), 2);
		TestTrue(TEXT("Small offer different"), AllDifferent(SmallOffer));

		// A Legendary ability: at chance 1 the first card is one, the next cards fall back (it is already in the offer);
		// at chance 0 it only comes up when nothing else is left.
		UGSUpgradeData* TestLegendary = MakeTestUpgrade(TEXT("TestUp_Legendary"), EGSUpgradeCategory::Ability, false, true);
		UGSUpgradePool* WithLegendary = MakeTestPool({ TestLegendary, MakeTestUpgrade(TEXT("TestUp_F")), MakeTestUpgrade(TEXT("TestUp_G")), MakeTestUpgrade(TEXT("TestUp_H")) });
		WithLegendary->LegendaryAbilityChance = 1.f;
		const TArray<FGSUpgradeChoice> Forced = WithLegendary->RollOffer(Stream, NoStacks);
		TestTrue(TEXT("Chance 1: the first card is the Legendary ability, Legendary"), Forced.Num() == 3 && Forced[0].Upgrade == TestLegendary && Forced[0].Rarity == EGSUpgradeRarity::Legendary);
		TestTrue(TEXT("Chance 1: it is on one card only"), Forced.Num() == 3 && Forced[1].Upgrade != TestLegendary && Forced[2].Upgrade != TestLegendary);
		WithLegendary->LegendaryAbilityChance = 0.f;
		bool bLegendaryNever = true;
		for (int32 i = 0; i < 200; ++i)
		{
			bLegendaryNever &= !OfferContains(WithLegendary->RollOffer(Stream, NoStacks), TestLegendary);
		}
		TestTrue(TEXT("Chance 0: never while three others are left"), bLegendaryNever);
		UGSUpgradePool* OnlyLegendary = MakeTestPool({ TestLegendary, MakeTestUpgrade(TEXT("TestUp_I")) });
		OnlyLegendary->LegendaryAbilityChance = 0.f;
		TestTrue(TEXT("Chance 0 but nothing else left: it fills the offer"), OfferContains(OnlyLegendary->RollOffer(Stream, NoStacks), TestLegendary));

		// The rarity roll: a pool that only rolls Rare gives Rare to a normal upgrade and Common to a whole-unit one.
		UGSUpgradeData* Fractional = MakeTestUpgrade(TEXT("TestUp_Fractional"));
		UGSUpgradeData* Whole = MakeTestUpgrade(TEXT("TestUp_Whole"), EGSUpgradeCategory::StatBoost, true);
		UGSUpgradePool* OnlyRare = MakeTestPool({ Fractional, Whole });
		OnlyRare->StatBoostRarityWeights = { { EGSUpgradeRarity::Rare, 1.f } };
		const TArray<FGSUpgradeChoice> RareOffer = OnlyRare->RollOffer(Stream, NoStacks);
		const FGSUpgradeChoice* FractionalCard = RareOffer.FindByPredicate([Fractional](const FGSUpgradeChoice& C) { return C.Upgrade == Fractional; });
		const FGSUpgradeChoice* WholeCard = RareOffer.FindByPredicate([Whole](const FGSUpgradeChoice& C) { return C.Upgrade == Whole; });
		TestTrue(TEXT("Only Rare rolls: a normal upgrade is Rare"), FractionalCard && FractionalCard->Rarity == EGSUpgradeRarity::Rare);
		TestTrue(TEXT("Only Rare rolls: a whole-unit upgrade is Common"), WholeCard && WholeCard->Rarity == EGSUpgradeRarity::Common);
		OnlyRare->AbilityRarityWeights = { { EGSUpgradeRarity::Epic, 1.f } };
		Fractional->Category = EGSUpgradeCategory::Ability;
		const TArray<FGSUpgradeChoice> AbilityOffer = OnlyRare->RollOffer(Stream, NoStacks);
		const FGSUpgradeChoice* AbilityCard = AbilityOffer.FindByPredicate([Fractional](const FGSUpgradeChoice& C) { return C.Upgrade == Fractional; });
		TestTrue(TEXT("Each category uses its own weights (Ability: only Epic)"), AbilityCard && AbilityCard->Rarity == EGSUpgradeRarity::Epic);

		// AppearanceWeight: 0 = never offered while others are left.
		UGSUpgradeData* Hidden = MakeTestUpgrade(TEXT("TestUp_Hidden"));
		Hidden->AppearanceWeight = 0.f;
		UGSUpgradePool* WithHidden = MakeTestPool({ Hidden, MakeTestUpgrade(TEXT("TestUp_J")), MakeTestUpgrade(TEXT("TestUp_K")), MakeTestUpgrade(TEXT("TestUp_L")) });
		bool bHiddenNever = true;
		for (int32 i = 0; i < 200; ++i)
		{
			bHiddenNever &= !OfferContains(WithHidden->RollOffer(Stream, NoStacks), Hidden);
		}
		TestTrue(TEXT("AppearanceWeight 0: never offered"), bHiddenNever);

		// No pick cap: an upgrade picked a thousand times is still offered; an empty pool offers nothing.
		UGSUpgradeData* Often = MakeTestUpgrade(TEXT("TestUp_Often"));
		UGSUpgradePool* WithOften = MakeTestPool({ Often, MakeTestUpgrade(TEXT("TestUp_C")),
			MakeTestUpgrade(TEXT("TestUp_D")), MakeTestUpgrade(TEXT("TestUp_E")) });
		bool bOftenSeen = false;
		for (int32 i = 0; i < 200; ++i)
		{
			const TArray<FGSUpgradeChoice> Offer = WithOften->RollOffer(Stream, [Often](const UGSUpgradeData* U) { return U == Often ? 1000 : 0; });
			bOftenSeen |= OfferContains(Offer, Often);
			bAllFull &= Offer.Num() == 3;
		}
		TestTrue(TEXT("No cap: an upgrade with 1000 picks is still offered"), bOftenSeen);
		TestTrue(TEXT("Offers stay full"), bAllFull);
		TestEqual(TEXT("Empty pool -> empty offer"), MakeTestPool({})->RollOffer(Stream, NoStacks).Num(), 0);

		// Listen to the events like the UI will.
		UGSUpgradeComponent* Mutable = GetPlayerUpgrades();
		Mutable->OnUpgradeOfferChangedNative.AddLambda([S](EGSUpgradeOfferChange Change)
		{
			S->Changes.Add(Change);
			if (Change == EGSUpgradeOfferChange::Opened && S->MaxHealthAtOpen < 0.f)
			{
				S->MaxHealthAtOpen = GetMaxHealth(GetPlayerASC());
				S->HealthAtOpen = GetHealth(GetPlayerASC());
			}
		});
		Mutable->OnRerollsLeftChangedNative.AddLambda([S](int32 Left) { S->Rerolls.Add(Left); });

		// Damage first, so the level-up heal has something to restore.
		S->BaseMaxHealth = GetMaxHealth(GetPlayerASC());
		ApplyDamage(GetPlayerASC(), 30.f);
	});

	// One level-up opens one offer, after the MaxHealth reward and heal.
	Step([this, S]()
	{
		GetGameMode()->AwardXP(GetPC()->GetPlayerState<AGSPlayerState>(), 100.f, /*bApplyXPGain*/ false);
		const UGSUpgradeComponent* Upgrades = GetPlayerUpgrades();
		TestTrue(TEXT("Level-up opened an offer"), Upgrades->HasOpenOffer());
		TestEqual(TEXT("3 choices"), Upgrades->GetCurrentChoices().Num(), 3);
		TestTrue(TEXT("Choices different"), AllDifferent(Upgrades->GetCurrentChoices()));
		TestTrue(TEXT("Opened event"), S->Changes.Num() == 1 && S->Changes[0] == EGSUpgradeOfferChange::Opened);
		TestEqual(TEXT("Offer opened after the MaxHealth reward"), S->MaxHealthAtOpen, S->BaseMaxHealth + 10.f, 0.01f);
		TestEqual(TEXT("Offer opened after the heal"), S->HealthAtOpen, S->MaxHealthAtOpen, 0.01f);

		// Two more level-ups at once queue two offers behind the open one.
		const UGSXPCurve* Curve = GetGameMode()->GetXPCurve();
		GetGameMode()->AwardXP(GetPC()->GetPlayerState<AGSPlayerState>(),
			static_cast<float>(Curve->GetXPToReachLevel(3) + Curve->GetXPToReachLevel(4)), false);
		TestEqual(TEXT("Two offers queued"), Upgrades->GetQueuedOffers(), 2);
		TestEqual(TEXT("The open offer didn't change"), S->Changes.Num(), 1);

		// Rerolls: 3, then refused.
		const TArray<UGSUpgradeData*> Before = Upgrades->GetCurrentChoices();
		for (int32 i = 0; i < 3; ++i)
		{
			TestTrue(FString::Printf(TEXT("Reroll %d"), i + 1), GetGameMode()->RerollUpgradeOffer(GetPC()->GetPlayerState<AGSPlayerState>()));
			TestEqual(TEXT("Rerolled offer has 3 choices"), Upgrades->GetCurrentChoices().Num(), 3);
		}
		TestEqual(TEXT("No rerolls left"), Upgrades->GetRerollsLeft(), 0);
		TestTrue(TEXT("Rerolls-left events 2, 1, 0"), S->Rerolls == TArray<int32>({ 2, 1, 0 }));
		TestEqual(TEXT("Three Rerolled events"), S->Changes.FilterByPredicate([](EGSUpgradeOfferChange C) { return C == EGSUpgradeOfferChange::Rerolled; }).Num(), 3);
		const TArray<UGSUpgradeData*> AfterRerolls = Upgrades->GetCurrentChoices();
		TestFalse(TEXT("4th reroll refused"), GetGameMode()->RerollUpgradeOffer(GetPC()->GetPlayerState<AGSPlayerState>()));
		TestTrue(TEXT("Refused reroll keeps the offer"), Upgrades->GetCurrentChoices() == AfterRerolls);
		AddInfo(FString::Printf(TEXT("Offer before rerolls %s; after: %s"), *FString::JoinBy(Before, TEXT(", "), [](const UGSUpgradeData* U) { return U->GetName(); }),
			*FString::JoinBy(AfterRerolls, TEXT(", "), [](const UGSUpgradeData* U) { return U->GetName(); })));

		// Choosing.
		AGSPlayerState* PS = GetPC()->GetPlayerState<AGSPlayerState>();
		TestFalse(TEXT("Index out of range refused"), GetGameMode()->ChooseUpgrade(PS, 5));
		TestTrue(TEXT("Bad index keeps the offer"), Upgrades->GetCurrentChoices() == AfterRerolls);
		const UGSUpgradeData* Picked = AfterRerolls[1];
		const FGSUpgradeChoice PickedCard = Upgrades->GetCurrentOffer()[1];
		const float PickedValue = Upgrades->GetChoiceValue(PickedCard);
		S->Changes.Reset();
		TestTrue(TEXT("Choose 1"), GetGameMode()->ChooseUpgrade(PS, 1));
		TestEqual(TEXT("Chosen upgrade got a pick"), Upgrades->GetStacks(Picked), 1);
		const FGSUpgradeStack* PickedEntry = Upgrades->FindEntry(Picked);
		TestTrue(TEXT("The pick has the card's rolled rarity"), PickedEntry && PickedEntry->Picks.Num() == 1 && PickedEntry->Picks[0].Rarity == PickedCard.Rarity);
		TestEqual(TEXT("The pick adds the card's value"), Upgrades->GetTotalValue(Picked), PickedValue, 0.0001f);
		AddInfo(FString::Printf(TEXT("Picked %s %s: %s"), *UGSUpgradeData::GetRarityName(PickedCard.Rarity), *Picked->GetName(), *Picked->FormatValue(PickedValue)));
		TestTrue(TEXT("The next queued offer replaced it (one Opened, no Closed)"), S->Changes == TArray<EGSUpgradeOfferChange>({ EGSUpgradeOfferChange::Opened }));
		TestEqual(TEXT("One left in the queue"), Upgrades->GetQueuedOffers(), 1);
		TestTrue(TEXT("Choose 0"), GetGameMode()->ChooseUpgrade(PS, 0));
		TestEqual(TEXT("Queue empty"), Upgrades->GetQueuedOffers(), 0);
		TestTrue(TEXT("Last offer open"), Upgrades->HasOpenOffer());
		S->Changes.Reset();
		TestTrue(TEXT("Choose 2"), GetGameMode()->ChooseUpgrade(PS, 2));
		TestFalse(TEXT("No offer after the last pick"), Upgrades->HasOpenOffer());
		TestTrue(TEXT("Only Closed after the last pick"), S->Changes == TArray<EGSUpgradeOfferChange>({ EGSUpgradeOfferChange::Closed }));
		TestEqual(TEXT("Three picks"), Upgrades->GetTotalPicks(), 3);
		TestFalse(TEXT("Choose with no offer refused"), GetGameMode()->ChooseUpgrade(PS, 0));

		// New run: rerolls refilled, offers dropped, upgrades gone; reroll without an offer refused.
		GetGameMode()->QueueUpgradeOfferForDebug(PS);
		TestTrue(TEXT("Debug offer opened"), Upgrades->HasOpenOffer());
		S->Changes.Reset();
		GetGameMode()->RestartRunWithSeed(31);
		TestTrue(TEXT("New run closes the open offer"), S->Changes == TArray<EGSUpgradeOfferChange>({ EGSUpgradeOfferChange::Closed }));
		TestFalse(TEXT("New run: no offer"), Upgrades->HasOpenOffer());
		TestEqual(TEXT("New run: rerolls refilled"), Upgrades->GetRerollsLeft(), 3);
		TestEqual(TEXT("New run: no picks"), Upgrades->GetTotalPicks(), 0);
		TestFalse(TEXT("Reroll with no offer refused"), GetGameMode()->RerollUpgradeOffer(PS));
		TestEqual(TEXT("Refused reroll costs nothing"), Upgrades->GetRerollsLeft(), 3);

		// Same run seed -> same first offer (the roll uses the run stream).
		GetGameMode()->AwardXP(PS, 100.f, false);
		S->FirstOffer = Upgrades->GetCurrentOffer();
		GetGameMode()->RestartRunWithSeed(31);
		GetGameMode()->AwardXP(PS, 100.f, false);
		TestTrue(TEXT("Same seed -> same first offer (upgrades and rarities)"), Upgrades->GetCurrentOffer() == S->FirstOffer);

		// The simulator uses its own stream: same result for the same seed, run stream untouched.
		const int32 RunSeedState = GetGameMode()->GetRunStream().GetCurrentSeed();
		const FGSUpgradeOfferSimulation Sim1 = UGSDebugLibrary::SimulateUpgradeOffers(2000, 5);
		const FGSUpgradeOfferSimulation Sim2 = UGSDebugLibrary::SimulateUpgradeOffers(2000, 5);
		TestEqual(TEXT("Run stream untouched by the simulator"), GetGameMode()->GetRunStream().GetCurrentSeed(), RunSeedState);
		TestEqual(TEXT("Simulated offers"), Sim1.Offers, 2000);
		TestEqual(TEXT("Simulated choices"), Sim1.TotalChoices, 6000);
		TestEqual(TEXT("No short offers"), Sim1.ShortOffers, 0);
		TestTrue(TEXT("Simulator is deterministic"), Sim1.UpgradeOffers.OrderIndependentCompareEqual(Sim2.UpgradeOffers)
			&& Sim1.RarityChoices.OrderIndependentCompareEqual(Sim2.RarityChoices));
		TestTrue(TEXT("Simulator: Epic and Legendary cards"), Sim1.RarityChoices.FindRef(TEXT("Epic")) > 0 && Sim1.RarityChoices.FindRef(TEXT("Legendary")) > 0);
		int32 CategoryCards = 0;
		for (const TPair<FString, int32>& Entry : Sim1.CategoryChoices)
		{
			CategoryCards += Entry.Value;
		}
		TestEqual(TEXT("Simulator: every card has a category"), CategoryCards, Sim1.TotalChoices);
		TestTrue(TEXT("Simulator: all four categories counted"), Sim1.CategoryChoices.FindRef(TEXT("Stat Boost")) > 0 && Sim1.CategoryChoices.FindRef(TEXT("Ability")) > 0
			&& Sim1.CategoryChoices.FindRef(TEXT("Weapon")) > 0 && Sim1.CategoryChoices.Contains(TEXT("Legendary ability")));
		TestEqual(TEXT("Simulator: no Rare Legendary ability"), Sim1.CategoryRarityChoices.FindRef(TEXT("Legendary ability / Rare")), 0);
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// Level-up choice screen: pause, banner first, cards, input lock, keys / gamepad / mouse, rerolls, queued offers
// ---------------------------------------------------------------------------

namespace GSTests
{
	UGSUpgradeChoiceWidget* GetChoiceWidget()
	{
		const AGSPlayerController* PC = GetPC();
		return PC ? PC->GetUpgradeChoiceWidget() : nullptr;
	}

	bool IsWorldPaused()
	{
		const UWorld* World = GetPIEWorld();
		return World && World->IsPaused();
	}

	/** Enqueue: wait until the choice screen shows cards and accepts input. */
	void WaitChoiceReady(FAutomationTestBase* Test, const FString& What)
	{
		WaitUntil(Test, What, []()
		{
			const UGSUpgradeChoiceWidget* Widget = GetChoiceWidget();
			return Widget && Widget->AreCardsShowing() && !Widget->IsInputLocked();
		}, 10.0);
	}

	/**
	 * The cards show the open offer, in order: category, the card's rolled rarity (text and frame color), what the pick
	 * gives and what the player has now.
	 */
	bool CardsMatchOffer(FAutomationTestBase* Test, const TCHAR* What)
	{
		const UGSUpgradeChoiceWidget* Widget = GetChoiceWidget();
		const UGSUpgradeComponent* Upgrades = GetPlayerUpgrades();
		const TArray<FGSUpgradeChoice>& Choices = Upgrades->GetCurrentOffer();
		bool bOk = Test->TestEqual(FString::Printf(TEXT("%s: one card per choice"), What), Widget->GetCardCount(), Choices.Num());
		for (int32 i = 0; bOk && i < Choices.Num(); ++i)
		{
			const FGSUpgradeChoice& Choice = Choices[i];
			const UGSUpgradeCardWidget* Card = Widget->GetCard(i);
			if (!Test->TestTrue(FString::Printf(TEXT("%s: card %d shows choice %d"), What, i, i), Card && Card->GetUpgrade() == Choice.Upgrade))
			{
				return false;
			}
			const float Value = Upgrades->GetChoiceValue(Choice);
			const int32 Picks = Upgrades->GetStacks(Choice.Upgrade);
			const FString Expected[] = {
				UGSUpgradeCardWidget::GetCategoryLabel(Choice.Upgrade, Picks).ToString(),
				UGSUpgradeData::GetRarityName(Choice.Rarity).ToUpper(),
				Value > 0.f ? Choice.Upgrade->FormatValueText(Value).ToString() : FString(),
				Picks > 0 ? TEXT("Now: ") + Choice.Upgrade->FormatNowText(Upgrades->GetTotalValue(Choice.Upgrade)).ToString() : FString(TEXT("Now: none")) };
			const FString Shown[] = { Card->GetCategoryText().ToString(), Card->GetRarityText().ToString(), Card->GetPickText().ToString(), Card->GetNowText().ToString() };
			const TCHAR* Lines[] = { TEXT("category"), TEXT("rarity"), TEXT("pick"), TEXT("now") };
			for (int32 Line = 0; Line < 4; ++Line)
			{
				bOk &= Test->TestEqual(FString::Printf(TEXT("%s: card %d %s line"), What, i, Lines[Line]), Shown[Line], Expected[Line]);
			}
			bOk &= Test->TestTrue(FString::Printf(TEXT("%s: card %d rolled rarity"), What, i), Card->GetRarity() == Choice.Rarity);
			bOk &= Test->TestTrue(FString::Printf(TEXT("%s: card %d border is the rarity color"), What, i), Card->GetBorderColor().Equals(Card->GetRarityColor(Choice.Rarity)));
			bOk &= Test->TestFalse(FString::Printf(TEXT("%s: card %d has a description"), What, i), Card->GetDescriptionText().IsEmpty());
		}
		return bOk;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSUpgradeChoiceUITest, "BanditBaller.UI.UpgradeChoice", GSTests::TestFlags)
bool FGSUpgradeChoiceUITest::RunTest(const FString& Parameters)
{
	BeginPIE(this);

	struct FState
	{
		TArray<UGSUpgradeData*> Offer;
		UGSUpgradeData* Picked = nullptr;
		int32 PicksBefore = 0;
	};
	TSharedRef<FState> S = MakeShared<FState>();

	// A level-up pauses the game at once; the banner plays while the cards wait.
	Step([this]()
	{
		GetGameMode()->SetRoundTimerPaused(true);
		const UGSUpgradeChoiceWidget* Widget = GetChoiceWidget();
		if (!TestNotNull(TEXT("Choice widget created by the PlayerController"), Widget))
		{
			return;
		}
		TestFalse(TEXT("No cards at start"), Widget->AreCardsShowing());
		TestFalse(TEXT("Not paused at start"), IsWorldPaused());

		GetGameMode()->AwardXP(GetPC()->GetPlayerState<AGSPlayerState>(), 100.f, false);
		TestTrue(TEXT("Offer pauses the game"), IsWorldPaused());
		TestTrue(TEXT("GameMode owns the pause"), GetGameMode()->IsPausedForUpgradeChoice());
		TestTrue(TEXT("Cards wait for the banner"), Widget->IsRevealPending() && !Widget->AreCardsShowing());
		TestTrue(TEXT("LEVEL UP banner is playing"), GetPC()->GetGSHUD() && GetPC()->GetGSHUD()->IsLevelUpBannerShowing());
	});
	WaitUntil(this, TEXT("cards to appear after the banner"), []() { return GetChoiceWidget()->AreCardsShowing(); }, 10.0);

	// Cards, labels, cursor, and the input lock.
	Step([this, S]()
	{
		UGSUpgradeChoiceWidget* Widget = GetChoiceWidget();
		CardsMatchOffer(this, TEXT("First offer"));
		TestEqual(TEXT("Reroll label"), Widget->GetRerollLabel().ToString(), FString(TEXT("Reroll (3 left)")));
		TestTrue(TEXT("Reroll enabled"), Widget->IsRerollEnabled());
		TestTrue(TEXT("Mouse cursor shown"), GetPC()->ShouldShowMouseCursor());
		TestTrue(TEXT("Input locked right after the cards appear"), Widget->IsInputLocked());

		S->Offer = GetPlayerUpgrades()->GetCurrentChoices();
		TestTrue(TEXT("Key 2 is consumed while locked"), Widget->HandleChoiceKey(EKeys::Two));
		TestFalse(TEXT("Click while locked is ignored"), Widget->TryChoose(0));
		TestTrue(TEXT("Nothing picked while locked"), GetPlayerUpgrades()->GetTotalPicks() == 0 && GetPlayerUpgrades()->GetCurrentChoices() == S->Offer);
	});
	WaitChoiceReady(this, TEXT("input lock to end"));

	// R rerolls: new cards, one reroll used, locked again.
	Step([this, S]()
	{
		UGSUpgradeChoiceWidget* Widget = GetChoiceWidget();
		TestTrue(TEXT("R rerolls"), Widget->HandleChoiceKey(EKeys::R));
		TestEqual(TEXT("One reroll used"), GetPlayerUpgrades()->GetRerollsLeft(), 2);
		TestEqual(TEXT("Reroll label follows"), Widget->GetRerollLabel().ToString(), FString(TEXT("Reroll (2 left)")));
		CardsMatchOffer(this, TEXT("After reroll"));
		TestTrue(TEXT("Reroll locks input again"), Widget->IsInputLocked());
		TestFalse(TEXT("Pick right after a reroll is ignored"), Widget->TryChoose(0));
	});
	WaitChoiceReady(this, TEXT("lock after reroll 1"));
	Step([this]() { TestTrue(TEXT("Gamepad Y rerolls"), GetChoiceWidget()->HandleChoiceKey(EKeys::Gamepad_FaceButton_Top) && GetPlayerUpgrades()->GetRerollsLeft() == 1); });
	WaitChoiceReady(this, TEXT("lock after reroll 2"));
	Step([this]() { TestTrue(TEXT("Reroll button path"), GetChoiceWidget()->TryReroll() && GetPlayerUpgrades()->GetRerollsLeft() == 0); });
	WaitChoiceReady(this, TEXT("lock after reroll 3"));
	Step([this, S]()
	{
		UGSUpgradeChoiceWidget* Widget = GetChoiceWidget();
		TestFalse(TEXT("Reroll button greyed out at 0"), Widget->IsRerollEnabled());
		TestEqual(TEXT("Reroll label at 0"), Widget->GetRerollLabel().ToString(), FString(TEXT("Reroll (0 left)")));
		const TArray<UGSUpgradeData*> Before = GetPlayerUpgrades()->GetCurrentChoices();
		Widget->HandleChoiceKey(EKeys::R);
		TestTrue(TEXT("R at 0 rerolls changes nothing"), GetPlayerUpgrades()->GetCurrentChoices() == Before);

		// Key 2 picks the second card; the last offer closes: hidden, unpaused, game input back.
		S->Picked = Before[1];
		const EGSUpgradeRarity CardRarity = Widget->GetCard(1) ? Widget->GetCard(1)->GetRarity() : EGSUpgradeRarity::Common;
		TestTrue(TEXT("Key 2 consumed"), Widget->HandleChoiceKey(EKeys::Two));
		TestEqual(TEXT("Second card picked"), GetPlayerUpgrades()->GetStacks(S->Picked), 1);
		const FGSUpgradeStack* Entry = GetPlayerUpgrades()->FindEntry(S->Picked);
		TestTrue(TEXT("The pick has the card's rarity"), Entry && Entry->Picks.Num() == 1 && Entry->Picks[0].Rarity == CardRarity);
		TestFalse(TEXT("Cards hidden after the last pick"), Widget->AreCardsShowing());
		TestFalse(TEXT("Game unpaused"), IsWorldPaused());
		TestFalse(TEXT("Mouse cursor hidden"), GetPC()->ShouldShowMouseCursor());

		// Several level-ups at once (the XP from level 2 to level 6: levels 3-6) queue several offers.
		S->PicksBefore = GetPlayerUpgrades()->GetTotalPicks();
		const UGSXPCurve* Curve = GetGameMode()->GetXPCurve();
		GetGameMode()->AwardXP(GetPC()->GetPlayerState<AGSPlayerState>(),
			static_cast<float>(Curve->GetTotalXPToReachLevel(6) - Curve->GetTotalXPToReachLevel(2)), false);
		TestEqual(TEXT("Four level-ups: one open + 3 queued"), GetPlayerUpgrades()->GetQueuedOffers(), 3);
		TestTrue(TEXT("Paused again"), IsWorldPaused());
	});
	WaitChoiceReady(this, TEXT("first queued offer"));

	// Gamepad: select with the D-pad, confirm with A. The next offer swaps in at once (no banner wait), locked.
	Step([this]()
	{
		UGSUpgradeChoiceWidget* Widget = GetChoiceWidget();
		Widget->HandleChoiceKey(EKeys::Gamepad_DPad_Right);
		TestEqual(TEXT("D-pad selects the first card"), Widget->GetSelectedIndex(), 0);
		Widget->HandleChoiceKey(EKeys::Gamepad_DPad_Right);
		TestEqual(TEXT("D-pad moves the selection"), Widget->GetSelectedIndex(), 1);
		TestTrue(TEXT("A picks the selected card"), Widget->HandleChoiceKey(EKeys::Gamepad_FaceButton_Bottom));
		TestEqual(TEXT("Two queued left"), GetPlayerUpgrades()->GetQueuedOffers(), 2);
		TestTrue(TEXT("Next offer shows at once"), Widget->AreCardsShowing() && !Widget->IsRevealPending());
		TestTrue(TEXT("Next offer is locked"), Widget->IsInputLocked());
		CardsMatchOffer(this, TEXT("Queued offer 2"));
		TestTrue(TEXT("Still paused between queued offers"), IsWorldPaused());
	});
	WaitChoiceReady(this, TEXT("queued offer 2"));
	Step([this]() { TestTrue(TEXT("Mouse click picks"), GetChoiceWidget()->TryChoose(2)); });
	WaitChoiceReady(this, TEXT("queued offer 3"));
	Step([this]() { TestTrue(TEXT("Numpad 1 picks"), GetChoiceWidget()->HandleChoiceKey(EKeys::NumPadOne) && GetPlayerUpgrades()->GetQueuedOffers() == 0); });
	WaitChoiceReady(this, TEXT("queued offer 4"));
	Step([this, S]()
	{
		TestTrue(TEXT("Key 3 picks the last"), GetChoiceWidget()->HandleChoiceKey(EKeys::Three));
		TestEqual(TEXT("Four more picks"), GetPlayerUpgrades()->GetTotalPicks(), S->PicksBefore + 4);
		TestFalse(TEXT("Hidden after the queue"), GetChoiceWidget()->AreCardsShowing());
		TestFalse(TEXT("Unpaused after the queue"), IsWorldPaused());
		TestFalse(TEXT("GameMode pause released"), GetGameMode()->IsPausedForUpgradeChoice());
	});
	EndPIE();
	return true;
}


// ---------------------------------------------------------------------------
// Map boundary: blocks pawns only (walls + ceiling), spawns stay inside
// ---------------------------------------------------------------------------

namespace GSTests
{
	AGSMapBoundary* GetBoundary()
	{
		return AGSMapBoundary::Find(GetPIEWorld());
	}

	/** True if the trace's first blocking hit is the boundary. */
	bool TraceHitsBoundary(const FHitResult& Hit, bool bHit)
	{
		return bHit && Hit.GetActor() && Hit.GetActor()->IsA<AGSMapBoundary>();
	}

	/** A frozen BeatCop at Location (no AI), for movement tests. */
	AGSEnemyCharacter* SpawnFrozenCop(const FVector& Location, const FVector& FaceTowards)
	{
		UGSEnemyData* Data = UGSDebugLibrary::FindEnemyData(TEXT("BeatCop"));
		AGSEnemyCharacter* Enemy = Data ? AGSEnemyCharacter::SpawnEnemy(GetPIEWorld(), Data, Location, FaceTowards) : nullptr;
		if (AAIController* AIC = Enemy ? Cast<AAIController>(Enemy->GetController()) : nullptr)
		{
			if (UBrainComponent* Brain = AIC->GetBrainComponent())
			{
				Brain->StopLogic(TEXT("Boundary test"));
			}
			AIC->StopMovement();
		}
		return Enemy;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSMapBoundaryTest, "BanditBaller.Map.Boundary", GSTests::TestFlags)
bool FGSMapBoundaryTest::RunTest(const FString& Parameters)
{
	BeginPIE(this);

	struct FBoundaryState
	{
		bool bOldThrottle = true;
		FVector Center = FVector::ZeroVector;
		float MaxX = 0.f;
		float GroundZ = 0.f;
		float CeilingZ = 0.f;
		float MaxPlayerTop = -1e9f;
		float HealthBefore = 0.f;
		FVector2D LaunchXY = FVector2D::ZeroVector;
		TWeakObjectPtr<AGSEnemyCharacter> Cop;
	};
	TSharedRef<FBoundaryState> S = MakeShared<FBoundaryState>();

	// Placement, collision setup, and what passes through.
	Step([this, S]()
	{
		UEditorPerformanceSettings* Perf = GetMutableDefault<UEditorPerformanceSettings>();
		S->bOldThrottle = Perf->bThrottleCPUWhenNotForeground;
		Perf->bThrottleCPUWhenNotForeground = false;
		GetGameMode()->SetRoundTimerPaused(true);
		UGSDebugLibrary::SetGodMode(GetPC(), true);

		const AGSMapBoundary* Boundary = GetBoundary();
		if (!TestNotNull(TEXT("L_Town_Graybox has an AGSMapBoundary"), Boundary))
		{
			return;
		}
		TestEqual(TEXT("Ceiling 75 m above the ground"), Boundary->CeilingHeight, 7500.f);
		TestTrue(TEXT("Player starts inside"), Boundary->IsInside(GetPlayer()->GetActorLocation()));
		TestNotNull(TEXT("gs.Debug.Boundary cvar"), IConsoleManager::Get().FindConsoleVariable(TEXT("gs.Debug.Boundary")));
		const FBox Bounds = Boundary->GetPlayBounds();
		S->Center = Bounds.GetCenter();
		S->MaxX = Bounds.Max.X;
		S->GroundZ = Boundary->GetGroundZ();
		S->CeilingZ = Boundary->GetCeilingZ();

		for (const UBoxComponent* Box : Boundary->GetBoxes())
		{
			const FString Name = Box->GetName();
			TestTrue(Name + TEXT(": object type MapBoundary"), Box->GetCollisionObjectType() == GSCollision::MapBoundary);
			TestTrue(Name + TEXT(": blocks pawns"), Box->GetCollisionResponseToChannel(ECC_Pawn) == ECR_Block);
			for (const ECollisionChannel Channel : { ECC_Visibility, ECC_Camera, ECC_WorldStatic, ECC_WorldDynamic, ECC_PhysicsBody })
			{
				TestTrue(FString::Printf(TEXT("%s: ignores channel %d"), *Name, static_cast<int32>(Channel)), Box->GetCollisionResponseToChannel(Channel) == ECR_Ignore);
			}
			TestFalse(Name + TEXT(": doesn't affect the NavMesh"), Box->CanEverAffectNavigation());
		}
		TestTrue(TEXT("Player capsule blocks MapBoundary"), GetPlayer()->GetCapsuleComponent()->GetCollisionResponseToChannel(GSCollision::MapBoundary) == ECR_Block);
		if (AGSEnemyCharacter* Enemy = SpawnTestEnemy())
		{
			TestTrue(TEXT("Enemy capsule blocks MapBoundary"), Enemy->GetCapsuleComponent()->GetCollisionResponseToChannel(GSCollision::MapBoundary) == ECR_Block);
			RemoveAllEnemies(GetPIEWorld());
		}

		// Traces through the east wall and through the ceiling.
		UWorld* World = GetPIEWorld();
		FCollisionQueryParams Params(SCENE_QUERY_STAT(GSBoundaryTest), false, GetPlayer());
		const FVector WallStart(Bounds.Max.X - 200.f, S->Center.Y + 1234.f, S->GroundZ + 150.f);
		const FVector WallEnd = WallStart + FVector(3000.f, 0.f, 0.f);
		const FVector UpStart(S->Center.X + 777.f, S->Center.Y, S->CeilingZ - 300.f);
		const FVector UpEnd = UpStart + FVector(0.f, 0.f, 2000.f);
		for (const TPair<FVector, FVector>& Line : { TPair<FVector, FVector>(WallStart, WallEnd), TPair<FVector, FVector>(UpStart, UpEnd) })
		{
			FHitResult Hit;
			TestFalse(TEXT("Player shots (Visibility) pass through"), TraceHitsBoundary(Hit, World->LineTraceSingleByChannel(Hit, Line.Key, Line.Value, ECC_Visibility, Params)));
			TestFalse(TEXT("Camera (Camera channel) passes through"), TraceHitsBoundary(Hit, World->LineTraceSingleByChannel(Hit, Line.Key, Line.Value, ECC_Camera, Params)));
			TestFalse(TEXT("Enemy shots (object query) pass through"), TraceHitsBoundary(Hit, World->LineTraceSingleByObjectType(Hit, Line.Key, Line.Value, AGSEnemyCharacter::GetShotObjectQueryParams(), Params)));
			TestFalse(TEXT("Pickup traces (WorldStatic) pass through"), TraceHitsBoundary(Hit, World->LineTraceSingleByObjectType(Hit, Line.Key, Line.Value, FCollisionObjectQueryParams(ECC_WorldStatic), Params)));
			TestTrue(TEXT("A pawn-channel sweep is blocked"), TraceHitsBoundary(Hit, World->SweepSingleByChannel(Hit, Line.Key, Line.Value, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(34.f, 88.f), Params)));
		}

		// Spawn points near a corner stay inside.
		GetPlayer()->TeleportTo(FVector(Bounds.Max.X - 600.f, Bounds.Max.Y - 600.f, S->GroundZ + 120.f), FRotator::ZeroRotator);
	});
	WaitFrames(this, 3);
	Step([this, S]()
	{
		FGSSpawnSearchStats Stats;
		const TArray<FGSSpawnPoint> Points = UGSSpawnLocationFinder::FindSpawnLocations(GetPC(), 12, &Stats);
		AddInfo(FString::Printf(TEXT("Corner spawn search: %s"), *Stats.ToString()));
		bool bAllInside = Points.Num() > 0;
		for (const FGSSpawnPoint& Point : Points)
		{
			bAllInside &= GetBoundary()->IsInside(Point.Location);
		}
		TestTrue(TEXT("Spawn points near a corner are inside the boundary"), bAllInside);

		// Player launched at the east wall; an enemy launched at it a few meters along.
		GetPlayer()->TeleportTo(FVector(S->MaxX - 300.f, S->Center.Y, S->GroundZ + 120.f), FRotator::ZeroRotator);
		GetPlayer()->LaunchCharacter(FVector(3000.f, 0.f, 300.f), true, true);
		S->Cop = SpawnFrozenCop(FVector(S->MaxX - 400.f, S->Center.Y + 600.f, S->GroundZ), FVector(S->MaxX + 1000.f, S->Center.Y + 600.f, S->GroundZ));
		if (TestTrue(TEXT("Cop spawned"), S->Cop.IsValid()))
		{
			S->Cop->LaunchCharacter(FVector(3000.f, 0.f, 300.f), true, true);
		}
	});
	WaitWorldSeconds(this, 1.0);
	Step([this, S]()
	{
		TestTrue(TEXT("Player stopped by the wall"), GetBoundary()->IsInside(GetPlayer()->GetActorLocation()));
		TestTrue(TEXT("Enemy stopped by the wall"), S->Cop.IsValid() && GetBoundary()->IsInside(S->Cop->GetActorLocation()));

		// Dash into the wall from 3 m away (the dash covers 6 m).
		GetPlayer()->TeleportTo(FVector(S->MaxX - 300.f, S->Center.Y - 600.f, S->GroundZ + 120.f), FRotator::ZeroRotator);
	});
	WaitFrames(this, 3);
	Step([]()
	{
		if (const UGSDashSettings* Dash = LoadObject<UGSDashSettings>(nullptr, TEXT("/Game/BanditBaller/Data/DA_DashSettings.DA_DashSettings")))
		{
			GetPlayer()->StartDash(FVector(1.f, 0.f, 0.f), *Dash);
		}
	});
	WaitUntil(this, TEXT("dash into the wall to end"), []() { return !GetPlayer()->IsDashing(); }, 5.0);
	Step([this, S]()
	{
		TestTrue(TEXT("Dash stopped by the wall"), GetBoundary()->IsInside(GetPlayer()->GetActorLocation()));

		// Slide into the wall, facing it.
		GetPlayer()->TeleportTo(FVector(S->MaxX - 400.f, S->Center.Y - 1200.f, S->GroundZ + 120.f), FRotator::ZeroRotator);
		GetPlayer()->SetActorRotation(FRotator::ZeroRotator);
	});
	WaitFrames(this, 3);
	Step([this]()
	{
		if (const UGSSlideSettings* Slide = LoadObject<UGSSlideSettings>(nullptr, TEXT("/Game/BanditBaller/Data/DA_SlideSettings.DA_SlideSettings")))
		{
			GetPlayer()->StartSlide(*Slide);
		}
		TestTrue(TEXT("Sliding toward the wall"), GetPlayer()->IsSliding());
	});
	WaitWorldSeconds(this, 1.2);
	Step([this, S]()
	{
		TestTrue(TEXT("Slide stopped by the wall"), GetBoundary()->IsInside(GetPlayer()->GetActorLocation()));

		// Launched straight up under the ceiling: it stops there, no damage, no teleport.
		const FVector Start(S->Center.X + 500.f, S->Center.Y + 500.f, S->CeilingZ - 400.f);
		GetPlayer()->TeleportTo(Start, FRotator::ZeroRotator);
		S->LaunchXY = FVector2D(Start);
		S->HealthBefore = GetHealth(GetPlayerASC());
		S->MaxPlayerTop = -1e9f;
		GetPlayer()->LaunchCharacter(FVector(0.f, 0.f, 4000.f), true, true);
	});
	WaitUntil(this, TEXT("launch to peak at the ceiling"), [S]()
	{
		const AGSCharacter* Player = GetPlayer();
		S->MaxPlayerTop = FMath::Max(S->MaxPlayerTop, static_cast<float>(Player->GetActorLocation().Z + Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()));
		return Player->GetVelocity().Z < -200.f;
	}, 5.0);
	Step([this, S]()
	{
		AddInfo(FString::Printf(TEXT("Highest capsule top %.0f, ceiling at %.0f"), S->MaxPlayerTop, S->CeilingZ));
		TestTrue(TEXT("Ceiling stops the launch"), S->MaxPlayerTop <= S->CeilingZ + 2.f);
		TestTrue(TEXT("Reached the ceiling"), S->MaxPlayerTop >= S->CeilingZ - 50.f);
		TestEqual(TEXT("No damage from the ceiling"), GetHealth(GetPlayerASC()), S->HealthBefore, 0.01f);
		TestTrue(TEXT("No teleport (same XY)"), FVector2D::Distance(FVector2D(GetPlayer()->GetActorLocation()), S->LaunchXY) < 50.f);

		// Air jumps still work under the ceiling (gs.Upgrade.Grant with a count).
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("ExtraJump"), TEXT("3") });
		TestEqual(TEXT("gs.Upgrade.Grant ExtraJump 3"), GetPlayerUpgrades()->GetStacks(UGSDebugLibrary::FindUpgradeData(TEXT("ExtraJump"))), 3);
		S->MaxPlayerTop = -1e9f;
		GetPlayer()->Jump();
	});
	WaitUntil(this, TEXT("air jump under the ceiling"), []() { return GetPlayer()->GetAirJumpsSinceLanded() >= 1; }, 3.0);
	Step([]() { GetPlayer()->StopJumping(); });
	WaitUntil(this, TEXT("air jump to hit the ceiling and fall"), [S]()
	{
		const AGSCharacter* Player = GetPlayer();
		S->MaxPlayerTop = FMath::Max(S->MaxPlayerTop, static_cast<float>(Player->GetActorLocation().Z + Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()));
		return Player->GetVelocity().Z < -200.f;
	}, 5.0);
	Step([this, S]()
	{
		TestEqual(TEXT("The air jump happened"), GetPlayer()->GetAirJumpsSinceLanded(), 1);
		TestTrue(TEXT("Air jump stopped by the ceiling"), S->MaxPlayerTop <= S->CeilingZ + 2.f);
		GetPlayer()->TeleportTo(S->Center + FVector(0.f, 0.f, 150.f), FRotator::ZeroRotator);
		GetMutableDefault<UEditorPerformanceSettings>()->bThrottleCPUWhenNotForeground = S->bOldThrottle;
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// Kill combo
// ---------------------------------------------------------------------------

namespace GSTests
{
	int32 SumActiveXPOrbs()
	{
		int32 Sum = 0;
		for (const AGSCashPickup* Pickup : GetCashSubsystem()->GetActivePickups())
		{
			Sum += (Pickup && Pickup->IsXPOrb()) ? Pickup->GetValue() : 0;
		}
		return Sum;
	}

	/** What one kill dropped: cash pieces and XP orb value. */
	struct FComboKillDrop
	{
		int32 Cash = 0;
		int32 XP = 0;
	};

	/** Kill a BeatCop (spawn ring, out of pickup reach) as the player; returns what its death dropped. */
	FComboKillDrop KillForCombo(FAutomationTestBase* Test)
	{
		const int32 CashBefore = SumActiveCash();
		const int32 XPBefore = SumActiveXPOrbs();
		KillTestEnemyAsPlayer(Test);
		return { SumActiveCash() - CashBefore, SumActiveXPOrbs() - XPBefore };
	}

	/** Enqueue: wait Seconds of real time (the PIE world may be paused). */
	void WaitRealSeconds(FAutomationTestBase* Test, double Seconds)
	{
		TSharedRef<double> End = MakeShared<double>(-1.0);
		WaitUntil(Test, FString::Printf(TEXT("%.1f s of real time"), Seconds), [End, Seconds]()
		{
			if (*End < 0.0)
			{
				*End = FPlatformTime::Seconds() + Seconds;
			}
			return FPlatformTime::Seconds() >= *End;
		});
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSKillComboTest, "BanditBaller.Economy.KillCombo", GSTests::TestFlags)
bool FGSKillComboTest::RunTest(const FString& Parameters)
{
	struct FComboState
	{
		FVector PlayerHome = FVector(0.f, 0.f, 100.f);
		int32 CashValue = 0;
		int32 XPValue = 0;
		int32 MaxStepCombo = 0;
		int32 ExpectedGroundCash = 0;
		int32 CashBefore = 0;
		double LastKillTime = 0.0;
		float PausedRemaining = 0.f;
		int32 EndedCount = -1;
		EGSComboEndReason EndedReason = EGSComboEndReason::Reset;
		double EndedTime = 0.0;
		FDelegateHandle EndedHandle;
	};
	TSharedRef<FComboState> S = MakeShared<FComboState>();

	BeginPIE(this);

	// Data, then one combo through every multiplier step.
	Step([this, S]()
	{
		AGSGameMode* GameMode = GetGameMode();
		const UGSComboSettings* Settings = GameMode ? GameMode->GetComboSettings() : nullptr;
		UGSComboComponent* Combo = GetPlayerCombo();
		const UGSHUDWidget* HUD = GetPC() ? GetPC()->GetGSHUD() : nullptr;
		if (!TestNotNull(TEXT("BP_GSGameMode has ComboSettings (DA_ComboSettings)"), Settings) || !TestNotNull(TEXT("Combo component on the PlayerState"), Combo)
			|| !TestNotNull(TEXT("HUD"), HUD))
		{
			return;
		}
		GameMode->SetRoundTimerPaused(true);
		GameMode->RestartRunWithSeed(2201);
		RemoveAllEnemies(GetPIEWorld());
		UGSDebugLibrary::SetGodMode(GetPC(), true);
		GetPlayer()->TeleportTo(S->PlayerHome, FRotator::ZeroRotator);
		// Collected orbs give no XP, so the vacuum below can't level up (and pause) mid-test. gs.XP.Add still levels.
		GetPlayerASC()->SetNumericAttributeBase(UGSAttributeSet::GetXPGainAttribute(), 0.f);
		S->EndedHandle = Combo->OnComboEndedNative.AddLambda([S](int32 FinalCount, EGSComboEndReason Reason)
		{
			S->EndedCount = FinalCount;
			S->EndedReason = Reason;
			S->EndedTime = GetPIEWorld() ? GetPIEWorld()->GetTimeSeconds() : 0.0;
		});

		TestEqual(TEXT("Combo window 2.5 s"), Settings->ComboWindow, 2.5f);
		TestTrue(TEXT("Damage ends the combo by default"), Settings->bEndComboOnDamage);
		TestFalse(TEXT("The combo doesn't multiply XP by default"), Settings->bApplyComboToXP);
		const TArray<FGSComboStep>& Steps = Settings->CashMultiplierSteps;
		if (TestEqual(TEXT("4 multiplier steps"), Steps.Num(), 4))
		{
			const float Expected[] = { 1.f, 1.25f, 1.5f, 2.f };
			TestEqual(TEXT("First step at 1 kill"), Steps[0].MinCombo, 1);
			for (int32 Index = 0; Index < 4; ++Index)
			{
				TestEqual(FString::Printf(TEXT("Step %d multiplier"), Index), Steps[Index].Multiplier, Expected[Index]);
				if (Index > 0)
				{
					TestTrue(FString::Printf(TEXT("Step %d starts after step %d"), Index, Index - 1), Steps[Index].MinCombo > Steps[Index - 1].MinCombo);
					TestEqual(FString::Printf(TEXT("One kill short of step %d: previous multiplier"), Index),
						Settings->GetMultiplierForCombo(Steps[Index].MinCombo - 1), Steps[Index - 1].Multiplier);
					TestEqual(FString::Printf(TEXT("Step %d reached at %d kills"), Index, Steps[Index].MinCombo),
						Settings->GetMultiplierForCombo(Steps[Index].MinCombo), Steps[Index].Multiplier);
				}
			}
			S->MaxStepCombo = Steps.Last().MinCombo;
		}
		TestEqual(TEXT("No combo: x1"), Settings->GetMultiplierForCombo(0), 1.f);
		TestEqual(TEXT("Huge combo: the last step"), Settings->GetMultiplierForCombo(1000), 2.f);
		TestEqual(TEXT("New run: no combo"), Combo->GetComboCount(), 0);
		TestFalse(TEXT("New run: no combo on the HUD"), HUD->IsComboShowing());

		const UGSEnemyData* Data = UGSDebugLibrary::FindEnemyData(TEXT("BeatCop"));
		S->CashValue = Data ? Data->CashValue : 0;
		S->XPValue = Data ? Data->XPValue : 0;
		if (!TestTrue(TEXT("BeatCop drops cash and XP"), S->CashValue > 0 && S->XPValue > 0) || S->MaxStepCombo <= 0)
		{
			return;
		}

		// Every kill adds one, restarts the window and pays at the step it reaches; XP stays flat.
		for (int32 Kill = 1; Kill <= S->MaxStepCombo; ++Kill)
		{
			const FComboKillDrop Drop = KillForCombo(this);
			const float Multiplier = Settings->GetMultiplierForCombo(Kill);
			TestEqual(FString::Printf(TEXT("Kill %d: combo count"), Kill), Combo->GetComboCount(), Kill);
			TestEqual(FString::Printf(TEXT("Kill %d: multiplier"), Kill), Combo->GetCashMultiplier(), Multiplier);
			TestEqual(FString::Printf(TEXT("Kill %d: cash drop = round(CashValue x %.2f)"), Kill, Multiplier), Drop.Cash, FMath::RoundToInt(S->CashValue * Multiplier));
			TestEqual(FString::Printf(TEXT("Kill %d: XP orb = XPValue"), Kill), Drop.XP, S->XPValue);
			TestEqual(FString::Printf(TEXT("Kill %d: full window"), Kill), Combo->GetTimeRemaining(), Settings->ComboWindow, 0.01f);
			TestEqual(FString::Printf(TEXT("Kill %d: HUD count"), Kill), HUD->GetDisplayedComboCount(), Kill);
			TestEqual(FString::Printf(TEXT("Kill %d: HUD multiplier"), Kill), HUD->GetDisplayedComboMultiplier(), Multiplier);
			TestTrue(FString::Printf(TEXT("Kill %d: HUD shows the combo from %d kills"), Kill, HUD->GetComboMinCountToShow()),
				HUD->IsComboShowing() == (Kill >= HUD->GetComboMinCountToShow()));
			S->ExpectedGroundCash += FMath::RoundToInt(S->CashValue * Multiplier);
		}
		TestEqual(TEXT("HUD count text"), HUD->GetComboCountText().ToString(), FString::Printf(TEXT("%d COMBO"), S->MaxStepCombo));
		TestEqual(TEXT("HUD multiplier text"), HUD->GetComboMultiplierText().ToString(), FString(TEXT("x2 CASH")));
		TestEqual(TEXT("Run stats: best combo"), GetGameState()->GetRunStats()->GetBestCombo(), S->MaxStepCombo);

		// Target dummies aren't enemies: killing one doesn't count.
		AGSTargetDummy* Dummy = nullptr;
		for (TActorIterator<AGSTargetDummy> It(GetPIEWorld()); It; ++It)
		{
			Dummy = *It;
			break;
		}
		if (TestNotNull(TEXT("A target dummy in the town"), Dummy))
		{
			ApplyDamage(UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Dummy), 100000.f, GetPlayerASC());
			TestEqual(TEXT("A target dummy kill doesn't count"), Combo->GetComboCount(), S->MaxStepCombo);
		}
		S->LastKillTime = GetPIEWorld()->GetTimeSeconds();
	});

	// The window drains with game time; the next kill restarts it.
	WaitWorldSeconds(this, 1.0);
	Step([this, S]()
	{
		UGSComboComponent* Combo = GetPlayerCombo();
		const UGSComboSettings* Settings = GetGameMode()->GetComboSettings();
		const UGSHUDWidget* HUD = GetPC()->GetGSHUD();
		const float Elapsed = static_cast<float>(GetPIEWorld()->GetTimeSeconds() - S->LastKillTime);
		TestTrue(TEXT("Combo still running after 1 s"), Combo->IsComboActive());
		TestEqual(TEXT("The window drains with game time"), Combo->GetTimeRemaining(), Settings->ComboWindow - Elapsed, 0.05f);
		TestTrue(FString::Printf(TEXT("HUD timer bar drained (%.2f)"), HUD->GetDisplayedComboTimerPercent()),
			HUD->GetDisplayedComboTimerPercent() > 0.f && HUD->GetDisplayedComboTimerPercent() < 0.9f);
		TestEqual(TEXT("HUD timer bar follows the window"), HUD->GetDisplayedComboTimerPercent(), Combo->GetTimeRemainingFraction(), 0.15f);

		const FComboKillDrop Drop = KillForCombo(this);
		TestEqual(TEXT("A kill inside the window continues the combo"), Combo->GetComboCount(), S->MaxStepCombo + 1);
		TestEqual(TEXT("... and restarts the window"), Combo->GetTimeRemaining(), Settings->ComboWindow, 0.01f);
		TestEqual(TEXT("Past the last step: still the top multiplier"), Drop.Cash,
			FMath::RoundToInt(S->CashValue * Settings->GetMultiplierForCombo(S->MaxStepCombo + 1)));
		S->ExpectedGroundCash += Drop.Cash;
		S->LastKillTime = GetPIEWorld()->GetTimeSeconds();
		S->EndedCount = -1;
	});
	WaitUntil(this, TEXT("combo window to run out"), []() { return GetPlayerCombo() && !GetPlayerCombo()->IsComboActive(); }, 10.0);

	// Pickups keep the multiplier of the kill that dropped them, though the combo is over.
	Step([this, S]()
	{
		const UGSComboSettings* Settings = GetGameMode()->GetComboSettings();
		TestEqual(TEXT("Ended: final count"), S->EndedCount, S->MaxStepCombo + 1);
		TestTrue(TEXT("Ended: timed out"), S->EndedReason == EGSComboEndReason::TimedOut);
		const double Lasted = S->EndedTime - S->LastKillTime;
		TestTrue(FString::Printf(TEXT("Ended one window after the last kill (%.2f s)"), Lasted),
			Lasted >= Settings->ComboWindow - 0.01 && Lasted <= Settings->ComboWindow + 0.5);
		TestEqual(TEXT("Ended: back to x1"), GetPlayerCombo()->GetCashMultiplier(), 1.f);
		TestFalse(TEXT("Ended: no combo on the HUD"), GetPC()->GetGSHUD()->IsComboShowing());
		TestEqual(TEXT("Run stats keep the best combo"), GetGameState()->GetRunStats()->GetBestCombo(), S->MaxStepCombo + 1);

		TestEqual(TEXT("Cash on the ground = the combo's multiplied drops"), SumActiveCash(), S->ExpectedGroundCash);
		S->CashBefore = GetPlayerCash();
		VacuumAllPickups(); // what a round's clear does (Prompt 59: no RoundClear phase)
	});
	WaitUntil(this, TEXT("vacuumed pickups to arrive"), []() { return GetCashSubsystem()->GetNumActive() == 0; }, 15.0);

	// The window stops while the game is paused (level-up -> upgrade choice).
	Step([this, S]()
	{
		TestEqual(TEXT("Collected after the combo ended: paid at the multipliers of the kills"), GetPlayerCash() - S->CashBefore, S->ExpectedGroundCash);
		AGSGameMode* GameMode = GetGameMode();
		GameMode->SetRound(1);

		KillForCombo(this);
		const UGSComboComponent* Combo = GetPlayerCombo();
		TestEqual(TEXT("New combo"), Combo->GetComboCount(), 1);
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("XPAdd"), { TEXT("100") });
		TestTrue(TEXT("Level-up opened an upgrade offer and paused the game"), GameMode->IsPausedForUpgradeChoice() && GetPIEWorld()->IsPaused());
		S->PausedRemaining = Combo->GetTimeRemaining();
		TestTrue(TEXT("Window running when the pause starts"), S->PausedRemaining > 0.f);
	});
	WaitRealSeconds(this, 1.0);
	Step([this, S]()
	{
		const UGSComboComponent* Combo = GetPlayerCombo();
		TestTrue(TEXT("Still paused"), GetPIEWorld()->IsPaused());
		TestEqual(TEXT("Paused: the window doesn't drain"), Combo->GetTimeRemaining(), S->PausedRemaining, 0.001f);
		TestEqual(TEXT("Paused: combo kept"), Combo->GetComboCount(), 1);
		TestTrue(TEXT("Upgrade picked"), PickAllUpgradeOffers() > 0);
		TestFalse(TEXT("Picking unpaused the game"), GetPIEWorld()->IsPaused());
	});
	WaitWorldSeconds(this, 0.5);

	// Damage, the two options, and the run reset.
	Step([this, S]()
	{
		AGSGameMode* GameMode = GetGameMode();
		UGSComboComponent* Combo = GetPlayerCombo();
		const UGSHUDWidget* HUD = GetPC()->GetGSHUD();
		TestTrue(TEXT("Unpaused: the window drains again"), Combo->IsComboActive() && Combo->GetTimeRemaining() < S->PausedRemaining - 0.45f);

		KillForCombo(this);
		TestEqual(TEXT("Second kill"), Combo->GetComboCount(), 2);
		TestTrue(TEXT("A combo of 2 shows on the HUD"), HUD->IsComboShowing());
		ApplyDamage(GetPlayerASC(), 5.f);
		TestEqual(TEXT("God mode blocks the damage: combo kept"), Combo->GetComboCount(), 2);
		UGSDebugLibrary::SetGodMode(GetPC(), false);
		const float HealthBefore = GetHealth(GetPlayerASC());
		ApplyDamage(GetPlayerASC(), 5.f);
		TestTrue(TEXT("Player lost health"), GetHealth(GetPlayerASC()) < HealthBefore);
		TestEqual(TEXT("Damage ends the combo"), Combo->GetComboCount(), 0);
		TestTrue(TEXT("Ended: damage taken"), S->EndedReason == EGSComboEndReason::DamageTaken);
		TestFalse(TEXT("Damage: no combo on the HUD"), HUD->IsComboShowing());

		// bEndComboOnDamage off, bApplyComboToXP on.
		UGSComboSettings* Override = DuplicateObject<UGSComboSettings>(GameMode->GetComboSettings(), GetTransientPackage());
		Override->bEndComboOnDamage = false;
		Override->bApplyComboToXP = true;
		GameMode->SetComboSettingsOverride(Override);
		const int32 Kills = Override->CashMultiplierSteps.Num() > 1 ? Override->CashMultiplierSteps[1].MinCombo : 1;
		for (int32 Kill = 1; Kill <= Kills; ++Kill)
		{
			const FComboKillDrop Drop = KillForCombo(this);
			const float Multiplier = Override->GetMultiplierForCombo(Kill);
			TestEqual(FString::Printf(TEXT("bApplyComboToXP, kill %d: XP orb = round(XPValue x %.2f)"), Kill, Multiplier), Drop.XP, FMath::RoundToInt(S->XPValue * Multiplier));
			TestEqual(FString::Printf(TEXT("bApplyComboToXP, kill %d: cash still multiplied"), Kill), Drop.Cash, FMath::RoundToInt(S->CashValue * Multiplier));
		}
		const float HealthBeforeOption = GetHealth(GetPlayerASC());
		ApplyDamage(GetPlayerASC(), 5.f);
		TestTrue(TEXT("Player lost health again"), GetHealth(GetPlayerASC()) < HealthBeforeOption);
		TestEqual(TEXT("bEndComboOnDamage off: damage keeps the combo"), Combo->GetComboCount(), Kills);
		UGSDebugLibrary::SetGodMode(GetPC(), true);
		GameMode->SetComboSettingsOverride(nullptr);

		// A new run ends the combo and clears the best combo.
		GameMode->RestartRunWithSeed(2202);
		TestEqual(TEXT("New run: combo ended"), Combo->GetComboCount(), 0);
		TestTrue(TEXT("New run: ended with Reset"), S->EndedReason == EGSComboEndReason::Reset);
		TestEqual(TEXT("New run: best combo 0"), GetGameState()->GetRunStats()->GetBestCombo(), 0);
		TestTrue(TEXT("gs.Run.Stats shows the best combo"), GetGameState()->GetRunStats()->ToDebugString().Contains(TEXT("Best combo")));

		Combo->OnComboEndedNative.Remove(S->EndedHandle);
		GameMode->SetRoundTimerPaused(false);
		UGSDebugLibrary::SetGodMode(GetPC(), false);
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// Round-clear bonus + the round-clear pop-up (Prompt 59: replaces the RoundClear summary panel)
// ---------------------------------------------------------------------------

namespace GSTests
{
	/** Round's stats record (an empty one if there is none). */
	const FGSRoundStats& GetRoundStatsOf(int32 Round)
	{
		static const FGSRoundStats Empty;
		const FGSRoundStats* Found = GetGameState()->GetRunStats()->FindRound(Round);
		return Found ? *Found : Empty;
	}

	const FGSRoundClearPayout& GetLastPayout()
	{
		return GetGameState()->GetRunStats()->GetLastRoundClearPayout();
	}

	/** Enqueue: kill every enemy as it spawns until Round is cleared. */
	void ClearRoundAsPlayer(FAutomationTestBase* Test, int32 Round)
	{
		WaitUntil(Test, *FString::Printf(TEXT("round %d killed -> cleared"), Round), [Round]()
		{
			KillAllEnemiesAsPlayer();
			return GetRoundStatsOf(Round).bCleared;
		}, 30.0);
	}

	/** Enqueue: wait for the HUD's round-clear pop-up for Round. */
	void WaitForClearPopup(FAutomationTestBase* Test, int32 Round)
	{
		WaitUntil(Test, *FString::Printf(TEXT("round %d's clear pop-up"), Round), [Round]()
		{
			const UGSHUDWidget* HUD = GetPC() ? GetPC()->GetGSHUD() : nullptr;
			return HUD && HUD->GetRoundClearPopupRound() == Round;
		}, 15.0);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSRoundClearBonusTest, "BanditBaller.Round.ClearBonus", GSTests::TestFlags)
bool FGSRoundClearBonusTest::RunTest(const FString& Parameters)
{
	struct FBonusState
	{
		int32 CashBefore = 0;
		int32 EarnedBefore = 0;
		int32 FirstTotal = 0;
		int32 CashValue = 0;
		int32 XPValue = 0;
		int32 PopupsBefore = 0;
	};
	TSharedRef<FBonusState> S = MakeShared<FBonusState>();

	BeginPIE(this);

	// Settings, then round 1: no damage, cleared fast.
	Step([this, S]()
	{
		AGSGameMode* GameMode = GetGameMode();
		const UGSRoundClearSettings* Settings = GameMode ? GameMode->GetRoundClearSettings() : nullptr;
		UGSHUDWidget* HUD = GetPC() ? GetPC()->GetGSHUD() : nullptr;
		if (!TestNotNull(TEXT("BP_GSGameMode has RoundClearSettings (DA_RoundClearSettings)"), Settings) || !TestNotNull(TEXT("HUD"), HUD))
		{
			return;
		}
		TestEqual(TEXT("Base bonus $20"), Settings->BaseBonus, 20);
		TestEqual(TEXT("No-damage bonus $15"), Settings->NoDamageBonus, 15);
		TestEqual(TEXT("Fast-clear bonus $15"), Settings->FastClearBonus, 15);
		// Prompt 61h: the fast-clear limit is the round's time limit (DA_RoundSettings RoundTimeLimit 45 s; was 8 s + 1.5 s per enemy).
		TestEqual(TEXT("Fast-clear limit: RoundTimeLimit 45 s"), GameMode->GetRoundSettings().RoundTimeLimit, 45.f);

		// Wave spawns and the vacuum run in game time (clear times are game time too): 4x faster. The HUD's banners
		// run in real time: short ones on this HUD.
		SpeedUpWorld(4.f);
		SetFloatProperty(HUD, TEXT("RoundBannerDuration"), 0.3f);
		SetFloatProperty(HUD, TEXT("RoundClearPopupDuration"), 1.0f);
		// One round at a time here (the next starts at the full clear or at the time limit); overlapping rounds: Round.RollOver.
		// Prompt 61i: faster on this copy of the round settings: the light cops over 5 s and a 12 s limit instead of 45 s (the
		// asset's 45 s is checked above); the fast-clear and time-limit checks read the copy.
		UGSRoundSettings* Fast = OverrideRoundSettings(/*RollOverShare*/ 0.f, /*RoundTimeLimit*/ 12.f);
		Fast->RoundSpawnWindow = 5.f;
		GameMode->RestartRunWithSeed(2301);
		RemoveAllEnemies(GetPIEWorld());
		UGSDebugLibrary::SetGodMode(GetPC(), true);
		GetPlayer()->TeleportTo(FVector(0.f, 0.f, 100.f), FRotator::ZeroRotator);
		// Round 1 is light Beat Cops (Prompt 61h): their pay.
		const FGSCrowdCopType* Cop = GameMode->GetCrowdSettings() ? GameMode->GetCrowdSettings()->GetType(0) : nullptr;
		S->CashValue = Cop ? Cop->CashPerKill : 0;
		S->XPValue = Cop ? Cop->XPPerKill : 0;

		TestEqual(TEXT("PreRound starts round 1's stats"), GetGameState()->GetRunStats()->GetCurrentRound().Round, 1);
		TestTrue(TEXT("Combat hasn't started"), GetRoundStatsOf(1).CombatStartTime < 0.0);
		TestEqual(TEXT("New run: no payout yet"), GetLastPayout().Round, 0);
		TestFalse(TEXT("No clear pop-up in PreRound"), HUD->IsRoundClearPopupShowing());

		S->CashBefore = GetPlayerCash();
		S->EarnedBefore = GetCashEarnedStat();
		S->PopupsBefore = HUD->GetRoundClearPopupsShown();
		GameMode->AdvancePhase(); // -> Combat
		TestTrue(TEXT("Combat start recorded"), GetRoundStatsOf(1).CombatStartTime >= 0.0);
		TestEqual(TEXT("Wave size recorded"), GetRoundStatsOf(1).WaveEnemies, GameMode->GetWaveDirector()->GetTotal());
	});
	ClearRoundAsPlayer(this, 1);
	Step([this, S]()
	{
		const UGSRoundClearSettings* Settings = GetGameMode()->GetRoundClearSettings();
		const FGSRoundClearPayout& Payout = GetLastPayout();
		const FGSRoundStats& Round = GetRoundStatsOf(1);
		TestEqual(TEXT("Payout for round 1"), Payout.Round, 1);
		TestEqual(TEXT("The payout is kept in round 1's record"), Round.Payout.GetTotal(), Payout.GetTotal());
		TestEqual(TEXT("Base bonus"), Payout.BaseBonus, Settings->BaseBonus);
		TestTrue(TEXT("No damage taken"), Payout.bNoDamage && Payout.NoDamageBonus == Settings->NoDamageBonus);
		TestEqual(TEXT("Fast-clear limit = the round's time limit"), Payout.FastClearTime, GetGameMode()->GetRoundSettings().RoundTimeLimit);
		TestTrue(FString::Printf(TEXT("Cleared fast (%.1f s of %.1f s)"), Payout.ClearTime, Payout.FastClearTime),
			Payout.ClearTime > 0.f && Payout.bFastClear && Payout.FastClearBonus == Settings->FastClearBonus);
		TestEqual(TEXT("Total = base + no damage + fast clear"), Payout.GetTotal(), Settings->BaseBonus + Settings->NoDamageBonus + Settings->FastClearBonus);
		TestEqual(TEXT("Every wave enemy counted as a kill this round"), Round.Kills, Round.WaveEnemies);
		// The bonus is in the profile at once; pickups keep arriving from the vacuum.
		TestEqual(TEXT("Profile += bonus + cash collected so far"), GetPlayerCash() - S->CashBefore, Payout.GetTotal() + Round.CashCollected);
		S->FirstTotal = Payout.GetTotal();
		TestEqual(TEXT("Round 2 started at the clear, with no countdown"), GetGameState()->GetRoundNumber(), 2);
		TestTrue(TEXT("Still Combat"), IsPhase(EGSRoundPhase::Combat));
	});
	WaitForClearPopup(this, 1);
	Step([this, S]()
	{
		const UGSRoundClearSettings* Settings = GetGameMode()->GetRoundClearSettings();
		const UGSHUDWidget* HUD = GetPC()->GetGSHUD();
		TestEqual(TEXT("One pop-up per clear"), HUD->GetRoundClearPopupsShown(), S->PopupsBefore + 1);
		TestFalse(TEXT("The pop-up isn't the big round banner"), HUD->IsRoundBannerShowing());
		TestEqual(TEXT("Pop-up title"), HUD->GetRoundClearPopupTitle().ToString(), FString::Printf(TEXT("Round 1 clear  +$%d"), S->FirstTotal));
		const FString Lines = HUD->GetRoundClearPopupLines().ToString();
		TestTrue(TEXT("Pop-up: base line"), Lines.Contains(FString::Printf(TEXT("Round clear +$%d"), Settings->BaseBonus)));
		TestTrue(TEXT("Pop-up: no-damage line"), Lines.Contains(FString::Printf(TEXT("No damage +$%d"), Settings->NoDamageBonus)));
		TestTrue(TEXT("Pop-up: fast-clear line"), Lines.Contains(FString::Printf(TEXT("Fast clear +$%d"), Settings->FastClearBonus)));
	});
	WaitUntil(this, TEXT("round 1's vacuum to finish"), []() { return GetCashSubsystem()->GetNumActive() == 0; }, 15.0);
	Step([this, S]()
	{
		const FGSRoundClearPayout& Payout = GetRoundStatsOf(1).Payout;
		const FGSRoundStats& Round = GetRoundStatsOf(1);
		TestTrue(TEXT("Cash collected in round 1: every drop, at least CashValue each"), Round.CashCollected >= Round.Kills * S->CashValue && Round.CashCollected > 0);
		TestEqual(TEXT("XP earned in round 1: one orb per kill"), Round.XPEarned, Round.Kills * S->XPValue);
		TestEqual(TEXT("Profile += cash collected + bonus"), GetPlayerCash() - S->CashBefore, Round.CashCollected + Payout.GetTotal());
		TestEqual(TEXT("Run stats CashEarned += cash collected + bonus"), GetCashEarnedStat() - S->EarnedBefore, Round.CashCollected + Payout.GetTotal());

		// Round 2: damage taken, and not cleared within its time limit -> base bonus only (and round 3 starts at the limit).
		AGSGameMode* GameMode = GetGameMode();
		const FGSRoundStats& Round2 = GetRoundStatsOf(2);
		TestTrue(TEXT("Round 2 stats start from zero"), Round2.Round == 2 && Round2.Kills == 0 && Round2.CashCollected == 0
			&& Round2.XPEarned == 0 && Round2.DamageTaken == 0.f);

		UGSDebugLibrary::SetGodMode(GetPC(), false);
		ApplyDamage(GetPlayerASC(), 5.f);
		UGSDebugLibrary::SetGodMode(GetPC(), true);
		TestEqual(TEXT("Damage taken in round 2"), GetRoundStatsOf(2).DamageTaken, 5.f, 0.01f);
		TestEqual(TEXT("A cleared round takes no more damage"), GetRoundStatsOf(1).DamageTaken, 0.f, 0.01f);
		S->CashBefore = GetPlayerCash();
	});
	// Prompt 61h: nothing of round 2 is killed until its time limit is up; round 3 starts at that limit.
	WaitUntil(this, TEXT("round 3 starts at round 2's time limit"), []() { return GetGameState()->GetRoundNumber() == 3; }, 40.0);
	Step([this]()
	{
		const UGSWaveDirector* Director = GetGameMode()->GetWaveDirector();
		const FGSRoundWave* Round2 = Director->FindRoundWave(2);
		const FGSRoundWave* Round3 = Director->FindRoundWave(3);
		TestTrue(TEXT("Round 2 still open (not cleared)"), Round2 != nullptr && !GetRoundStatsOf(2).bCleared);
		TestTrue(TEXT("Round 3 started at round 2's time limit"), Round2 && Round3
			&& Round3->StartTime - Round2->StartTime >= GetGameMode()->GetRoundSettings().RoundTimeLimit - 0.1);
	});
	WaitUntil(this, TEXT("round 2 killed -> cleared (round 3 untouched)"), []()
	{
		KillRoundAsPlayer(2);
		return GetRoundStatsOf(2).bCleared;
	}, 30.0);
	Step([this, S]()
	{
		AGSGameMode* GameMode = GetGameMode();
		const UGSRoundClearSettings* Settings = GameMode->GetRoundClearSettings();
		const FGSRoundClearPayout& Payout = GetLastPayout();
		TestEqual(TEXT("Payout for round 2"), Payout.Round, 2);
		TestTrue(TEXT("Round 2 cleared after its time limit"), Payout.ClearTime > Payout.FastClearTime);
		TestEqual(TEXT("Same base bonus in round 2"), Payout.BaseBonus, Settings->BaseBonus);
		TestTrue(TEXT("Damage taken: no no-damage bonus"), !Payout.bNoDamage && Payout.NoDamageBonus == 0);
		TestTrue(TEXT("Over the time limit: no fast-clear bonus"), !Payout.bFastClear && Payout.FastClearBonus == 0);
		TestEqual(TEXT("Total = base only"), Payout.GetTotal(), Settings->BaseBonus);
		TestEqual(TEXT("Profile += base bonus + cash collected so far"), GetPlayerCash() - S->CashBefore, Payout.GetTotal() + GetRoundStatsOf(2).CashCollected);
	});
	// Round 2's vacuumed XP orbs level the player up: take the offers so the HUD can show the pop-up.
	WaitUntil(this, TEXT("round 2's vacuum to finish"), []() { PickAllUpgradeOffers(); return GetCashSubsystem()->GetNumActive() == 0; }, 15.0); // Prompt 61h: its XP levels up mid-vacuum (the pause would hold it)
	Step([]() { PickAllUpgradeOffers(); });
	WaitForClearPopup(this, 2);
	Step([this, S]()
	{
		AGSGameMode* GameMode = GetGameMode();
		const UGSRoundClearSettings* Settings = GameMode->GetRoundClearSettings();
		const UGSHUDWidget* HUD = GetPC()->GetGSHUD();
		TestEqual(TEXT("Pop-up title"), HUD->GetRoundClearPopupTitle().ToString(), FString::Printf(TEXT("Round 2 clear  +$%d"), Settings->BaseBonus));
		const FString Lines = HUD->GetRoundClearPopupLines().ToString();
		TestTrue(TEXT("Missed no-damage line"), Lines.Contains(TEXT("No damage missed")));
		TestTrue(TEXT("Missed fast-clear line"), Lines.Contains(TEXT("Fast clear missed")));

		// A debug jump (gs.Round.Set) stops the open round 3 without a bonus.
		TestEqual(TEXT("Round 3 open"), GetGameState()->GetRoundNumber(), 3);
		const int32 CashBeforeJump = GetPlayerCash();
		GameMode->SetRound(9);
		TestEqual(TEXT("gs.Round.Set: no payout for round 3"), GetLastPayout().Round, 2);
		TestEqual(TEXT("gs.Round.Set: no cash"), GetPlayerCash(), CashBeforeJump);
		TestFalse(TEXT("gs.Round.Set: round 3 not cleared"), GetRoundStatsOf(3).bCleared);

		// No growth by round: round 9 pays what round 1 paid for the same result (no damage, fast).
		RemoveAllEnemies(GetPIEWorld());
		GameMode->AdvancePhase(); // -> Combat
		GameMode->AdvancePhase(); // skip: round 9 cleared
		TestEqual(TEXT("Payout for round 9"), GetLastPayout().Round, 9);
		TestEqual(TEXT("Round 9 pays the same as round 1"), GetLastPayout().GetTotal(), S->FirstTotal);

		// A new run starts with no payout and no round stats.
		TestTrue(TEXT("gs.Run.Stats shows the last clear bonus"), GetGameState()->GetRunStats()->ToDebugString().Contains(TEXT("Last clear bonus: round 9")));
		GameMode->RestartRunWithSeed(2302);
		TestEqual(TEXT("New run: payout cleared"), GetLastPayout().Round, 0);
		TestTrue(TEXT("New run: round 1 stats from zero"), GetRoundStatsOf(1).Round == 1 && GetRoundStatsOf(1).Kills == 0 && GetRoundStatsOf(1).CashCollected == 0);
		TestTrue(TEXT("New run: no old round records"), GetGameState()->GetRunStats()->FindRound(9) == nullptr);

		UGSDebugLibrary::SetGodMode(GetPC(), false);
		RestoreWorldSpeed();
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// Round HUD: round info, upgrade icons, round banners
// ---------------------------------------------------------------------------

namespace GSTests
{
	/** A round banner or round-clear pop-up on screen together with "LEVEL UP!" or an open upgrade offer (the choice cards). */
	bool IsRoundBannerOverlapping()
	{
		const UGSHUDWidget* HUD = GetHUD();
		const UGSUpgradeComponent* Upgrades = GetPlayerUpgrades();
		return HUD && HUD->IsAnyBannerShowing() && (HUD->IsLevelUpBannerShowing() || (Upgrades && Upgrades->HasOpenOffer()));
	}

	/** Enqueue: wait until Predicate, counting every frame a round banner overlaps the level-up flow. */
	void WaitWatchingBanners(FAutomationTestBase* Test, const FString& What, TSharedRef<int32> Overlaps, TFunction<bool()> Predicate, double Timeout = DefaultTimeout)
	{
		WaitUntil(Test, What, [Overlaps, Predicate]()
		{
			*Overlaps += IsRoundBannerOverlapping() ? 1 : 0;
			return Predicate();
		}, Timeout);
	}

	/** Prompt 61h: what the HUD's round line says now ("N cops · N specials"). */
	FString CopsLine()
	{
		const int32 Cops = GetGameState()->GetWaveCrowdAlive();
		const int32 Specials = GetGameState()->GetWaveEnemiesAlive();
		return FString::Printf(TEXT("%d %s · %d %s"), Cops, Cops == 1 ? TEXT("cop") : TEXT("cops"), Specials, Specials == 1 ? TEXT("special") : TEXT("specials"));
	}

	FString Ellipsis(const FString& Text)
	{
		return Text + TEXT("…");
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSRoundHUDTest, "BanditBaller.UI.RoundHUD", GSTests::TestFlags)
bool FGSRoundHUDTest::RunTest(const FString& Parameters)
{
	struct FHUDState
	{
		int32 ShownBefore = 0;
		double RealEnd = 0.0;
		TObjectPtr<const UGSUpgradeData> Picked;
	};
	TSharedRef<FHUDState> S = MakeShared<FHUDState>();
	TSharedRef<int32> Overlaps = MakeShared<int32>(0);

	BeginPIE(this);

	// Round info in PreRound: round, phase, countdown.
	Step([this]()
	{
		AGSGameMode* GameMode = GetGameMode();
		const UGSHUDWidget* HUD = GetHUD();
		if (!TestNotNull(TEXT("HUD"), HUD))
		{
			return;
		}
		// Speed: game time 4x (countdown, spawns, kills); the HUD's real-time banners shortened on this HUD instance
		// (the queueing rules don't depend on their length; the real-time wait for LEVEL UP! below follows it).
		SpeedUpWorld(4.f);
		UGSHUDWidget* MutableHUD = GetHUD();
		TestTrue(TEXT("Shorter LEVEL UP! banner for the test"), SetFloatProperty(MutableHUD, TEXT("LevelUpBannerDuration"), 0.8f));
		TestTrue(TEXT("Shorter round banners for the test"), SetFloatProperty(MutableHUD, TEXT("RoundBannerDuration"), 0.7f));
		TestTrue(TEXT("Shorter round-clear pop-ups for the test"), SetFloatProperty(MutableHUD, TEXT("RoundClearPopupDuration"), 0.7f));

		GameMode->SetRoundTimerPaused(true); // the countdown follows the phase end time and keeps counting
		GameMode->RestartRunWithSeed(2401);
		RemoveAllEnemies(GetPIEWorld());
		UGSDebugLibrary::SetGodMode(GetPC(), true);

		TestEqual(TEXT("Round text"), HUD->GetRoundText().ToString(), FString(TEXT("ROUND 1")));
		TestEqual(TEXT("Phase text"), HUD->GetPhaseText().ToString(), FString(TEXT("PRE-ROUND")));
		TestTrue(TEXT("Countdown shows in PreRound"), HUD->IsCountdownShowing());
		TestEqual(TEXT("Countdown at PreRound start"), HUD->GetCountdownText().ToString(), Ellipsis(TEXT("Round 1 in 3")));
		TestFalse(TEXT("No enemy count in PreRound"), HUD->IsEnemiesShowing());
		TestTrue(TEXT("ROUND 1 banner showing"), HUD->IsRoundBannerShowing() && HUD->GetRoundBannerTitle().ToString() == TEXT("ROUND 1"));
		TestEqual(TEXT("New run: no upgrade icons"), HUD->GetUpgradeIconCount(), 0);
	});
	WaitWorldSeconds(this, 1.1);
	Step([this]()
	{
		TestEqual(TEXT("Countdown ticks down once a second"), GetHUD()->GetCountdownText().ToString(), Ellipsis(TEXT("Round 1 in 2")));

		// Round 2's banner, then a level-up while it shows.
		GetGameMode()->SetRound(2);
		TestEqual(TEXT("Round text follows"), GetHUD()->GetRoundText().ToString(), FString(TEXT("ROUND 2")));
		TestEqual(TEXT("Countdown restarts"), GetHUD()->GetCountdownText().ToString(), Ellipsis(TEXT("Round 2 in 3")));
	});
	WaitWatchingBanners(this, TEXT("ROUND 2 banner"), Overlaps, []()
	{
		return GetHUD()->IsRoundBannerShowing() && GetHUD()->GetRoundBannerTitle().ToString() == TEXT("ROUND 2");
	});
	Step([this, S]()
	{
		UGSHUDWidget* HUD = GetHUD();
		S->ShownBefore = HUD->GetRoundBannersShown();
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("XPAdd"), { TEXT("100") });
		TestTrue(TEXT("LEVEL UP! shows"), HUD->IsLevelUpBannerShowing());
		TestTrue(TEXT("Upgrade offer open (game paused)"), GetPlayerUpgrades()->HasOpenOffer() && GetPIEWorld()->IsPaused());
		TestFalse(TEXT("The level-up hides the round banner"), HUD->IsRoundBannerShowing());
		TestEqual(TEXT("... and queues it again"), HUD->GetQueuedRoundBannerCount(), 1);
		S->RealEnd = FPlatformTime::Seconds() + 0.8 + 0.7; // the test's LEVEL UP! length + margin
	});
	// LEVEL UP! ends (real time, the game is paused) while the cards are up: the round banner keeps waiting.
	WaitWatchingBanners(this, TEXT("LEVEL UP! to end with the upgrade cards up"), Overlaps, [S]() { return FPlatformTime::Seconds() >= S->RealEnd; });
	Step([this, S]()
	{
		UGSHUDWidget* HUD = GetHUD();
		TestFalse(TEXT("LEVEL UP! is over"), HUD->IsLevelUpBannerShowing());
		TestFalse(TEXT("Round banner still waits for the cards"), HUD->IsRoundBannerShowing());
		TestEqual(TEXT("Still queued"), HUD->GetQueuedRoundBannerCount(), 1);
		// The first offer has a weapon card (it goes to the weapon slots, not the icon row): pick another card.
		const TArray<UGSUpgradeData*> Choices = GetPlayerUpgrades()->GetCurrentChoices();
		const int32 NonWeapon = Choices.IndexOfByPredicate([](const UGSUpgradeData* U) { return U->Category != EGSUpgradeCategory::Weapon; });
		S->Picked = Choices[FMath::Max(NonWeapon, 0)];
		TestTrue(TEXT("Upgrade picked"), GetGameMode()->ChooseUpgrade(GetPC()->GetPlayerState<AGSPlayerState>(), FMath::Max(NonWeapon, 0)));
		TestFalse(TEXT("No offer left"), GetPlayerUpgrades()->HasOpenOffer());
		TestTrue(TEXT("Closing the offer replays ROUND 2"), HUD->IsRoundBannerShowing() && HUD->GetRoundBannerTitle().ToString() == TEXT("ROUND 2"));
		TestEqual(TEXT("One more banner shown"), HUD->GetRoundBannersShown(), S->ShownBefore + 1);

		// Owned upgrades: one icon per upgrade with its stack count.
		TestEqual(TEXT("One upgrade icon"), HUD->GetUpgradeIconCount(), 1);
		const UGSUpgradeIconWidget* Icon = HUD->FindUpgradeIcon(S->Picked);
		if (TestNotNull(TEXT("Icon for the picked upgrade"), Icon))
		{
			TestEqual(TEXT("Picked once: x1"), Icon->GetStackText().ToString(), FString(TEXT("x1")));
		}
		GetPlayerUpgrades()->GrantUpgrade(S->Picked, TEXT("Test"));
		TestEqual(TEXT("Same upgrade again: still one icon"), HUD->GetUpgradeIconCount(), 1);
		TestEqual(TEXT("Same upgrade again: x2"), Icon ? Icon->GetStackText().ToString() : FString(), FString(TEXT("x2")));
		for (const UGSUpgradeData* Upgrade : GetGameMode()->GetUpgradePool()->Upgrades)
		{
			if (Upgrade && Upgrade != S->Picked && Upgrade->Category != EGSUpgradeCategory::Weapon)
			{
				GetPlayerUpgrades()->GrantUpgrade(Upgrade, TEXT("Test"));
				TestEqual(TEXT("Another upgrade: a second icon"), HUD->GetUpgradeIconCount(), 2);
				TestTrue(TEXT("Second icon x1"), HUD->FindUpgradeIcon(Upgrade) && HUD->FindUpgradeIcon(Upgrade)->GetStackText().ToString() == TEXT("x1"));
				break;
			}
		}

		// Combat: enemies left in the newest round and every round's living enemies (Prompt 59). Roll-over runs from here
		// (the paused round timer would hold it).
		GetGameMode()->SetRoundTimerPaused(false);
		GetGameMode()->AdvancePhase();
		TestEqual(TEXT("Phase text in Combat"), HUD->GetPhaseText().ToString(), FString(TEXT("COMBAT")));
		TestFalse(TEXT("No countdown in Combat"), HUD->IsCountdownShowing());
		TestTrue(TEXT("Enemy count in Combat"), HUD->IsEnemiesShowing());
		// Prompt 61h: the round line shows the light cops alive and the specials alive (was "N enemies left · N alive").
		TestEqual(TEXT("The round line: light cops and specials alive"), HUD->GetEnemiesText().ToString(), CopsLine());
	});
	// Prompt 64c: "enemies left" is the round's light cops, so the kill is a light cop of the newest round (was any enemy).
	TSharedRef<int32> LeftBefore = MakeShared<int32>(0);
	WaitWatchingBanners(this, TEXT("a wave enemy and a light cop to arrive"), Overlaps, []()
	{
		const UGSCrowdSubsystem* Crowd = UGSCrowdSubsystem::Get(GetPIEWorld());
		return CountLivingEnemies() > 0 && Crowd && Crowd->GetNumCops() > 0;
	});
	Step([this, LeftBefore]()
	{
		*LeftBefore = GetGameState()->GetWaveEnemiesRemaining();
		UGSCrowdSubsystem* Crowd = UGSCrowdSubsystem::Get(GetPIEWorld());
		const int32 Newest = GetGameState()->GetRoundNumber();
		for (int32 Index = 0; Index < Crowd->GetNumCops(); ++Index)
		{
			const int32 Id = Crowd->GetCopId(Index);
			if (Crowd->IsCopAlive(Id) && Crowd->GetCopRound(Id) == Newest)
			{
				Crowd->DamageCop(Id, FGSCrowdHit{ GetPlayerASC(), 100000.f });
				break;
			}
		}
	});
	WaitUntil(this, TEXT("the count to follow the kill"), [LeftBefore]() { return GetGameState()->GetWaveEnemiesRemaining() != *LeftBefore; }, 2.0);
	Step([this, LeftBefore]()
	{
		TestEqual(TEXT("A kill updates the count"), GetGameState()->GetWaveEnemiesRemaining(), *LeftBefore - 1);
		TestEqual(TEXT("The round line follows"), GetHUD()->GetEnemiesText().ToString(), CopsLine());
	});
	// Round 2 rolls over into round 3 (no countdown: still Combat, a ROUND 3 banner), then clears: a small pop-up, no
	// ROUND CLEAR banner.
	ClearRoundAsPlayer(this, 2);
	Step([this]()
	{
		UGSHUDWidget* HUD = GetHUD();
		TestEqual(TEXT("Round 3 rolled in"), GetGameState()->GetRoundNumber(), 3);
		TestEqual(TEXT("Phase text stays COMBAT"), HUD->GetPhaseText().ToString(), FString(TEXT("COMBAT")));
		TestFalse(TEXT("No countdown between rolled-over rounds"), HUD->IsCountdownShowing());
		TestTrue(TEXT("Enemy count still shows"), HUD->IsEnemiesShowing());
	});
	TSharedRef<int32> ClearBanners = MakeShared<int32>(0);
	WaitUntil(this, TEXT("round 2's clear pop-up"), [Overlaps, ClearBanners]()
	{
		const UGSHUDWidget* HUD = GetHUD();
		*Overlaps += IsRoundBannerOverlapping() ? 1 : 0;
		if (GetPlayerUpgrades()->HasOpenOffer())
		{
			PickAllUpgradeOffers(); // the rounds' XP may level up on the way
		}
		*ClearBanners += HUD->IsRoundBannerShowing() && HUD->GetRoundBannerTitle().ToString() == TEXT("ROUND CLEAR") ? 1 : 0;
		return HUD->GetRoundClearPopupRound() == 2;
	});
	Step([this, ClearBanners]()
	{
		const UGSHUDWidget* HUD = GetHUD();
		TestFalse(TEXT("The pop-up isn't a round banner"), HUD->IsRoundBannerShowing());
		TestTrue(TEXT("Pop-up title"), HUD->GetRoundClearPopupTitle().ToString().StartsWith(TEXT("Round 2 clear  +$")));
		TestEqual(TEXT("No ROUND CLEAR banner"), *ClearBanners, 0);
	});
	// A level-up while round 2's pop-up shows, then rounds 3 and 4 clear and round 5 starts while the cards are up: the
	// stale ROUND 4 is dropped; the pop-ups and ROUND 5 show after LEVEL UP!, one at a time.
	Step([this, S]()
	{
		UGSHUDWidget* HUD = GetHUD();
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("XPAdd"), { TEXT("200") });
		TestFalse(TEXT("Level-up hides the pop-up"), HUD->IsAnyBannerShowing());
		const int32 QueuedBefore = HUD->GetQueuedRoundBannerCount();
		GetGameMode()->AdvancePhase(); // skip: round 3 cleared, round 4 starts (a direct call works while paused)
		GetGameMode()->AdvancePhase(); // skip: round 4 cleared, round 5 starts
		TestEqual(TEXT("Round 5 started"), GetGameState()->GetRoundNumber(), 5);
		TestTrue(TEXT("Queued: pop-ups 3 and 4, ROUND 4 and ROUND 5 on top"), HUD->GetQueuedRoundBannerCount() >= QueuedBefore + 4);
		TestTrue(TEXT("Pop-ups queued"), HUD->GetQueuedRoundClearPopupCount() >= 3);
		TestFalse(TEXT("Nothing shows while the offer is open"), HUD->IsAnyBannerShowing());
		S->ShownBefore = HUD->GetRoundBannersShown();
		// The skips' vacuums bring the rounds' XP orbs in: no more level-ups from them (gs.XP.Add above ignores XPGain).
		GetPlayerASC()->SetNumericAttributeBase(UGSAttributeSet::GetXPGainAttribute(), 0.f);
		TestTrue(TEXT("Picked"), PickAllUpgradeOffers() > 0);
		TestFalse(TEXT("Still waiting for LEVEL UP! to end"), HUD->IsLevelUpBannerShowing() && HUD->IsAnyBannerShowing());
	});
	WaitWatchingBanners(this, TEXT("round 4's pop-up after LEVEL UP!"), Overlaps, []() { return GetHUD()->GetRoundClearPopupRound() == 4; });
	WaitWatchingBanners(this, TEXT("ROUND 5 banner after the pop-ups"), Overlaps, []()
	{
		return GetHUD()->IsRoundBannerShowing() && GetHUD()->GetRoundBannerTitle().ToString() == TEXT("ROUND 5");
	});
	Step([this, S]()
	{
		TestEqual(TEXT("Stale ROUND 4 dropped: ROUND 5 is the only round banner shown since"), GetHUD()->GetRoundBannersShown(), S->ShownBefore + 1);
		TestEqual(TEXT("Nothing left queued"), GetHUD()->GetQueuedRoundBannerCount(), 0);
	});
	WaitWatchingBanners(this, TEXT("ROUND 5 banner to finish"), Overlaps, []() { return !GetHUD()->IsAnyBannerShowing(); });
	Step([this, Overlaps]()
	{
		TestEqual(TEXT("A banner or pop-up never overlapped LEVEL UP! or the upgrade cards (frames)"), *Overlaps, 0);
		// A new run clears the upgrade icons.
		GetGameMode()->RestartRunWithSeed(2402);
		TestEqual(TEXT("New run: no upgrade icons"), GetHUD()->GetUpgradeIconCount(), 0);
		GetGameMode()->SetRoundTimerPaused(false);
		UGSDebugLibrary::SetGodMode(GetPC(), false);
		RestoreWorldSpeed();
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// Hub map (L_Hub_Graybox + AGSHubGameMode)
// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSHubMapTest, "BanditBaller.Map.Hub", GSTests::TestFlags)
bool FGSHubMapTest::RunTest(const FString& Parameters)
{
	TSharedRef<int32> AmmoBefore = MakeShared<int32>(0);

	BeginPIE(this, HubMap);
	Step([this, AmmoBefore]()
	{
		UWorld* World = GetPIEWorld();
		TestTrue(TEXT("PIE runs the hub map"), World && World->GetOutermost()->GetName().EndsWith(TEXT("L_Hub_Graybox")));
		const AGSHubGameMode* Hub = World ? World->GetAuthGameMode<AGSHubGameMode>() : nullptr;
		const AGSGameState* GS = World ? World->GetGameState<AGSGameState>() : nullptr;
		if (!TestNotNull(TEXT("Hub GameMode (BP_GSHubGameMode from the map's World Settings)"), Hub) || !TestNotNull(TEXT("AGSGameState"), GS))
		{
			return;
		}
		TestNull(TEXT("No round GameMode in the hub"), World->GetAuthGameMode<AGSGameMode>());
		TestTrue(TEXT("Hub area is the Market District"), GS->GetCurrentArea() == EGSArea::MarketDistrict);
		TestTrue(TEXT("No round loop (round 0, WaitingToStart)"), GS->GetRoundNumber() == 0 && GS->GetRoundPhase() == EGSRoundPhase::WaitingToStart);

		// The district's content, moved into the hub.
		TestEqual(TEXT("Casino"), CountTagged(World, TEXT("Casino")), 1);
		TestEqual(TEXT("4 market stalls"), CountTagged(World, TEXT("MarketStall")), 4);
		TestEqual(TEXT("MarketArrival"), CountTagged(World, TEXT("MarketArrival")), 1);
		TestEqual(TEXT("MarketExitPortalSpot"), CountTagged(World, TEXT("MarketExitPortalSpot")), 1);
		const AActor* Arrival = FindTagged(World, TEXT("MarketArrival"));
		const AGSCharacter* Player = GetPlayer();
		if (Arrival && Player)
		{
			const float Distance = FVector::Dist2D(Player->GetActorLocation(), Arrival->GetActorLocation());
			TestTrue(FString::Printf(TEXT("Player starts at MarketArrival (%.0f cm away)"), Distance), Distance < 150.f);
			TestFalse(TEXT("No NavMesh in the hub"), IsOnNavMesh(World, Arrival->GetActorLocation()));
		}

		// Boundary around the square.
		const AGSMapBoundary* Boundary = AGSMapBoundary::Find(World);
		if (TestNotNull(TEXT("AGSMapBoundary in the hub"), Boundary) && Player)
		{
			TestTrue(TEXT("Player inside the boundary"), Boundary->IsInside(Player->GetActorLocation()));
			const AActor* Casino = nullptr;
			for (TActorIterator<AActor> It(World); It; ++It)
			{
				if (It->ActorHasTag(TEXT("Casino")))
				{
					Casino = *It;
				}
			}
			TestTrue(TEXT("Casino inside the boundary"), Casino && Boundary->IsInside(Casino->GetActorLocation()));
		}

		// No enemies here.
		TestEqual(TEXT("No enemy spawns in the hub"), UGSDebugLibrary::SpawnEnemiesAround(GetPC(), UGSDebugLibrary::FindEnemyData(TEXT("BeatCop")), 1).Num(), 0);
		TestEqual(TEXT("No enemies alive"), CountLivingEnemies(), 0);

		// Safe zone: no damage, no shooting.
		UGSAbilitySystemComponent* ASC = GetPlayerASC();
		TestTrue(TEXT("Hub has a SafeZoneEffect (GE_SafeZone)"), Hub->GetSafeZoneEffect() != nullptr);
		TestTrue(TEXT("Player has State.SafeZone"), ASC && ASC->HasMatchingGameplayTag(GSGameplayTags::State_SafeZone));
		const float HealthBefore = GetHealth(ASC);
		ApplyDamage(ASC, 30.f);
		TestEqual(TEXT("GE_Damage is blocked in the safe zone"), GetHealth(ASC), HealthBefore);
		UGSWeaponComponent* Weapons = Player ? Player->GetWeaponComponent() : nullptr;
		if (TestNotNull(TEXT("Weapon component"), Weapons) && ASC)
		{
			*AmmoBefore = Weapons->GetCurrentAmmo();
			ASC->AbilityInputTagPressed(GSGameplayTags::Ability_Fire);
			ASC->AbilityInputTagReleased(GSGameplayTags::Ability_Fire);
			TestFalse(TEXT("GA_Fire doesn't activate (no State.Firing)"), ASC->HasMatchingGameplayTag(GSGameplayTags::State_Firing));
		}

		// HUD: cash only, no combat elements.
		const UGSHUDWidget* HUD = GetHUD();
		if (TestNotNull(TEXT("HUD"), HUD))
		{
			TestTrue(TEXT("HUD knows it's in the safe area"), HUD->IsInSafeArea());
			TestTrue(TEXT("HUD hides the round / combat elements"), HUD->AreCombatElementsHidden());
			TestTrue(TEXT("HUD shows the cash counter"), HUD->IsCashShown());
			TestEqual(TEXT("HUD cash = profile balance"), HUD->GetDisplayedCash(), GetPlayerCash());
		}
	});
	WaitWorldSeconds(this, 0.5);
	Step([this, AmmoBefore]()
	{
		const AGSCharacter* Player = GetPlayer();
		TestEqual(TEXT("No shot fired: ammo unchanged"), Player ? Player->GetWeaponComponent()->GetCurrentAmmo() : -1, *AmmoBefore);
		TestEqual(TEXT("Still no round loop half a second later"), GetGameState()->GetRoundNumber(), 0);

		// Prompt 61d: no run upgrades in the hub, so no dash: 0 charges, the input does nothing, the icon is hidden.
		TestEqual(TEXT("Hub: no dash charges"), GetDashMaxCharges(), 0);
		TestFalse(TEXT("Hub: the dash input does nothing"), TapDash());
		TestFalse(TEXT("Hub: the dash icon is hidden"), IsDashIconShown());
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// Start Run portal: hub -> town, the run starts when the town loads
// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSStartRunPortalTest, "BanditBaller.Map.StartRunPortal", GSTests::TestFlags)
bool FGSStartRunPortalTest::RunTest(const FString& Parameters)
{
	TSharedRef<TWeakObjectPtr<UWorld>> HubWorld = MakeShared<TWeakObjectPtr<UWorld>>();
	TSharedRef<int32> CashBefore = MakeShared<int32>(0);
	static constexpr int32 ChosenSeed = 4242;

	BeginPIE(this, HubMap);
	Step([this, HubWorld, CashBefore]()
	{
		UWorld* World = GetPIEWorld();
		AGSHubGameMode* Hub = GetHubGameMode();
		AGSStartRunPortal* Portal = nullptr;
		for (TActorIterator<AGSStartRunPortal> It(World); It; ++It)
		{
			Portal = *It;
		}
		if (!TestNotNull(TEXT("Hub GameMode"), Hub) || !TestNotNull(TEXT("A Start Run portal in the hub"), Portal))
		{
			return;
		}
		const AActor* Spot = FindTagged(World, TEXT("MarketExitPortalSpot"));
		TestTrue(TEXT("Portal stands at MarketExitPortalSpot"), Spot && FVector::Dist2D(Portal->GetActorLocation(), Spot->GetActorLocation()) < 50.f);
		TestEqual(TEXT("Portal prompt"), Portal->GetPromptText().ToString(), FString(TEXT("START RUN")));
		TestEqual(TEXT("Portal opens the town (RunMap)"), Hub->GetRunMap().ToSoftObjectPath().GetLongPackageName(), TownMap);

		// gs.Run.Seed in the hub picks the next run's seed.
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("RunSeed"), { FString::FromInt(ChosenSeed) });
		TestEqual(TEXT("gs.Run.Seed in the hub sets the next run's seed"), Hub->GetNextRunSeed(), ChosenSeed);

		// Walk in.
		*HubWorld = World;
		*CashBefore = GetPlayerCash();
		TestFalse(TEXT("No run starting yet"), Hub->IsStartingRun());
		GetPlayer()->TeleportTo(Portal->GetActorLocation() + FVector(0.f, 0.f, 100.f), GetPlayer()->GetActorRotation());
	});
	WaitUntil(this, TEXT("the portal to start the run"), []() { return GetHubGameMode() && GetHubGameMode()->IsStartingRun(); }, 5.0);
	Step([this]()
	{
		const APlayerCameraManager* Camera = GetPC() ? GetPC()->PlayerCameraManager.Get() : nullptr;
		TestTrue(TEXT("Entering the portal fades the screen out"), Camera && Camera->bEnableFading && Camera->FadeColor.Equals(FLinearColor::Black));
		TestFalse(TEXT("A second start is refused while one is under way"), GetHubGameMode()->StartRun(GetPC()));
	});
	WaitForMapTravel(this, HubWorld, TownMap);

	// The run starts when the town loads: the chosen seed, fresh stats, round 1, the cash kept.
	Step([this, CashBefore]()
	{
		AGSGameMode* GameMode = GetGameMode();
		const AGSGameState* GS = GetGameState();
		if (!TestNotNull(TEXT("Town GameMode after the portal"), GameMode) || !TestNotNull(TEXT("GameState"), GS))
		{
			return;
		}
		TestEqual(TEXT("Run seed from gs.Run.Seed in the hub"), GameMode->GetRunSeed(), ChosenSeed);
		TestEqual(TEXT("GameState has the seed"), GS->GetRunSeed(), ChosenSeed);
		TestEqual(TEXT("Round 1"), GS->GetRoundNumber(), 1);
		TestTrue(TEXT("Area is the town"), GS->GetCurrentArea() == EGSArea::Town);
		const UGSRunStats* Stats = GS->GetRunStats();
		TestTrue(TEXT("Fresh run stats"), Stats && Stats->GetTotalKills() == 0 && Stats->GetCashEarned() == 0 && Stats->GetRoundsCleared() == 0);
		TestEqual(TEXT("Cash kept across the map change (profile)"), GetPlayerCash(), *CashBefore);
		TestFalse(TEXT("No safe zone in the town"), GetPlayerASC()->HasMatchingGameplayTag(GSGameplayTags::State_SafeZone));
		UGSDebugLibrary::SetGodMode(GetPC(), true);
	});

	// The first wave spawns around the player (Prompt 61h: round 1 is light cops, 35-60 m out on reachable cells; it has no
	// specials, so the spawn ring of full enemies isn't used).
	WaitUntil(this, TEXT("round 1's first spawns"), []()
	{
		const FGSRoundWave* Wave = GetGameMode() ? GetGameMode()->GetWaveDirector()->FindRoundWave(1) : nullptr;
		return Wave && Wave->CrowdSpawned >= 2;
	}, 20.0);
	Step([this]()
	{
		const UGSWaveDirector* Waves = GetGameMode()->GetWaveDirector();
		const FGSRoundWave* Wave = Waves->FindRoundWave(1);
		const UGSCrowdSubsystem* Crowd = UGSCrowdSubsystem::Get(GetPIEWorld());
		const UGSCrowdSettings* Settings = GetGameMode()->GetCrowdSettings();
		if (!TestNotNull(TEXT("Round 1 open"), Wave) || !TestNotNull(TEXT("Crowd"), Crowd) || !TestNotNull(TEXT("Crowd settings"), Settings))
		{
			return;
		}
		TestEqual(TEXT("Round 1 has no specials"), Wave->Total, 0);
		TestEqual(TEXT("No full enemy"), CountLivingEnemies() + Waves->GetPending(), 0);
		const FVector Feet = GetPlayer()->GetActorLocation() - FVector(0.f, 0.f, GetPlayer()->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
		const AGSMapBoundary* Boundary = AGSMapBoundary::Find(GetPIEWorld());
		float Closest = TNumericLimits<float>::Max();
		float Farthest = 0.f;
		int32 Checked = 0;
		for (int32 i = 0; i < Crowd->GetPositions().Num(); ++i)
		{
			const int32 Id = Crowd->GetCopId(i);
			FVector Center;
			if (!Crowd->IsCopAlive(Id) || Crowd->GetCopRound(Id) != 1 || !Crowd->GetCopCenter(Id, Center))
			{
				continue;
			}
			++Checked;
			const float Dist = FVector::Dist2D(Center, Feet);
			Closest = FMath::Min(Closest, Dist);
			Farthest = FMath::Max(Farthest, Dist);
			TestTrue(TEXT("A light cop on a cell the flow field reaches"), Crowd->GetFlowCost(Center) >= 0);
			TestTrue(TEXT("A light cop inside the boundary"), Boundary && Boundary->IsInside(Center));
		}
		TestTrue(FString::Printf(TEXT("Round 1's light cops placed (%d)"), Checked), Checked >= 2);
		// They start walking at once: a few metres of slack inside the ring.
		TestTrue(FString::Printf(TEXT("Closest light cop %.0f cm >= ring min %.0f (less a few metres walked)"), Closest, Settings->RoundSpawnRingMin),
			Closest >= Settings->RoundSpawnRingMin - 600.f);
		TestTrue(FString::Printf(TEXT("Farthest light cop %.0f cm <= ring max %.0f"), Farthest, Settings->RoundSpawnRingMax),
			Farthest <= Settings->RoundSpawnRingMax + 100.f);
		UGSDebugLibrary::SetGodMode(GetPC(), false);
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// Town layout (300 x 300 m): ground, boundary, NavMesh coverage and connectivity, landmarks, spawns, edges
// ---------------------------------------------------------------------------

namespace GSTests
{
	/** Ground hit straight below (X, Y) from 5 m up (WorldStatic), or false if there is none. */
	bool TraceGround(const UWorld* World, float X, float Y, FVector& OutHit)
	{
		FHitResult Hit;
		const bool bHit = World->LineTraceSingleByObjectType(Hit, FVector(X, Y, 500.f), FVector(X, Y, -500.f), FCollisionObjectQueryParams(ECC_WorldStatic));
		OutHit = Hit.ImpactPoint;
		return bHit;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSTownLayoutTest, "BanditBaller.Map.TownLayout", GSTests::TestFlags)
bool FGSTownLayoutTest::RunTest(const FString& Parameters)
{
	static constexpr float Half = 15000.f; // 300 x 300 m
	struct FEdgeTarget
	{
		FString Name;
		FVector2D Inside;
		FVector2D Out; // launch direction (towards the wall)
	};
	TSharedRef<TArray<FEdgeTarget>> Targets = MakeShared<TArray<FEdgeTarget>>();
	for (const FEdgeTarget& Target : {
		FEdgeTarget{ TEXT("north edge"), FVector2D(2500.f, 14500.f), FVector2D(0.f, 1.f) },
		FEdgeTarget{ TEXT("south edge"), FVector2D(2500.f, -14500.f), FVector2D(0.f, -1.f) },
		FEdgeTarget{ TEXT("east edge"), FVector2D(14500.f, 2500.f), FVector2D(1.f, 0.f) },
		FEdgeTarget{ TEXT("west edge"), FVector2D(-14500.f, 2500.f), FVector2D(-1.f, 0.f) },
		FEdgeTarget{ TEXT("north-east corner"), FVector2D(14400.f, 14400.f), FVector2D(1.f, 1.f) },
		FEdgeTarget{ TEXT("north-west corner"), FVector2D(-14400.f, 14400.f), FVector2D(-1.f, 1.f) },
		FEdgeTarget{ TEXT("south-east corner"), FVector2D(14400.f, -14400.f), FVector2D(1.f, -1.f) },
		FEdgeTarget{ TEXT("south-west corner"), FVector2D(-14400.f, -14400.f), FVector2D(-1.f, -1.f) } })
	{
		Targets->Add(Target);
	}

	BeginPIE(this);
	Step([this, Targets]()
	{
		UWorld* World = GetPIEWorld();
		// The wall runs below happen in game time: 4x faster.
		SpeedUpWorld(4.f);
		GetGameMode()->SetRoundTimerPaused(true);
		RemoveAllEnemies(World);
		UGSDebugLibrary::SetGodMode(GetPC(), true);

		// Boundary 300 x 300 m, ceiling 75 m, centered on the origin.
		const AGSMapBoundary* Boundary = AGSMapBoundary::Find(World);
		if (!TestNotNull(TEXT("Town boundary"), Boundary))
		{
			return;
		}
		TestEqual(TEXT("PlayAreaSize X 30000"), static_cast<float>(Boundary->PlayAreaSize.X), 2.f * Half);
		TestEqual(TEXT("PlayAreaSize Y 30000"), static_cast<float>(Boundary->PlayAreaSize.Y), 2.f * Half);
		TestEqual(TEXT("CeilingHeight 7500"), Boundary->CeilingHeight, 7500.f);
		TestTrue(TEXT("Boundary centered on the origin"), FVector2D(Boundary->GetActorLocation()).IsNearlyZero(1.f));

		// Ground under the whole area, top at Z 0; Kill Z below it.
		for (const FVector2D& P : { FVector2D(0.f, 0.f), FVector2D(14900.f, 14900.f), FVector2D(-14900.f, 14900.f), FVector2D(14900.f, -14900.f),
			FVector2D(-14900.f, -14900.f), FVector2D(14900.f, 0.f), FVector2D(-14900.f, 0.f), FVector2D(0.f, 14900.f), FVector2D(0.f, -14900.f) })
		{
			FVector Hit;
			TestTrue(FString::Printf(TEXT("Ground at (%.0f, %.0f), top at Z 0"), P.X, P.Y), TraceGround(World, P.X, P.Y, Hit) && FMath::IsNearlyEqual(Hit.Z, 0.f, 1.f));
		}
		TestTrue(TEXT("Kill Z below the ground"), World->GetWorldSettings()->KillZ < -1000.f);

		// NavMesh bounds cover the ground.
		bool bNavCovers = false;
		for (TActorIterator<ANavMeshBoundsVolume> It(World); It; ++It)
		{
			const FBox Box = It->GetComponentsBoundingBox(true);
			bNavCovers |= Box.Min.X <= -Half + 1.f && Box.Min.Y <= -Half + 1.f && Box.Max.X >= Half - 1.f && Box.Max.Y >= Half - 1.f && Box.Min.Z < 0.f;
		}
		TestTrue(TEXT("NavMesh bounds cover the 300 m ground"), bNavCovers);

		// A landmark on each side, tall and far out.
		for (const TPair<const TCHAR*, FVector2D>& Side : { TPair<const TCHAR*, FVector2D>(TEXT("Landmark_North"), FVector2D(0.f, 1.f)),
			TPair<const TCHAR*, FVector2D>(TEXT("Landmark_East"), FVector2D(1.f, 0.f)), TPair<const TCHAR*, FVector2D>(TEXT("Landmark_South"), FVector2D(0.f, -1.f)),
			TPair<const TCHAR*, FVector2D>(TEXT("Landmark_West"), FVector2D(-1.f, 0.f)) })
		{
			const AActor* Landmark = FindTagged(World, Side.Key);
			if (TestNotNull(FString::Printf(TEXT("%s placed"), Side.Key), Landmark))
			{
				const FBox Box = Landmark->GetComponentsBoundingBox(true);
				TestTrue(FString::Printf(TEXT("%s is far out on its side"), Side.Key), FVector2D::DotProduct(FVector2D(Landmark->GetActorLocation()), Side.Value) > 11000.f);
				TestTrue(FString::Printf(TEXT("%s stands at least 15 m tall"), Side.Key), Box.Max.Z >= 1500.f);
			}
		}

		// PlayerStart at the center; EnemySpawn fallback points at the new edges, inside, on the NavMesh.
		const APlayerStart* Start = nullptr;
		for (TActorIterator<APlayerStart> It(World); It; ++It)
		{
			Start = *It;
		}
		TestTrue(TEXT("PlayerStart at the center"), Start && FVector2D(Start->GetActorLocation()).Size() < 100.f);
		TestEqual(TEXT("4 EnemySpawn points"), CountTagged(World, TEXT("EnemySpawn")), 4);
		for (TActorIterator<AActor> It(World); It; ++It)
		{
			if (It->ActorHasTag(TEXT("EnemySpawn")))
			{
				const FVector L = It->GetActorLocation();
				TestTrue(FString::Printf(TEXT("%s near the new edge"), *It->GetActorNameOrLabel()), FMath::Max(FMath::Abs(L.X), FMath::Abs(L.Y)) >= 13000.f);
				TestTrue(FString::Printf(TEXT("%s inside the boundary"), *It->GetActorNameOrLabel()), Boundary->IsInside(L, 60.f));
				TestTrue(FString::Printf(TEXT("%s on the NavMesh"), *It->GetActorNameOrLabel()), IsOnNavMesh(World, L));
			}
		}

		// No NavMesh islands on the ground: every ground NavMesh sample on a 5 m grid has a path from the PlayerStart.
		// The grid also probes the inside of closed buildings and the silo (Recast builds a floor inside hollow meshes).
		UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
		const ANavigationData* NavData = NavSys ? NavSys->GetDefaultNavDataInstance(FNavigationSystem::DontCreate) : nullptr;
		FNavLocation StartNav;
		if (!TestNotNull(TEXT("NavMesh data"), NavData) || !TestTrue(TEXT("PlayerStart on the NavMesh"), Start && NavSys->ProjectPointToNavigation(Start->GetActorLocation(), StartNav, FVector(200.f, 200.f, 300.f))))
		{
			return;
		}
		int32 Samples = 0;
		int32 Elevated = 0;
		TArray<FString> Unreachable;
		for (float X = -14500.f; X <= 14500.f; X += 500.f)
		{
			for (float Y = -14500.f; Y <= 14500.f; Y += 500.f)
			{
				FNavLocation P;
				if (!NavSys->ProjectPointToNavigation(FVector(X, Y, 30.f), P, FVector(60.f, 60.f, 80.f)))
				{
					continue; // inside a building or a crate
				}
				if (P.Location.Z > 60.f)
				{
					++Elevated; // a crate top, not the ground
					continue;
				}
				++Samples;
				const FPathFindingQuery Query(nullptr, *NavData, StartNav.Location, P.Location, NavData->GetDefaultQueryFilter());
				if (!NavSys->TestPathSync(Query))
				{
					Unreachable.Add(FString::Printf(TEXT("(%.0f, %.0f)"), X, Y));
				}
			}
		}
		AddInfo(FString::Printf(TEXT("Ground NavMesh: %d samples, %d unreachable, %d elevated skipped"), Samples, Unreachable.Num(), Elevated));
		TestTrue(TEXT("NavMesh covers most of the 300 m ground"), Samples >= 2800);
		TestEqual(FString::Printf(TEXT("No ground NavMesh islands %s"), *FString::Join(Unreachable, TEXT(" "))), Unreachable.Num(), 0);

		// Every edge and corner can be walked to from the center.
		for (const FEdgeTarget& Target : *Targets)
		{
			FNavLocation P;
			const bool bOnNav = NavSys->ProjectPointToNavigation(FVector(Target.Inside, 30.f), P, FVector(300.f, 300.f, 80.f));
			TestTrue(FString::Printf(TEXT("%s: NavMesh there"), *Target.Name), bOnNav);
			TestTrue(FString::Printf(TEXT("%s: path from the center"), *Target.Name),
				bOnNav && NavSys->TestPathSync(FPathFindingQuery(nullptr, *NavData, StartNav.Location, P.Location, NavData->GetDefaultQueryFilter())));
		}
	});

	// Stand at each edge and corner and run into the wall: the player stays inside, on the ground.
	for (int32 Index = 0; Index < Targets->Num(); ++Index)
	{
		Step([Targets, Index]()
		{
			const FEdgeTarget& Target = (*Targets)[Index];
			GetPlayer()->TeleportTo(FVector(Target.Inside, 120.f), FRotator::ZeroRotator);
			GetPlayer()->LaunchCharacter(FVector(Target.Out.GetSafeNormal() * 2500.f, 200.f), true, true);
		});
		WaitWorldSeconds(this, 1.2);
		Step([this, Targets, Index]()
		{
			const FEdgeTarget& Target = (*Targets)[Index];
			const FVector L = GetPlayer()->GetActorLocation();
			const AGSMapBoundary* Boundary = AGSMapBoundary::Find(GetPIEWorld());
			TestTrue(FString::Printf(TEXT("%s: stopped by the boundary"), *Target.Name), Boundary->IsInside(L));
			TestTrue(FString::Printf(TEXT("%s: still on the ground (Z %.0f)"), *Target.Name, L.Z), L.Z > 0.f && L.Z < 300.f);

			// A spawn ring rolled in the corner stays inside: ring points in the ring, or a fallback; all on the NavMesh.
			if (!Target.Name.Contains(TEXT("corner")))
			{
				return;
			}
			const UGSSpawnSettings& Settings = UGSSpawnLocationFinder::GetSettings(GetPIEWorld());
			FGSSpawnSearchStats Stats;
			const TArray<FGSSpawnPoint> Points = UGSSpawnLocationFinder::FindSpawnLocations(GetPC(), 6, &Stats);
			AddInfo(FString::Printf(TEXT("%s spawn ring: %s"), *Target.Name, *Stats.ToString()));
			TestEqual(FString::Printf(TEXT("%s: 6 spawn points"), *Target.Name), Points.Num(), 6);
			for (int32 P = 0; P < Points.Num(); ++P)
			{
				const FGSSpawnPoint& Point = Points[P];
				const FString Name = FString::Printf(TEXT("%s spawn %d"), *Target.Name, P);
				TestTrue(Name + TEXT(" inside the boundary"), Boundary->IsInside(Point.Location, 60.f));
				TestTrue(Name + TEXT(" on the NavMesh"), IsOnNavMesh(GetPIEWorld(), Point.Location));
				const float Distance = FVector::Dist2D(Point.Location, L);
				TestTrue(Name + TEXT(" in the ring (or a fallback)"), Point.bFallback || (Distance >= Settings.MinRadius - 1.f && Distance <= Settings.MaxRadius + 1.f));
			}
		});
	}
	Step([]()
	{
		GetGameMode()->SetRoundTimerPaused(false);
		UGSDebugLibrary::SetGodMode(GetPC(), false);
		RestoreWorldSpeed();
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// Game over: death ends the run (GameOver, wave stopped), the run summary, Return to Market -> the hub
// ---------------------------------------------------------------------------

namespace GSTests
{
	/** "$1,234" as the summary formats cash. */
	FString FormatSummaryCash(int32 Amount)
	{
		return FString::Printf(TEXT("$%s"), *FText::AsNumber(Amount).ToString());
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSRunGameOverTest, "BanditBaller.Run.GameOver", GSTests::TestFlags)
bool FGSRunGameOverTest::RunTest(const FString& Parameters)
{
	struct FGameOverState
	{
		int32 Cash = 0;
		float RunTime = 0.f;
		int32 LivingEnemies = 0;
		int32 SpawnedAtDeath = 0;
		bool bOldThrottle = true;
		bool bSawFadeOut = false;
	};
	TSharedRef<FGameOverState> S = MakeShared<FGameOverState>();
	TSharedRef<TWeakObjectPtr<UWorld>> OldWorld = MakeShared<TWeakObjectPtr<UWorld>>();

	BeginPIE(this);
	Step([this, S]()
	{
		// Real frame rate in the background, so the fade-out is seen before the hub opens.
		UEditorPerformanceSettings* Perf = GetMutableDefault<UEditorPerformanceSettings>();
		S->bOldThrottle = Perf->bThrottleCPUWhenNotForeground;
		Perf->bThrottleCPUWhenNotForeground = false;

		AGSGameMode* GameMode = GetGameMode();
		AGSGameState* GameState = GetGameState();
		UGSRunStats* Stats = GameState ? GameState->GetRunStats() : nullptr;
		UGSProfileSubsystem* Profile = GetProfile();
		AGSPlayerController* PC = GetPC();
		AGSPlayerState* PS = PC ? PC->GetPlayerState<AGSPlayerState>() : nullptr;
		if (!TestNotNull(TEXT("AGSGameMode"), GameMode) || !TestNotNull(TEXT("Run stats"), Stats) || !TestNotNull(TEXT("Profile"), Profile)
			|| !TestNotNull(TEXT("PlayerState"), PS))
		{
			return;
		}
		GameMode->SetRoundTimerPaused(true);
		Profile->ResetProfile();

		// Alive: there is nothing to return from.
		TestFalse(TEXT("Return refused while alive"), GameMode->RequestReturnToHub(PC));
		TestFalse(TEXT("Not returning while alive"), GameMode->IsReturningToHub());
		TestNull(TEXT("No run summary while alive"), PC->GetRunSummaryWidget());

		// Run time formatting.
		TestEqual(TEXT("Run time 0"), UGSRunSummaryWidget::FormatRunTime(0.f).ToString(), FString(TEXT("0:00")));
		TestEqual(TEXT("Run time 65 s"), UGSRunSummaryWidget::FormatRunTime(65.4f).ToString(), FString(TEXT("1:05")));
		TestEqual(TEXT("Run time over an hour"), UGSRunSummaryWidget::FormatRunTime(3725.f).ToString(), FString(TEXT("1:02:05")));

		// Something to summarize: a level-up (its offer picked) and three upgrade stacks by hand, in PreRound.
		GameMode->SetRound(1);
		UGSProgressionComponent* Progression = PS->GetProgressionComponent();
		GameMode->AwardXP(PS, static_cast<float>(Progression->GetXPForNextLevel()), false);
		TestEqual(TEXT("Level 2"), Progression->GetLevel(), 2);
		// Pick a card that can't stop the killing blow below (a Floating Shield or Second Wind would, as designed; the run
		// seed is random, so choice 0 sometimes was one).
		int32 Picked = 0;
		while (PS->GetUpgradeComponent()->HasOpenOffer() && Picked < 10)
		{
			const TArray<FGSUpgradeChoice>& Offer = PS->GetUpgradeComponent()->GetCurrentOffer();
			const int32 Safe = Offer.IndexOfByPredicate([](const FGSUpgradeChoice& C)
			{
				return !C.Upgrade->Effect->IsChildOf(UGSUpgradeEffect_FloatingShield::StaticClass())
					&& !C.Upgrade->Effect->IsChildOf(UGSUpgradeEffect_SecondWind::StaticClass());
			});
			GameMode->ChooseUpgrade(PS, FMath::Max(Safe, 0));
			++Picked;
		}
		TestEqual(TEXT("Its offer picked"), Picked, 1);
		UGSDebugLibrary::ExecuteDebugCommand(PC, TEXT("UpgradeGrant"), { TEXT("Damage"), TEXT("2") });
		UGSDebugLibrary::ExecuteDebugCommand(PC, TEXT("UpgradeGrant"), { TEXT("ExtraJump") });
		TestEqual(TEXT("4 upgrade picks"), PS->GetUpgradeComponent()->GetTotalPicks(), 4);

		// Round 1: two kills (combo 2) and a pickup, then cleared with its bonus.
		GameMode->AdvancePhase(); // -> Combat
		KillTestEnemyAsPlayer(this);
		KillTestEnemyAsPlayer(this);
		GameMode->AwardCash(PC, 25, PC->GetPawn()->GetActorLocation());
		GameMode->AdvancePhase(); // skip: round 1 cleared, bonus paid (the paused round timer holds the roll-over)
		TestEqual(TEXT("Round 1 bonus paid"), Stats->GetLastRoundClearPayout().Round, 1);
		GameMode->SetRoundTimerPaused(false); // -> round 2 starts at once (Prompt 59: no RoundClear or PreRound between rounds)
		TestEqual(TEXT("Round 2 started"), GameMode->GetGameState<AGSGameState>()->GetRoundNumber(), 2);
		TestTrue(TEXT("Round 2 wave running"), GameMode->GetWaveDirector()->IsWaveActive());
	});
	// Let some of round 2's wave spawn (the rest is still to come).
	WaitUntil(this, TEXT("round 2's first enemies"), []() { return GetGameMode() && GetGameMode()->GetWaveDirector()->GetAlive() > 0; }, 10.0);

	// Die: the run is over.
	Step([this, S, OldWorld]()
	{
		AGSGameMode* GameMode = GetGameMode();
		AGSGameState* GameState = GetGameState();
		UGSRunStats* Stats = GameState ? GameState->GetRunStats() : nullptr;
		UGSProfileSubsystem* Profile = GetProfile();
		UGSWaveDirector* Director = GameMode ? GameMode->GetWaveDirector() : nullptr;
		if (!TestNotNull(TEXT("Wave director"), Director) || !Stats || !Profile)
		{
			return;
		}
		TestTrue(TEXT("Enemies still to spawn before the death"), Director->GetRemaining() > Director->GetAlive());

		// An upgrade offer open at the moment of death (it pauses the game) is closed by the game over.
		AGSPlayerState* PS = GetPC()->GetPlayerState<AGSPlayerState>();
		UGSUpgradeComponent* Upgrades = PS->GetUpgradeComponent();
		GameMode->QueueUpgradeOfferForDebug(PS);
		TestTrue(TEXT("Offer open before the death"), Upgrades->HasOpenOffer());
		TestTrue(TEXT("Paused for that offer"), GameMode->IsPausedForUpgradeChoice());

		S->LivingEnemies = CountLivingEnemies();
		S->SpawnedAtDeath = Director->GetSpawned();
		*OldWorld = GetPIEWorld();
		ApplyDamage(GetPlayerASC(), 100000.f);
		TestTrue(TEXT("Player died"), GetPlayerASC()->HasMatchingGameplayTag(GSGameplayTags::State_Dead));
		TestFalse(TEXT("Death closes the open offer"), Upgrades->HasOpenOffer());
		TestFalse(TEXT("Death lifts the offer's pause"), GameMode->IsPausedForUpgradeChoice() || GetPIEWorld()->IsPaused());

		// A level-up after the death (debug XP) still applies its reward but offers nothing.
		UGSProgressionComponent* Progression = PS->GetProgressionComponent();
		GameMode->AwardXP(PS, static_cast<float>(Progression->GetXPForNextLevel()), false);
		TestEqual(TEXT("Level 3 after the death"), Progression->GetLevel(), 3);
		TestFalse(TEXT("No offer after the death"), Upgrades->HasOpenOffer() || Upgrades->GetQueuedOffers() > 0);
		TestFalse(TEXT("No pause after the death"), GetPIEWorld()->IsPaused());

		// GameOver: the wave stops (nothing telegraphing or left to spawn), the living enemies stay, no phase timer.
		TestTrue(TEXT("Death -> GameOver"), GameState->GetRoundPhase() == EGSRoundPhase::GameOver);
		TestEqual(TEXT("Still round 2"), GameState->GetRoundNumber(), 2);
		TestFalse(TEXT("Wave stopped"), Director->IsWaveActive());
		TestEqual(TEXT("Telegraphs cancelled"), Director->GetPending(), 0);
		TestEqual(TEXT("Nothing left to spawn"), Director->GetRemaining(), 0);
		TestEqual(TEXT("Living enemies stay"), CountLivingEnemies(), S->LivingEnemies);
		TestTrue(TEXT("GameOver is untimed"), GameState->GetPhaseEndTime() <= 0.0);
		GameMode->AdvancePhase();
		TestTrue(TEXT("GameOver is final (a skip does nothing)"), GameState->GetRoundPhase() == EGSRoundPhase::GameOver);

		// Run stats end and the profile is saved at death.
		S->RunTime = Stats->GetRunTime();
		S->Cash = Profile->GetCash();
		TestTrue(TEXT("Run time recorded"), S->RunTime > 0.f);
		TestEqual(TEXT("Profile saved at death"), GetSavedCash(*Profile), S->Cash);
		TestEqual(TEXT("1 round cleared"), Stats->GetRoundsCleared(), 1);
		TestEqual(TEXT("Best combo 2"), Stats->GetBestCombo(), 2);
		TestEqual(TEXT("2 kills"), Stats->GetTotalKills(), 2);

		// The run summary replaces the death screen: UI input, cursor, locked at first (R is also reload).
		UGSRunSummaryWidget* Summary = GetRunSummary();
		if (!TestNotNull(TEXT("Run summary shown at death"), Summary))
		{
			return;
		}
		TestTrue(TEXT("Run summary in the viewport"), Summary->IsInViewport());
		TestTrue(TEXT("UI-only input"), IsViewportIgnoringInput());
		TestTrue(TEXT("Cursor shown"), GetPC()->ShouldShowMouseCursor());
		TestTrue(TEXT("Input locked at first"), Summary->IsInputLocked());
		TestTrue(TEXT("R consumed while locked"), Summary->HandleReturnKey(EKeys::R));
		TestFalse(TEXT("R while locked does nothing"), Summary->IsReturnRequested());
		TestFalse(TEXT("Button path refused while locked"), Summary->TryReturnToHub());
		TestFalse(TEXT("Not returning yet"), GameMode->IsReturningToHub());
	});

	// Nothing more happens after the death: no spawns, no clear or bonus, frozen run time, same cash.
	WaitWorldSeconds(this, 3.0);
	Step([this, S]()
	{
		AGSGameMode* GameMode = GetGameMode();
		AGSGameState* GameState = GetGameState();
		UGSRunStats* Stats = GameState ? GameState->GetRunStats() : nullptr;
		UGSProfileSubsystem* Profile = GetProfile();
		if (!GameMode || !Stats || !Profile)
		{
			AddError(TEXT("Lost the run after the death"));
			return;
		}
		UGSWaveDirector* Director = GameMode->GetWaveDirector();
		TestTrue(TEXT("Still GameOver"), GameState->GetRoundPhase() == EGSRoundPhase::GameOver);
		TestEqual(TEXT("No spawns after death"), Director->GetSpawned(), S->SpawnedAtDeath);
		TestEqual(TEXT("No telegraphs after death"), Director->GetPending(), 0);
		TestEqual(TEXT("No new enemies"), CountLivingEnemies(), S->LivingEnemies);
		TestEqual(TEXT("No round clear after death"), Stats->GetLastRoundClearPayout().Round, 1);
		TestEqual(TEXT("Rounds cleared unchanged"), Stats->GetRoundsCleared(), 1);
		TestEqual(TEXT("Run time frozen"), Stats->GetRunTime(), S->RunTime, 0.001f);
		TestEqual(TEXT("No cash after death"), Profile->GetCash(), S->Cash);

		// Killing what's left doesn't clear the round either.
		for (TActorIterator<AGSEnemyCharacter> It(GetPIEWorld()); It; ++It)
		{
			UAbilitySystemComponent* EnemyASC = It->GetAbilitySystemComponent();
			if (EnemyASC && !It->GetHealthComponent()->IsDead())
			{
				ApplyDamage(EnemyASC, GetMaxHealth(EnemyASC) + 100.f);
			}
		}
		TestEqual(TEXT("All enemies dead"), CountLivingEnemies(), 0);
		TestTrue(TEXT("Killing the leftovers: still GameOver"), GameState->GetRoundPhase() == EGSRoundPhase::GameOver);
		TestEqual(TEXT("Killing the leftovers: no bonus"), Stats->GetLastRoundClearPayout().Round, 1);
		TestEqual(TEXT("Killing the leftovers: no cash"), Profile->GetCash(), S->Cash);

		// The summary's lines.
		UGSRunSummaryWidget* Summary = GetRunSummary();
		if (!TestNotNull(TEXT("Run summary still shown"), Summary))
		{
			return;
		}
		TestEqual(TEXT("Rounds cleared line"), Summary->GetRoundsClearedText().ToString(), FString(TEXT("1")));
		TestEqual(TEXT("Level reached (3, with the level-up after the death)"), Stats->GetLevelReached(), 3);
		TestEqual(TEXT("Level reached line follows the stats"), Summary->GetLevelReachedText().ToString(), FString(TEXT("3")));
		TestEqual(TEXT("Kills line"), Summary->GetKillsText().ToString(), FString::FromInt(Stats->GetTotalKills()));
		TestEqual(TEXT("Best combo line"), Summary->GetBestComboText().ToString(), FString(TEXT("2")));
		TestTrue(TEXT("Cash earned has the pickup and the round bonus"), Stats->GetCashEarned() >= 25 + Stats->GetLastRoundClearPayout().GetTotal());
		TestEqual(TEXT("Cash earned line"), Summary->GetCashEarnedText().ToString(), FormatSummaryCash(Stats->GetCashEarned()));
		TestEqual(TEXT("Total cash line"), Summary->GetTotalCashText().ToString(), FormatSummaryCash(Profile->GetCash()));
		TestEqual(TEXT("Run time line"), Summary->GetRunTimeText().ToString(), UGSRunSummaryWidget::FormatRunTime(S->RunTime).ToString());
		TestTrue(TEXT("A run seed"), GameState->GetRunSeed() > 0);
		TestEqual(TEXT("Seed line (no digit grouping)"), Summary->GetSeedText().ToString(), FString::FromInt(GameState->GetRunSeed()));

		// Upgrades: one icon per upgrade in pick order with its stacks, and the same as text. Weapons are listed apart.
		const UGSUpgradeComponent* Upgrades = GetPlayerUpgrades();
		const TArray<FGSUpgradeStack> Stacks = Upgrades->GetUpgradeStacks().FilterByPredicate([](const FGSUpgradeStack& S)
		{
			return S.Upgrade->Category != EGSUpgradeCategory::Weapon;
		});
		TArray<FString> Expected;
		for (const FGSUpgradeStack& Stack : Stacks)
		{
			Expected.Add(FString::Printf(TEXT("%s x%d"), *Stack.Upgrade->DisplayName.ToString(), Stack.Stacks));
		}
		TArray<FString> ExpectedWeapons;
		for (const UGSUpgradeData* Weapon : Upgrades->GetOwnedWeapons())
		{
			ExpectedWeapons.Add(Weapon->DisplayName.ToString());
		}
		TestEqual(TEXT("Weapons line"), Summary->GetWeaponsText().ToString(), ExpectedWeapons.IsEmpty() ? FString(TEXT("None")) : FString::Join(ExpectedWeapons, TEXT(", ")));
		TestEqual(TEXT("Upgrades line"), Summary->GetUpgradesText().ToString(), FString::Join(Expected, TEXT(", ")));
		TestTrue(TEXT("Upgrades line has Damage"), Summary->GetUpgradesText().ToString().Contains(TEXT("Damage x")));
		TestTrue(TEXT("Upgrades line has Extra Jump"), Summary->GetUpgradesText().ToString().Contains(TEXT("Extra Jump x")));
		if (TestEqual(TEXT("One icon per upgrade"), Summary->GetUpgradeIconCount(), Stacks.Num()))
		{
			for (int32 Index = 0; Index < Stacks.Num(); ++Index)
			{
				const UGSUpgradeIconWidget* Icon = Summary->GetUpgradeIcon(Index);
				TestTrue(FString::Printf(TEXT("Icon %d: upgrade and stacks"), Index),
					Icon && Icon->GetUpgrade() == Stacks[Index].Upgrade && Icon->GetStacks() == Stacks[Index].Stacks);
			}
		}

		// Input: unlocked now; a held key's repeats and other keys don't return.
		TestFalse(TEXT("Input unlocked"), Summary->IsInputLocked());
		TestTrue(TEXT("Held R (repeat) consumed"), Summary->HandleReturnKey(EKeys::R, /*bIsRepeat*/ true));
		TestFalse(TEXT("Held R (repeat) does nothing"), Summary->IsReturnRequested());
		TestFalse(TEXT("Space isn't a return key"), Summary->HandleReturnKey(EKeys::SpaceBar));

		// The "Return to Market" button: fade out, then the hub.
		UButton* Button = Cast<UButton>(Summary->GetWidgetFromName(TEXT("ReturnButton")));
		if (!TestNotNull(TEXT("Return to Market button"), Button))
		{
			return;
		}
		Button->OnClicked.Broadcast();
		TestTrue(TEXT("Button asks to return"), Summary->IsReturnRequested());
		TestTrue(TEXT("The GameMode is returning to the hub"), GameMode->IsReturningToHub());
		TestFalse(TEXT("A second press does nothing"), Summary->TryReturnToHub());
		TestFalse(TEXT("A second request is refused"), GameMode->RequestReturnToHub(GetPC()));
		const APlayerCameraManager* Camera = GetPC()->PlayerCameraManager;
		TestTrue(TEXT("The camera fades to black"), Camera && Camera->bEnableFading && Camera->FadeColor == FLinearColor::Black && Camera->FadeAlpha.Y == 1.f);
	});
	WaitUntil(this, TEXT("run summary to fade out (or the hub to open)"), [S, OldWorld]()
	{
		if (GetPIEWorld() != OldWorld->Get())
		{
			return true;
		}
		const UGSRunSummaryWidget* Summary = GetRunSummary();
		S->bSawFadeOut = Summary && Summary->GetScreenOpacity() < 0.99f;
		return S->bSawFadeOut;
	}, 5.0);
	Step([this, S]() { TestTrue(TEXT("The summary fades out before the hub opens"), S->bSawFadeOut); });
	WaitForMapTravel(this, OldWorld, HubMap);

	// The hub: run state is gone (a new world), the cash is kept, game input is back.
	Step([this, S]()
	{
		GetMutableDefault<UEditorPerformanceSettings>()->bThrottleCPUWhenNotForeground = S->bOldThrottle;
		UGSProfileSubsystem* Profile = GetProfile();
		TestNotNull(TEXT("Return to Market opens the hub"), GetHubGameMode());
		TestNull(TEXT("No run in the hub"), GetGameMode());
		if (Profile)
		{
			TestEqual(TEXT("Cash kept in the hub"), Profile->GetCash(), S->Cash);
		}
		TestNull(TEXT("No run summary in the hub"), GetRunSummary());
		TestFalse(TEXT("Game input in the hub"), IsViewportIgnoringInput());
		TestFalse(TEXT("No cursor in the hub"), GetPC()->ShouldShowMouseCursor());
		const APlayerCameraManager* Camera = GetPC()->PlayerCameraManager;
		TestTrue(TEXT("The hub isn't faded"), Camera && Camera->FadeAmount < 0.01f);
		const UGSUpgradeComponent* Upgrades = GetPlayerUpgrades();
		TestEqual(TEXT("No upgrades in the hub (run state rebuilt)"), Upgrades ? Upgrades->GetTotalPicks() : -1, 0);
		if (Profile)
		{
			Profile->ResetProfile(); // leave the test slot empty
		}
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// Same seed, same run: waves, spawn positions (player still), upgrade offers and rerolls
// ---------------------------------------------------------------------------

namespace GSTests
{
	FString DescribeChoices(const UGSUpgradeComponent* Upgrades)
	{
		return FString::JoinBy(Upgrades->GetCurrentChoices(), TEXT("/"), [](const UGSUpgradeData* Upgrade) { return Upgrade->GetName(); });
	}

	/**
	 * Replay the start of a run with Seed, all in one frame so nothing else (enemy AI, drops) draws from the run stream
	 * in between. Rounds 1, 2, 5 and 8 (8 is bought from the budget): every enemy of the wave in spawn order with its
	 * spawn point (all batches run at once). Then a level-up offer, its 3 rerolls, the refused 4th, a pick and the next
	 * offer. Returns one line per item.
	 */
	TArray<FString> ReplayRunStart(int32 Seed)
	{
		TArray<FString> Lines;
		AGSGameMode* GameMode = GetGameMode();
		UGSWaveDirector* Director = GameMode->GetWaveDirector();
		AGSPlayerState* PS = GetPC()->GetPlayerState<AGSPlayerState>();
		const UGSUpgradeComponent* Upgrades = PS->GetUpgradeComponent();

		GameMode->RestartRunWithSeed(Seed);
		for (const int32 Round : { 1, 2, 5, 8 })
		{
			GameMode->SetRound(Round);
			GameMode->AdvancePhase(); // Combat: the wave is bought and shuffled, the first batch telegraphs
			for (int32 Guard = 0; Guard < 100 && Director->GetSpawnQueue().Num() > 0; ++Guard)
			{
				Director->SpawnNextBatchNow();
			}
			Lines.Add(FString::Printf(TEXT("Round %d: %d enemies, %d unplaced"), Round, Director->GetTotal(), Director->GetSpawnQueue().Num()));
			for (const FGSPendingSpawn& Spawn : Director->GetPendingSpawns())
			{
				Lines.Add(FString::Printf(TEXT("  %s at (%.1f, %.1f)"), *GetNameSafe(Spawn.EnemyData), Spawn.Location.X, Spawn.Location.Y));
			}
			// Prompt 61h: its first light cops too (10 placed now, same rules), type and spot.
			Director->SpawnNextCrowdNow(10);
			if (const UGSCrowdSubsystem* Crowd = UGSCrowdSubsystem::Get(GetPIEWorld()))
			{
				for (int32 i = 0; i < Crowd->GetPositions().Num(); ++i)
				{
					const int32 Id = Crowd->GetCopId(i);
					FVector Center;
					if (Crowd->IsCopAlive(Id) && Crowd->GetCopRound(Id) == Round && Crowd->GetCopCenter(Id, Center))
					{
						Lines.Add(FString::Printf(TEXT("  light cop type %d at (%.1f, %.1f)"), Crowd->GetCopType(Id), Center.X, Center.Y));
					}
				}
			}
		}
		GameMode->SetRound(1); // PreRound: the last wave stops

		GameMode->AwardXP(PS, static_cast<float>(PS->GetProgressionComponent()->GetXPForNextLevel()), false);
		Lines.Add(TEXT("Offer: ") + DescribeChoices(Upgrades));
		for (int32 Reroll = 1; Reroll <= 4; ++Reroll)
		{
			const bool bRerolled = GameMode->RerollUpgradeOffer(PS);
			Lines.Add(FString::Printf(TEXT("Reroll %d %s: %s"), Reroll, bRerolled ? TEXT("ok") : TEXT("refused"), *DescribeChoices(Upgrades)));
		}
		GameMode->ChooseUpgrade(PS, 0);
		GameMode->AwardXP(PS, static_cast<float>(PS->GetProgressionComponent()->GetXPForNextLevel()), false);
		Lines.Add(TEXT("Next offer: ") + DescribeChoices(Upgrades));

		GameMode->RestartRunWithSeed(Seed); // drops the open offer (unpauses), back to round 1
		return Lines;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSRunSameSeedTest, "BanditBaller.Run.SameSeedSameRun", GSTests::TestFlags)
bool FGSRunSameSeedTest::RunTest(const FString& Parameters)
{
	BeginPIE(this);
	Step([this]()
	{
		AGSGameMode* GameMode = GetGameMode();
		if (!TestNotNull(TEXT("AGSGameMode"), GameMode) || !TestNotNull(TEXT("Player"), GetPlayer()))
		{
			return;
		}
		GameMode->SetRoundTimerPaused(true);
		const FVector Start = GetPlayer()->GetActorLocation();

		const TArray<FString> A = ReplayRunStart(31337);
		const TArray<FString> B = ReplayRunStart(31337);
		const TArray<FString> C = ReplayRunStart(31338);
		AddInfo(TEXT("Seed 31337:\n") + FString::Join(A, TEXT("\n")));
		TestTrue(TEXT("The player stood still"), GetPlayer()->GetActorLocation().Equals(Start, 1.f));

		// Sanity: four waves fully placed, 3 rerolls then a refused 4th.
		TestEqual(TEXT("Lines recorded"), A.FilterByPredicate([](const FString& Line) { return Line.StartsWith(TEXT("Round ")); }).Num(), 4);
		TestTrue(TEXT("Every enemy got a spawn point"), A.FilterByPredicate([](const FString& Line) { return Line.StartsWith(TEXT("Round ")) && !Line.EndsWith(TEXT(" 0 unplaced")); }).IsEmpty());
		TestTrue(TEXT("Spawn points recorded"), A.FilterByPredicate([](const FString& Line) { return Line.StartsWith(TEXT("  ")); }).Num() >= 30);
		TestEqual(TEXT("Rerolls 1-3 ok"), A.FilterByPredicate([](const FString& Line) { return Line.StartsWith(TEXT("Reroll ")) && Line.Contains(TEXT(" ok: ")); }).Num(), 3);
		TestTrue(TEXT("Reroll 4 refused"), A.ContainsByPredicate([](const FString& Line) { return Line.StartsWith(TEXT("Reroll 4 refused")); }));

		// Same seed: the same run, line for line.
		int32 FirstDifference = INDEX_NONE;
		for (int32 Index = 0; Index < FMath::Max(A.Num(), B.Num()); ++Index)
		{
			if (!A.IsValidIndex(Index) || !B.IsValidIndex(Index) || A[Index] != B[Index])
			{
				FirstDifference = Index;
				break;
			}
		}
		TestEqual(FString::Printf(TEXT("Same seed: same waves, spawn points, offers and rerolls (first difference at line %d: '%s' vs '%s')"), FirstDifference,
			A.IsValidIndex(FirstDifference) ? *A[FirstDifference] : TEXT("-"), B.IsValidIndex(FirstDifference) ? *B[FirstDifference] : TEXT("-")), FirstDifference, static_cast<int32>(INDEX_NONE));
		TestFalse(TEXT("Another seed: another run"), A == C);

		// Prompt 59: a round's wave comes from its own stream (run seed + round), so the same seed gives the same waves
		// however much else drew from the run stream before (kill speed, drops, AI): rounds 1-20 built twice, with
		// 5,000 run-stream draws in between, and again after a restart with the same seed.
		UGSWaveDirector* Director = GameMode->GetWaveDirector();
		auto DescribeWaves = [Director]()
		{
			FString Out;
			for (int32 Round = 1; Round <= 20; ++Round)
			{
				TArray<TObjectPtr<UGSEnemyData>> Queue;
				TArray<uint8> Cops;
				Director->BuildRoundWave(Round, Queue, nullptr, nullptr, &Cops);
				Out += FString::Printf(TEXT("%d:"), Round) + FString::JoinBy(Queue, TEXT(","), [](const TObjectPtr<UGSEnemyData>& D) { return GetNameSafe(D); }) + TEXT("|");
				for (const uint8 Type : Cops)
				{
					Out.AppendChar(TCHAR('0' + Type));
				}
				Out += TEXT(";");
			}
			return Out;
		};
		GameMode->RestartRunWithSeed(31337);
		const FString WavesFirst = DescribeWaves();
		for (int32 Draw = 0; Draw < 5000; ++Draw)
		{
			UGSRunRandom::FRand(GetPC());
		}
		TestEqual(TEXT("Same seed: the same waves after other run-stream draws"), DescribeWaves(), WavesFirst);
		GameMode->RestartRunWithSeed(31337);
		TestEqual(TEXT("Same seed: the same waves in a new run"), DescribeWaves(), WavesFirst);
		GameMode->RestartRunWithSeed(31338);
		TestTrue(TEXT("Another seed: other waves"), DescribeWaves() != WavesFirst);
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// A new run (death -> hub -> Start Run) starts at level 1 with no upgrades but keeps the cash
// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSRunNewRunResetsTest, "BanditBaller.Run.NewRunResets", GSTests::TestFlags)
bool FGSRunNewRunResetsTest::RunTest(const FString& Parameters)
{
	struct FNewRunState
	{
		int32 Cash = 0;
		float BaseMaxHealth = 0.f;
		float BaseDamage = 0.f;
		float BaseMoveSpeed = 0.f;
		int32 RerollsPerRun = 0;
	};
	TSharedRef<FNewRunState> S = MakeShared<FNewRunState>();
	TSharedRef<TWeakObjectPtr<UWorld>> OldWorld = MakeShared<TWeakObjectPtr<UWorld>>();

	BeginPIE(this);
	Step([this, S, OldWorld]()
	{
		AGSGameMode* GameMode = GetGameMode();
		AGSPlayerController* PC = GetPC();
		AGSPlayerState* PS = PC ? PC->GetPlayerState<AGSPlayerState>() : nullptr;
		UGSProfileSubsystem* Profile = GetProfile();
		UAbilitySystemComponent* ASC = GetPlayerASC();
		if (!TestNotNull(TEXT("AGSGameMode"), GameMode) || !TestNotNull(TEXT("PlayerState"), PS) || !TestNotNull(TEXT("Profile"), Profile) || !TestNotNull(TEXT("ASC"), ASC))
		{
			return;
		}
		GameMode->SetRoundTimerPaused(true);
		Profile->ResetProfile();
		S->BaseMaxHealth = GetMaxHealth(ASC);
		S->BaseDamage = ASC->GetNumericAttribute(UGSAttributeSet::GetDamageAttribute());
		S->BaseMoveSpeed = ASC->GetNumericAttribute(UGSAttributeSet::GetMoveSpeedAttribute());
		S->RerollsPerRun = GameMode->GetUpgradePool() ? GameMode->GetUpgradePool()->RerollsPerRun : 0;

		// A run with progress: two level-ups (a reroll, both offers picked), more upgrade stacks, a kill and cash.
		UGSUpgradeComponent* Upgrades = PS->GetUpgradeComponent();
		GameMode->AwardXP(PS, static_cast<float>(GameMode->GetXPCurve()->GetTotalXPToReachLevel(3)), false);
		TestEqual(TEXT("Level 3"), PS->GetProgressionComponent()->GetLevel(), 3);
		TestTrue(TEXT("A reroll used"), GameMode->RerollUpgradeOffer(PS));
		// Pick a card that can't stop the killing blow below (a Floating Shield or Second Wind would, as designed).
		int32 Picked = 0;
		while (Upgrades->HasOpenOffer() && Picked < 10)
		{
			const TArray<FGSUpgradeChoice>& Offer = Upgrades->GetCurrentOffer();
			const int32 Safe = Offer.IndexOfByPredicate([](const FGSUpgradeChoice& C)
			{
				return !C.Upgrade->Effect->IsChildOf(UGSUpgradeEffect_FloatingShield::StaticClass())
					&& !C.Upgrade->Effect->IsChildOf(UGSUpgradeEffect_SecondWind::StaticClass());
			});
			GameMode->ChooseUpgrade(PS, FMath::Max(Safe, 0));
			++Picked;
		}
		TestEqual(TEXT("Both offers picked"), Picked, 2);
		UGSDebugLibrary::ExecuteDebugCommand(PC, TEXT("UpgradeGrant"), { TEXT("ExtraJump"), TEXT("2") });
		UGSDebugLibrary::ExecuteDebugCommand(PC, TEXT("UpgradeGrant"), { TEXT("Damage"), TEXT("2") });
		GameMode->AdvancePhase(); // Combat
		KillTestEnemyAsPlayer(this);
		GameMode->AwardCash(PC, 77, PC->GetPawn()->GetActorLocation());
		TestEqual(TEXT("6 upgrade picks"), Upgrades->GetTotalPicks(), 6);
		TestEqual(TEXT("A reroll spent"), Upgrades->GetRerollsLeft(), S->RerollsPerRun - 1);
		TestTrue(TEXT("Air jumps"), GetPlayer()->JumpMaxCount >= 3);
		TestEqual(TEXT("MaxHealth stacks"), GetMaxHealth(ASC), S->BaseMaxHealth + 20.f, 0.01f);
		TestEqual(TEXT("A kill"), GetGameState()->GetRunStats()->GetTotalKills(), 1);
		S->Cash = Profile->GetCash();
		TestEqual(TEXT("Cash earned"), S->Cash, 77);

		// The run ends.
		*OldWorld = GetPIEWorld();
		ApplyDamage(ASC, 100000.f);
		TestTrue(TEXT("Run over"), IsPhase(EGSRoundPhase::GameOver));
	});
	Step([]() { GetPC()->ServerRequestReturnToHub(); });
	WaitForMapTravel(this, OldWorld, HubMap);
	Step([this, S, OldWorld]()
	{
		AGSHubGameMode* Hub = GetHubGameMode();
		if (!TestNotNull(TEXT("Back in the hub"), Hub))
		{
			return;
		}
		TestEqual(TEXT("Cash in the hub"), GetProfile()->GetCash(), S->Cash);
		*OldWorld = GetPIEWorld();
		TestTrue(TEXT("Start a run from the hub (as the portal does)"), Hub->StartRun(GetPC()));
	});
	WaitForMapTravel(this, OldWorld, TownMap);
	Step([this, S]()
	{
		AGSPlayerState* PS = GetPC()->GetPlayerState<AGSPlayerState>();
		UAbilitySystemComponent* ASC = GetPlayerASC();
		const AGSGameState* GameState = GetGameState();
		const UGSRunStats* Stats = GameState ? GameState->GetRunStats() : nullptr;
		if (!TestNotNull(TEXT("A run again"), GetGameMode()) || !TestNotNull(TEXT("Run stats"), Stats) || !PS || !ASC)
		{
			return;
		}
		const UGSProgressionComponent* Progression = PS->GetProgressionComponent();
		const UGSUpgradeComponent* Upgrades = PS->GetUpgradeComponent();
		TestEqual(TEXT("New run: level 1"), Progression->GetLevel(), 1);
		TestEqual(TEXT("New run: no XP"), Progression->GetTotalXP(), 0);
		TestEqual(TEXT("New run: no upgrades"), Upgrades->GetTotalPicks(), 0);
		TestFalse(TEXT("New run: no offer"), Upgrades->HasOpenOffer() || Upgrades->GetQueuedOffers() > 0);
		TestEqual(TEXT("New run: rerolls restored"), Upgrades->GetRerollsLeft(), S->RerollsPerRun);
		TestEqual(TEXT("New run: ExtraJumps 0"), ASC->GetNumericAttribute(UGSAttributeSet::GetExtraJumpsAttribute()), 0.f, 0.001f);
		TestEqual(TEXT("New run: JumpMaxCount 1"), GetPlayer()->JumpMaxCount, 1);
		TestEqual(TEXT("New run: base Damage"), ASC->GetNumericAttribute(UGSAttributeSet::GetDamageAttribute()), S->BaseDamage, 0.001f);
		TestEqual(TEXT("New run: base MoveSpeed"), ASC->GetNumericAttribute(UGSAttributeSet::GetMoveSpeedAttribute()), S->BaseMoveSpeed, 0.01f);
		TestEqual(TEXT("New run: base MaxHealth"), GetMaxHealth(ASC), S->BaseMaxHealth, 0.01f);
		TestEqual(TEXT("New run: full health"), GetHealth(ASC), S->BaseMaxHealth, 0.01f);
		TestFalse(TEXT("New run: alive"), ASC->HasMatchingGameplayTag(GSGameplayTags::State_Dead));
		TestEqual(TEXT("New run: round 1"), GameState->GetRoundNumber(), 1);
		TestEqual(TEXT("New run: no kills"), Stats->GetTotalKills(), 0);
		TestEqual(TEXT("New run: no cash earned"), Stats->GetCashEarned(), 0);
		TestEqual(TEXT("New run: best combo 0"), Stats->GetBestCombo(), 0);
		TestEqual(TEXT("New run: combo 0"), PS->GetComboComponent()->GetComboCount(), 0);
		TestEqual(TEXT("New run keeps the cash"), GetProfile()->GetCash(), S->Cash);
		if (const UGSHUDWidget* HUD = GetHUD())
		{
			TestEqual(TEXT("New run: HUD level 1"), HUD->GetDisplayedLevel(), 1);
			TestEqual(TEXT("New run: no upgrade icons"), HUD->GetUpgradeIconCount(), 0);
			TestEqual(TEXT("New run: HUD cash"), HUD->GetDisplayedCash(), S->Cash);
		}
		GetProfile()->ResetProfile(); // leave the test slot empty
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// Flat drops: an enemy type drops the same cash and XP in round 1 and round 10
// ---------------------------------------------------------------------------

namespace GSTests
{
	struct FDropRecord
	{
		int32 Cash = 0;
		int32 CashPieces = 0;
		int32 XP = 0;
		int32 XPOrbs = 0;
		float MaxHealth = 0.f;
	};

	/** Spawn a frozen enemy of Type 8 m from the player, end the combo, kill it as the player and add up its drop. */
	FDropRecord KillAndMeasureDrop(FAutomationTestBase* Test, const TCHAR* Type)
	{
		FDropRecord Out;
		UGSCashPickupSubsystem* Pickups = GetCashSubsystem();
		Pickups->ReleaseAll();
		UGSEnemyData* Data = UGSDebugLibrary::FindEnemyData(Type);
		const FVector PlayerAt = GetPlayer()->GetActorLocation();
		AGSEnemyCharacter* Enemy = Data ? AGSEnemyCharacter::SpawnEnemy(GetPIEWorld(), Data, PlayerAt + GetPlayer()->GetActorForwardVector() * 800.f, PlayerAt) : nullptr;
		if (!Test->TestNotNull(FString::Printf(TEXT("Spawned a %s"), Type), Enemy))
		{
			return Out;
		}
		if (AAIController* AIC = Cast<AAIController>(Enemy->GetController()))
		{
			if (UBrainComponent* Brain = AIC->GetBrainComponent())
			{
				Brain->StopLogic(TEXT("Drop test"));
			}
		}
		Out.MaxHealth = GetMaxHealth(Enemy->GetAbilitySystemComponent());
		if (UGSComboComponent* Combo = GetPlayerCombo())
		{
			Combo->EndCombo(EGSComboEndReason::Reset); // no combo multiplier on this kill
		}
		ApplyDamage(Enemy->GetAbilitySystemComponent(), 1000000.f, GetPlayerASC());
		for (const AGSCashPickup* Pickup : Pickups->GetActivePickups())
		{
			if (Pickup && Pickup->IsXPOrb())
			{
				Out.XP += Pickup->GetValue();
				++Out.XPOrbs;
			}
			else if (Pickup && Pickup->IsCash()) // a health orb (a chance per kill) isn't part of the flat drop
			{
				Out.Cash += Pickup->GetValue();
				++Out.CashPieces;
			}
		}
		Pickups->ReleaseAll();
		return Out;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSFlatDropsTest, "BanditBaller.Economy.FlatDropsPerRound", GSTests::TestFlags)
bool FGSFlatDropsTest::RunTest(const FString& Parameters)
{
	BeginPIE(this);
	Step([this]()
	{
		AGSGameMode* GameMode = GetGameMode();
		if (!TestNotNull(TEXT("AGSGameMode"), GameMode))
		{
			return;
		}
		GameMode->SetRoundTimerPaused(true);
		for (const TCHAR* Type : { TEXT("BeatCop"), TEXT("PatrolOfficer") })
		{
			const UGSEnemyData* Data = UGSDebugLibrary::FindEnemyData(Type);
			if (!TestNotNull(FString::Printf(TEXT("%s data"), Type), Data))
			{
				continue;
			}
			GameMode->SetRound(1);
			const FDropRecord Round1 = KillAndMeasureDrop(this, Type);
			GameMode->SetRound(10);
			const FDropRecord Round10 = KillAndMeasureDrop(this, Type);
			AddInfo(FString::Printf(TEXT("%s: round 1 HP %.0f, $%d in %d pieces, %d XP | round 10 HP %.0f, $%d in %d pieces, %d XP"), Type,
				Round1.MaxHealth, Round1.Cash, Round1.CashPieces, Round1.XP, Round10.MaxHealth, Round10.Cash, Round10.CashPieces, Round10.XP));

			TestTrue(FString::Printf(TEXT("%s: round 10 is tougher (round scaling applies)"), Type), Round10.MaxHealth > Round1.MaxHealth);
			TestEqual(FString::Printf(TEXT("%s: round 1 drops CashValue"), Type), Round1.Cash, Data->CashValue);
			TestEqual(FString::Printf(TEXT("%s: round 10 drops the same cash"), Type), Round10.Cash, Round1.Cash);
			TestEqual(FString::Printf(TEXT("%s: same cash pieces"), Type), Round10.CashPieces, Round1.CashPieces);
			TestEqual(FString::Printf(TEXT("%s: one XP orb in round 1"), Type), Round1.XPOrbs, 1);
			TestEqual(FString::Printf(TEXT("%s: one XP orb in round 10"), Type), Round10.XPOrbs, 1);
			TestEqual(FString::Printf(TEXT("%s: round 1 orb is XPValue"), Type), Round1.XP, Data->XPValue);
			TestEqual(FString::Printf(TEXT("%s: round 10 orb is the same XP"), Type), Round10.XP, Round1.XP);
		}
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// Health orbs (Prompt 35b)
// ---------------------------------------------------------------------------

namespace GSTests
{
	AGSCashPickup* FindActiveHealthOrb()
	{
		for (AGSCashPickup* Pickup : GetCashSubsystem()->GetActivePickups())
		{
			if (Pickup && Pickup->IsHealthOrb())
			{
				return Pickup;
			}
		}
		return nullptr;
	}

	int32 CountMagnetizedHealthOrbs()
	{
		int32 Count = 0;
		for (const AGSCashPickup* Pickup : GetCashSubsystem()->GetActivePickups())
		{
			Count += (Pickup && Pickup->IsHealthOrb() && Pickup->IsMagnetized()) ? 1 : 0;
		}
		return Count;
	}

	/** A frozen BeatCop at Location (no AI, no movement), for blast and kill-credit checks. */
	AGSEnemyCharacter* SpawnFrozenMeleeAt(FAutomationTestBase* Test, const FVector& Location)
	{
		UGSEnemyData* Data = UGSDebugLibrary::FindEnemyData(TEXT("BeatCop"));
		AGSEnemyCharacter* Enemy = Data ? AGSEnemyCharacter::SpawnEnemy(GetPIEWorld(), Data, Location, GetPlayer()->GetActorLocation()) : nullptr;
		if (!Test->TestNotNull(TEXT("Spawned a frozen BeatCop"), Enemy))
		{
			return nullptr;
		}
		if (AAIController* AIC = Cast<AAIController>(Enemy->GetController()))
		{
			if (UBrainComponent* Brain = AIC->GetBrainComponent())
			{
				Brain->StopLogic(TEXT("Health orb test"));
			}
			AIC->StopMovement();
		}
		Enemy->GetCharacterMovement()->DisableMovement();
		return Enemy;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSHealthOrbsTest, "BanditBaller.Economy.HealthOrbs", GSTests::TestFlags)
bool FGSHealthOrbsTest::RunTest(const FString& Parameters)
{
	struct FHealState
	{
		FVector PlayerHome = FVector(0.f, 0.f, 100.f);
		FVector EnemyAt = FVector(1000.f, 0.f, 0.f);
		FVector DropOrigin = FVector::ZeroVector;
		int32 CashValue = 0;
		int32 HealAmount = 0;
		int32 DroppedBefore = 0;
		int32 CollectedBefore = 0;
	};
	TSharedRef<FHealState> S = MakeShared<FHealState>();

	BeginPIE(this);

	// Settings, then chance 0 never drops and chance 1 always drops (enemies killed by the player, out of reach).
	Step([this, S]()
	{
		AGSGameMode* GameMode = GetGameMode();
		const UGSCashSettings* Settings = GameMode->GetCashSettings();
		if (!TestNotNull(TEXT("Pickup settings (DA_CashSettings)"), Settings))
		{
			return;
		}
		SpeedUpWorld(4.f); // tosses, magnet flights and the waits run in game time
		GameMode->SetRoundTimerPaused(true);
		GameMode->RestartRunWithSeed(351);
		RemoveAllEnemies(GetPIEWorld());
		GetPlayer()->TeleportTo(S->PlayerHome, FRotator::ZeroRotator);
		// The kills' XP orbs must not level the player up (a level-up pauses the game and heals).
		GetPlayerASC()->SetNumericAttributeBase(UGSAttributeSet::GetXPGainAttribute(), 0.f);

		TestEqual(TEXT("DropChance 20%"), Settings->HealthOrbDropChance, 0.2f, 0.0001f);
		TestEqual(TEXT("Drop chance read from the settings"), GameMode->GetHealthOrbDropChance(), 0.2f, 0.0001f);
		TestEqual(TEXT("HealAmount 15"), Settings->HealthOrbHealAmount, 15);
		TestEqual(TEXT("Health orbs never expire by default"), Settings->HealthOrbLifetime, 0.f);
		TestTrue(TEXT("Health orb look: mesh + material"), Settings->HealthOrbLook.Mesh && Settings->HealthOrbLook.Material);
		TestTrue(TEXT("Its own material, not the XP orb's"), Settings->HealthOrbLook.Material != Settings->XPOrbLook.Material);
		TestTrue(TEXT("Larger than the XP orb"), Settings->HealthOrbLook.Scale.X > Settings->XPOrbLook.Scale.X);
		TestNotNull(TEXT("Placeholder pickup sound"), Settings->HealthOrbSound.Get());
		const UGSUpgradeData* Magnet = UGSDebugLibrary::FindUpgradeData(TEXT("Magnet"));
		TestTrue(TEXT("Magnet card mentions health orbs"), Magnet && Magnet->GetFormattedDescription().ToString().Contains(TEXT("health")));
		S->HealAmount = Settings->HealthOrbHealAmount;

		UGSCashPickupSubsystem* Pickups = GetCashSubsystem();
		S->DroppedBefore = Pickups->GetNumHealthOrbsDropped();
		GameMode->SetHealthOrbDropChanceOverride(0.f);
		for (int32 Index = 0; Index < 10; ++Index)
		{
			KillEnemyForCash(this, S->EnemyAt, S->DropOrigin, S->CashValue);
		}
		TestEqual(TEXT("Chance 0: 10 kills, no health orb"), Pickups->GetNumHealthOrbsDropped(), S->DroppedBefore);
		TestEqual(TEXT("Chance 0: none on the ground"), Pickups->GetNumActiveOfKind(EGSPickupKind::Health), 0);

		GameMode->SetHealthOrbDropChanceOverride(1.f);
		for (int32 Index = 0; Index < 5; ++Index)
		{
			KillEnemyForCash(this, S->EnemyAt, S->DropOrigin, S->CashValue);
		}
		TestEqual(TEXT("Chance 1: 5 kills, 5 health orbs"), Pickups->GetNumHealthOrbsDropped(), S->DroppedBefore + 5);
		TestEqual(TEXT("Chance 1: 5 on the ground"), Pickups->GetNumActiveOfKind(EGSPickupKind::Health), 5);

		// One orb for the next checks.
		Pickups->ReleaseAll();
		KillEnemyForCash(this, S->EnemyAt, S->DropOrigin, S->CashValue);
		const AGSCashPickup* Orb = FindActiveHealthOrb();
		if (TestNotNull(TEXT("Health orb"), Orb))
		{
			TestEqual(TEXT("Orb worth HealAmount"), Orb->GetValue(), S->HealAmount);
			TestEqual(TEXT("Orb has no expiry"), Orb->GetExpireAtServerTime(), 0.0);
			TestTrue(TEXT("Orb uses the health orb mesh"), Orb->GetMesh()->GetStaticMesh() == Settings->HealthOrbLook.Mesh);
			TestTrue(TEXT("Orb uses M_HealthOrb"), Orb->GetMesh()->GetMaterial(0) == Settings->HealthOrbLook.Material);
			TestFalse(TEXT("Orb is visible"), Orb->IsHidden());
		}
	});
	WaitWorldSeconds(this, 0.6); // the toss lands

	// Full health: standing on it, the orb isn't attracted or collected.
	Step([this, S]()
	{
		const AGSCashPickup* Orb = FindActiveHealthOrb();
		TestEqual(TEXT("Player at full health"), GetHealth(GetPlayerASC()), GetMaxHealth(GetPlayerASC()));
		if (Orb)
		{
			GetPlayer()->TeleportTo(Orb->GetActorLocation() + FVector(-60.f, 0.f, 60.f), FRotator::ZeroRotator);
		}
		S->CollectedBefore = GetCashSubsystem()->GetNumHealthOrbsCollected();
	});
	WaitWorldSeconds(this, 1.5);
	Step([this, S]()
	{
		TestEqual(TEXT("Full health: the orb stays"), GetCashSubsystem()->GetNumActiveOfKind(EGSPickupKind::Health), 1);
		TestEqual(TEXT("Full health: not attracted"), CountMagnetizedHealthOrbs(), 0);
		TestEqual(TEXT("Full health: not collected"), GetCashSubsystem()->GetNumHealthOrbsCollected(), S->CollectedBefore);

		// Hurt: 100 -> 60, and the orb comes in.
		ApplyDamage(GetPlayerASC(), 40.f);
		TestEqual(TEXT("Hurt to 60"), GetHealth(GetPlayerASC()), GetMaxHealth(GetPlayerASC()) - 40.f, 0.01f);
	});
	WaitUntil(this, TEXT("the orb to be collected once hurt"), []() { return GetCashSubsystem()->GetNumActiveOfKind(EGSPickupKind::Health) == 0; }, 10.0);
	Step([this, S]()
	{
		UAbilitySystemComponent* ASC = GetPlayerASC();
		TestEqual(TEXT("Healed HealAmount"), GetHealth(ASC), GetMaxHealth(ASC) - 40.f + S->HealAmount, 0.01f);
		TestEqual(TEXT("Counted as collected"), GetCashSubsystem()->GetNumHealthOrbsCollected(), S->CollectedBefore + 1);
		const UGSRunStats* Stats = GetGameState()->GetRunStats();
		TestEqual(TEXT("Run stats: 1 health orb"), Stats->GetHealthOrbsCollected(), 1);
		TestEqual(TEXT("Run stats: healed HealAmount"), Stats->GetHealthHealedByOrbs(), static_cast<float>(S->HealAmount), 0.01f);
		const UGSHUDWidget* HUD = GetPC()->GetGSHUD();
		TestTrue(TEXT("Green +N popup"), HUD && HUD->GetActiveHealthPopupTotal() >= S->HealAmount);

		// gs.HealthOrb.Spawn 2 at 75/100: 15 + 10, never above MaxHealth.
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("HealthOrbSpawn"), { TEXT("2") });
		TestEqual(TEXT("gs.HealthOrb.Spawn 2 drops 2"), GetCashSubsystem()->GetNumActiveOfKind(EGSPickupKind::Health), 2);
	});
	WaitUntil(this, TEXT("the spawned orbs to be collected"), []() { return GetCashSubsystem()->GetNumActiveOfKind(EGSPickupKind::Health) == 0; }, 10.0);
	Step([this, S]()
	{
		UAbilitySystemComponent* ASC = GetPlayerASC();
		TestEqual(TEXT("Never above MaxHealth"), GetHealth(ASC), GetMaxHealth(ASC), 0.01f);
		const UGSRunStats* Stats = GetGameState()->GetRunStats();
		TestEqual(TEXT("Run stats: 3 health orbs"), Stats->GetHealthOrbsCollected(), 3);
		TestEqual(TEXT("Run stats: only the health actually healed (40)"), Stats->GetHealthHealedByOrbs(), 40.f, 0.01f);

		// At full health a spawned orb waits on the ground.
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("HealthOrbSpawn"), {});
	});
	WaitWorldSeconds(this, 1.5);
	Step([this, S]()
	{
		TestEqual(TEXT("Full health: the spawned orb waits"), GetCashSubsystem()->GetNumActiveOfKind(EGSPickupKind::Health), 1);
		TestEqual(TEXT("Full health: not attracted"), CountMagnetizedHealthOrbs(), 0);

		// A round clear's vacuum collects it anyway; the heal over MaxHealth is lost.
		VacuumAllPickups(); // what a round's clear does (Prompt 59: no RoundClear phase)
		TestEqual(TEXT("Vacuum: the orb flies to the player"), CountMagnetizedHealthOrbs(), 1);
	});
	WaitUntil(this, TEXT("the vacuumed health orb to arrive"), []() { return GetCashSubsystem()->GetNumActiveOfKind(EGSPickupKind::Health) == 0; }, 10.0);
	Step([this, S]()
	{
		UAbilitySystemComponent* ASC = GetPlayerASC();
		TestEqual(TEXT("Vacuum: still at MaxHealth"), GetHealth(ASC), GetMaxHealth(ASC), 0.01f);
		const UGSRunStats* Stats = GetGameState()->GetRunStats();
		TestEqual(TEXT("Vacuum: collected (4 orbs)"), Stats->GetHealthOrbsCollected(), 4);
		TestEqual(TEXT("Vacuum: nothing healed over MaxHealth"), Stats->GetHealthHealedByOrbs(), 40.f, 0.01f);

		// Kill credit: a blast kill (Powder Keg) drops one too; a kill that isn't the player's doesn't.
		AGSGameMode* GameMode = GetGameMode();
		GameMode->SetRound(1);
		GameMode->SetRoundTimerPaused(true);
		GetPlayer()->TeleportTo(S->PlayerHome, FRotator::ZeroRotator);
		UGSCashPickupSubsystem* Pickups = GetCashSubsystem();
		Pickups->ReleaseAll();

		AGSEnemyCharacter* Other = SpawnFrozenMeleeAt(this, FVector(1000.f, 800.f, 0.f));
		if (Other)
		{
			ApplyDamage(Other->GetAbilitySystemComponent(), 100000.f); // its own damage: not the player's kill
			TestTrue(TEXT("Non-player kill died"), Other->GetHealthComponent()->IsDead());
		}
		TestEqual(TEXT("A kill that isn't the player's drops no health orb"), Pickups->GetNumActiveOfKind(EGSPickupKind::Health), 0);

		// Powder Keg x34: every kill explodes (100%), so the shot kill's blast surely kills the neighbour.
		TestEqual(TEXT("Powder Keg x34"), UGSDebugLibrary::GrantUpgradeTo(GetPC(), TEXT("PowderKeg"), 34), 34);
		AGSEnemyCharacter* Neighbour = SpawnFrozenMeleeAt(this, S->EnemyAt + FVector(0.f, 150.f, 0.f));
		if (Neighbour)
		{
			Neighbour->GetAbilitySystemComponent()->SetNumericAttributeBase(UGSAttributeSet::GetHealthAttribute(), 20.f);
		}
		KillEnemyForCash(this, S->EnemyAt, S->DropOrigin, S->CashValue);
		TestTrue(TEXT("The blast killed the neighbour"), Neighbour && Neighbour->GetHealthComponent()->IsDead());
		TestEqual(TEXT("Shot kill + blast kill: 2 health orbs"), Pickups->GetNumActiveOfKind(EGSPickupKind::Health), 2);

		// A new run clears health orbs on the ground and the run stats.
		GameMode->RestartRunWithSeed(352);
		TestEqual(TEXT("New run clears health orbs"), Pickups->GetNumActiveOfKind(EGSPickupKind::Health), 0);
		TestEqual(TEXT("New run: 0 orbs collected"), GetGameState()->GetRunStats()->GetHealthOrbsCollected(), 0);
		TestEqual(TEXT("New run: 0 healed"), GetGameState()->GetRunStats()->GetHealthHealedByOrbs(), 0.f);

		// A dead player collects nothing.
		GetPlayerASC()->SetNumericAttributeBase(UGSAttributeSet::GetXPGainAttribute(), 0.f);
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("HealthOrbSpawn"), {});
		ApplyDamage(GetPlayerASC(), 100000.f);
		TestTrue(TEXT("Player is dead"), GetPlayerASC()->HasMatchingGameplayTag(GSGameplayTags::State_Dead));
	});
	WaitWorldSeconds(this, 1.5);
	Step([this]()
	{
		TestEqual(TEXT("Dead player: the orb stays"), GetCashSubsystem()->GetNumActiveOfKind(EGSPickupKind::Health), 1);
		TestEqual(TEXT("Dead player: nothing collected"), GetGameState()->GetRunStats()->GetHealthOrbsCollected(), 0);
		GetGameMode()->SetHealthOrbDropChanceOverride(-1.f);
		RestoreWorldSpeed();
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// Floating Shield (Prompt 36): shields block whole hits in the damage path, each recharges on its own, dash first
// ---------------------------------------------------------------------------

namespace GSTests
{
	UGSShieldComponent* GetPlayerShields()
	{
		const AGSPlayerState* PS = GetPC() ? GetPC()->GetPlayerState<AGSPlayerState>() : nullptr;
		return PS ? PS->GetShieldComponent() : nullptr;
	}

	UGSFloatingShieldsComponent* GetShieldVisuals()
	{
		const AGSCharacter* Player = GetPlayer();
		return Player ? Player->GetFloatingShields() : nullptr;
	}

	/** An enemy of Type at Location facing the player, AI and movement stopped (its attacks fire straight ahead). */
	AGSEnemyCharacter* SpawnFrozenEnemyFacingPlayer(const TCHAR* Type, const FVector& Location)
	{
		AGSEnemyCharacter* Enemy = AGSEnemyCharacter::SpawnEnemy(GetPIEWorld(), UGSDebugLibrary::FindEnemyData(Type), Location,
			GetPlayer()->GetActorLocation());
		if (!Enemy)
		{
			return nullptr;
		}
		if (AAIController* AIC = Cast<AAIController>(Enemy->GetController()))
		{
			if (UBrainComponent* Brain = AIC->GetBrainComponent())
			{
				Brain->StopLogic(TEXT("Shield test"));
			}
			AIC->StopMovement();
		}
		Enemy->GetCharacterMovement()->DisableMovement();
		const FVector ToPlayer = (GetPlayer()->GetActorLocation() - Enemy->GetActorLocation()).GetSafeNormal2D();
		Enemy->SetActorRotation(ToPlayer.Rotation());
		return Enemy;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSFloatingShieldTest, "BanditBaller.Upgrades.FloatingShield", GSTests::TestFlags)
bool FGSFloatingShieldTest::RunTest(const FString& Parameters)
{
	struct FShieldState
	{
		TWeakObjectPtr<AGSEnemyCharacter> Attacker;
		float Health = 0.f;
		float DamageTakenBefore = 0.f;
		double Block1Time = 0.0;
		double Block2Time = 0.0;
		int32 BlockedBefore = 0;
	};
	TSharedRef<FShieldState> S = MakeShared<FShieldState>();
	const FVector PlayerHome(0.f, 0.f, 100.f);
	auto Now = []() { return GetPIEWorld() ? GetPIEWorld()->GetTimeSeconds() : 0.0; };
	auto AttackerASC = [S]() { return S->Attacker.IsValid() ? S->Attacker->GetAbilitySystemComponent() : nullptr; };

	BeginPIE(this);

	// Data; no shields: a hit takes Health. Then two shields (console).
	Step([this, S, PlayerHome, AttackerASC]()
	{
		SpeedUpWorld(4.f);
		AGSGameMode* GameMode = GetGameMode();
		GameMode->SetRoundTimerPaused(true);
		GameMode->SetHealthOrbDropChanceOverride(0.f);
		GetPlayer()->TeleportTo(PlayerHome, FRotator::ZeroRotator);

		const UGSUpgradeData* Upgrade = UGSDebugLibrary::FindUpgradeData(TEXT("FloatingShield"));
		if (TestNotNull(TEXT("DA_Upgrade_FloatingShield exists"), Upgrade))
		{
			TestTrue(TEXT("Floating Shield is an Ability"), Upgrade->Category == EGSUpgradeCategory::Ability);
			TestTrue(TEXT("Effect is GE_Upgrade_FloatingShield"), Upgrade->Effect && Upgrade->Effect->IsChildOf(UGSUpgradeEffect_FloatingShield::StaticClass()));
			TestTrue(FString::Printf(TEXT("Card says +1 shield: %s"), *Upgrade->FormatValueText(Upgrade->BaseValue).ToString()),
				Upgrade->FormatValueText(Upgrade->BaseValue).ToString().Contains(TEXT("+1")));
			const UGSUpgradePool* Pool = GameMode->GetUpgradePool();
			TestTrue(TEXT("Floating Shield is in DA_UpgradePool"), Pool && Pool->Upgrades.Contains(Upgrade));
		}
		const UGSCombatSettings* Combat = GameMode->GetCombatSettings();
		TestTrue(TEXT("ShieldCooldown 10 s"), Combat && FMath::IsNearlyEqual(Combat->ShieldCooldown, 10.f));

		UGSShieldComponent* Shields = GetPlayerShields();
		UGSFloatingShieldsComponent* Visuals = GetShieldVisuals();
		if (!TestNotNull(TEXT("Shield component on the PlayerState"), Shields) || !TestNotNull(TEXT("Shield visuals on the character"), Visuals))
		{
			return;
		}
		TestEqual(TEXT("Shields start at 0"), GetAttr(UGSAttributeSet::GetShieldsAttribute()), 0.f, 0.001f);
		TestEqual(TEXT("No shields"), Shields->GetNumShields(), 0);
		TestEqual(TEXT("No shield meshes"), Visuals->GetNumShieldMeshes(), 0);

		S->Attacker = SpawnFrozenCop(FVector(-600.f, 0.f, 0.f));
		const float Before = GetHealth(GetPlayerASC());
		ApplyDamage(GetPlayerASC(), 10.f, AttackerASC());
		TestEqual(TEXT("No shield: the hit takes Health"), GetHealth(GetPlayerASC()), Before - 10.f, 0.01f);
		TestEqual(TEXT("No shield: nothing blocked"), Shields->GetHitsBlocked(), 0);

		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("FloatingShield"), TEXT("2") });
		TestEqual(TEXT("Shields 2"), GetAttr(UGSAttributeSet::GetShieldsAttribute()), 2.f, 0.001f);
		TestEqual(TEXT("Two shields"), Shields->GetNumShields(), 2);
		TestEqual(TEXT("Both ready"), Shields->GetNumReady(), 2);
	});
	WaitFrames(this, 2);

	// The visuals: two discs at chest height, evenly spaced, no collision.
	Step([this]()
	{
		const UGSFloatingShieldsComponent* Visuals = GetShieldVisuals();
		TestEqual(TEXT("Two shield meshes"), Visuals->GetNumShieldMeshes(), 2);
		const FVector Center = GetPlayer()->GetActorLocation();
		TArray<float> Yaws;
		for (int32 i = 0; i < Visuals->GetNumShieldMeshes(); ++i)
		{
			const UStaticMeshComponent* Mesh = Visuals->GetShieldMesh(i);
			if (!TestNotNull(FString::Printf(TEXT("Shield mesh %d"), i), Mesh))
			{
				return;
			}
			TestNotNull(TEXT("Placeholder mesh set (BP_GSCharacter)"), Mesh->GetStaticMesh().Get());
			TestTrue(TEXT("Shown while ready"), Visuals->IsShieldShown(i));
			TestEqual(TEXT("No collision"), static_cast<int32>(Mesh->GetCollisionEnabled()), static_cast<int32>(ECollisionEnabled::NoCollision));
			const FVector Offset = Mesh->GetComponentLocation() - Center;
			TestEqual(TEXT("On the orbit"), static_cast<float>(Offset.Size2D()), Visuals->GetOrbitRadius(), 1.f);
			TestEqual(TEXT("At chest height"), static_cast<float>(Offset.Z), Visuals->GetHeight(), 1.f);
			Yaws.Add(FMath::RadiansToDegrees(FMath::Atan2(Offset.Y, Offset.X)));
		}
		if (Yaws.Num() == 2)
		{
			const float Apart = FMath::Abs(FMath::FindDeltaAngleDegrees(Yaws[0], Yaws[1]));
			TestEqual(TEXT("Two shields 180 degrees apart"), Apart, 180.f, 1.f);
		}

		// Dash invulnerability comes first: the hit is blocked without using a shield. (Prompt 61d: the dash is earned; one
		// Dash Charge pick gives the charge.)
		GrantFirstDashCharge(this);
		TapInput(GSGameplayTags::Ability_Dash);
	});
	WaitUntil(this, TEXT("dash i-frames"), []() { return GetPlayerASC()->HasMatchingGameplayTag(GSGameplayTags::State_Invulnerable); });
	Step([this, S, AttackerASC]()
	{
		const float Before = GetHealth(GetPlayerASC());
		ApplyDamage(GetPlayerASC(), 25.f, AttackerASC());
		TestEqual(TEXT("Dash i-frames: no Health lost"), GetHealth(GetPlayerASC()), Before, 0.01f);
		TestEqual(TEXT("Dash i-frames: no shield used"), GetPlayerShields()->GetNumReady(), 2);
		TestEqual(TEXT("Dash i-frames: nothing blocked by a shield"), GetPlayerShields()->GetHitsBlocked(), 0);
	});
	WaitUntil(this, TEXT("dash i-frames to end"), []() { return !GetPlayerASC()->HasMatchingGameplayTag(GSGameplayTags::State_Invulnerable); });

	// Block 1: the whole hit is cancelled; one shield goes. A blocked hit isn't damage taken (combo, stats).
	Step([this, S, Now, AttackerASC]()
	{
		UGSShieldComponent* Shields = GetPlayerShields();
		KillTestEnemyAsPlayer(this); // start a combo
		UGSComboComponent* Combo = GetPlayerCombo();
		const int32 ComboBefore = Combo->GetComboCount();
		TestTrue(TEXT("A combo is running"), ComboBefore > 0);
		S->Health = GetHealth(GetPlayerASC());
		S->DamageTakenBefore = GetGameState()->GetRunStats()->GetDamageTaken();

		ApplyDamage(GetPlayerASC(), 25.f, AttackerASC());
		S->Block1Time = Now();
		TestEqual(TEXT("Block 1: no Health lost"), GetHealth(GetPlayerASC()), S->Health, 0.01f);
		TestEqual(TEXT("Block 1: one shield left"), Shields->GetNumReady(), 1);
		TestFalse(TEXT("Block 1: the first shield went"), Shields->IsShieldReady(0));
		TestEqual(TEXT("Block 1: back in 10 s"), Shields->GetCooldownRemaining(0), 10.f, 0.01f);
		TestEqual(TEXT("Block 1: counted"), Shields->GetHitsBlocked(), 1);
		TestEqual(TEXT("Block 1: no damage taken in run stats"), GetGameState()->GetRunStats()->GetDamageTaken(), S->DamageTakenBefore, 0.01f);
		TestEqual(TEXT("Block 1: the combo goes on"), Combo->GetComboCount(), ComboBefore);
		TestEqual(TEXT("Block 1: the block flash was shown"), GetShieldVisuals()->GetBlocksShown(), 1);
	});
	WaitWorldSeconds(this, 0.5);
	Step([this]()
	{
		const UGSFloatingShieldsComponent* Visuals = GetShieldVisuals();
		TestFalse(TEXT("The blocked shield is gone"), Visuals->IsShieldShown(0));
		TestTrue(TEXT("The other shield is still there"), Visuals->IsShieldShown(1));
	});
	WaitWorldSeconds(this, 2.0);

	// Block 2, then a third hit with no shield ready takes Health.
	Step([this, S, Now, AttackerASC]()
	{
		UGSShieldComponent* Shields = GetPlayerShields();
		ApplyDamage(GetPlayerASC(), 25.f, AttackerASC());
		S->Block2Time = Now();
		TestEqual(TEXT("Block 2: no Health lost"), GetHealth(GetPlayerASC()), S->Health, 0.01f);
		TestEqual(TEXT("Block 2: no shield left"), Shields->GetNumReady(), 0);
		TestTrue(TEXT("Each shield has its own cooldown"), Shields->GetCooldownRemaining(0) < Shields->GetCooldownRemaining(1) - 1.5f);

		ApplyDamage(GetPlayerASC(), 25.f, AttackerASC());
		TestEqual(TEXT("No shield ready: the hit takes Health"), GetHealth(GetPlayerASC()), S->Health - 25.f, 0.01f);
		TestEqual(TEXT("No shield ready: still 2 blocks"), Shields->GetHitsBlocked(), 2);
		TestEqual(TEXT("Run stats: 25 damage taken"), GetGameState()->GetRunStats()->GetDamageTaken(), S->DamageTakenBefore + 25.f, 0.01f);
	});

	// Each shield comes back 10 s after its own block.
	WaitUntil(this, TEXT("the first shield to come back"), []() { return GetPlayerShields()->GetNumReady() >= 1; }, 15.0);
	Step([this, S, Now]()
	{
		UGSShieldComponent* Shields = GetPlayerShields();
		const double Elapsed = Now() - S->Block1Time;
		AddInfo(FString::Printf(TEXT("[shield] shield 1 back %.2f s after its block"), Elapsed));
		TestTrue(FString::Printf(TEXT("Shield 1 back 10 s after its block (%.2f)"), Elapsed), FMath::Abs(Elapsed - 10.0) < 0.5);
		TestTrue(TEXT("Shield 1 ready"), Shields->IsShieldReady(0));
		TestFalse(TEXT("Shield 2 still recharging"), Shields->IsShieldReady(1));
		TestEqual(TEXT("The return was shown"), GetShieldVisuals()->GetReturnsShown(), 1);
	});
	WaitFrames(this, 2);
	Step([this]() { TestTrue(TEXT("The returned shield is visible again"), GetShieldVisuals()->IsShieldShown(0)); });
	WaitUntil(this, TEXT("the second shield to come back"), []() { return GetPlayerShields()->GetNumReady() >= 2; }, 15.0);
	Step([this, S, Now]()
	{
		const double Elapsed = Now() - S->Block2Time;
		TestTrue(FString::Printf(TEXT("Shield 2 back 10 s after its own block (%.2f)"), Elapsed), FMath::Abs(Elapsed - 10.0) < 0.5);

		// A pick while a shield recharges: the new one is ready at once; three shields 120 degrees apart.
		ApplyDamage(GetPlayerASC(), 25.f, GetPlayerASC());
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("FloatingShield") });
		UGSShieldComponent* Shields = GetPlayerShields();
		TestEqual(TEXT("Three shields"), Shields->GetNumShields(), 3);
		TestEqual(TEXT("The new one is ready at once (2 of 3)"), Shields->GetNumReady(), 2);
	});
	WaitFrames(this, 2);

	// Real attacks: a Beat Cop's swing and a Patrol Officer's burst are both blocked.
	Step([this, S]()
	{
		const UGSFloatingShieldsComponent* Visuals = GetShieldVisuals();
		TestEqual(TEXT("Three shield meshes"), Visuals->GetNumShieldMeshes(), 3);
		if (Visuals->GetNumShieldMeshes() == 3)
		{
			const FVector Center = GetPlayer()->GetActorLocation();
			const FVector A = Visuals->GetShieldMesh(0)->GetComponentLocation() - Center;
			const FVector B = Visuals->GetShieldMesh(1)->GetComponentLocation() - Center;
			const float Apart = FMath::Abs(FMath::FindDeltaAngleDegrees(FMath::RadiansToDegrees(FMath::Atan2(A.Y, A.X)), FMath::RadiansToDegrees(FMath::Atan2(B.Y, B.X))));
			TestEqual(TEXT("Three shields 120 degrees apart"), Apart, 120.f, 1.f);
		}

		RemoveAllEnemies(GetPIEWorld());
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("FloatingShield"), TEXT("5") });
		GetPlayerShields()->ResetShields(); // all 8 ready
		S->Health = GetHealth(GetPlayerASC());
		S->BlockedBefore = GetPlayerShields()->GetHitsBlocked();
		S->Attacker = SpawnFrozenEnemyFacingPlayer(TEXT("BeatCop"), GetPlayer()->GetActorLocation() + FVector(130.f, 0.f, 0.f));
		TestTrue(TEXT("Beat Cop swings"), S->Attacker.IsValid()
			&& S->Attacker->GetAbilitySystemComponent()->TryActivateAbilitiesByTag(FGameplayTagContainer(GSGameplayTags::Ability_Attack_Melee)));
	});
	WaitUntil(this, TEXT("the melee hit to be blocked"), [S]() { return GetPlayerShields()->GetHitsBlocked() > S->BlockedBefore; }, 10.0);
	Step([this, S]()
	{
		TestEqual(TEXT("Melee hit blocked: no Health lost"), GetHealth(GetPlayerASC()), S->Health, 0.01f);
		RemoveAllEnemies(GetPIEWorld());
		S->BlockedBefore = GetPlayerShields()->GetHitsBlocked();
		S->Attacker = SpawnFrozenEnemyFacingPlayer(TEXT("PatrolOfficer"), GetPlayer()->GetActorLocation() + FVector(600.f, 0.f, 0.f));
		TestTrue(TEXT("Patrol Officer fires"), S->Attacker.IsValid()
			&& S->Attacker->GetAbilitySystemComponent()->TryActivateAbilitiesByTag(FGameplayTagContainer(GSGameplayTags::Ability_Attack_Ranged)));
	});
	WaitUntil(this, TEXT("a shot to be blocked"), [S]() { return GetPlayerShields()->GetHitsBlocked() > S->BlockedBefore; }, 10.0);
	WaitWorldSeconds(this, 2.0); // the rest of the burst
	Step([this, S]()
	{
		const int32 Shots = GetPlayerShields()->GetHitsBlocked() - S->BlockedBefore;
		AddInfo(FString::Printf(TEXT("[shield] %d shot(s) of the burst blocked"), Shots));
		TestTrue(TEXT("Shots blocked (each hit uses a shield)"), Shots >= 1 && Shots <= 4);
		TestEqual(TEXT("Shots blocked: no Health lost"), GetHealth(GetPlayerASC()), S->Health, 0.01f);
		RemoveAllEnemies(GetPIEWorld());

		// A new run: no shields, no meshes, no recharges.
		GetGameMode()->RestartRunWithSeed(36);
		TestEqual(TEXT("New run: Shields 0"), GetAttr(UGSAttributeSet::GetShieldsAttribute()), 0.f, 0.001f);
		TestEqual(TEXT("New run: no shields"), GetPlayerShields()->GetNumShields(), 0);
		TestEqual(TEXT("New run: nothing blocked yet"), GetPlayerShields()->GetHitsBlocked(), 0);
	});
	WaitFrames(this, 2);
	Step([this]()
	{
		TestEqual(TEXT("New run: no shield meshes"), GetShieldVisuals()->GetNumShieldMeshes(), 0);
		GetGameMode()->SetHealthOrbDropChanceOverride(-1.f);
		RestoreWorldSpeed();
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// Second Wind (Prompt 37): a killing blow uses one up instead (30% Health, 2 s invulnerable, one stack gone)
// ---------------------------------------------------------------------------

namespace GSTests
{
	UGSSecondWindComponent* GetPlayerSecondWind()
	{
		const AGSPlayerState* PS = GetPC() ? GetPC()->GetPlayerState<AGSPlayerState>() : nullptr;
		return PS ? PS->GetSecondWindComponent() : nullptr;
	}

	bool IsPlayerInvulnerable()
	{
		return GetPlayerASC() && GetPlayerASC()->HasMatchingGameplayTag(GSGameplayTags::State_Invulnerable);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSSecondWindTest, "BanditBaller.Upgrades.SecondWind", GSTests::TestFlags)
bool FGSSecondWindTest::RunTest(const FString& Parameters)
{
	struct FWindState
	{
		TWeakObjectPtr<AGSEnemyCharacter> Attacker;
		TObjectPtr<const UGSUpgradeData> Upgrade;
		double SaveTime = 0.0;
		float Restored = 0.f;
	};
	TSharedRef<FWindState> S = MakeShared<FWindState>();
	auto Now = []() { return GetPIEWorld() ? GetPIEWorld()->GetTimeSeconds() : 0.0; };
	auto AttackerASC = [S]() { return S->Attacker.IsValid() ? S->Attacker->GetAbilitySystemComponent() : nullptr; };
	auto Stacks = [S]()
	{
		const AGSPlayerState* PS = GetPC()->GetPlayerState<AGSPlayerState>();
		return PS ? PS->GetUpgradeComponent()->GetStacks(S->Upgrade) : -1;
	};

	BeginPIE(this);

	// Data; two Second Winds; a killing blow uses one: 30% Health, invulnerable, one stack gone, feedback.
	Step([this, S, Now, AttackerASC, Stacks]()
	{
		SpeedUpWorld(4.f);
		AGSGameMode* GameMode = GetGameMode();
		GameMode->SetRoundTimerPaused(true);
		GameMode->SetHealthOrbDropChanceOverride(0.f);
		GetPlayer()->TeleportTo(FVector(0.f, 0.f, 100.f), FRotator::ZeroRotator);

		S->Upgrade = UGSDebugLibrary::FindUpgradeData(TEXT("SecondWind"));
		if (!TestNotNull(TEXT("DA_Upgrade_SecondWind exists"), S->Upgrade.Get()))
		{
			return;
		}
		TestTrue(TEXT("Second Wind is a Legendary ability"), S->Upgrade->Category == EGSUpgradeCategory::Ability && S->Upgrade->bLegendaryAbility);
		TestTrue(TEXT("Effect is GE_Upgrade_SecondWind"), S->Upgrade->Effect && S->Upgrade->Effect->IsChildOf(UGSUpgradeEffect_SecondWind::StaticClass()));
		TestTrue(FString::Printf(TEXT("Card says +1: %s"), *S->Upgrade->FormatValueText(S->Upgrade->BaseValue).ToString()),
			S->Upgrade->FormatValueText(S->Upgrade->BaseValue).ToString().Contains(TEXT("+1")));
		const UGSUpgradePool* Pool = GameMode->GetUpgradePool();
		TestTrue(TEXT("Second Wind is in DA_UpgradePool"), Pool && Pool->Upgrades.Contains(S->Upgrade));
		const UGSCombatSettings* Combat = GameMode->GetCombatSettings();
		TestTrue(TEXT("Back at 30% Health"), Combat && FMath::IsNearlyEqual(Combat->SecondWindHealthFraction, 0.3f));
		TestTrue(TEXT("Invulnerable for 2 s"), Combat && FMath::IsNearlyEqual(Combat->SecondWindInvulnerableTime, 2.f));

		UGSSecondWindComponent* SecondWind = GetPlayerSecondWind();
		if (!TestNotNull(TEXT("Second Wind component on the PlayerState"), SecondWind))
		{
			return;
		}
		TestEqual(TEXT("SecondWinds starts at 0"), GetAttr(UGSAttributeSet::GetSecondWindsAttribute()), 0.f, 0.001f);
		TestFalse(TEXT("No Second Wind: can't save"), SecondWind->CanSave());

		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("SecondWind"), TEXT("2") });
		TestEqual(TEXT("SecondWinds 2"), GetAttr(UGSAttributeSet::GetSecondWindsAttribute()), 2.f, 0.001f);
		TestEqual(TEXT("Two stacks (Owned: 2)"), Stacks(), 2);

		S->Attacker = SpawnFrozenCop(FVector(-600.f, 0.f, 0.f));
		KillTestEnemyAsPlayer(this); // start a combo
		TestTrue(TEXT("A combo is running"), GetPlayerCombo()->GetComboCount() > 0);
		const float DamageTakenBefore = GetGameState()->GetRunStats()->GetDamageTaken();
		const float MaxHealth = GetMaxHealth(GetPlayerASC());
		const float HealthBefore = GetHealth(GetPlayerASC());
		S->Restored = FMath::RoundToFloat(MaxHealth * 0.3f); // whole health points
		UGSHUDWidget* HUD = GetPC()->GetGSHUD();
		// The flash fades in real time; game time runs x4 here, so shorten this HUD's flash (not the asset).
		SetFloatProperty(HUD, TEXT("SecondWindFlashDuration"), 0.3f);

		ApplyDamage(GetPlayerASC(), 9999.f, AttackerASC());
		S->SaveTime = Now();
		TestFalse(TEXT("Saved: not dead"), GetPlayerASC()->HasMatchingGameplayTag(GSGameplayTags::State_Dead));
		TestTrue(TEXT("Saved: still in the run"), GetGameState()->GetRoundPhase() != EGSRoundPhase::GameOver);
		TestEqual(TEXT("Saved: Health = 30% of MaxHealth"), GetHealth(GetPlayerASC()), S->Restored, 0.01f);
		TestTrue(TEXT("Saved: invulnerable"), IsPlayerInvulnerable());
		const TArray<TPair<float, float>> Invulnerability = GetPlayerASC()->GetActiveEffectsTimeRemainingAndDuration(
			FGameplayEffectQuery::MakeQuery_MatchAnyOwningTags(FGameplayTagContainer(GSGameplayTags::State_Invulnerable)));
		TestTrue(TEXT("The invulnerability lasts exactly 2 s"), Invulnerability.Num() == 1 && FMath::IsNearlyEqual(Invulnerability[0].Value, 2.f, 0.001f));
		TestEqual(TEXT("One Second Wind used: SecondWinds 1"), GetAttr(UGSAttributeSet::GetSecondWindsAttribute()), 1.f, 0.001f);
		TestEqual(TEXT("One stack removed (Owned: 1)"), Stacks(), 1);
		TestEqual(TEXT("Used once this run"), SecondWind->GetUsesThisRun(), 1);
		TestEqual(TEXT("The hit counts as damage taken (the Health it took)"), GetGameState()->GetRunStats()->GetDamageTaken(), DamageTakenBefore + HealthBefore, 0.01f);
		TestEqual(TEXT("The hit ended the combo"), GetPlayerCombo()->GetComboCount(), 0);
		if (TestNotNull(TEXT("HUD"), HUD))
		{
			TestTrue(TEXT("Screen flash"), HUD->IsSecondWindFlashShowing() && HUD->GetSecondWindFlashAlpha() > 0.5f);
			TestEqual(TEXT("Sound played once"), HUD->GetSecondWindSoundsPlayed(), 1);
			TestEqual(TEXT("HUD shows whole Health (30, not 31)"), FMath::CeilToInt(HUD->GetDisplayedHealth()), FMath::RoundToInt(S->Restored));
			TestTrue(TEXT("SECOND WIND banner"), HUD->IsSecondWindBannerShowing());
			TestEqual(TEXT("Banner title"), HUD->GetRoundBannerTitle().ToString(), FString(TEXT("SECOND WIND")));
			TestEqual(TEXT("Banner subtitle"), HUD->GetRoundBannerSubtitle().ToString(), FString(TEXT("1 left")));
			const UGSUpgradeIconWidget* Icon = HUD->FindUpgradeIcon(S->Upgrade);
			TestTrue(TEXT("The HUD icon shows 1 left"), Icon && Icon->GetStacks() == 1);
		}

		// Invulnerable: another killing blow does nothing.
		ApplyDamage(GetPlayerASC(), 9999.f, AttackerASC());
		TestEqual(TEXT("Invulnerable: no Health lost"), GetHealth(GetPlayerASC()), S->Restored, 0.01f);
		TestEqual(TEXT("Invulnerable: no Second Wind used"), GetAttr(UGSAttributeSet::GetSecondWindsAttribute()), 1.f, 0.001f);
	});
	WaitUntil(this, TEXT("the invulnerability to end"), []() { return !IsPlayerInvulnerable(); }, 10.0);

	// A hit that doesn't kill uses nothing; a ready shield comes first; then the last Second Wind.
	Step([this, S, Now, AttackerASC, Stacks]()
	{
		const double Elapsed = Now() - S->SaveTime;
		AddInfo(FString::Printf(TEXT("[secondwind] invulnerable for %.2f s"), Elapsed));
		// Sampled once a frame, so a long frame at x4 can overshoot; it must not end early.
		TestTrue(FString::Printf(TEXT("Invulnerability didn't end early (%.2f s)"), Elapsed), Elapsed >= 1.95);
		TestFalse(TEXT("The flash is over"), GetPC()->GetGSHUD()->IsSecondWindFlashShowing());

		ApplyDamage(GetPlayerASC(), 10.f, AttackerASC());
		TestEqual(TEXT("A hit that doesn't kill takes Health"), GetHealth(GetPlayerASC()), S->Restored - 10.f, 0.01f);
		TestEqual(TEXT("... and uses no Second Wind"), GetAttr(UGSAttributeSet::GetSecondWindsAttribute()), 1.f, 0.001f);

		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("FloatingShield") });
		ApplyDamage(GetPlayerASC(), 9999.f, AttackerASC());
		TestEqual(TEXT("Shield first: no Health lost"), GetHealth(GetPlayerASC()), S->Restored - 10.f, 0.01f);
		TestEqual(TEXT("Shield first: the shield is used"), GetPlayerShields()->GetNumReady(), 0);
		TestEqual(TEXT("Shield first: no Second Wind used"), GetAttr(UGSAttributeSet::GetSecondWindsAttribute()), 1.f, 0.001f);

		ApplyDamage(GetPlayerASC(), 9999.f, AttackerASC());
		TestFalse(TEXT("Last Second Wind: not dead"), GetPlayerASC()->HasMatchingGameplayTag(GSGameplayTags::State_Dead));
		TestEqual(TEXT("Last Second Wind: Health = 30%"), GetHealth(GetPlayerASC()), S->Restored, 0.01f);
		TestEqual(TEXT("None left"), GetAttr(UGSAttributeSet::GetSecondWindsAttribute()), 0.f, 0.001f);
		TestEqual(TEXT("No stacks left (Owned: 0)"), Stacks(), 0);
		const UGSHUDWidget* HUD = GetPC()->GetGSHUD();
		TestEqual(TEXT("Banner: that was the last"), HUD->GetRoundBannerSubtitle().ToString(), FString(TEXT("THAT WAS YOUR LAST")));
		TestNull(TEXT("The HUD icon is gone"), HUD->FindUpgradeIcon(S->Upgrade));
		TestEqual(TEXT("Two sounds in all"), HUD->GetSecondWindSoundsPlayed(), 2);
	});
	WaitUntil(this, TEXT("the invulnerability to end"), []() { return !IsPlayerInvulnerable(); }, 10.0);

	// Picking it again adds one; a new run clears it; without one, a killing blow kills.
	Step([this, S, AttackerASC, Stacks]()
	{
		TestEqual(TEXT("Picked again"), UGSDebugLibrary::GrantUpgradeTo(GetPC(), TEXT("SecondWind"), 1), 1);
		TestEqual(TEXT("Picked again: SecondWinds 1"), GetAttr(UGSAttributeSet::GetSecondWindsAttribute()), 1.f, 0.001f);
		TestEqual(TEXT("Picked again: Owned 1"), Stacks(), 1);

		RemoveAllEnemies(GetPIEWorld());
		GetGameMode()->RestartRunWithSeed(37);
		TestEqual(TEXT("New run: SecondWinds 0"), GetAttr(UGSAttributeSet::GetSecondWindsAttribute()), 0.f, 0.001f);
		TestEqual(TEXT("New run: no uses"), GetPlayerSecondWind()->GetUsesThisRun(), 0);
		TestEqual(TEXT("New run: Owned 0"), Stacks(), 0);

		ApplyDamage(GetPlayerASC(), 9999.f);
		TestTrue(TEXT("No Second Wind: a killing blow kills"), GetPlayerASC()->HasMatchingGameplayTag(GSGameplayTags::State_Dead));
		TestTrue(TEXT("No Second Wind: game over"), GetGameState()->GetRoundPhase() == EGSRoundPhase::GameOver);
		GetGameMode()->SetHealthOrbDropChanceOverride(-1.f);
		RestoreWorldSpeed();
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// Floating Gun, part 1 (Prompt 38): a gun over the right shoulder shoots the nearest enemy with pooled projectiles
// ---------------------------------------------------------------------------

namespace GSTests
{
	AGSFloatingGun* GetFloatingGun()
	{
		const AGSCharacter* Player = GetPlayer();
		const UGSFloatingGunComponent* Guns = Player ? Player->GetFloatingGuns() : nullptr;
		return Guns ? Guns->GetGun(0) : nullptr;
	}

	UGSProjectileSubsystem* GetProjectiles()
	{
		return GetPIEWorld() ? GetPIEWorld()->GetSubsystem<UGSProjectileSubsystem>() : nullptr;
	}

	/** A frozen BeatCop with a lot of Health (the gun can shoot it for a while). */
	AGSEnemyCharacter* SpawnToughCop(const FVector& Location)
	{
		AGSEnemyCharacter* Cop = SpawnFrozenCop(Location);
		if (Cop)
		{
			Cop->GetAbilitySystemComponent()->SetNumericAttributeBase(UGSAttributeSet::GetMaxHealthAttribute(), 100000.f);
			Cop->GetAbilitySystemComponent()->SetNumericAttributeBase(UGSAttributeSet::GetHealthAttribute(), 100000.f);
		}
		return Cop;
	}

	AStaticMeshActor* SpawnTestWall(const FVector& Location, const FVector& Scale)
	{
		AStaticMeshActor* Wall = GetPIEWorld()->SpawnActor<AStaticMeshActor>(Location, FRotator::ZeroRotator);
		if (Wall)
		{
			Wall->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
			Wall->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
			Wall->GetStaticMeshComponent()->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
			Wall->SetActorScale3D(Scale);
		}
		return Wall;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSFloatingGunTest, "BanditBaller.Upgrades.FloatingGun", GSTests::TestFlags)
bool FGSFloatingGunTest::RunTest(const FString& Parameters)
{
	struct FGunState
	{
		TWeakObjectPtr<AGSEnemyCharacter> Cop;
		TWeakObjectPtr<AGSEnemyCharacter> Near;
		TWeakObjectPtr<AStaticMeshActor> Wall;
		double WindowEnd = 0.0;
		int32 ScheduleChecks = 0;
		int32 ScheduleMisses = 0;
		int32 ShotsBefore = 0;
		int32 HitsBefore = 0;
		float CopHealthBefore = 0.f;
		int32 CritNumbersBefore = 0;
		FActiveGameplayEffectHandle SafeZone;
		int32 Config = 0;
		float WorstDistance = 1.f;
		// Kill credit.
		int32 KillsBefore = 0;
		int32 XPOrbsBefore = 0;
		int32 HealthOrbsBefore = 0;
		int32 BlastsBefore = 0;
		float PlayerHealthBefore = 0.f;
	};
	TSharedRef<FGunState> S = MakeShared<FGunState>();
	auto Now = []() { return GetPIEWorld() ? GetPIEWorld()->GetTimeSeconds() : 0.0; };
	auto Health = [](const TWeakObjectPtr<AGSEnemyCharacter>& Cop) { return Cop.IsValid() ? GetHealth(Cop->GetAbilitySystemComponent()) : -1.f; };
	const FVector Home(0.f, 0.f, 100.f);

	BeginPIE(this);

	// Data; no gun at level 0; one gun at level 1.
	Step([this, Home]()
	{
		SpeedUpWorld(4.f);
		AGSGameMode* GameMode = GetGameMode();
		GameMode->SetRoundTimerPaused(true);
		GameMode->SetHealthOrbDropChanceOverride(0.f);
		GetPlayer()->TeleportTo(Home, FRotator::ZeroRotator);
		GetPC()->SetControlRotation(FRotator::ZeroRotator);

		const UGSUpgradeData* Upgrade = UGSDebugLibrary::FindUpgradeData(TEXT("FloatingGun"));
		if (TestNotNull(TEXT("DA_Upgrade_FloatingGun exists"), Upgrade))
		{
			TestTrue(TEXT("Floating Gun is a Weapon"), Upgrade->Category == EGSUpgradeCategory::Weapon);
			TestTrue(TEXT("Effect is GE_Upgrade_FloatingGun"), Upgrade->Effect && Upgrade->Effect->IsChildOf(UGSUpgradeEffect_FloatingGun::StaticClass()));
			const UGSUpgradePool* Pool = GameMode->GetUpgradePool();
			TestTrue(TEXT("Floating Gun is in DA_UpgradePool"), Pool && Pool->Upgrades.Contains(Upgrade));
		}
		const UGSFloatingGunSettings* Settings = GameMode->GetFloatingGunSettings();
		if (TestNotNull(TEXT("DA_FloatingGunSettings on the GameMode"), Settings))
		{
			TestEqual(TEXT("8 damage per hit"), Settings->Damage, 8.f);
			TestEqual(TEXT("1.5 shots per second"), Settings->ShotsPerSecond, 1.5f);
			TestEqual(TEXT("20 m range"), Settings->Range, 2000.f);
			TestEqual(TEXT("60 m/s projectiles"), Settings->ProjectileSpeed, 6000.f);
			TestNotNull(TEXT("Damage effect set"), Settings->DamageEffect.Get());
			TestNotNull(TEXT("Gun mesh set"), Settings->GunMesh.Get());
			TestNotNull(TEXT("Projectile mesh set"), Settings->ProjectileMesh.Get());
		}
		TestEqual(TEXT("FloatingGunLevel starts at 0"), GetAttr(UGSAttributeSet::GetFloatingGunLevelAttribute()), 0.f, 0.001f);
		TestEqual(TEXT("No gun at level 0"), GetPlayer()->GetFloatingGuns()->GetGuns().Num(), 0);
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("FloatingGun") });
		TestEqual(TEXT("FloatingGunLevel 1"), GetAttr(UGSAttributeSet::GetFloatingGunLevelAttribute()), 1.f, 0.001f);
	});
	WaitWorldSeconds(this, 0.5);
	// Since Prompt 61b the camera may still be easing out from cover near the PlayerStart (and the gun sliding off the
	// crosshair with it): wait until the gun has followed to its spot rather than a fixed time.
	WaitUntil(this, TEXT("the gun to settle at its rest point"), []()
	{
		const AGSFloatingGun* Gun = GetFloatingGun();
		return Gun && Gun->GetActorLocation().Equals(Gun->GetRestLocation() + Gun->GetCrosshairAvoidOffset(), 5.f);
	}, 10.0);

	// Placement: over the right shoulder, above the head; no collision; nothing to shoot yet.
	Step([this, S, Health]()
	{
		const AGSFloatingGun* Gun = GetFloatingGun();
		TestEqual(TEXT("Level 1: one gun"), GetPlayer()->GetFloatingGuns()->GetGuns().Num(), 1);
		if (!TestNotNull(TEXT("The gun"), Gun))
		{
			return;
		}
		TestEqual(TEXT("Right shoulder"), Gun->GetSide(), 1.f);
		TestEqual(TEXT("No collision"), static_cast<int32>(Gun->GetMesh()->GetCollisionEnabled()), static_cast<int32>(ECollisionEnabled::NoCollision));
		const FVector Center = GetPlayer()->GetActorLocation();
		const float HeadTop = Center.Z + GetPlayer()->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		const FVector Rest = Gun->GetRestLocation();
		AddInfo(FString::Printf(TEXT("[gun] rest offset from the capsule center: %s (head top +%.0f)"), *(Rest - Center).ToCompactString(), HeadTop - Center.Z));
		TestTrue(TEXT("To the right of the player (camera yaw 0: +Y)"), Rest.Y - Center.Y > 30.f);
		TestTrue(TEXT("Higher than the top of the head"), Rest.Z > HeadTop);
		TestTrue(TEXT("It has followed to where it should be"), Gun->GetActorLocation().Equals(Rest + Gun->GetCrosshairAvoidOffset(), 5.f));
		TestNull(TEXT("No enemies: no target"), Gun->GetTarget());
		TestEqual(TEXT("No enemies: no shots"), Gun->GetShotsFired(), 0);

		// A tough frozen cop 10 m ahead.
		S->Cop = SpawnToughCop(FVector(1000.f, 0.f, 0.f));
		S->CopHealthBefore = Health(S->Cop);
		S->HitsBefore = GetProjectiles() ? GetProjectiles()->GetNumHitTargets() : 0;
	});
	WaitUntil(this, TEXT("the first shot"), []() { return GetFloatingGun() && GetFloatingGun()->GetShotsFired() > 0; }, 10.0);

	// The schedule: in every frame, shots in the burst == 1 + floor(elapsed / interval), for 4 s of game time.
	Step([this, S, Now]()
	{
		TestTrue(TEXT("It targets the cop"), GetFloatingGun()->GetTarget() == S->Cop.Get());
		S->WindowEnd = Now() + 4.0;
	});
	WaitUntil(this, TEXT("4 s of shooting"), [this, S, Now]()
	{
		const AGSFloatingGun* Gun = GetFloatingGun();
		const double Interval = GetGameMode()->GetFloatingGunSettings()->GetShotInterval();
		const int32 Expected = 1 + FMath::FloorToInt((Now() - Gun->GetBurstStartTime()) / Interval + 1e-6);
		++S->ScheduleChecks;
		if (Gun->GetBurstShots() != Expected)
		{
			++S->ScheduleMisses;
			AddError(FString::Printf(TEXT("Schedule: %d shots at %.3f s into the burst, expected %d"), Gun->GetBurstShots(), Now() - Gun->GetBurstStartTime(), Expected));
		}
		return Now() >= S->WindowEnd;
	}, 30.0);
	Step([this, S, Health]()
	{
		const AGSFloatingGun* Gun = GetFloatingGun();
		AddInfo(FString::Printf(TEXT("[gun] %d shots in the burst, %d frames checked against the schedule"), Gun->GetBurstShots(), S->ScheduleChecks));
		TestTrue(TEXT("About 1.5 shots a second (at least 6 in 4 s)"), Gun->GetBurstShots() >= 6);
		TestEqual(TEXT("Every frame on schedule"), S->ScheduleMisses, 0);
		const int32 Hits = GetProjectiles()->GetNumHitTargets() - S->HitsBefore;
		const float Dealt = S->CopHealthBefore - Health(S->Cop);
		AddInfo(FString::Printf(TEXT("[gun] %d hits, %.0f damage"), Hits, Dealt));
		TestTrue(TEXT("Its projectiles hit the cop"), Hits >= 5);
		TestEqual(TEXT("8 damage per hit (Damage 1, no crits)"), Dealt, Hits * 8.f, 0.01f);
	});
	// The damage is set when a shot is fired (the crit is rolled when it hits), so grant with no shot in the air.
	WaitUntil(this, TEXT("no projectile in flight"), []() { return GetProjectiles()->GetNumActive() == 0; }, 10.0);
	Step([this, S]()
	{
		// Damage x the player's Damage (x1.5) and Loaded Dice (20 stacks: every hit critical, x2) -> 24.
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("Damage"), TEXT("5") });
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("LoadedDice"), TEXT("20") });
		S->CritNumbersBefore = GetPC()->GetGSHUD()->GetCriticalDamageNumbersAdded();
	});
	WaitUntil(this, TEXT("a critical hit from the gun"), [S]() { return GetPC()->GetGSHUD()->GetCriticalDamageNumbersAdded() > S->CritNumbersBefore; }, 10.0);
	Step([this, S, Home]()
	{
		const UGSHUDWidget* HUD = GetPC()->GetGSHUD();
		TestEqual(TEXT("Damage x1.5 and a crit: 8 x 1.5 x 2 = 24"), HUD->GetLastDamageNumber(), 24.f, 0.01f);
		TestTrue(TEXT("Shown as a critical number"), HUD->WasLastDamageNumberCritical());

		// Out of range: 25 m away, no target.
		RemoveAllEnemies(GetPIEWorld());
		S->Cop = SpawnToughCop(FVector(2500.f, 0.f, 0.f));
		S->ShotsBefore = GetFloatingGun()->GetShotsFired();
	});
	WaitWorldSeconds(this, 1.0);
	Step([this, S]()
	{
		TestNull(TEXT("25 m: out of range, no target"), GetFloatingGun()->GetTarget());
		TestEqual(TEXT("25 m: no shots"), GetFloatingGun()->GetShotsFired(), S->ShotsBefore);

		// No clear line: a wall between the gun and a cop 10 m away.
		RemoveAllEnemies(GetPIEWorld());
		S->Cop = SpawnToughCop(FVector(1000.f, 0.f, 0.f));
		S->Wall = SpawnTestWall(FVector(500.f, 0.f, 200.f), FVector(0.2f, 3.f, 4.f));
		S->ShotsBefore = GetFloatingGun()->GetShotsFired();
	});
	WaitWorldSeconds(this, 1.0);
	Step([this, S]()
	{
		TestNull(TEXT("Behind a wall: no target"), GetFloatingGun()->GetTarget());
		TestEqual(TEXT("Behind a wall: no shots"), GetFloatingGun()->GetShotsFired(), S->ShotsBefore);
		if (S->Wall.IsValid())
		{
			S->Wall->Destroy();
		}
		// A nearer cop (6 m, off to the side) is the one it picks.
		S->Near = SpawnToughCop(FVector(600.f, 300.f, 0.f));
	});
	WaitWorldSeconds(this, 0.5);
	Step([this, S, Health]()
	{
		TestTrue(TEXT("The nearest cop is the target"), GetFloatingGun()->GetTarget() == S->Near.Get());
		TestTrue(TEXT("Wall gone: it shoots again"), GetFloatingGun()->GetShotsFired() > S->ShotsBefore);

		// Projectile rules, fired by hand: through the player into a cop; into a wall; into the sky (expires).
		RemoveAllEnemies(GetPIEWorld());
		S->Cop = SpawnToughCop(FVector(600.f, 0.f, 0.f));
		S->CopHealthBefore = Health(S->Cop);
		const UGSFloatingGunSettings* Settings = GetGameMode()->GetFloatingGunSettings();
		FGSProjectileLaunch Launch;
		Launch.Start = GetPlayer()->GetActorLocation() - FVector(300.f, 0.f, 0.f);
		Launch.Direction = FVector(1.f, 0.f, 0.f);
		Launch.Speed = Settings->ProjectileSpeed;
		Launch.Lifetime = Settings->ProjectileLifetime;
		Launch.Radius = Settings->ProjectileRadius;
		Launch.Damage = 7.f;
		Launch.SourceASC = GetPlayerASC();
		Launch.DamageEffect = Settings->DamageEffect;
		Launch.Mesh = Settings->ProjectileMesh;
		S->HitsBefore = GetProjectiles()->GetNumHitTargets();
		S->ShotsBefore = GetProjectiles()->GetNumFired();
		GetProjectiles()->FireProjectile(Launch);
		// Keep the gun from shooting meanwhile: it sits in a safe zone.
		const TSubclassOf<UGameplayEffect> SafeZoneClass = LoadClass<UGameplayEffect>(nullptr, TEXT("/Game/BanditBaller/Abilities/GE_SafeZone.GE_SafeZone_C"));
		if (TestNotNull(TEXT("GE_SafeZone"), SafeZoneClass.Get()))
		{
			S->SafeZone = GetPlayerASC()->ApplyGameplayEffectToSelf(SafeZoneClass->GetDefaultObject<UGameplayEffect>(), 1.f, GetPlayerASC()->MakeEffectContext());
		}
	});
	WaitUntil(this, TEXT("the hand-fired projectile to land"), []() { return GetProjectiles()->GetNumActive() == 0; }, 10.0);
	Step([this, S, Health]()
	{
		TestEqual(TEXT("Through the player into the cop: one target hit"), GetProjectiles()->GetNumHitTargets(), S->HitsBefore + 1);
		TestEqual(TEXT("... for its damage (7, Loaded Dice x2 = 14)"), S->CopHealthBefore - Health(S->Cop), 14.f, 0.01f);
		TestEqual(TEXT("Safe zone: the gun fired nothing meanwhile"), GetProjectiles()->GetNumFired(), S->ShotsBefore + 1);

		// Into a wall: stops there, the cop behind it untouched.
		S->Wall = SpawnTestWall(FVector(300.f, 0.f, 150.f), FVector(0.2f, 3.f, 3.f));
		S->CopHealthBefore = Health(S->Cop);
		S->HitsBefore = GetProjectiles()->GetNumHitWorld();
		const UGSFloatingGunSettings* Settings = GetGameMode()->GetFloatingGunSettings();
		FGSProjectileLaunch Launch;
		Launch.Start = FVector(0.f, 0.f, 150.f);
		Launch.Direction = FVector(1.f, 0.f, 0.f);
		Launch.Speed = Settings->ProjectileSpeed;
		Launch.Lifetime = Settings->ProjectileLifetime;
		Launch.Radius = Settings->ProjectileRadius;
		Launch.Damage = 7.f;
		Launch.SourceASC = GetPlayerASC();
		Launch.DamageEffect = Settings->DamageEffect;
		GetProjectiles()->FireProjectile(Launch);
	});
	WaitUntil(this, TEXT("the projectile at the wall"), []() { return GetProjectiles()->GetNumActive() == 0; }, 10.0);
	Step([this, S, Health]()
	{
		TestEqual(TEXT("World geometry stops it"), GetProjectiles()->GetNumHitWorld(), S->HitsBefore + 1);
		TestEqual(TEXT("The cop behind the wall is untouched"), Health(S->Cop), S->CopHealthBefore, 0.01f);
		if (S->Wall.IsValid())
		{
			S->Wall->Destroy();
		}

		// Straight up: nothing to hit, it expires.
		S->HitsBefore = GetProjectiles()->GetNumExpired();
		const UGSFloatingGunSettings* Settings = GetGameMode()->GetFloatingGunSettings();
		FGSProjectileLaunch Launch;
		Launch.Start = GetPlayer()->GetActorLocation() + FVector(0.f, 0.f, 300.f);
		Launch.Direction = FVector(0.f, 0.f, 1.f);
		Launch.Speed = Settings->ProjectileSpeed;
		Launch.Lifetime = Settings->ProjectileLifetime;
		Launch.SourceASC = GetPlayerASC();
		Launch.DamageEffect = Settings->DamageEffect;
		GetProjectiles()->FireProjectile(Launch);
		S->ShotsBefore = GetProjectiles()->GetNumCreated();
	});
	WaitUntil(this, TEXT("the projectile to expire"), []() { return GetProjectiles()->GetNumActive() == 0; }, 10.0);
	Step([this, S]()
	{
		TestEqual(TEXT("Into the sky: it expires"), GetProjectiles()->GetNumExpired(), S->HitsBefore + 1);
		TestEqual(TEXT("Pooled: no projectile created beyond the prewarmed ones"), GetProjectiles()->GetNumCreated(), GetGameMode()->GetFloatingGunSettings()->ProjectilePoolPrewarm);
		TestTrue(TEXT("Safe zone: the gun has no target"), GetFloatingGun()->GetTarget() == nullptr);

		// Leave the safe zone. Kill credit: a weak cop, Leech, a sure health orb, Powder Keg at 100%.
		GetPlayerASC()->RemoveActiveGameplayEffect(S->SafeZone);
		RemoveAllEnemies(GetPIEWorld());
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("Leech") });
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("PowderKeg"), TEXT("34") });
		GetGameMode()->SetHealthOrbDropChanceOverride(1.f);
		ApplyDamage(GetPlayerASC(), 10.f);
		S->PlayerHealthBefore = GetHealth(GetPlayerASC());
		GetPlayerCombo()->EndCombo(EGSComboEndReason::Reset);
		S->KillsBefore = GetGameState()->GetRunStats()->GetTotalKills();
		S->XPOrbsBefore = GetCashSubsystem()->GetNumXPOrbsDropped();
		S->HealthOrbsBefore = GetCashSubsystem()->GetNumHealthOrbsDropped();
		S->BlastsBefore = GetGameMode()->GetPowderKegBlasts();
		S->Cop = SpawnFrozenCop(FVector(800.f, 0.f, 0.f));
		if (S->Cop.IsValid())
		{
			S->Cop->GetAbilitySystemComponent()->SetNumericAttributeBase(UGSAttributeSet::GetHealthAttribute(), 5.f);
		}
	});
	WaitUntil(this, TEXT("the gun to kill the cop"), [S]() { return !S->Cop.IsValid() || S->Cop->GetHealthComponent()->IsDead(); }, 10.0);
	Step([this, S]()
	{
		TestEqual(TEXT("Gun kill: counted in run stats"), GetGameState()->GetRunStats()->GetTotalKills(), S->KillsBefore + 1);
		TestEqual(TEXT("Gun kill: counts for the combo"), GetPlayerCombo()->GetComboCount(), 1);
		TestEqual(TEXT("Gun kill: an XP orb"), GetCashSubsystem()->GetNumXPOrbsDropped(), S->XPOrbsBefore + 1);
		TestEqual(TEXT("Gun kill: rolls the health orb chance (1: one orb)"), GetCashSubsystem()->GetNumHealthOrbsDropped(), S->HealthOrbsBefore + 1);
		TestTrue(TEXT("Gun kill: a cash drop"), GetCashSubsystem()->GetNumActiveOfKind(EGSPickupKind::Cash) > 0);
		TestEqual(TEXT("Gun kill: Leech heals"), GetHealth(GetPlayerASC()), S->PlayerHealthBefore + 1.f, 0.01f);
		TestEqual(TEXT("Gun kill: Powder Keg explodes"), GetGameMode()->GetPowderKegBlasts(), S->BlastsBefore + 1);
		GetGameMode()->SetHealthOrbDropChanceOverride(0.f);

		// Paused: no shots (a tough cop in range).
		RemoveAllEnemies(GetPIEWorld());
		S->Cop = SpawnToughCop(FVector(800.f, 0.f, 0.f));
	});
	WaitUntil(this, TEXT("shooting the next cop"), [S]() { return GetFloatingGun()->GetTarget() == S->Cop.Get(); }, 10.0);
	Step([this, S]()
	{
		S->ShotsBefore = GetFloatingGun()->GetShotsFired();
		UGameplayStatics::SetGamePaused(GetPIEWorld(), true);
	});
	WaitRealSeconds(this, 1.0);
	Step([this, S]()
	{
		TestEqual(TEXT("Paused: no shots"), GetFloatingGun()->GetShotsFired(), S->ShotsBefore);
		UGameplayStatics::SetGamePaused(GetPIEWorld(), false);

		// The crosshair: both shoulders, hip and ADS, looking from steeply down to up.
		RemoveAllEnemies(GetPIEWorld());
		S->Config = 0;
	});
	// Since Prompt 61b: the 24 views in every camera preset (0 = the camera before 61b).
	TSharedRef<double> ViewStart = MakeShared<double>(0.0);
	TSharedRef<FVector> LastGunLocation = MakeShared<FVector>(FVector::ZeroVector);
	for (int32 Preset = 0; Preset < 4; ++Preset)
	{
		Step([Preset]() { SetCameraCVar(TEXT("gs.Camera.Preset"), static_cast<float>(Preset)); });
		for (int32 Config = 0; Config < 24; ++Config)
		{
			const float Pitch = TArray<float>{ -70.f, -50.f, -30.f, 0.f, 25.f, 50.f }[Config % 6];
			const bool bAim = (Config / 6) % 2 == 1;
			const bool bLeft = Config >= 12;
			Step([this, Pitch, bAim, bLeft, ViewStart, LastGunLocation]()
			{
				AGSCharacter* Player = GetPlayer();
				if ((Player->GetShoulderSide() < 0.f) != bLeft)
				{
					Player->SwapShoulderForDebug();
				}
				Player->SetAimingForDebug(bAim);
				GetPC()->SetControlRotation(FRotator(Pitch, 0.f, 0.f));
				*ViewStart = GetPIEWorld()->GetTimeSeconds();
				*LastGunLocation = FVector(1e9);
			});
			// The camera blends in, the gun follows and slides off the crosshair. Since Prompt 61e: wait until that has
			// all settled (the aim and shoulder blends done, the soft collision eased, the gun still for a frame), at
			// least 0.25 s and at most the 1.0 s this always waited before.
			WaitUntil(this, TEXT("the camera and the gun to settle"), [ViewStart, LastGunLocation, bAim, bLeft]()
			{
				const AGSCharacter* Player = GetPlayer();
				const AGSFloatingGun* Gun = GetFloatingGun();
				const double Elapsed = GetPIEWorld()->GetTimeSeconds() - *ViewStart;
				if (Elapsed >= 1.0 || !Player || !Gun)
				{
					return true;
				}
				const FVector GunLocation = Gun->GetActorLocation();
				const bool bGunStill = FVector::Dist(GunLocation, *LastGunLocation) < 0.2f;
				*LastGunLocation = GunLocation;
				const bool bCameraSettled = FMath::Abs(Player->GetAimBlend() - (bAim ? 1.f : 0.f)) < 0.002f
					&& FMath::Abs(Player->GetCameraShoulderY() - (bLeft ? -60.f : 60.f)) < 0.2f
					&& FMath::Abs(Player->GetCameraCollisionFraction() - Player->GetCameraSoftProbeFraction()) < 0.002f;
				return Elapsed >= 0.25 && bCameraSettled && bGunStill;
			}, 10.0);
			Step([this, S, Pitch, bAim, bLeft, Preset]()
			{
				const AGSFloatingGun* Gun = GetFloatingGun();
				const float Distance = Gun->GetCrosshairDistance();
				const float Radius = GetGameMode()->GetFloatingGunSettings()->CrosshairClearRadius;
				AddInfo(FString::Printf(TEXT("[gun] preset %d, %s shoulder, %s, pitch %+.0f: %.3f of the screen height from the crosshair (clear radius %.2f), pushed %.0f cm"),
					Preset, bLeft ? TEXT("left") : TEXT("right"), bAim ? TEXT("ADS") : TEXT("hip"), Pitch, Distance, Radius, Gun->GetCrosshairAvoidOffset().Size()));
				if (Distance >= 0.f)
				{
					S->WorstDistance = FMath::Min(S->WorstDistance, Distance);
					TestTrue(FString::Printf(TEXT("Off the crosshair (preset %d, %s, %s, pitch %+.0f): %.3f"), Preset, bLeft ? TEXT("left") : TEXT("right"), bAim ? TEXT("ADS") : TEXT("hip"), Pitch, Distance),
						Distance >= Radius * 0.9f);
				}
			});
		}
	}
	Step([this, S]()
	{
		ResetCameraCVars();
		AddInfo(FString::Printf(TEXT("[gun] closest to the crosshair in any view: %.3f of the screen height"), S->WorstDistance));
		AGSCharacter* Player = GetPlayer();
		Player->SetAimingForDebug(false);
		if (Player->GetShoulderSide() < 0.f)
		{
			Player->SwapShoulderForDebug();
		}
		GetPC()->SetControlRotation(FRotator::ZeroRotator);

		// Dead: no shots.
		S->Cop = SpawnToughCop(FVector(800.f, 0.f, 0.f));
	});
	WaitUntil(this, TEXT("shooting before death"), [S]() { return GetFloatingGun()->GetTarget() == S->Cop.Get(); }, 10.0);
	Step([this, S]()
	{
		ApplyDamage(GetPlayerASC(), 100000.f);
		TestTrue(TEXT("The player is dead"), GetPlayerASC()->HasMatchingGameplayTag(GSGameplayTags::State_Dead));
		S->ShotsBefore = GetFloatingGun()->GetShotsFired();
	});
	WaitWorldSeconds(this, 2.0);
	Step([this, S]()
	{
		TestEqual(TEXT("Dead: no shots"), GetFloatingGun()->GetShotsFired(), S->ShotsBefore);

		// A new run: level 0, the gun is gone.
		RemoveAllEnemies(GetPIEWorld());
		GetGameMode()->RestartRunWithSeed(38);
		TestEqual(TEXT("New run: FloatingGunLevel 0"), GetAttr(UGSAttributeSet::GetFloatingGunLevelAttribute()), 0.f, 0.001f);
		TestEqual(TEXT("New run: no projectiles in flight"), GetProjectiles()->GetNumActive(), 0);
	});
	WaitFrames(this, 2);
	Step([this]()
	{
		TestEqual(TEXT("New run: no gun"), GetPlayer()->GetFloatingGuns()->GetGuns().Num(), 0);
		GetGameMode()->SetHealthOrbDropChanceOverride(-1.f);
		RestoreWorldSpeed();
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// Floating Gun, part 2 (Prompt 39): the second gun, separate targets, the level 3+ bonus and the card text
// ---------------------------------------------------------------------------

namespace GSTests
{
	AGSFloatingGun* GetFloatingGunAt(int32 Index)
	{
		const AGSCharacter* Player = GetPlayer();
		const UGSFloatingGunComponent* Guns = Player ? Player->GetFloatingGuns() : nullptr;
		return Guns ? Guns->GetGun(Index) : nullptr;
	}

	int32 CountLiveFloatingGuns()
	{
		int32 Count = 0;
		for (TActorIterator<AGSFloatingGun> It(GetPIEWorld()); It; ++It)
		{
			Count += IsValid(*It) ? 1 : 0;
		}
		return Count;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSFloatingGunLevelsTest, "BanditBaller.Upgrades.FloatingGunLevels", GSTests::TestFlags)
bool FGSFloatingGunLevelsTest::RunTest(const FString& Parameters)
{
	struct FLevelsState
	{
		TWeakObjectPtr<AGSEnemyCharacter> A;
		TWeakObjectPtr<AGSEnemyCharacter> B;
		float HealthA = 0.f;
		float HealthB = 0.f;
		int32 Shots[2] = { 0, 0 };
		int32 HitsBefore = 0;
		double WindowStart = 0.0;
		double WindowEnd = 0.0;
		double GrantAt = 0.0;
		bool bGranted = false;
		int32 ScheduleChecks = 0;
		int32 ScheduleMisses = 0;
		bool bRetimed[2] = { false, false };
	};
	TSharedRef<FLevelsState> S = MakeShared<FLevelsState>();
	auto Now = []() { return GetPIEWorld() ? GetPIEWorld()->GetTimeSeconds() : 0.0; };
	auto Health = [](const TWeakObjectPtr<AGSEnemyCharacter>& Cop) { return Cop.IsValid() ? GetHealth(Cop->GetAbilitySystemComponent()) : -1.f; };
	const FVector Home(0.f, 0.f, 100.f);

	BeginPIE(this);

	// Data, the level rules and the card text for each next pick.
	Step([this, Home]()
	{
		SpeedUpWorld(4.f);
		AGSGameMode* GameMode = GetGameMode();
		GameMode->SetRoundTimerPaused(true);
		GameMode->SetHealthOrbDropChanceOverride(0.f);
		GetPlayer()->TeleportTo(Home, FRotator::ZeroRotator);
		GetPC()->SetControlRotation(FRotator::ZeroRotator);

		const UGSFloatingGunSettings* Settings = GameMode->GetFloatingGunSettings();
		if (!TestNotNull(TEXT("DA_FloatingGunSettings on the GameMode"), Settings))
		{
			return;
		}
		TestEqual(TEXT("+10% damage per point of power"), Settings->DamageBonusPerPower, 0.1f, 0.0001f);
		TestEqual(TEXT("+10% fire rate per point of power"), Settings->FireRateBonusPerPower, 0.1f, 0.0001f);
		const int32 Guns[] = { 0, 1, 2, 2, 2, 2, 2 };
		for (int32 Picks = 0; Picks <= 6; ++Picks)
		{
			TestEqual(FString::Printf(TEXT("%d pick(s): %d gun(s)"), Picks, Guns[Picks]), UGSFloatingGunSettings::GetGunCount(Picks), Guns[Picks]);
		}
		TestEqual(TEXT("Power 0: no bonus"), Settings->GetDamageMultiplier(0.f), 1.f, 0.0001f);
		TestEqual(TEXT("Power 1: x1.1 damage"), Settings->GetDamageMultiplier(1.f), 1.1f, 0.0001f);
		TestEqual(TEXT("Power 1.5 (a Rare pick): x1.15 damage"), Settings->GetDamageMultiplier(1.5f), 1.15f, 0.0001f);
		TestEqual(TEXT("Power 3: x1.3 damage (added up, not compounded)"), Settings->GetDamageMultiplier(3.f), 1.3f, 0.0001f);
		TestEqual(TEXT("Power 3: x1.3 fire rate"), Settings->GetFireRateMultiplier(3.f), 1.3f, 0.0001f);
		TestEqual(TEXT("Power 3: 1.95 shots a second"), 1.0 / Settings->GetShotInterval(3.f), 1.95, 0.0001);

		const UGSUpgradeData* Upgrade = UGSDebugLibrary::FindUpgradeData(TEXT("FloatingGun"));
		if (!TestNotNull(TEXT("DA_Upgrade_FloatingGun"), Upgrade))
		{
			return;
		}
		TestEqual(TEXT("Three card texts (the last repeats)"), Upgrade->DescriptionsByOwnedStacks.Num(), 3);
		const FString Text0 = Upgrade->GetFormattedDescription(0).ToString();
		const FString Text1 = Upgrade->GetFormattedDescription(1).ToString();
		const FString Text2 = Upgrade->GetFormattedDescription(2).ToString();
		const FString Text9 = Upgrade->GetFormattedDescription(9).ToString();
		AddInfo(FString::Printf(TEXT("[gun] cards: \"%s\" / \"%s\" / \"%s\""), *Text0, *Text1, *Text2));
		TestTrue(TEXT("None owned: \"Adds a floating gun\""), Text0.StartsWith(TEXT("Adds a floating gun")));
		TestTrue(TEXT("One owned: \"Adds a second floating gun\""), Text1.StartsWith(TEXT("Adds a second floating gun")));
		TestFalse(TEXT("Two owned: a text without numbers (the pick line has them)"), Text2.IsEmpty() || Text2.Contains(TEXT("%")));
		// The pick line shows power x DisplayScale as the bonus, so DisplayScale must be the bonus per power in percent.
		TestEqual(TEXT("DisplayScale = DamageBonusPerPower in percent"), Upgrade->GetDisplayScale(), Settings->DamageBonusPerPower * 100.f, 0.0001f);
		const FString Bonus = FString::Printf(TEXT("+%.0f%% floating gun damage and fire rate"), Settings->DamageBonusPerPower * 100.f);
		TestEqual(TEXT("One point of power reads +10% (matches DA_FloatingGunSettings)"), Upgrade->FormatValueText(1.f).ToString(), Bonus);
		TestEqual(TEXT("Damage and fire rate bonus are the same (one number on the card)"), Settings->FireRateBonusPerPower, Settings->DamageBonusPerPower, 0.0001f);
		TestEqual(TEXT("Nine owned: the last text again"), Text9, Text2);

		// The real card: the description for the next pick, the pick line only when the pick adds power.
		const TSubclassOf<UGSUpgradeCardWidget> CardClass = LoadClass<UGSUpgradeCardWidget>(nullptr, TEXT("/Game/BanditBaller/UI/WBP_UpgradeCard.WBP_UpgradeCard_C"));
		UGSUpgradeCardWidget* Card = CardClass ? CreateWidget<UGSUpgradeCardWidget>(GetPC(), CardClass) : nullptr;
		if (TestNotNull(TEXT("WBP_UpgradeCard"), Card))
		{
			const UGSUpgradePool* Pool = GameMode->GetUpgradePool();
			const FString Texts[] = { Text0, Text1, Text2, Text2 };
			for (int32 Owned = 0; Owned < 4; ++Owned)
			{
				const float Common = Pool->GetPickValue(Upgrade, EGSUpgradeRarity::Common, Owned);
				Card->SetChoice(Upgrade, EGSUpgradeRarity::Common, Common, Owned, FMath::Max(Owned - 2, 0), 0);
				TestEqual(FString::Printf(TEXT("Card with %d owned: description"), Owned), Card->GetDescriptionText().ToString(), Texts[Owned]);
				TestEqual(FString::Printf(TEXT("Card with %d owned: Common pick line"), Owned), Card->GetPickText().ToString(), Owned < 2 ? FString() : Bonus);
				TestEqual(FString::Printf(TEXT("Card with %d owned: category"), Owned), Card->GetCategoryText().ToString(), FString(Owned == 0 ? TEXT("NEW WEAPON") : TEXT("WEAPON UPGRADE")));
			}
			Card->SetChoice(Upgrade, EGSUpgradeRarity::Rare, Pool->GetPickValue(Upgrade, EGSUpgradeRarity::Rare, 0), 0, 0.f, 0);
			TestEqual(TEXT("A Rare first pick: the gun and +5%"), Card->GetPickText().ToString(), FString(TEXT("+5% floating gun damage and fire rate")));
			TestEqual(TEXT("Nothing owned: Now: none"), Card->GetNowText().ToString(), FString(TEXT("Now: none")));
		}

		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("FloatingGun") });
	});
	WaitWorldSeconds(this, 0.5);

	// Level 1: one gun. Level 2: a second one over the left shoulder, at the same height.
	Step([this]()
	{
		TestEqual(TEXT("Level 1: one gun"), GetPlayer()->GetFloatingGuns()->GetGuns().Num(), 1);
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("FloatingGun") });
	});
	WaitWorldSeconds(this, 0.5);
	Step([this, S]()
	{
		TestEqual(TEXT("Level 2"), GetAttr(UGSAttributeSet::GetFloatingGunLevelAttribute()), 2.f, 0.001f);
		TestEqual(TEXT("Level 2: two guns"), GetPlayer()->GetFloatingGuns()->GetGuns().Num(), 2);
		const AGSFloatingGun* Right = GetFloatingGunAt(0);
		const AGSFloatingGun* Left = GetFloatingGunAt(1);
		if (!TestNotNull(TEXT("Right gun"), Right) || !TestNotNull(TEXT("Left gun"), Left))
		{
			return;
		}
		TestEqual(TEXT("The first gun stays on the right"), Right->GetSide(), 1.f);
		TestEqual(TEXT("The second gun is on the left"), Left->GetSide(), -1.f);
		const FVector Center = GetPlayer()->GetActorLocation();
		const float HeadTop = Center.Z + GetPlayer()->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		AddInfo(FString::Printf(TEXT("[gun] rest offsets: right %s, left %s"), *(Right->GetRestLocation() - Center).ToCompactString(),
			*(Left->GetRestLocation() - Center).ToCompactString()));
		TestTrue(TEXT("Left gun: to the left of the player (camera yaw 0: -Y)"), Left->GetRestLocation().Y - Center.Y < -30.f);
		TestEqual(TEXT("Left gun: at the same height as the right one"), Left->GetRestLocation().Z, Right->GetRestLocation().Z, 0.5);
		TestTrue(TEXT("Left gun: above the head"), Left->GetRestLocation().Z > HeadTop);
		TestEqual(TEXT("Left gun: mirrored (same distance out)"), Left->GetRestLocation().Y - Center.Y, -(Right->GetRestLocation().Y - Center.Y), 0.5);
		TestEqual(TEXT("Left gun: no collision"), static_cast<int32>(Left->GetMesh()->GetCollisionEnabled()), static_cast<int32>(ECollisionEnabled::NoCollision));
		TestEqual(TEXT("Level 2: no bonus yet"), Left->GetDamageMultiplier(), 1.f, 0.0001f);
		TestEqual(TEXT("Two Common picks give the two guns and no power"), GetAttr(UGSAttributeSet::GetFloatingGunPowerAttribute()), 0.f, 0.0001f);

		// One enemy in range: both guns shoot it.
		S->A = SpawnToughCop(FVector(1000.f, 0.f, 0.f));
	});
	WaitUntil(this, TEXT("both guns shooting"), []()
	{
		return GetFloatingGunAt(0)->GetShotsFired() > 0 && GetFloatingGunAt(1)->GetShotsFired() > 0;
	}, 10.0);
	Step([this, S]()
	{
		TestTrue(TEXT("One enemy: the right gun shoots it"), GetFloatingGunAt(0)->GetTarget() == S->A.Get());
		TestTrue(TEXT("One enemy: the left gun shoots it too"), GetFloatingGunAt(1)->GetTarget() == S->A.Get());

		// A second enemy in range: the guns split up.
		S->B = SpawnToughCop(FVector(1000.f, 400.f, 0.f));
	});
	WaitWorldSeconds(this, 0.5);
	Step([this, S, Now, Health]()
	{
		const AGSEnemyCharacter* TargetRight = GetFloatingGunAt(0)->GetTarget();
		const AGSEnemyCharacter* TargetLeft = GetFloatingGunAt(1)->GetTarget();
		AddInfo(FString::Printf(TEXT("[gun] two enemies: right gun -> %s, left gun -> %s"), *GetNameSafe(TargetRight), *GetNameSafe(TargetLeft)));
		TestTrue(TEXT("Two enemies: different targets"), TargetRight && TargetLeft && TargetRight != TargetLeft);
		TestTrue(TEXT("Two enemies: both are shot at"), (TargetRight == S->A.Get() || TargetRight == S->B.Get()) && (TargetLeft == S->A.Get() || TargetLeft == S->B.Get()));
		// Each gun alone: one gun's damage per second at level 2.
		S->HealthA = Health(S->A);
		S->HealthB = Health(S->B);
		S->Shots[0] = GetFloatingGunAt(0)->GetShotsFired();
		S->Shots[1] = GetFloatingGunAt(1)->GetShotsFired();
		S->WindowStart = Now();
	});
	WaitWorldSeconds(this, 4.0);
	Step([this, S, Now, Health]()
	{
		const double Seconds = Now() - S->WindowStart;
		const float DpsA = (S->HealthA - Health(S->A)) / Seconds;
		const float DpsB = (S->HealthB - Health(S->B)) / Seconds;
		AddInfo(FString::Printf(TEXT("[gun] level 2, one gun per cop over %.2f s: %.1f and %.1f damage per second (%d and %d shots); expected 8 x 1.5 = 12"),
			Seconds, DpsA, DpsB, GetFloatingGunAt(0)->GetShotsFired() - S->Shots[0], GetFloatingGunAt(1)->GetShotsFired() - S->Shots[1]));
		TestTrue(TEXT("Still on different targets"), GetFloatingGunAt(0)->GetTarget() != GetFloatingGunAt(1)->GetTarget());
		TestTrue(TEXT("Cop A takes one gun's damage (about 12 a second)"), DpsA > 8.f && DpsA < 16.f);
		TestTrue(TEXT("Cop B takes one gun's damage (about 12 a second)"), DpsB > 8.f && DpsB < 16.f);

		// B dies: both guns go back to A.
		ApplyDamage(S->B->GetAbilitySystemComponent(), 1000000.f);
	});
	WaitWorldSeconds(this, 0.5);
	Step([this, S, Now]()
	{
		TestTrue(TEXT("B dead: the right gun shoots A"), GetFloatingGunAt(0)->GetTarget() == S->A.Get());
		TestTrue(TEXT("B dead: the left gun shoots A"), GetFloatingGunAt(1)->GetTarget() == S->A.Get());
		// The schedule through a level pick: 3 more levels (to 5) 1 s into a 3 s window.
		S->WindowEnd = Now() + 3.0;
		S->GrantAt = Now() + 1.0;
	});
	WaitUntil(this, TEXT("both guns on schedule through the level 5 pick"), [this, S, Now]()
	{
		for (int32 Index = 0; Index < 2; ++Index)
		{
			const AGSFloatingGun* Gun = GetFloatingGunAt(Index);
			const int32 Expected = 1 + FMath::FloorToInt((Now() - Gun->GetBurstStartTime()) / Gun->GetBurstInterval() + 1e-6);
			++S->ScheduleChecks;
			if (Gun->GetBurstShots() != Expected)
			{
				++S->ScheduleMisses;
				AddError(FString::Printf(TEXT("Gun %d schedule: %d shots at %.3f s into the burst (interval %.4f), expected %d"), Index,
					Gun->GetBurstShots(), Now() - Gun->GetBurstStartTime(), Gun->GetBurstInterval(), Expected));
			}
			if (S->bGranted && FMath::IsNearlyEqual(Gun->GetBurstInterval(), GetGameMode()->GetFloatingGunSettings()->GetShotInterval(3.f), 1e-9))
			{
				S->bRetimed[Index] = true;
			}
		}
		if (!S->bGranted && Now() >= S->GrantAt)
		{
			UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("FloatingGun"), TEXT("3") });
			S->bGranted = true;
		}
		return Now() >= S->WindowEnd;
	}, 30.0);
	Step([this, S, Now, Health]()
	{
		TestEqual(TEXT("Level 5"), GetAttr(UGSAttributeSet::GetFloatingGunLevelAttribute()), 5.f, 0.001f);
		TestEqual(TEXT("Level 5: power 3 (three Common picks after the guns)"), GetAttr(UGSAttributeSet::GetFloatingGunPowerAttribute()), 3.f, 0.0001f);
		TestEqual(TEXT("Level 5: still two guns (never more)"), GetPlayer()->GetFloatingGuns()->GetGuns().Num(), 2);
		TestEqual(TEXT("Level 5: two gun actors in the world"), CountLiveFloatingGuns(), 2);
		TestEqual(TEXT("Every frame on schedule, before and after the pick"), S->ScheduleMisses, 0);
		AddInfo(FString::Printf(TEXT("[gun] %d gun-frames checked against the schedule"), S->ScheduleChecks));
		for (int32 Index = 0; Index < 2; ++Index)
		{
			const AGSFloatingGun* Gun = GetFloatingGunAt(Index);
			TestTrue(FString::Printf(TEXT("Gun %d: the schedule switched to the level 5 interval"), Index), S->bRetimed[Index]);
			TestEqual(FString::Printf(TEXT("Gun %d: 1.95 shots a second"), Index), 1.0 / Gun->GetShotInterval(), 1.95, 0.0001);
			TestEqual(FString::Printf(TEXT("Gun %d: x1.3 damage"), Index), Gun->GetDamageMultiplier(), 1.3f, 0.0001f);
		}
		// Damage at level 5: every hit 8 x 1.3 = 10.4 (Damage 1, no crits).
		S->HealthA = Health(S->A);
		S->HitsBefore = GetProjectiles()->GetNumHitTargets();
		S->WindowStart = Now();
	});
	WaitWorldSeconds(this, 4.0);
	Step([this, S, Now, Health]()
	{
		const double Seconds = Now() - S->WindowStart;
		const int32 Hits = GetProjectiles()->GetNumHitTargets() - S->HitsBefore;
		const float Dealt = S->HealthA - Health(S->A);
		const float Dps = Dealt / Seconds;
		TestTrue(TEXT("Level 5: both guns hit"), Hits >= 12);
		TestEqual(TEXT("Level 5: 10.4 per hit (8 x 1.3)"), Dealt, Hits * 10.4f, 0.01f * FMath::Max(Hits, 1));
		TestTrue(TEXT("Level 5: about 40.6 damage a second from both guns"), Dps > 34.f && Dps < 47.f);

		// Next to the rifle (held fire, Damage 1).
		UGSDebugLibrary::GiveWeaponTo(GetPC(), UGSDebugLibrary::FindWeaponData(TEXT("Rifle"))); // Prompt 66b: a run starts with the pistol only
		const UGSWeaponComponent* Weapons = GetPlayer()->GetWeaponComponent();
		const UGSWeaponData* Rifle = Weapons ? Weapons->GetCurrentWeaponData() : nullptr;
		if (TestNotNull(TEXT("The rifle"), Rifle))
		{
			const float RifleBurst = Rifle->Damage * Rifle->FireRateRPM / 60.f;
			const float RifleSustained = Rifle->Damage * Rifle->MagazineSize / (Rifle->MagazineSize * Rifle->GetRefireInterval(1.f) + Rifle->ReloadTime);
			const UGSFloatingGunSettings* Settings = GetGameMode()->GetFloatingGunSettings();
			AddInfo(FString::Printf(TEXT("[gun] damage per second at Damage 1, no crits: one gun level 1 %.1f, level 5 %.1f (measured %.1f per gun over %.2f s, %d hits); rifle %.0f while firing, %.0f with reloads"),
				Settings->Damage / Settings->GetShotInterval(0.f), Settings->Damage * Settings->GetDamageMultiplier(3.f) / Settings->GetShotInterval(3.f),
				Dps * 0.5f, Seconds, Hits, RifleBurst, RifleSustained));
		}

		// A new run removes the guns.
		RemoveAllEnemies(GetPIEWorld());
		GetGameMode()->RestartRunWithSeed(39);
		TestEqual(TEXT("New run: FloatingGunLevel 0"), GetAttr(UGSAttributeSet::GetFloatingGunLevelAttribute()), 0.f, 0.001f);
	});
	WaitFrames(this, 2);
	Step([this]()
	{
		TestEqual(TEXT("New run: no guns"), GetPlayer()->GetFloatingGuns()->GetGuns().Num(), 0);
		TestEqual(TEXT("New run: no gun actors left"), CountLiveFloatingGuns(), 0);
		GetGameMode()->SetHealthOrbDropChanceOverride(-1.f);
		RestoreWorldSpeed();
	});
	EndPIE();
	return true;
}
// ---------------------------------------------------------------------------
// Upgrade picks (M2c, Prompt 41): category data, a value per pick by rarity, totals on one effect, the weapon-pick rule
// ---------------------------------------------------------------------------

namespace GSTests
{
	/** What one upgrade's data says, and what a Common pick gave before Prompt 41 (one GE stack of BaseValue). */
	struct FPickExpect
	{
		const TCHAR* Name;
		EGSUpgradeCategory Category;
		bool bLegendary;
		bool bWhole;
		float BaseValue; // = the old per-stack value
		bool bPercent;
		FGameplayAttribute Attribute;
	};

	TArray<FPickExpect> GetPickExpectations()
	{
		using A = UGSAttributeSet;
		const EGSUpgradeCategory Stat = EGSUpgradeCategory::StatBoost;
		const EGSUpgradeCategory Ability = EGSUpgradeCategory::Ability;
		return {
			{ TEXT("Damage"), Stat, false, false, 0.10f, true, A::GetDamageAttribute() },
			{ TEXT("FireRate"), Stat, false, false, 0.08f, true, A::GetFireRateAttribute() },
			{ TEXT("ReloadSpeed"), Stat, false, false, 0.10f, true, A::GetReloadSpeedAttribute() },
			{ TEXT("MoveSpeed"), Stat, false, false, 0.08f, true, A::GetMoveSpeedAttribute() },
			{ TEXT("Magnet"), Stat, false, false, 0.15f, true, A::GetPickupRadiusAttribute() },
			{ TEXT("BiggerMags"), Stat, false, false, 0.15f, true, A::GetMagazineSizeMultiplierAttribute() },
			{ TEXT("LoadedDice"), Stat, false, false, 0.05f, false, A::GetCritChanceAttribute() },
			{ TEXT("ExtraJump"), Ability, false, true, 1.f, false, A::GetExtraJumpsAttribute() },
			{ TEXT("DashCharge"), Ability, false, true, 1.f, false, A::GetExtraDashChargesAttribute() },
			{ TEXT("FloatingShield"), Ability, false, true, 1.f, false, A::GetShieldsAttribute() },
			{ TEXT("PiercingRounds"), Ability, false, true, 1.f, false, A::GetPierceAttribute() },
			{ TEXT("Leech"), Ability, false, true, 1.f, false, A::GetHealthOnKillAttribute() },
			{ TEXT("PowderKeg"), Ability, false, false, 1.f, false, A::GetPowderKegAttribute() },
			{ TEXT("SecondWind"), Ability, true, false, 1.f, false, A::GetSecondWindsAttribute() },
			{ TEXT("FloatingGun"), EGSUpgradeCategory::Weapon, false, false, 1.f, false, A::GetFloatingGunPowerAttribute() },
			{ TEXT("RazorCards"), EGSUpgradeCategory::Weapon, false, false, 1.f, false, A::GetRazorCardsPowerAttribute() },
			{ TEXT("BarbedWire"), EGSUpgradeCategory::Weapon, false, false, 1.f, false, A::GetBarbedWirePowerAttribute() },
			{ TEXT("Dynamite"), EGSUpgradeCategory::Weapon, false, false, 1.f, false, A::GetDynamitePowerAttribute() },
			{ TEXT("LuckyCoin"), EGSUpgradeCategory::Weapon, false, false, 1.f, false, A::GetLuckyCoinPowerAttribute() },
			{ TEXT("Molotov"), EGSUpgradeCategory::Weapon, false, false, 1.f, false, A::GetMolotovPowerAttribute() },
			{ TEXT("Tomahawk"), EGSUpgradeCategory::Weapon, false, false, 1.f, false, A::GetTomahawkPowerAttribute() },
		};
	}

	/** The attribute after a total value: base x (1 + total) for percent upgrades, base + total otherwise. */
	float ExpectedAfter(const FPickExpect& E, float Base, float Total)
	{
		return E.bPercent ? Base * (1.f + Total) : Base + Total;
	}

	const float PickMultipliers[] = { 1.f, 1.5f, 2.f, 3.f };
	const float PickWholeUnits[] = { 1.f, 0.f, 2.f, 3.f };
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSUpgradePickValuesTest, "BanditBaller.Upgrades.PickValues", GSTests::TestFlags)
bool FGSUpgradePickValuesTest::RunTest(const FString& Parameters)
{
	BeginPIE(this);

	// Data: the pool's multipliers, every upgrade's category and Common value.
	Step([this]()
	{
		AGSGameMode* GameMode = GetGameMode();
		GameMode->SetRoundTimerPaused(true);
		GameMode->SetHealthOrbDropChanceOverride(0.f);
		const UGSUpgradePool* Pool = GameMode->GetUpgradePool();
		if (!TestNotNull(TEXT("DA_UpgradePool"), Pool))
		{
			return;
		}
		for (const EGSUpgradeRarity Rarity : UGSUpgradePool::GetAllRarities())
		{
			const int32 R = static_cast<int32>(Rarity);
			TestEqual(FString::Printf(TEXT("%s multiplier"), *UGSUpgradeData::GetRarityName(Rarity)), Pool->GetRarityValueMultiplier(Rarity), PickMultipliers[R], 0.0001f);
			const float* Whole = Pool->WholeUnitValues.Find(Rarity);
			TestEqual(FString::Printf(TEXT("%s whole-unit value"), *UGSUpgradeData::GetRarityName(Rarity)), Whole ? *Whole : 0.f, PickWholeUnits[R], 0.0001f);
		}

		TArray<const UGSUpgradeData*> Seen;
		for (const GSTests::FPickExpect& E : GSTests::GetPickExpectations())
		{
			const UGSUpgradeData* Upgrade = UGSDebugLibrary::FindUpgradeData(E.Name);
			if (!TestNotNull(FString::Printf(TEXT("DA_Upgrade_%s"), E.Name), Upgrade))
			{
				continue;
			}
			Seen.Add(Upgrade);
			TestTrue(FString::Printf(TEXT("%s: category"), E.Name), Upgrade->Category == E.Category);
			TestEqual(FString::Printf(TEXT("%s: Legendary ability"), E.Name), Upgrade->bLegendaryAbility, E.bLegendary);
			TestEqual(FString::Printf(TEXT("%s: whole units"), E.Name), Upgrade->bWholeUnits, E.bWhole);
			TestEqual(FString::Printf(TEXT("%s: BaseValue (one Common pick = one pick before Prompt 41)"), E.Name), Upgrade->BaseValue, E.BaseValue, 0.0001f);
			TestEqual(FString::Printf(TEXT("%s: AppearanceWeight 1"), E.Name), Upgrade->AppearanceWeight, 1.f, 0.0001f);
			TestEqual(FString::Printf(TEXT("%s: percent upgrade"), E.Name), Upgrade->IsPercentUpgrade(), E.bPercent);
			TestTrue(FString::Printf(TEXT("%s: in DA_UpgradePool"), E.Name), Pool->Upgrades.Contains(Upgrade));
		}
		TestEqual(TEXT("All 21 upgrades checked"), Seen.Num(), 21);
		TestEqual(TEXT("Every pool upgrade checked"), Pool->Upgrades.Num(), Seen.Num());
		const UGSUpgradeData* Gun = UGSDebugLibrary::FindUpgradeData(TEXT("FloatingGun"));
		TestEqual(TEXT("Floating Gun: its first two picks give the guns"), Gun ? Gun->WeaponGivingPicks : 0, 2);

		// Card numbers are unchanged (they show BaseValue).
		const UGSUpgradeData* Damage = UGSDebugLibrary::FindUpgradeData(TEXT("Damage"));
		TestEqual(TEXT("Damage card: 10 per pick"), Damage ? Damage->GetPerStackValue() : 0.f, 10.f, 0.001f);
		TestEqual(TEXT("FormatValue: +25% damage"), Damage ? Damage->FormatValue(0.25f) : FString(), FString(TEXT("+25% damage")));

		// What every upgrade's card line reads for a Common pick and for its Legendary pick (plurals included).
		struct FText2 { const TCHAR* Name; const TCHAR* Common; const TCHAR* Legendary; };
		for (const FText2& E : {
			FText2{ TEXT("Damage"), TEXT("+10% damage"), TEXT("+30% damage") },
			FText2{ TEXT("FireRate"), TEXT("+8% fire rate"), TEXT("+24% fire rate") },
			FText2{ TEXT("ReloadSpeed"), TEXT("+10% reload speed"), TEXT("+30% reload speed") },
			FText2{ TEXT("MoveSpeed"), TEXT("+8% move speed"), TEXT("+24% move speed") },
			FText2{ TEXT("Magnet"), TEXT("+15% pickup radius"), TEXT("+45% pickup radius") },
			FText2{ TEXT("BiggerMags"), TEXT("+15% magazine size"), TEXT("+45% magazine size") },
			FText2{ TEXT("LoadedDice"), TEXT("+5% critical hit chance"), TEXT("+15% critical hit chance") },
			FText2{ TEXT("ExtraJump"), TEXT("+1 air jump"), TEXT("+3 air jumps") },
			FText2{ TEXT("DashCharge"), TEXT("+1 dash charge"), TEXT("+3 dash charges") },
			FText2{ TEXT("FloatingShield"), TEXT("+1 floating shield"), TEXT("+3 floating shields") },
			FText2{ TEXT("PiercingRounds"), TEXT("+1 enemy pierced per shot"), TEXT("+3 enemies pierced per shot") },
			FText2{ TEXT("Leech"), TEXT("+1 health per kill"), TEXT("+3 health per kill") },
			FText2{ TEXT("PowderKeg"), TEXT("+3% chance that a kill explodes"), TEXT("+9% chance that a kill explodes") },
			FText2{ TEXT("SecondWind"), TEXT("+1 Second Wind"), TEXT("+1 Second Wind") },
			FText2{ TEXT("FloatingGun"), TEXT("+10% floating gun damage and fire rate"), TEXT("+30% floating gun damage and fire rate") },
			FText2{ TEXT("RazorCards"), TEXT("+10% Razor Cards damage and fire rate"), TEXT("+30% Razor Cards damage and fire rate") },
			FText2{ TEXT("BarbedWire"), TEXT("+10% Barbed Wire damage, +5% size"), TEXT("+30% Barbed Wire damage, +15% size") },
			FText2{ TEXT("Dynamite"), TEXT("+10% Dynamite damage, +5% blast size"), TEXT("+30% Dynamite damage, +15% blast size") },
			FText2{ TEXT("LuckyCoin"), TEXT("+10% Lucky Coin damage"), TEXT("+30% Lucky Coin damage") },
			FText2{ TEXT("Molotov"), TEXT("+10% Molotov burn damage, +5% patch size"), TEXT("+30% Molotov burn damage, +15% patch size") },
			FText2{ TEXT("Tomahawk"), TEXT("+10% Tomahawk damage"), TEXT("+30% Tomahawk damage") } })
		{
			const UGSUpgradeData* Upgrade = UGSDebugLibrary::FindUpgradeData(E.Name);
			if (!Upgrade)
			{
				continue;
			}
			// Picks after the weapon's guns, so the Floating Gun line shows its full multiplier.
			const int32 Before = Upgrade->Category == EGSUpgradeCategory::Weapon ? Upgrade->WeaponGivingPicks : 0;
			TestEqual(FString::Printf(TEXT("%s Common card line"), E.Name), Upgrade->FormatValueText(Pool->GetPickValue(Upgrade, EGSUpgradeRarity::Common, Before)).ToString(), FString(E.Common));
			TestEqual(FString::Printf(TEXT("%s Legendary card line"), E.Name), Upgrade->FormatValueText(Pool->GetPickValue(Upgrade, EGSUpgradeRarity::Legendary, Before)).ToString(), FString(E.Legendary));
			TestFalse(FString::Printf(TEXT("%s description has no numbers"), E.Name),
				Upgrade->GetFormattedDescription(Before).ToString().Contains(TEXT("%")) || Upgrade->GetFormattedDescription(Before).ToString().Contains(TEXT("+")));
		}
		const UGSUpgradeData* Magnet = UGSDebugLibrary::FindUpgradeData(TEXT("Magnet"));
		TestEqual(TEXT("A Rare Magnet pick: +22.5%"), Magnet ? Magnet->FormatValueText(0.225f).ToString() : FString(), FString(TEXT("+22.5% pickup radius")));
		EGSUpgradeRarity Parsed = EGSUpgradeRarity::Common;
		TestTrue(TEXT("ParseRarity epic"), UGSUpgradeData::ParseRarity(TEXT("epic"), Parsed) && Parsed == EGSUpgradeRarity::Epic);
		TestTrue(TEXT("ParseRarity L"), UGSUpgradeData::ParseRarity(TEXT("L"), Parsed) && Parsed == EGSUpgradeRarity::Legendary);
		TestFalse(TEXT("ParseRarity Mythic"), UGSUpgradeData::ParseRarity(TEXT("Mythic"), Parsed));
	});

	// One pick of every rarity for each stat boost and ability: the values add up on one effect.
	Step([this]()
	{
		UGSUpgradeComponent* Upgrades = GetPlayerUpgrades();
		for (const GSTests::FPickExpect& E : GSTests::GetPickExpectations())
		{
			const UGSUpgradeData* Upgrade = UGSDebugLibrary::FindUpgradeData(E.Name);
			if (!Upgrade || E.bLegendary || E.Category == EGSUpgradeCategory::Weapon)
			{
				continue;
			}
			const float Base = GetAttr(E.Attribute);
			const float Tolerance = FMath::Max(0.001f, Base * 0.0001f);
			float Total = 0.f;
			int32 Picks = 0;
			for (const EGSUpgradeRarity Rarity : UGSUpgradePool::GetAllRarities())
			{
				const int32 R = static_cast<int32>(Rarity);
				const FString What = FString::Printf(TEXT("%s %s pick"), E.Name, *UGSUpgradeData::GetRarityName(Rarity));
				if (E.bWhole && Rarity == EGSUpgradeRarity::Rare)
				{
					AddExpectedMessage(TEXT("has no Rare version"), EAutomationExpectedErrorFlags::Contains, 1);
					TestFalse(What + TEXT(": refused (whole units have no Rare)"), Upgrades->GrantUpgrade(Upgrade, Rarity, TEXT("Test")));
					TestEqual(What + TEXT(": attribute unchanged"), GetAttr(E.Attribute), ExpectedAfter(E, Base, Total), Tolerance);
					continue;
				}
				const float Value = E.BaseValue * (E.bWhole ? PickWholeUnits[R] : PickMultipliers[R]);
				TestTrue(What + TEXT(": granted"), Upgrades->GrantUpgrade(Upgrade, Rarity, TEXT("Test")));
				Total += Value;
				++Picks;
				TestEqual(What + TEXT(": attribute"), GetAttr(E.Attribute), ExpectedAfter(E, Base, Total), Tolerance);
				if (Rarity == EGSUpgradeRarity::Common)
				{
					// The rule for this prompt: a Common pick gives exactly what a pick gave before.
					TestEqual(What + TEXT(": the same as one pick before Prompt 41"), GetAttr(E.Attribute),
						E.bPercent ? Base * (1.f + E.BaseValue) : Base + E.BaseValue, Tolerance);
				}
			}
			TestEqual(FString::Printf(TEXT("%s: picks"), E.Name), Upgrades->GetStacks(Upgrade), Picks);
			TestEqual(FString::Printf(TEXT("%s: total value"), E.Name), Upgrades->GetTotalValue(Upgrade), Total, 0.0001f);
			TestEqual(FString::Printf(TEXT("%s: one active effect"), E.Name), GetActiveUpgradeEffectCount(Upgrade), 1);
			const FGSUpgradeStack* Entry = Upgrades->FindEntry(Upgrade);
			TestEqual(FString::Printf(TEXT("%s: every pick recorded"), E.Name), Entry ? Entry->Picks.Num() : -1, Picks);
		}

		// What the totals mean in play.
		const AGSPlayerState* PS = GetPC()->GetPlayerState<AGSPlayerState>();
		TestEqual(TEXT("Floating shields follow (1 + 2 + 3)"), PS->GetShieldComponent()->GetNumShields(), 6);
		TestEqual(TEXT("Air jumps follow"), GetPlayer()->JumpMaxCount, 7);
		TestEqual(TEXT("Powder Keg 7.5 stacks: 22.5% chance"), GetGameMode()->GetPowderKegChance(PS), 0.225f, 0.0001f);
		TestEqual(TEXT("Loaded Dice: 5 + 7.5 + 10 + 15 = 37.5%"), GetAttr(UGSAttributeSet::GetCritChanceAttribute()), 0.375f, 0.0001f);

		// The console: gs.Upgrade.Grant <Name> [Count] [Rarity].
		const UGSUpgradeData* Damage = UGSDebugLibrary::FindUpgradeData(TEXT("Damage"));
		const float DamageBefore = GetAttr(UGSAttributeSet::GetDamageAttribute());
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("Damage"), TEXT("2"), TEXT("Epic") });
		TestEqual(TEXT("gs.Upgrade.Grant Damage 2 Epic: +40%"), GetAttr(UGSAttributeSet::GetDamageAttribute()), DamageBefore + 0.4f, 0.0001f);
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("Damage"), TEXT("Legendary") });
		TestEqual(TEXT("gs.Upgrade.Grant Damage Legendary: +30% more"), GetAttr(UGSAttributeSet::GetDamageAttribute()), DamageBefore + 0.7f, 0.0001f);
		TestEqual(TEXT("Damage picks"), Upgrades->GetStacks(Damage), 7);
		AddExpectedMessage(TEXT("has no Rare version"), EAutomationExpectedErrorFlags::Contains, 1);
		TestEqual(TEXT("gs.Upgrade.Grant ExtraJump 1 Rare: refused"), UGSDebugLibrary::GrantUpgradeTo(GetPC(), TEXT("ExtraJump"), 1, EGSUpgradeRarity::Rare), 0);
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeList"), {});
	});

	// Floating Gun: picks 1 and 2 give the guns (multiplier - 1 power each), later picks the multiplier.
	Step([this]()
	{
		const UGSUpgradeData* Gun = UGSDebugLibrary::FindUpgradeData(TEXT("FloatingGun"));
		UGSUpgradeComponent* Upgrades = GetPlayerUpgrades();
		TestTrue(TEXT("Floating Gun Rare first pick"), Upgrades->GrantUpgrade(Gun, EGSUpgradeRarity::Rare, TEXT("Test")));
		TestEqual(TEXT("Rare first pick: one pick"), GetAttr(UGSAttributeSet::GetFloatingGunLevelAttribute()), 1.f, 0.0001f);
		TestEqual(TEXT("Rare first pick: power 0.5"), GetAttr(UGSAttributeSet::GetFloatingGunPowerAttribute()), 0.5f, 0.0001f);
		TestTrue(TEXT("Floating Gun Legendary second pick"), Upgrades->GrantUpgrade(Gun, EGSUpgradeRarity::Legendary, TEXT("Test")));
		TestEqual(TEXT("Legendary second pick (the second gun): power 0.5 + 2"), GetAttr(UGSAttributeSet::GetFloatingGunPowerAttribute()), 2.5f, 0.0001f);
		TestTrue(TEXT("Floating Gun Common third pick"), Upgrades->GrantUpgrade(Gun, EGSUpgradeRarity::Common, TEXT("Test")));
		TestEqual(TEXT("Common third pick: +1 power"), GetAttr(UGSAttributeSet::GetFloatingGunPowerAttribute()), 3.5f, 0.0001f);
		TestTrue(TEXT("Floating Gun Epic fourth pick"), Upgrades->GrantUpgrade(Gun, EGSUpgradeRarity::Epic, TEXT("Test")));
		TestEqual(TEXT("Epic fourth pick: +2 power"), GetAttr(UGSAttributeSet::GetFloatingGunPowerAttribute()), 5.5f, 0.0001f);
		TestEqual(TEXT("Four picks"), GetAttr(UGSAttributeSet::GetFloatingGunLevelAttribute()), 4.f, 0.0001f);
		TestEqual(TEXT("Floating Gun total value = power"), Upgrades->GetTotalValue(Gun), 5.5f, 0.0001f);
	});
	WaitFrames(this, 2);
	Step([this]()
	{
		TestEqual(TEXT("Two guns"), GetPlayer()->GetFloatingGuns()->GetGuns().Num(), 2);
		const AGSFloatingGun* Right = GetFloatingGunAt(0);
		if (TestNotNull(TEXT("A gun"), Right))
		{
			TestEqual(TEXT("Power 5.5: x1.55 damage"), Right->GetDamageMultiplier(), 1.55f, 0.0001f);
			TestEqual(TEXT("Power 5.5: 1.5 x 1.55 shots a second"), 1.0 / Right->GetShotInterval(), 1.5 * 1.55, 0.0001);
		}

		// Second Wind: no rarities, one charge per pick, and a used one takes one pick back. Ready shields would block
		// the killing blow first, so this runs in a fresh run.
		GetGameMode()->RestartRunWithSeed(41);
		const UGSUpgradeData* SecondWind = UGSDebugLibrary::FindUpgradeData(TEXT("SecondWind"));
		UGSUpgradeComponent* Upgrades = GetPlayerUpgrades();
		TestTrue(TEXT("Second Wind Common pick"), Upgrades->GrantUpgrade(SecondWind, EGSUpgradeRarity::Common, TEXT("Test")));
		TestTrue(TEXT("Second Wind Legendary pick"), Upgrades->GrantUpgrade(SecondWind, EGSUpgradeRarity::Legendary, TEXT("Test")));
		TestTrue(TEXT("Second Wind Rare pick (no rarities: allowed)"), Upgrades->GrantUpgrade(SecondWind, EGSUpgradeRarity::Rare, TEXT("Test")));
		TestEqual(TEXT("Three picks = three charges, whatever the rarity"), GetAttr(UGSAttributeSet::GetSecondWindsAttribute()), 3.f, 0.0001f);
		ApplyDamage(GetPlayerASC(), 99999.f);
		TestFalse(TEXT("The killing blow used a Second Wind"), GetPlayer()->GetHealthComponent()->IsDead());
		TestEqual(TEXT("One charge used: 2 left"), GetAttr(UGSAttributeSet::GetSecondWindsAttribute()), 2.f, 0.0001f);
		TestEqual(TEXT("One pick taken back"), Upgrades->GetStacks(SecondWind), 2);
		TestEqual(TEXT("Total value 2"), Upgrades->GetTotalValue(SecondWind), 2.f, 0.0001f);
		TestEqual(TEXT("Still one active effect"), GetActiveUpgradeEffectCount(SecondWind), 1);

		// A new run removes everything.
		GetGameMode()->RestartRunWithSeed(42);
		TestEqual(TEXT("New run: no picks"), Upgrades->GetTotalPicks(), 0);
		TestEqual(TEXT("New run: no Second Winds"), GetAttr(UGSAttributeSet::GetSecondWindsAttribute()), 0.f, 0.0001f);
		TestEqual(TEXT("New run: no effects left"), GetActiveUpgradeEffectCount(SecondWind), 0);
		TestEqual(TEXT("New run: Floating Gun power 0"), GetAttr(UGSAttributeSet::GetFloatingGunPowerAttribute()), 0.f, 0.0001f);
		GetGameMode()->SetHealthOrbDropChanceOverride(-1.f);
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// Weapon slots (M2c, Prompt 43): MaxWeapons, the first offer's weapon card, the card label, HUD slots, run summary
// ---------------------------------------------------------------------------

namespace GSTests
{
	bool OfferHasWeapon(const TArray<FGSUpgradeChoice>& Offer)
	{
		return Offer.ContainsByPredicate([](const FGSUpgradeChoice& C) { return C.Upgrade->Category == EGSUpgradeCategory::Weapon; });
	}

	/** Index of the first card that isn't a weapon (0 if they all are). */
	int32 FirstNonWeaponCard(const TArray<FGSUpgradeChoice>& Offer)
	{
		return FMath::Max(Offer.IndexOfByPredicate([](const FGSUpgradeChoice& C) { return C.Upgrade->Category != EGSUpgradeCategory::Weapon; }), 0);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSWeaponSlotsTest, "BanditBaller.Upgrades.WeaponSlots", GSTests::TestFlags)
bool FGSWeaponSlotsTest::RunTest(const FString& Parameters)
{
	struct FWeaponState
	{
		TStrongObjectPtr<UGSUpgradePool> TestPool;
		TStrongObjectPtr<UGSUpgradeData> TestWeapon;
	};
	TSharedRef<FWeaponState> S = MakeShared<FWeaponState>();
	auto GetPS = []() { return GetPC() ? GetPC()->GetPlayerState<AGSPlayerState>() : nullptr; };

	BeginPIE(this);

	// The roll rules on test pools (two test weapons, three stat boosts).
	Step([this]()
	{
		AGSGameMode* GameMode = GetGameMode();
		GameMode->SetRoundTimerPaused(true);
		const UGSUpgradePool* Pool = GameMode->GetUpgradePool();
		if (!TestNotNull(TEXT("DA_UpgradePool"), Pool))
		{
			return;
		}
		TestEqual(TEXT("MaxWeapons 3"), Pool->MaxWeapons, 3);

		UGSUpgradeData* W1 = MakeTestUpgrade(TEXT("TestWeapon_1"), EGSUpgradeCategory::Weapon);
		UGSUpgradeData* W2 = MakeTestUpgrade(TEXT("TestWeapon_2"), EGSUpgradeCategory::Weapon);
		UGSUpgradePool* Test = MakeTestPool({ W1, W2, MakeTestUpgrade(TEXT("TestStat_1")), MakeTestUpgrade(TEXT("TestStat_2")), MakeTestUpgrade(TEXT("TestStat_3")) });
		Test->MaxWeapons = 1;
		auto NoneOwned = [](const UGSUpgradeData*) { return 0; };
		auto OwnsW1 = [W1](const UGSUpgradeData* U) { return U == W1 ? 1 : 0; };
		FRandomStream Stream(43);

		auto Seen = [&Stream, Test](TFunctionRef<int32(const UGSUpgradeData*)> GetStacks, const UGSUpgradeData* Weapon, bool bWeaponCard)
		{
			int32 Count = 0;
			for (int32 i = 0; i < 400; ++i)
			{
				Count += OfferContains(Test->RollOffer(Stream, GetStacks, bWeaponCard), Weapon) ? 1 : 0;
			}
			return Count;
		};
		TestTrue(TEXT("MaxWeapons 1, none owned: weapon 1 is offered"), Seen(NoneOwned, W1, false) > 0);
		TestTrue(TEXT("MaxWeapons 1, none owned: weapon 2 is offered"), Seen(NoneOwned, W2, false) > 0);
		TestEqual(TEXT("MaxWeapons 1, weapon 1 owned: weapon 2 is never offered"), Seen(OwnsW1, W2, false), 0);
		TestTrue(TEXT("MaxWeapons 1, weapon 1 owned: weapon 1 is still offered (an upgrade)"), Seen(OwnsW1, W1, false) > 0);
		TestFalse(TEXT("CanOfferWeapon: no free slot for weapon 2"), Test->CanOfferWeapon(W2, OwnsW1));
		TestTrue(TEXT("CanOfferWeapon: the owned one"), Test->CanOfferWeapon(W1, OwnsW1));
		Test->MaxWeapons = 2;
		TestTrue(TEXT("MaxWeapons 2, weapon 1 owned: weapon 2 is offered again"), Seen(OwnsW1, W2, false) > 0);
		TestEqual(TEXT("Owned weapons counted"), Test->CountOwnedWeapons(OwnsW1), 1);

		// The first offer's weapon card: always there, its rarity rolled, anywhere in the offer.
		Test->MaxWeapons = 1;
		bool bAlways = true, bFull = true;
		int32 AtIndex[3] = {};
		int32 Rare = 0, Common = 0;
		for (int32 i = 0; i < 400; ++i)
		{
			const TArray<FGSUpgradeChoice> Offer = Test->RollOffer(Stream, NoneOwned, true);
			bAlways &= OfferHasWeapon(Offer);
			bFull &= Offer.Num() == 3 && AllDifferent(Offer);
			const int32 Index = Offer.IndexOfByPredicate([](const FGSUpgradeChoice& C) { return C.Upgrade->Category == EGSUpgradeCategory::Weapon; });
			if (Offer.IsValidIndex(Index))
			{
				++AtIndex[FMath::Min(Index, 2)];
				Rare += Offer[Index].Rarity == EGSUpgradeRarity::Rare ? 1 : 0;
				Common += Offer[Index].Rarity == EGSUpgradeRarity::Common ? 1 : 0;
			}
		}
		TestTrue(TEXT("Weapon card in every first offer"), bAlways);
		TestTrue(TEXT("First offers still have 3 different cards"), bFull);
		TestTrue(TEXT("The weapon card can be on any of the 3 cards"), AtIndex[0] > 0 && AtIndex[1] > 0 && AtIndex[2] > 0);
		AddInfo(FString::Printf(TEXT("Forced weapon card rarity over 400: %d Common, %d Rare"), Common, Rare));
		TestTrue(TEXT("Its rarity is rolled as usual (Common and Rare both come up)"), Common > 0 && Rare > 0);
		bool bOwnedOnly = true;
		for (int32 i = 0; i < 200; ++i)
		{
			const TArray<FGSUpgradeChoice> Offer = Test->RollOffer(Stream, OwnsW1, true);
			bOwnedOnly &= OfferContains(Offer, W1) && !OfferContains(Offer, W2);
		}
		TestTrue(TEXT("Slots full: the first offer's weapon card is the owned weapon"), bOwnedOnly);
		Test->MaxWeapons = 0;
		const TArray<FGSUpgradeChoice> NoWeapons = Test->RollOffer(Stream, NoneOwned, true);
		TestTrue(TEXT("MaxWeapons 0: no weapon card, still 3 cards"), !OfferHasWeapon(NoWeapons) && NoWeapons.Num() == 3);

		// The card label.
		const UGSUpgradeData* Gun = UGSDebugLibrary::FindUpgradeData(TEXT("FloatingGun"));
		TestEqual(TEXT("Not owned: NEW WEAPON"), UGSUpgradeCardWidget::GetCategoryLabel(Gun, 0).ToString(), FString(TEXT("NEW WEAPON")));
		TestEqual(TEXT("Owned: WEAPON UPGRADE"), UGSUpgradeCardWidget::GetCategoryLabel(Gun, 1).ToString(), FString(TEXT("WEAPON UPGRADE")));
		TestEqual(TEXT("Not a weapon: its category"), UGSUpgradeCardWidget::GetCategoryLabel(UGSDebugLibrary::FindUpgradeData(TEXT("Damage")), 0).ToString(), FString(TEXT("STAT BOOST")));
	});

	// The real first offer of a run: a weapon card, kept by rerolls, gone after the first pick; back on a new run.
	Step([this, GetPS]()
	{
		AGSGameMode* GameMode = GetGameMode();
		AGSPlayerState* PS = GetPS();
		UGSUpgradeComponent* Upgrades = GetPlayerUpgrades();
		GameMode->RestartRunWithSeed(4301);
		TestTrue(TEXT("A new run: the first offer is pending"), Upgrades->IsFirstOfferPending());
		GameMode->AwardXP(PS, 100.f, false);
		TestTrue(TEXT("First offer has a weapon card (any of the three weapons)"), OfferHasWeapon(Upgrades->GetCurrentOffer()));
		bool bRerollsKeepIt = true;
		for (int32 i = 0; i < 3; ++i)
		{
			GameMode->RerollUpgradeOffer(PS);
			bRerollsKeepIt &= OfferHasWeapon(Upgrades->GetCurrentOffer());
		}
		TestTrue(TEXT("Rerolls of the first offer keep a weapon card"), bRerollsKeepIt);
		TestTrue(TEXT("Pick a non-weapon card"), GameMode->ChooseUpgrade(PS, FirstNonWeaponCard(Upgrades->GetCurrentOffer())));
		TestFalse(TEXT("After the first pick no more guaranteed weapon cards"), Upgrades->IsFirstOfferPending());
		// Later offers: a weapon card only by chance, at the rate the pool gives three cards drawn without a weapon. The
		// rate is worked out for each offer from the weapons that can be offered then: an all-weapon offer makes the
		// player pick a weapon, and with MaxWeapons owned only those are offered. (Legendary ability cards are left out
		// of the estimate: they only make a weapon-free offer a little likelier.)
		const UGSUpgradePool* RealPool = GameMode->GetUpgradePool();
		int32 NonWeapons = 0;
		TArray<const UGSUpgradeData*> Weapons;
		for (const UGSUpgradeData* Upgrade : RealPool->Upgrades)
		{
			if (Upgrade->bLegendaryAbility)
			{
				continue;
			}
			if (Upgrade->Category == EGSUpgradeCategory::Weapon)
			{
				Weapons.Add(Upgrade);
			}
			else
			{
				++NonWeapons;
			}
		}
		constexpr int32 NumLater = 200;
		int32 Without = 0;
		double Expected = 0.0;
		for (int32 i = 0; i < NumLater; ++i)
		{
			int32 Offerable = 0;
			for (const UGSUpgradeData* Weapon : Weapons)
			{
				Offerable += RealPool->CanOfferWeapon(Weapon, [Upgrades](const UGSUpgradeData* U) { return Upgrades->GetStacks(U); }) ? 1 : 0;
			}
			double NoWeapon = 1.0;
			for (int32 Card = 0; Card < 3; ++Card)
			{
				NoWeapon *= static_cast<double>(NonWeapons - Card) / (NonWeapons + Offerable - Card);
			}
			Expected += NoWeapon / NumLater;
			GameMode->QueueUpgradeOfferForDebug(PS);
			Without += OfferHasWeapon(Upgrades->GetCurrentOffer()) ? 0 : 1;
			GameMode->ChooseUpgrade(PS, FirstNonWeaponCard(Upgrades->GetCurrentOffer()));
		}
		const double Share = static_cast<double>(Without) / NumLater;
		AddInfo(FString::Printf(TEXT("Later offers without a weapon card: %d of %d (%.1f%%; expected about %.1f%%)"), Without, NumLater, 100.0 * Share, 100.0 * Expected));
		TestTrue(TEXT("Later offers are rolled as usual (the pool's weapon-free share, no guarantee)"), FMath::Abs(Share - Expected) < 0.1);
		GameMode->RestartRunWithSeed(4302);
		TestTrue(TEXT("A new run: pending again"), Upgrades->IsFirstOfferPending());
	});

	// The limit in the real offer flow: a copy of the pool with a second (test) weapon and MaxWeapons 1.
	Step([this, S, GetPS]()
	{
		AGSGameMode* GameMode = GetGameMode();
		AGSPlayerState* PS = GetPS();
		UGSUpgradeComponent* Upgrades = GetPlayerUpgrades();
		S->TestPool.Reset(DuplicateObject<UGSUpgradePool>(GameMode->GetUpgradePool(), GetTransientPackage()));
		S->TestWeapon.Reset(MakeTestUpgrade(TEXT("TestWeapon_Real"), EGSUpgradeCategory::Weapon));
		S->TestWeapon->DisplayName = FText::FromString(TEXT("Test Weapon"));
		// Exactly two weapons here (the Floating Gun and the test weapon): the other weapons stay out of this copy.
		S->TestPool->Upgrades.Remove(UGSDebugLibrary::FindUpgradeData(TEXT("RazorCards")));
		S->TestPool->Upgrades.Remove(UGSDebugLibrary::FindUpgradeData(TEXT("BarbedWire")));
		S->TestPool->Upgrades.Remove(UGSDebugLibrary::FindUpgradeData(TEXT("Dynamite")));
		S->TestPool->Upgrades.Remove(UGSDebugLibrary::FindUpgradeData(TEXT("LuckyCoin")));
		S->TestPool->Upgrades.Remove(UGSDebugLibrary::FindUpgradeData(TEXT("Molotov")));
		S->TestPool->Upgrades.Remove(UGSDebugLibrary::FindUpgradeData(TEXT("Tomahawk")));
		S->TestPool->Upgrades.Add(S->TestWeapon.Get());
		S->TestPool->MaxWeapons = 1;
		GameMode->SetUpgradePoolOverride(S->TestPool.Get());
		GameMode->RestartRunWithSeed(4303);
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("FloatingGun") });
		TestEqual(TEXT("One weapon slot (MaxWeapons 1)"), GetHUD()->GetWeaponSlotCount(), 1);

		const UGSUpgradeData* Gun = UGSDebugLibrary::FindUpgradeData(TEXT("FloatingGun"));
		bool bTestWeaponSeen = false;
		int32 GunSeen = 0;
		for (int32 i = 0; i < 30; ++i)
		{
			GameMode->QueueUpgradeOfferForDebug(PS);
			const TArray<FGSUpgradeChoice> Offer = Upgrades->GetCurrentOffer();
			if (i == 0)
			{
				TestTrue(TEXT("First offer, slots full: its weapon card is the owned Floating Gun"), OfferContains(Offer, Gun));
			}
			bTestWeaponSeen |= OfferContains(Offer, S->TestWeapon.Get());
			GunSeen += OfferContains(Offer, Gun) ? 1 : 0;
			if (GameMode->RerollUpgradeOffer(PS))
			{
				bTestWeaponSeen |= OfferContains(Upgrades->GetCurrentOffer(), S->TestWeapon.Get());
			}
			GameMode->ChooseUpgrade(PS, FirstNonWeaponCard(Upgrades->GetCurrentOffer()));
		}
		TestFalse(TEXT("MaxWeapons 1 and a weapon owned: a new weapon is never offered (offers and rerolls)"), bTestWeaponSeen);
		TestTrue(TEXT("The owned weapon is still offered, as an upgrade"), GunSeen > 1);

		// A free slot: the second weapon can be offered and picked.
		S->TestPool->MaxWeapons = 3;
		bool bPicked = false;
		for (int32 i = 0; i < 60 && !bPicked; ++i)
		{
			GameMode->QueueUpgradeOfferForDebug(PS);
			const TArray<FGSUpgradeChoice> Offer = Upgrades->GetCurrentOffer();
			const int32 Index = Offer.IndexOfByPredicate([S](const FGSUpgradeChoice& C) { return C.Upgrade == S->TestWeapon.Get(); });
			bPicked = Index != INDEX_NONE;
			GameMode->ChooseUpgrade(PS, bPicked ? Index : FirstNonWeaponCard(Offer));
		}
		TestTrue(TEXT("MaxWeapons 3: the second weapon is offered and picked"), bPicked);
		UGSHUDWidget* HUD = GetHUD();
		TestEqual(TEXT("Three weapon slots"), HUD->GetWeaponSlotCount(), 3);
		TestTrue(TEXT("Slot 1: the Floating Gun (picked first)"), HUD->GetWeaponInSlot(0) == Gun);
		TestTrue(TEXT("Slot 2: the test weapon"), HUD->GetWeaponInSlot(1) == S->TestWeapon.Get());
		TestNull(TEXT("Slot 3: empty"), HUD->GetWeaponInSlot(2));
		TestNull(TEXT("No weapon icon in the upgrade row"), HUD->FindUpgradeIcon(Gun));
		TestNull(TEXT("No test weapon icon in the upgrade row"), HUD->FindUpgradeIcon(S->TestWeapon.Get()));
		GameMode->SetUpgradePoolOverride(nullptr);
	});

	// HUD slots with the real pool: empty, filled by a pick, icon only; a new run empties them.
	Step([this]()
	{
		AGSGameMode* GameMode = GetGameMode();
		GameMode->RestartRunWithSeed(4304);
		UGSHUDWidget* HUD = GetHUD();
		const UGSUpgradeData* Gun = UGSDebugLibrary::FindUpgradeData(TEXT("FloatingGun"));
		const UGSUpgradeData* Damage = UGSDebugLibrary::FindUpgradeData(TEXT("Damage"));
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("Damage") });
		TestEqual(TEXT("Three weapon slots"), HUD->GetWeaponSlotCount(), 3);
		bool bAllEmpty = true;
		for (int32 Index = 0; Index < HUD->GetWeaponSlotCount(); ++Index)
		{
			const UGSUpgradeIconWidget* WeaponSlot = HUD->GetWeaponSlot(Index);
			bAllEmpty &= WeaponSlot && WeaponSlot->IsWeaponSlot() && !WeaponSlot->GetUpgrade() && !WeaponSlot->IsIconShown();
		}
		TestTrue(TEXT("No weapon: all three slots empty, no icon"), bAllEmpty);
		TestEqual(TEXT("The Damage pick is in the upgrade row"), HUD->GetUpgradeIconCount(), 1);

		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("FloatingGun"), TEXT("2"), TEXT("Epic") });
		const UGSUpgradeIconWidget* First = HUD->GetWeaponSlot(0);
		TestTrue(TEXT("Slot 1 shows the Floating Gun"), First && First->GetUpgrade() == Gun && First->IsIconShown());
		TestTrue(TEXT("Slots 2 and 3 still empty"), !HUD->GetWeaponInSlot(1) && !HUD->GetWeaponInSlot(2));
		TestTrue(TEXT("Icon only: no pick count shown"), First && First->GetStacks() == 0);
		TestNull(TEXT("The Floating Gun isn't in the upgrade row"), HUD->FindUpgradeIcon(Gun));
		TestEqual(TEXT("Upgrade row: still just Damage"), HUD->GetUpgradeIconCount(), 1);
		TestTrue(TEXT("Damage icon still there"), HUD->FindUpgradeIcon(Damage) != nullptr);

		GameMode->RestartRunWithSeed(4305);
		TestTrue(TEXT("New run: slots empty"), !HUD->GetWeaponInSlot(0) && !HUD->GetWeaponInSlot(1) && !HUD->GetWeaponInSlot(2));
		TestEqual(TEXT("New run: still three slots"), HUD->GetWeaponSlotCount(), 3);

		// The run summary lists the weapons held.
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("FloatingGun") });
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("Damage") });
		ApplyDamage(GetPlayerASC(), 100000.f);
	});
	WaitUntil(this, TEXT("the run summary"), []() { return GetRunSummary() != nullptr; }, 10.0);
	Step([this]()
	{
		UGSRunSummaryWidget* Summary = GetRunSummary();
		if (!TestNotNull(TEXT("Run summary"), Summary))
		{
			return;
		}
		TestEqual(TEXT("Summary: weapons held"), Summary->GetWeaponsText().ToString(), FString(TEXT("Floating Gun")));
		TestEqual(TEXT("Summary: upgrades without the weapon"), Summary->GetUpgradesText().ToString(), FString(TEXT("Damage x1")));
		TestEqual(TEXT("Summary: one upgrade icon (no weapon icon)"), Summary->GetUpgradeIconCount(), 1);
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// Move Speed: the slide and the dash scale with the speed ratio (Prompt 44b)
// ---------------------------------------------------------------------------

namespace GSTests
{
	struct FMoveSpeedTrial
	{
		// Slide
		float SlideRunSpeed = 0.f;
		float SlideStartSpeed = 0.f;
		float SlideEndSpeed = -1.f;
		float SlideRatio = 0.f;
		// Dash
		FVector DashStart = FVector::ZeroVector;
		double DashStartTime = 0.0;
		FVector DashEnd = FVector::ZeroVector;
		double DashEndTime = 0.0;
		float DashExitSpeed = -1.f;
		float DashRatio = 0.f;
	};

	struct FMoveSpeedState
	{
		TWeakObjectPtr<const UGSSlideSettings> Slide;
		TWeakObjectPtr<const UGSDashSettings> Dash;
		float BaseWalk = 0.f;
		FVector LaneStart = FVector::ZeroVector;
		FVector LaneDir = FVector::ForwardVector;
		bool bLaneFound = false;
		FMoveSpeedTrial Trials[2]; // [0] x1, [1] x2
		int32 Current = 0;
		FDelegateHandle SlideHandle;
		FDelegateHandle DashHandle;
	};

	void SetMoveSpeedBase(float Value)
	{
		if (UGSAbilitySystemComponent* ASC = GetPlayerASC())
		{
			ASC->SetNumericAttributeBase(UGSAttributeSet::GetMoveSpeedAttribute(), Value);
		}
	}

	/** A straight, flat stretch of town with no cover for Length cm (capsule sweep), for the slide and dash runs. */
	bool FindClearLane(float Length, FVector& OutStart, FVector& OutDir)
	{
		UWorld* World = GetPIEWorld();
		const AGSCharacter* Player = GetPlayer();
		if (!World || !Player)
		{
			return false;
		}
		const UCapsuleComponent* Capsule = Player->GetCapsuleComponent();
		const FCollisionShape Shape = FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius() + 20.f, Capsule->GetScaledCapsuleHalfHeight());
		const float Z = Capsule->GetScaledCapsuleHalfHeight() + 5.f;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(GSMoveSpeedLane), false, Player);
		// The ring road (77-89 m out) and the side streets are kept clear of cover.
		const TPair<FVector, FVector> Candidates[] = {
			{ FVector(8300.f, -3000.f, Z), FVector(0.f, 1.f, 0.f) },
			{ FVector(-8300.f, -3000.f, Z), FVector(0.f, 1.f, 0.f) },
			{ FVector(-3000.f, 8300.f, Z), FVector(1.f, 0.f, 0.f) },
			{ FVector(-3000.f, -8300.f, Z), FVector(1.f, 0.f, 0.f) },
		};
		for (const TPair<FVector, FVector>& Candidate : Candidates)
		{
			FHitResult Hit;
			if (!World->SweepSingleByChannel(Hit, Candidate.Key, Candidate.Key + Candidate.Value * Length, FQuat::Identity, ECC_Pawn, Shape, Params))
			{
				OutStart = Candidate.Key;
				OutDir = Candidate.Value;
				return true;
			}
		}
		return false;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSMoveSpeedSlideDashTest, "BanditBaller.Upgrades.MoveSpeedSlideDash", GSTests::TestFlags)
bool FGSMoveSpeedSlideDashTest::RunTest(const FString& Parameters)
{
	BeginPIE(this);
	TSharedRef<FMoveSpeedState> S = MakeShared<FMoveSpeedState>();

	// Settings, the ratio rule, a clear lane. Normal game speed (the dash time is measured), editor throttling off.
	Step([this, S]()
	{
		SpeedUpWorld(1.f);
		GetGameMode()->SetRoundTimerPaused(true);
		UGSDebugLibrary::SetGodMode(GetPC(), true);

		AGSCharacter* Player = GetPlayer();
		const UGSGameplayAbility_Slide* SlideAbility = UGSGameplayAbility_Slide::FindGrantedSlide(GetPlayerASC());
		const UGSGameplayAbility_Dash* DashAbility = UGSGameplayAbility_Dash::FindGrantedDash(GetPlayerASC());
		if (!TestNotNull(TEXT("GA_Slide granted"), SlideAbility) || !TestNotNull(TEXT("GA_Dash granted"), DashAbility)
			|| !TestNotNull(TEXT("Slide settings"), SlideAbility->GetSettings()) || !TestNotNull(TEXT("Dash settings"), DashAbility->GetSettings())
			|| !TestNotNull(TEXT("Movement settings"), Player->GetMovementSettings()))
		{
			return;
		}
		S->Slide = SlideAbility->GetSettings();
		S->Dash = DashAbility->GetSettings();
		S->BaseWalk = Player->GetMovementSettings()->MaxWalkSpeed;
		TestEqual(TEXT("MoveSpeed starts at the base walk speed"), GetAttr(UGSAttributeSet::GetMoveSpeedAttribute()), S->BaseWalk, 0.01f);
		TestEqual(TEXT("Base Move Speed: ratio exactly 1"), Player->GetMoveSpeedRatio(), 1.f);

		// The settings' scaled getters are the plain values at 1 and scale linearly.
		const UGSSlideSettings* Slide = S->Slide.Get();
		const UGSDashSettings* Dash = S->Dash.Get();
		TestEqual(TEXT("Slide boost at x1"), Slide->GetSpeedBoost(1.f), Slide->SpeedBoost);
		TestEqual(TEXT("Slide cap at x1"), Slide->GetMaxSpeed(1.f), Slide->MaxSpeed);
		TestEqual(TEXT("Slide end speed at x1"), Slide->GetEndSpeed(1.f), Slide->EndSpeed);
		TestEqual(TEXT("Dash distance at x1"), Dash->GetDistance(1.f), Dash->Distance);
		TestEqual(TEXT("Dash exit speed at x1"), Dash->GetExitSpeed(1.f), Dash->ExitSpeed);
		TestEqual(TEXT("Dash speed at x2 is twice"), Dash->GetDashSpeed(2.f), Dash->GetDashSpeed() * 2.f, 0.01f);

		// Never below 1: a slower player keeps the base slide and dash.
		SetMoveSpeedBase(S->BaseWalk * 0.5f);
		TestEqual(TEXT("Half Move Speed: ratio stays 1"), Player->GetMoveSpeedRatio(), 1.f);
		SetMoveSpeedBase(S->BaseWalk * 2.f);
		TestEqual(TEXT("Move Speed x2: ratio 2"), Player->GetMoveSpeedRatio(), 2.f, 0.0001f);
		SetMoveSpeedBase(S->BaseWalk);

		// The Move Speed upgrade raises it too (Common +8%).
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("MoveSpeed") });
		TestTrue(TEXT("A Move Speed pick raises the ratio above 1"), Player->GetMoveSpeedRatio() > 1.05f);
		GetGameMode()->RestartRunWithSeed(4401);
		GetGameMode()->SetRoundTimerPaused(true);
		TestEqual(TEXT("A new run: ratio 1 again"), Player->GetMoveSpeedRatio(), 1.f);

		const float LaneLength = FMath::Max(Dash->Distance * 2.f, Slide->MaxSpeed * 2.f * Slide->Duration) + 800.f;
		S->bLaneFound = FindClearLane(LaneLength, S->LaneStart, S->LaneDir);
		TestTrue(FString::Printf(TEXT("A clear %.0f m lane in the town"), LaneLength / 100.f), S->bLaneFound);

		// Record the slide's end speed and the dash's end (position, time, exit speed) when they finish.
		S->SlideHandle = Player->OnSlideFinished.AddLambda([S]()
		{
			S->Trials[S->Current].SlideEndSpeed = GetPlayer()->GetCharacterMovement()->Velocity.Size2D();
		});
		S->DashHandle = Player->OnDashFinished.AddLambda([S]()
		{
			FMoveSpeedTrial& T = S->Trials[S->Current];
			T.DashEnd = GetPlayer()->GetActorLocation();
			T.DashEndTime = GetPIEWorld()->GetTimeSeconds();
			T.DashExitSpeed = GetPlayer()->GetCharacterMovement()->Velocity.Size2D();
		});
	});

	// One slide and one dash at x1, then at x2 (MoveSpeed base value; MaxWalkSpeed follows).
	for (int32 TrialIndex = 0; TrialIndex < 2; ++TrialIndex)
	{
		const float Ratio = TrialIndex == 0 ? 1.f : 2.f;
		Step([S, TrialIndex, Ratio]()
		{
			S->Current = TrialIndex;
			SetMoveSpeedBase(S->BaseWalk * Ratio);
			GetPlayer()->GetCharacterMovement()->Velocity = FVector::ZeroVector;
			GetPlayer()->TeleportTo(S->LaneStart, S->LaneDir.Rotation());
		});
		WaitFrames(this, 2);
		WaitUntil(this, TEXT("standing on the lane before the slide"), []() { return GetPlayer()->GetCharacterMovement()->IsMovingOnGround(); }, 5.0);
		Step([this, S, TrialIndex]()
		{
			// A full run, then the slide.
			FMoveSpeedTrial& T = S->Trials[TrialIndex];
			UCharacterMovementComponent* CMC = GetPlayer()->GetCharacterMovement();
			TestTrue(TEXT("On the ground before the slide"), CMC->IsMovingOnGround());
			T.SlideRunSpeed = CMC->MaxWalkSpeed;
			CMC->Velocity = S->LaneDir * T.SlideRunSpeed;
			if (const UGSSlideSettings* Slide = S->Slide.Get())
			{
				GetPlayer()->StartSlide(*Slide);
			}
			T.SlideStartSpeed = GetPlayer()->GetSlideStartSpeed();
			T.SlideRatio = GetPlayer()->GetSlideSpeedRatio();
			TestTrue(TEXT("Sliding"), GetPlayer()->IsSliding());
		});
		WaitUntil(this, TEXT("the slide to end"), []() { return !GetPlayer()->IsSliding(); }, 5.0);
		Step([S]()
		{
			GetPlayer()->GetCharacterMovement()->Velocity = FVector::ZeroVector;
			GetPlayer()->TeleportTo(S->LaneStart, S->LaneDir.Rotation());
		});
		WaitFrames(this, 2);
		WaitUntil(this, TEXT("standing on the lane before the dash"), []() { return GetPlayer()->GetCharacterMovement()->IsMovingOnGround(); }, 5.0);
		Step([S, TrialIndex]()
		{
			FMoveSpeedTrial& T = S->Trials[TrialIndex];
			AGSCharacter* Player = GetPlayer();
			Player->GetCharacterMovement()->Velocity = FVector::ZeroVector;
			T.DashStart = Player->GetActorLocation();
			T.DashStartTime = GetPIEWorld()->GetTimeSeconds();
			if (const UGSDashSettings* Dash = S->Dash.Get())
			{
				Player->StartDash(S->LaneDir, *Dash);
			}
			T.DashRatio = Player->GetDashSpeedRatio();
		});
		WaitUntil(this, TEXT("the dash to end"), []() { return !GetPlayer()->IsDashing(); }, 5.0);
	}

	Step([this, S]()
	{
		const UGSSlideSettings* Slide = S->Slide.Get();
		const UGSDashSettings* Dash = S->Dash.Get();
		if (!Slide || !Dash)
		{
			return;
		}
		for (int32 TrialIndex = 0; TrialIndex < 2; ++TrialIndex)
		{
			const FMoveSpeedTrial& T = S->Trials[TrialIndex];
			const float R = TrialIndex == 0 ? 1.f : 2.f;
			const FString Tag = FString::Printf(TEXT("x%.0f"), R);
			TestEqual(Tag + TEXT(": the slide kept ratio"), T.SlideRatio, R, 0.0001f);
			TestEqual(Tag + TEXT(": the dash kept ratio"), T.DashRatio, R, 0.0001f);

			// Slide: start = min(run + boost x R, cap x R), end = EndSpeed x R.
			const float ExpectedStart = FMath::Min(T.SlideRunSpeed + Slide->SpeedBoost * R, Slide->MaxSpeed * R);
			TestEqual(Tag + TEXT(": slide start speed"), T.SlideStartSpeed, ExpectedStart, 0.5f);
			TestTrue(Tag + TEXT(": the slide starts faster than running"), T.SlideStartSpeed > T.SlideRunSpeed);
			TestEqual(Tag + TEXT(": slide end speed = EndSpeed x ratio"), T.SlideEndSpeed, Slide->EndSpeed * R, 0.5f);

			// Dash: Distance x R in Duration; exit = min(ExitSpeed, dash speed) x R = the running speed.
			const float Traveled = FVector::Dist2D(T.DashStart, T.DashEnd);
			const double Time = T.DashEndTime - T.DashStartTime;
			AddInfo(FString::Printf(TEXT("%s: slide %.0f -> %.0f -> %.0f cm/s; dash %.1f cm in %.3f s, exit %.0f cm/s"), *Tag,
				T.SlideRunSpeed, T.SlideStartSpeed, T.SlideEndSpeed, Traveled, Time, T.DashExitSpeed));
			TestEqual(Tag + TEXT(": dash distance = Distance x ratio"), Traveled, Dash->Distance * R, 3.f);
			TestTrue(FString::Printf(TEXT("%s: the dash takes its Duration (%.3f s for %.3f s)"), *Tag, Time, Dash->Duration),
				Time >= Dash->Duration - 0.02 && Time <= Dash->Duration + 0.06);
			TestEqual(Tag + TEXT(": dash exit speed"), T.DashExitSpeed, FMath::Min(Dash->ExitSpeed, Dash->GetDashSpeed()) * R, 0.5f);
			TestEqual(Tag + TEXT(": the dash ends at the running speed"), T.DashExitSpeed, S->BaseWalk * R, 0.5f);
		}

		// x1 is exactly the old slide and dash.
		const FMoveSpeedTrial& Base = S->Trials[0];
		TestEqual(TEXT("x1: slide start as before (min(run + SpeedBoost, MaxSpeed))"), Base.SlideStartSpeed, FMath::Min(Base.SlideRunSpeed + Slide->SpeedBoost, Slide->MaxSpeed));
		TestEqual(TEXT("x1: slide end as before (EndSpeed)"), Base.SlideEndSpeed, Slide->EndSpeed, 0.5f);
		TestEqual(TEXT("x1: dash exit as before (min(ExitSpeed, dash speed))"), Base.DashExitSpeed, FMath::Min(Dash->ExitSpeed, Dash->GetDashSpeed()), 0.5f);

		// x2: twice the distance in the same time.
		const FMoveSpeedTrial& Fast = S->Trials[1];
		const float BaseDist = FVector::Dist2D(Base.DashStart, Base.DashEnd);
		const float FastDist = FVector::Dist2D(Fast.DashStart, Fast.DashEnd);
		TestEqual(TEXT("x2: the dash covers twice the distance"), FastDist, BaseDist * 2.f, 5.f);
		TestTrue(TEXT("x2: in the same time (within 0.05 s)"),
			FMath::Abs((Fast.DashEndTime - Fast.DashStartTime) - (Base.DashEndTime - Base.DashStartTime)) <= 0.05);
		TestEqual(TEXT("x2: the slide ends at twice the base EndSpeed"), Fast.SlideEndSpeed, Slide->EndSpeed * 2.f, 0.5f);

		// Move Speed x33 into the east boundary wall.
		AGSMapBoundary* Boundary = GetBoundary();
		if (!TestNotNull(TEXT("Boundary"), Boundary))
		{
			return;
		}
		SetMoveSpeedBase(S->BaseWalk * 33.f);
		TestEqual(TEXT("x33: ratio 33"), GetPlayer()->GetMoveSpeedRatio(), 33.f, 0.001f);
		const FBox Bounds = Boundary->GetPlayBounds();
		GetPlayer()->TeleportTo(FVector(Bounds.Max.X - 300.f, Bounds.GetCenter().Y - 600.f, Boundary->GetGroundZ() + 120.f), FRotator::ZeroRotator);
	});
	WaitFrames(this, 3);
	Step([S]()
	{
		GetPlayer()->GetCharacterMovement()->Velocity = FVector::ZeroVector;
		if (const UGSDashSettings* Dash = S->Dash.Get())
		{
			GetPlayer()->StartDash(FVector(1.f, 0.f, 0.f), *Dash);
		}
	});
	WaitUntil(this, TEXT("the x33 dash into the wall to end"), []() { return !GetPlayer()->IsDashing(); }, 5.0);
	WaitFrames(this, 3);
	Step([this, S]()
	{
		const FVector Location = GetPlayer()->GetActorLocation();
		AddInfo(FString::Printf(TEXT("x33 dash (%.0f cm) into the east wall stopped at x = %.1f (wall at %.0f)"),
			S->Dash.IsValid() ? S->Dash->GetDistance(33.f) : 0.f, Location.X, GetBoundary()->GetPlayBounds().Max.X));
		TestTrue(TEXT("x33: the dash stopped inside the boundary"), GetBoundary()->IsInside(Location));

		// And a slide from a x33 run into the same wall.
		const FBox Bounds = GetBoundary()->GetPlayBounds();
		GetPlayer()->TeleportTo(FVector(Bounds.Max.X - 400.f, Bounds.GetCenter().Y - 1200.f, GetBoundary()->GetGroundZ() + 120.f), FRotator::ZeroRotator);
	});
	WaitFrames(this, 3);
	Step([S]()
	{
		UCharacterMovementComponent* CMC = GetPlayer()->GetCharacterMovement();
		CMC->Velocity = FVector(CMC->MaxWalkSpeed, 0.f, 0.f);
		if (const UGSSlideSettings* Slide = S->Slide.Get())
		{
			GetPlayer()->StartSlide(*Slide);
		}
	});
	WaitUntil(this, TEXT("the x33 slide to end"), []() { return !GetPlayer()->IsSliding(); }, 5.0);
	WaitFrames(this, 3);
	Step([this, S]()
	{
		const FVector Location = GetPlayer()->GetActorLocation();
		AddInfo(FString::Printf(TEXT("x33 slide (start %.0f cm/s) into the east wall stopped at x = %.1f"), GetPlayer()->GetSlideStartSpeed(), Location.X));
		TestTrue(TEXT("x33: the slide stopped inside the boundary"), GetBoundary()->IsInside(Location));

		SetMoveSpeedBase(S->BaseWalk);
		GetPlayer()->OnSlideFinished.Remove(S->SlideHandle);
		GetPlayer()->OnDashFinished.Remove(S->DashHandle);
		RestoreWorldSpeed();
	});
	EndPIE();
	return true;
}

namespace GSTests
{
	/** One piece of town cover and a clear approach to it: from Start along Dir, the first thing a capsule meets is it. */
	struct FCoverTarget
	{
		FString Kind;
		TWeakObjectPtr<AActor> Actor;
		FVector Start = FVector::ZeroVector;
		FVector Dir = FVector::ForwardVector;
		float FaceDistance = 0.f; // capsule sweep distance from Start to the cover's face
	};

	/** Finds the cover piece of each kind (by size) with a clear 6 m run-up from one of the four axis directions. */
	TArray<FCoverTarget> FindCoverTargets()
	{
		TArray<FCoverTarget> Targets;
		UWorld* World = GetPIEWorld();
		const AGSCharacter* Player = GetPlayer();
		if (!World || !Player)
		{
			return Targets;
		}
		const UCapsuleComponent* Capsule = Player->GetCapsuleComponent();
		const float HalfHeight = Capsule->GetScaledCapsuleHalfHeight();
		const FCollisionShape Shape = FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius(), HalfHeight);
		FCollisionQueryParams Params(SCENE_QUERY_STAT(GSMoveSpeedCover), false, Player);

		struct FKind { const TCHAR* Name; float MinHeight; float MaxHeight; float MaxThin; FName Tag; };
		const FKind Kinds[] = {
			{ TEXT("crate (1.5 m)"), 130.f, 170.f, 1e9f, NAME_None },
			{ TEXT("low wall (1.8 m)"), 170.f, 200.f, 120.f, NAME_None },
			{ TEXT("shack (4 m)"), 380.f, 420.f, 1e9f, NAME_None },
			{ TEXT("tower (12 m)"), 1150.f, 1250.f, 1e9f, NAME_None },
			{ TEXT("silo (east landmark)"), 0.f, 1e9f, 1e9f, FName(TEXT("Landmark_East")) },
		};
		const FVector Dirs[] = { FVector(1.f, 0.f, 0.f), FVector(-1.f, 0.f, 0.f), FVector(0.f, 1.f, 0.f), FVector(0.f, -1.f, 0.f) };
		for (const FKind& Kind : Kinds)
		{
			bool bFound = false;
			for (TActorIterator<AStaticMeshActor> It(World); It && !bFound; ++It)
			{
				AStaticMeshActor* Actor = *It;
				FVector Origin, Extent;
				Actor->GetActorBounds(true, Origin, Extent);
				const float Height = Origin.Z + Extent.Z; // from the ground (Z 0) to the top
				const bool bMatches = Kind.Tag.IsNone()
					? (Height >= Kind.MinHeight && Height <= Kind.MaxHeight && FMath::Min(Extent.X, Extent.Y) * 2.f <= Kind.MaxThin
						&& Origin.Z - Extent.Z < 5.f && FVector2D(Origin).Size() > 9000.f) // standing on the ground, in the outskirts
					: Actor->ActorHasTag(Kind.Tag) && Height > 2000.f;
				if (!bMatches)
				{
					continue;
				}
				for (const FVector& Dir : Dirs)
				{
					const float Half = FMath::Abs(Dir.X) > 0.5f ? Extent.X : Extent.Y;
					const FVector Center(Origin.X, Origin.Y, HalfHeight + 5.f);
					const FVector Start = Center - Dir * (Half + 600.f);
					FHitResult Hit;
					// The run-up spot itself is clear, and the first thing on the way is this piece.
					if (World->OverlapAnyTestByChannel(Start, FQuat::Identity, ECC_Pawn, Shape, Params)
						|| !World->SweepSingleByChannel(Hit, Start, Center, FQuat::Identity, ECC_Pawn, Shape, Params)
						|| Hit.GetActor() != Actor || Hit.Distance < 300.f)
					{
						continue;
					}
					FCoverTarget Target;
					Target.Kind = Kind.Name;
					Target.Actor = Actor;
					Target.Start = Start;
					Target.Dir = Dir;
					Target.FaceDistance = Hit.Distance;
					Targets.Add(Target);
					bFound = true;
					break;
				}
			}
		}
		return Targets;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSMoveSpeedCoverTest, "BanditBaller.Upgrades.MoveSpeedCover", GSTests::TestFlags)
bool FGSMoveSpeedCoverTest::RunTest(const FString& Parameters)
{
	BeginPIE(this);

	struct FState
	{
		TArray<FCoverTarget> Targets;
		TWeakObjectPtr<const UGSSlideSettings> Slide;
		TWeakObjectPtr<const UGSDashSettings> Dash;
		float BaseWalk = 0.f;
		TArray<FVector> Path; // the player's location every frame of the current run
	};
	TSharedRef<FState> S = MakeShared<FState>();

	Step([this, S]()
	{
		SpeedUpWorld(3.f); // movement x3: longer frame steps, which only makes the wall checks harder
		GetGameMode()->SetRoundTimerPaused(true);
		UGSDebugLibrary::SetGodMode(GetPC(), true);
		const UGSGameplayAbility_Slide* Slide = UGSGameplayAbility_Slide::FindGrantedSlide(GetPlayerASC());
		const UGSGameplayAbility_Dash* Dash = UGSGameplayAbility_Dash::FindGrantedDash(GetPlayerASC());
		S->Slide = Slide ? Slide->GetSettings() : nullptr;
		S->Dash = Dash ? Dash->GetSettings() : nullptr;
		S->BaseWalk = GetPlayer()->GetMovementSettings() ? GetPlayer()->GetMovementSettings()->MaxWalkSpeed : 0.f;
		TestTrue(TEXT("Slide and dash settings"), S->Slide.IsValid() && S->Dash.IsValid() && S->BaseWalk > 0.f);
		S->Targets = FindCoverTargets();
		TestEqual(TEXT("A crate, a low wall, a shack, a tower and the silo with a clear run-up"), S->Targets.Num(), 5);
	});

	// For each piece: a dash from 6 m out, then a slide from a full run, at Move Speed x1, x5 and x33. The player must
	// never overlap the piece, stays on the ground, and only ends up behind it by going round it.
	const float Ratios[] = { 1.f, 5.f, 33.f };
	for (const float Ratio : Ratios)
	for (int32 Index = 0; Index < 5; ++Index)
	{
		for (int32 Move = 0; Move < 2; ++Move)
		{
			Step([S, Index, Ratio]()
			{
				SetMoveSpeedBase(S->BaseWalk * Ratio);
				S->Path.Reset();
				if (S->Targets.IsValidIndex(Index))
				{
					GetPlayer()->GetCharacterMovement()->Velocity = FVector::ZeroVector;
					GetPlayer()->TeleportTo(S->Targets[Index].Start, S->Targets[Index].Dir.Rotation());
				}
			});
			WaitFrames(this, 2);
			WaitUntil(this, TEXT("standing at the run-up"), []() { return GetPlayer()->GetCharacterMovement()->IsMovingOnGround(); }, 5.0);
			Step([S, Index, Move]()
			{
				if (!S->Targets.IsValidIndex(Index) || !S->Slide.IsValid() || !S->Dash.IsValid())
				{
					return;
				}
				const FCoverTarget& T = S->Targets[Index];
				UCharacterMovementComponent* CMC = GetPlayer()->GetCharacterMovement();
				if (Move == 0)
				{
					CMC->Velocity = FVector::ZeroVector;
					GetPlayer()->StartDash(T.Dir, *S->Dash.Get());
				}
				else
				{
					CMC->Velocity = T.Dir * CMC->MaxWalkSpeed;
					GetPlayer()->StartSlide(*S->Slide.Get());
				}
			});
			// Sample the path every frame until the move is over and the player has stopped (at most 200 frames).
			Step([S]() { S->Path.Add(GetPlayer()->GetActorLocation()); });
			WaitUntil(this, TEXT("the dash / slide to end and the player to stop"), [S]()
			{
				S->Path.Add(GetPlayer()->GetActorLocation());
				const bool bMoving = GetPlayer()->IsDashing() || GetPlayer()->IsSliding() || GetPlayer()->GetVelocity().Size2D() > 10.f;
				return (!bMoving && S->Path.Num() > 3) || S->Path.Num() > 200;
			}, 10.0);
			Step([this, S, Index, Move, Ratio]()
			{
				if (!S->Targets.IsValidIndex(Index) || !S->Targets[Index].Actor.IsValid() || S->Path.Num() < 2)
				{
					return;
				}
				const FCoverTarget& T = S->Targets[Index];
				const AStaticMeshActor* MeshActor = Cast<AStaticMeshActor>(T.Actor.Get());
				const UStaticMeshComponent* Comp = MeshActor ? MeshActor->GetStaticMeshComponent() : nullptr;
				const UStaticMesh* Mesh = Comp ? Comp->GetStaticMesh() : nullptr;
				if (!TestNotNull(TEXT("Cover mesh"), Mesh))
				{
					return;
				}
				// Work in the piece's own frame (cover is rotated), in cm: the mesh box scaled by the component.
				const FTransform Xf = Comp->GetComponentTransform();
				const FBox LocalBox = Mesh->GetBoundingBox();
				const FVector Center = LocalBox.GetCenter() * Xf.GetScale3D();
				const FVector Half = LocalBox.GetExtent() * Xf.GetScale3D().GetAbs();
				const bool bRound = Mesh->GetName().Contains(TEXT("Cylinder"));
				// The local axis facing the run-up, and the side axis.
				const float DotX = FVector::DotProduct(Xf.GetUnitAxis(EAxis::X), T.Dir);
				const float DotY = FVector::DotProduct(Xf.GetUnitAxis(EAxis::Y), T.Dir);
				const int32 AxisA = FMath::Abs(DotX) >= FMath::Abs(DotY) ? 0 : 1;
				const int32 AxisB = 1 - AxisA;
				const float SignA = (AxisA == 0 ? DotX : DotY) >= 0.f ? 1.f : -1.f;
				const float Radius = GetPlayer()->GetCapsuleComponent()->GetScaledCapsuleRadius();

				// Wrong = a frame where the capsule overlaps the piece. Sweeps can't skip a piece without a frame inside it
				// unless the player ends up behind it; then it must have been out to its side at some point (went round).
				const float HalfAlong = bRound ? Half.X : Half[AxisA];
				const float HalfSide = bRound ? Half.X : Half[AxisB];
				int32 WrongFrames = 0;
				FString WrongSamples;
				float MaxAlong = -1e9f, MaxSide = 0.f, MaxZ = -1e9f;
				for (int32 i = 0; i < S->Path.Num(); ++i)
				{
					const FVector& P = S->Path[i];
					const FVector L = Xf.InverseTransformPositionNoScale(P) - Center;
					const float A = SignA * L[AxisA];
					const float B = L[AxisB];
					MaxAlong = FMath::Max(MaxAlong, A);
					MaxSide = FMath::Max(MaxSide, FMath::Abs(B));
					MaxZ = FMath::Max(MaxZ, static_cast<float>(P.Z));
					const float Gap = bRound
						? FVector2D(L.X, L.Y).Size() - Half.X
						: FVector2D(FMath::Max(FMath::Abs(A) - HalfAlong, 0.f), FMath::Max(FMath::Abs(B) - HalfSide, 0.f)).Size();
					const bool bWrong = Gap < Radius - 2.f && P.Z < 150.f;
					WrongFrames += bWrong ? 1 : 0;
					if (bWrong && WrongFrames <= 6)
					{
						WrongSamples += FString::Printf(TEXT(" [frame %d: %.0f along, %.0f side, Z %.0f]"), i, A, B, P.Z);
					}
				}
				const FVector LEnd = Xf.InverseTransformPositionNoScale(S->Path.Last()) - Center;
				const FString What = FString::Printf(TEXT("x%.0f %s into the %s (%s, yaw %.0f)"), Ratio, Move == 0 ? TEXT("dash") : TEXT("slide"), *T.Kind,
					*GetNameSafe(T.Actor.Get()), Xf.Rotator().Yaw);
				AddInfo(FString::Printf(TEXT("%s: in its frame contact at %.0f, furthest %.0f along / %.0f to the side (half width %.0f), top Z %.0f, end (%.0f, %.0f), %d frames, %d wrong%s"),
					*What, -(bRound ? Half.X : Half[AxisA]) - Radius, MaxAlong, MaxSide, bRound ? Half.X : Half[AxisB], MaxZ, SignA * LEnd[AxisA], LEnd[AxisB], S->Path.Num(), WrongFrames, *WrongSamples));
				TestEqual(What + TEXT(": frames overlapping it"), WrongFrames, 0);
				const bool bEndedBehind = SignA * LEnd[AxisA] > HalfAlong;
				TestTrue(What + TEXT(": if it ended behind it, it went round it"), !bEndedBehind || MaxSide >= HalfSide + Radius - 2.f);
				TestTrue(What + TEXT(": stayed on the ground (didn't go over it)"), MaxZ < 150.f);
			});
		}
	}

	Step([S]()
	{
		SetMoveSpeedBase(S->BaseWalk);
		RestoreWorldSpeed();
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// Endless levels (Prompt 45): level 100 through gs.XP.Add, rewards, offers and the HUD at 3-digit levels
// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSEndlessLevelsTest, "BanditBaller.Progression.EndlessLevels", GSTests::TestFlags)
bool FGSEndlessLevelsTest::RunTest(const FString& Parameters)
{
	BeginPIE(this);
	Step([this]()
	{
		AGSGameMode* GameMode = GetGameMode();
		AGSPlayerState* PS = GetPC() ? GetPC()->GetPlayerState<AGSPlayerState>() : nullptr;
		UGSProgressionComponent* Progression = PS ? PS->GetProgressionComponent() : nullptr;
		UGSUpgradeComponent* Upgrades = PS ? PS->GetUpgradeComponent() : nullptr;
		const UGSXPCurve* Curve = GameMode ? GameMode->GetXPCurve() : nullptr;
		UGSHUDWidget* HUD = GetHUD();
		UGSRunStats* Stats = GetGameState() ? GetGameState()->GetRunStats() : nullptr;
		if (!TestNotNull(TEXT("Progression"), Progression) || !TestNotNull(TEXT("Upgrades"), Upgrades) || !TestNotNull(TEXT("XP curve"), Curve)
			|| !TestNotNull(TEXT("HUD"), HUD) || !TestNotNull(TEXT("Run stats"), Stats))
		{
			return;
		}
		GameMode->SetRoundTimerPaused(true);
		GameMode->RestartRunWithSeed(4501);
		GameMode->SetRoundTimerPaused(true);
		const float BaseMaxHealth = GetAttr(UGSAttributeSet::GetMaxHealthAttribute());

		// Level 100 needs 99 level-ups: 99 x 100 + 30 x (0 + 1 + ... + 98) = 155,430 XP in total.
		const int64 Total100 = Curve->GetTotalXPToReachLevel(100);
		TestEqual(TEXT("Total XP to level 100"), Total100, static_cast<int64>(155430));

		// One level first, to measure the MaxHealth reward per level.
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("XPAdd"), { FString::FromInt(Curve->GetXPToReachLevel(2)) });
		TestEqual(TEXT("gs.XP.Add 100: level 2"), Progression->GetLevel(), 2);
		const float PerLevel = GetAttr(UGSAttributeSet::GetMaxHealthAttribute()) - BaseMaxHealth;
		TestTrue(FString::Printf(TEXT("A level-up adds MaxHealth (%.0f)"), PerLevel), PerLevel > 0.f);

		// The rest in one gs.XP.Add: 98 more levels at once.
		ApplyDamage(GetPlayerASC(), 50.f);
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("XPAdd"), { FString::Printf(TEXT("%lld"), Total100 - Curve->GetXPToReachLevel(2)) });
		TestEqual(TEXT("Level 100"), Progression->GetLevel(), 100);
		TestEqual(TEXT("0 XP into level 100"), Progression->GetCurrentXP(), 0);
		TestEqual(TEXT("Level 101 needs 100 + 30 x 99 = 3,070"), Progression->GetXPForNextLevel(), 3070);
		TestEqual(TEXT("Total XP"), static_cast<int64>(Progression->GetTotalXP()), Total100);
		TestEqual(TEXT("Run stats: level reached 100"), Stats->GetLevelReached(), 100);

		// Rewards at every level: +MaxHealth per level gained, and a full heal.
		TestEqual(TEXT("MaxHealth = base + 99 rewards"), GetAttr(UGSAttributeSet::GetMaxHealthAttribute()), BaseMaxHealth + 99.f * PerLevel, 0.01f);
		TestEqual(TEXT("Full heal at the new MaxHealth"), GetAttr(UGSAttributeSet::GetHealthAttribute()), GetAttr(UGSAttributeSet::GetMaxHealthAttribute()), 0.01f);

		// HUD with a 3-digit level.
		TestEqual(TEXT("HUD level 100"), HUD->GetDisplayedLevel(), 100);
		TestEqual(TEXT("HUD level label"), HUD->GetLevelLabelText(), FString(TEXT("LV 100")));
		TestEqual(TEXT("HUD XP text"), HUD->GetXPLabelText(), FString(TEXT("0 / 3,070 XP")));
		TestEqual(TEXT("HUD XP bar empty"), HUD->GetDisplayedXPPercent(), 0.f, 0.0001f);
		TestEqual(TEXT("HUD health follows MaxHealth"), HUD->GetDisplayedMaxHealth(), BaseMaxHealth + 99.f * PerLevel, 0.01f);

		// Offers: one per level gained (99): one open, 98 queued, the game paused. Taken one at a time, each opens the
		// next with 3 different cards; the first one of the run has a weapon card; no reroll is used.
		TestTrue(TEXT("An offer is open"), Upgrades->HasOpenOffer());
		TestEqual(TEXT("98 offers queued behind it"), Upgrades->GetQueuedOffers(), 98);
		TestTrue(TEXT("Paused for the choice"), IsWorldPaused());
		const TArray<FGSUpgradeChoice> First = Upgrades->GetCurrentOffer();
		TestTrue(TEXT("The run's first offer has a weapon card"),
			First.ContainsByPredicate([](const FGSUpgradeChoice& C) { return C.Upgrade && C.Upgrade->Category == EGSUpgradeCategory::Weapon; }));
		const int32 PicksBefore = Upgrades->GetTotalPicks();
		const int32 Rerolls = Upgrades->GetRerollsLeft();
		bool bQueueOk = true;
		int32 Taken = 0;
		while (Upgrades->HasOpenOffer() && Taken < 200)
		{
			const TArray<UGSUpgradeData*> Choices = Upgrades->GetCurrentChoices();
			bQueueOk &= Choices.Num() == 3 && Choices[0] != Choices[1] && Choices[0] != Choices[2] && Choices[1] != Choices[2];
			bQueueOk &= Upgrades->GetQueuedOffers() == 98 - Taken;
			bQueueOk &= GameMode->ChooseUpgrade(PS, Taken % 3);
			++Taken;
		}
		TestEqual(TEXT("99 offers taken"), Taken, 99);
		TestTrue(TEXT("Each offer had 3 different cards and the queue went down by one per pick"), bQueueOk);
		TestEqual(TEXT("99 picks granted"), Upgrades->GetTotalPicks() - PicksBefore, 99);
		TestEqual(TEXT("No reroll used"), Upgrades->GetRerollsLeft(), Rerolls);
		TestFalse(TEXT("No offer left"), Upgrades->HasOpenOffer());
		TestFalse(TEXT("Unpaused after the last pick"), IsWorldPaused());

		// Half way to 101: the bar is half full.
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("XPAdd"), { TEXT("1535") });
		TestEqual(TEXT("Still level 100"), Progression->GetLevel(), 100);
		TestEqual(TEXT("HUD XP text half way"), HUD->GetXPLabelText(), FString(TEXT("1,535 / 3,070 XP")));
		TestEqual(TEXT("HUD XP bar half"), HUD->GetDisplayedXPPercent(), 0.5f, 0.0001f);

		// One more level: 101, one offer.
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("XPAdd"), { TEXT("1535") });
		TestEqual(TEXT("Level 101"), Progression->GetLevel(), 101);
		TestEqual(TEXT("HUD level label 101"), HUD->GetLevelLabelText(), FString(TEXT("LV 101")));
		TestEqual(TEXT("HUD XP text at 101"), HUD->GetXPLabelText(), FString(TEXT("0 / 3,100 XP")));
		TestTrue(TEXT("Level 101: an offer"), Upgrades->HasOpenOffer());
		TestEqual(TEXT("Level 101: nothing queued"), Upgrades->GetQueuedOffers(), 0);
		PickAllUpgradeOffers();

		// gs.XP.SetLevel past the old cap.
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("XPSetLevel"), { TEXT("250") });
		TestEqual(TEXT("SetLevel 250"), Progression->GetLevel(), 250);
		TestEqual(TEXT("SetLevel: 0 XP into it"), Progression->GetCurrentXP(), 0);
		TestEqual(TEXT("Level 251 needs 100 + 30 x 249"), Progression->GetXPForNextLevel(), 7570);
		TestEqual(TEXT("HUD label LV 250"), HUD->GetLevelLabelText(), FString(TEXT("LV 250")));
		PickAllUpgradeOffers();

		// A new run starts at level 1 again.
		GameMode->RestartRunWithSeed(4502);
		TestEqual(TEXT("New run: level 1"), Progression->GetLevel(), 1);
		TestEqual(TEXT("New run: HUD label"), HUD->GetLevelLabelText(), FString(TEXT("LV 1")));
		TestEqual(TEXT("New run: HUD XP text"), HUD->GetXPLabelText(), FString(TEXT("0 / 100 XP")));
		TestEqual(TEXT("New run: base MaxHealth"), GetAttr(UGSAttributeSet::GetMaxHealthAttribute()), BaseMaxHealth, 0.01f);
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// Razor Cards (Prompt 46): homing cards thrown at the nearest enemy
// ---------------------------------------------------------------------------

namespace GSTests
{
	UGSRazorCardsComponent* GetRazorCards()
	{
		const AGSCharacter* Player = GetPlayer();
		return Player ? Player->GetRazorCards() : nullptr;
	}

	struct FRazorState
	{
		FVector Lane = FVector::ZeroVector; // lane start
		FVector Dir = FVector::ForwardVector;
		FVector Side = FVector::RightVector;
		FVector PlayerSpot = FVector::ZeroVector;
		/** PlayerSpot on the ground (Z 0): where cops are spawned from (SpawnEnemy adds the capsule half-height). */
		FVector Ground = FVector::ZeroVector;
		TWeakObjectPtr<AGSEnemyCharacter> Cop;
		TWeakObjectPtr<AStaticMeshActor> Wall;
		TWeakObjectPtr<AGSProjectile> Card;
		FVector CardDir = FVector::ZeroVector;
		int32 ThrownBefore = 0;
		int32 HitsBefore = 0;
		int32 WorldBefore = 0;
		int32 ExpiredBefore = 0;
		float HealthBefore = 0.f;
		double WindowStart = 0.0;
		bool bScheduleOk = true;
		int32 ScheduleFrames = 0;
		FVector CopStart = FVector::ZeroVector;
		float PlayerHealthBefore = 0.f;
		int32 KillsBefore = 0;
		int32 XPOrbsBefore = 0;
		int32 HealthOrbsBefore = 0;
	};

	/** Every card thrown in the current burst is on its exact schedule (1 + floor(elapsed / interval) cards by now). */
	bool RazorCardsOnSchedule()
	{
		const UGSRazorCardsComponent* Cards = GetRazorCards();
		if (!Cards || Cards->GetBurstShots() == 0)
		{
			return true;
		}
		const double Elapsed = GetPIEWorld()->GetTimeSeconds() - Cards->GetBurstStartTime();
		const int32 Expected = 1 + FMath::FloorToInt(Elapsed / Cards->GetBurstInterval() + 1e-6);
		return FMath::Abs(Cards->GetBurstShots() - Expected) <= (Cards->GetBurstShots() == 1 ? 1 : 0);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSRazorCardsTest, "BanditBaller.Upgrades.RazorCards", GSTests::TestFlags)
bool FGSRazorCardsTest::RunTest(const FString& Parameters)
{
	BeginPIE(this);
	TSharedRef<FRazorState> S = MakeShared<FRazorState>();

	// Data, a clear lane, the player at its side. Game time x4.
	Step([this, S]()
	{
		SpeedUpWorld(4.f);
		AGSGameMode* GameMode = GetGameMode();
		GameMode->SetRoundTimerPaused(true);
		GameMode->SetHealthOrbDropChanceOverride(0.f);
		UGSDebugLibrary::SetGodMode(GetPC(), true);

		const UGSRazorCardsSettings* Settings = GameMode->GetRazorCardsSettings();
		const UGSUpgradeData* Upgrade = UGSDebugLibrary::FindUpgradeData(TEXT("RazorCards"));
		if (!TestNotNull(TEXT("DA_RazorCardsSettings on BP_GSGameMode"), Settings) || !TestNotNull(TEXT("DA_Upgrade_RazorCards"), Upgrade)
			|| !TestNotNull(TEXT("Razor Cards component on the character"), GetRazorCards()))
		{
			return;
		}
		TestEqual(TEXT("6 damage per card"), Settings->Damage, 6.f);
		TestEqual(TEXT("2 cards a second"), Settings->CardsPerSecond, 2.f);
		TestEqual(TEXT("25 m range"), Settings->Range, 2500.f);
		TestEqual(TEXT("30 m/s"), Settings->CardSpeed, 3000.f);
		TestTrue(TEXT("Homing turns"), Settings->HomingTurnRate >= 360.f);
		TestEqual(TEXT("+10% damage per power"), Settings->DamageBonusPerPower, 0.1f);
		TestEqual(TEXT("+10% fire rate per power"), Settings->FireRateBonusPerPower, 0.1f);
		TestNotNull(TEXT("Damage effect (GE_Damage)"), Settings->DamageEffect.Get());
		TestTrue(TEXT("A card mesh and material"), Settings->CardMesh && Settings->CardMaterial);
		TestTrue(TEXT("A thin card"), Settings->CardScale.Z < Settings->CardScale.X * 0.1f);
		TestTrue(TEXT("Category Weapon"), Upgrade->Category == EGSUpgradeCategory::Weapon);
		TestEqual(TEXT("The first pick gives the weapon"), Upgrade->WeaponGivingPicks, 1);
		TestTrue(TEXT("Effect GE_Upgrade_RazorCards"), Upgrade->Effect && Upgrade->Effect->IsChildOf(UGSUpgradeEffect_RazorCards::StaticClass()));
		TestTrue(TEXT("In DA_UpgradePool"), GameMode->GetUpgradePool() && GameMode->GetUpgradePool()->Upgrades.Contains(Upgrade));
		TestEqual(TEXT("Card text, none owned"), Upgrade->GetFormattedDescription(0).ToString(), FString(TEXT("New weapon: throws homing cards at the nearest enemy.")));
		TestEqual(TEXT("Card line of a later Common pick"), Upgrade->FormatValueText(GameMode->GetUpgradePool()->GetPickValue(Upgrade, EGSUpgradeRarity::Common, 1)).ToString(),
			FString(TEXT("+10% Razor Cards damage and fire rate")));
		TestEqual(TEXT("The card's +10% matches the settings"), Upgrade->GetDisplayScale() / 100.f, Settings->DamageBonusPerPower, 0.0001f);

		if (!TestTrue(TEXT("A clear lane in the town"), FindClearLane(2600.f, S->Lane, S->Dir)))
		{
			return;
		}
		S->Side = FVector(-S->Dir.Y, S->Dir.X, 0.f);
		S->PlayerSpot = S->Lane + S->Dir * 1300.f + S->Side * 400.f;
		S->Ground = FVector(S->PlayerSpot.X, S->PlayerSpot.Y, 0.f);
		GetPlayer()->TeleportTo(S->PlayerSpot, (-S->Side).Rotation());
	});
	WaitFrames(this, 3);

	// The projectile's homing: a card thrown at a cop whose target dies flies on straight.
	Step([this, S]()
	{
		S->Cop = SpawnFrozenCop(S->Ground + S->Dir * 1000.f);
		const UGSRazorCardsSettings* Settings = GetGameMode()->GetRazorCardsSettings();
		if (!TestTrue(TEXT("Cop for the homing check"), S->Cop.IsValid()) || !Settings)
		{
			return;
		}
		FGSProjectileLaunch Launch;
		Launch.Start = S->PlayerSpot + FVector(0.f, 0.f, 40.f);
		Launch.Direction = (S->Dir + S->Side * 0.6f).GetSafeNormal(); // off to the side: homing has to turn it
		Launch.Speed = Settings->CardSpeed;
		Launch.Lifetime = Settings->CardLifetime;
		Launch.Radius = Settings->CardRadius;
		Launch.HomingTarget = S->Cop.Get();
		Launch.HomingTurnRate = Settings->HomingTurnRate;
		S->CardDir = Launch.Direction;
		S->Card = GetProjectiles()->FireProjectile(Launch);
		TestTrue(TEXT("Manual card launched"), S->Card.IsValid());
	});
	WaitFrames(this, 2);
	Step([this, S]()
	{
		if (!S->Card.IsValid() || !S->Cop.IsValid())
		{
			return;
		}
		TestTrue(TEXT("Homing on the cop"), S->Card->GetHomingTarget() == S->Cop.Get());
		const FVector Now = S->Card->GetVelocity().GetSafeNormal();
		const FVector ToCop = (S->Cop->GetActorLocation() - S->Card->GetActorLocation()).GetSafeNormal();
		TestTrue(TEXT("It turned toward the cop"), FVector::DotProduct(Now, ToCop) > FVector::DotProduct(S->CardDir, ToCop));
		ApplyDamage(S->Cop->GetAbilitySystemComponent(), 100000.f, GetPlayerASC());
	});
	WaitFrames(this, 2);
	Step([this, S]()
	{
		if (S->Card.IsValid() && S->Card->IsActiveProjectile())
		{
			TestNull(TEXT("Target dead: no homing target"), S->Card->GetHomingTarget());
			S->CardDir = S->Card->GetVelocity().GetSafeNormal();
		}
	});
	WaitFrames(this, 2);
	Step([this, S]()
	{
		if (S->Card.IsValid() && S->Card->IsActiveProjectile())
		{
			TestTrue(TEXT("Target dead: it flies on straight"), FVector::DotProduct(S->Card->GetVelocity().GetSafeNormal(), S->CardDir) > 0.99999f);
		}
		RemoveAllEnemies(GetPIEWorld());
	});
	WaitUntil(this, TEXT("the manual card to end"), []() { return GetProjectiles()->GetNumActive() == 0; }, 10.0);

	// The weapon: no target, no cards (nothing in range, out of range, behind a wall).
	Step([this, S]()
	{
		GetPlayer()->TeleportTo(S->PlayerSpot, (-S->Side).Rotation());
		TestEqual(TEXT("gs.Upgrade.Grant RazorCards"), UGSDebugLibrary::GrantUpgradeTo(GetPC(), TEXT("RazorCards"), 1), 1);
		const UGSRazorCardsComponent* Cards = GetRazorCards();
		TestEqual(TEXT("Owned: level 1"), Cards->GetLevel(), 1);
		TestEqual(TEXT("A Common first pick: power 0"), Cards->GetPower(), 0.f);
		TestEqual(TEXT("2 cards a second"), Cards->GetThrowInterval(), 0.5, 1e-6);
		TestEqual(TEXT("x1 damage"), Cards->GetDamageMultiplier(), 1.f);
		S->ThrownBefore = Cards->GetCardsThrown();
	});
	WaitWorldSeconds(this, 1.0);
	Step([this, S]()
	{
		TestEqual(TEXT("No enemy: no cards"), GetRazorCards()->GetCardsThrown(), S->ThrownBefore);
		TestNull(TEXT("No enemy: no target"), GetRazorCards()->GetTarget());
		S->Cop = SpawnToughCop(S->Ground + FVector(0.f, 0.f, 2700.f)); // 27 m up (frozen, it floats): out of range
	});
	WaitWorldSeconds(this, 1.0);
	Step([this, S]()
	{
		TestEqual(TEXT("Out of range: no cards"), GetRazorCards()->GetCardsThrown(), S->ThrownBefore);
		RemoveAllEnemies(GetPIEWorld());
		// A wall across the line (thin along the side axis), and a cop straight across the lane behind it.
		S->Wall = SpawnTestWall(S->PlayerSpot - S->Side * 300.f, FMath::Abs(S->Side.X) > 0.5f ? FVector(0.5f, 4.f, 4.f) : FVector(4.f, 0.5f, 4.f));
		S->Cop = SpawnToughCop(S->Ground - S->Side * 600.f);
	});
	WaitWorldSeconds(this, 1.0);
	Step([this, S]()
	{
		TestEqual(TEXT("Behind a wall: no cards"), GetRazorCards()->GetCardsThrown(), S->ThrownBefore);
		TestNull(TEXT("Behind a wall: no target"), GetRazorCards()->GetTarget());
		RemoveAllEnemies(GetPIEWorld());
		if (S->Wall.IsValid())
		{
			S->Wall->Destroy();
		}

		// A target in range: cards on the exact schedule, every one a hit for 6.
		S->Cop = SpawnToughCop(S->Ground - S->Side * 800.f);
		S->ThrownBefore = GetRazorCards()->GetCardsThrown();
		S->HitsBefore = GetProjectiles()->GetNumHitTargets();
		S->HealthBefore = S->Cop.IsValid() ? GetHealth(S->Cop->GetAbilitySystemComponent()) : 0.f;
		S->bScheduleOk = true;
		S->ScheduleFrames = 0;
		S->WindowStart = GetPIEWorld()->GetTimeSeconds();
	});
	WaitUntil(this, TEXT("2 s of cards at power 0"), [S]()
	{
		S->bScheduleOk &= RazorCardsOnSchedule();
		++S->ScheduleFrames;
		return GetPIEWorld()->GetTimeSeconds() - S->WindowStart >= 2.0;
	}, 10.0);
	WaitUntil(this, TEXT("cards in flight to land"), []() { return GetProjectiles()->GetNumActive() == 0; }, 10.0);
	Step([this, S]()
	{
		const int32 Thrown = GetRazorCards()->GetCardsThrown() - S->ThrownBefore;
		const int32 Hits = GetProjectiles()->GetNumHitTargets() - S->HitsBefore;
		const float Lost = S->HealthBefore - GetHealth(S->Cop->GetAbilitySystemComponent());
		AddInfo(FString::Printf(TEXT("Power 0: %d cards in 2 s, %d hits, %.1f damage (%d frames on schedule: %s)"), Thrown, Hits, Lost, S->ScheduleFrames, S->bScheduleOk ? TEXT("yes") : TEXT("no")));
		TestTrue(TEXT("It throws when it has a target"), GetRazorCards()->GetTarget() == S->Cop.Get());
		TestTrue(TEXT("About 4 cards in 2 s (2 a second)"), Thrown >= 4 && Thrown <= 5);
		TestTrue(TEXT("Every frame on the exact schedule"), S->bScheduleOk);
		TestEqual(TEXT("Every card hit"), Hits, Thrown);
		TestEqual(TEXT("6 damage per card"), Hits > 0 ? Lost / Hits : 0.f, 6.f, 0.01f);

		// Power 1 (a Common pick after the first): +10% damage and fire rate.
		UGSDebugLibrary::GrantUpgradeTo(GetPC(), TEXT("RazorCards"), 1);
		TestEqual(TEXT("Power 1"), GetRazorCards()->GetPower(), 1.f);
		TestEqual(TEXT("Power 1: x1.1 damage"), GetRazorCards()->GetDamageMultiplier(), 1.1f, 0.0001f);
		TestEqual(TEXT("Power 1: 2.2 cards a second"), GetRazorCards()->GetThrowInterval(), 1.0 / 2.2, 1e-6);
		S->ThrownBefore = GetRazorCards()->GetCardsThrown();
		S->HitsBefore = GetProjectiles()->GetNumHitTargets();
		S->HealthBefore = GetHealth(S->Cop->GetAbilitySystemComponent());
		S->bScheduleOk = true;
		S->WindowStart = GetPIEWorld()->GetTimeSeconds();
	});
	WaitUntil(this, TEXT("2 s of cards at power 1"), [S]()
	{
		S->bScheduleOk &= RazorCardsOnSchedule();
		return GetPIEWorld()->GetTimeSeconds() - S->WindowStart >= 2.0;
	}, 10.0);
	WaitUntil(this, TEXT("cards in flight to land"), []() { return GetProjectiles()->GetNumActive() == 0; }, 10.0);
	Step([this, S]()
	{
		const int32 Hits = GetProjectiles()->GetNumHitTargets() - S->HitsBefore;
		const float Lost = S->HealthBefore - GetHealth(S->Cop->GetAbilitySystemComponent());
		TestTrue(TEXT("Power 1: on schedule, at the new interval"), S->bScheduleOk && FMath::IsNearlyEqual(GetRazorCards()->GetBurstInterval(), 1.0 / 2.2, 1e-6));
		TestEqual(TEXT("Power 1: 6.6 per card"), Hits > 0 ? Lost / Hits : 0.f, 6.6f, 0.01f);

		// An Epic pick (+2 power): power 3, x1.3 damage and fire rate.
		UGSDebugLibrary::GrantUpgradeTo(GetPC(), TEXT("RazorCards"), 1, EGSUpgradeRarity::Epic);
		TestEqual(TEXT("Power 3"), GetRazorCards()->GetPower(), 3.f);
		TestEqual(TEXT("Power 3: 2.6 cards a second"), GetRazorCards()->GetThrowInterval(), 1.0 / 2.6, 1e-6);
		S->ThrownBefore = GetRazorCards()->GetCardsThrown();
		S->HitsBefore = GetProjectiles()->GetNumHitTargets();
		S->HealthBefore = GetHealth(S->Cop->GetAbilitySystemComponent());
		S->WindowStart = GetPIEWorld()->GetTimeSeconds();
	});
	WaitWorldSeconds(this, 2.0);
	WaitUntil(this, TEXT("cards in flight to land"), []() { return GetProjectiles()->GetNumActive() == 0; }, 10.0);
	Step([this, S]()
	{
		const int32 Thrown = GetRazorCards()->GetCardsThrown() - S->ThrownBefore;
		const int32 Hits = GetProjectiles()->GetNumHitTargets() - S->HitsBefore;
		const float Lost = S->HealthBefore - GetHealth(S->Cop->GetAbilitySystemComponent());
		AddInfo(FString::Printf(TEXT("Power 3: %d cards in 2 s, %.1f per card, %.1f damage a second"), Thrown, Hits > 0 ? Lost / Hits : 0.f, Lost / 2.f));
		TestEqual(TEXT("Power 3: 7.8 per card"), Hits > 0 ? Lost / Hits : 0.f, 7.8f, 0.01f);
		TestTrue(TEXT("Power 3: about 5 cards in 2 s"), Thrown >= 5 && Thrown <= 6);

		// A moving target: a cop running down the lane past the player (4 m to the side).
		RemoveAllEnemies(GetPIEWorld());
		S->CopStart = FVector(S->Lane.X, S->Lane.Y, 0.f) + S->Dir * 600.f;
		S->Cop = SpawnFrozenCop(S->CopStart, S->CopStart + S->Dir * 1000.f); // AI off, movement on
		if (S->Cop.IsValid())
		{
			S->Cop->GetAbilitySystemComponent()->SetNumericAttributeBase(UGSAttributeSet::GetMaxHealthAttribute(), 100000.f);
			S->Cop->GetAbilitySystemComponent()->SetNumericAttributeBase(UGSAttributeSet::GetHealthAttribute(), 100000.f);
		}
		S->ThrownBefore = GetRazorCards()->GetCardsThrown();
		S->HitsBefore = GetProjectiles()->GetNumHitTargets();
		S->WorldBefore = GetProjectiles()->GetNumHitWorld();
		S->ExpiredBefore = GetProjectiles()->GetNumExpired();
		S->WindowStart = GetPIEWorld()->GetTimeSeconds();
	});
	WaitUntil(this, TEXT("3 s of cards at a running cop"), [S]()
	{
		if (S->Cop.IsValid())
		{
			S->Cop->AddMovementInput(S->Dir, 1.f);
		}
		return GetPIEWorld()->GetTimeSeconds() - S->WindowStart >= 3.0;
	}, 15.0);
	WaitUntil(this, TEXT("cards in flight to land"), [S]()
	{
		if (S->Cop.IsValid())
		{
			S->Cop->AddMovementInput(S->Dir, 1.f);
		}
		return GetProjectiles()->GetNumActive() == 0;
	}, 10.0);
	Step([this, S]()
	{
		const int32 Thrown = GetRazorCards()->GetCardsThrown() - S->ThrownBefore;
		const int32 Hits = GetProjectiles()->GetNumHitTargets() - S->HitsBefore;
		const float Moved = S->Cop.IsValid() ? FVector::Dist2D(S->Cop->GetActorLocation(), S->CopStart) : 0.f;
		const float Speed = S->Cop.IsValid() ? S->Cop->GetVelocity().Size2D() : 0.f;
		AddInfo(FString::Printf(TEXT("Moving target: ran %.0f cm (%.0f cm/s); %d cards, %d hits, %d hit the world, %d expired"), Moved, Speed, Thrown, Hits,
			GetProjectiles()->GetNumHitWorld() - S->WorldBefore, GetProjectiles()->GetNumExpired() - S->ExpiredBefore));
		TestTrue(TEXT("The cop ran (over 10 m)"), Moved > 1000.f);
		TestTrue(TEXT("Cards were thrown at it"), Thrown >= 6);
		TestEqual(TEXT("Every card hit the running cop"), Hits, Thrown);
		TestEqual(TEXT("No card hit the world"), GetProjectiles()->GetNumHitWorld() - S->WorldBefore, 0);
		TestEqual(TEXT("No card expired"), GetProjectiles()->GetNumExpired() - S->ExpiredBefore, 0);

		// Its kill is the player's: a weak cop, Leech, a sure health orb.
		RemoveAllEnemies(GetPIEWorld());
		GetPlayer()->TeleportTo(S->PlayerSpot, (-S->Side).Rotation());
		UGSDebugLibrary::GrantUpgradeTo(GetPC(), TEXT("Leech"), 1);
		GetGameMode()->SetHealthOrbDropChanceOverride(1.f);
		UGSDebugLibrary::SetGodMode(GetPC(), false);
		ApplyDamage(GetPlayerASC(), 10.f);
		UGSDebugLibrary::SetGodMode(GetPC(), true);
		S->PlayerHealthBefore = GetHealth(GetPlayerASC());
		GetPlayerCombo()->EndCombo(EGSComboEndReason::Reset);
		S->KillsBefore = GetGameState()->GetRunStats()->GetTotalKills();
		S->XPOrbsBefore = GetCashSubsystem()->GetNumXPOrbsDropped();
		S->HealthOrbsBefore = GetCashSubsystem()->GetNumHealthOrbsDropped();
		S->Cop = SpawnFrozenCop(S->Ground - S->Side * 800.f);
		if (S->Cop.IsValid())
		{
			S->Cop->GetAbilitySystemComponent()->SetNumericAttributeBase(UGSAttributeSet::GetHealthAttribute(), 5.f);
		}
	});
	WaitUntil(this, TEXT("a card to kill the cop"), [S]() { return !S->Cop.IsValid() || S->Cop->GetHealthComponent()->IsDead(); }, 10.0);
	Step([this, S]()
	{
		TestEqual(TEXT("Card kill: counted in run stats"), GetGameState()->GetRunStats()->GetTotalKills(), S->KillsBefore + 1);
		TestEqual(TEXT("Card kill: counts for the combo"), GetPlayerCombo()->GetComboCount(), 1);
		TestEqual(TEXT("Card kill: an XP orb"), GetCashSubsystem()->GetNumXPOrbsDropped(), S->XPOrbsBefore + 1);
		TestEqual(TEXT("Card kill: the health orb chance (1: one orb)"), GetCashSubsystem()->GetNumHealthOrbsDropped(), S->HealthOrbsBefore + 1);
		TestTrue(TEXT("Card kill: a cash drop"), GetCashSubsystem()->GetNumActiveOfKind(EGSPickupKind::Cash) > 0);
		TestEqual(TEXT("Card kill: Leech heals"), GetHealth(GetPlayerASC()), S->PlayerHealthBefore + 1.f, 0.01f);
		GetGameMode()->SetHealthOrbDropChanceOverride(0.f);

		// Paused: no cards.
		RemoveAllEnemies(GetPIEWorld());
		S->Cop = SpawnToughCop(S->Ground - S->Side * 800.f);
	});
	WaitUntil(this, TEXT("throwing at the next cop"), [S]() { return GetRazorCards()->GetTarget() == S->Cop.Get(); }, 10.0);
	Step([S]()
	{
		S->ThrownBefore = GetRazorCards()->GetCardsThrown();
		UGameplayStatics::SetGamePaused(GetPIEWorld(), true);
	});
	WaitRealSeconds(this, 0.5);
	Step([this, S]()
	{
		TestEqual(TEXT("Paused: no cards"), GetRazorCards()->GetCardsThrown(), S->ThrownBefore);
		UGameplayStatics::SetGamePaused(GetPIEWorld(), false);

		// A new run removes it.
		GetGameMode()->RestartRunWithSeed(4601);
		GetGameMode()->SetRoundTimerPaused(true);
		TestEqual(TEXT("New run: level 0"), GetRazorCards()->GetLevel(), 0);
		TestEqual(TEXT("New run: power 0"), GetRazorCards()->GetPower(), 0.f);
		TestEqual(TEXT("New run: no cards in flight"), GetProjectiles()->GetNumActive(), 0);
		GetPlayer()->TeleportTo(S->PlayerSpot, (-S->Side).Rotation());
		RemoveAllEnemies(GetPIEWorld());
		S->Cop = SpawnToughCop(S->Ground - S->Side * 800.f);
		S->ThrownBefore = GetRazorCards()->GetCardsThrown();
	});
	WaitWorldSeconds(this, 1.0);
	Step([this, S]()
	{
		TestEqual(TEXT("New run: no cards at a cop in range"), GetRazorCards()->GetCardsThrown(), S->ThrownBefore);
		TestNull(TEXT("New run: no target"), GetRazorCards()->GetTarget());
		GetGameMode()->SetHealthOrbDropChanceOverride(-1.f);
		RestoreWorldSpeed();
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// Barbed Wire (Prompt 47): a ring on the ground that hurts every enemy inside it on a fixed tick
// ---------------------------------------------------------------------------

namespace GSTests
{
	UGSBarbedWireComponent* GetBarbedWire()
	{
		const AGSCharacter* Player = GetPlayer();
		return Player ? Player->GetBarbedWire() : nullptr;
	}

	UGSDynamiteComponent* GetDynamite()
	{
		const AGSCharacter* Player = GetPlayer();
		return Player ? Player->GetDynamite() : nullptr;
	}

	UGSLuckyCoinComponent* GetLuckyCoin()
	{
		const AGSCharacter* Player = GetPlayer();
		return Player ? Player->GetLuckyCoin() : nullptr;
	}

	UGSMolotovComponent* GetMolotov()
	{
		const AGSCharacter* Player = GetPlayer();
		return Player ? Player->GetMolotov() : nullptr;
	}

	UGSTomahawkComponent* GetTomahawk()
	{
		const AGSCharacter* Player = GetPlayer();
		return Player ? Player->GetTomahawk() : nullptr;
	}

	struct FWireState
	{
		FVector PlayerSpot = FVector::ZeroVector;
		FVector Ground = FVector::ZeroVector;
		FVector Dir = FVector::ForwardVector;
		FVector Side = FVector::RightVector;
		TArray<TWeakObjectPtr<AGSEnemyCharacter>> Cops; // [0] 2 m, [1] 3.3 m, [2] 3.8 m, [3] above
		TArray<float> HealthBefore;
		int32 TicksBefore = 0;
		bool bScheduleOk = true;
		int32 Frames = 0;
		TWeakObjectPtr<AGSEnemyCharacter> Weak;
		float PlayerHealthBefore = 0.f;
		int32 KillsBefore = 0;
		int32 XPOrbsBefore = 0;
		int32 HealthOrbsBefore = 0;
	};

	/** Every tick of the current run of ticks is on its exact schedule (1 + floor(elapsed / interval) ticks by now). */
	bool BarbedWireOnSchedule()
	{
		const UGSBarbedWireComponent* Wire = GetBarbedWire();
		const UGSBarbedWireSettings* Settings = Wire ? Wire->GetSettings() : nullptr;
		if (!Settings || Wire->GetScheduledTicks() == 0)
		{
			return true;
		}
		const double Elapsed = GetPIEWorld()->GetTimeSeconds() - Wire->GetFirstTickTime();
		return Wire->GetScheduledTicks() == 1 + FMath::FloorToInt(Elapsed / Settings->TickInterval + 1e-6);
	}

	void RecordWireHealth(FWireState& S)
	{
		S.HealthBefore.Reset();
		for (const TWeakObjectPtr<AGSEnemyCharacter>& Cop : S.Cops)
		{
			S.HealthBefore.Add(Cop.IsValid() ? GetHealth(Cop->GetAbilitySystemComponent()) : 0.f);
		}
		S.TicksBefore = GetBarbedWire()->GetTicks();
	}

	float WireHealthLost(const FWireState& S, int32 Index)
	{
		const TWeakObjectPtr<AGSEnemyCharacter>& Cop = S.Cops[Index];
		return Cop.IsValid() ? S.HealthBefore[Index] - GetHealth(Cop->GetAbilitySystemComponent()) : -1.f;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSBarbedWireTest, "BanditBaller.Upgrades.BarbedWire", GSTests::TestFlags)
bool FGSBarbedWireTest::RunTest(const FString& Parameters)
{
	BeginPIE(this);
	TSharedRef<FWireState> S = MakeShared<FWireState>();

	// Data, a clear lane, the player at its side. Game time x4.
	Step([this, S]()
	{
		SpeedUpWorld(4.f);
		AGSGameMode* GameMode = GetGameMode();
		GameMode->SetRoundTimerPaused(true);
		GameMode->SetHealthOrbDropChanceOverride(0.f);
		UGSDebugLibrary::SetGodMode(GetPC(), true);

		const UGSBarbedWireSettings* Settings = GameMode->GetBarbedWireSettings();
		const UGSUpgradeData* Upgrade = UGSDebugLibrary::FindUpgradeData(TEXT("BarbedWire"));
		if (!TestNotNull(TEXT("DA_BarbedWireSettings on BP_GSGameMode"), Settings) || !TestNotNull(TEXT("DA_Upgrade_BarbedWire"), Upgrade)
			|| !TestNotNull(TEXT("Barbed Wire component on the character"), GetBarbedWire()))
		{
			return;
		}
		TestEqual(TEXT("3.5 m radius"), Settings->Radius, 350.f);
		TestEqual(TEXT("5 damage per tick"), Settings->Damage, 5.f);
		TestEqual(TEXT("A tick every 0.5 s"), Settings->TickInterval, 0.5f);
		TestEqual(TEXT("+10% damage per power"), Settings->DamageBonusPerPower, 0.1f);
		TestEqual(TEXT("+5% radius per power"), Settings->RadiusBonusPerPower, 0.05f);
		TestNotNull(TEXT("Damage effect (GE_Damage)"), Settings->DamageEffect.Get());
		TestTrue(TEXT("Ring segment mesh and material"), Settings->SegmentMesh && Settings->SegmentMaterial);
		TestNotNull(TEXT("A hit effect"), Settings->HitEffect.Get());
		TestTrue(TEXT("Category Weapon"), Upgrade->Category == EGSUpgradeCategory::Weapon);
		TestEqual(TEXT("The first pick gives the weapon"), Upgrade->WeaponGivingPicks, 1);
		TestTrue(TEXT("Effect GE_Upgrade_BarbedWire"), Upgrade->Effect && Upgrade->Effect->IsChildOf(UGSUpgradeEffect_BarbedWire::StaticClass()));
		TestTrue(TEXT("In DA_UpgradePool"), GameMode->GetUpgradePool() && GameMode->GetUpgradePool()->Upgrades.Contains(Upgrade));
		TestEqual(TEXT("Card text, none owned"), Upgrade->GetFormattedDescription(0).ToString(), FString(TEXT("New weapon: a ring around you that hurts every enemy inside it.")));
		TestEqual(TEXT("Card line of a later Common pick"), Upgrade->FormatValueText(GameMode->GetUpgradePool()->GetPickValue(Upgrade, EGSUpgradeRarity::Common, 1)).ToString(),
			FString(TEXT("+10% Barbed Wire damage, +5% size")));
		TestEqual(TEXT("Card line of a Rare later pick (halves)"), Upgrade->FormatValueText(1.5f).ToString(), FString(TEXT("+15% Barbed Wire damage, +7.5% size")));
		TestEqual(TEXT("The card's +10% damage matches the settings"), Upgrade->GetDisplayScale() / 100.f, Settings->DamageBonusPerPower, 0.0001f);
		TestEqual(TEXT("The card's +5% size matches the settings"), Upgrade->SecondaryDisplayScale / 100.f, Settings->RadiusBonusPerPower, 0.0001f);

		FVector Lane;
		if (!TestTrue(TEXT("A clear lane in the town"), FindClearLane(2600.f, Lane, S->Dir)))
		{
			return;
		}
		S->Side = FVector(-S->Dir.Y, S->Dir.X, 0.f);
		S->PlayerSpot = Lane + S->Dir * 1300.f + S->Side * 200.f;
		S->Ground = FVector(S->PlayerSpot.X, S->PlayerSpot.Y, 0.f);
		GetPlayer()->TeleportTo(S->PlayerSpot, S->Dir.Rotation());
		TestFalse(TEXT("Not owned: no ring"), GetBarbedWire()->IsRingShown());
	});
	WaitFrames(this, 3);

	// Granted: the ring at the feet, no collision; four tough frozen cops: two inside, one just outside, one above.
	Step([this, S]()
	{
		TestEqual(TEXT("gs.Upgrade.Grant BarbedWire"), UGSDebugLibrary::GrantUpgradeTo(GetPC(), TEXT("BarbedWire"), 1), 1);
		UGSBarbedWireComponent* Wire = GetBarbedWire();
		TestEqual(TEXT("Owned: level 1"), Wire->GetLevel(), 1);
		TestEqual(TEXT("A Common first pick: power 0"), Wire->GetPower(), 0.f);
		TestEqual(TEXT("Radius 350"), Wire->GetRadius(), 350.f, 0.01f);
		TestEqual(TEXT("5 per tick"), Wire->GetTickDamage(), 5.f, 0.0001f);
		S->Cops.Reset();
		S->Cops.Add(SpawnToughCop(S->Ground + S->Side * 200.f));
		S->Cops.Add(SpawnToughCop(S->Ground + S->Dir * 330.f));
		S->Cops.Add(SpawnToughCop(S->Ground - S->Dir * 380.f));
		S->Cops.Add(SpawnToughCop(S->Ground - S->Dir * 150.f + FVector(0.f, 0.f, 300.f))); // 1.5 m away, 3 m up: floats
		for (int32 Index = 0; Index < S->Cops.Num(); ++Index)
		{
			TestTrue(FString::Printf(TEXT("Cop %d spawned"), Index), S->Cops[Index].IsValid());
		}
	});
	WaitFrames(this, 2);
	Step([this, S]()
	{
		UGSBarbedWireComponent* Wire = GetBarbedWire();
		const UGSBarbedWireSettings* Settings = Wire->GetSettings();
		TestTrue(TEXT("The ring is shown"), Wire->IsRingShown());
		TestEqual(TEXT("One instance per segment"), Wire->GetRing() ? Wire->GetRing()->GetInstanceCount() : 0, Settings->RingSegments);
		TestEqual(TEXT("Drawn at the radius"), Wire->GetShownRadius(), 350.f, 0.1f);
		TestTrue(TEXT("The ring has no collision"), Wire->GetRing() && Wire->GetRing()->GetCollisionEnabled() == ECollisionEnabled::NoCollision);
		const FVector Feet = GetPlayer()->GetActorLocation() - FVector(0.f, 0.f, GetPlayer()->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
		TestTrue(TEXT("The ring lies at the feet"), Wire->GetRing() && FVector::Dist(Wire->GetRing()->GetComponentLocation(), Feet) < Settings->HeightAboveFloor + 1.f);
		const FString Names[] = { TEXT("2 m"), TEXT("3.3 m"), TEXT("3.8 m"), TEXT("3 m up") };
		const bool Expect[] = { true, true, false, false };
		for (int32 Index = 0; Index < S->Cops.Num(); ++Index)
		{
			const AGSEnemyCharacter* Cop = S->Cops[Index].Get();
			const FVector Delta = Cop ? Cop->GetActorLocation() - GetPlayer()->GetActorLocation() : FVector::ZeroVector;
			AddInfo(FString::Printf(TEXT("Cop %s: %.0f cm flat, %.0f cm up"), *Names[Index], Delta.Size2D(), Delta.Z));
			TestEqual(FString::Printf(TEXT("Cop %s inside?"), *Names[Index]), Wire->IsInside(Cop), Expect[Index]);
		}
		RecordWireHealth(*S);
		S->bScheduleOk = true;
		S->Frames = 0;
	});
	WaitUntil(this, TEXT("4 ticks at power 0"), [S]()
	{
		S->bScheduleOk &= BarbedWireOnSchedule();
		++S->Frames;
		return GetBarbedWire()->GetTicks() >= S->TicksBefore + 4;
	}, 10.0);
	Step([this, S]()
	{
		UGSBarbedWireComponent* Wire = GetBarbedWire();
		const int32 Ticks = Wire->GetTicks() - S->TicksBefore;
		TestTrue(FString::Printf(TEXT("Every frame on the exact schedule (%d frames)"), S->Frames), S->bScheduleOk);
		TestEqual(TEXT("Each tick hits the two inside"), Wire->GetLastTickHits(), 2);
		TestEqual(TEXT("2 m: 5 per tick"), WireHealthLost(*S, 0), 5.f * Ticks, 0.01f);
		TestEqual(TEXT("3.3 m: 5 per tick"), WireHealthLost(*S, 1), 5.f * Ticks, 0.01f);
		TestEqual(TEXT("3.8 m (outside): nothing"), WireHealthLost(*S, 2), 0.f, 0.01f);
		TestEqual(TEXT("3 m up (outside): nothing"), WireHealthLost(*S, 3), 0.f, 0.01f);

		// Power 1: +10% damage, +5% radius (367.5 cm: the 3.8 m cop is still outside).
		UGSDebugLibrary::GrantUpgradeTo(GetPC(), TEXT("BarbedWire"), 1);
		TestEqual(TEXT("Power 1"), Wire->GetPower(), 1.f);
		TestEqual(TEXT("Power 1: radius 367.5"), Wire->GetRadius(), 367.5f, 0.01f);
		TestEqual(TEXT("Power 1: 5.5 per tick"), Wire->GetTickDamage(), 5.5f, 0.0001f);
		TestFalse(TEXT("Power 1: 3.8 m still outside"), Wire->IsInside(S->Cops[2].Get()));
		RecordWireHealth(*S);
	});
	WaitUntil(this, TEXT("3 ticks at power 1"), [S]() { return GetBarbedWire()->GetTicks() >= S->TicksBefore + 3; }, 10.0);
	Step([this, S]()
	{
		UGSBarbedWireComponent* Wire = GetBarbedWire();
		const int32 Ticks = Wire->GetTicks() - S->TicksBefore;
		TestEqual(TEXT("The ring is redrawn at the new radius"), Wire->GetShownRadius(), 367.5f, 0.1f);
		TestEqual(TEXT("Power 1: 5.5 per tick inside"), WireHealthLost(*S, 0), 5.5f * Ticks, 0.01f);
		TestEqual(TEXT("Power 1: still nothing at 3.8 m"), WireHealthLost(*S, 2), 0.f, 0.01f);

		// An Epic pick (+2 power): power 3, x1.3 damage, radius 402.5 cm: now the 3.8 m cop is inside.
		UGSDebugLibrary::GrantUpgradeTo(GetPC(), TEXT("BarbedWire"), 1, EGSUpgradeRarity::Epic);
		TestEqual(TEXT("Power 3"), Wire->GetPower(), 3.f);
		TestEqual(TEXT("Power 3: radius 402.5"), Wire->GetRadius(), 402.5f, 0.01f);
		TestEqual(TEXT("Power 3: 6.5 per tick"), Wire->GetTickDamage(), 6.5f, 0.0001f);
		TestTrue(TEXT("Power 3: the 3.8 m cop is inside the bigger ring"), Wire->IsInside(S->Cops[2].Get()));
		RecordWireHealth(*S);
	});
	WaitUntil(this, TEXT("3 ticks at power 3"), [S]() { return GetBarbedWire()->GetTicks() >= S->TicksBefore + 3; }, 10.0);
	Step([this, S]()
	{
		UGSBarbedWireComponent* Wire = GetBarbedWire();
		const int32 Ticks = Wire->GetTicks() - S->TicksBefore;
		TestEqual(TEXT("Power 3: three inside each tick"), Wire->GetLastTickHits(), 3);
		TestEqual(TEXT("Power 3: 6.5 per tick at 2 m"), WireHealthLost(*S, 0), 6.5f * Ticks, 0.01f);
		TestEqual(TEXT("Power 3: 6.5 per tick at 3.8 m"), WireHealthLost(*S, 2), 6.5f * Ticks, 0.01f);
		TestEqual(TEXT("Power 3: still nothing 3 m up"), WireHealthLost(*S, 3), 0.f, 0.01f);
		TestEqual(TEXT("The ring is redrawn at 402.5"), Wire->GetShownRadius(), 402.5f, 0.1f);

		// Its kill is the player's: a weak cop inside, Leech, a sure health orb.
		RemoveAllEnemies(GetPIEWorld());
		UGSDebugLibrary::GrantUpgradeTo(GetPC(), TEXT("Leech"), 1);
		GetGameMode()->SetHealthOrbDropChanceOverride(1.f);
		UGSDebugLibrary::SetGodMode(GetPC(), false);
		ApplyDamage(GetPlayerASC(), 10.f);
		UGSDebugLibrary::SetGodMode(GetPC(), true);
		S->PlayerHealthBefore = GetHealth(GetPlayerASC());
		GetPlayerCombo()->EndCombo(EGSComboEndReason::Reset);
		S->KillsBefore = GetGameState()->GetRunStats()->GetTotalKills();
		S->XPOrbsBefore = GetCashSubsystem()->GetNumXPOrbsDropped();
		S->HealthOrbsBefore = GetCashSubsystem()->GetNumHealthOrbsDropped();
		S->Weak = SpawnFrozenCop(S->Ground + S->Side * 200.f);
		if (S->Weak.IsValid())
		{
			S->Weak->GetAbilitySystemComponent()->SetNumericAttributeBase(UGSAttributeSet::GetHealthAttribute(), 3.f);
		}
	});
	WaitUntil(this, TEXT("the ring to kill the cop"), [S]() { return !S->Weak.IsValid() || S->Weak->GetHealthComponent()->IsDead(); }, 10.0);
	Step([this, S]()
	{
		TestEqual(TEXT("Ring kill: counted in run stats"), GetGameState()->GetRunStats()->GetTotalKills(), S->KillsBefore + 1);
		TestEqual(TEXT("Ring kill: counts for the combo"), GetPlayerCombo()->GetComboCount(), 1);
		TestEqual(TEXT("Ring kill: an XP orb"), GetCashSubsystem()->GetNumXPOrbsDropped(), S->XPOrbsBefore + 1);
		TestEqual(TEXT("Ring kill: the health orb chance (1: one orb)"), GetCashSubsystem()->GetNumHealthOrbsDropped(), S->HealthOrbsBefore + 1);
		TestTrue(TEXT("Ring kill: a cash drop"), GetCashSubsystem()->GetNumActiveOfKind(EGSPickupKind::Cash) > 0);
		TestEqual(TEXT("Ring kill: Leech heals"), GetHealth(GetPlayerASC()), S->PlayerHealthBefore + 1.f, 0.01f);
		GetGameMode()->SetHealthOrbDropChanceOverride(0.f);

		// Paused: no ticks.
		RemoveAllEnemies(GetPIEWorld());
		S->Cops.Reset();
		S->Cops.Add(SpawnToughCop(S->Ground + S->Side * 200.f));
		S->TicksBefore = GetBarbedWire()->GetTicks();
		UGameplayStatics::SetGamePaused(GetPIEWorld(), true);
	});
	WaitRealSeconds(this, 0.5);
	Step([this, S]()
	{
		TestEqual(TEXT("Paused: no ticks"), GetBarbedWire()->GetTicks(), S->TicksBefore);
		UGameplayStatics::SetGamePaused(GetPIEWorld(), false);

		// A new run removes it.
		GetGameMode()->RestartRunWithSeed(4701);
		GetGameMode()->SetRoundTimerPaused(true);
		GetPlayer()->TeleportTo(S->PlayerSpot, S->Dir.Rotation());
		RemoveAllEnemies(GetPIEWorld());
		S->Cops.Reset();
		S->Cops.Add(SpawnToughCop(S->Ground + S->Side * 200.f));
		RecordWireHealth(*S);
	});
	WaitWorldSeconds(this, 1.5);
	Step([this, S]()
	{
		UGSBarbedWireComponent* Wire = GetBarbedWire();
		TestEqual(TEXT("New run: level 0"), Wire->GetLevel(), 0);
		TestEqual(TEXT("New run: power 0"), Wire->GetPower(), 0.f);
		TestFalse(TEXT("New run: no ring"), Wire->IsRingShown());
		TestEqual(TEXT("New run: no ticks"), Wire->GetTicks(), S->TicksBefore);
		TestEqual(TEXT("New run: a cop next to the player takes nothing"), WireHealthLost(*S, 0), 0.f, 0.01f);
		GetGameMode()->SetHealthOrbDropChanceOverride(-1.f);
		RestoreWorldSpeed();
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// M2b + M2c checkpoint (Prompt 48): the rules the other tests didn't cover yet
// ---------------------------------------------------------------------------

namespace GSTests
{
	/** Every attribute of the player's set (IncomingDamage, a meta attribute, left out) and its current value. */
	TMap<FString, float> SnapshotPlayerAttributes()
	{
		TMap<FString, float> Values;
		TArray<FGameplayAttribute> Attributes;
		UAttributeSet::GetAttributesFromSetClass(UGSAttributeSet::StaticClass(), Attributes);
		for (const FGameplayAttribute& Attribute : Attributes)
		{
			if (Attribute != UGSAttributeSet::GetIncomingDamageAttribute())
			{
				Values.Add(Attribute.GetName(), GetAttr(Attribute));
			}
		}
		return Values;
	}
}

// Weapon power for every rarity, then every upgrade at every rarity followed by a new run: everything back to the start.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSCheckpointPicksAndNewRunTest, "BanditBaller.Checkpoint.WeaponPicksAndNewRun", GSTests::TestFlags)
bool FGSCheckpointPicksAndNewRunTest::RunTest(const FString& Parameters)
{
	BeginPIE(this);

	struct FState
	{
		TMap<FString, float> Base;
		int32 BaseRerolls = 0;
		int32 BaseDashCharges = 0;
	};
	TSharedRef<FState> S = MakeShared<FState>();

	// Weapon picks: Common, Rare, Epic, Legendary in turn; the giving picks add the multiplier - 1, later ones the multiplier.
	Step([this]()
	{
		AGSGameMode* GameMode = GetGameMode();
		GameMode->SetRoundTimerPaused(true);
		GameMode->SetHealthOrbDropChanceOverride(0.f);
		UGSDebugLibrary::SetGodMode(GetPC(), true);
		struct FWeapon { const TCHAR* Name; FGameplayAttribute Power; float Expected[4]; };
		const FWeapon Weapons[] = {
			{ TEXT("FloatingGun"), UGSAttributeSet::GetFloatingGunPowerAttribute(), { 0.f, 0.5f, 2.5f, 5.5f } }, // two giving picks
			{ TEXT("RazorCards"), UGSAttributeSet::GetRazorCardsPowerAttribute(), { 0.f, 1.5f, 3.5f, 6.5f } },
			{ TEXT("Dynamite"), UGSAttributeSet::GetDynamitePowerAttribute(), { 0.f, 1.5f, 3.5f, 6.5f } },
			{ TEXT("LuckyCoin"), UGSAttributeSet::GetLuckyCoinPowerAttribute(), { 0.f, 1.5f, 3.5f, 6.5f } },
			{ TEXT("Molotov"), UGSAttributeSet::GetMolotovPowerAttribute(), { 0.f, 1.5f, 3.5f, 6.5f } },
			{ TEXT("Tomahawk"), UGSAttributeSet::GetTomahawkPowerAttribute(), { 0.f, 1.5f, 3.5f, 6.5f } },
			{ TEXT("BarbedWire"), UGSAttributeSet::GetBarbedWirePowerAttribute(), { 0.f, 1.5f, 3.5f, 6.5f } },
		};
		UGSUpgradeComponent* Upgrades = GetPlayerUpgrades();
		int32 Seed = 4800;
		for (const FWeapon& W : Weapons)
		{
			GameMode->RestartRunWithSeed(Seed++);
			GameMode->SetRoundTimerPaused(true);
			const UGSUpgradeData* Upgrade = UGSDebugLibrary::FindUpgradeData(W.Name);
			if (!TestNotNull(W.Name, Upgrade))
			{
				continue;
			}
			for (const EGSUpgradeRarity Rarity : UGSUpgradePool::GetAllRarities())
			{
				const int32 R = static_cast<int32>(Rarity);
				TestTrue(FString::Printf(TEXT("%s: %s pick granted"), W.Name, *UGSUpgradeData::GetRarityName(Rarity)), Upgrades->GrantUpgrade(Upgrade, Rarity, TEXT("Test")));
				TestEqual(FString::Printf(TEXT("%s: power after the %s pick"), W.Name, *UGSUpgradeData::GetRarityName(Rarity)), GetAttr(W.Power), W.Expected[R], 0.0001f);
			}
		}
		// The last run holds Barbed Wire at power 6.5: x1.65 damage, radius 350 x 1.325.
		TestEqual(TEXT("Barbed Wire at power 6.5: x1.65 damage"), GetBarbedWire()->GetDamageMultiplier(), 1.65f, 0.0001f);
		TestEqual(TEXT("Barbed Wire at power 6.5: radius 463.75"), GetBarbedWire()->GetRadius(), 463.75f, 0.01f);
	});

	// A fresh run's starting values, then every upgrade at every rarity (whole units skip Rare), level-ups, a reroll.
	Step([this, S]()
	{
		AGSGameMode* GameMode = GetGameMode();
		GameMode->RestartRunWithSeed(4810);
		GameMode->SetRoundTimerPaused(true);
		S->Base = SnapshotPlayerAttributes();
		S->BaseRerolls = GetPlayerUpgrades()->GetRerollsLeft();
		S->BaseDashCharges = GetDashMaxCharges();
		TestEqual(TEXT("A new run starts with 0 dash charges (the dash is earned, Prompt 61d)"), S->BaseDashCharges, 0);

		UGSUpgradeComponent* Upgrades = GetPlayerUpgrades();
		int32 Granted = 0;
		for (const UGSUpgradeData* Upgrade : GameMode->GetUpgradePool()->Upgrades)
		{
			for (const EGSUpgradeRarity Rarity : UGSUpgradePool::GetAllRarities())
			{
				if (Upgrade->bWholeUnits && Rarity == EGSUpgradeRarity::Rare)
				{
					continue;
				}
				Granted += Upgrades->GrantUpgrade(Upgrade, Rarity, TEXT("Test")) ? 1 : 0;
			}
		}
		AddInfo(FString::Printf(TEXT("%d picks granted across %d upgrades"), Granted, GameMode->GetUpgradePool()->Upgrades.Num()));
		AGSPlayerState* PS = GetPC()->GetPlayerState<AGSPlayerState>();
		GameMode->AwardXP(PS, static_cast<float>(GameMode->GetXPCurve()->GetTotalXPToReachLevel(4)), false);
		TestTrue(TEXT("A reroll used"), GameMode->RerollUpgradeOffer(PS));
		PickAllUpgradeOffers();
		TestTrue(TEXT("Damage raised"), GetAttr(UGSAttributeSet::GetDamageAttribute()) > S->Base[TEXT("Damage")]);
		TestTrue(TEXT("Air jumps"), GetAttr(UGSAttributeSet::GetExtraJumpsAttribute()) > 0.f);
		TestTrue(TEXT("MaxHealth raised by the level-ups"), GetAttr(UGSAttributeSet::GetMaxHealthAttribute()) > S->Base[TEXT("MaxHealth")]);
	});
	WaitFrames(this, 3);
	Step([this]()
	{
		TestEqual(TEXT("Before the new run: two floating guns"), GetPlayer()->GetFloatingGuns()->GetGuns().Num(), 2);
		TestTrue(TEXT("Before the new run: the Barbed Wire ring"), GetBarbedWire()->IsRingShown());
		TestTrue(TEXT("Before the new run: Razor Cards owned"), GetRazorCards()->GetLevel() > 0);
		TestTrue(TEXT("Before the new run: Dynamite owned"), GetDynamite()->GetLevel() > 0);
		TestTrue(TEXT("Before the new run: Lucky Coin owned"), GetLuckyCoin()->GetLevel() > 0);
		TestTrue(TEXT("Before the new run: Molotov owned"), GetMolotov()->GetLevel() > 0);
		TestTrue(TEXT("Before the new run: Tomahawk owned"), GetTomahawk()->GetLevel() > 0);
		TestTrue(TEXT("Before the new run: shields"), GetPC()->GetPlayerState<AGSPlayerState>()->GetShieldComponent()->GetNumShields() > 0);
		GetGameMode()->RestartRunWithSeed(4811);
		GetGameMode()->SetRoundTimerPaused(true);
	});
	WaitFrames(this, 3);
	Step([this, S]()
	{
		// Every attribute back to the fresh run's value.
		const TMap<FString, float> After = SnapshotPlayerAttributes();
		for (const TPair<FString, float>& Entry : S->Base)
		{
			const float* Now = After.Find(Entry.Key);
			TestTrue(FString::Printf(TEXT("New run: %s back to %.3f (now %.3f)"), *Entry.Key, Entry.Value, Now ? *Now : -1.f),
				Now && FMath::IsNearlyEqual(*Now, Entry.Value, 0.001f));
		}
		AGSPlayerState* PS = GetPC()->GetPlayerState<AGSPlayerState>();
		UGSUpgradeComponent* Upgrades = GetPlayerUpgrades();
		TestEqual(TEXT("New run: no picks"), Upgrades->GetTotalPicks(), 0);
		TestFalse(TEXT("New run: no offer"), Upgrades->HasOpenOffer());
		TestEqual(TEXT("New run: rerolls refilled"), Upgrades->GetRerollsLeft(), S->BaseRerolls);
		TestEqual(TEXT("New run: no weapons"), Upgrades->GetOwnedWeapons().Num(), 0);
		TestTrue(TEXT("New run: the first offer's weapon card is pending again"), Upgrades->IsFirstOfferPending());
		TestEqual(TEXT("New run: level 1"), PS->GetProgressionComponent()->GetLevel(), 1);
		TestEqual(TEXT("New run: 0 dash charges"), GetDashMaxCharges(), S->BaseDashCharges);
		TestEqual(TEXT("New run: no shields"), PS->GetShieldComponent()->GetNumShields(), 0);
		TestEqual(TEXT("New run: no floating guns"), GetPlayer()->GetFloatingGuns()->GetGuns().Num(), 0);
		TestFalse(TEXT("New run: no ring"), GetBarbedWire()->IsRingShown());
		TestEqual(TEXT("New run: Razor Cards gone"), GetRazorCards()->GetLevel(), 0);
		TestEqual(TEXT("New run: Dynamite gone"), GetDynamite()->GetLevel(), 0);
		TestEqual(TEXT("New run: Lucky Coin gone"), GetLuckyCoin()->GetLevel(), 0);
		TestEqual(TEXT("New run: Molotov gone"), GetMolotov()->GetLevel(), 0);
		TestEqual(TEXT("New run: Tomahawk gone"), GetTomahawk()->GetLevel(), 0);
		TestEqual(TEXT("New run: nothing thrown is left in play"), GetPIEWorld()->GetSubsystem<UGSThrownSubsystem>()->GetActive().Num(), 0);
		TestEqual(TEXT("New run: no combo"), PS->GetComboComponent()->GetComboCount(), 0);
		TestEqual(TEXT("New run: no Powder Keg blasts"), GetGameMode()->GetPowderKegBlasts(), 0);
		TestEqual(TEXT("New run: no damage dealt"), GetGameState()->GetRunStats()->GetDamageDealt(), 0.f);
		const UGSHUDWidget* HUD = GetHUD();
		TestTrue(TEXT("New run: HUD weapon slots empty"), HUD && !HUD->GetWeaponInSlot(0) && !HUD->GetWeaponInSlot(1) && !HUD->GetWeaponInSlot(2));
		TestEqual(TEXT("New run: no upgrade icons"), HUD ? HUD->GetUpgradeIconCount() : -1, 0);
		GetGameMode()->SetHealthOrbDropChanceOverride(-1.f);
	});
	EndPIE();
	return true;
}

// MaxWeapons with all three real weapons owned (plus a fourth test weapon in a pool copy), the HUD slots, the auto-pick.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSCheckpointWeaponLimitTest, "BanditBaller.Checkpoint.WeaponLimitAllThree", GSTests::TestFlags)
bool FGSCheckpointWeaponLimitTest::RunTest(const FString& Parameters)
{
	BeginPIE(this);
	TSharedRef<TStrongObjectPtr<UGSUpgradePool>> Pool = MakeShared<TStrongObjectPtr<UGSUpgradePool>>();
	TSharedRef<TStrongObjectPtr<UGSUpgradeData>> Extra = MakeShared<TStrongObjectPtr<UGSUpgradeData>>();

	// The real pool has more weapons than slots: with three owned, no other real weapon is offered (offers and rerolls).
	Step([this]()
	{
		AGSGameMode* GameMode = GetGameMode();
		GameMode->RestartRunWithSeed(4819);
		GameMode->SetRoundTimerPaused(true);
		AGSPlayerState* PS = GetPC()->GetPlayerState<AGSPlayerState>();
		UGSUpgradeComponent* Upgrades = GetPlayerUpgrades();
		const UGSUpgradePool* RealPool = GameMode->GetUpgradePool();
		TArray<const UGSUpgradeData*> Owned, Unowned;
		for (const UGSUpgradeData* Upgrade : RealPool->Upgrades)
		{
			if (Upgrade->Category == EGSUpgradeCategory::Weapon)
			{
				(Owned.Num() < RealPool->MaxWeapons ? Owned : Unowned).Add(Upgrade);
			}
		}
		if (!TestTrue(TEXT("The real pool has more weapons than MaxWeapons"), Unowned.Num() > 0))
		{
			return;
		}
		for (const UGSUpgradeData* Weapon : Owned)
		{
			Upgrades->GrantUpgrade(Weapon, EGSUpgradeRarity::Common, TEXT("Test"));
		}
		TestEqual(TEXT("Real pool: three weapons owned"), Upgrades->GetOwnedWeapons().Num(), RealPool->MaxWeapons);
		bool bUnownedSeen = false;
		int32 OwnedSeen = 0, Rerolls = 0;
		auto Look = [&](const TArray<FGSUpgradeChoice>& Offer)
		{
			for (const FGSUpgradeChoice& Choice : Offer)
			{
				bUnownedSeen |= Unowned.Contains(Choice.Upgrade);
				OwnedSeen += Owned.Contains(Choice.Upgrade) ? 1 : 0;
			}
		};
		for (int32 i = 0; i < 60; ++i)
		{
			GameMode->QueueUpgradeOfferForDebug(PS);
			Look(Upgrades->GetCurrentOffer());
			if (GameMode->RerollUpgradeOffer(PS))
			{
				++Rerolls;
				Look(Upgrades->GetCurrentOffer());
			}
			GameMode->ChooseUpgrade(PS, FirstNonWeaponCard(Upgrades->GetCurrentOffer()));
		}
		AddInfo(FString::Printf(TEXT("Real pool: %d unowned weapon(s); owned weapon cards in 60 offers + %d rerolls: %d"), Unowned.Num(), Rerolls, OwnedSeen));
		TestFalse(TEXT("Real pool, three weapons owned: an unowned weapon is never offered (offers and rerolls)"), bUnownedSeen);
		TestTrue(TEXT("Real pool: the owned weapons are still offered"), OwnedSeen > 0);
		TestEqual(TEXT("Real pool: still three weapons"), Upgrades->GetOwnedWeapons().Num(), RealPool->MaxWeapons);
	});

	Step([this, Pool, Extra]()
	{
		AGSGameMode* GameMode = GetGameMode();
		GameMode->SetRoundTimerPaused(true);
		AGSPlayerState* PS = GetPC()->GetPlayerState<AGSPlayerState>();
		UGSUpgradeComponent* Upgrades = GetPlayerUpgrades();
		Pool->Reset(DuplicateObject<UGSUpgradePool>(GameMode->GetUpgradePool(), GetTransientPackage()));
		Extra->Reset(MakeTestUpgrade(TEXT("TestWeapon_Fourth"), EGSUpgradeCategory::Weapon));
		Pool->Get()->Upgrades.Add(Extra->Get());
		Pool->Get()->MaxWeapons = 3;
		GameMode->SetUpgradePoolOverride(Pool->Get());
		GameMode->RestartRunWithSeed(4820);
		GameMode->SetRoundTimerPaused(true);

		const UGSUpgradeData* Wire = UGSDebugLibrary::FindUpgradeData(TEXT("BarbedWire"));
		const UGSUpgradeData* Cards = UGSDebugLibrary::FindUpgradeData(TEXT("RazorCards"));
		const UGSUpgradeData* Gun = UGSDebugLibrary::FindUpgradeData(TEXT("FloatingGun"));
		for (const TCHAR* Name : { TEXT("BarbedWire"), TEXT("RazorCards"), TEXT("FloatingGun") })
		{
			UGSDebugLibrary::GrantUpgradeTo(GetPC(), Name, 1);
		}
		const UGSHUDWidget* HUD = GetHUD();
		TestTrue(TEXT("HUD slots in pick order: Barbed Wire, Razor Cards, Floating Gun"),
			HUD && HUD->GetWeaponInSlot(0) == Wire && HUD->GetWeaponInSlot(1) == Cards && HUD->GetWeaponInSlot(2) == Gun);
		TestTrue(TEXT("No weapon in the upgrade row"), HUD && !HUD->FindUpgradeIcon(Wire) && !HUD->FindUpgradeIcon(Cards) && !HUD->FindUpgradeIcon(Gun));
		TestFalse(TEXT("Slots full: the fourth weapon can't be offered"), Pool->Get()->CanOfferWeapon(Extra->Get(), [Upgrades](const UGSUpgradeData* U) { return Upgrades->GetStacks(U); }));

		// 60 offers, each rerolled once: the fourth weapon never; the owned ones still.
		bool bFourthSeen = false;
		int32 OwnedSeen = 0;
		auto Look = [&](const TArray<FGSUpgradeChoice>& Offer)
		{
			for (const FGSUpgradeChoice& Choice : Offer)
			{
				bFourthSeen |= Choice.Upgrade == Extra->Get();
				OwnedSeen += (Choice.Upgrade == Wire || Choice.Upgrade == Cards || Choice.Upgrade == Gun) ? 1 : 0;
			}
		};
		for (int32 i = 0; i < 60; ++i)
		{
			GameMode->QueueUpgradeOfferForDebug(PS);
			Look(Upgrades->GetCurrentOffer());
			if (GameMode->RerollUpgradeOffer(PS))
			{
				Look(Upgrades->GetCurrentOffer());
			}
			GameMode->ChooseUpgrade(PS, FirstNonWeaponCard(Upgrades->GetCurrentOffer()));
		}
		AddInfo(FString::Printf(TEXT("Owned weapon cards in 60 offers + rerolls: %d"), OwnedSeen));
		TestFalse(TEXT("Three weapons owned: an unowned weapon is never offered (offers and rerolls)"), bFourthSeen);
		TestTrue(TEXT("The owned weapons are still offered"), OwnedSeen > 0);
		TestEqual(TEXT("Still three weapons"), Upgrades->GetOwnedWeapons().Num(), 3);

		// The debug auto-pick policy (gs.Debug.AutoPickUpgrades).
		const UGSUpgradeData* Damage = UGSDebugLibrary::FindUpgradeData(TEXT("Damage"));
		auto Card = [](const UGSUpgradeData* U, EGSUpgradeRarity R) { FGSUpgradeChoice C; C.Upgrade = const_cast<UGSUpgradeData*>(U); C.Rarity = R; return C; };
		const TArray<FGSUpgradeChoice> WithWeapons = { Card(Damage, EGSUpgradeRarity::Epic), Card(Extra->Get(), EGSUpgradeRarity::Common), Card(Cards, EGSUpgradeRarity::Common) };
		TestEqual(TEXT("Auto-pick, slots full: the owned weapon"), UGSDebugLibrary::ChooseUpgradeForAutoPick(WithWeapons, Upgrades, 3, true), 2);
		TestEqual(TEXT("Auto-pick, a free slot: the new weapon"), UGSDebugLibrary::ChooseUpgradeForAutoPick(WithWeapons, Upgrades, 4, true), 1);
		const TArray<FGSUpgradeChoice> Plain = { Card(Damage, EGSUpgradeRarity::Common), Card(UGSDebugLibrary::FindUpgradeData(TEXT("Leech")), EGSUpgradeRarity::Common) };
		TestEqual(TEXT("Auto-pick, all Common: reroll"), UGSDebugLibrary::ChooseUpgradeForAutoPick(Plain, Upgrades, 3, true), INDEX_NONE);
		TestEqual(TEXT("Auto-pick, all Common, no rerolls: the first"), UGSDebugLibrary::ChooseUpgradeForAutoPick(Plain, Upgrades, 3, false), 0);
		const TArray<FGSUpgradeChoice> Mixed = { Card(Damage, EGSUpgradeRarity::Common), Card(UGSDebugLibrary::FindUpgradeData(TEXT("Leech")), EGSUpgradeRarity::Legendary) };
		TestEqual(TEXT("Auto-pick: the rarest"), UGSDebugLibrary::ChooseUpgradeForAutoPick(Mixed, Upgrades, 3, true), 1);

		// One more slot: now the fourth weapon can be offered.
		Pool->Get()->MaxWeapons = 4;
		bool bOffered = false;
		for (int32 i = 0; i < 80 && !bOffered; ++i)
		{
			GameMode->QueueUpgradeOfferForDebug(PS);
			Look(Upgrades->GetCurrentOffer());
			bOffered = bFourthSeen;
			GameMode->ChooseUpgrade(PS, FirstNonWeaponCard(Upgrades->GetCurrentOffer()));
		}
		TestTrue(TEXT("MaxWeapons 4: the fourth weapon is offered"), bOffered);
		GameMode->SetUpgradePoolOverride(nullptr);
	});
	EndPIE();
	return true;
}

// Powder Keg at 100%: a chain along a line of cops stops after 3 links (Prompt 61g; before that it ran down the whole line);
// the player is never hurt.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSPowderKegChainEndsTest, "BanditBaller.Upgrades.PowderKegChainEnds", GSTests::TestFlags)
bool FGSPowderKegChainEndsTest::RunTest(const FString& Parameters)
{
	BeginPIE(this);
	struct FState
	{
		TArray<TWeakObjectPtr<AGSEnemyCharacter>> Cops;
		int32 BlastsBefore = 0;
		float PlayerHealth = 0.f;
	};
	TSharedRef<FState> S = MakeShared<FState>();
	Step([this, S]()
	{
		SpeedUpWorld(4.f);
		AGSGameMode* GameMode = GetGameMode();
		GameMode->SetRoundTimerPaused(true);
		GameMode->SetHealthOrbDropChanceOverride(0.f);
		FVector Lane, Dir;
		if (!TestTrue(TEXT("A clear lane"), FindClearLane(2600.f, Lane, Dir)))
		{
			return;
		}
		GetPlayer()->TeleportTo(Lane, Dir.Rotation());
		// Exactly 100% (one stack on a 100%-per-stack copy): every kill explodes and no blast is double size, so the chain's
		// length is exact (34 stacks = 102% would give a 2% double-size blast that can reach two cops at once).
		UGSCombatSettings* Sure = DuplicateObject<UGSCombatSettings>(GameMode->GetCombatSettings(), GetTransientPackage());
		Sure->ChancePerStack = 1.f;
		GameMode->SetCombatSettingsOverride(Sure);
		UGSDebugLibrary::GrantUpgradeTo(GetPC(), TEXT("PowderKeg"), 1);
		const FVector Ground(Lane.X, Lane.Y, 0.f);
		for (int32 Index = 0; Index < 8; ++Index)
		{
			// 2.5 m apart: each blast (3 m) reaches the next cop only (6 m when one is double size).
			AGSEnemyCharacter* Cop = SpawnFrozenCop(Ground + Dir * (600.f + 250.f * Index));
			if (Cop)
			{
				Cop->GetAbilitySystemComponent()->SetNumericAttributeBase(UGSAttributeSet::GetHealthAttribute(), 10.f);
			}
			S->Cops.Add(Cop);
		}
		S->BlastsBefore = GameMode->GetPowderKegBlasts();
		S->PlayerHealth = GetHealth(GetPlayerASC());
	});
	WaitFrames(this, 2);
	Step([S]()
	{
		if (S->Cops.Num() > 0 && S->Cops[0].IsValid())
		{
			ApplyDamage(S->Cops[0]->GetAbilitySystemComponent(), 1000.f, GetPlayerASC());
		}
	});
	WaitUntil(this, TEXT("the chain to run down the line and end"), [S]()
	{
		int32 Dead = 0;
		for (const TWeakObjectPtr<AGSEnemyCharacter>& Cop : S->Cops)
		{
			Dead += (!Cop.IsValid() || Cop->GetHealthComponent()->IsDead()) ? 1 : 0;
		}
		return Dead >= 4 && GetGameMode()->GetPendingPowderKegs() == 0;
	}, 10.0);
	WaitWorldSeconds(this, 1.0);
	Step([this, S]()
	{
		int32 Dead = 0;
		for (const TWeakObjectPtr<AGSEnemyCharacter>& Cop : S->Cops)
		{
			Dead += (!Cop.IsValid() || Cop->GetHealthComponent()->IsDead()) ? 1 : 0;
		}
		TestEqual(TEXT("The chain killed the first cop and the next three (3 links), not the rest of the line"), Dead, 4);
		TestEqual(TEXT("3 blasts: the chain stops after 3 links"), GetGameMode()->GetPowderKegBlasts() - S->BlastsBefore, 3);
		TestTrue(TEXT("The 5th cop is alive"), S->Cops.IsValidIndex(4) && S->Cops[4].IsValid() && !S->Cops[4]->GetHealthComponent()->IsDead());
		TestEqual(TEXT("The chain ended: nothing pending"), GetGameMode()->GetPendingPowderKegs(), 0);
		TestEqual(TEXT("The blasts never hurt the player (no god mode)"), GetHealth(GetPlayerASC()), S->PlayerHealth, 0.01f);
		TestTrue(TEXT("Run stats: Powder Keg damage recorded"), GetGameState()->GetRunStats()->GetDamageDealtBy(EGSDamageSource::PowderKeg) > 0.f);
		GetGameMode()->SetHealthOrbDropChanceOverride(-1.f);
		GetGameMode()->SetCombatSettingsOverride(nullptr);
		RestoreWorldSpeed();
	});
	EndPIE();
	return true;
}

// Health orbs from every kind of player kill at the same chance: the player's own kills, each weapon, Powder Keg.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSHealthOrbsAllSourcesTest, "BanditBaller.Economy.HealthOrbsAllSources", GSTests::TestFlags)
bool FGSHealthOrbsAllSourcesTest::RunTest(const FString& Parameters)
{
	BeginPIE(this);
	struct FState
	{
		FVector Spot = FVector::ZeroVector;
		FVector Ground = FVector::ZeroVector;
		FVector Dir = FVector::ForwardVector;
		FVector Side = FVector::RightVector;
		TArray<TWeakObjectPtr<AGSEnemyCharacter>> Cops;
		int32 Seed = 4830;
	};
	TSharedRef<FState> S = MakeShared<FState>();
	Step([this, S]()
	{
		SpeedUpWorld(4.f);
		GetGameMode()->SetRoundTimerPaused(true);
		FVector Lane;
		if (!TestTrue(TEXT("A clear lane"), FindClearLane(2600.f, Lane, S->Dir)))
		{
			return;
		}
		S->Side = FVector(-S->Dir.Y, S->Dir.X, 0.f);
		S->Spot = Lane + S->Dir * 1300.f + S->Side * 200.f;
		S->Ground = FVector(S->Spot.X, S->Spot.Y, 0.f);
	});

	enum class ESource : uint8 { Own, FloatingGun, RazorCards, BarbedWire, PowderKeg };
	const ESource Sources[] = { ESource::Own, ESource::FloatingGun, ESource::RazorCards, ESource::BarbedWire, ESource::PowderKeg };
	const TCHAR* SourceNames[] = { TEXT("own kill"), TEXT("Floating Gun"), TEXT("Razor Cards"), TEXT("Barbed Wire"), TEXT("Powder Keg") };
	const EGSDamageSource StatSources[] = { EGSDamageSource::Other, EGSDamageSource::FloatingGun, EGSDamageSource::RazorCards, EGSDamageSource::BarbedWire, EGSDamageSource::PowderKeg };
	for (const float Chance : { 1.f, 0.f })
	{
		for (int32 SourceIndex = 0; SourceIndex < 5; ++SourceIndex)
		{
			const ESource Source = Sources[SourceIndex];
			Step([S, Source, Chance]()
			{
				// A fresh run: nothing owned, run stats at 0.
				AGSGameMode* GameMode = GetGameMode();
				GameMode->RestartRunWithSeed(S->Seed++);
				GameMode->SetRoundTimerPaused(true);
				GameMode->SetHealthOrbDropChanceOverride(Chance);
				UGSDebugLibrary::SetGodMode(GetPC(), true);
				RemoveAllEnemies(GetPIEWorld());
				GetPlayer()->TeleportTo(S->Spot, S->Dir.Rotation());
				S->Cops.Reset();
				const FVector Near = S->Ground - S->Side * 200.f; // inside the ring, in range of everything
				switch (Source)
				{
				case ESource::FloatingGun: UGSDebugLibrary::GrantUpgradeTo(GetPC(), TEXT("FloatingGun"), 1); break;
				case ESource::RazorCards: UGSDebugLibrary::GrantUpgradeTo(GetPC(), TEXT("RazorCards"), 1); break;
				case ESource::BarbedWire: UGSDebugLibrary::GrantUpgradeTo(GetPC(), TEXT("BarbedWire"), 1); break;
				case ESource::PowderKeg: UGSDebugLibrary::GrantUpgradeTo(GetPC(), TEXT("PowderKeg"), 34); break;
				default: break;
				}
				S->Cops.Add(SpawnFrozenCop(Near));
				if (Source == ESource::PowderKeg)
				{
					S->Cops.Add(SpawnFrozenCop(Near + S->Dir * 150.f)); // the blast's victim
				}
				for (const TWeakObjectPtr<AGSEnemyCharacter>& Cop : S->Cops)
				{
					if (Cop.IsValid())
					{
						Cop->GetAbilitySystemComponent()->SetNumericAttributeBase(UGSAttributeSet::GetHealthAttribute(), 3.f);
					}
				}
				if ((Source == ESource::Own || Source == ESource::PowderKeg) && S->Cops[0].IsValid())
				{
					ApplyDamage(S->Cops[0]->GetAbilitySystemComponent(), 100.f, GetPlayerASC()); // the player's own kill
				}
			});
			WaitUntil(this, FString::Printf(TEXT("%s kills (chance %.0f)"), SourceNames[SourceIndex], Chance), [S]()
			{
				for (const TWeakObjectPtr<AGSEnemyCharacter>& Cop : S->Cops)
				{
					if (Cop.IsValid() && !Cop->GetHealthComponent()->IsDead())
					{
						return false;
					}
				}
				return GetGameMode()->GetPendingPowderKegs() == 0;
			}, 15.0);
			Step([this, S, SourceIndex, Chance, SourceNames, StatSources]()
			{
				const UGSRunStats* Stats = GetGameState()->GetRunStats();
				const int32 Kills = Stats->GetTotalKills();
				const FString What = FString::Printf(TEXT("%s, chance %.0f"), SourceNames[SourceIndex], Chance);
				TestEqual(What + TEXT(": kills"), Kills, S->Cops.Num());
				TestEqual(What + TEXT(": health orbs dropped"), Stats->GetHealthOrbsDropped(), Chance >= 1.f ? Kills : 0);
				TestTrue(What + TEXT(": damage recorded for its source"), Stats->GetDamageDealtBy(StatSources[SourceIndex]) > 0.f);
			});
		}
	}

	// The same chance in bulk: 0.3 for the player's own kills and for one Barbed Wire tick through a crowd.
	TSharedRef<int32> OwnKills = MakeShared<int32>(0), OwnOrbs = MakeShared<int32>(0);
	Step([S, OwnKills, OwnOrbs]()
	{
		AGSGameMode* GameMode = GetGameMode();
		GameMode->RestartRunWithSeed(4850);
		GameMode->SetRoundTimerPaused(true);
		GameMode->SetHealthOrbDropChanceOverride(0.3f);
		RemoveAllEnemies(GetPIEWorld());
		GetPlayer()->TeleportTo(S->Spot, S->Dir.Rotation());
		for (int32 Index = 0; Index < 60; ++Index)
		{
			if (AGSEnemyCharacter* Cop = SpawnFrozenCop(S->Ground + S->Dir * 3000.f + FVector((Index % 10) * 120.f, (Index / 10) * 120.f, 0.f)))
			{
				ApplyDamage(Cop->GetAbilitySystemComponent(), 1000.f, GetPlayerASC());
			}
		}
		*OwnKills = GetGameState()->GetRunStats()->GetTotalKills();
		*OwnOrbs = GetGameState()->GetRunStats()->GetHealthOrbsDropped();
		RemoveAllEnemies(GetPIEWorld());

		// A crowd inside a big ring (5 Legendary picks: radius 5.95 m), weak enough for one tick.
		UGSDebugLibrary::GrantUpgradeTo(GetPC(), TEXT("BarbedWire"), 5, EGSUpgradeRarity::Legendary);
		S->Cops.Reset();
		for (const float Radius : { 150.f, 300.f, 450.f })
		{
			const int32 Count = FMath::FloorToInt(2.f * PI * Radius / 110.f);
			for (int32 Index = 0; Index < Count; ++Index)
			{
				const float Angle = 2.f * PI * Index / Count;
				AGSEnemyCharacter* Cop = SpawnFrozenCop(S->Ground + FVector(Radius * FMath::Cos(Angle), Radius * FMath::Sin(Angle), 0.f));
				if (Cop)
				{
					Cop->GetAbilitySystemComponent()->SetNumericAttributeBase(UGSAttributeSet::GetHealthAttribute(), 3.f);
				}
				S->Cops.Add(Cop);
			}
		}
	});
	WaitWorldSeconds(this, 1.2);
	Step([this, S, OwnKills, OwnOrbs]()
	{
		const UGSRunStats* Stats = GetGameState()->GetRunStats();
		const int32 RingKills = Stats->GetTotalKills() - *OwnKills;
		const int32 RingOrbs = Stats->GetHealthOrbsDropped() - *OwnOrbs;
		const double OwnRate = *OwnKills > 0 ? static_cast<double>(*OwnOrbs) / *OwnKills : 0.0;
		const double RingRate = RingKills > 0 ? static_cast<double>(RingOrbs) / RingKills : 0.0;
		AddInfo(FString::Printf(TEXT("Chance 0.3: own kills %d orbs in %d (%.2f); Barbed Wire %d orbs in %d (%.2f)"), *OwnOrbs, *OwnKills, OwnRate, RingOrbs, RingKills, RingRate));
		TestTrue(TEXT("60 own kills"), *OwnKills == 60);
		TestTrue(TEXT("The ring killed most of the crowd"), RingKills >= S->Cops.Num() * 3 / 4);
		TestTrue(TEXT("Own kills drop at about 0.3"), OwnRate > 0.15 && OwnRate < 0.45);
		TestTrue(TEXT("Ring kills drop at about 0.3"), RingRate > 0.15 && RingRate < 0.45);
		GetGameMode()->SetHealthOrbDropChanceOverride(-1.f);
		RestoreWorldSpeed();
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// Dynamite (Prompt 49): lobs a stick at the biggest group in range; it explodes where it lands
// ---------------------------------------------------------------------------

namespace GSTests
{
	struct FDynamiteState
	{
		FVector PlayerSpot = FVector::ZeroVector;
		FVector Ground = FVector::ZeroVector;
		FVector Dir = FVector::ForwardVector;
		FVector Side = FVector::RightVector;
		TArray<TWeakObjectPtr<AGSEnemyCharacter>> Cops;
		TArray<float> HealthBefore;
		int32 ThrowsBefore = 0;
		int32 BlastsBefore = 0;
		int32 NumbersBefore = 0;
		int32 CritNumbersBefore = 0;
		float SourceDamageBefore = 0.f;
		float PlayerHealthBefore = 0.f;
		float FlownBefore = 0.f;
		double InRangeAt = 0.0;
		bool bScheduleOk = true;
		int32 Frames = 0;
		TWeakObjectPtr<AGSEnemyCharacter> Weak;
		int32 KillsBefore = 0;
		int32 XPOrbsBefore = 0;
		int32 HealthOrbsBefore = 0;
		/** The test's own copy of DA_DynamiteSettings (the GameMode override): a shorter interval, LeadFactor per step. */
		TWeakObjectPtr<UGSDynamiteSettings> TestSettings;
	};

	/**
	 * Speed (Prompt 52b): the weapon tests run on a copy of their settings asset with shorter intervals, set as the
	 * GameMode's override. The asset's own values are still checked first; every fixed wait shrinks by the same factor,
	 * so each wait still covers the same number of intervals.
	 */
	template <typename TSettings>
	TSettings* MakeWeaponSettingsCopy(const TSettings* Asset)
	{
		return Asset ? DuplicateObject<TSettings>(Asset, GetTransientPackage()) : nullptr;
	}

	/** Dynamite throws every 1 s in the test instead of 4 s. */
	constexpr float DynamiteTestInterval = 1.f;
	constexpr double DynamiteTimeScale = DynamiteTestInterval / 4.0;

	/** The lead runs: a cop running straight down the lane at this steady speed (0.6 s of flight = 4.8 m). */
	constexpr float LeadRunnerSpeed = 800.f;

	/** A tough cop with AI off and movement on, at Location, facing along the lane, with MaxWalkSpeed LeadRunnerSpeed. */
	AGSEnemyCharacter* SpawnLeadRunner(const FVector& Location, const FVector& Dir)
	{
		AGSEnemyCharacter* Runner = SpawnFrozenCop(Location, Location + Dir * 3000.f);
		if (Runner)
		{
			Runner->GetAbilitySystemComponent()->SetNumericAttributeBase(UGSAttributeSet::GetMaxHealthAttribute(), 100000.f);
			Runner->GetAbilitySystemComponent()->SetNumericAttributeBase(UGSAttributeSet::GetHealthAttribute(), 100000.f);
			Runner->GetCharacterMovement()->MaxWalkSpeed = LeadRunnerSpeed;
		}
		return Runner;
	}

	UGSThrownSubsystem* GetThrown()
	{
		return GetPIEWorld() ? GetPIEWorld()->GetSubsystem<UGSThrownSubsystem>() : nullptr;
	}

	int32 NumSticksInFlight()
	{
		const UGSThrownSubsystem* Thrown = GetThrown();
		return Thrown ? Thrown->GetNumActive(AGSLobbedThrow::StaticClass()) : 0;
	}

	const AGSLobbedThrow* FindStickInFlight()
	{
		const UGSThrownSubsystem* Thrown = GetThrown();
		for (const AGSThrownActor* Actor : Thrown ? Thrown->GetActive() : TArray<TObjectPtr<AGSThrownActor>>())
		{
			if (const AGSLobbedThrow* Stick = Cast<AGSLobbedThrow>(Actor))
			{
				return Stick;
			}
		}
		return nullptr;
	}

	/** Every throw of the current run of throws is on its exact schedule (1 + floor(elapsed / interval) throws by now). */
	bool DynamiteOnSchedule()
	{
		const UGSDynamiteComponent* Dynamite = GetDynamite();
		if (!Dynamite || Dynamite->GetBurstShots() == 0)
		{
			return true;
		}
		const double Elapsed = GetPIEWorld()->GetTimeSeconds() - Dynamite->GetBurstStartTime();
		return Dynamite->GetBurstShots() == 1 + FMath::FloorToInt(Elapsed / Dynamite->GetThrowInterval() + 1e-6);
	}

	void RecordDynamite(FDynamiteState& S)
	{
		S.HealthBefore.Reset();
		for (const TWeakObjectPtr<AGSEnemyCharacter>& Cop : S.Cops)
		{
			S.HealthBefore.Add(Cop.IsValid() ? GetHealth(Cop->GetAbilitySystemComponent()) : 0.f);
		}
		S.ThrowsBefore = GetDynamite()->GetThrows();
		S.BlastsBefore = GetDynamite()->GetBlasts();
		const UGSHUDWidget* HUD = GetHUD();
		S.NumbersBefore = HUD ? HUD->GetDamageNumbersAdded() : 0;
		S.CritNumbersBefore = HUD ? HUD->GetCriticalDamageNumbersAdded() : 0;
		S.SourceDamageBefore = GetGameState()->GetRunStats()->GetDamageDealtBy(EGSDamageSource::Dynamite);
		S.PlayerHealthBefore = GetHealth(GetPlayerASC());
	}

	float DynamiteLost(const FDynamiteState& S, int32 Index)
	{
		const TWeakObjectPtr<AGSEnemyCharacter>& Cop = S.Cops[Index];
		return Cop.IsValid() ? S.HealthBefore[Index] - GetHealth(Cop->GetAbilitySystemComponent()) : -1.f;
	}

	/** Enqueue: wait until no stick is in the air (so the next blasts all come from throws made after a change). */
	void WaitNoStickInFlight(FAutomationTestBase* Test)
	{
		WaitUntil(Test, TEXT("no stick in the air"), []() { return NumSticksInFlight() == 0; }, 10.0);
	}

	/** Enqueue: wait for Count more blasts after the last RecordDynamite. */
	void WaitBlasts(FAutomationTestBase* Test, TSharedRef<FDynamiteState> S, int32 Count, bool bCheckSchedule = false)
	{
		WaitUntil(Test, FString::Printf(TEXT("%d blast(s)"), Count), [S, Count, bCheckSchedule]()
		{
			if (bCheckSchedule)
			{
				S->bScheduleOk &= DynamiteOnSchedule();
				++S->Frames;
			}
			return GetDynamite()->GetBlasts() >= S->BlastsBefore + Count;
		}, 30.0);
	}

	/**
	 * Enqueue one lead run: the player in a safe zone (no throws) while a cop 2 m ahead speeds up to a steady
	 * LeadRunnerSpeed straight down the lane; then the safe zone goes, one stick is thrown at it with LeadFactor, and the
	 * blast is checked against where the runner is when the stick lands.
	 */
	void EnqueueDynamiteLeadRun(FAutomationTestBase* Test, TSharedRef<FDynamiteState> S, float LeadFactor)
	{
		Step([S, LeadFactor]()
		{
			GetPlayerASC()->AddLooseGameplayTag(GSGameplayTags::State_SafeZone);
			RemoveAllEnemies(GetPIEWorld());
			S->Cops.Reset();
			if (S->TestSettings.IsValid())
			{
				S->TestSettings->LeadFactor = LeadFactor;
			}
		});
		WaitNoStickInFlight(Test);
		Step([S]() { S->Cops.Add(SpawnLeadRunner(S->Ground + S->Dir * 200.f, S->Dir)); });
		WaitUntil(Test, TEXT("the runner at a steady speed"), [S]()
		{
			AGSEnemyCharacter* Runner = S->Cops.Num() > 0 ? S->Cops[0].Get() : nullptr;
			if (!Runner)
			{
				return true;
			}
			Runner->AddMovementInput(S->Dir, 1.f);
			return Runner->GetVelocity().Size2D() >= LeadRunnerSpeed * 0.99f;
		}, 10.0);
		Step([S]()
		{
			RecordDynamite(*S);
			GetPlayerASC()->RemoveLooseGameplayTag(GSGameplayTags::State_SafeZone);
		});
		WaitUntil(Test, TEXT("the blast at the runner"), [S]()
		{
			if (AGSEnemyCharacter* Runner = S->Cops.Num() > 0 ? S->Cops[0].Get() : nullptr)
			{
				Runner->AddMovementInput(S->Dir, 1.f);
			}
			return GetDynamite()->GetBlasts() > S->BlastsBefore;
		}, 10.0);
		Step([Test, S, LeadFactor]()
		{
			UGSDynamiteComponent* Dynamite = GetDynamite();
			const AGSEnemyCharacter* Runner = S->Cops.Num() > 0 ? S->Cops[0].Get() : nullptr;
			if (!Test->TestNotNull(TEXT("Lead: the runner"), Runner))
			{
				return;
			}
			const FString Tag = FString::Printf(TEXT("LeadFactor %.0f"), LeadFactor);
			const float Away = FVector::Dist(Runner->GetActorLocation(), Dynamite->GetLastBlastCenter());
			Test->AddInfo(FString::Printf(TEXT("%s: runner at %.0f cm/s, %.0f cm from the blast center when it went off (radius %.0f); the landing %.0f cm %s the runner"),
				*Tag, Runner->GetVelocity().Size2D(), Away, Dynamite->GetLastBlastRadius(), FVector::Dist2D(Dynamite->GetLastLanding(), Runner->GetActorLocation()),
				FVector::DotProduct(Dynamite->GetLastLanding() - Runner->GetActorLocation(), S->Dir) < 0.f ? TEXT("behind") : TEXT("in front of")));
			Test->TestEqual(Tag + TEXT(": one throw"), Dynamite->GetThrows(), S->ThrowsBefore + 1);
			Test->TestEqual(Tag + TEXT(": thrown at the runner"), Dynamite->GetLastTarget(), S->Cops[0].Get());
			Test->TestTrue(Tag + (LeadFactor > 0.f ? TEXT(": the landing was led") : TEXT(": the landing was not led")), Dynamite->WasLastThrowLed() == (LeadFactor > 0.f));
			const float Feet = Runner->GetActorLocation().Z - Runner->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
			Test->TestTrue(Tag + TEXT(": the stick landed on the ground"), FMath::Abs(Dynamite->GetLastLanding().Z - Feet) < 5.f);
			if (LeadFactor > 0.f)
			{
				Test->TestTrue(Tag + TEXT(": the moving runner is inside the blast"), Away <= Dynamite->GetLastBlastRadius());
				Test->TestTrue(Tag + TEXT(": counted as a target hit"), Dynamite->DidLastBlastHitTarget());
				Test->TestEqual(Tag + TEXT(": the runner takes the blast"), DynamiteLost(*S, 0), 40.f, 0.01f);
			}
			else
			{
				Test->TestTrue(Tag + TEXT(": the moving runner is outside the blast"), Away > Dynamite->GetLastBlastRadius());
				Test->TestFalse(Tag + TEXT(": counted as a miss"), Dynamite->DidLastBlastHitTarget());
				Test->TestEqual(Tag + TEXT(": the runner takes nothing"), DynamiteLost(*S, 0), 0.f, 0.01f);
			}
		});
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSDynamiteTest, "BanditBaller.Upgrades.Dynamite", GSTests::TestFlags)
bool FGSDynamiteTest::RunTest(const FString& Parameters)
{
	BeginPIE(this);
	TSharedRef<FDynamiteState> S = MakeShared<FDynamiteState>();

	// Data, a clear lane, the player near its start. Game time x4.
	Step([this, S]()
	{
		SpeedUpWorld(4.f);
		AGSGameMode* GameMode = GetGameMode();
		GameMode->SetRoundTimerPaused(true);
		GameMode->SetHealthOrbDropChanceOverride(0.f);
		UGSDebugLibrary::SetGodMode(GetPC(), true);

		const UGSDynamiteSettings* Settings = GameMode->GetDynamiteSettings();
		const UGSUpgradeData* Upgrade = UGSDebugLibrary::FindUpgradeData(TEXT("Dynamite"));
		if (!TestNotNull(TEXT("DA_DynamiteSettings on BP_GSGameMode"), Settings) || !TestNotNull(TEXT("DA_Upgrade_Dynamite"), Upgrade)
			|| !TestNotNull(TEXT("Dynamite component on the character"), GetDynamite()))
		{
			return;
		}
		TestEqual(TEXT("40 damage"), Settings->Damage, 40.f);
		TestEqual(TEXT("3 m blast radius"), Settings->BlastRadius, 300.f);
		TestEqual(TEXT("A throw every 4 s"), Settings->ThrowInterval, 4.f);
		TestEqual(TEXT("20 m range"), Settings->Range, 2000.f);
		TestEqual(TEXT("0.6 s flight"), Settings->FlightTime, 0.6f);
		TestEqual(TEXT("+10% damage per power"), Settings->DamageBonusPerPower, 0.1f);
		TestEqual(TEXT("+5% blast radius per power"), Settings->RadiusBonusPerPower, 0.05f);
		TestNotNull(TEXT("Damage effect (GE_Damage)"), Settings->DamageEffect.Get());
		TestTrue(TEXT("Stick mesh and material"), Settings->StickMesh && Settings->StickMaterial);
		TestNotNull(TEXT("An explosion effect"), Settings->BlastEffect.Get());
		TestTrue(TEXT("Category Weapon"), Upgrade->Category == EGSUpgradeCategory::Weapon);
		TestEqual(TEXT("The first pick gives the weapon"), Upgrade->WeaponGivingPicks, 1);
		TestTrue(TEXT("Effect GE_Upgrade_Dynamite"), Upgrade->Effect && Upgrade->Effect->IsChildOf(UGSUpgradeEffect_Dynamite::StaticClass()));
		TestTrue(TEXT("In DA_UpgradePool"), GameMode->GetUpgradePool() && GameMode->GetUpgradePool()->Upgrades.Contains(Upgrade));
		TestEqual(TEXT("Card text, none owned"), Upgrade->GetFormattedDescription(0).ToString(), FString(TEXT("New weapon: lobs dynamite at the biggest group of enemies nearby.")));
		TestEqual(TEXT("Card text, owned"), Upgrade->GetFormattedDescription(1).ToString(), FString(TEXT("Makes Dynamite stronger and its blast bigger.")));
		TestEqual(TEXT("Card line of a later Common pick"), Upgrade->FormatValueText(GameMode->GetUpgradePool()->GetPickValue(Upgrade, EGSUpgradeRarity::Common, 1)).ToString(),
			FString(TEXT("+10% Dynamite damage, +5% blast size")));
		TestEqual(TEXT("Card line of a Rare later pick (halves)"), Upgrade->FormatValueText(1.5f).ToString(), FString(TEXT("+15% Dynamite damage, +7.5% blast size")));
		TestEqual(TEXT("The card's +10% damage matches the settings"), Upgrade->GetDisplayScale() / 100.f, Settings->DamageBonusPerPower, 0.0001f);
		TestEqual(TEXT("The card's +5% blast size matches the settings"), Upgrade->SecondaryDisplayScale / 100.f, Settings->RadiusBonusPerPower, 0.0001f);
		TestEqual(TEXT("LeadFactor 1: it aims where the target will be"), Settings->LeadFactor, 1.f);

		// From here on the test runs on a copy with a 1 s interval (the asset's 4 s is checked above).
		UGSDynamiteSettings* Copy = MakeWeaponSettingsCopy(Settings);
		if (!TestNotNull(TEXT("A test copy of DA_DynamiteSettings"), Copy))
		{
			return;
		}
		Copy->ThrowInterval = DynamiteTestInterval;
		GameMode->SetDynamiteSettingsOverride(Copy);
		S->TestSettings = Copy;
		TestEqual(TEXT("The test copy is in use"), GetDynamite()->GetThrowInterval(), static_cast<double>(DynamiteTestInterval), 1e-6);

		FVector Lane;
		if (!TestTrue(TEXT("A clear lane in the town"), FindClearLane(2600.f, Lane, S->Dir)))
		{
			return;
		}
		S->Side = FVector(-S->Dir.Y, S->Dir.X, 0.f);
		S->PlayerSpot = Lane + S->Dir * 400.f;
		S->Ground = FVector(S->PlayerSpot.X, S->PlayerSpot.Y, 0.f);
		GetPlayer()->TeleportTo(S->PlayerSpot, S->Dir.Rotation());
		RemoveAllEnemies(GetPIEWorld());
	});
	WaitFrames(this, 3);

	// Granted, but the only cop is 21.5 m away: nothing is thrown and nothing is banked.
	Step([this, S]()
	{
		TestEqual(TEXT("gs.Upgrade.Grant Dynamite"), UGSDebugLibrary::GrantUpgradeTo(GetPC(), TEXT("Dynamite"), 1), 1);
		UGSDynamiteComponent* Dynamite = GetDynamite();
		TestEqual(TEXT("Owned: level 1"), Dynamite->GetLevel(), 1);
		TestEqual(TEXT("A Common first pick: power 0"), Dynamite->GetPower(), 0.f);
		TestEqual(TEXT("Blast radius 300"), Dynamite->GetBlastRadius(), 300.f, 0.01f);
		TestEqual(TEXT("40 per blast"), Dynamite->GetBlastDamage(), 40.f, 0.0001f);
		S->Cops.Reset();
		S->Cops.Add(SpawnToughCop(S->Ground + S->Dir * 2150.f));
		RecordDynamite(*S);
	});
	WaitWorldSeconds(this, 9.0 * DynamiteTimeScale); // 2.25 throw intervals
	Step([this, S]()
	{
		UGSDynamiteComponent* Dynamite = GetDynamite();
		TestTrue(TEXT("It could throw (owned, alive, no safe zone)"), Dynamite->CanThrow());
		TestNull(TEXT("No target out of range"), Dynamite->FindTarget());
		TestEqual(TEXT("Out of range: no throws in 2.25 intervals"), Dynamite->GetThrows(), S->ThrowsBefore);
		// The cop walks into range: the first throw comes at once (nothing banked, nothing owed).
		AGSEnemyCharacter* Cop = S->Cops[0].Get();
		if (TestNotNull(TEXT("Cop"), Cop))
		{
			const FVector At = S->Ground + S->Dir * 1000.f;
			Cop->SetActorLocation(FVector(At.X, At.Y, Cop->GetActorLocation().Z), false, nullptr, ETeleportType::TeleportPhysics);
		}
		S->InRangeAt = GetPIEWorld()->GetTimeSeconds();
	});
	WaitUntil(this, TEXT("the first throw"), [S]() { return GetDynamite()->GetThrows() > S->ThrowsBefore; }, 10.0);
	Step([this, S]()
	{
		UGSDynamiteComponent* Dynamite = GetDynamite();
		TestEqual(TEXT("One throw (nothing banked)"), Dynamite->GetThrows(), S->ThrowsBefore + 1);
		const double Delay = Dynamite->GetBurstStartTime() - S->InRangeAt;
		AddInfo(FString::Printf(TEXT("First throw %.3f s after the cop came into range"), Delay));
		TestTrue(TEXT("The first throw comes at once"), Delay >= -0.001 && Delay < 0.25);
		TestTrue(TEXT("A stick is in the air"), NumSticksInFlight() == 1);
		TestEqual(TEXT("It was thrown at the cop"), Dynamite->GetLastTarget(), S->Cops[0].Get());

		// Targeting: a lone cop 5 m out and a group of three 14 m out: the group, its nearest member.
		RemoveAllEnemies(GetPIEWorld());
		S->Cops.Reset();
		S->Cops.Add(SpawnToughCop(S->Ground + S->Dir * 500.f));                     // [0] alone
		S->Cops.Add(SpawnToughCop(S->Ground + S->Dir * 1400.f));                    // [1] group, nearest
		S->Cops.Add(SpawnToughCop(S->Ground + S->Dir * 1400.f + S->Side * 120.f));  // [2] group
		S->Cops.Add(SpawnToughCop(S->Ground + S->Dir * 1400.f - S->Side * 120.f));  // [3] group
	});
	WaitFrames(this, 2);
	Step([this, S]()
	{
		UGSDynamiteComponent* Dynamite = GetDynamite();
		TestEqual(TEXT("The lone cop has no neighbours"), Dynamite->CountNeighbours(S->Cops[0].Get()), 0);
		TestEqual(TEXT("Each in the group has two"), Dynamite->CountNeighbours(S->Cops[1].Get()), 2);
		TestEqual(TEXT("It picks the group's nearest member over the nearer lone cop"), Dynamite->FindTarget(), S->Cops[1].Get());

		// A tie (two lone cops): the nearest.
		RemoveAllEnemies(GetPIEWorld());
		S->Cops.Reset();
		S->Cops.Add(SpawnToughCop(S->Ground + S->Dir * 1100.f));
		S->Cops.Add(SpawnToughCop(S->Ground + S->Dir * 600.f));
	});
	WaitFrames(this, 2);
	Step([this, S]()
	{
		TestEqual(TEXT("A tie goes to the nearest"), GetDynamite()->FindTarget(), S->Cops[1].Get());

		// Damage per second at power 0: one cop, then a group of five.
		RemoveAllEnemies(GetPIEWorld());
		S->Cops.Reset();
		S->Cops.Add(SpawnToughCop(S->Ground + S->Dir * 300.f));
	});
	WaitNoStickInFlight(this);
	Step([S]() { RecordDynamite(*S); });
	WaitBlasts(this, S, 3);
	Step([this, S]()
	{
		const int32 Blasts = GetDynamite()->GetBlasts() - S->BlastsBefore;
		const float Lost = DynamiteLost(*S, 0);
		TestEqual(TEXT("One cop: 40 per blast"), Lost, 40.f * Blasts, 0.01f);
		// DPS at the asset's interval (4 s); the damage per blast is the same in the test copy.
		const double AssetInterval = DynamiteTestInterval / DynamiteTimeScale;
		AddInfo(FString::Printf(TEXT("DPS vs one enemy: %.1f (%.0f in %d blasts, one every %.1f s)"), Lost / (Blasts * AssetInterval), Lost, Blasts, AssetInterval));
		RemoveAllEnemies(GetPIEWorld());
		S->Cops.Reset();
		const FVector Center = S->Ground + S->Dir * 700.f;
		for (const FVector& Offset : { FVector::ZeroVector, S->Dir * 120.f, S->Dir * -120.f, S->Side * 120.f, S->Side * -120.f })
		{
			S->Cops.Add(SpawnToughCop(Center + Offset));
		}
	});
	WaitNoStickInFlight(this);
	Step([S]() { RecordDynamite(*S); });
	WaitBlasts(this, S, 3);
	Step([this, S]()
	{
		const int32 Blasts = GetDynamite()->GetBlasts() - S->BlastsBefore;
		float Lost = 0.f;
		for (int32 Index = 0; Index < S->Cops.Num(); ++Index)
		{
			TestEqual(FString::Printf(TEXT("Group of five: cop %d takes 40 per blast"), Index), DynamiteLost(*S, Index), 40.f * Blasts, 0.01f);
			Lost += DynamiteLost(*S, Index);
		}
		TestEqual(TEXT("Group of five: every blast hits all five"), GetDynamite()->GetLastBlastHits(), 5);
		AddInfo(FString::Printf(TEXT("DPS vs a group of five: %.1f (%.0f in %d blasts)"), Lost / (Blasts * (DynamiteTestInterval / DynamiteTimeScale)), Lost, Blasts));

		// The blast: T 2 m in front of the player, A 2.5 m beside it (inside), B 3.4 m further on (outside at 3 m).
		// The player (god mode off) is 2 m from the blast center.
		RemoveAllEnemies(GetPIEWorld());
		S->Cops.Reset();
		const FVector T = S->Ground + S->Dir * 200.f;
		S->Cops.Add(SpawnToughCop(T));                       // [0] T, the target
		S->Cops.Add(SpawnToughCop(T + S->Side * 250.f));     // [1] A
		S->Cops.Add(SpawnToughCop(T + S->Dir * 340.f));      // [2] B
		UGSDebugLibrary::SetGodMode(GetPC(), false);
	});
	WaitNoStickInFlight(this);
	Step([S]()
	{
		RecordDynamite(*S);
		S->bScheduleOk = true;
		S->Frames = 0;
	});
	WaitBlasts(this, S, 2, true);
	Step([this, S]()
	{
		UGSDynamiteComponent* Dynamite = GetDynamite();
		const int32 Blasts = Dynamite->GetBlasts() - S->BlastsBefore;
		TestTrue(FString::Printf(TEXT("Every frame on the exact schedule (the test's %.0f s interval; %d frames)"), Dynamite->GetThrowInterval(), S->Frames), S->bScheduleOk);
		TestEqual(TEXT("Target T"), Dynamite->GetLastTarget(), S->Cops[0].Get());
		const AGSEnemyCharacter* T = S->Cops[0].Get();
		if (T)
		{
			// LeadFactor 1 (the default) with a standing target: exactly the old landing point.
			TestEqual(TEXT("LeadFactor 1 in this part"), Dynamite->GetSettings()->LeadFactor, 1.f);
			TestFalse(TEXT("A standing target: the landing isn't led"), Dynamite->WasLastThrowLed());
			TestTrue(TEXT("The blast is centered on where T stood"), Dynamite->GetLastBlastCenter().Equals(T->GetActorLocation(), 1.f));
			const float Feet = T->GetActorLocation().Z - T->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
			TestTrue(TEXT("The stick landed at T's feet"), FVector::Dist2D(Dynamite->GetLastLanding(), T->GetActorLocation()) < 1.f
				&& FMath::IsNearlyEqual(Dynamite->GetLastLanding().Z, Feet, 1.f));
			const FGSLobAim Led = AGSLobbedThrow::AimAt(T, 0.6f, 1.f);
			const FGSLobAim Old = AGSLobbedThrow::AimAt(T, 0.6f, 0.f);
			TestTrue(TEXT("A standing target: LeadFactor 1 aims exactly where LeadFactor 0 does"), Led.Landing == Old.Landing && Led.BodyCenter == Old.BodyCenter && !Led.bLed);
		}
		TestEqual(TEXT("Two hit per blast"), Dynamite->GetLastBlastHits(), 2);
		TestEqual(TEXT("T: 40 per blast"), DynamiteLost(*S, 0), 40.f * Blasts, 0.01f);
		TestEqual(TEXT("A (2.5 m): 40 per blast"), DynamiteLost(*S, 1), 40.f * Blasts, 0.01f);
		TestEqual(TEXT("B (3.4 m, outside): nothing"), DynamiteLost(*S, 2), 0.f, 0.01f);
		TestEqual(TEXT("The player 2 m from the blast: unhurt"), GetHealth(GetPlayerASC()), S->PlayerHealthBefore, 0.01f);
		TestEqual(TEXT("A damage number per enemy hit"), GetHUD()->GetDamageNumbersAdded(), S->NumbersBefore + 2 * Blasts);
		TestEqual(TEXT("Run stats count it as Dynamite damage"), GetGameState()->GetRunStats()->GetDamageDealtBy(EGSDamageSource::Dynamite) - S->SourceDamageBefore,
			80.f * Blasts, 0.01f);
		UGSDebugLibrary::SetGodMode(GetPC(), true);

		// The aim on its own (Prompt 52b): a frozen cop given a velocity by hand.
		RemoveAllEnemies(GetPIEWorld());
		S->Cops.Reset();
		AGSEnemyCharacter* Moving = SpawnFrozenCop(S->Ground + S->Dir * 600.f);
		if (!TestNotNull(TEXT("Aim: a cop"), Moving))
		{
			return;
		}
		UCharacterMovementComponent* CMC = Moving->GetCharacterMovement();
		const float HalfHeight = Moving->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		const FVector Feet = Moving->GetActorLocation() - FVector(0.f, 0.f, HalfHeight);
		CMC->Velocity = S->Dir * 800.f + FVector(0.f, 0.f, 300.f);
		const FGSLobAim Full = AGSLobbedThrow::AimAt(Moving, 0.6f, 1.f);
		TestTrue(TEXT("Aim: led"), Full.bLed);
		TestTrue(FString::Printf(TEXT("Aim: 800 cm/s x 0.6 s = 480 cm ahead, flat (%.1f cm)"), FVector::Dist2D(Full.Landing, Feet + S->Dir * 480.f)),
			FVector::Dist2D(Full.Landing, Feet + S->Dir * 480.f) < 1.f);
		TestTrue(TEXT("Aim: on the ground there"), FMath::Abs(Full.Landing.Z - Feet.Z) < 5.f);
		TestTrue(TEXT("Aim: the blast center is the body over the landing"), Full.BodyCenter.Equals(Full.Landing + FVector(0.f, 0.f, HalfHeight), 0.01f));
		const FGSLobAim Half = AGSLobbedThrow::AimAt(Moving, 0.6f, 0.5f);
		TestTrue(TEXT("Aim: LeadFactor 0.5 = 240 cm ahead"), FVector::Dist2D(Half.Landing, Feet + S->Dir * 240.f) < 1.f);
		const FGSLobAim None = AGSLobbedThrow::AimAt(Moving, 0.6f, 0.f);
		TestTrue(TEXT("Aim: LeadFactor 0 = the old landing point"), !None.bLed && None.Landing == Feet && None.BodyCenter == Moving->GetActorLocation());
		CMC->Velocity = FVector(0.f, 0.f, -900.f);
		TestTrue(TEXT("Aim: only vertical speed = no lead"), !AGSLobbedThrow::AimAt(Moving, 0.6f, 1.f).bLed);
		// Off the map: running out over the edge of the town's ground (300 x 300 m, so the edge is at 150 m).
		const FVector EdgeSpot(14900.f, Moving->GetActorLocation().Y, Moving->GetActorLocation().Z);
		Moving->SetActorLocation(EdgeSpot, false, nullptr, ETeleportType::TeleportPhysics);
		CMC->Velocity = FVector(2000.f, 0.f, 0.f); // 12 m out past the edge
		const FGSLobAim Off = AGSLobbedThrow::AimAt(Moving, 0.6f, 1.f);
		TestTrue(TEXT("Aim: no ground ahead (off the map) = where it stands now"), !Off.bLed && Off.BodyCenter == Moving->GetActorLocation()
			&& Off.Landing == Moving->GetActorLocation() - FVector(0.f, 0.f, HalfHeight));
		RemoveAllEnemies(GetPIEWorld());
	});
	// A cop running straight down the lane: inside the blast with LeadFactor 1, outside with 0.
	EnqueueDynamiteLeadRun(this, S, 1.f);
	EnqueueDynamiteLeadRun(this, S, 0.f);
	Step([this, S]()
	{
		if (S->TestSettings.IsValid())
		{
			S->TestSettings->LeadFactor = 1.f;
		}
		// T, A and B again for the power checks.
		RemoveAllEnemies(GetPIEWorld());
		S->Cops.Reset();
		const FVector T = S->Ground + S->Dir * 200.f;
		S->Cops.Add(SpawnToughCop(T));                       // [0] T, the target
		S->Cops.Add(SpawnToughCop(T + S->Side * 250.f));     // [1] A
		S->Cops.Add(SpawnToughCop(T + S->Dir * 340.f));      // [2] B
		UGSDynamiteComponent* Dynamite = GetDynamite();

		// Power 1: +10% damage, +5% radius (315 cm: B is still outside).
		UGSDebugLibrary::GrantUpgradeTo(GetPC(), TEXT("Dynamite"), 1);
		TestEqual(TEXT("Power 1"), Dynamite->GetPower(), 1.f);
		TestEqual(TEXT("Power 1: x1.1 damage"), Dynamite->GetDamageMultiplier(), 1.1f, 0.0001f);
		TestEqual(TEXT("Power 1: 44 per blast"), Dynamite->GetBlastDamage(), 44.f, 0.0001f);
		TestEqual(TEXT("Power 1: radius 315"), Dynamite->GetBlastRadius(), 315.f, 0.01f);
	});
	WaitNoStickInFlight(this);
	Step([S]() { RecordDynamite(*S); });
	WaitBlasts(this, S, 1);
	Step([this, S]()
	{
		const int32 Blasts = GetDynamite()->GetBlasts() - S->BlastsBefore;
		TestEqual(TEXT("Power 1: T takes 44 per blast"), DynamiteLost(*S, 0), 44.f * Blasts, 0.01f);
		TestEqual(TEXT("Power 1: B still outside"), DynamiteLost(*S, 2), 0.f, 0.01f);
		TestEqual(TEXT("Power 1: the blast radius"), GetDynamite()->GetLastBlastRadius(), 315.f, 0.01f);

		// An Epic pick (+2): power 3, x1.3 damage, radius 345 cm: B is inside now.
		UGSDebugLibrary::GrantUpgradeTo(GetPC(), TEXT("Dynamite"), 1, EGSUpgradeRarity::Epic);
		TestEqual(TEXT("Power 3"), GetDynamite()->GetPower(), 3.f);
		TestEqual(TEXT("Power 3: 52 per blast"), GetDynamite()->GetBlastDamage(), 52.f, 0.0001f);
		TestEqual(TEXT("Power 3: radius 345"), GetDynamite()->GetBlastRadius(), 345.f, 0.01f);
	});
	WaitNoStickInFlight(this);
	Step([S]() { RecordDynamite(*S); });
	WaitBlasts(this, S, 1);
	Step([this, S]()
	{
		const int32 Blasts = GetDynamite()->GetBlasts() - S->BlastsBefore;
		TestEqual(TEXT("Power 3: three hit"), GetDynamite()->GetLastBlastHits(), 3);
		TestEqual(TEXT("Power 3: T takes 52"), DynamiteLost(*S, 0), 52.f * Blasts, 0.01f);
		TestEqual(TEXT("Power 3: B (3.4 m) is inside the bigger blast"), DynamiteLost(*S, 2), 52.f * Blasts, 0.01f);

		// Every hit rolls its own crit: at 100% (Loaded Dice x20) every enemy hit is a critical hit.
		UGSDebugLibrary::GrantUpgradeTo(GetPC(), TEXT("LoadedDice"), 20);
	});
	WaitNoStickInFlight(this);
	Step([S]() { RecordDynamite(*S); });
	WaitBlasts(this, S, 1);
	Step([this, S]()
	{
		const int32 Blasts = GetDynamite()->GetBlasts() - S->BlastsBefore;
		TestEqual(TEXT("Crits: T takes 104 (52 x2)"), DynamiteLost(*S, 0), 104.f * Blasts, 0.01f);
		TestEqual(TEXT("Crits: a critical number for each of the three hit"), GetHUD()->GetCriticalDamageNumbersAdded(), S->CritNumbersBefore + 3 * Blasts);

		// Its kill is the player's: a weak cop, Leech, a sure health orb.
		RemoveAllEnemies(GetPIEWorld());
		UGSDebugLibrary::GrantUpgradeTo(GetPC(), TEXT("Leech"), 1);
		GetGameMode()->SetHealthOrbDropChanceOverride(1.f);
		UGSDebugLibrary::SetGodMode(GetPC(), false);
		ApplyDamage(GetPlayerASC(), 10.f);
		UGSDebugLibrary::SetGodMode(GetPC(), true);
		S->PlayerHealthBefore = GetHealth(GetPlayerASC());
		GetPlayerCombo()->EndCombo(EGSComboEndReason::Reset);
		S->KillsBefore = GetGameState()->GetRunStats()->GetTotalKills();
		S->XPOrbsBefore = GetCashSubsystem()->GetNumXPOrbsDropped();
		S->HealthOrbsBefore = GetCashSubsystem()->GetNumHealthOrbsDropped();
		S->Weak = SpawnFrozenCop(S->Ground + S->Dir * 300.f);
		if (S->Weak.IsValid())
		{
			S->Weak->GetAbilitySystemComponent()->SetNumericAttributeBase(UGSAttributeSet::GetHealthAttribute(), 3.f);
		}
	});
	WaitUntil(this, TEXT("a blast to kill the cop"), [S]() { return !S->Weak.IsValid() || S->Weak->GetHealthComponent()->IsDead(); }, 20.0);
	Step([this, S]()
	{
		TestEqual(TEXT("Dynamite kill: counted in run stats"), GetGameState()->GetRunStats()->GetTotalKills(), S->KillsBefore + 1);
		TestEqual(TEXT("Dynamite kill: counts for the combo"), GetPlayerCombo()->GetComboCount(), 1);
		TestEqual(TEXT("Dynamite kill: an XP orb"), GetCashSubsystem()->GetNumXPOrbsDropped(), S->XPOrbsBefore + 1);
		TestEqual(TEXT("Dynamite kill: the health orb chance (1: one orb)"), GetCashSubsystem()->GetNumHealthOrbsDropped(), S->HealthOrbsBefore + 1);
		TestTrue(TEXT("Dynamite kill: a cash drop"), GetCashSubsystem()->GetNumActiveOfKind(EGSPickupKind::Cash) > 0);
		TestEqual(TEXT("Dynamite kill: Leech heals"), GetHealth(GetPlayerASC()), S->PlayerHealthBefore + 1.f, 0.01f);
		GetGameMode()->SetHealthOrbDropChanceOverride(0.f);

		// Paused with a stick in the air: it stays put, nothing is thrown.
		RemoveAllEnemies(GetPIEWorld());
		S->Cops.Reset();
		S->Cops.Add(SpawnToughCop(S->Ground + S->Dir * 600.f));
	});
	WaitUntil(this, TEXT("a stick in the air"), []() { return NumSticksInFlight() > 0; }, 20.0);
	Step([S]()
	{
		RecordDynamite(*S);
		const AGSLobbedThrow* Stick = FindStickInFlight();
		S->FlownBefore = Stick ? Stick->GetFlown() : -1.f;
		UGameplayStatics::SetGamePaused(GetPIEWorld(), true);
	});
	WaitRealSeconds(this, 1.0);
	Step([this, S]()
	{
		const AGSLobbedThrow* Stick = FindStickInFlight();
		TestEqual(TEXT("Paused: no throws"), GetDynamite()->GetThrows(), S->ThrowsBefore);
		TestEqual(TEXT("Paused: no blast"), GetDynamite()->GetBlasts(), S->BlastsBefore);
		TestTrue(TEXT("Paused: the stick doesn't fly on"), Stick && FMath::IsNearlyEqual(Stick->GetFlown(), S->FlownBefore));
		UGameplayStatics::SetGamePaused(GetPIEWorld(), false);

		// A safe zone: no throws, and none banked.
		GetPlayerASC()->AddLooseGameplayTag(GSGameplayTags::State_SafeZone);
	});
	WaitNoStickInFlight(this);
	Step([S]() { RecordDynamite(*S); });
	WaitWorldSeconds(this, 9.0 * DynamiteTimeScale);
	Step([this, S]()
	{
		TestFalse(TEXT("Safe zone: it can't throw"), GetDynamite()->CanThrow());
		TestEqual(TEXT("Safe zone: no throws in 2.25 intervals"), GetDynamite()->GetThrows(), S->ThrowsBefore);
		GetPlayerASC()->RemoveLooseGameplayTag(GSGameplayTags::State_SafeZone);
		S->InRangeAt = GetPIEWorld()->GetTimeSeconds();
	});
	WaitUntil(this, TEXT("a throw after the safe zone"), [S]() { return GetDynamite()->GetThrows() > S->ThrowsBefore; }, 10.0);
	Step([this, S]()
	{
		TestEqual(TEXT("After the safe zone: one throw (nothing banked)"), GetDynamite()->GetThrows(), S->ThrowsBefore + 1);
		TestTrue(TEXT("After the safe zone: it comes at once"), GetPIEWorld()->GetTimeSeconds() - S->InRangeAt < 0.3);

		// A new run with a stick in the air: the stick is gone and never explodes, the weapon is gone.
		TestTrue(TEXT("A stick is in the air before the new run"), NumSticksInFlight() > 0);
		GetGameMode()->RestartRunWithSeed(4901);
		GetGameMode()->SetRoundTimerPaused(true);
		GetPlayer()->TeleportTo(S->PlayerSpot, S->Dir.Rotation());
		TestEqual(TEXT("New run: no stick in the air"), NumSticksInFlight(), 0);
		RemoveAllEnemies(GetPIEWorld());
		S->Cops.Reset();
		S->Cops.Add(SpawnToughCop(S->Ground + S->Dir * 600.f));
		RecordDynamite(*S);
	});
	WaitWorldSeconds(this, 6.0 * DynamiteTimeScale);
	Step([this, S]()
	{
		UGSDynamiteComponent* Dynamite = GetDynamite();
		TestEqual(TEXT("New run: level 0"), Dynamite->GetLevel(), 0);
		TestEqual(TEXT("New run: power 0"), Dynamite->GetPower(), 0.f);
		TestEqual(TEXT("New run: the stick never exploded"), Dynamite->GetBlasts(), S->BlastsBefore);
		TestEqual(TEXT("New run: no throws"), Dynamite->GetThrows(), S->ThrowsBefore);
		TestEqual(TEXT("New run: a cop in range takes nothing"), DynamiteLost(*S, 0), 0.f, 0.01f);

		// Dead: no throws.
		UGSDebugLibrary::GrantUpgradeTo(GetPC(), TEXT("Dynamite"), 1);
	});
	WaitUntil(this, TEXT("a throw in the new run"), [S]() { return GetDynamite()->GetThrows() > S->ThrowsBefore; }, 10.0);
	Step([this, S]()
	{
		UGSDebugLibrary::SetGodMode(GetPC(), false);
		ApplyDamage(GetPlayerASC(), 100000.f);
		TestTrue(TEXT("The player is dead"), GetPlayerASC()->HasMatchingGameplayTag(GSGameplayTags::State_Dead));
		S->ThrowsBefore = GetDynamite()->GetThrows();
	});
	WaitWorldSeconds(this, 9.0 * DynamiteTimeScale);
	Step([this, S]()
	{
		TestFalse(TEXT("Dead: it can't throw"), GetDynamite()->CanThrow());
		TestEqual(TEXT("Dead: no throws in 2.25 intervals"), GetDynamite()->GetThrows(), S->ThrowsBefore);
		GetGameMode()->SetHealthOrbDropChanceOverride(-1.f);
		GetGameMode()->SetDynamiteSettingsOverride(nullptr);
		RestoreWorldSpeed();
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// Lucky Coin (Prompt 50): a coin that bounces from enemy to enemy, each once per flip
// ---------------------------------------------------------------------------

namespace GSTests
{
	struct FCoinState
	{
		FVector PlayerSpot = FVector::ZeroVector;
		FVector Ground = FVector::ZeroVector;
		FVector Dir = FVector::ForwardVector;
		FVector Side = FVector::RightVector;
		TArray<TWeakObjectPtr<AGSEnemyCharacter>> Cops;
		TArray<float> HealthBefore;
		int32 FlipsBefore = 0;
		int32 DoneBefore = 0;
		float SourceDamageBefore = 0.f;
		double SpawnedAt = 0.0;
		bool bScheduleOk = true;
		int32 Frames = 0;
		TWeakObjectPtr<AGSEnemyCharacter> Weak;
		float PlayerHealthBefore = 0.f;
		int32 KillsBefore = 0;
		int32 XPOrbsBefore = 0;
		int32 HealthOrbsBefore = 0;
	};

	/**
	 * The Lucky Coin test's copy flips every 1.25 s instead of 1.5 s: a five-enemy flip (6 m, then four 4 m bounces) takes
	 * about 0.9-1.1 s, so this still leaves a moment with no coin in the air between flips. Fixed waits scale with it.
	 */
	constexpr float LuckyCoinTestInterval = 1.25f;
	constexpr double LuckyCoinTimeScale = LuckyCoinTestInterval / 1.5;

	bool LuckyCoinOnSchedule()
	{
		const UGSLuckyCoinComponent* Coin = GetLuckyCoin();
		if (!Coin || Coin->GetBurstShots() == 0)
		{
			return true;
		}
		const double Elapsed = GetPIEWorld()->GetTimeSeconds() - Coin->GetBurstStartTime();
		return Coin->GetBurstShots() == 1 + FMath::FloorToInt(Elapsed / Coin->GetFlipInterval() + 1e-6);
	}

	void RecordCoin(FCoinState& S)
	{
		S.HealthBefore.Reset();
		for (const TWeakObjectPtr<AGSEnemyCharacter>& Cop : S.Cops)
		{
			S.HealthBefore.Add(Cop.IsValid() ? GetHealth(Cop->GetAbilitySystemComponent()) : 0.f);
		}
		S.FlipsBefore = GetLuckyCoin()->GetFlips();
		S.DoneBefore = GetLuckyCoin()->GetFlipsDone();
		S.SourceDamageBefore = GetGameState()->GetRunStats()->GetDamageDealtBy(EGSDamageSource::LuckyCoin);
	}

	float CoinLost(const FCoinState& S, int32 Index)
	{
		const TWeakObjectPtr<AGSEnemyCharacter>& Cop = S.Cops[Index];
		return Cop.IsValid() ? S.HealthBefore[Index] - GetHealth(Cop->GetAbilitySystemComponent()) : -1.f;
	}

	/** The last finished flip hit exactly these cops (by index into S.Cops), in this order, each once. */
	bool LastFlipHitExactly(const FCoinState& S, std::initializer_list<int32> Indices)
	{
		const TArray<TWeakObjectPtr<AActor>>& Hits = GetLuckyCoin()->GetLastFlipHits();
		if (Hits.Num() != static_cast<int32>(Indices.size()))
		{
			return false;
		}
		int32 Slot = 0;
		for (const int32 Index : Indices)
		{
			if (Hits[Slot++].Get() != S.Cops[Index].Get())
			{
				return false;
			}
		}
		return true;
	}

	/** Enqueue: wait until no coin is in the air, then record. */
	void WaitCoinsDownAndRecord(FAutomationTestBase* Test, TSharedRef<FCoinState> S)
	{
		WaitUntil(Test, TEXT("no coin in the air"), []() { return GetLuckyCoin()->GetFlipsInAir() == 0; }, 10.0);
		Step([S]() { RecordCoin(*S); });
	}

	/** Enqueue: wait for Count more finished flips after the last RecordCoin. */
	void WaitFlipsDone(FAutomationTestBase* Test, TSharedRef<FCoinState> S, int32 Count, bool bCheckSchedule = false)
	{
		WaitUntil(Test, FString::Printf(TEXT("%d finished flip(s)"), Count), [S, Count, bCheckSchedule]()
		{
			if (bCheckSchedule)
			{
				S->bScheduleOk &= LuckyCoinOnSchedule();
				++S->Frames;
			}
			return GetLuckyCoin()->GetFlipsDone() >= S->DoneBefore + Count;
		}, 20.0);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSLuckyCoinTest, "BanditBaller.Upgrades.LuckyCoin", GSTests::TestFlags)
bool FGSLuckyCoinTest::RunTest(const FString& Parameters)
{
	BeginPIE(this);
	TSharedRef<FCoinState> S = MakeShared<FCoinState>();

	// Data, a clear lane, the player near its start. Game time x4.
	Step([this, S]()
	{
		SpeedUpWorld(4.f);
		AGSGameMode* GameMode = GetGameMode();
		GameMode->SetRoundTimerPaused(true);
		GameMode->SetHealthOrbDropChanceOverride(0.f);
		UGSDebugLibrary::SetGodMode(GetPC(), true);

		const UGSLuckyCoinSettings* Settings = GameMode->GetLuckyCoinSettings();
		const UGSUpgradeData* Upgrade = UGSDebugLibrary::FindUpgradeData(TEXT("LuckyCoin"));
		if (!TestNotNull(TEXT("DA_LuckyCoinSettings on BP_GSGameMode"), Settings) || !TestNotNull(TEXT("DA_Upgrade_LuckyCoin"), Upgrade)
			|| !TestNotNull(TEXT("Lucky Coin component on the character"), GetLuckyCoin()))
		{
			return;
		}
		TestEqual(TEXT("10 damage per hit"), Settings->Damage, 10.f);
		TestEqual(TEXT("A flip every 1.5 s"), Settings->FlipInterval, 1.5f);
		TestEqual(TEXT("20 m range"), Settings->Range, 2000.f);
		TestEqual(TEXT("8 m bounce range"), Settings->BounceRange, 800.f);
		TestEqual(TEXT("3 bounces"), Settings->BaseBounces, 3);
		TestEqual(TEXT("+1 bounce per 2 full power"), Settings->PowerPerBounce, 2.f);
		TestEqual(TEXT("+10% damage per power"), Settings->DamageBonusPerPower, 0.1f);
		TestEqual(TEXT("Bounces at power 0 / 1 / 1.9 / 2 / 3.5 / 4"), FString::Printf(TEXT("%d %d %d %d %d %d"), Settings->GetBounces(0.f), Settings->GetBounces(1.f),
			Settings->GetBounces(1.9f), Settings->GetBounces(2.f), Settings->GetBounces(3.5f), Settings->GetBounces(4.f)), FString(TEXT("3 3 3 4 4 5")));
		TestNotNull(TEXT("Damage effect (GE_Damage)"), Settings->DamageEffect.Get());
		TestTrue(TEXT("Coin mesh and material"), Settings->CoinMesh && Settings->CoinMaterial);
		TestTrue(TEXT("Category Weapon"), Upgrade->Category == EGSUpgradeCategory::Weapon);
		TestEqual(TEXT("The first pick gives the weapon"), Upgrade->WeaponGivingPicks, 1);
		TestTrue(TEXT("Effect GE_Upgrade_LuckyCoin"), Upgrade->Effect && Upgrade->Effect->IsChildOf(UGSUpgradeEffect_LuckyCoin::StaticClass()));
		TestTrue(TEXT("In DA_UpgradePool"), GameMode->GetUpgradePool() && GameMode->GetUpgradePool()->Upgrades.Contains(Upgrade));
		TestEqual(TEXT("Card text, none owned"), Upgrade->GetFormattedDescription(0).ToString(), FString(TEXT("New weapon: flips a coin that bounces from enemy to enemy.")));
		TestEqual(TEXT("Card text, owned"), Upgrade->GetFormattedDescription(1).ToString(), FString(TEXT("Makes the Lucky Coin stronger and, in time, adds bounces.")));
		TestEqual(TEXT("Card line of a later Common pick"), Upgrade->FormatValueText(GameMode->GetUpgradePool()->GetPickValue(Upgrade, EGSUpgradeRarity::Common, 1)).ToString(),
			FString(TEXT("+10% Lucky Coin damage")));
		TestEqual(TEXT("The card's +10% matches the settings"), Upgrade->GetDisplayScale() / 100.f, Settings->DamageBonusPerPower, 0.0001f);

		// From here on the test runs on a copy that flips every 1.25 s (the asset's 1.5 s is checked above).
		UGSLuckyCoinSettings* Copy = MakeWeaponSettingsCopy(Settings);
		if (!TestNotNull(TEXT("A test copy of DA_LuckyCoinSettings"), Copy))
		{
			return;
		}
		Copy->FlipInterval = LuckyCoinTestInterval;
		GameMode->SetLuckyCoinSettingsOverride(Copy);
		TestEqual(TEXT("The test copy is in use"), GetLuckyCoin()->GetFlipInterval(), static_cast<double>(LuckyCoinTestInterval), 1e-6);

		FVector Lane;
		if (!TestTrue(TEXT("A clear lane in the town"), FindClearLane(2600.f, Lane, S->Dir)))
		{
			return;
		}
		S->Side = FVector(-S->Dir.Y, S->Dir.X, 0.f);
		S->PlayerSpot = Lane + S->Dir * 100.f;
		S->Ground = FVector(S->PlayerSpot.X, S->PlayerSpot.Y, 0.f);
		GetPlayer()->TeleportTo(S->PlayerSpot, S->Dir.Rotation());
		RemoveAllEnemies(GetPIEWorld());
		TestEqual(TEXT("gs.Upgrade.Grant LuckyCoin"), UGSDebugLibrary::GrantUpgradeTo(GetPC(), TEXT("LuckyCoin"), 1), 1);
		TestEqual(TEXT("Owned: level 1"), GetLuckyCoin()->GetLevel(), 1);
		TestEqual(TEXT("Power 0: 3 bounces"), GetLuckyCoin()->GetBounces(), 3);
		TestEqual(TEXT("Power 0: 10 per hit"), GetLuckyCoin()->GetHitDamage(), 10.f, 0.0001f);
		S->Cops.Reset();
		RecordCoin(*S);
	});
	// No enemy: nothing is flipped and nothing banked.
	WaitWorldSeconds(this, 2.0 * LuckyCoinTimeScale); // 1.33 flip intervals
	Step([this, S]()
	{
		TestEqual(TEXT("No target: no flips in 1.33 intervals"), GetLuckyCoin()->GetFlips(), S->FlipsBefore);
		S->Cops.Add(SpawnToughCop(S->Ground + S->Dir * 600.f));
		S->SpawnedAt = GetPIEWorld()->GetTimeSeconds();
		RecordCoin(*S);
	});
	WaitUntil(this, TEXT("the first flip"), [S]() { return GetLuckyCoin()->GetFlips() > S->FlipsBefore; }, 10.0);
	Step([this, S]()
	{
		const double Delay = GetPIEWorld()->GetTimeSeconds() - S->SpawnedAt;
		TestEqual(TEXT("One flip (nothing banked)"), GetLuckyCoin()->GetFlips(), S->FlipsBefore + 1);
		TestTrue(FString::Printf(TEXT("The first flip comes at once (%.3f s)"), Delay), Delay < 0.3);
	});

	// One cop: one hit per flip (nobody to bounce to). DPS against one enemy.
	WaitCoinsDownAndRecord(this, S);
	WaitFlipsDone(this, S, 3);
	Step([this, S]()
	{
		const int32 Done = GetLuckyCoin()->GetFlipsDone() - S->DoneBefore;
		TestTrue(TEXT("One cop: the flip hit it once"), LastFlipHitExactly(*S, { 0 }));
		TestEqual(TEXT("One cop: 10 per flip"), CoinLost(*S, 0), 10.f * Done, 0.01f);
		// DPS at the asset's interval (1.5 s); the damage per flip is the same in the test copy.
		const double AssetInterval = LuckyCoinTestInterval / LuckyCoinTimeScale;
		AddInfo(FString::Printf(TEXT("DPS vs one enemy: %.1f (%.0f in %d flips, one every %.1f s)"), CoinLost(*S, 0) / (Done * AssetInterval),
			CoinLost(*S, 0), Done, AssetInterval));

		// Five in a row, 4 m apart: a flip hits the first four in order, each once; the fifth is left (3 bounces).
		RemoveAllEnemies(GetPIEWorld());
		S->Cops.Reset();
		for (int32 Index = 0; Index < 5; ++Index)
		{
			S->Cops.Add(SpawnToughCop(S->Ground + S->Dir * (600.f + 400.f * Index)));
		}
	});
	WaitCoinsDownAndRecord(this, S);
	Step([S]() { S->bScheduleOk = true; S->Frames = 0; });
	WaitFlipsDone(this, S, 3, true);
	Step([this, S]()
	{
		UGSLuckyCoinComponent* Coin = GetLuckyCoin();
		const int32 Done = Coin->GetFlipsDone() - S->DoneBefore;
		TestTrue(FString::Printf(TEXT("Every frame on the exact schedule (the test's %.2f s interval; %d frames)"), Coin->GetFlipInterval(), S->Frames), S->bScheduleOk);
		TestTrue(TEXT("Five in a row: the flip hit the first four, in order, each once"), LastFlipHitExactly(*S, { 0, 1, 2, 3 }));
		float Lost = 0.f;
		for (int32 Index = 0; Index < 4; ++Index)
		{
			TestEqual(FString::Printf(TEXT("Five in a row: cop %d took 10 per flip (once each)"), Index), CoinLost(*S, Index), 10.f * Done, 0.01f);
			Lost += CoinLost(*S, Index);
		}
		TestEqual(TEXT("Five in a row: the fifth is out of bounces"), CoinLost(*S, 4), 0.f, 0.01f);
		TestEqual(TEXT("Run stats count it as Lucky Coin damage"), GetGameState()->GetRunStats()->GetDamageDealtBy(EGSDamageSource::LuckyCoin) - S->SourceDamageBefore, Lost, 0.01f);
		AddInfo(FString::Printf(TEXT("DPS vs a group of five (4 m apart): %.1f (%.0f in %d flips)"), Lost / (Done * (LuckyCoinTestInterval / LuckyCoinTimeScale)), Lost, Done));

		// Power 1: x1.1, still 3 bounces.
		UGSDebugLibrary::GrantUpgradeTo(GetPC(), TEXT("LuckyCoin"), 1);
		TestEqual(TEXT("Power 1"), Coin->GetPower(), 1.f);
		TestEqual(TEXT("Power 1: 11 per hit"), Coin->GetHitDamage(), 11.f, 0.0001f);
		TestEqual(TEXT("Power 1: still 3 bounces"), Coin->GetBounces(), 3);
	});
	WaitCoinsDownAndRecord(this, S);
	WaitFlipsDone(this, S, 1);
	Step([this, S]()
	{
		UGSLuckyCoinComponent* Coin = GetLuckyCoin();
		TestTrue(TEXT("Power 1: four hit"), LastFlipHitExactly(*S, { 0, 1, 2, 3 }));
		TestEqual(TEXT("Power 1: 11 per hit"), Coin->GetLastFlipDamage(), 11.f, 0.0001f);
		TestEqual(TEXT("Power 1: the first took 11"), CoinLost(*S, 0), 11.f, 0.01f);

		// Power 2: 4 bounces, all five hit.
		UGSDebugLibrary::GrantUpgradeTo(GetPC(), TEXT("LuckyCoin"), 1);
		TestEqual(TEXT("Power 2: 4 bounces"), Coin->GetBounces(), 4);
	});
	WaitCoinsDownAndRecord(this, S);
	WaitFlipsDone(this, S, 1);
	Step([this, S]()
	{
		UGSLuckyCoinComponent* Coin = GetLuckyCoin();
		TestTrue(TEXT("Power 2: all five hit, each once"), LastFlipHitExactly(*S, { 0, 1, 2, 3, 4 }));
		TestEqual(TEXT("Power 2: the fifth took 12"), CoinLost(*S, 4), 12.f, 0.01f);

		// A Rare pick (+1.5): power 3.5, x1.35, still 4 bounces (only full 2-point steps count).
		UGSDebugLibrary::GrantUpgradeTo(GetPC(), TEXT("LuckyCoin"), 1, EGSUpgradeRarity::Rare);
		TestEqual(TEXT("Power 3.5"), Coin->GetPower(), 3.5f);
		TestEqual(TEXT("Power 3.5: 13.5 per hit"), Coin->GetHitDamage(), 13.5f, 0.0001f);
		TestEqual(TEXT("Power 3.5: 4 bounces"), Coin->GetBounces(), 4);
	});
	WaitCoinsDownAndRecord(this, S);
	WaitFlipsDone(this, S, 1);
	Step([this, S]()
	{
		TestTrue(TEXT("Power 3.5: five hit"), LastFlipHitExactly(*S, { 0, 1, 2, 3, 4 }));
		TestEqual(TEXT("Power 3.5: 13.5 each"), CoinLost(*S, 2), 13.5f, 0.01f);

		// Out of bounce range: two cops 12 m apart: each flip stops after the first.
		RemoveAllEnemies(GetPIEWorld());
		S->Cops.Reset();
		S->Cops.Add(SpawnToughCop(S->Ground + S->Dir * 600.f));
		S->Cops.Add(SpawnToughCop(S->Ground + S->Dir * 1800.f));
	});
	WaitCoinsDownAndRecord(this, S);
	WaitFlipsDone(this, S, 2);
	Step([this, S]()
	{
		TestTrue(TEXT("12 m apart: the flip stops after the first"), LastFlipHitExactly(*S, { 0 }));
		TestEqual(TEXT("12 m apart: the far one is never hit"), CoinLost(*S, 1), 0.f, 0.01f);

		// Its kill is the player's: a weak cop, Leech, a sure health orb.
		RemoveAllEnemies(GetPIEWorld());
		UGSDebugLibrary::GrantUpgradeTo(GetPC(), TEXT("Leech"), 1);
		GetGameMode()->SetHealthOrbDropChanceOverride(1.f);
		UGSDebugLibrary::SetGodMode(GetPC(), false);
		ApplyDamage(GetPlayerASC(), 10.f);
		UGSDebugLibrary::SetGodMode(GetPC(), true);
		S->PlayerHealthBefore = GetHealth(GetPlayerASC());
		GetPlayerCombo()->EndCombo(EGSComboEndReason::Reset);
		S->KillsBefore = GetGameState()->GetRunStats()->GetTotalKills();
		S->XPOrbsBefore = GetCashSubsystem()->GetNumXPOrbsDropped();
		S->HealthOrbsBefore = GetCashSubsystem()->GetNumHealthOrbsDropped();
		S->Weak = SpawnFrozenCop(S->Ground + S->Dir * 600.f);
		if (S->Weak.IsValid())
		{
			S->Weak->GetAbilitySystemComponent()->SetNumericAttributeBase(UGSAttributeSet::GetHealthAttribute(), 3.f);
		}
	});
	WaitUntil(this, TEXT("a coin to kill the cop"), [S]() { return !S->Weak.IsValid() || S->Weak->GetHealthComponent()->IsDead(); }, 10.0);
	Step([this, S]()
	{
		TestEqual(TEXT("Coin kill: counted in run stats"), GetGameState()->GetRunStats()->GetTotalKills(), S->KillsBefore + 1);
		TestEqual(TEXT("Coin kill: counts for the combo"), GetPlayerCombo()->GetComboCount(), 1);
		TestEqual(TEXT("Coin kill: an XP orb"), GetCashSubsystem()->GetNumXPOrbsDropped(), S->XPOrbsBefore + 1);
		TestEqual(TEXT("Coin kill: the health orb chance (1: one orb)"), GetCashSubsystem()->GetNumHealthOrbsDropped(), S->HealthOrbsBefore + 1);
		TestTrue(TEXT("Coin kill: a cash drop"), GetCashSubsystem()->GetNumActiveOfKind(EGSPickupKind::Cash) > 0);
		TestEqual(TEXT("Coin kill: Leech heals"), GetHealth(GetPlayerASC()), S->PlayerHealthBefore + 1.f, 0.01f);
		GetGameMode()->SetHealthOrbDropChanceOverride(0.f);

		// Paused: no flips.
		RemoveAllEnemies(GetPIEWorld());
		S->Cops.Reset();
		S->Cops.Add(SpawnToughCop(S->Ground + S->Dir * 600.f));
	});
	WaitCoinsDownAndRecord(this, S);
	Step([]() { UGameplayStatics::SetGamePaused(GetPIEWorld(), true); });
	WaitRealSeconds(this, 1.0);
	Step([this, S]()
	{
		TestEqual(TEXT("Paused: no flips"), GetLuckyCoin()->GetFlips(), S->FlipsBefore);
		UGameplayStatics::SetGamePaused(GetPIEWorld(), false);
	});

	// A new run with a coin in the air: the coin is gone, the weapon is gone.
	WaitUntil(this, TEXT("a coin in the air"), []() { return GetLuckyCoin()->GetFlipsInAir() > 0; }, 10.0);
	Step([this, S]()
	{
		GetGameMode()->RestartRunWithSeed(5001);
		GetGameMode()->SetRoundTimerPaused(true);
		GetPlayer()->TeleportTo(S->PlayerSpot, S->Dir.Rotation());
		TestEqual(TEXT("New run: no coin in the air"), GetPIEWorld()->GetSubsystem<UGSProjectileSubsystem>()->GetNumActive(), 0);
		RemoveAllEnemies(GetPIEWorld());
		S->Cops.Reset();
		S->Cops.Add(SpawnToughCop(S->Ground + S->Dir * 600.f));
		RecordCoin(*S);
	});
	WaitWorldSeconds(this, 2.0 * LuckyCoinTimeScale);
	Step([this, S]()
	{
		UGSLuckyCoinComponent* Coin = GetLuckyCoin();
		TestEqual(TEXT("New run: level 0"), Coin->GetLevel(), 0);
		TestEqual(TEXT("New run: power 0"), Coin->GetPower(), 0.f);
		TestEqual(TEXT("New run: no flips"), Coin->GetFlips(), S->FlipsBefore);
		TestEqual(TEXT("New run: nothing in the air"), Coin->GetFlipsInAir(), 0);
		TestEqual(TEXT("New run: a cop in range takes nothing"), CoinLost(*S, 0), 0.f, 0.01f);
		GetGameMode()->SetHealthOrbDropChanceOverride(-1.f);
		GetGameMode()->SetLuckyCoinSettingsOverride(nullptr);
		RestoreWorldSpeed();
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// Molotov (Prompt 51): a bottle lobbed at the nearest enemy leaves a patch of fire that burns on a fixed tick
// ---------------------------------------------------------------------------

namespace GSTests
{
	struct FMolotovState
	{
		FVector PlayerSpot = FVector::ZeroVector;
		FVector Ground = FVector::ZeroVector;
		FVector Dir = FVector::ForwardVector;
		FVector Side = FVector::RightVector;
		TArray<TWeakObjectPtr<AGSEnemyCharacter>> Cops;
		TArray<float> HealthBefore;
		int32 ThrowsBefore = 0;
		int32 PatchesBefore = 0;
		int32 BurnsBefore = 0;
		float PlayerHealthBefore = 0.f;
		float SourceDamageBefore = 0.f;
		double InRangeAt = 0.0;
		float AgeBefore = 0.f;
		int32 PatchBurnsBefore = 0;
		bool bScheduleOk = true;
		int32 Frames = 0;
		TWeakObjectPtr<AGSEnemyCharacter> Weak;
		int32 KillsBefore = 0;
		int32 XPOrbsBefore = 0;
		int32 HealthOrbsBefore = 0;
		int32 TargetHitsBefore = 0;
		/** The test's own copy of DA_MolotovSettings (the GameMode override): shorter times, LeadFactor per step. */
		TWeakObjectPtr<UGSMolotovSettings> TestSettings;
	};

	/**
	 * The Molotov test's copy: a throw every 2.75 s (5 s), a burn every 0.25 s (0.5 s) for 2 s (4 s), so still 8 burns a
	 * patch and still a gap between patches (0.6 s flight + 2 s of fire < 2.75 s). Fixed waits scale with them.
	 */
	constexpr float MolotovTestThrowInterval = 2.75f;
	constexpr float MolotovTestBurnInterval = 0.25f;
	constexpr float MolotovTestPatchDuration = 2.f;
	constexpr double MolotovThrowTimeScale = MolotovTestThrowInterval / 5.0;
	constexpr double MolotovBurnTimeScale = MolotovTestBurnInterval / 0.5;

	int32 NumThrownActive()
	{
		const UGSThrownSubsystem* Thrown = GetThrown();
		return Thrown ? Thrown->GetActive().Num() : 0;
	}

	AGSFirePatch* FindActivePatch()
	{
		const TArray<AGSFirePatch*> Patches = GetMolotov()->GetActivePatches();
		return Patches.Num() > 0 ? Patches[0] : nullptr;
	}

	bool MolotovOnSchedule()
	{
		const UGSMolotovComponent* Molotov = GetMolotov();
		if (!Molotov || Molotov->GetBurstShots() == 0)
		{
			return true;
		}
		const double Elapsed = GetPIEWorld()->GetTimeSeconds() - Molotov->GetBurstStartTime();
		return Molotov->GetBurstShots() == 1 + FMath::FloorToInt(Elapsed / Molotov->GetThrowInterval() + 1e-6);
	}

	void RecordMolotov(FMolotovState& S)
	{
		S.HealthBefore.Reset();
		for (const TWeakObjectPtr<AGSEnemyCharacter>& Cop : S.Cops)
		{
			S.HealthBefore.Add(Cop.IsValid() ? GetHealth(Cop->GetAbilitySystemComponent()) : 0.f);
		}
		S.ThrowsBefore = GetMolotov()->GetThrows();
		S.PatchesBefore = GetMolotov()->GetPatchesLit();
		S.BurnsBefore = GetMolotov()->GetBurns();
		S.PlayerHealthBefore = GetHealth(GetPlayerASC());
		S.SourceDamageBefore = GetGameState()->GetRunStats()->GetDamageDealtBy(EGSDamageSource::Molotov);
	}

	float MolotovLost(const FMolotovState& S, int32 Index)
	{
		const TWeakObjectPtr<AGSEnemyCharacter>& Cop = S.Cops[Index];
		return Cop.IsValid() ? S.HealthBefore[Index] - GetHealth(Cop->GetAbilitySystemComponent()) : -1.f;
	}

	/** Enqueue: wait until nothing is in the air or burning (a gap between patches), then record. */
	void WaitMolotovIdleAndRecord(FAutomationTestBase* Test, TSharedRef<FMolotovState> S)
	{
		WaitUntil(Test, TEXT("no bottle or patch"), []() { return NumThrownActive() == 0; }, 20.0);
		Step([S]() { RecordMolotov(*S); });
	}

	/** Enqueue: wait for Count patches lit after the last record to burn out. */
	void WaitPatchesDone(FAutomationTestBase* Test, TSharedRef<FMolotovState> S, int32 Count, bool bCheckSchedule = false)
	{
		WaitUntil(Test, FString::Printf(TEXT("%d patch(es) burned out"), Count), [S, Count, bCheckSchedule]()
		{
			if (bCheckSchedule)
			{
				S->bScheduleOk &= MolotovOnSchedule();
				++S->Frames;
			}
			return GetMolotov()->GetPatchesLit() >= S->PatchesBefore + Count && GetMolotov()->GetActivePatches().Num() == 0;
		}, 40.0);
	}

	/**
	 * Enqueue one lead run: the player in a safe zone (no throws) while a cop 2 m ahead speeds up to a steady
	 * LeadRunnerSpeed straight down the lane; then the safe zone goes, one bottle is thrown at it with LeadFactor, and the
	 * patch's first burn is checked against where the runner is when the bottle lands.
	 */
	void EnqueueMolotovLeadRun(FAutomationTestBase* Test, TSharedRef<FMolotovState> S, float LeadFactor)
	{
		Step([S, LeadFactor]()
		{
			GetPlayerASC()->AddLooseGameplayTag(GSGameplayTags::State_SafeZone);
			RemoveAllEnemies(GetPIEWorld());
			S->Cops.Reset();
			if (S->TestSettings.IsValid())
			{
				S->TestSettings->LeadFactor = LeadFactor;
			}
		});
		WaitUntil(Test, TEXT("no bottle or patch"), []() { return NumThrownActive() == 0; }, 20.0);
		Step([S]() { S->Cops.Add(SpawnLeadRunner(S->Ground + S->Dir * 200.f, S->Dir)); });
		WaitUntil(Test, TEXT("the runner at a steady speed"), [S]()
		{
			AGSEnemyCharacter* Runner = S->Cops.Num() > 0 ? S->Cops[0].Get() : nullptr;
			if (!Runner)
			{
				return true;
			}
			Runner->AddMovementInput(S->Dir, 1.f);
			return Runner->GetVelocity().Size2D() >= LeadRunnerSpeed * 0.99f;
		}, 10.0);
		Step([S]()
		{
			RecordMolotov(*S);
			S->TargetHitsBefore = GetMolotov()->GetFirstBurnTargetHits();
			GetPlayerASC()->RemoveLooseGameplayTag(GSGameplayTags::State_SafeZone);
		});
		WaitUntil(Test, TEXT("the patch under the runner"), [S]()
		{
			if (AGSEnemyCharacter* Runner = S->Cops.Num() > 0 ? S->Cops[0].Get() : nullptr)
			{
				Runner->AddMovementInput(S->Dir, 1.f);
			}
			return GetMolotov()->GetPatchesLit() > S->PatchesBefore;
		}, 10.0);
		Step([Test, S, LeadFactor]()
		{
			UGSMolotovComponent* Molotov = GetMolotov();
			const AGSEnemyCharacter* Runner = S->Cops.Num() > 0 ? S->Cops[0].Get() : nullptr;
			const AGSFirePatch* Patch = FindActivePatch();
			if (!Test->TestNotNull(TEXT("Lead: the runner"), Runner) || !Test->TestNotNull(TEXT("Lead: the patch"), Patch))
			{
				return;
			}
			const FString Tag = FString::Printf(TEXT("LeadFactor %.0f"), LeadFactor);
			// The first burn came when the bottle landed, in the frame the patch was lit (this one); later burns may have
			// followed in a long frame, so the first burn is read from the hit flag and the runner's damage.
			const float Away = FVector::Dist2D(Runner->GetActorLocation(), Patch->GetParams().Center);
			Test->AddInfo(FString::Printf(TEXT("%s: runner at %.0f cm/s, %.0f cm from the patch center at the first burn (radius %.0f); %d burn(s) so far"),
				*Tag, Runner->GetVelocity().Size2D(), Away, Patch->GetParams().Radius, Patch->GetBurns()));
			Test->TestEqual(Tag + TEXT(": one throw"), Molotov->GetThrows(), S->ThrowsBefore + 1);
			Test->TestEqual(Tag + TEXT(": thrown at the runner"), Molotov->GetLastTarget(), S->Cops[0].Get());
			Test->TestTrue(Tag + (LeadFactor > 0.f ? TEXT(": the landing was led") : TEXT(": the landing was not led")), Molotov->WasLastThrowLed() == (LeadFactor > 0.f));
			const float Feet = Runner->GetActorLocation().Z - Runner->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
			Test->TestTrue(Tag + TEXT(": the patch is on the ground"), FMath::Abs(Patch->GetParams().Center.Z - Feet) < 5.f);
			if (LeadFactor > 0.f)
			{
				Test->TestTrue(Tag + TEXT(": the moving runner is in the patch at its first burn"), Molotov->DidLastPatchHitTarget() && Away <= Patch->GetParams().Radius);
				Test->TestEqual(Tag + TEXT(": counted as a target hit"), Molotov->GetFirstBurnTargetHits(), S->TargetHitsBefore + 1);
				Test->TestTrue(Tag + TEXT(": the runner burns"), MolotovLost(*S, 0) >= 4.f - 0.01f);
			}
			else
			{
				Test->TestTrue(Tag + TEXT(": the moving runner is outside the patch at its first burn"), !Molotov->DidLastPatchHitTarget() && Away > Patch->GetParams().Radius);
				Test->TestEqual(Tag + TEXT(": counted as a miss"), Molotov->GetFirstBurnTargetHits(), S->TargetHitsBefore);
				Test->TestEqual(Tag + TEXT(": the runner takes nothing"), MolotovLost(*S, 0), 0.f, 0.01f);
			}
		});
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSMolotovTest, "BanditBaller.Upgrades.Molotov", GSTests::TestFlags)
bool FGSMolotovTest::RunTest(const FString& Parameters)
{
	BeginPIE(this);
	TSharedRef<FMolotovState> S = MakeShared<FMolotovState>();

	// Data, a clear lane, the player near its start. Game time x4.
	Step([this, S]()
	{
		SpeedUpWorld(4.f);
		AGSGameMode* GameMode = GetGameMode();
		GameMode->SetRoundTimerPaused(true);
		GameMode->SetHealthOrbDropChanceOverride(0.f);
		UGSDebugLibrary::SetGodMode(GetPC(), true);

		const UGSMolotovSettings* Settings = GameMode->GetMolotovSettings();
		const UGSUpgradeData* Upgrade = UGSDebugLibrary::FindUpgradeData(TEXT("Molotov"));
		if (!TestNotNull(TEXT("DA_MolotovSettings on BP_GSGameMode"), Settings) || !TestNotNull(TEXT("DA_Upgrade_Molotov"), Upgrade)
			|| !TestNotNull(TEXT("Molotov component on the character"), GetMolotov()))
		{
			return;
		}
		TestEqual(TEXT("A throw every 5 s"), Settings->ThrowInterval, 5.f);
		TestEqual(TEXT("15 m range"), Settings->Range, 1500.f);
		TestEqual(TEXT("0.6 s flight"), Settings->FlightTime, 0.6f);
		TestEqual(TEXT("4 damage per burn"), Settings->BurnDamage, 4.f);
		TestEqual(TEXT("A burn every 0.5 s"), Settings->BurnInterval, 0.5f);
		TestEqual(TEXT("A patch burns 4 s"), Settings->PatchDuration, 4.f);
		TestEqual(TEXT("2.5 m patch"), Settings->PatchRadius, 250.f);
		TestEqual(TEXT("+10% burn damage per power"), Settings->DamageBonusPerPower, 0.1f);
		TestEqual(TEXT("+5% patch radius per power"), Settings->RadiusBonusPerPower, 0.05f);
		TestNotNull(TEXT("Damage effect (GE_Damage)"), Settings->DamageEffect.Get());
		TestTrue(TEXT("Bottle and patch meshes and materials"), Settings->BottleMesh && Settings->BottleMaterial && Settings->PatchMesh && Settings->PatchMaterial);
		TestTrue(TEXT("Category Weapon"), Upgrade->Category == EGSUpgradeCategory::Weapon);
		TestEqual(TEXT("The first pick gives the weapon"), Upgrade->WeaponGivingPicks, 1);
		TestTrue(TEXT("Effect GE_Upgrade_Molotov"), Upgrade->Effect && Upgrade->Effect->IsChildOf(UGSUpgradeEffect_Molotov::StaticClass()));
		TestTrue(TEXT("In DA_UpgradePool"), GameMode->GetUpgradePool() && GameMode->GetUpgradePool()->Upgrades.Contains(Upgrade));
		TestEqual(TEXT("Card text, none owned"), Upgrade->GetFormattedDescription(0).ToString(), FString(TEXT("New weapon: throws a bottle that leaves a patch of fire on the ground.")));
		TestEqual(TEXT("Card text, owned"), Upgrade->GetFormattedDescription(1).ToString(), FString(TEXT("Makes the Molotov's fire stronger and its patch bigger.")));
		TestEqual(TEXT("Card line of a later Common pick"), Upgrade->FormatValueText(GameMode->GetUpgradePool()->GetPickValue(Upgrade, EGSUpgradeRarity::Common, 1)).ToString(),
			FString(TEXT("+10% Molotov burn damage, +5% patch size")));
		TestEqual(TEXT("Card line of a Rare later pick (halves)"), Upgrade->FormatValueText(1.5f).ToString(), FString(TEXT("+15% Molotov burn damage, +7.5% patch size")));
		TestEqual(TEXT("The card's +10% matches the settings"), Upgrade->GetDisplayScale() / 100.f, Settings->DamageBonusPerPower, 0.0001f);
		TestEqual(TEXT("The card's +5% matches the settings"), Upgrade->SecondaryDisplayScale / 100.f, Settings->RadiusBonusPerPower, 0.0001f);
		TestEqual(TEXT("LeadFactor 1: it aims where the target will be"), Settings->LeadFactor, 1.f);

		// From here on the test runs on a copy with shorter times (the asset's are checked above).
		UGSMolotovSettings* Copy = MakeWeaponSettingsCopy(Settings);
		if (!TestNotNull(TEXT("A test copy of DA_MolotovSettings"), Copy))
		{
			return;
		}
		Copy->ThrowInterval = MolotovTestThrowInterval;
		Copy->BurnInterval = MolotovTestBurnInterval;
		Copy->PatchDuration = MolotovTestPatchDuration;
		GameMode->SetMolotovSettingsOverride(Copy);
		S->TestSettings = Copy;
		TestEqual(TEXT("The test copy is in use"), GetMolotov()->GetThrowInterval(), static_cast<double>(MolotovTestThrowInterval), 1e-6);

		FVector Lane;
		if (!TestTrue(TEXT("A clear lane in the town"), FindClearLane(2600.f, Lane, S->Dir)))
		{
			return;
		}
		S->Side = FVector(-S->Dir.Y, S->Dir.X, 0.f);
		S->PlayerSpot = Lane + S->Dir * 300.f;
		S->Ground = FVector(S->PlayerSpot.X, S->PlayerSpot.Y, 0.f);
		GetPlayer()->TeleportTo(S->PlayerSpot, S->Dir.Rotation());
		RemoveAllEnemies(GetPIEWorld());

		// Granted; the only cop is 16 m away (out of range).
		TestEqual(TEXT("gs.Upgrade.Grant Molotov"), UGSDebugLibrary::GrantUpgradeTo(GetPC(), TEXT("Molotov"), 1), 1);
		TestEqual(TEXT("Owned: level 1"), GetMolotov()->GetLevel(), 1);
		TestEqual(TEXT("Power 0: 4 per burn"), GetMolotov()->GetBurnDamage(), 4.f, 0.0001f);
		TestEqual(TEXT("Power 0: radius 250"), GetMolotov()->GetPatchRadius(), 250.f, 0.01f);
		S->Cops.Reset();
		S->Cops.Add(SpawnToughCop(S->Ground + S->Dir * 1600.f));
		RecordMolotov(*S);
	});
	WaitWorldSeconds(this, 1.5 * MolotovThrowTimeScale);
	Step([this, S]()
	{
		TestNull(TEXT("16 m: no target"), GetMolotov()->FindTarget());
		TestEqual(TEXT("16 m: no throw"), GetMolotov()->GetThrows(), S->ThrowsBefore);
		// It walks into range: a bottle at once (nothing banked).
		AGSEnemyCharacter* Cop = S->Cops[0].Get();
		if (Cop)
		{
			const FVector At = S->Ground + S->Dir * 800.f;
			Cop->SetActorLocation(FVector(At.X, At.Y, Cop->GetActorLocation().Z), false, nullptr, ETeleportType::TeleportPhysics);
		}
		S->InRangeAt = GetPIEWorld()->GetTimeSeconds();
	});
	WaitUntil(this, TEXT("a patch"), [S]() { return GetMolotov()->GetPatchesLit() > S->PatchesBefore; }, 10.0);
	Step([this, S]()
	{
		UGSMolotovComponent* Molotov = GetMolotov();
		const double Delay = Molotov->GetBurstStartTime() - S->InRangeAt;
		TestEqual(TEXT("One throw (nothing banked)"), Molotov->GetThrows(), S->ThrowsBefore + 1);
		TestTrue(FString::Printf(TEXT("The throw comes at once (%.3f s)"), Delay), Delay >= -0.001 && Delay < 0.25);
		const AGSFirePatch* Patch = FindActivePatch();
		const AGSEnemyCharacter* Cop = S->Cops[0].Get();
		if (TestNotNull(TEXT("A patch is burning"), Patch) && Cop)
		{
			const float Feet = Cop->GetActorLocation().Z - Cop->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
			TestTrue(TEXT("The patch is at the target's feet"), FVector::Dist2D(Patch->GetParams().Center, Cop->GetActorLocation()) < 1.f
				&& FMath::IsNearlyEqual(Patch->GetParams().Center.Z, Feet, 1.f));
			TestTrue(TEXT("The patch has no collision"), Patch->GetMesh()->GetCollisionEnabled() == ECollisionEnabled::NoCollision);
			TestEqual(TEXT("The patch is drawn at its radius"), static_cast<float>(Patch->GetActorScale3D().X * 50.0), 250.f, 0.1f);
			// LeadFactor 1 (the default) with a standing target: exactly the old landing point.
			TestFalse(TEXT("A standing target: the landing isn't led"), Molotov->WasLastThrowLed());
			TestTrue(TEXT("A standing target: its first burn caught it"), Molotov->DidLastPatchHitTarget());
		}
	});

	// A cop running straight down the lane: in the patch at its first burn with LeadFactor 1, outside it with 0.
	EnqueueMolotovLeadRun(this, S, 1.f);
	EnqueueMolotovLeadRun(this, S, 0.f);
	Step([this, S]()
	{
		if (S->TestSettings.IsValid())
		{
			S->TestSettings->LeadFactor = 1.f;
		}
		// The burn test: T 1.2 m in front of the player (who stands in the fire, god mode off); A 1.5 m and B 2.4 m from T
		// (inside), C 2.7 m (outside at 2.5 m), D floating 3 m above the patch.
		RemoveAllEnemies(GetPIEWorld());
		S->Cops.Reset();
		const FVector T = S->Ground + S->Dir * 120.f;
		S->Cops.Add(SpawnToughCop(T));                                                   // [0] T
		S->Cops.Add(SpawnToughCop(T + S->Side * 150.f));                                 // [1] A
		S->Cops.Add(SpawnToughCop(T - S->Side * 240.f));                                 // [2] B
		S->Cops.Add(SpawnToughCop(T + S->Dir * 270.f));                                  // [3] C
		S->Cops.Add(SpawnToughCop(T + S->Dir * 100.f + FVector(0.f, 0.f, 300.f)));       // [4] D, 3 m up
	});
	WaitMolotovIdleAndRecord(this, S);
	Step([this, S]()
	{
		UGSDebugLibrary::SetGodMode(GetPC(), false);
		S->PlayerHealthBefore = GetHealth(GetPlayerASC());
		S->bScheduleOk = true;
		S->Frames = 0;
	});
	WaitPatchesDone(this, S, 2, true);
	Step([this, S]()
	{
		UGSMolotovComponent* Molotov = GetMolotov();
		const int32 Patches = Molotov->GetPatchesLit() - S->PatchesBefore;
		TestTrue(FString::Printf(TEXT("Every frame on the exact schedule (the test's %.2f s interval; %d frames)"), Molotov->GetThrowInterval(), S->Frames), S->bScheduleOk);
		TestEqual(TEXT("Target T"), Molotov->GetLastTarget(), S->Cops[0].Get());
		TestEqual(TEXT("8 burns per patch (the first on landing, then one every burn interval for the duration: 4 s at 0.5 s, here 2 s at 0.25 s)"),
			Molotov->GetBurns() - S->BurnsBefore, 8 * Patches);
		const FString Names[] = { TEXT("T"), TEXT("A (1.5 m)"), TEXT("B (2.4 m)"), TEXT("C (2.7 m, outside)"), TEXT("D (3 m up, outside)") };
		const float Expect[] = { 32.f, 32.f, 32.f, 0.f, 0.f };
		for (int32 Index = 0; Index < 5; ++Index)
		{
			TestEqual(FString::Printf(TEXT("%s: %.0f per patch"), *Names[Index], Expect[Index]), MolotovLost(*S, Index), Expect[Index] * Patches, 0.01f);
		}
		TestEqual(TEXT("The player standing in the fire is unhurt"), GetHealth(GetPlayerASC()), S->PlayerHealthBefore, 0.01f);
		TestEqual(TEXT("Run stats count it as Molotov damage"), GetGameState()->GetRunStats()->GetDamageDealtBy(EGSDamageSource::Molotov) - S->SourceDamageBefore,
			96.f * Patches, 0.01f);
		UGSDebugLibrary::SetGodMode(GetPC(), true);

		// Power 1: 4.4 per burn, 262.5 cm (C still outside).
		UGSDebugLibrary::GrantUpgradeTo(GetPC(), TEXT("Molotov"), 1);
		TestEqual(TEXT("Power 1: 4.4 per burn"), Molotov->GetBurnDamage(), 4.4f, 0.0001f);
		TestEqual(TEXT("Power 1: radius 262.5"), Molotov->GetPatchRadius(), 262.5f, 0.01f);
	});
	WaitMolotovIdleAndRecord(this, S);
	WaitPatchesDone(this, S, 1);
	Step([this, S]()
	{
		// Tough cops have 100,000 HP, where a float step is about 0.008: eight burns of a fractional amount drift by a
		// few hundredths, so these allow 0.1.
		TestEqual(TEXT("Power 1: T takes 8 x 4.4"), MolotovLost(*S, 0), 35.2f, 0.1f);
		TestEqual(TEXT("Power 1: C still outside"), MolotovLost(*S, 3), 0.f, 0.01f);
		// An Epic pick (+2): power 3, 5.2 per burn, 287.5 cm: C (2.7 m) is inside now.
		UGSDebugLibrary::GrantUpgradeTo(GetPC(), TEXT("Molotov"), 1, EGSUpgradeRarity::Epic);
		TestEqual(TEXT("Power 3: 5.2 per burn"), GetMolotov()->GetBurnDamage(), 5.2f, 0.0001f);
		TestEqual(TEXT("Power 3: radius 287.5"), GetMolotov()->GetPatchRadius(), 287.5f, 0.01f);
	});
	WaitMolotovIdleAndRecord(this, S);
	WaitPatchesDone(this, S, 1);
	Step([this, S]()
	{
		TestEqual(TEXT("Power 3: T takes 8 x 5.2"), MolotovLost(*S, 0), 41.6f, 0.1f);
		TestEqual(TEXT("Power 3: C (2.7 m) burns now"), MolotovLost(*S, 3), 41.6f, 0.1f);
		TestEqual(TEXT("Power 3: D (3 m up) still doesn't"), MolotovLost(*S, 4), 0.f, 0.01f);

		// Paused with a patch burning: no burns, the patch doesn't age.
		RemoveAllEnemies(GetPIEWorld());
		S->Cops.Reset();
		S->Cops.Add(SpawnToughCop(S->Ground + S->Dir * 500.f));
	});
	WaitUntil(this, TEXT("a patch burning"), []() { return FindActivePatch() != nullptr; }, 20.0);
	Step([S]()
	{
		RecordMolotov(*S);
		const AGSFirePatch* Patch = FindActivePatch();
		S->AgeBefore = Patch ? Patch->GetAge() : -1.f;
		S->PatchBurnsBefore = Patch ? Patch->GetBurns() : -1;
		UGameplayStatics::SetGamePaused(GetPIEWorld(), true);
	});
	WaitRealSeconds(this, 1.0);
	Step([this, S]()
	{
		const AGSFirePatch* Patch = FindActivePatch();
		TestTrue(TEXT("Paused: the patch doesn't age"), Patch && FMath::IsNearlyEqual(Patch->GetAge(), S->AgeBefore));
		TestTrue(TEXT("Paused: no burns"), Patch && Patch->GetBurns() == S->PatchBurnsBefore && GetMolotov()->GetBurns() == S->BurnsBefore);
		TestEqual(TEXT("Paused: no damage"), MolotovLost(*S, 0), 0.f, 0.01f);
		UGameplayStatics::SetGamePaused(GetPIEWorld(), false);
		// A safe zone: the burning patch skips its burns, and nothing is thrown.
		GetPlayerASC()->AddLooseGameplayTag(GSGameplayTags::State_SafeZone);
		RecordMolotov(*S);
	});
	WaitWorldSeconds(this, 1.2 * MolotovBurnTimeScale); // 2.4 burn intervals
	Step([this, S]()
	{
		TestFalse(TEXT("Safe zone: it can't throw"), GetMolotov()->CanThrow());
		TestEqual(TEXT("Safe zone: no burns"), GetMolotov()->GetBurns(), S->BurnsBefore);
		TestEqual(TEXT("Safe zone: no damage"), MolotovLost(*S, 0), 0.f, 0.01f);
		GetPlayerASC()->RemoveLooseGameplayTag(GSGameplayTags::State_SafeZone);

		// DPS: one cop in the fire, then five.
		RemoveAllEnemies(GetPIEWorld());
		S->Cops.Reset();
		S->Cops.Add(SpawnToughCop(S->Ground + S->Dir * 500.f));
	});
	WaitMolotovIdleAndRecord(this, S);
	WaitPatchesDone(this, S, 1);
	Step([this, S]()
	{
		// DPS at the asset's times (a throw every 5 s, a patch burns 4 s); the damage per patch is the same in the copy.
		const float Lost = MolotovLost(*S, 0);
		const double AssetThrowInterval = MolotovTestThrowInterval / MolotovThrowTimeScale;
		const double AssetPatchDuration = MolotovTestPatchDuration / MolotovBurnTimeScale;
		AddInfo(FString::Printf(TEXT("DPS vs one enemy (power 3): %.1f (%.1f per patch, a throw every %.0f s; %.1f DPS while it burns)"),
			Lost / AssetThrowInterval, Lost, AssetThrowInterval, Lost / AssetPatchDuration));
		RemoveAllEnemies(GetPIEWorld());
		S->Cops.Reset();
		const FVector Center = S->Ground + S->Dir * 600.f;
		for (const FVector& Offset : { FVector::ZeroVector, S->Dir * 120.f, S->Dir * -120.f, S->Side * 120.f, S->Side * -120.f })
		{
			S->Cops.Add(SpawnToughCop(Center + Offset));
		}
	});
	WaitMolotovIdleAndRecord(this, S);
	WaitPatchesDone(this, S, 1);
	Step([this, S]()
	{
		float Lost = 0.f;
		for (int32 Index = 0; Index < S->Cops.Num(); ++Index)
		{
			Lost += MolotovLost(*S, Index);
		}
		TestEqual(TEXT("Five in the fire: all burn every tick"), Lost, 5.f * 8.f * GetMolotov()->GetBurnDamage(), 0.5f);
		AddInfo(FString::Printf(TEXT("DPS vs five enemies (power 3): %.1f (%.1f per patch)"), Lost / (MolotovTestThrowInterval / MolotovThrowTimeScale), Lost));

		// Its kill is the player's: a weak cop, Leech, a sure health orb.
		RemoveAllEnemies(GetPIEWorld());
		UGSDebugLibrary::GrantUpgradeTo(GetPC(), TEXT("Leech"), 1);
		GetGameMode()->SetHealthOrbDropChanceOverride(1.f);
		UGSDebugLibrary::SetGodMode(GetPC(), false);
		ApplyDamage(GetPlayerASC(), 10.f);
		UGSDebugLibrary::SetGodMode(GetPC(), true);
		S->PlayerHealthBefore = GetHealth(GetPlayerASC());
		GetPlayerCombo()->EndCombo(EGSComboEndReason::Reset);
		S->KillsBefore = GetGameState()->GetRunStats()->GetTotalKills();
		S->XPOrbsBefore = GetCashSubsystem()->GetNumXPOrbsDropped();
		S->HealthOrbsBefore = GetCashSubsystem()->GetNumHealthOrbsDropped();
		S->Weak = SpawnFrozenCop(S->Ground + S->Dir * 500.f);
		if (S->Weak.IsValid())
		{
			S->Weak->GetAbilitySystemComponent()->SetNumericAttributeBase(UGSAttributeSet::GetHealthAttribute(), 3.f);
		}
	});
	WaitUntil(this, TEXT("the fire to kill the cop"), [S]() { return !S->Weak.IsValid() || S->Weak->GetHealthComponent()->IsDead(); }, 20.0);
	Step([this, S]()
	{
		TestEqual(TEXT("Fire kill: counted in run stats"), GetGameState()->GetRunStats()->GetTotalKills(), S->KillsBefore + 1);
		TestEqual(TEXT("Fire kill: counts for the combo"), GetPlayerCombo()->GetComboCount(), 1);
		TestEqual(TEXT("Fire kill: an XP orb"), GetCashSubsystem()->GetNumXPOrbsDropped(), S->XPOrbsBefore + 1);
		TestEqual(TEXT("Fire kill: the health orb chance (1: one orb)"), GetCashSubsystem()->GetNumHealthOrbsDropped(), S->HealthOrbsBefore + 1);
		TestTrue(TEXT("Fire kill: a cash drop"), GetCashSubsystem()->GetNumActiveOfKind(EGSPickupKind::Cash) > 0);
		TestEqual(TEXT("Fire kill: Leech heals"), GetHealth(GetPlayerASC()), S->PlayerHealthBefore + 1.f, 0.01f);
		GetGameMode()->SetHealthOrbDropChanceOverride(0.f);
		RemoveAllEnemies(GetPIEWorld());
		S->Cops.Reset();
		S->Cops.Add(SpawnToughCop(S->Ground + S->Dir * 500.f));
	});

	// A new run with a patch burning: the patch and any bottle are gone, the weapon is gone.
	WaitUntil(this, TEXT("a patch burning"), []() { return FindActivePatch() != nullptr; }, 20.0);
	Step([this, S]()
	{
		GetGameMode()->RestartRunWithSeed(5101);
		GetGameMode()->SetRoundTimerPaused(true);
		GetPlayer()->TeleportTo(S->PlayerSpot, S->Dir.Rotation());
		TestEqual(TEXT("New run: no patch or bottle left"), NumThrownActive(), 0);
		RemoveAllEnemies(GetPIEWorld());
		S->Cops.Reset();
		S->Cops.Add(SpawnToughCop(S->Ground + S->Dir * 500.f));
		RecordMolotov(*S);
	});
	WaitWorldSeconds(this, 2.0 * MolotovThrowTimeScale);
	Step([this, S]()
	{
		UGSMolotovComponent* Molotov = GetMolotov();
		TestEqual(TEXT("New run: level 0"), Molotov->GetLevel(), 0);
		TestEqual(TEXT("New run: power 0"), Molotov->GetPower(), 0.f);
		TestEqual(TEXT("New run: no throws"), Molotov->GetThrows(), S->ThrowsBefore);
		TestEqual(TEXT("New run: no burns"), Molotov->GetBurns(), S->BurnsBefore);
		TestEqual(TEXT("New run: no patches"), Molotov->GetActivePatches().Num(), 0);
		TestEqual(TEXT("New run: a cop in range takes nothing"), MolotovLost(*S, 0), 0.f, 0.01f);
		GetGameMode()->SetHealthOrbDropChanceOverride(-1.f);
		GetGameMode()->SetMolotovSettingsOverride(nullptr);
		RestoreWorldSpeed();
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// Tomahawk (Prompt 52): flies out through every enemy on its line, then back to the player and through them again
// ---------------------------------------------------------------------------

namespace GSTests
{
	struct FTomahawkState
	{
		FVector PlayerSpot = FVector::ZeroVector;
		FVector Ground = FVector::ZeroVector;
		FVector Dir = FVector::ForwardVector;
		FVector Side = FVector::RightVector;
		TArray<TWeakObjectPtr<AGSEnemyCharacter>> Cops;
		TArray<float> HealthBefore;
		int32 ThrowsBefore = 0;
		int32 HitsBefore = 0;
		float SourceDamageBefore = 0.f;
		double SpawnedAt = 0.0;
		FVector FlyingAt = FVector::ZeroVector;
		bool bScheduleOk = true;
		int32 Frames = 0;
		TWeakObjectPtr<AStaticMeshActor> Wall;
		TWeakObjectPtr<AGSEnemyCharacter> Weak;
		float PlayerHealthBefore = 0.f;
		int32 KillsBefore = 0;
		int32 XPOrbsBefore = 0;
		int32 HealthOrbsBefore = 0;
	};

	/**
	 * The Tomahawk test's copy throws every 2.25 s instead of 3 s: out 18 m and back at 20 m/s takes about 1.8 s, so this
	 * still leaves a moment with no tomahawk in the air between throws. Fixed waits scale with it.
	 */
	constexpr float TomahawkTestInterval = 2.25f;
	constexpr double TomahawkTimeScale = TomahawkTestInterval / 3.0;

	bool TomahawkOnSchedule()
	{
		const UGSTomahawkComponent* Tomahawk = GetTomahawk();
		if (!Tomahawk || Tomahawk->GetBurstShots() == 0)
		{
			return true;
		}
		const double Elapsed = GetPIEWorld()->GetTimeSeconds() - Tomahawk->GetBurstStartTime();
		return Tomahawk->GetBurstShots() == 1 + FMath::FloorToInt(Elapsed / Tomahawk->GetThrowInterval() + 1e-6);
	}

	void RecordTomahawk(FTomahawkState& S)
	{
		S.HealthBefore.Reset();
		for (const TWeakObjectPtr<AGSEnemyCharacter>& Cop : S.Cops)
		{
			S.HealthBefore.Add(Cop.IsValid() ? GetHealth(Cop->GetAbilitySystemComponent()) : 0.f);
		}
		S.ThrowsBefore = GetTomahawk()->GetThrows();
		S.HitsBefore = GetTomahawk()->GetHitsDealt();
		S.SourceDamageBefore = GetGameState()->GetRunStats()->GetDamageDealtBy(EGSDamageSource::Tomahawk);
	}

	float TomahawkLost(const FTomahawkState& S, int32 Index)
	{
		const TWeakObjectPtr<AGSEnemyCharacter>& Cop = S.Cops[Index];
		return Cop.IsValid() ? S.HealthBefore[Index] - GetHealth(Cop->GetAbilitySystemComponent()) : -1.f;
	}

	/** Enqueue: wait until no tomahawk is in the air, then record. */
	void WaitTomahawksDownAndRecord(FAutomationTestBase* Test, TSharedRef<FTomahawkState> S)
	{
		WaitUntil(Test, TEXT("no tomahawk in the air"), []() { return GetTomahawk()->GetActiveTomahawks().Num() == 0; }, 20.0);
		Step([S]() { RecordTomahawk(*S); });
	}

	/** Enqueue: wait for Count more throws after the last record, all back. */
	void WaitThrowsBack(FAutomationTestBase* Test, TSharedRef<FTomahawkState> S, int32 Count, bool bCheckSchedule = false)
	{
		WaitUntil(Test, FString::Printf(TEXT("%d throw(s) back"), Count), [S, Count, bCheckSchedule]()
		{
			if (bCheckSchedule)
			{
				S->bScheduleOk &= TomahawkOnSchedule();
				++S->Frames;
			}
			return GetTomahawk()->GetThrows() >= S->ThrowsBefore + Count && GetTomahawk()->GetActiveTomahawks().Num() == 0;
		}, 30.0);
	}

	/** A line of Count tough frozen cops from Start along Dir, Spacing apart. */
	void SpawnCopLine(FTomahawkState& S, float Start, float Spacing, int32 Count)
	{
		for (int32 Index = 0; Index < Count; ++Index)
		{
			S.Cops.Add(SpawnToughCop(S.Ground + S.Dir * (Start + Spacing * Index)));
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSTomahawkTest, "BanditBaller.Upgrades.Tomahawk", GSTests::TestFlags)
bool FGSTomahawkTest::RunTest(const FString& Parameters)
{
	BeginPIE(this);
	TSharedRef<FTomahawkState> S = MakeShared<FTomahawkState>();

	// Data, a clear lane, the player near its start. Game time x4.
	Step([this, S]()
	{
		SpeedUpWorld(4.f);
		AGSGameMode* GameMode = GetGameMode();
		GameMode->SetRoundTimerPaused(true);
		GameMode->SetHealthOrbDropChanceOverride(0.f);
		UGSDebugLibrary::SetGodMode(GetPC(), true);

		const UGSTomahawkSettings* Settings = GameMode->GetTomahawkSettings();
		const UGSUpgradeData* Upgrade = UGSDebugLibrary::FindUpgradeData(TEXT("Tomahawk"));
		if (!TestNotNull(TEXT("DA_TomahawkSettings on BP_GSGameMode"), Settings) || !TestNotNull(TEXT("DA_Upgrade_Tomahawk"), Upgrade)
			|| !TestNotNull(TEXT("Tomahawk component on the character"), GetTomahawk()))
		{
			return;
		}
		TestEqual(TEXT("12 damage per hit"), Settings->Damage, 12.f);
		TestEqual(TEXT("A throw every 3 s"), Settings->ThrowInterval, 3.f);
		TestEqual(TEXT("18 m range"), Settings->Range, 1800.f);
		TestEqual(TEXT("Flies 18 m out"), Settings->Distance, 1800.f);
		TestEqual(TEXT("1 tomahawk"), Settings->BaseTomahawks, 1);
		TestEqual(TEXT("+1 tomahawk per 3 full power"), Settings->PowerPerTomahawk, 3.f);
		TestEqual(TEXT("+10% damage per power"), Settings->DamageBonusPerPower, 0.1f);
		TestEqual(TEXT("Tomahawks at power 0 / 2.9 / 3 / 5.9 / 6"), FString::Printf(TEXT("%d %d %d %d %d"), Settings->GetTomahawks(0.f), Settings->GetTomahawks(2.9f),
			Settings->GetTomahawks(3.f), Settings->GetTomahawks(5.9f), Settings->GetTomahawks(6.f)), FString(TEXT("1 1 2 2 3")));
		TestNotNull(TEXT("Damage effect (GE_Damage)"), Settings->DamageEffect.Get());
		TestTrue(TEXT("Tomahawk mesh and material"), Settings->TomahawkMesh && Settings->TomahawkMaterial);
		TestTrue(TEXT("Category Weapon"), Upgrade->Category == EGSUpgradeCategory::Weapon);
		TestEqual(TEXT("The first pick gives the weapon"), Upgrade->WeaponGivingPicks, 1);
		TestTrue(TEXT("Effect GE_Upgrade_Tomahawk"), Upgrade->Effect && Upgrade->Effect->IsChildOf(UGSUpgradeEffect_Tomahawk::StaticClass()));
		TestTrue(TEXT("In DA_UpgradePool"), GameMode->GetUpgradePool() && GameMode->GetUpgradePool()->Upgrades.Contains(Upgrade));
		TestEqual(TEXT("Card text, none owned"), Upgrade->GetFormattedDescription(0).ToString(), FString(TEXT("New weapon: throws a tomahawk that cuts through enemies and comes back.")));
		TestEqual(TEXT("Card text, owned"), Upgrade->GetFormattedDescription(1).ToString(), FString(TEXT("Makes the Tomahawk stronger and, in time, adds tomahawks.")));
		TestEqual(TEXT("Card line of a later Common pick"), Upgrade->FormatValueText(GameMode->GetUpgradePool()->GetPickValue(Upgrade, EGSUpgradeRarity::Common, 1)).ToString(),
			FString(TEXT("+10% Tomahawk damage")));
		TestEqual(TEXT("The card's +10% matches the settings"), Upgrade->GetDisplayScale() / 100.f, Settings->DamageBonusPerPower, 0.0001f);

		// From here on the test runs on a copy that throws every 2.25 s (the asset's 3 s is checked above).
		UGSTomahawkSettings* Copy = MakeWeaponSettingsCopy(Settings);
		if (!TestNotNull(TEXT("A test copy of DA_TomahawkSettings"), Copy))
		{
			return;
		}
		Copy->ThrowInterval = TomahawkTestInterval;
		GameMode->SetTomahawkSettingsOverride(Copy);
		TestEqual(TEXT("The test copy is in use"), GetTomahawk()->GetThrowInterval(), static_cast<double>(TomahawkTestInterval), 1e-6);

		FVector Lane;
		if (!TestTrue(TEXT("A clear lane in the town"), FindClearLane(2600.f, Lane, S->Dir)))
		{
			return;
		}
		S->Side = FVector(-S->Dir.Y, S->Dir.X, 0.f);
		S->PlayerSpot = Lane + S->Dir * 100.f;
		S->Ground = FVector(S->PlayerSpot.X, S->PlayerSpot.Y, 0.f);
		GetPlayer()->TeleportTo(S->PlayerSpot, S->Dir.Rotation());
		RemoveAllEnemies(GetPIEWorld());
		TestEqual(TEXT("gs.Upgrade.Grant Tomahawk"), UGSDebugLibrary::GrantUpgradeTo(GetPC(), TEXT("Tomahawk"), 1), 1);
		TestEqual(TEXT("Owned: level 1"), GetTomahawk()->GetLevel(), 1);
		TestEqual(TEXT("Power 0: one tomahawk"), GetTomahawk()->GetTomahawksPerThrow(), 1);
		TestEqual(TEXT("Power 0: 12 per hit"), GetTomahawk()->GetHitDamage(), 12.f, 0.0001f);
		S->Cops.Reset();
		RecordTomahawk(*S);
	});
	// No enemy: nothing is thrown and nothing banked.
	WaitWorldSeconds(this, 1.5 * TomahawkTimeScale); // half a throw interval
	Step([this, S]()
	{
		TestEqual(TEXT("No target: no throws"), GetTomahawk()->GetThrows(), S->ThrowsBefore);
		S->Cops.Add(SpawnToughCop(S->Ground + S->Dir * 400.f));
		S->SpawnedAt = GetPIEWorld()->GetTimeSeconds();
		RecordTomahawk(*S);
	});
	WaitUntil(this, TEXT("the first throw"), [S]() { return GetTomahawk()->GetThrows() > S->ThrowsBefore; }, 10.0);
	Step([this, S]()
	{
		const double Delay = GetPIEWorld()->GetTimeSeconds() - S->SpawnedAt;
		TestEqual(TEXT("One throw (nothing banked)"), GetTomahawk()->GetThrows(), S->ThrowsBefore + 1);
		TestTrue(FString::Printf(TEXT("The first throw comes at once (%.3f s)"), Delay), Delay < 0.3);
	});

	// One cop: hit once out and once back each throw. DPS against one enemy.
	WaitTomahawksDownAndRecord(this, S);
	WaitThrowsBack(this, S, 2);
	Step([this, S]()
	{
		const int32 Throws = GetTomahawk()->GetThrows() - S->ThrowsBefore;
		TestEqual(TEXT("One cop: 24 a throw (12 out, 12 back)"), TomahawkLost(*S, 0), 24.f * Throws, 0.01f);
		TestEqual(TEXT("One cop: two hits a throw"), GetTomahawk()->GetHitsDealt() - S->HitsBefore, 2 * Throws);
		// DPS at the asset's interval (3 s); the damage per throw is the same in the test copy.
		const double AssetInterval = TomahawkTestInterval / TomahawkTimeScale;
		AddInfo(FString::Printf(TEXT("DPS vs one enemy: %.1f (%.0f in %d throws, one every %.0f s)"), TomahawkLost(*S, 0) / (Throws * AssetInterval),
			TomahawkLost(*S, 0), Throws, AssetInterval));

		// A line of five, 3 m apart, and one cop 2.5 m beside the line.
		RemoveAllEnemies(GetPIEWorld());
		S->Cops.Reset();
		SpawnCopLine(*S, 400.f, 300.f, 5);                                         // [0..4]
		S->Cops.Add(SpawnToughCop(S->Ground + S->Dir * 700.f + S->Side * 250.f)); // [5] beside
	});
	WaitTomahawksDownAndRecord(this, S);
	Step([S]() { S->bScheduleOk = true; S->Frames = 0; });
	WaitThrowsBack(this, S, 2, true);
	Step([this, S]()
	{
		UGSTomahawkComponent* Tomahawk = GetTomahawk();
		const int32 Throws = Tomahawk->GetThrows() - S->ThrowsBefore;
		TestTrue(FString::Printf(TEXT("Every frame on the exact schedule (the test's %.2f s interval; %d frames)"), Tomahawk->GetThrowInterval(), S->Frames), S->bScheduleOk);
		TestEqual(TEXT("Thrown at the nearest"), Tomahawk->GetLastTargets().Num() == 1 ? Tomahawk->GetLastTargets()[0].Get() : nullptr, S->Cops[0].Get());
		float Lost = 0.f;
		for (int32 Index = 0; Index < 5; ++Index)
		{
			TestEqual(FString::Printf(TEXT("Line of five: cop %d hit once out and once back"), Index), TomahawkLost(*S, Index), 24.f * Throws, 0.01f);
			Lost += TomahawkLost(*S, Index);
		}
		TestEqual(TEXT("Beside the line: untouched"), TomahawkLost(*S, 5), 0.f, 0.01f);
		TestEqual(TEXT("Ten hits a throw"), Tomahawk->GetHitsDealt() - S->HitsBefore, 10 * Throws);
		TestEqual(TEXT("Run stats count it as Tomahawk damage"), GetGameState()->GetRunStats()->GetDamageDealtBy(EGSDamageSource::Tomahawk) - S->SourceDamageBefore, Lost, 0.01f);
		AddInfo(FString::Printf(TEXT("DPS vs a line of five (3 m apart): %.1f (%.0f in %d throws)"), Lost / (Throws * (TomahawkTestInterval / TomahawkTimeScale)), Lost, Throws));

		// A wall across the lane between cops 2 (1 m before it) and 3: it turns back there.
		const bool bAlongX = FMath::Abs(S->Dir.X) > FMath::Abs(S->Dir.Y);
		const FVector WallAt = S->Ground + S->Dir * 850.f + FVector(0.f, 0.f, 150.f);
		S->Wall = SpawnTestWall(WallAt, bAlongX ? FVector(0.2f, 6.f, 3.f) : FVector(6.f, 0.2f, 3.f));
		TestTrue(TEXT("A wall across the lane"), S->Wall.IsValid());
	});
	WaitTomahawksDownAndRecord(this, S);
	WaitThrowsBack(this, S, 1);
	Step([this, S]()
	{
		TestEqual(TEXT("Wall: cop 0 (in front) hit out and back"), TomahawkLost(*S, 0), 24.f, 0.01f);
		TestEqual(TEXT("Wall: cop 1 (in front) hit out and back"), TomahawkLost(*S, 1), 24.f, 0.01f);
		for (int32 Index = 2; Index < 5; ++Index)
		{
			TestEqual(FString::Printf(TEXT("Wall: cop %d (behind) untouched"), Index), TomahawkLost(*S, Index), 0.f, 0.01f);
		}
		if (S->Wall.IsValid())
		{
			S->Wall->Destroy();
		}

		// Power 1: 13.2 per hit, still one tomahawk.
		UGSDebugLibrary::GrantUpgradeTo(GetPC(), TEXT("Tomahawk"), 1);
		TestEqual(TEXT("Power 1: 13.2 per hit"), GetTomahawk()->GetHitDamage(), 13.2f, 0.0001f);
		TestEqual(TEXT("Power 1: one tomahawk"), GetTomahawk()->GetTomahawksPerThrow(), 1);
	});
	WaitTomahawksDownAndRecord(this, S);
	WaitThrowsBack(this, S, 1);
	Step([this, S]()
	{
		TestEqual(TEXT("Power 1: cop 0 takes 2 x 13.2"), TomahawkLost(*S, 0), 26.4f, 0.05f);
		TestEqual(TEXT("Power 1: the far cop too (no wall now)"), TomahawkLost(*S, 4), 26.4f, 0.05f);

		// An Epic pick (+2): power 3, x1.3, two tomahawks: at the nearest and the next nearest.
		UGSDebugLibrary::GrantUpgradeTo(GetPC(), TEXT("Tomahawk"), 1, EGSUpgradeRarity::Epic);
		TestEqual(TEXT("Power 3: 15.6 per hit"), GetTomahawk()->GetHitDamage(), 15.6f, 0.0001f);
		TestEqual(TEXT("Power 3: two tomahawks"), GetTomahawk()->GetTomahawksPerThrow(), 2);
	});
	WaitTomahawksDownAndRecord(this, S);
	WaitThrowsBack(this, S, 1);
	Step([this, S]()
	{
		UGSTomahawkComponent* Tomahawk = GetTomahawk();
		const TArray<TWeakObjectPtr<AGSEnemyCharacter>>& Targets = Tomahawk->GetLastTargets();
		TestTrue(TEXT("Power 3: two tomahawks, at the nearest and the next nearest"),
			Targets.Num() == 2 && Targets[0].Get() == S->Cops[0].Get() && Targets[1].Get() == S->Cops[1].Get());
		TestEqual(TEXT("Power 3: both pass cop 0, out and back (4 hits)"), TomahawkLost(*S, 0), 4.f * 15.6f, 0.05f);
		TestEqual(TEXT("Power 3: 20 hits a throw"), Tomahawk->GetHitsDealt() - S->HitsBefore, 20);

		// Its kill is the player's: a weak cop, Leech, a sure health orb.
		RemoveAllEnemies(GetPIEWorld());
		UGSDebugLibrary::GrantUpgradeTo(GetPC(), TEXT("Leech"), 1);
		GetGameMode()->SetHealthOrbDropChanceOverride(1.f);
		UGSDebugLibrary::SetGodMode(GetPC(), false);
		ApplyDamage(GetPlayerASC(), 10.f);
		UGSDebugLibrary::SetGodMode(GetPC(), true);
		S->PlayerHealthBefore = GetHealth(GetPlayerASC());
		GetPlayerCombo()->EndCombo(EGSComboEndReason::Reset);
		S->KillsBefore = GetGameState()->GetRunStats()->GetTotalKills();
		S->XPOrbsBefore = GetCashSubsystem()->GetNumXPOrbsDropped();
		S->HealthOrbsBefore = GetCashSubsystem()->GetNumHealthOrbsDropped();
		S->Weak = SpawnFrozenCop(S->Ground + S->Dir * 400.f);
		if (S->Weak.IsValid())
		{
			S->Weak->GetAbilitySystemComponent()->SetNumericAttributeBase(UGSAttributeSet::GetHealthAttribute(), 3.f);
		}
	});
	WaitUntil(this, TEXT("a tomahawk to kill the cop"), [S]() { return !S->Weak.IsValid() || S->Weak->GetHealthComponent()->IsDead(); }, 10.0);
	Step([this, S]()
	{
		TestEqual(TEXT("Tomahawk kill: counted in run stats"), GetGameState()->GetRunStats()->GetTotalKills(), S->KillsBefore + 1);
		TestEqual(TEXT("Tomahawk kill: counts for the combo"), GetPlayerCombo()->GetComboCount(), 1);
		TestEqual(TEXT("Tomahawk kill: an XP orb"), GetCashSubsystem()->GetNumXPOrbsDropped(), S->XPOrbsBefore + 1);
		TestEqual(TEXT("Tomahawk kill: the health orb chance (1: one orb)"), GetCashSubsystem()->GetNumHealthOrbsDropped(), S->HealthOrbsBefore + 1);
		TestTrue(TEXT("Tomahawk kill: a cash drop"), GetCashSubsystem()->GetNumActiveOfKind(EGSPickupKind::Cash) > 0);
		TestEqual(TEXT("Tomahawk kill: Leech heals"), GetHealth(GetPlayerASC()), S->PlayerHealthBefore + 1.f, 0.01f);
		GetGameMode()->SetHealthOrbDropChanceOverride(0.f);

		// Paused with a tomahawk in the air: it stays put, nothing is thrown.
		RemoveAllEnemies(GetPIEWorld());
		S->Cops.Reset();
		S->Cops.Add(SpawnToughCop(S->Ground + S->Dir * 400.f));
	});
	WaitUntil(this, TEXT("a tomahawk in the air"), []() { return GetTomahawk()->GetActiveTomahawks().Num() > 0; }, 10.0);
	Step([S]()
	{
		RecordTomahawk(*S);
		S->FlyingAt = GetTomahawk()->GetActiveTomahawks()[0]->GetActorLocation();
		UGameplayStatics::SetGamePaused(GetPIEWorld(), true);
	});
	WaitRealSeconds(this, 1.0);
	Step([this, S]()
	{
		const TArray<AGSTomahawk*> Active = GetTomahawk()->GetActiveTomahawks();
		TestTrue(TEXT("Paused: the tomahawk doesn't move"), Active.Num() > 0 && Active[0]->GetActorLocation().Equals(S->FlyingAt, 0.01f));
		TestEqual(TEXT("Paused: no throws"), GetTomahawk()->GetThrows(), S->ThrowsBefore);
		UGameplayStatics::SetGamePaused(GetPIEWorld(), false);

		// A new run with tomahawks in the air: they are gone, the weapon is gone.
		GetGameMode()->RestartRunWithSeed(5201);
		GetGameMode()->SetRoundTimerPaused(true);
		GetPlayer()->TeleportTo(S->PlayerSpot, S->Dir.Rotation());
		TestEqual(TEXT("New run: no tomahawk in the air"), GetTomahawk()->GetActiveTomahawks().Num(), 0);
		RemoveAllEnemies(GetPIEWorld());
		S->Cops.Reset();
		S->Cops.Add(SpawnToughCop(S->Ground + S->Dir * 400.f));
		RecordTomahawk(*S);
	});
	WaitWorldSeconds(this, 2.0 * TomahawkTimeScale);
	Step([this, S]()
	{
		UGSTomahawkComponent* Tomahawk = GetTomahawk();
		TestEqual(TEXT("New run: level 0"), Tomahawk->GetLevel(), 0);
		TestEqual(TEXT("New run: power 0"), Tomahawk->GetPower(), 0.f);
		TestEqual(TEXT("New run: no throws"), Tomahawk->GetThrows(), S->ThrowsBefore);
		TestEqual(TEXT("New run: a cop in range takes nothing"), TomahawkLost(*S, 0), 0.f, 0.01f);
		GetGameMode()->SetHealthOrbDropChanceOverride(-1.f);
		GetGameMode()->SetTomahawkSettingsOverride(nullptr);
		RestoreWorldSpeed();
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// Weapons checkpoint (Prompt 53): the full pool of seven weapons and the weapon-slot rules
// ---------------------------------------------------------------------------

namespace GSTests
{
	/** The index of a card in Offer, or INDEX_NONE: an unowned weapon while a slot is free, else an owned weapon. */
	int32 FindWeaponCardForCheckpoint(const TArray<FGSUpgradeChoice>& Offer, const UGSUpgradeComponent* Upgrades, int32 MaxWeapons)
	{
		const bool bSlotFree = Upgrades->GetOwnedWeapons().Num() < MaxWeapons;
		int32 Owned = INDEX_NONE;
		for (int32 Index = 0; Index < Offer.Num(); ++Index)
		{
			const UGSUpgradeData* Upgrade = Offer[Index].Upgrade;
			if (Upgrade && Upgrade->Category == EGSUpgradeCategory::Weapon)
			{
				if (Upgrades->GetStacks(Upgrade) == 0 && bSlotFree)
				{
					return Index;
				}
				Owned = Upgrades->GetStacks(Upgrade) > 0 && Owned == INDEX_NONE ? Index : Owned;
			}
		}
		return Owned;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSCheckpointSevenWeaponsTest, "BanditBaller.Checkpoint.SevenWeapons", GSTests::TestFlags)
bool FGSCheckpointSevenWeaponsTest::RunTest(const FString& Parameters)
{
	BeginPIE(this);
	Step([this]()
	{
		AGSGameMode* GameMode = GetGameMode();
		GameMode->SetRoundTimerPaused(true);
		const UGSUpgradePool* Pool = GameMode->GetUpgradePool();
		AGSPlayerState* PS = GetPC() ? GetPC()->GetPlayerState<AGSPlayerState>() : nullptr;
		UGSUpgradeComponent* Upgrades = GetPlayerUpgrades();
		if (!TestNotNull(TEXT("DA_UpgradePool"), Pool) || !TestNotNull(TEXT("Upgrade component"), Upgrades) || !PS)
		{
			return;
		}

		// 1) DA_UpgradePool holds every upgrade once, each in its category.
		struct FExpected
		{
			const TCHAR* Name;
			EGSUpgradeCategory Category;
			bool bLegendaryAbility;
		};
		const FExpected Expected[] = {
			{ TEXT("Damage"), EGSUpgradeCategory::StatBoost, false }, { TEXT("FireRate"), EGSUpgradeCategory::StatBoost, false },
			{ TEXT("ReloadSpeed"), EGSUpgradeCategory::StatBoost, false }, { TEXT("MoveSpeed"), EGSUpgradeCategory::StatBoost, false },
			{ TEXT("Magnet"), EGSUpgradeCategory::StatBoost, false }, { TEXT("BiggerMags"), EGSUpgradeCategory::StatBoost, false },
			{ TEXT("LoadedDice"), EGSUpgradeCategory::StatBoost, false },
			{ TEXT("ExtraJump"), EGSUpgradeCategory::Ability, false }, { TEXT("DashCharge"), EGSUpgradeCategory::Ability, false },
			{ TEXT("FloatingShield"), EGSUpgradeCategory::Ability, false }, { TEXT("PiercingRounds"), EGSUpgradeCategory::Ability, false },
			{ TEXT("Leech"), EGSUpgradeCategory::Ability, false }, { TEXT("PowderKeg"), EGSUpgradeCategory::Ability, false },
			{ TEXT("SecondWind"), EGSUpgradeCategory::Ability, true },
			{ TEXT("FloatingGun"), EGSUpgradeCategory::Weapon, false }, { TEXT("RazorCards"), EGSUpgradeCategory::Weapon, false },
			{ TEXT("BarbedWire"), EGSUpgradeCategory::Weapon, false }, { TEXT("Dynamite"), EGSUpgradeCategory::Weapon, false },
			{ TEXT("LuckyCoin"), EGSUpgradeCategory::Weapon, false }, { TEXT("Molotov"), EGSUpgradeCategory::Weapon, false },
			{ TEXT("Tomahawk"), EGSUpgradeCategory::Weapon, false },
		};
		TestEqual(TEXT("21 upgrades in DA_UpgradePool"), Pool->Upgrades.Num(), static_cast<int32>(UE_ARRAY_COUNT(Expected)));
		TArray<const UGSUpgradeData*> Weapons;
		for (const FExpected& E : Expected)
		{
			const UGSUpgradeData* Upgrade = UGSDebugLibrary::FindUpgradeData(E.Name);
			if (!TestNotNull(FString::Printf(TEXT("DA_Upgrade_%s"), E.Name), Upgrade))
			{
				continue;
			}
			int32 Count = 0;
			for (const UGSUpgradeData* InPool : Pool->Upgrades)
			{
				Count += InPool == Upgrade ? 1 : 0;
			}
			TestEqual(FString::Printf(TEXT("%s is in the pool once"), E.Name), Count, 1);
			const TCHAR* CategoryName = E.Category == EGSUpgradeCategory::StatBoost ? TEXT("Stat Boost") : E.Category == EGSUpgradeCategory::Ability ? TEXT("Ability") : TEXT("Weapon");
			TestTrue(FString::Printf(TEXT("%s is a %s"), E.Name, CategoryName), Upgrade->Category == E.Category);
			TestTrue(FString::Printf(TEXT("%s: Legendary ability %s"), E.Name, E.bLegendaryAbility ? TEXT("yes") : TEXT("no")), Upgrade->bLegendaryAbility == E.bLegendaryAbility);
			if (E.Category == EGSUpgradeCategory::Weapon)
			{
				Weapons.Add(Upgrade);
			}
		}
		for (const FString& Name : UGSDebugLibrary::GetUpgradeDataNames())
		{
			const UGSUpgradeData* Upgrade = UGSDebugLibrary::FindUpgradeData(Name);
			TestTrue(FString::Printf(TEXT("Every upgrade asset is in the pool: %s"), *Name), Upgrade && Pool->Upgrades.Contains(Upgrade));
		}
		TestEqual(TEXT("Seven weapons"), Weapons.Num(), 7);
		TestEqual(TEXT("MaxWeapons 3"), Pool->MaxWeapons, 3);
		TestEqual(TEXT("Three HUD weapon slots"), GetHUD() ? GetHUD()->GetWeaponSlotCount() : -1, 3);

		// 2) The roll itself, for each of the 35 sets of three owned weapons: the other four are never offered (offers and
		// first offers with their weapon card), and each owned one still is.
		FRandomStream Stream(5300);
		int32 Sets = 0, Rolls = 0, UnownedCards = 0, SetsMissingAnOwned = 0;
		for (int32 A = 0; A < Weapons.Num(); ++A)
		{
			for (int32 B = A + 1; B < Weapons.Num(); ++B)
			{
				for (int32 C = B + 1; C < Weapons.Num(); ++C)
				{
					const TSet<const UGSUpgradeData*> Owned = { Weapons[A], Weapons[B], Weapons[C] };
					auto GetStacks = [&Owned](const UGSUpgradeData* U) { return Owned.Contains(U) ? 1 : 0; };
					TMap<const UGSUpgradeData*, int32> OwnedCards;
					for (int32 Roll = 0; Roll < 200; ++Roll)
					{
						for (const FGSUpgradeChoice& Choice : Pool->RollOffer(Stream, GetStacks, Roll % 2 == 0))
						{
							if (Choice.Upgrade && Choice.Upgrade->Category == EGSUpgradeCategory::Weapon)
							{
								UnownedCards += Owned.Contains(Choice.Upgrade) ? 0 : 1;
								++OwnedCards.FindOrAdd(Choice.Upgrade);
							}
						}
						++Rolls;
					}
					SetsMissingAnOwned += OwnedCards.Num() == 3 ? 0 : 1;
					++Sets;
				}
			}
		}
		AddInfo(FString::Printf(TEXT("Roll: %d sets of three owned weapons, %d offers"), Sets, Rolls));
		TestEqual(TEXT("35 sets of three weapons"), Sets, 35);
		TestEqual(TEXT("Three owned: none of the other four is ever rolled"), UnownedCards, 0);
		TestEqual(TEXT("Three owned: each owned weapon is still rolled"), SetsMissingAnOwned, 0);

		// 3) Real runs, picking weapons whenever offered and rerolling every offer while rerolls last: never more than
		// MaxWeapons, and once three are owned no other weapon shows up, rerolls included.
		int32 RunsFull = 0, OffersAfterFull = 0, RerollsAfterFull = 0, UnownedAfterFull = 0, MostWeapons = 0;
		TArray<FString> RunLines;
		for (int32 Run = 0; Run < 8; ++Run)
		{
			GameMode->RestartRunWithSeed(5310 + Run);
			GameMode->SetRoundTimerPaused(true);
			TArray<FString> Picked;
			for (int32 OfferIndex = 0; OfferIndex < 40; ++OfferIndex)
			{
				GameMode->QueueUpgradeOfferForDebug(PS);
				while (true)
				{
					const bool bFull = Upgrades->GetOwnedWeapons().Num() >= Pool->MaxWeapons;
					for (const FGSUpgradeChoice& Choice : Upgrades->GetCurrentOffer())
					{
						const bool bUnownedWeapon = Choice.Upgrade && Choice.Upgrade->Category == EGSUpgradeCategory::Weapon && Upgrades->GetStacks(Choice.Upgrade) == 0;
						UnownedAfterFull += bFull && bUnownedWeapon ? 1 : 0;
					}
					// The run's rerolls are kept for once the slots are full (that is what this part checks).
					if (!bFull || Upgrades->GetRerollsLeft() == 0 || !GameMode->RerollUpgradeOffer(PS))
					{
						break;
					}
					++RerollsAfterFull;
				}
				OffersAfterFull += Upgrades->GetOwnedWeapons().Num() >= Pool->MaxWeapons ? 1 : 0;
				const int32 WeaponIndex = FindWeaponCardForCheckpoint(Upgrades->GetCurrentOffer(), Upgrades, Pool->MaxWeapons);
				const TArray<FGSUpgradeChoice> Offer = Upgrades->GetCurrentOffer();
				const int32 Pick = WeaponIndex != INDEX_NONE ? WeaponIndex : 0;
				if (Offer.IsValidIndex(Pick) && Offer[Pick].Upgrade->Category == EGSUpgradeCategory::Weapon && Upgrades->GetStacks(Offer[Pick].Upgrade) == 0)
				{
					Picked.Add(Offer[Pick].Upgrade->DisplayName.ToString());
				}
				GameMode->ChooseUpgrade(PS, Pick);
				MostWeapons = FMath::Max(MostWeapons, Upgrades->GetOwnedWeapons().Num());
			}
			RunsFull += Upgrades->GetOwnedWeapons().Num() == Pool->MaxWeapons ? 1 : 0;
			RunLines.Add(FString::Printf(TEXT("seed %d: %s"), 5310 + Run, *FString::Join(Picked, TEXT(", "))));
		}
		AddInfo(FString::Printf(TEXT("Real runs (weapons in pick order): %s"), *FString::Join(RunLines, TEXT("; "))));
		AddInfo(FString::Printf(TEXT("Real runs: %d of 8 filled all slots; %d offers and %d rerolls after the slots were full"), RunsFull, OffersAfterFull, RerollsAfterFull));
		TestEqual(TEXT("A run never holds more than MaxWeapons"), MostWeapons, Pool->MaxWeapons);
		TestEqual(TEXT("Every run filled its three slots"), RunsFull, 8);
		TestTrue(TEXT("Many offers after the slots were full"), OffersAfterFull >= 100);
		TestEqual(TEXT("Each run's three rerolls were used after the slots were full"), RerollsAfterFull, 24);
		TestEqual(TEXT("Slots full: no unowned weapon in any offer or reroll"), UnownedAfterFull, 0);

		// 4) The first offer of a run always has a weapon card, rerolls included, and over many runs every weapon is the
		// first offer's weapon at some point.
		int32 FirstOffers = 0, FirstWithout = 0;
		TMap<FString, int32> FirstWeapons;
		for (int32 Run = 0; Run < 48; ++Run)
		{
			GameMode->RestartRunWithSeed(5400 + Run);
			GameMode->SetRoundTimerPaused(true);
			GameMode->AwardXP(PS, 100.f, false);
			for (int32 Reroll = 0; Reroll <= 3; ++Reroll)
			{
				if (Reroll > 0 && !GameMode->RerollUpgradeOffer(PS))
				{
					break;
				}
				++FirstOffers;
				FirstWithout += OfferHasWeapon(Upgrades->GetCurrentOffer()) ? 0 : 1;
				for (const FGSUpgradeChoice& Choice : Upgrades->GetCurrentOffer())
				{
					if (Choice.Upgrade && Choice.Upgrade->Category == EGSUpgradeCategory::Weapon)
					{
						++FirstWeapons.FindOrAdd(Choice.Upgrade->DisplayName.ToString());
					}
				}
			}
			GameMode->ChooseUpgrade(PS, FirstNonWeaponCard(Upgrades->GetCurrentOffer()));
		}
		TArray<FString> Counts;
		for (const TPair<FString, int32>& Pair : FirstWeapons)
		{
			Counts.Add(FString::Printf(TEXT("%s %d"), *Pair.Key, Pair.Value));
		}
		AddInfo(FString::Printf(TEXT("First offers: %d (48 runs, 3 rerolls each); weapon cards: %s"), FirstOffers, *FString::Join(Counts, TEXT(", "))));
		TestEqual(TEXT("192 first offers"), FirstOffers, 192);
		TestEqual(TEXT("Every first offer (and its rerolls) has a weapon card"), FirstWithout, 0);
		TestEqual(TEXT("Every weapon came up as a first-offer weapon"), FirstWeapons.Num(), 7);
		GameMode->RestartRunWithSeed(5499);
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// Prompt 56: the player wears the Blender low-poly body (SK_LowPolyBody) on the skeleton the mannequins used, so every
// existing animation drives it; the robber's ski mask and loot bag are worn props.

namespace GSArtTests
{
	const TCHAR* LowPolyBodyPath = TEXT("/Game/Art/Placeholders/Characters/SK_LowPolyBody.SK_LowPolyBody");
	const TCHAR* MannequinSkeletonPath = TEXT("/Game/Characters/Mannequins/Meshes/SK_Mannequin.SK_Mannequin");
	const TCHAR* MannequinPhysicsPath = TEXT("/Game/Characters/Mannequins/Rigs/PA_Mannequin.PA_Mannequin");
	const TCHAR* UnarmedAnimPath = TEXT("/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed.ABP_Unarmed_C");

	void CheckPlayerMesh(FAutomationTestBase* Test, const TCHAR* Where)
	{
		const AGSCharacter* Player = GetPlayer();
		if (!Test->TestNotNull(*FString::Printf(TEXT("%s: player"), Where), Player))
		{
			return;
		}
		USkeletalMeshComponent* MeshComp = Player->GetMesh();
		const USkeletalMesh* Mesh = MeshComp ? MeshComp->GetSkeletalMeshAsset() : nullptr;
		if (!Test->TestNotNull(*FString::Printf(TEXT("%s: player mesh"), Where), Mesh))
		{
			return;
		}
		Test->TestEqual(*FString::Printf(TEXT("%s: the player's mesh is SK_LowPolyBody"), Where), Mesh->GetPathName(), FString(LowPolyBodyPath));
		Test->TestEqual(*FString::Printf(TEXT("%s: on the same skeleton as before (SK_Mannequin)"), Where),
			Mesh->GetSkeleton() ? Mesh->GetSkeleton()->GetPathName() : FString(), FString(MannequinSkeletonPath));
		Test->TestEqual(*FString::Printf(TEXT("%s: ragdoll physics asset PA_Mannequin"), Where),
			Mesh->GetPhysicsAsset() ? Mesh->GetPhysicsAsset()->GetPathName() : FString(), FString(MannequinPhysicsPath));
		Test->TestEqual(*FString::Printf(TEXT("%s: driven by the same animation blueprint (ABP_Unarmed)"), Where),
			MeshComp->GetAnimClass() ? MeshComp->GetAnimClass()->GetPathName() : FString(), FString(UnarmedAnimPath));
		Test->TestNotNull(*FString::Printf(TEXT("%s: the animation instance runs"), Where), MeshComp->GetAnimInstance());
		Test->TestEqual(*FString::Printf(TEXT("%s: six colour slots"), Where), MeshComp->GetNumMaterials(), 6);
		for (const FName Bone : { FName("hand_r"), FName("head"), FName("spine_04"), FName("foot_l") })
		{
			Test->TestTrue(*FString::Printf(TEXT("%s: has bone %s"), Where, *Bone.ToString()), MeshComp->GetBoneIndex(Bone) != INDEX_NONE);
		}
		// The animated pose is life-size: a root bone with a unit scale baked in (the Blender FBX trap, Prompt 56) would
		// shrink the body 100x as soon as the animation sets root's scale to 1.
		const float HeadAboveFoot = MeshComp->GetSocketLocation(FName("head")).Z - MeshComp->GetSocketLocation(FName("foot_l")).Z;
		Test->TestTrue(*FString::Printf(TEXT("%s: animated head %.0f cm above the foot (140-175)"), Where, HeadAboveFoot),
			HeadAboveFoot > 140.f && HeadAboveFoot < 175.f);
		Test->TestEqual(*FString::Printf(TEXT("%s: root bone scale 1 in the mesh's reference pose"), Where),
			GSMeshAttachments::GetRefPoseComponentTransform(Mesh, FName("root")).GetScale3D().X, 1.0, 0.001);

		const TArray<TObjectPtr<UStaticMeshComponent>>& Props = Player->GetMeshAttachmentComponents();
		Test->TestEqual(*FString::Printf(TEXT("%s: two worn props (ski mask, loot bag)"), Where), Props.Num(), 2);
		for (const UStaticMeshComponent* Prop : Props)
		{
			if (!Test->TestNotNull(*FString::Printf(TEXT("%s: prop"), Where), Prop))
			{
				continue;
			}
			const FString Name = Prop->GetStaticMesh() ? Prop->GetStaticMesh()->GetName() : FString();
			Test->TestTrue(*FString::Printf(TEXT("%s: %s attached to the body"), Where, *Name), Prop->GetAttachParent() == MeshComp);
			Test->TestEqual(*FString::Printf(TEXT("%s: %s has no collision"), Where, *Name),
				static_cast<int32>(Prop->GetCollisionEnabled()), static_cast<int32>(ECollisionEnabled::NoCollision));
			Test->TestTrue(*FString::Printf(TEXT("%s: %s is visible"), Where, *Name), Prop->IsVisible());
		}
		if (Props.Num() == 2 && Props[0] && Props[1])
		{
			Test->TestEqual(*FString::Printf(TEXT("%s: the ski mask follows the head"), Where), Props[0]->GetAttachSocketName(), FName("head"));
			Test->TestEqual(*FString::Printf(TEXT("%s: the loot bag follows the chest"), Where), Props[1]->GetAttachSocketName(), FName("spine_04"));
			// Worn on the body: the mask at head height, the bag behind the back.
			const FVector Head = MeshComp->GetSocketLocation(FName("head"));
			Test->TestTrue(*FString::Printf(TEXT("%s: the mask is at the head"), Where), FVector::Dist(Props[0]->Bounds.Origin, Head) < 25.f);
			const FVector Chest = MeshComp->GetSocketLocation(FName("spine_04"));
			const float BehindBy = -FVector::DotProduct(Props[1]->Bounds.Origin - Chest, Player->GetActorForwardVector());
			Test->TestTrue(*FString::Printf(TEXT("%s: the bag is on the back (%.0f cm behind the chest)"), Where, BehindBy), BehindBy > 10.f);
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSArtPlayerMeshTest, "BanditBaller.Art.PlayerMesh", GSTests::TestFlags)
bool FGSArtPlayerMeshTest::RunTest(const FString& Parameters)
{
	BeginPIE(this);
	Step([this]() { GSArtTests::CheckPlayerMesh(this, TEXT("Town")); });
	EndPIE();
	WaitUntil(this, TEXT("PIE to end"), []() { return GetPIEWorld() == nullptr; }, 15.0);
	BeginPIE(this, HubMap);
	Step([this]() { GSArtTests::CheckPlayerMesh(this, TEXT("Hub")); });
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// Prompt 57: the two cops (Beat Cop, Patrol Officer) wear the low-poly body with their own colours and props, set
// through UGSEnemyData (SlotMaterials, MeshAttachments, the gun from Weapon->Mesh).

namespace GSCopLooksTests
{
	const TCHAR* LowPolyBodyPath = TEXT("/Game/Art/Placeholders/Characters/SK_LowPolyBody.SK_LowPolyBody");
	const TCHAR* UnarmedAnimPath = TEXT("/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed.ABP_Unarmed_C");

	struct FCopExpectation
	{
		const TCHAR* Type;
		const TCHAR* DisplayName;
		/** Props by mesh name -> the bone they follow. */
		TArray<TPair<FString, FName>> Props;
		/** Gun mesh name (empty = no gun). */
		FString Gun;
	};

	/** A cop of Type 6 m in front of the player, AI and movement stopped. */
	AGSEnemyCharacter* SpawnStillCop(const TCHAR* Type, float SideOffset)
	{
		const AGSCharacter* Player = GetPlayer();
		const float HalfHeight = Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		const FVector Ground = Player->GetActorLocation() - FVector(0.f, 0.f, HalfHeight)
			+ Player->GetActorForwardVector() * 600.f + Player->GetActorRightVector() * SideOffset;
		AGSEnemyCharacter* Cop = AGSEnemyCharacter::SpawnEnemy(GetPIEWorld(), UGSDebugLibrary::FindEnemyData(Type), Ground, Player->GetActorLocation());
		if (!Cop)
		{
			return nullptr;
		}
		if (AAIController* AIC = Cast<AAIController>(Cop->GetController()))
		{
			if (UBrainComponent* Brain = AIC->GetBrainComponent())
			{
				Brain->StopLogic(TEXT("Cop looks test"));
			}
			AIC->StopMovement();
		}
		Cop->GetCharacterMovement()->DisableMovement();
		return Cop;
	}

	void CheckCop(FAutomationTestBase* Test, AGSEnemyCharacter* Cop, const FCopExpectation& Expect)
	{
		if (!Test->TestNotNull(*FString::Printf(TEXT("%s spawned"), Expect.Type), Cop))
		{
			return;
		}
		const UGSEnemyData* Data = Cop->GetEnemyData();
		if (!Test->TestNotNull(*FString::Printf(TEXT("%s has enemy data"), Expect.Type), Data))
		{
			return;
		}
		Test->TestEqual(*FString::Printf(TEXT("%s: display name"), Expect.Type), Data->DisplayName.ToString(), FString(Expect.DisplayName));

		USkeletalMeshComponent* MeshComp = Cop->GetMesh();
		const USkeletalMesh* Mesh = MeshComp->GetSkeletalMeshAsset();
		Test->TestEqual(*FString::Printf(TEXT("%s: wears SK_LowPolyBody"), Expect.Type), Mesh ? Mesh->GetPathName() : FString(), FString(LowPolyBodyPath));
		Test->TestEqual(*FString::Printf(TEXT("%s: today's animations (ABP_Unarmed)"), Expect.Type),
			MeshComp->GetAnimClass() ? MeshComp->GetAnimClass()->GetPathName() : FString(), FString(UnarmedAnimPath));

		// One dynamic material per slot, made from that slot's entry in SlotMaterials, each with TelegraphAmount.
		const TArray<FName> SlotNames = MeshComp->GetMaterialSlotNames();
		const TArray<TObjectPtr<UMaterialInstanceDynamic>>& Materials = Cop->GetBodyMaterials();
		Test->TestEqual(*FString::Printf(TEXT("%s: a body material for each of the 6 slots"), Expect.Type), Materials.Num(), 6);
		for (int32 Slot = 0; Slot < Materials.Num() && Slot < SlotNames.Num(); ++Slot)
		{
			const UMaterialInstanceDynamic* MID = Materials[Slot];
			const TObjectPtr<UMaterialInterface>* Entry = Data->SlotMaterials.Find(SlotNames[Slot]);
			Test->TestTrue(*FString::Printf(TEXT("%s: slot %s has its own material"), Expect.Type, *SlotNames[Slot].ToString()), Entry && *Entry);
			Test->TestTrue(*FString::Printf(TEXT("%s: slot %s uses it"), Expect.Type, *SlotNames[Slot].ToString()),
				MID && Entry && MID->Parent == Entry->Get() && MeshComp->GetMaterial(Slot) == MID);
			float Telegraph = -1.f;
			Test->TestTrue(*FString::Printf(TEXT("%s: slot %s has TelegraphAmount (0 at rest)"), Expect.Type, *SlotNames[Slot].ToString()),
				MID && MID->GetScalarParameterValue(FHashedMaterialParameterInfo(FName("TelegraphAmount")), Telegraph) && Telegraph == 0.f);
		}

		// Props: the cap on the head, the baton in the hand; no collision.
		const TArray<TObjectPtr<UStaticMeshComponent>>& Props = Cop->GetMeshAttachmentComponents();
		Test->TestEqual(*FString::Printf(TEXT("%s: %d prop(s)"), Expect.Type, Expect.Props.Num()), Props.Num(), Expect.Props.Num());
		for (const TPair<FString, FName>& Want : Expect.Props)
		{
			const TObjectPtr<UStaticMeshComponent>* Found = Props.FindByPredicate([&Want](const UStaticMeshComponent* Prop)
			{
				return Prop && Prop->GetStaticMesh() && Prop->GetStaticMesh()->GetName() == Want.Key;
			});
			if (!Test->TestNotNull(*FString::Printf(TEXT("%s: wears %s"), Expect.Type, *Want.Key), Found))
			{
				continue;
			}
			const UStaticMeshComponent* Prop = *Found;
			Test->TestTrue(*FString::Printf(TEXT("%s: %s on the body"), Expect.Type, *Want.Key), Prop->GetAttachParent() == MeshComp);
			Test->TestEqual(*FString::Printf(TEXT("%s: %s follows %s"), Expect.Type, *Want.Key, *Want.Value.ToString()), Prop->GetAttachSocketName(), Want.Value);
			Test->TestEqual(*FString::Printf(TEXT("%s: %s has no collision"), Expect.Type, *Want.Key),
				static_cast<int32>(Prop->GetCollisionEnabled()), static_cast<int32>(ECollisionEnabled::NoCollision));
			Test->TestTrue(*FString::Printf(TEXT("%s: %s is visible"), Expect.Type, *Want.Key), Prop->IsVisible());
			const FVector Bone = MeshComp->GetSocketLocation(Want.Value);
			Test->TestTrue(*FString::Printf(TEXT("%s: %s sits at its bone (%.0f cm)"), Expect.Type, *Want.Key, FVector::Dist(Prop->Bounds.Origin, Bone)),
				FVector::Dist(Prop->Bounds.Origin, Bone) < 45.f);
		}
		if (Expect.Props.ContainsByPredicate([](const TPair<FString, FName>& P) { return P.Value == FName("head"); }))
		{
			const TObjectPtr<UStaticMeshComponent>* Cap = Props.FindByPredicate([](const UStaticMeshComponent* Prop) { return Prop && Prop->GetAttachSocketName() == FName("head"); });
			if (Cap && *Cap)
			{
				Test->TestTrue(*FString::Printf(TEXT("%s: the cap is on top of the head"), Expect.Type),
					(*Cap)->Bounds.Origin.Z > MeshComp->GetSocketLocation(FName("head")).Z);
			}
		}

		// The gun comes from the weapon data, not from a second attachment.
		UStaticMeshComponent* Gun = Cop->GetWeaponMeshComponent();
		const UStaticMesh* GunMesh = Gun ? Gun->GetStaticMesh() : nullptr;
		Test->TestEqual(*FString::Printf(TEXT("%s: gun"), Expect.Type), GunMesh ? GunMesh->GetName() : FString(), Expect.Gun);
		if (GunMesh && Data->Weapon)
		{
			Test->TestEqual(*FString::Printf(TEXT("%s: the gun is in the hand socket"), Expect.Type), Gun->GetAttachSocketName(), Data->Weapon->AttachSocket);
			Test->TestTrue(*FString::Printf(TEXT("%s: the muzzle is near the gun"), Expect.Type),
				FVector::Dist(Cop->GetMuzzleLocation(), Gun->Bounds.Origin) < 100.f);
		}
	}

	/** Every slot's TelegraphAmount equals Value. */
	bool AllTelegraph(const AGSEnemyCharacter* Cop, float Value)
	{
		for (const UMaterialInstanceDynamic* MID : Cop->GetBodyMaterials())
		{
			float Telegraph = -1.f;
			if (!MID || !MID->GetScalarParameterValue(FHashedMaterialParameterInfo(FName("TelegraphAmount")), Telegraph) || !FMath::IsNearlyEqual(Telegraph, Value))
			{
				return false;
			}
		}
		return Cop->GetBodyMaterials().Num() > 0;
	}

	struct FState
	{
		TWeakObjectPtr<AGSEnemyCharacter> BeatCop;
		TWeakObjectPtr<AGSEnemyCharacter> PatrolOfficer;
		// Prompt 59b: the Patrol Officer has no aim laser; watched through its aim and its burst.
		bool bLaserSeen = false;
		int32 ShotsBefore = 0;
	};

	/** The Patrol Officer's ranged attack (aim + burst) is still running. */
	bool IsRangedAttackActive(const AGSEnemyCharacter* Cop)
	{
		const UAbilitySystemComponent* ASC = Cop ? Cop->GetAbilitySystemComponent() : nullptr;
		if (!ASC)
		{
			return false;
		}
		for (const FGameplayAbilitySpec& Spec : ASC->GetActivatableAbilities())
		{
			if (Spec.IsActive() && Spec.Ability && Spec.Ability->GetAssetTags().HasTag(GSGameplayTags::Ability_Attack_Ranged))
			{
				return true;
			}
		}
		return false;
	}

	int32 CountEnemyShotsFired()
	{
		const UGSProjectileSubsystem* Projectiles = GetPIEWorld() ? GetPIEWorld()->GetSubsystem<UGSProjectileSubsystem>() : nullptr;
		return Projectiles ? Projectiles->GetNumFired() : 0;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSEnemiesCopLooksTest, "BanditBaller.Enemies.CopLooks", GSTests::TestFlags)
bool FGSEnemiesCopLooksTest::RunTest(const FString& Parameters)
{
	using namespace GSCopLooksTests;
	TSharedRef<FState> S = MakeShared<FState>();
	BeginPIE(this);
	Step([this, S]()
	{
		RemoveAllEnemies(GetPIEWorld());
		if (AGSGameMode* GameMode = GetGameMode())
		{
			GameMode->SetRoundTimerPaused(true);
		}
		GetPlayerASC()->AddLooseGameplayTag(GSGameplayTags::State_Invulnerable); // the cops' attacks below hurt nobody
		S->BeatCop = SpawnStillCop(TEXT("BeatCop"), -200.f);
		S->PatrolOfficer = SpawnStillCop(TEXT("PatrolOfficer"), 200.f);
	});
	WaitUntil(this, TEXT("both cops"), [S]() { return S->BeatCop.IsValid() && S->PatrolOfficer.IsValid(); }, 5.0);
	Step([this, S]()
	{
		FCopExpectation Beat{ TEXT("BeatCop"), TEXT("Beat Cop"), { { TEXT("SM_PoliceCap"), FName("head") }, { TEXT("SM_PoliceBaton"), FName("hand_r") } }, FString() };
		FCopExpectation Patrol{ TEXT("PatrolOfficer"), TEXT("Patrol Officer"), { { TEXT("SM_PoliceCap"), FName("head") } }, TEXT("SM_PatrolCarbine") };
		CheckCop(this, S->BeatCop.Get(), Beat);
		CheckCop(this, S->PatrolOfficer.Get(), Patrol);

		// Neither cop is dressed like the robber: different top and trousers.
		const AGSCharacter* Player = GetPlayer();
		for (const AGSEnemyCharacter* Cop : { S->BeatCop.Get(), S->PatrolOfficer.Get() })
		{
			if (!Cop)
			{
				continue;
			}
			for (const FName Slot : { FName("Top"), FName("Trousers") })
			{
				const int32 Index = Player->GetMesh()->GetMaterialIndex(Slot);
				const UMaterialInterface* Robber = Player->GetMesh()->GetMaterial(Index);
				const UMaterialInterface* Mine = Cop->GetMesh()->GetMaterial(Cop->GetMesh()->GetMaterialIndex(Slot));
				const UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(Mine);
				TestTrue(*FString::Printf(TEXT("%s: %s is not the robber's"), *Cop->GetEnemyData()->DisplayName.ToString(), *Slot.ToString()),
					Index != INDEX_NONE && MID && MID->Parent != Robber);
			}
		}
		if (S->BeatCop.IsValid() && S->PatrolOfficer.IsValid())
		{
			const UMaterialInterface* BeatTop = S->BeatCop->GetEnemyData()->SlotMaterials.FindRef(FName("Top"));
			const UMaterialInterface* PatrolTop = S->PatrolOfficer->GetEnemyData()->SlotMaterials.FindRef(FName("Top"));
			TestTrue(TEXT("The two cops wear different tops"), BeatTop && PatrolTop && BeatTop != PatrolTop);
		}

		// The wind-ups still glow on the new body. The Patrol Officer has no aim laser (Prompt 59b): its warning is the glow.
		TestTrue(TEXT("Beat Cop: no glow at rest"), S->BeatCop.IsValid() && AllTelegraph(S->BeatCop.Get(), 0.f));
		TestTrue(TEXT("Beat Cop: the melee wind-up starts"), S->BeatCop.IsValid()
			&& S->BeatCop->GetAbilitySystemComponent()->TryActivateAbilitiesByTag(FGameplayTagContainer(GSGameplayTags::Ability_Attack_Melee)));
		TestTrue(TEXT("Beat Cop: telegraphing"), S->BeatCop.IsValid() && S->BeatCop->IsTelegraphing());
		TestTrue(TEXT("Beat Cop: every body slot glows (TelegraphAmount 1)"), S->BeatCop.IsValid() && AllTelegraph(S->BeatCop.Get(), 1.f));

		TestNull(TEXT("DA_Enemy_PatrolOfficer: no AimLaserMaterial"), S->PatrolOfficer.IsValid() ? S->PatrolOfficer->GetEnemyData()->AimLaserMaterial.Get() : nullptr);
		TestTrue(TEXT("Patrol Officer: no laser at rest"), S->PatrolOfficer.IsValid() && S->PatrolOfficer->GetAimLaserComponent()->bHiddenInGame);
		S->ShotsBefore = CountEnemyShotsFired();
		TestTrue(TEXT("Patrol Officer: the aim starts"), S->PatrolOfficer.IsValid()
			&& S->PatrolOfficer->GetAbilitySystemComponent()->TryActivateAbilitiesByTag(FGameplayTagContainer(GSGameplayTags::Ability_Attack_Ranged)));
		TestTrue(TEXT("Patrol Officer: every body slot glows while aiming"), S->PatrolOfficer.IsValid() && AllTelegraph(S->PatrolOfficer.Get(), 1.f));
		S->bLaserSeen |= S->PatrolOfficer.IsValid() && !S->PatrolOfficer->GetAimLaserComponent()->bHiddenInGame;
	});
	// The wind-ups end: the glow goes back to 0. Every frame of the Patrol Officer's aim and burst: no laser.
	WaitUntil(this, TEXT("the glow and the burst to end"), [S]()
	{
		if (S->PatrolOfficer.IsValid() && !S->PatrolOfficer->GetAimLaserComponent()->bHiddenInGame)
		{
			S->bLaserSeen = true;
		}
		return S->BeatCop.IsValid() && S->PatrolOfficer.IsValid() && AllTelegraph(S->BeatCop.Get(), 0.f) && AllTelegraph(S->PatrolOfficer.Get(), 0.f)
			&& !IsRangedAttackActive(S->PatrolOfficer.Get());
	}, 5.0);
	Step([this, S]()
	{
		TestEqual(TEXT("Patrol Officer: the burst fired its 4 bolts"), CountEnemyShotsFired() - S->ShotsBefore, 4);
		TestFalse(TEXT("Patrol Officer: no laser during its aim or its burst"), S->bLaserSeen);
		GetPlayerASC()->RemoveLooseGameplayTag(GSGameplayTags::State_Invulnerable);
		RemoveAllEnemies(GetPIEWorld());
	});
	EndPIE();
	return true;
}


// ---------------------------------------------------------------------------
// Prompt 58: enemy shots are dodgeable projectiles (AGSProjectile, bEnemyShot) aimed at where the player is when each
// shot is fired, and a generated wave is at most MaxRangedShare (40%) ranged.

namespace GSEnemyShotTests
{
	/** Up in the air over the town centre, clear of every building (the ceiling is at 75 m). */
	const FVector ShotTestBase(0.f, 0.f, 4500.f);

	UGSEnemyData* GSpreadless = nullptr;

	/** A copy of the Patrol Officer whose carbine has no spread (every shot flies straight at the aim point). */
	UGSEnemyData* MakeSpreadlessOfficer()
	{
		const UGSEnemyData* Real = UGSDebugLibrary::FindEnemyData(TEXT("PatrolOfficer"));
		if (!Real || !Real->Weapon)
		{
			return nullptr;
		}
		UGSEnemyData* Copy = DuplicateObject<UGSEnemyData>(Real, GetTransientPackage());
		UGSWeaponData* Gun = DuplicateObject<UGSWeaponData>(Real->Weapon.Get(), GetTransientPackage());
		Gun->HipSpread = 0.f;
		Copy->Weapon = Gun;
		Copy->AddToRoot();
		Gun->AddToRoot();
		return Copy;
	}

	void ReleaseSpreadless()
	{
		if (GSpreadless)
		{
			if (GSpreadless->Weapon)
			{
				GSpreadless->Weapon->RemoveFromRoot();
			}
			GSpreadless->RemoveFromRoot();
			GSpreadless = nullptr;
		}
	}

	/** The player floats (flying, no gravity) at Location with zero velocity. */
	void HoldPlayerAt(const FVector& Location)
	{
		AGSCharacter* Player = GetPlayer();
		Player->GetCharacterMovement()->SetMovementMode(MOVE_Flying);
		Player->GetCharacterMovement()->StopMovementImmediately();
		Player->SetActorLocation(Location, false, nullptr, ETeleportType::TeleportPhysics);
	}

	/** An enemy of Data floating at Location (capsule centre), brain stopped, facing the player. */
	AGSEnemyCharacter* SpawnStillEnemy(UGSEnemyData* Data, const FVector& Location)
	{
		const float HalfHeight = GetDefault<AGSEnemyCharacter>()->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		AGSEnemyCharacter* Enemy = AGSEnemyCharacter::SpawnEnemy(GetPIEWorld(), Data, Location - FVector(0.f, 0.f, HalfHeight + 2.f),
			GetPlayer()->GetActorLocation());
		if (!Enemy)
		{
			return nullptr;
		}
		if (AAIController* AIC = Cast<AAIController>(Enemy->GetController()))
		{
			if (UBrainComponent* Brain = AIC->GetBrainComponent())
			{
				Brain->StopLogic(TEXT("Enemy shot test"));
			}
			AIC->StopMovement();
		}
		Enemy->GetCharacterMovement()->DisableMovement();
		Enemy->SetActorRotation((GetPlayer()->GetActorLocation() - Enemy->GetActorLocation()).GetSafeNormal2D().Rotation());
		return Enemy;
	}

	bool FireBurst(AGSEnemyCharacter* Shooter)
	{
		return Shooter && Shooter->GetAbilitySystemComponent()->TryActivateAbilitiesByTag(FGameplayTagContainer(GSGameplayTags::Ability_Attack_Ranged));
	}

	bool IsFiring(const AGSEnemyCharacter* Shooter)
	{
		return Shooter && Shooter->GetAbilitySystemComponent()->HasMatchingGameplayTag(GSGameplayTags::State_Attacking);
	}

	TArray<AGSProjectile*> GetEnemyShots()
	{
		TArray<AGSProjectile*> Shots;
		if (UGSProjectileSubsystem* Projectiles = GetProjectiles())
		{
			for (AGSProjectile* Projectile : Projectiles->GetActiveProjectiles())
			{
				if (Projectile && Projectile->IsEnemyShot())
				{
					Shots.Add(Projectile);
				}
			}
		}
		return Shots;
	}

	void SetPlayerHealth(float Health)
	{
		GetPlayerASC()->SetNumericAttributeBase(UGSAttributeSet::GetHealthAttribute(), Health);
	}

	struct FState
	{
		TWeakObjectPtr<AGSEnemyCharacter> Shooter;
		TWeakObjectPtr<AGSEnemyCharacter> Blocker;
		TWeakObjectPtr<AStaticMeshActor> Wall;
		TWeakObjectPtr<AGSProjectile> Shot;
		FVector ShotLocation = FVector::ZeroVector;
		float Health = 0.f;
		float BlockerHealth = 0.f;
		int32 Fired = 0;
		int32 HitTargets = 0;
		int32 HitWorld = 0;
		int32 Blocked = 0;
		double FiredAt = 0.0;
		double HitAt = 0.0;
		double MoveStart = 0.0;
		FVector MoveFrom = FVector::ZeroVector;
		TArray<FString> Report;
	};

	/** Counters before a burst. */
	void Mark(const TSharedRef<FState>& S)
	{
		UGSProjectileSubsystem* Projectiles = GetProjectiles();
		S->Health = GetHealth(GetPlayerASC());
		S->Fired = Projectiles->GetNumFired();
		S->HitTargets = Projectiles->GetNumHitTargets();
		S->HitWorld = Projectiles->GetNumHitWorld();
		S->Blocked = GetPlayerShields() ? GetPlayerShields()->GetHitsBlocked() : 0;
	}

	/** Enqueue: wait until the shooter's burst is over and no enemy shot is in flight. */
	void WaitBurstDone(FAutomationTestBase* Test, const TSharedRef<FState>& S)
	{
		WaitUntil(Test, TEXT("the burst to end and its shots to land"), [S]()
		{
			return !IsFiring(S->Shooter.Get()) && GetEnemyShots().IsEmpty();
		}, 10.0);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSEnemiesDodgeableShotsTest, "BanditBaller.Enemies.DodgeableShots", GSTests::TestFlags)
bool FGSEnemiesDodgeableShotsTest::RunTest(const FString& Parameters)
{
	using namespace GSEnemyShotTests;
	TSharedRef<FState> S = MakeShared<FState>();
	BeginPIE(this);
	Step([this, S]()
	{
		// Flight times are measured in game time, so x2 (Prompt 60; was x1) checks the same: a frame is about 0.02 s of game
		// time, well inside the 0.08 s tolerance.
		SpeedUpWorld(2.f);
		GetGameMode()->SetRoundTimerPaused(true);
		GetGameMode()->SetHealthOrbDropChanceOverride(0.f);
		UGSDebugLibrary::SetGodMode(GetPC(), false);
		RemoveAllEnemies(GetPIEWorld());
		GSpreadless = MakeSpreadlessOfficer();
		const UGSEnemyData* Real = UGSDebugLibrary::FindEnemyData(TEXT("PatrolOfficer"));
		if (TestNotNull(TEXT("Spreadless Patrol Officer copy"), GSpreadless) && TestNotNull(TEXT("Patrol Officer data"), Real))
		{
			TestTrue(TEXT("The Patrol Officer is a ranged type"), Real->bRanged);
			TestFalse(TEXT("The Beat Cop is not"), UGSDebugLibrary::FindEnemyData(TEXT("BeatCop"))->bRanged);
			TestEqual(TEXT("DA_PatrolCarbine: shots fly at 2,800 cm/s"), Real->Weapon->ProjectileSpeed, 2800.f, 0.01f);
			TestNotNull(TEXT("DA_PatrolCarbine: a bolt mesh"), Real->Weapon->ProjectileMesh.Get());
			TestNotNull(TEXT("DA_PatrolCarbine: a bolt material"), Real->Weapon->ProjectileMaterial.Get());
			TestNotNull(TEXT("DA_PatrolCarbine: an impact effect"), Real->Weapon->ProjectileImpactEffect.Get());
			TestEqual(TEXT("Damage per shot unchanged (7)"), Real->Weapon->Damage, 7.f, 0.01f);
			TestEqual(TEXT("Burst unchanged (4)"), Real->BurstCount, 4);
			TestEqual(TEXT("Aim warning unchanged (0.4 s)"), Real->AimTelegraphTime, 0.4f, 0.001f);
		}
	});

	// Flight time at 15, 20 and 25 m, standing still: no damage on the frame a shot is fired; it lands distance / speed
	// later; all four shots of a spreadless burst hit.
	for (const float Distance : { 1500.f, 2000.f, 2500.f })
	{
		Step([this, S, Distance]()
		{
			HoldPlayerAt(ShotTestBase + FVector(Distance, 0.f, 0.f));
			SetPlayerHealth(GetMaxHealth(GetPlayerASC()));
			S->Shooter = SpawnStillEnemy(GSpreadless, ShotTestBase);
			Mark(S);
			TestTrue(*FString::Printf(TEXT("%.0f m: the Patrol Officer starts a burst"), Distance / 100.f), FireBurst(S->Shooter.Get()));
		});
		WaitUntil(this, TEXT("the first shot"), [S]() { return !GetEnemyShots().IsEmpty(); }, 5.0);
		Step([this, S, Distance]()
		{
			S->FiredAt = GetPIEWorld()->GetTimeSeconds();
			TestEqual(*FString::Printf(TEXT("%.0f m: no damage on the frame the shot is fired"), Distance / 100.f), GetHealth(GetPlayerASC()), S->Health, 0.01f);
			const TArray<AGSProjectile*> Shots = GetEnemyShots();
			TestTrue(*FString::Printf(TEXT("%.0f m: the shot is a visible bolt"), Distance / 100.f),
				Shots.Num() == 1 && !Shots[0]->IsHidden() && Shots[0]->GetMesh()->GetStaticMesh() != nullptr);
			if (Shots.Num() == 1)
			{
				TestEqual(*FString::Printf(TEXT("%.0f m: it flies at 2,800 cm/s"), Distance / 100.f), Shots[0]->GetVelocity().Size(), 2800.0, 1.0);
			}
		});
		WaitUntil(this, TEXT("the first hit"), [S]() { return GetHealth(GetPlayerASC()) < S->Health - 0.01f; }, 5.0);
		Step([this, S, Distance]()
		{
			S->HitAt = GetPIEWorld()->GetTimeSeconds();
			const double Flight = S->HitAt - S->FiredAt;
			// Muzzle to the front of the capsule: a little under the distance.
			const double Expected = (Distance - 80.0) / 2800.0;
			TestTrue(*FString::Printf(TEXT("%.0f m: the shot took %.3f s (about %.3f s)"), Distance / 100.f, Flight, Expected),
				Flight > Expected - 0.08 && Flight < Expected + 0.08);
			S->Report.Add(FString::Printf(TEXT("[shot] %.0f m: %.3f s to arrive; a walking player (900 cm/s) moves %.1f m meanwhile"),
				Distance / 100.f, Flight, Flight * 900.0 / 100.0));
		});
		WaitBurstDone(this, S);
		Step([this, S, Distance]()
		{
			UGSProjectileSubsystem* Projectiles = GetProjectiles();
			TestEqual(*FString::Printf(TEXT("%.0f m: 4 shots fired"), Distance / 100.f), Projectiles->GetNumFired() - S->Fired, 4);
			TestEqual(*FString::Printf(TEXT("%.0f m: standing still, all 4 hit (no spread)"), Distance / 100.f), Projectiles->GetNumHitTargets() - S->HitTargets, 4);
			TestEqual(*FString::Printf(TEXT("%.0f m: 7 damage each"), Distance / 100.f), S->Health - GetHealth(GetPlayerASC()), 28.f, 0.01f);
			RemoveAllEnemies(GetPIEWorld());
		});
	}

	// Moving sideways at walking speed (900 cm/s) at 20 m with the real carbine (spread included): every shot lands
	// where the player was, so the whole burst misses.
	Step([this, S]()
	{
		HoldPlayerAt(ShotTestBase + FVector(2000.f, -800.f, 0.f));
		SetPlayerHealth(GetMaxHealth(GetPlayerASC()));
		S->Shooter = SpawnStillEnemy(UGSDebugLibrary::FindEnemyData(TEXT("PatrolOfficer")), ShotTestBase);
		Mark(S);
		S->MoveStart = GetPIEWorld()->GetTimeSeconds();
		S->MoveFrom = GetPlayer()->GetActorLocation();
		TestTrue(TEXT("Sidestep: the burst starts"), FireBurst(S->Shooter.Get()));
	});
	WaitUntil(this, TEXT("the burst to end while the player walks sideways"), [S]()
	{
		// Every frame: the player is where steady walking at 900 cm/s puts them.
		const double Elapsed = GetPIEWorld()->GetTimeSeconds() - S->MoveStart;
		GetPlayer()->SetActorLocation(S->MoveFrom + FVector(0.f, 900.0 * Elapsed, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
		return Elapsed > 0.5 && !IsFiring(S->Shooter.Get()) && GetEnemyShots().IsEmpty();
	}, 10.0);
	Step([this, S]()
	{
		UGSProjectileSubsystem* Projectiles = GetProjectiles();
		TestEqual(TEXT("Sidestep: 4 shots fired"), Projectiles->GetNumFired() - S->Fired, 4);
		TestEqual(TEXT("Sidestep: none hit"), Projectiles->GetNumHitTargets() - S->HitTargets, 0);
		TestEqual(TEXT("Sidestep: no Health lost"), GetHealth(GetPlayerASC()), S->Health, 0.01f);
		RemoveAllEnemies(GetPIEWorld());

		// Cover: a wall between them stops every shot.
		HoldPlayerAt(ShotTestBase + FVector(2000.f, 0.f, 0.f));
		S->Wall = SpawnTestWall(ShotTestBase + FVector(1000.f, 0.f, 0.f), FVector(0.5f, 6.f, 6.f));
		S->Shooter = SpawnStillEnemy(GSpreadless, ShotTestBase);
		Mark(S);
		TestTrue(TEXT("Cover: the burst starts"), FireBurst(S->Shooter.Get()));
	});
	WaitBurstDone(this, S);
	Step([this, S]()
	{
		UGSProjectileSubsystem* Projectiles = GetProjectiles();
		TestEqual(TEXT("Cover: all 4 shots stopped by the wall"), Projectiles->GetNumHitWorld() - S->HitWorld, 4);
		TestEqual(TEXT("Cover: none reached the player"), Projectiles->GetNumHitTargets() - S->HitTargets, 0);
		TestEqual(TEXT("Cover: no Health lost"), GetHealth(GetPlayerASC()), S->Health, 0.01f);
		if (S->Wall.IsValid())
		{
			S->Wall->Destroy();
		}
		RemoveAllEnemies(GetPIEWorld());

		// Another enemy in the line of fire: the shots fly through it and hit the player.
		S->Blocker = SpawnStillEnemy(UGSDebugLibrary::FindEnemyData(TEXT("BeatCop")), ShotTestBase + FVector(1000.f, 0.f, 0.f));
		S->Shooter = SpawnStillEnemy(GSpreadless, ShotTestBase);
		S->BlockerHealth = S->Blocker.IsValid() ? GetHealth(S->Blocker->GetAbilitySystemComponent()) : 0.f;
		Mark(S);
		TestTrue(TEXT("Through a cop: the burst starts"), FireBurst(S->Shooter.Get()));
	});
	WaitBurstDone(this, S);
	Step([this, S]()
	{
		UGSProjectileSubsystem* Projectiles = GetProjectiles();
		TestEqual(TEXT("Through a cop: all 4 reach the player"), Projectiles->GetNumHitTargets() - S->HitTargets, 4);
		TestTrue(TEXT("Through a cop: the cop in between is untouched"), S->Blocker.IsValid()
			&& FMath::IsNearlyEqual(GetHealth(S->Blocker->GetAbilitySystemComponent()), S->BlockerHealth));
		TestEqual(TEXT("Through a cop: the player took 28"), S->Health - GetHealth(GetPlayerASC()), 28.f, 0.01f);
		RemoveAllEnemies(GetPIEWorld());

		// Dash invulnerability (State.Invulnerable, what the dash's i-frames grant) comes first: no shield is used.
		SetPlayerHealth(GetMaxHealth(GetPlayerASC()));
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("FloatingShield"), TEXT("2") });
		GetPlayerShields()->ResetShields();
		GetPlayerASC()->AddLooseGameplayTag(GSGameplayTags::State_Invulnerable);
		S->Shooter = SpawnStillEnemy(GSpreadless, ShotTestBase);
		Mark(S);
		TestTrue(TEXT("I-frames: the burst starts"), FireBurst(S->Shooter.Get()));
	});
	WaitBurstDone(this, S);
	Step([this, S]()
	{
		TestEqual(TEXT("I-frames: no Health lost"), GetHealth(GetPlayerASC()), S->Health, 0.01f);
		TestEqual(TEXT("I-frames: no shield used"), GetPlayerShields()->GetHitsBlocked() - S->Blocked, 0);
		TestEqual(TEXT("I-frames: both shields still ready"), GetPlayerShields()->GetNumReady(), 2);
		GetPlayerASC()->RemoveLooseGameplayTag(GSGameplayTags::State_Invulnerable);
		RemoveAllEnemies(GetPIEWorld());

		// Floating Shields: each shot is its own hit and uses its own shield; the rest come off Health.
		S->Shooter = SpawnStillEnemy(GSpreadless, ShotTestBase);
		Mark(S);
		TestTrue(TEXT("Shields: the burst starts"), FireBurst(S->Shooter.Get()));
	});
	WaitBurstDone(this, S);
	Step([this, S]()
	{
		TestEqual(TEXT("Shields: two shots blocked, one shield each"), GetPlayerShields()->GetHitsBlocked() - S->Blocked, 2);
		TestEqual(TEXT("Shields: none left ready"), GetPlayerShields()->GetNumReady(), 0);
		TestEqual(TEXT("Shields: the other two took 14 Health"), S->Health - GetHealth(GetPlayerASC()), 14.f, 0.01f);
		RemoveAllEnemies(GetPIEWorld());

		// Second Wind: a shot that would kill uses it (30% Health, invulnerable), so the rest of the burst does nothing.
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("SecondWind") });
		SetPlayerHealth(5.f);
		S->Shooter = SpawnStillEnemy(GSpreadless, ShotTestBase);
		Mark(S);
		TestTrue(TEXT("Second Wind: the burst starts"), FireBurst(S->Shooter.Get()));
	});
	WaitBurstDone(this, S);
	Step([this, S]()
	{
		const float Max = GetMaxHealth(GetPlayerASC());
		TestFalse(TEXT("Second Wind: the player survived"), GetPlayer()->GetHealthComponent()->IsDead());
		TestEqual(TEXT("Second Wind: used up"), GetAttr(UGSAttributeSet::GetSecondWindsAttribute()), 0.f, 0.001f);
		TestEqual(TEXT("Second Wind: back at 30% (the later shots hit invulnerability)"), GetHealth(GetPlayerASC()), FMath::RoundToFloat(Max * 0.3f), 0.01f);
		RemoveAllEnemies(GetPIEWorld());

		// The game pause stops shots in flight.
		SetPlayerHealth(Max);
		S->Shooter = SpawnStillEnemy(GSpreadless, ShotTestBase);
		Mark(S);
		FireBurst(S->Shooter.Get());
	});
	WaitUntil(this, TEXT("a shot in flight"), [S]() { return !GetEnemyShots().IsEmpty(); }, 5.0);
	Step([this, S]()
	{
		const TArray<AGSProjectile*> Shots = GetEnemyShots();
		S->Shot = Shots.IsEmpty() ? nullptr : Shots[0];
		S->ShotLocation = S->Shot.IsValid() ? S->Shot->GetActorLocation() : FVector::ZeroVector;
		UGameplayStatics::SetGamePaused(GetPIEWorld(), true);
	});
	WaitRealSeconds(this, 0.3);
	Step([this, S]()
	{
		TestTrue(TEXT("Paused: the shot is still in the air"), S->Shot.IsValid() && S->Shot->IsEnemyShot());
		TestTrue(TEXT("Paused: it hasn't moved"), S->Shot.IsValid() && S->Shot->GetActorLocation().Equals(S->ShotLocation, 0.1));
		TestEqual(TEXT("Paused: no Health lost"), GetHealth(GetPlayerASC()), S->Health, 0.01f);
		UGameplayStatics::SetGamePaused(GetPIEWorld(), false);
	});
	WaitBurstDone(this, S);
	Step([this, S]()
	{
		TestTrue(TEXT("Unpaused: the shots landed"), GetHealth(GetPlayerASC()) < S->Health);
		RemoveAllEnemies(GetPIEWorld());

		// A new run removes the shots in flight.
		S->Shooter = SpawnStillEnemy(GSpreadless, ShotTestBase);
		FireBurst(S->Shooter.Get());
	});
	WaitUntil(this, TEXT("a shot in flight"), [S]() { return !GetEnemyShots().IsEmpty(); }, 5.0);
	Step([this, S]()
	{
		RemoveAllEnemies(GetPIEWorld()); // the shooter too, so nothing fires after the restart
		GetGameMode()->RestartRunWithSeed(58);
		TestEqual(TEXT("New run: no enemy shot in flight"), GetEnemyShots().Num(), 0);
		for (const FString& Line : S->Report)
		{
			AddInfo(Line);
		}
		GetPlayer()->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
		GetGameMode()->SetHealthOrbDropChanceOverride(-1.f);
		ReleaseSpreadless();
		RestoreWorldSpeed();
	});
	EndPIE();
	return true;
}

namespace GSRangedCapTests
{
	/** "8 BeatCop, 4 PatrolOfficer (33% ranged)" */
	FString DescribeWave(const TArray<UGSEnemyData*>& Wave)
	{
		int32 Ranged = 0;
		for (const UGSEnemyData* Data : Wave)
		{
			Ranged += Data && Data->bRanged ? 1 : 0;
		}
		return FString::Printf(TEXT("%d BeatCop, %d PatrolOfficer (%.0f%% ranged)"), Wave.Num() - Ranged, Ranged, UGSWaveDirector::GetRangedShare(Wave) * 100.f);
	}

	/** "8 specials: 4 Patrol Officer, 3 Shield, 1 Heavy (50% ranged)", in pool order. */
	FString DescribeSpecials(const TArray<TObjectPtr<UGSEnemyData>>& Specials, const TArray<TObjectPtr<UGSEnemyData>>& Pool)
	{
		FString Text;
		TArray<UGSEnemyData*> Plain;
		for (const TObjectPtr<UGSEnemyData>& Data : Specials)
		{
			Plain.Add(Data);
		}
		for (const UGSEnemyData* Type : Pool)
		{
			int32 Count = 0;
			for (const UGSEnemyData* Data : Plain)
			{
				Count += Data == Type ? 1 : 0;
			}
			if (Count > 0 && Type)
			{
				Text += FString::Printf(TEXT("%s%d %s"), Text.IsEmpty() ? TEXT("") : TEXT(", "), Count, *Type->DisplayName.ToString());
			}
		}
		return FString::Printf(TEXT("%d specials: %s (%.0f%% ranged)"), Plain.Num(), Text.IsEmpty() ? TEXT("none") : *Text,
			UGSWaveDirector::GetRangedShare(Plain) * 100.f);
	}

	float SpentOn(const TArray<TObjectPtr<UGSEnemyData>>& Specials)
	{
		float Spent = 0.f;
		for (const UGSEnemyData* Data : Specials)
		{
			Spent += Data ? Data->SpawnCost : 0.f;
		}
		return Spent;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSRoundRangedCapTest, "BanditBaller.Round.RangedCap", GSTests::TestFlags)
bool FGSRoundRangedCapTest::RunTest(const FString& Parameters)
{
	using namespace GSRangedCapTests;
	BeginPIE(this);
	Step([this]()
	{
		AGSGameMode* GameMode = GetGameMode();
		GameMode->SetRoundTimerPaused(true);
		UGSWaveDirector* Director = GameMode->GetWaveDirector();
		const UGSWaveSettings& Settings = Director->GetSettings();
		const UGSCrowdSettings* Crowd = GameMode->GetCrowdSettings();
		// Prompt 64b: half of a round's specials may be ranged (the specials only), one budget point per 25 light cops.
		TestEqual(TEXT("DA_WaveSettings: MaxRangedShare 0.5"), Settings.MaxRangedShare, 0.5f, 0.0001f);
		TestEqual(TEXT("DA_WaveSettings: one specials budget point per 25 light cops"), Settings.CrowdPerBudgetPoint, 25.f, 0.0001f);
		const UGSEnemyData* Grenadier = UGSDebugLibrary::FindEnemyData(TEXT("DA_Enemy_Grenadier"));
		TestTrue(TEXT("DA_Enemy_Grenadier: at most 4 alive"), Grenadier && Grenadier->MaxAliveOfType == 4);
		if (!TestNotNull(TEXT("DA_CrowdSettings"), Crowd))
		{
			return;
		}

		// The purchase rule itself (Prompt 58), on the old two-type pool and budgets (5 + 5 x round): rounds 6-30 over 10
		// seeds, never above the share, and the budget is still spent.
		TArray<TObjectPtr<UGSEnemyData>> OldPool;
		OldPool.Add(UGSDebugLibrary::FindEnemyData(TEXT("BeatCop")));
		OldPool.Add(UGSDebugLibrary::FindEnemyData(TEXT("PatrolOfficer")));
		int32 Waves = 0;
		int32 WithRanged = 0;
		float HighestShare = 0.f;
		for (int32 Seed = 1; Seed <= 10; ++Seed)
		{
			for (int32 Round = 6; Round <= 30; ++Round)
			{
				GameMode->RestartRunWithSeed(5800 + Seed);
				TArray<UGSEnemyData*> Wave;
				float Left = 0.f;
				const float Budget = 5.f + 5.f * Round;
				UGSWaveDirector::PurchaseWave(GetPC(), OldPool, Budget, Round, Settings.MaxGeneratedEnemies, Wave, &Left, Settings.MaxRangedShare);
				const float Share = UGSWaveDirector::GetRangedShare(Wave);
				HighestShare = FMath::Max(HighestShare, Share);
				WithRanged += Share > 0.f ? 1 : 0;
				++Waves;
				if (Share > Settings.MaxRangedShare + 0.0001f)
				{
					AddError(FString::Printf(TEXT("Seed %d round %d: %s is above the ranged share"), 5800 + Seed, Round, *DescribeWave(Wave)));
				}
				const float Cheapest = OldPool[0] ? OldPool[0]->GetMinArrivalCost() : 1.f; // the Beat Cop: not ranged
				if (Wave.Num() < Settings.MaxGeneratedEnemies && Left >= Cheapest)
				{
					AddError(FString::Printf(TEXT("Seed %d round %d: %.1f of budget left that a non-ranged enemy could use"), 5800 + Seed, Round, Left));
				}
			}
		}
		TestEqual(TEXT("250 purchases checked"), Waves, 250);
		TestTrue(TEXT("Ranged enemies are still bought"), WithRanged > 200);
		AddInfo(FString::Printf(TEXT("[wave] the purchase rule, rounds 6-30, 10 seeds: highest ranged share %.0f%%"), HighestShare * 100.f));

		// Prompt 64b: the cap holds only while a non-ranged type can take the budget. A ranged-only pool spends it all.
		TArray<TObjectPtr<UGSEnemyData>> RangedOnly;
		RangedOnly.Add(OldPool[1]);
		TArray<UGSEnemyData*> AllRanged;
		UGSWaveDirector::PurchaseWave(GetPC(), RangedOnly, 100.f, 10, 200, AllRanged, nullptr, Settings.MaxRangedShare);
		TestEqual(TEXT("A ranged-only pool spends its whole budget (nothing else could take it)"), AllRanged.Num(),
			FMath::FloorToInt32(100.f / OldPool[1]->SpawnCost + KINDA_SMALL_NUMBER));

		// The real rounds 6-30, 10 seeds: the specials are bought with crowd / 25, spend it, are never more than half ranged
		// and never hold more of a type than may be alive at once.
		int32 RealWaves = 0;
		int32 RealWithRanged = 0;
		float HighestReal = 0.f;
		TMap<const UGSEnemyData*, int32> MostOfType;
		for (int32 Seed = 1; Seed <= 10; ++Seed)
		{
			GameMode->RestartRunWithSeed(5800 + Seed);
			GameMode->SetRoundTimerPaused(true);
			for (int32 Round = 6; Round <= 30; ++Round)
			{
				TArray<TObjectPtr<UGSEnemyData>> Specials;
				TArray<uint8> Cops;
				Director->BuildRoundWave(Round, Specials, nullptr, nullptr, &Cops);
				++RealWaves;
				const float Budget = Settings.GetSpecialsBudget(Cops.Num());
				if (!FMath::IsNearlyEqual(Budget, Crowd->GetCopsForRound(Round) / 25.f, 0.001f))
				{
					AddError(FString::Printf(TEXT("Seed %d round %d: budget %.2f, not light cops / 25"), 5800 + Seed, Round, Budget));
				}
				TArray<UGSEnemyData*> Plain;
				TMap<const UGSEnemyData*, int32> ByType;
				for (UGSEnemyData* Data : Specials)
				{
					Plain.Add(Data);
					++ByType.FindOrAdd(Data);
				}
				const float Share = UGSWaveDirector::GetRangedShare(Plain);
				HighestReal = FMath::Max(HighestReal, Share);
				RealWithRanged += Share > 0.f ? 1 : 0;
				if (Share > Settings.MaxRangedShare + 0.0001f)
				{
					AddError(FString::Printf(TEXT("Seed %d round %d: %s, more than half ranged"), 5800 + Seed, Round, *DescribeSpecials(Specials, Settings.EnemyPool)));
				}
				for (const TPair<const UGSEnemyData*, int32>& Type : ByType)
				{
					MostOfType.FindOrAdd(Type.Key) = FMath::Max(MostOfType.FindRef(Type.Key), Type.Value);
					if (Type.Key && Type.Key->MaxAliveOfType > 0 && Type.Value > Type.Key->MaxAliveOfType)
					{
						AddError(FString::Printf(TEXT("Seed %d round %d: %d %s, above its alive limit %d"), 5800 + Seed, Round, Type.Value,
							*Type.Key->DisplayName.ToString(), Type.Key->MaxAliveOfType));
					}
				}
				// The budget rule: within the budget, and what is left can't buy a type no cap holds back.
				float CheapestFree = TNumericLimits<float>::Max();
				for (const UGSEnemyData* Data : Settings.EnemyPool)
				{
					if (Data && Data->MinRound <= Round && !Data->bRanged && Data->MaxAliveOfType <= 0 && !Data->HasWaveShareLimit())
					{
						CheapestFree = FMath::Min(CheapestFree, Data->GetMinArrivalCost());
					}
				}
				const float Spent = SpentOn(Specials);
				if (Spent > Budget + 0.001f || (Specials.Num() < Settings.MaxGeneratedEnemies && Budget - Spent >= CheapestFree - 0.001f))
				{
					AddError(FString::Printf(TEXT("Seed %d round %d: spent %.1f of %.1f (%s)"), 5800 + Seed, Round, Spent, Budget, *DescribeSpecials(Specials, Settings.EnemyPool)));
				}
			}
		}
		TestEqual(TEXT("Real rounds 6-30: 250 rounds checked"), RealWaves, 250);
		TestTrue(TEXT("...ranged specials are still bought"), RealWithRanged > 200);
		for (const TPair<const UGSEnemyData*, int32>& Type : MostOfType)
		{
			AddInfo(FString::Printf(TEXT("[wave] real rounds 6-30, 10 seeds: at most %d %s in a round"), Type.Value, Type.Key ? *Type.Key->DisplayName.ToString() : TEXT("?")));
		}
		AddInfo(FString::Printf(TEXT("[wave] real rounds 6-30, 10 seeds: highest ranged share of the specials %.0f%% (cap %.0f%%)"), HighestReal * 100.f,
			Settings.MaxRangedShare * 100.f));

		// The size cap never cuts a round short up to round 35, and the same seed gives the same rounds.
		GameMode->RestartRunWithSeed(5801);
		GameMode->SetRoundTimerPaused(true);
		int32 MostSpecials = 0;
		for (int32 Round = 1; Round <= 35; ++Round)
		{
			TArray<TObjectPtr<UGSEnemyData>> Specials;
			Director->BuildRoundWave(Round, Specials);
			MostSpecials = FMath::Max(MostSpecials, Specials.Num());
		}
		TestTrue(*FString::Printf(TEXT("Rounds 1-35: at most %d specials, under MaxGeneratedEnemies %d"), MostSpecials, Settings.MaxGeneratedEnemies),
			MostSpecials < Settings.MaxGeneratedEnemies);
		TArray<TObjectPtr<UGSEnemyData>> SameA, SameB;
		GameMode->RestartRunWithSeed(5801);
		Director->BuildRoundWave(20, SameA);
		GameMode->RestartRunWithSeed(5801);
		Director->BuildRoundWave(20, SameB);
		TestTrue(TEXT("The same seed gives the same round 20"), SameA == SameB && SameA.Num() > 0);

		// The report: the specials of rounds 5, 10, 20 and 30 (seed 5801).
		GameMode->RestartRunWithSeed(5801);
		GameMode->SetRoundTimerPaused(true);
		for (const int32 Round : { 5, 10, 20, 30 })
		{
			TArray<TObjectPtr<UGSEnemyData>> Specials;
			TArray<uint8> Cops;
			Director->BuildRoundWave(Round, Specials, nullptr, nullptr, &Cops);
			AddInfo(FString::Printf(TEXT("[wave] seed 5801 round %d (%d light cops, budget %.0f): %s"), Round, Cops.Num(), Settings.GetSpecialsBudget(Cops.Num()),
				*DescribeSpecials(Specials, Settings.EnemyPool)));
		}

		// The director's own round 7 follows the cap too (its queued and telegraphing specials).
		UGSDebugLibrary::SetGodMode(GetPC(), true);
		GameMode->RestartRunWithSeed(5899);
		GameMode->SetRound(7);
		GameMode->AdvancePhase(); // Combat
		TArray<UGSEnemyData*> Queued;
		for (UGSEnemyData* Data : Director->GetSpawnQueue())
		{
			Queued.Add(Data);
		}
		for (const FGSPendingSpawn& Pending : Director->GetPendingSpawns())
		{
			Queued.Add(Pending.EnemyData);
		}
		const FGSRoundWave* Round7 = Director->FindRoundWave(7);
		TestEqual(TEXT("Round 7's specials are all queued or telegraphing"), Queued.Num(), Round7 ? Round7->Total : -1);
		TestTrue(*FString::Printf(TEXT("Round 7's real specials (%d) are at most half ranged (%.0f%%)"), Queued.Num(), UGSWaveDirector::GetRangedShare(Queued) * 100.f),
			Queued.Num() > 0 && UGSWaveDirector::GetRangedShare(Queued) <= Settings.MaxRangedShare + 0.0001f);
		Director->StopAll(true);
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// Roll-over rounds and the breather (Prompt 59)
// ---------------------------------------------------------------------------

namespace GSTests
{
	/** XP a wave's enemies are worth (flat per enemy). */
	int32 SumWaveXP(const TArray<TObjectPtr<UGSEnemyData>>& Wave)
	{
		int32 XP = 0;
		for (const UGSEnemyData* Data : Wave)
		{
			XP += Data ? Data->XPValue : 0;
		}
		return XP;
	}

	int32 SumWaveCash(const TArray<TObjectPtr<UGSEnemyData>>& Wave)
	{
		int32 Cash = 0;
		for (const UGSEnemyData* Data : Wave)
		{
			Cash += Data ? Data->CashValue : 0;
		}
		return Cash;
	}

	/** Gaps between a round's spawns (telegraph starts). */
	TArray<double> GetSpawnGaps(const FGSRoundWave& Wave)
	{
		TArray<double> Gaps;
		for (int32 Index = 1; Index < Wave.SpawnTimes.Num(); ++Index)
		{
			Gaps.Add(Wave.SpawnTimes[Index] - Wave.SpawnTimes[Index - 1]);
		}
		return Gaps;
	}

	/** Bonus payouts seen per round (UGSRunStats::OnRoundClearPaid). */
	struct FPayoutCounter
	{
		TMap<int32, int32> Count;
		FDelegateHandle Handle;
	};

	TSharedRef<FPayoutCounter> CountPayouts()
	{
		TSharedRef<FPayoutCounter> Counter = MakeShared<FPayoutCounter>();
		Counter->Handle = GetGameState()->GetRunStats()->OnRoundClearPaid.AddLambda([Counter](const FGSRoundClearPayout& Payout)
		{
			Counter->Count.FindOrAdd(Payout.Round)++;
		});
		return Counter;
	}

	void StopCountingPayouts(const TSharedRef<FPayoutCounter>& Counter)
	{
		if (GetGameState())
		{
			GetGameState()->GetRunStats()->OnRoundClearPaid.Remove(Counter->Handle);
		}
	}

	/** No combo multiplier on cash (so a round's cash = the sum of its enemies' CashValue). */
	void OverrideFlatCombo()
	{
		AGSGameMode* GameMode = GetGameMode();
		UGSComboSettings* Flat = DuplicateObject<UGSComboSettings>(GameMode->GetComboSettings(), GetTransientPackage());
		Flat->CashMultiplierSteps = { FGSComboStep(1, 1.f) };
		Flat->bApplyComboToXP = false;
		GameMode->SetComboSettingsOverride(Flat);
	}
}

namespace GSTests
{
	/** Prompt 61h: what a round's light cops pay (flat per type, combo off). */
	int32 SumCrowdCash(const TArray<uint8>& Cops)
	{
		const UGSCrowdSettings* Crowd = GetGameMode() ? GetGameMode()->GetCrowdSettings() : nullptr;
		int32 Cash = 0;
		for (const uint8 Type : Cops)
		{
			const FGSCrowdCopType* CopType = Crowd ? Crowd->GetType(Type) : nullptr;
			Cash += CopType ? CopType->CashPerKill : 0;
		}
		return Cash;
	}

	/** Kill (as the player) up to Count living enemies of Round: light cops first, then its specials. */
	int32 KillSomeOfRound(int32 Round, int32 Count)
	{
		int32 Killed = 0;
		if (UGSCrowdSubsystem* Crowd = UGSCrowdSubsystem::Get(GetPIEWorld()))
		{
			TArray<int32> Ids;
			for (int32 i = 0; i < Crowd->GetPositions().Num() && Ids.Num() < Count; ++i)
			{
				const int32 Id = Crowd->GetCopId(i);
				if (Crowd->IsCopAlive(Id) && Crowd->GetCopRound(Id) == Round)
				{
					Ids.Add(Id);
				}
			}
			for (const int32 Id : Ids)
			{
				Killed += Crowd->KillCop(Id, GetPlayer()) ? 1 : 0;
			}
		}
		for (TActorIterator<AGSEnemyCharacter> It(GetPIEWorld()); It && Killed < Count; ++It)
		{
			const UGSHealthComponent* Health = It->GetHealthComponent();
			if (Health && !Health->IsDead() && It->GetWaveRound() == Round)
			{
				ApplyDamage(It->GetAbilitySystemComponent(), 1000000.f, GetPlayerASC());
				++Killed;
			}
		}
		return Killed;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSRoundRollOverTest, "BanditBaller.Round.RollOver", GSTests::TestFlags)
bool FGSRoundRollOverTest::RunTest(const FString& Parameters)
{
	struct FRollState
	{
		bool bEarly = false;          // the next round started while the newest had more than its roll-over share left
		bool bLate = false;           // the newest round was down to its share with no next round
		int32 RemainingAtRollOver = -1;
		int32 Limit15 = 0;
		TArray<double> Gaps15;
		float Gap15 = 0.f;
		float CrowdGap15 = 0.f;
		int32 CrowdTotal15 = 0;
		int32 CrowdStepTolerance = 0;
		int32 CrowdWorstStep = 0;
		double CrowdAllPlacedAt = -1.0;
		int32 Round15Cash = 0;
		int32 Round16Cash = 0;
		int32 SavesBefore = 0;
		bool bCapBroken = false;
		int32 MaxOpen = 0;
		int32 PaidBeforeDeath = 0;
	};
	TSharedRef<FRollState> S = MakeShared<FRollState>();
	TSharedRef<TSharedPtr<FPayoutCounter>> PayoutsRef = MakeShared<TSharedPtr<FPayoutCounter>>();

	BeginPIE(this);
	Step([this, S, PayoutsRef]()
	{
		AGSGameMode* GameMode = GetGameMode();
		UGSProfileSubsystem* Profile = GetProfile();
		if (!TestNotNull(TEXT("AGSGameMode"), GameMode) || !TestNotNull(TEXT("Profile"), Profile))
		{
			return;
		}
		const UGSRoundSettings& Settings = GameMode->GetRoundSettings();
		// Prompt 61h: the next round starts at 10% left or 45 s after the round started (was: at 3 left after one died).
		TestEqual(TEXT("DA_RoundSettings: RollOverShare 10%"), Settings.RollOverShare, 0.1f, 0.0001f);
		TestEqual(TEXT("DA_RoundSettings: RoundTimeLimit 45 s"), Settings.RoundTimeLimit, 45.f);
		TestTrue(TEXT("10% of 500 left is ready, 51 isn't"), Settings.IsRollOverReady(500, 50, 1.0) && !Settings.IsRollOverReady(500, 51, 1.0));
		TestTrue(TEXT("At 45 s it is ready whatever is left"), Settings.IsRollOverReady(500, 500, 45.0) && !Settings.IsRollOverReady(500, 500, 44.9));
		TestEqual(TEXT("DA_RoundSettings: spawn window 20 s"), Settings.RoundSpawnWindow, 20.f);
		TestEqual(TEXT("DA_RoundSettings: gap at least 0.25 s"), Settings.MinSpawnGap, 0.25f);
		TestEqual(TEXT("DA_RoundSettings: gap at most 2 s"), Settings.MaxSpawnGap, 2.f);
		TestEqual(TEXT("Specials' gap for 4: 2 s (the most)"), Settings.GetSpawnGap(4), 2.f);
		TestEqual(TEXT("Specials' gap for 13: 20/13 s"), Settings.GetSpawnGap(13), 20.f / 13.f, 0.001f);
		TestEqual(TEXT("Specials' gap for 200: 0.25 s (the least)"), Settings.GetSpawnGap(200), 0.25f);
		TestEqual(TEXT("The crowd arrives evenly over the window, no limits: 1,000 cops one every 0.02 s"), Settings.GetCrowdGap(1000), 0.02f, 0.00001f);

		SpeedUpWorld(4.f);
		Profile->ResetProfile();
		GameMode->RestartRunWithSeed(5901);
		RemoveAllEnemies(GetPIEWorld());
		UGSDebugLibrary::SetGodMode(GetPC(), true);
		GetPlayer()->TeleportTo(FVector(0.f, 0.f, 100.f), FRotator::ZeroRotator);
		// XP orbs would level up and pause; this test is about rounds.
		GetPlayerASC()->SetNumericAttributeBase(UGSAttributeSet::GetXPGainAttribute(), 0.f);
		OverrideFlatCombo();
		*PayoutsRef = CountPayouts();
		S->SavesBefore = GameMode->GetRoundClearSaves();

		// Test speed (Prompt 60): the same rules on shorter timers, set on this test's own settings copy. Every check below
		// reads the copy (GetRoundSettings), so it checks the same thing: a round's enemies arrive over a 5 s window here.
		UGSRoundSettings* Fast = OverrideRoundSettings(Settings.RollOverShare, Settings.RoundTimeLimit);
		Fast->RoundSpawnWindow = 5.f;
		Fast->MaxSpawnGap = 0.5f;

		// Warm-up: the crowd's first drawing in a fresh PIE costs a long frame, which would show as one late spawn below.
		if (UGSCrowdSubsystem* Crowd = UGSCrowdSubsystem::Get(GetPIEWorld()))
		{
			Crowd->SpawnCrowd(GetPC(), 40);
		}
	});
	WaitWorldSeconds(this, 1.0);
	Step([this, S]()
	{
		AGSGameMode* GameMode = GetGameMode();
		UGSCrowdSubsystem::Get(GetPIEWorld())->SpawnCrowd(GetPC(), 0);
		// Round 15: 1,000 light cops and 10 Patrol Officers, killed as they arrive.
		GameMode->SetRound(15);
		GameMode->AdvancePhase(); // Combat
		const FGSRoundWave* Wave15 = GameMode->GetWaveDirector()->FindRoundWave(15);
		if (TestNotNull(TEXT("Round 15 open"), Wave15))
		{
			S->Gap15 = Wave15->Gap;
			S->CrowdGap15 = Wave15->CrowdGap;
			S->CrowdTotal15 = Wave15->CrowdTotal;
			// Prompt 64c: 10% of its light cops (the specials no longer count).
			S->Limit15 = FMath::FloorToInt32(GameMode->GetRoundSettings().RollOverShare * Wave15->GetRuleTotal() + KINDA_SMALL_NUMBER);
			// A frame at 4x is up to ~0.1 s of game time: a few cops of slack around the even schedule.
			S->CrowdStepTolerance = FMath::CeilToInt32(0.15f / FMath::Max(Wave15->CrowdGap, 0.001f)) + 1;
			TestEqual(TEXT("Round 15's specials' gap = clamp(window / arrivals)"), Wave15->Gap, GameMode->GetRoundSettings().GetSpawnGap(Wave15->Arrivals), 0.001f);
			TestEqual(TEXT("Round 15's crowd gap = window / its light cops"), Wave15->CrowdGap, GameMode->GetRoundSettings().GetCrowdGap(Wave15->CrowdTotal), 0.0001f);
			TestTrue(TEXT("Round 15 has at least 9 specials (to check their spacing)"), Wave15->Total >= 9);
			TArray<TObjectPtr<UGSEnemyData>> Queue;
			TArray<uint8> Cops;
			GameMode->GetWaveDirector()->BuildRoundWave(15, Queue, nullptr, nullptr, &Cops);
			S->Round15Cash = SumWaveCash(Queue) + SumCrowdCash(Cops);
			GameMode->GetWaveDirector()->BuildRoundWave(16, Queue, nullptr, nullptr, &Cops);
			S->Round16Cash = SumWaveCash(Queue) + SumCrowdCash(Cops);
		}
	});

	// Kill them as they arrive until round 16 starts; it must start exactly when round 15 is down to 10%. Down to the
	// threshold quickly, then one kill a frame, so no frame jumps past it.
	WaitUntil(this, TEXT("round 15 to roll over into round 16"), [S]()
	{
		const UGSWaveDirector* Director = GetGameMode()->GetWaveDirector();
		const FGSRoundWave* Wave15 = Director->FindRoundWave(15);
		if (Wave15)
		{
			S->Gaps15 = GetSpawnGaps(*Wave15);
			// The crowd arrives evenly: placed so far = 1 + elapsed / gap (within a frame or two of slack).
			const double Elapsed = GetPIEWorld()->GetTimeSeconds() - Wave15->StartTime;
			const int32 Expected = FMath::Min(S->CrowdTotal15, 1 + FMath::FloorToInt32(Elapsed / FMath::Max(S->CrowdGap15, 0.0001f)));
			if (S->CrowdAllPlacedAt < 0.0)
			{
				S->CrowdWorstStep = FMath::Max(S->CrowdWorstStep, FMath::Abs(Expected - Wave15->CrowdSpawned));
			}
			if (Wave15->CrowdSpawned >= S->CrowdTotal15 && S->CrowdAllPlacedAt < 0.0)
			{
				S->CrowdAllPlacedAt = Elapsed;
			}
			// At most 60 kills a frame: hundreds in one frame make long frames, which would show up as uneven spawn gaps.
			const int32 Over = Wave15->GetRemaining() - S->Limit15;
			KillSomeOfRound(15, Over > 2 ? FMath::Min(Over - 1, 60) : 1);
		}
		const FGSRoundWave* After = Director->FindRoundWave(15);
		const int32 Remaining = After ? After->GetRemaining() : 0;
		const bool bNext = GetGameState()->GetRoundNumber() >= 16;
		if (bNext && S->RemainingAtRollOver < 0)
		{
			S->RemainingAtRollOver = Remaining;
			S->bEarly = Remaining > S->Limit15;
		}
		if (!bNext && After && Remaining <= S->Limit15)
		{
			S->bLate = true;
		}
		return bNext;
	}, 60.0);
	Step([this, S]()
	{
		TestFalse(TEXT("Round 16 didn't start before round 15 was down to 10%"), S->bEarly);
		TestFalse(TEXT("Round 16 started as soon as round 15 was down to 10%"), S->bLate);
		TestEqual(TEXT("Round 15 had 10% of its light cops left at the roll-over"), S->RemainingAtRollOver, S->Limit15);
		TestTrue(TEXT("Still Combat: no countdown"), IsPhase(EGSRoundPhase::Combat));
		TestTrue(TEXT("Round 15 still open"), GetGameMode()->GetWaveDirector()->FindRoundWave(15) != nullptr);
		TestTrue(TEXT("Round 16 open"), GetGameMode()->GetWaveDirector()->FindRoundWave(16) != nullptr);
		const FGSRoundStats* Round15 = GetGameState()->GetRunStats()->FindRound(15);
		TestTrue(TEXT("Round 15 not cleared yet"), Round15 && Round15->bOpen && !Round15->bCleared);

		// Steady spawns: the specials one at a time, one gap apart (a frame of slack at 4x)...
		TestTrue(FString::Printf(TEXT("Round 15 spaced its specials (%d gaps)"), S->Gaps15.Num()), S->Gaps15.Num() >= 8);
		for (const double Gap : S->Gaps15)
		{
			TestTrue(FString::Printf(TEXT("Specials' gap %.3f s = %.3f s"), Gap, S->Gap15), FMath::Abs(Gap - S->Gap15) <= 0.15);
		}
		// ...and the light cops evenly over the window.
		TestTrue(FString::Printf(TEXT("The light cops arrived on the even schedule (worst %d off, slack %d)"), S->CrowdWorstStep, S->CrowdStepTolerance),
			S->CrowdWorstStep <= S->CrowdStepTolerance);

		// A hit while rounds 15 and 16 are both open costs both their no-damage bonus.
		UGSDebugLibrary::SetGodMode(GetPC(), false);
		ApplyDamage(GetPlayerASC(), 5.f);
		UGSDebugLibrary::SetGodMode(GetPC(), true);
		TestEqual(TEXT("Round 15 took the hit"), Round15 ? Round15->DamageTaken : -1.f, 5.f, 0.01f);
		const FGSRoundStats* Round16 = GetGameState()->GetRunStats()->FindRound(16);
		TestEqual(TEXT("Round 16 took the same hit"), Round16 ? Round16->DamageTaken : -1.f, 5.f, 0.01f);
	});

	// Round 15 clears first (its last enemies), then round 16 (only theirs: round 17's cops are left alone). Round 15's
	// last light cops may still be arriving: their schedule is followed here too.
	WaitUntil(this, TEXT("rounds 15 and 16 cleared"), [S]()
	{
		if (const FGSRoundWave* Wave15 = GetGameMode()->GetWaveDirector()->FindRoundWave(15))
		{
			const double Elapsed = GetPIEWorld()->GetTimeSeconds() - Wave15->StartTime;
			if (S->CrowdAllPlacedAt < 0.0)
			{
				const int32 Expected = FMath::Min(S->CrowdTotal15, 1 + FMath::FloorToInt32(Elapsed / FMath::Max(S->CrowdGap15, 0.0001f)));
				S->CrowdWorstStep = FMath::Max(S->CrowdWorstStep, FMath::Abs(Expected - Wave15->CrowdSpawned));
			}
			if (Wave15->CrowdSpawned >= S->CrowdTotal15 && S->CrowdAllPlacedAt < 0.0)
			{
				S->CrowdAllPlacedAt = Elapsed;
			}
		}
		// Prompt 64c: a round clears with its crowd, so each round's specials die first and its last light cop only once
		// they are all gone: their drops are in its clear's vacuum and save, as before.
		const UGSWaveDirector* Director = GetGameMode()->GetWaveDirector();
		for (const int32 Round : { 15, 16 })
		{
			for (TActorIterator<AGSEnemyCharacter> It(GetPIEWorld()); It; ++It)
			{
				const UGSHealthComponent* Health = It->GetHealthComponent();
				if (Health && !Health->IsDead() && It->GetWaveRound() == Round)
				{
					ApplyDamage(It->GetAbilitySystemComponent(), 1000000.f, GetPlayerASC());
				}
			}
			for (int32 Pass = 0; Pass < 2; ++Pass)
			{
				const FGSRoundWave* Wave = Director->FindRoundWave(Round);
				const bool bSpecialsGone = Wave && Wave->Queue.IsEmpty() && Wave->Pending == 0 && Wave->GetAlive() == 0;
				const int32 Keep = bSpecialsGone ? 0 : 1;
				const int32 Left = Wave ? Wave->GetRemaining() : 0;
				KillSomeOfRound(Round, FMath::Clamp(Left - Keep, 0, 60));
			}
		}
		const UGSRunStats* Stats = GetGameState()->GetRunStats();
		return Stats->FindRound(15) && Stats->FindRound(15)->bCleared && Stats->FindRound(16) && Stats->FindRound(16)->bCleared;
	}, 60.0);
	WaitUntil(this, TEXT("their vacuums and saves"), []()
	{
		return GetCashSubsystem()->GetNumActive() == 0 && !GetGameMode()->IsClearSavePending();
	}, 15.0);
	Step([this, S, PayoutsRef]()
	{
		AGSGameMode* GameMode = GetGameMode();
		const UGSRunStats* Stats = GetGameState()->GetRunStats();
		const UGSRoundClearSettings* Bonus = GameMode->GetRoundClearSettings();
		const FGSRoundStats& Round15 = *Stats->FindRound(15);
		const FGSRoundStats& Round16 = *Stats->FindRound(16);
		TestTrue(FString::Printf(TEXT("All of round 15's light cops placed by the window's end (%.2f s of 5 s)"), S->CrowdAllPlacedAt),
			S->CrowdAllPlacedAt > 4.5 && S->CrowdAllPlacedAt < 5.3);
		TestTrue(FString::Printf(TEXT("...on the even schedule to the end (worst %d off, slack %d)"), S->CrowdWorstStep, S->CrowdStepTolerance),
			S->CrowdWorstStep <= S->CrowdStepTolerance);
		const TSharedPtr<FPayoutCounter> Payouts = *PayoutsRef;

		// One bonus per round, at its clear.
		TestEqual(TEXT("Round 15's bonus paid once"), Payouts->Count.FindRef(15), 1);
		TestEqual(TEXT("Round 16's bonus paid once"), Payouts->Count.FindRef(16), 1);
		TestTrue(TEXT("Round 15 cleared before round 16"), Round15.ClearedAt <= Round16.ClearedAt);
		for (const FGSRoundStats* Round : { &Round15, &Round16 })
		{
			const FGSRoundClearPayout& Payout = Round->Payout;
			TestEqual(FString::Printf(TEXT("Round %d: base bonus"), Round->Round), Payout.BaseBonus, Bonus->BaseBonus);
			TestTrue(FString::Printf(TEXT("Round %d: the overlap hit costs the no-damage bonus"), Round->Round), !Payout.bNoDamage && Payout.NoDamageBonus == 0);
			TestEqual(FString::Printf(TEXT("Round %d: clear time from its own start"), Round->Round), Payout.ClearTime,
				static_cast<float>(Round->ClearedAt - Round->CombatStartTime), 0.05f);
			TestEqual(FString::Printf(TEXT("Round %d: fast-clear limit = the round's time limit"), Round->Round), Payout.FastClearTime, GameMode->GetRoundSettings().RoundTimeLimit);
			TestEqual(FString::Printf(TEXT("Round %d: fast clear iff within the limit (%.1f s of %.1f s)"), Round->Round, Payout.ClearTime, Payout.FastClearTime),
				Payout.bFastClear, Payout.ClearTime <= Payout.FastClearTime);
		}

		// Cash and XP per enemy are flat: each round got exactly its own enemies' values (combo off, XPGain 0), its light
		// cops' included.
		TestEqual(TEXT("Round 15 kills = its wave"), Round15.Kills, Round15.WaveEnemies);
		TestEqual(TEXT("Round 16 kills = its wave"), Round16.Kills, Round16.WaveEnemies);
		TestEqual(TEXT("Round 15 cash = its light cops' and specials' pay"), Round15.CashCollected, S->Round15Cash);
		TestEqual(TEXT("Round 16 cash = its light cops' and specials' pay"), Round16.CashCollected, S->Round16Cash);
		TestEqual(TEXT("No XP at XPGain 0 (orbs still flat: see Economy.FlatDropsPerRound)"), Round15.XPEarned + Round16.XPEarned, 0);

		// The profile is saved at each clear (after its vacuum landed).
		TestTrue(TEXT("Saved at each clear (at least rounds 15 and 16)"), GameMode->GetRoundClearSaves() >= S->SavesBefore + 2);
		TestEqual(TEXT("The save holds the balance after the clears"), GetSavedCash(*GetProfile()), GetProfile()->GetCash());

		// RollOverShare 0 and no time limit: the next round starts only at the full clear.
		OverrideRoundSettings(0.f);
		GameMode->SetRound(3);
		GameMode->AdvancePhase();
	});
	TSharedRef<bool> bZeroEarly = MakeShared<bool>(false);
	WaitUntil(this, TEXT("RollOverShare 0: round 3 cleared"), [bZeroEarly]()
	{
		KillAllEnemiesAsPlayer();
		const UGSWaveDirector* Director = GetGameMode()->GetWaveDirector();
		if (Director->FindRoundWave(3) && Director->FindRoundWave(4))
		{
			*bZeroEarly = true;
		}
		const FGSRoundStats* Round3 = GetGameState()->GetRunStats()->FindRound(3);
		return Round3 && Round3->bCleared;
	}, 60.0);
	Step([this, S, bZeroEarly]()
	{
		TestFalse(TEXT("RollOverShare 0: rounds 3 and 4 never open together"), *bZeroEarly);
		TestEqual(TEXT("RollOverShare 0: round 4 starts at round 3's full clear"), GetGameState()->GetRoundNumber(), 4);

		// The specials' alive cap counts every open round together. RollOverShare 99%: a few kills roll a round over.
		OverrideRoundSettings(0.99f);
		IConsoleManager::Get().FindConsoleVariable(TEXT("gs.Wave.MaxAlive"))->Set(6);
		GetGameMode()->SetRound(15);
		GetGameMode()->AdvancePhase();
	});
	WaitUntil(this, TEXT("a round 15 special to kill"), []() { return GetGameMode()->GetWaveDirector()->GetAlive() > 0; }, 15.0);
	Step([]() { KillAllEnemiesAsPlayer(); });
	WaitUntil(this, TEXT("two rounds at the shared cap"), [S]()
	{
		const UGSWaveDirector* Director = GetGameMode()->GetWaveDirector();
		S->bCapBroken |= Director->GetAlive() + Director->GetPending() > Director->GetMaxAlive();
		S->MaxOpen = FMath::Max(S->MaxOpen, Director->GetActiveRounds().Num());
		return Director->GetActiveRounds().Num() >= 2 && Director->GetAlive() == Director->GetMaxAlive();
	}, 30.0);
	WaitWorldSeconds(this, 3.0);
	Step([this, S, PayoutsRef]()
	{
		UGSWaveDirector* Director = GetGameMode()->GetWaveDirector();
		S->bCapBroken |= Director->GetAlive() + Director->GetPending() > Director->GetMaxAlive();
		TestTrue(TEXT("Two rounds open at once"), S->MaxOpen >= 2);
		TestFalse(TEXT("Specials alive + telegraphing never above the cap, every round together"), S->bCapBroken);
		TestEqual(TEXT("At the cap"), Director->GetAlive(), 6);
		IConsoleManager::Get().FindConsoleVariable(TEXT("gs.Wave.MaxAlive"))->Set(0);

		// No bonus after death: the open rounds close without a clear.
		S->PaidBeforeDeath = 0;
		for (const TPair<int32, int32>& Pair : (*PayoutsRef)->Count)
		{
			S->PaidBeforeDeath += Pair.Value;
		}
		UGSDebugLibrary::SetGodMode(GetPC(), false);
		ApplyDamage(GetPlayerASC(), 100000.f);
		TestTrue(TEXT("Death -> GameOver"), IsPhase(EGSRoundPhase::GameOver));
		KillAllEnemiesAsPlayer();
		int32 PaidAfter = 0;
		for (const TPair<int32, int32>& Pair : (*PayoutsRef)->Count)
		{
			PaidAfter += Pair.Value;
		}
		TestEqual(TEXT("No bonus after death (killing the leftovers pays nothing)"), PaidAfter, S->PaidBeforeDeath);
		const FGSRoundStats* Round15 = GetGameState()->GetRunStats()->FindRound(15);
		TestTrue(TEXT("The open round 15 is closed, not cleared"), Round15 && !Round15->bOpen && !Round15->bCleared);
		TestFalse(TEXT("No round open after death"), Director->IsWaveActive());

		StopCountingPayouts(PayoutsRef->ToSharedRef());
		GetGameMode()->SetComboSettingsOverride(nullptr);
		RestoreWorldSpeed();
	});
	EndPIE();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSRoundBreatherTest, "BanditBaller.Round.Breather", GSTests::TestFlags)
bool FGSRoundBreatherTest::RunTest(const FString& Parameters)
{
	struct FBreatherState
	{
		bool bRolledInto11 = false;
		int32 Limit10 = 0;
		int32 RemainingAtBreather = -1;
		int32 RecordsAtBreather = 0;
		int32 ClearedAtBreather = 0;
		int32 PayoutRoundAtBreather = 0;
		int32 CashAtBreather = -1;
		int32 KillsAtBreather = 0;
		int32 LeftoversAtBreather = 0;
		int32 PlacedAtBreather = 0;
		TArray<int32> LeftoverIds;
		int32 SpecialsAtBreather = 0;
		double BreatherStart = 0.0;
		double BreatherEnd = 0.0;
		bool bSpawnedInBreather = false;
		bool bChangedInBreather = false;
	};
	TSharedRef<FBreatherState> S = MakeShared<FBreatherState>();

	BeginPIE(this);
	Step([this]()
	{
		AGSGameMode* GameMode = GetGameMode();
		if (!TestNotNull(TEXT("AGSGameMode"), GameMode))
		{
			return;
		}
		const UGSRoundSettings& Settings = GameMode->GetRoundSettings();
		TestEqual(TEXT("A breather after every 10 rounds"), Settings.BreatherEveryRounds, 10);
		TestEqual(TEXT("Breather 10 s"), Settings.BreatherDuration, 10.f);
		TestTrue(TEXT("Round 10 is a breather round"), GameMode->IsBreatherRound(10) && GameMode->IsBreatherRound(20));
		TestFalse(TEXT("Rounds 9 and 11 aren't"), GameMode->IsBreatherRound(9) || GameMode->IsBreatherRound(11));

		SpeedUpWorld(4.f);
		GameMode->RestartRunWithSeed(5902);
		RemoveAllEnemies(GetPIEWorld());
		UGSDebugLibrary::SetGodMode(GetPC(), true);
		GetPlayerASC()->SetNumericAttributeBase(UGSAttributeSet::GetXPGainAttribute(), 0.f);
		// Test speed (Prompt 60): the asset's values are checked above; from here the same rules run on shorter timers set on
		// this test's settings copy (a 5 s spawn window, a 2.5 s breather), and every check reads the copy.
		UGSRoundSettings* Fast = OverrideRoundSettings(Settings.RollOverShare, Settings.RoundTimeLimit);
		Fast->RoundSpawnWindow = 5.f;
		Fast->MaxSpawnGap = 0.5f;
		Fast->BreatherDuration = 2.5f;
		GameMode->SetRound(9);
		GameMode->AdvancePhase(); // Combat: round 9
	});
	// Round 9 rolls over into round 10 (round 9 killed outright); round 10 doesn't roll over into 11: at its 10% the
	// breather begins instead (Prompt 61h: no full clear; was "the full clear, then the breather"). Round 10 is killed
	// down to its 10% one cop a frame at the end, so its leftovers stay.
	WaitUntil(this, TEXT("round 10 down to 10% -> Breather"), [S]()
	{
		KillRoundAsPlayer(9);
		const UGSWaveDirector* Director = GetGameMode()->GetWaveDirector();
		if (const FGSRoundWave* Wave10 = Director->FindRoundWave(10))
		{
			S->Limit10 = FMath::FloorToInt32(GetGameMode()->GetRoundSettings().RollOverShare * Wave10->GetTotalAll() + KINDA_SMALL_NUMBER);
			if (!IsPhase(EGSRoundPhase::Breather))
			{
				const int32 Over = Wave10->GetRemaining() - S->Limit10;
				KillSomeOfRound(10, Over > 2 ? Over - 1 : 1);
			}
		}
		S->bRolledInto11 |= GetGameState()->GetRoundNumber() >= 11 || Director->FindRoundWave(11) != nullptr;
		if (IsPhase(EGSRoundPhase::Breather))
		{
			const FGSRoundWave* Wave10 = Director->FindRoundWave(10);
			S->RemainingAtBreather = Wave10 ? Wave10->GetRemaining() : 0;
			return true;
		}
		return false;
	}, 90.0);
	Step([this, S]()
	{
		AGSGameMode* GameMode = GetGameMode();
		const UGSRunStats* Stats = GetGameState()->GetRunStats();
		const UGSHUDWidget* HUD = GetHUD();
		const UGSWaveDirector* Director = GameMode->GetWaveDirector();
		TestFalse(TEXT("No roll-over into round 11"), S->bRolledInto11);
		TestEqual(TEXT("The Breather has no round number of its own (still 10)"), GetGameState()->GetRoundNumber(), 10);
		TestEqual(TEXT("The breather began with round 10 down to 10% of its enemies"), S->RemainingAtBreather, S->Limit10);
		TestTrue(TEXT("Round 9 cleared"), Stats->FindRound(9) && Stats->FindRound(9)->bCleared);
		const FGSRoundWave* Wave10 = Director->FindRoundWave(10);
		TestTrue(TEXT("Round 10 still open: its leftovers stay"), Wave10 != nullptr && Stats->FindRound(10) && !Stats->FindRound(10)->bCleared);
		TestTrue(TEXT("Round 10 has light cops alive in the breather"), Wave10 && Wave10->GetCrowdAlive() > 0);
		TestEqual(TEXT("Breather lasts BreatherDuration"), GetGameState()->GetPhaseTimeRemaining(), GameMode->GetRoundSettings().BreatherDuration, 0.2f);
		TestEqual(TEXT("HUD phase text"), HUD->GetPhaseText().ToString(), FString(TEXT("BREATHER")));
		TestTrue(TEXT("HUD countdown to round 11"), HUD->GetCountdownText().ToString().StartsWith(TEXT("Round 11 in ")));
		TestTrue(TEXT("The HUD shows the leftovers in the breather"), HUD->IsEnemiesShowing());
		TestTrue(TEXT("Spawning paused"), Director->IsSpawningPaused());
		S->RecordsAtBreather = Stats->GetRounds().Num();
		S->ClearedAtBreather = Stats->GetRoundsCleared();
		S->PayoutRoundAtBreather = Stats->GetLastRoundClearPayout().Round;
		S->KillsAtBreather = Stats->GetTotalKills();
		S->LeftoversAtBreather = Wave10 ? Wave10->GetCrowdAlive() : 0;
		if (const UGSCrowdSubsystem* Crowd = UGSCrowdSubsystem::Get(GetPIEWorld()))
		{
			for (int32 i = 0; i < Crowd->GetPositions().Num(); ++i)
			{
				const int32 Id = Crowd->GetCopId(i);
				if (Crowd->IsCopAlive(Id) && Crowd->GetCopRound(Id) == 10)
				{
					S->LeftoverIds.Add(Id);
				}
			}
		}
		S->BreatherStart = GetPIEWorld()->GetTimeSeconds();
		for (const FGSRoundWave& Wave : Director->GetActiveRounds())
		{
			S->PlacedAtBreather += Wave.CrowdSpawned;
			S->SpecialsAtBreather += Wave.Spawned;
		}
		// Round 10's kills left pickups on the ground (it isn't cleared, so no vacuum): bring them in now, so the
		// check below is only about the breather.
		VacuumAllPickups();
	});
	// Through the breather: nothing spawns, nothing is killed, recorded or paid; the leftovers keep chasing.
	WaitUntil(this, TEXT("the breather to end: round 11"), [S]()
	{
		const UGSWaveDirector* Director = GetGameMode()->GetWaveDirector();
		if (IsPhase(EGSRoundPhase::Breather))
		{
			int32 Placed = 0;
			int32 Specials = 0;
			for (const FGSRoundWave& Wave : Director->GetActiveRounds())
			{
				Placed += Wave.CrowdSpawned;
				Specials += Wave.Spawned;
			}
			S->bSpawnedInBreather |= Director->GetPending() > 0 || CountTelegraphs() > 0 || Placed != S->PlacedAtBreather || Specials != S->SpecialsAtBreather;
			// The vacuum may still be landing as the breather starts; from then on no cash comes in.
			if (S->CashAtBreather < 0 && GetCashSubsystem()->GetNumActive() == 0)
			{
				S->CashAtBreather = GetPlayerCash();
			}
			const UGSRunStats* Stats = GetGameState()->GetRunStats();
			S->bChangedInBreather |= Stats->GetRounds().Num() != S->RecordsAtBreather || Stats->GetRoundsCleared() != S->ClearedAtBreather
				|| Stats->GetLastRoundClearPayout().Round != S->PayoutRoundAtBreather || Stats->GetTotalKills() != S->KillsAtBreather;
			return false;
		}
		S->BreatherEnd = GetPIEWorld()->GetTimeSeconds();
		return true;
	}, 30.0);
	Step([this, S]()
	{
		AGSGameMode* GameMode = GetGameMode();
		const UGSRunStats* Stats = GetGameState()->GetRunStats();
		TestFalse(TEXT("Nothing spawned or telegraphed in the breather"), S->bSpawnedInBreather);
		TestFalse(TEXT("No kill, stats row, clear or bonus in the breather"), S->bChangedInBreather);
		TestEqual(TEXT("No cash in the breather"), GetPlayerCash(), S->CashAtBreather);
		TestEqual(TEXT("The breather took BreatherDuration (game time)"), S->BreatherEnd - S->BreatherStart,
			static_cast<double>(GameMode->GetRoundSettings().BreatherDuration), 0.2);
		TestTrue(TEXT("Combat again"), IsPhase(EGSRoundPhase::Combat));
		TestEqual(TEXT("Round 11 follows round 10"), GetGameState()->GetRoundNumber(), 11);
		TestTrue(TEXT("Round 11's wave runs"), GameMode->GetWaveDirector()->FindRoundWave(11) != nullptr);
		TestFalse(TEXT("Spawning resumed"), GameMode->GetWaveDirector()->IsSpawningPaused());
		const UGSCrowdSubsystem* Crowd = UGSCrowdSubsystem::Get(GetPIEWorld());
		int32 StillAlive = 0;
		for (const int32 Id : S->LeftoverIds)
		{
			StillAlive += (Crowd && Crowd->IsCopAlive(Id) && Crowd->GetCopRound(Id) == 10) ? 1 : 0;
		}
		TestTrue(FString::Printf(TEXT("Round 10's leftovers are all still alive after the breather (%d of %d)"), StillAlive, S->LeftoverIds.Num()),
			StillAlive == S->LeftoverIds.Num() && S->LeftoverIds.Num() == S->LeftoversAtBreather && S->LeftoversAtBreather > 0);
		TestEqual(TEXT("Exactly one new stats row (round 11)"), Stats->GetRounds().Num(), S->RecordsAtBreather + 1);
		TestTrue(TEXT("It is round 11's"), Stats->FindRound(11) != nullptr);
		TestEqual(TEXT("Rounds cleared counts rounds only"), Stats->GetRoundsCleared(), S->ClearedAtBreather);

		// The breather by the time limit (Prompt 61h; replaces the safety guard): round 20 with nothing killed reaches its
		// time limit (2 s on a copy) and the breather begins, its enemies still alive. No roll-over into round 21.
		OverrideRoundSettings(GameMode->GetRoundSettings().RollOverShare, 2.f)->BreatherDuration = 2.5f;
		GameMode->SetRound(20);
		GameMode->AdvancePhase();
	});
	WaitUntil(this, TEXT("round 20's time limit -> Breather"), []() { return IsPhase(EGSRoundPhase::Breather); }, 15.0);
	Step([this]()
	{
		const UGSWaveDirector* Director = GetGameMode()->GetWaveDirector();
		const FGSRoundWave* Wave20 = Director->FindRoundWave(20);
		TestEqual(TEXT("No roll-over into round 21"), GetGameState()->GetRoundNumber(), 20);
		TestTrue(TEXT("Round 20 not cleared: nothing was killed"), Wave20 && GetGameState()->GetRunStats()->FindRound(20) && !GetGameState()->GetRunStats()->FindRound(20)->bCleared);
		TestTrue(TEXT("The breather began at round 20's time limit"), Wave20 && GetPIEWorld()->GetTimeSeconds() - Wave20->StartTime >= 2.f - 0.05f);
		TestTrue(TEXT("Its enemies still alive"), Wave20 && Wave20->GetCrowdAlive() > 0);
		RestoreWorldSpeed();
	});
	EndPIE();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSRoundRollOverPaceTest, "BanditBaller.Round.RollOverPace", GSTests::TestFlags)
bool FGSRoundRollOverPaceTest::RunTest(const FString& Parameters)
{
	struct FPaceState
	{
		double CombatStart = 0.0;
		double LastKill = -1.0;
		TMap<int32, double> Start;       // round -> start (world time)
		TMap<int32, double> FirstArrival; // round -> its first enemy on the field
		TMap<int32, double> LastArrival;
		double ReachedRound10 = 0.0;
		double ReachedRound20 = 0.0;
		double BreatherAt = -1.0;
		int32 PeakCops = 0;
		float Telegraph = 0.75f;
	};
	TSharedRef<FPaceState> S = MakeShared<FPaceState>();

	BeginPIE(this);
	Step([this, S]()
	{
		AGSGameMode* GameMode = GetGameMode();
		if (!TestNotNull(TEXT("AGSGameMode"), GameMode))
		{
			return;
		}
		// A report on the real pacing, so the real timers stay; it runs at x20 (the engine's most; x4 before Prompt 60, x10
		// before 61i). What it measures is game time, and its one check (less empty time than the old 7.75 s) has seconds to spare.
		SpeedUpWorld(20.f);
		GameMode->RestartRunWithSeed(5903);
		RemoveAllEnemies(GetPIEWorld());
		UGSDebugLibrary::SetGodMode(GetPC(), true);
		GetPlayerASC()->SetNumericAttributeBase(UGSAttributeSet::GetXPGainAttribute(), 0.f);
		S->Telegraph = GameMode->GetWaveDirector()->GetSettings().SpawnTelegraphTime;
		GameMode->AdvancePhase(); // round 1 Combat (its countdown skipped)
		S->CombatStart = GetPIEWorld()->GetTimeSeconds();
	});
	// gs.KillAll once a game second, until round 20 starts (Prompt 61h: the report covers rounds 10 and 20).
	WaitUntil(this, TEXT("round 20 with gs.KillAll once a second"), [S]()
	{
		const double Now = GetPIEWorld()->GetTimeSeconds();
		for (const FGSRoundWave& Wave : GetGameMode()->GetWaveDirector()->GetActiveRounds())
		{
			if (!S->Start.Contains(Wave.Round))
			{
				S->Start.Add(Wave.Round, Wave.StartTime);
			}
			if (Wave.SpawnTimes.Num() > 0 && !S->FirstArrival.Contains(Wave.Round))
			{
				S->FirstArrival.Add(Wave.Round, Wave.SpawnTimes[0] + S->Telegraph);
			}
			// Its last arrival (one spawn time per arrival since Prompt 61: a pack counts once).
			// Its last arrival: the last light cop placed (no telegraph) or the last special on the field, whichever is later.
			if (Wave.Queue.IsEmpty() && Wave.CrowdQueue.IsEmpty() && Wave.GetTotalAll() > 0 && !S->LastArrival.Contains(Wave.Round))
			{
				S->LastArrival.Add(Wave.Round, FMath::Max(Now, Wave.SpawnTimes.Num() > 0 ? Wave.SpawnTimes.Last() + S->Telegraph : 0.0));
			}
		}
		if (Now - S->LastKill >= 1.0)
		{
			S->LastKill = Now;
			UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("KillAll"), {});
		}
		S->PeakCops = FMath::Max(S->PeakCops, CountAllLivingCops());
		if (GetGameState()->GetRoundNumber() >= 10 && S->ReachedRound10 <= 0.0)
		{
			S->ReachedRound10 = Now - S->CombatStart;
		}
		if (IsPhase(EGSRoundPhase::Breather) && S->BreatherAt < 0.0)
		{
			S->BreatherAt = Now - S->CombatStart;
		}
		if (GetGameState()->GetRoundNumber() >= 20)
		{
			S->ReachedRound20 = Now - S->CombatStart;
			return true;
		}
		return false;
	}, 300.0);
	Step([this, S]()
	{
		AGSGameMode* GameMode = GetGameMode();
		const UGSRunStats* Stats = GetGameState()->GetRunStats();
		const UGSRoundSettings& Round = GameMode->GetRoundSettings();
		const UGSRoundClearSettings* Bonus = GameMode->GetRoundClearSettings();
		UGSWaveDirector* Director = GameMode->GetWaveDirector();
		TestTrue(TEXT("Round 10 reached"), S->ReachedRound10 > 0.0);
		TestTrue(TEXT("Round 20 reached"), S->ReachedRound20 > S->ReachedRound10);
		TestTrue(TEXT("The breather came after round 10"), S->BreatherAt > S->ReachedRound10 && S->BreatherAt < S->ReachedRound20);
		AddInfo(FString::Printf(TEXT("[pace] gs.KillAll once a second: round 10 starts %.1f s, the breather %.1f s, round 20 %.1f s (game time) after round 1's Combat; at most %d light cops alive"),
			S->ReachedRound10, S->BreatherAt, S->ReachedRound20, S->PeakCops));

		// Empty time between rounds 1-6: from a round's clear to the next round's first enemy on the field (0 when they
		// overlap). Before Prompt 59: RoundClear 4 s + PreRound 3 s + the 0.75 s telegraph = 7.75 s each.
		const float Before = 4.f + 3.f + S->Telegraph;
		FString EmptyLines;
		for (int32 N = 1; N <= 5; ++N)
		{
			const FGSRoundStats* Cleared = Stats->FindRound(N);
			const double* Next = S->FirstArrival.Find(N + 1);
			if (!Cleared || !Cleared->bCleared || !Next)
			{
				AddError(FString::Printf(TEXT("No clear / arrival for rounds %d-%d"), N, N + 1));
				continue;
			}
			const double Empty = FMath::Max(0.0, *Next - Cleared->ClearedAt);
			const double Overlap = FMath::Max(0.0, Cleared->ClearedAt - *Next);
			EmptyLines += FString::Printf(TEXT("\n  rounds %d-%d: %.2f s empty (was %.2f s); round %d's first enemy arrived %.2f s before round %d's clear"),
				N, N + 1, Empty, Before, N + 1, Overlap, N);
			TestTrue(FString::Printf(TEXT("Rounds %d-%d: less empty time than before"), N, N + 1), Empty < Before);
		}
		AddInfo(TEXT("[pace] empty time between rounds:") + EmptyLines);

		// Rounds 1-20: how long a round's enemies take to arrive next to its fast-clear limit (Prompt 61h: the round's time
		// limit; the light cops arrive evenly over the window, the specials one gap apart).
		FString ArrivalLines;
		for (int32 N = 1; N <= 20; ++N)
		{
			TArray<TObjectPtr<UGSEnemyData>> Queue;
			TArray<int32> ArrivalSizes;
			TArray<uint8> Cops;
			Director->BuildRoundWave(N, Queue, nullptr, &ArrivalSizes, &Cops);
			const int32 Arrivals = ArrivalSizes.Num();
			const float Gap = Round.GetSpawnGap(Arrivals);
			const float CrowdArrival = Cops.Num() > 0 ? (Cops.Num() - 1) * Round.GetCrowdGap(Cops.Num()) : 0.f;
			const float Arrival = FMath::Max(CrowdArrival, (Arrivals > 0 ? (Arrivals - 1) * Gap + S->Telegraph : 0.f));
			const float Limit = Round.RoundTimeLimit;
			const double* Measured = S->LastArrival.Find(N);
			const double* Started = S->Start.Find(N);
			ArrivalLines += FString::Printf(TEXT("\n  round %2d: %4d light cops, %2d specials (gap %.2f s), last arrives %5.1f s%s, fast-clear limit %5.1f s%s"), N,
				Cops.Num(), Queue.Num(), Gap, Arrival, Measured && Started ? *FString::Printf(TEXT(" (measured %.1f s)"), *Measured - *Started) : TEXT(""), Limit,
				Limit < Arrival ? TEXT("  <-- LIMIT SHORTER THAN THE ARRIVAL") : TEXT(""));
			TestTrue(FString::Printf(TEXT("Round %d's enemies arrive within its time limit"), N), Arrival < Limit);
		}
		AddInfo(TEXT("[pace] arrival vs fast-clear limit:") + ArrivalLines);
		RestoreWorldSpeed();
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// One hundred enemies (Prompt 60)
// ---------------------------------------------------------------------------

namespace GSHundredTests
{
	/**
	 * Kill one living enemy of Round as the player; false if it has none alive. Prompt 64c: a light cop when it has one
	 * (the roll-over counts the crowd only), else a special.
	 */
	bool KillOneOfRound(int32 Round)
	{
		if (UGSCrowdSubsystem* Crowd = UGSCrowdSubsystem::Get(GetPIEWorld()))
		{
			for (int32 i = 0; i < Crowd->GetPositions().Num(); ++i)
			{
				const int32 Id = Crowd->GetCopId(i);
				if (Crowd->IsCopAlive(Id) && Crowd->GetCopRound(Id) == Round && Crowd->KillCop(Id, GetPlayer()))
				{
					return true;
				}
			}
		}
		for (TActorIterator<AGSEnemyCharacter> It(GetPIEWorld()); It; ++It)
		{
			const UGSHealthComponent* Health = It->GetHealthComponent();
			if (It->GetWaveRound() == Round && Health && !Health->IsDead())
			{
				ApplyDamage(It->GetAbilitySystemComponent(), 1000000.f, GetPlayerASC());
				return true;
			}
		}
		return false;
	}

	/** Budget points a wave spends (SpawnCost of each enemy). */
	float SpentBudget(const TArray<TObjectPtr<UGSEnemyData>>& Wave)
	{
		float Spent = 0.f;
		for (const UGSEnemyData* Data : Wave)
		{
			Spent += Data ? Data->SpawnCost : 0.f;
		}
		return Spent;
	}

	float RangedShareOf(const TArray<TObjectPtr<UGSEnemyData>>& Wave)
	{
		TArray<UGSEnemyData*> Plain;
		for (UGSEnemyData* Data : Wave)
		{
			Plain.Add(Data);
		}
		return UGSWaveDirector::GetRangedShare(Plain);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSRoundAliveCap100Test, "BanditBaller.Round.AliveCap100", GSTests::TestFlags)
bool FGSRoundAliveCap100Test::RunTest(const FString& Parameters)
{
	using namespace GSHundredTests;
	struct FCapState
	{
		bool bCapBroken = false;
		int32 MaxOpen = 0;
		int32 MaxAliveSeen = 0;
		TSet<int32> KilledFrom;
	};
	TSharedRef<FCapState> S = MakeShared<FCapState>();

	BeginPIE(this);
	Step([this]()
	{
		AGSGameMode* GameMode = GetGameMode();
		if (!TestNotNull(TEXT("AGSGameMode"), GameMode))
		{
			return;
		}
		UGSWaveDirector* Director = GameMode->GetWaveDirector();
		IConsoleManager::Get().FindConsoleVariable(TEXT("gs.Wave.MaxAlive"))->Set(0);
		// Prompt 61h: the full enemies are the specials now; their cap is 60 (was 100). The light cops have their own cap.
		TestEqual(TEXT("DA_WaveSettings: MaxAliveEnemies 60"), Director->GetSettings().MaxAliveEnemies, 60);
		TestEqual(TEXT("The cap in effect is 60"), Director->GetMaxAlive(), 60);

		SpeedUpWorld(4.f);
		GameMode->RestartRunWithSeed(6001);
		RemoveAllEnemies(GetPIEWorld());
		UGSDebugLibrary::SetGodMode(GetPC(), true);
		GetPlayerASC()->SetNumericAttributeBase(UGSAttributeSet::GetXPGainAttribute(), 0.f);
		// Any kill rolls the newest round over (so rounds overlap at once), and the enemies arrive fast (test timers).
		UGSRoundSettings* Fast = OverrideRoundSettings(0.9999f);
		Fast->RoundSpawnWindow = 2.f;
		Fast->MinSpawnGap = 0.05f;
		Fast->MaxSpawnGap = 0.1f;
		// Rounds 31-33 have about 50 specials each (3,000 light cops / 25 = 120 budget), so three of them can fill the cap of 60.
		GameMode->SetRound(31); // not a breather round (30 is): 31 rolls into 32, 32 into 33
		GameMode->AdvancePhase(); // Combat: round 31
	});
	// One kill in each new round opens the next, up to three open rounds; then nothing dies and the cap holds them back.
	WaitUntil(this, TEXT("three open rounds at the cap of 60"), [S]()
	{
		const UGSWaveDirector* Director = GetGameMode()->GetWaveDirector();
		const int32 Newest = Director->GetNewestRound();
		if (Director->GetActiveRounds().Num() < 3 && !S->KilledFrom.Contains(Newest) && KillOneOfRound(Newest))
		{
			S->KilledFrom.Add(Newest);
		}
		S->bCapBroken |= Director->GetAlive() + Director->GetPending() > Director->GetMaxAlive();
		S->MaxOpen = FMath::Max(S->MaxOpen, Director->GetActiveRounds().Num());
		S->MaxAliveSeen = FMath::Max(S->MaxAliveSeen, Director->GetAlive());
		return Director->GetActiveRounds().Num() >= 3 && Director->GetAlive() == Director->GetMaxAlive();
	}, 60.0);
	// Two more seconds of game time at the cap, checked every frame.
	TSharedRef<double> End = MakeShared<double>(-1.0);
	WaitUntil(this, TEXT("2 s at the cap"), [S, End]()
	{
		const UGSWaveDirector* Director = GetGameMode()->GetWaveDirector();
		S->bCapBroken |= Director->GetAlive() + Director->GetPending() > Director->GetMaxAlive();
		S->MaxAliveSeen = FMath::Max(S->MaxAliveSeen, Director->GetAlive());
		const double Now = GetPIEWorld()->GetTimeSeconds();
		if (*End < 0.0)
		{
			*End = Now + 2.0;
		}
		return Now >= *End;
	}, 30.0);
	Step([this, S]()
	{
		UGSWaveDirector* Director = GetGameMode()->GetWaveDirector();
		int32 Waiting = 0;
		int32 Total = 0;
		for (const FGSRoundWave& Wave : Director->GetActiveRounds())
		{
			Waiting += Wave.Queue.Num();
			Total += Wave.Total;
		}
		TestTrue(*FString::Printf(TEXT("Three rounds open at once (%d)"), S->MaxOpen), S->MaxOpen >= 3);
		TestFalse(TEXT("Alive + telegraphing never above 60, every round together"), S->bCapBroken);
		TestEqual(TEXT("60 alive"), Director->GetAlive(), 60);
		TestEqual(TEXT("Never more than 60 alive"), S->MaxAliveSeen, 60);
		TestTrue(*FString::Printf(TEXT("The cap holds enemies back (%d of the open rounds' %d still waiting)"), Waiting, Total), Waiting > 0);
		TestEqual(TEXT("The GameState shows 60 alive"), GetGameState()->GetWaveEnemiesAlive(), 60);
		AddInfo(FString::Printf(TEXT("[wave] %d rounds open, %d specials in them, 60 alive, %d waiting"), Director->GetActiveRounds().Num(), Total, Waiting));
		Director->StopAll(true);
		RestoreWorldSpeed();
	});
	EndPIE();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSRoundBiggerWavesTest, "BanditBaller.Round.BiggerWaves", GSTests::TestFlags)
bool FGSRoundBiggerWavesTest::RunTest(const FString& Parameters)
{
	using namespace GSHundredTests;
	BeginPIE(this);
	Step([this]()
	{
		AGSGameMode* GameMode = GetGameMode();
		if (!TestNotNull(TEXT("AGSGameMode"), GameMode))
		{
			return;
		}
		GameMode->SetRoundTimerPaused(true);
		UGSWaveDirector* Director = GameMode->GetWaveDirector();
		const UGSWaveSettings& Settings = Director->GetSettings();
		const UGSCrowdSettings* Crowd = GameMode->GetCrowdSettings();
		if (!TestNotNull(TEXT("DA_CrowdSettings"), Crowd))
		{
			return;
		}
		// Prompt 61h: a round is its crowd of light cops plus specials bought with crowd / 50 (was a budget of 5 + 5 x round).
		TestEqual(TEXT("DA_WaveSettings: one specials budget point per 25 light cops (Prompt 64b)"), Settings.CrowdPerBudgetPoint, 25.f);
		TestEqual(TEXT("DA_WaveSettings: MaxAliveEnemies 60 (was 100)"), Settings.MaxAliveEnemies, 60);
		const int32 Counts[][2] = { { 1, 50 }, { 5, 250 }, { 10, 500 }, { 15, 1000 }, { 20, 1500 }, { 25, 2250 }, { 30, 3000 }, { 35, 3000 }, { 60, 3000 } };
		for (const auto& Count : Counts)
		{
			TestEqual(*FString::Printf(TEXT("CopsByRound(%d) = %d"), Count[0], Count[1]), Crowd->GetCopsForRound(Count[0]), Count[1]);
		}

		// The old waves (Prompt 60): the old pool (Beat Cop, Rusher, Patrol Officer) on the old budget, the same purchase.
		TArray<TObjectPtr<UGSEnemyData>> OldPool;
		OldPool.Add(UGSDebugLibrary::FindEnemyData(TEXT("BeatCop")));
		OldPool.Add(UGSDebugLibrary::FindEnemyData(TEXT("Rusher")));
		OldPool.Add(UGSDebugLibrary::FindEnemyData(TEXT("PatrolOfficer")));

		// Rounds 1-30, five seeds: the specials budget is spent, at most 40% of the whole wave is ranged, and every round
		// is bigger than the old wave of the same round.
		FString Table;
		for (int32 Seed = 1; Seed <= 5; ++Seed)
		{
			GameMode->RestartRunWithSeed(6100 + Seed);
			for (int32 Round = 1; Round <= 30; ++Round)
			{
				TArray<TObjectPtr<UGSEnemyData>> Specials;
				TArray<uint8> Cops;
				Director->BuildRoundWave(Round, Specials, nullptr, nullptr, &Cops);
				const float Budget = Settings.GetSpecialsBudget(Cops.Num());
				TestEqual(*FString::Printf(TEXT("Round %d: specials budget = light cops / 25"), Round), Budget, Crowd->GetCopsForRound(Round) / 25.f, 0.001f);
				const float Spent = SpentBudget(Specials);
				// Prompt 66: the cheapest a round could still buy is a non-ranged type below its per-round limit (the Drone,
				// at 1.5 the cheapest special, is ranged: the 50% cap or its limit of 4 can leave budget it may not spend).
				float Cheapest = TNumericLimits<float>::Max();
				for (const UGSEnemyData* Data : Settings.EnemyPool)
				{
					const int32 Bought = Specials.FilterByPredicate([Data](const TObjectPtr<UGSEnemyData>& S) { return S == Data; }).Num();
					if (Data && Data->MinRound <= Round && !Data->bRanged && (Data->MaxAliveOfType <= 0 || Bought < Data->MaxAliveOfType))
					{
						Cheapest = FMath::Min(Cheapest, Data->GetMinArrivalCost());
					}
				}
				if (Spent > Budget + 0.001f || (Specials.Num() < Settings.MaxGeneratedEnemies && Budget - Spent >= Cheapest))
				{
					AddError(FString::Printf(TEXT("Seed %d round %d: spent %.1f of %.1f"), 6100 + Seed, Round, Spent, Budget));
				}
				int32 Ranged = 0;
				for (const UGSEnemyData* Data : Specials)
				{
					Ranged += (Data && Data->bRanged) ? 1 : 0;
				}
				const int32 Whole = Specials.Num() + Cops.Num();
				const float Share = Whole > 0 ? static_cast<float>(Ranged) / Whole : 0.f;
				if (Share > Settings.MaxRangedShare + 0.0001f)
				{
					AddError(FString::Printf(TEXT("Seed %d round %d: %.0f%% ranged, above the 40%% cap"), 6100 + Seed, Round, Share * 100.f));
				}

				// The old wave of this round (rounds 1-5 were DT_Waves rows of 4 / 6 / 8 / 12 / 16 enemies).
				const int32 TableSizes[] = { 4, 6, 8, 12, 16 };
				int32 OldSize = 0;
				if (Round <= 5)
				{
					OldSize = TableSizes[Round - 1];
				}
				else
				{
					FRandomStream Stream = UGSRunRandom::MakeRoundStream(GetPC(), Round);
					TArray<UGSEnemyData*> Old;
					UGSWaveDirector::PurchaseWaveFromStream(Stream, OldPool, 5.f + 5.f * Round, Round, Settings.MaxGeneratedEnemies, Old, nullptr, Settings.MaxRangedShare);
					OldSize = Old.Num();
				}
				TestTrue(*FString::Printf(TEXT("Seed %d round %d: bigger than before (%d vs %d)"), 6100 + Seed, Round, Whole, OldSize), Whole > OldSize);
				if (Seed == 1)
				{
					Table += FString::Printf(TEXT("\n  round %2d: before %3d enemies | after %4d light cops + %2d specials (budget %4.1f, %.1f%% ranged)"),
						Round, OldSize, Cops.Num(), Specials.Num(), Budget, Share * 100.f);
				}
			}
		}
		AddInfo(TEXT("[wave] rounds, seed 6101, before (Prompt 60) and after (Prompt 61h):") + Table);
	});
	EndPIE();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSEnemiesCorpseLimitTest, "BanditBaller.Enemies.CorpseLimit", GSTests::TestFlags)
bool FGSEnemiesCorpseLimitTest::RunTest(const FString& Parameters)
{
	struct FCorpseState
	{
		TArray<TWeakObjectPtr<AGSEnemyCharacter>> Cops;
		TArray<FVector> Where;
		int32 Next = 0;
		int32 RemovedBefore = 0;
		int32 MostCorpses = 0;
		bool bRagdollChecked = false;
	};
	TSharedRef<FCorpseState> S = MakeShared<FCorpseState>();

	BeginPIE(this);
	Step([this, S]()
	{
		AGSGameMode* GameMode = GetGameMode();
		if (!TestNotNull(TEXT("AGSGameMode"), GameMode))
		{
			return;
		}
		SpeedUpWorld(4.f);
		GameMode->SetRoundTimerPaused(true);
		GameMode->SetHealthOrbDropChanceOverride(0.f);
		UGSDebugLibrary::SetGodMode(GetPC(), true);
		GetPlayerASC()->SetNumericAttributeBase(UGSAttributeSet::GetXPGainAttribute(), 0.f);
		RemoveAllEnemies(GetPIEWorld());
		UGSWaveDirector* Director = GameMode->GetWaveDirector();
		TestEqual(TEXT("DA_WaveSettings: MaxCorpses 20"), Director->GetSettings().MaxCorpses, 20);
		S->RemovedBefore = Director->GetCorpsesRemovedByLimit();

		// 30 still cops in a 6 x 5 grid in front of the player.
		const FVector Feet = GetPlayer()->GetActorLocation() - FVector(0.f, 0.f, GetPlayer()->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
		for (int32 Index = 0; Index < 30; ++Index)
		{
			const FVector Location = Feet + FVector(500.f + (Index % 6) * 160.f, (Index / 6 - 2) * 160.f, 0.f);
			AGSEnemyCharacter* Cop = SpawnFrozenCop(Location);
			S->Cops.Add(Cop);
			S->Where.Add(Cop ? Cop->GetActorLocation() : Location);
		}
		TestEqual(TEXT("30 cops"), CountLivingEnemies(), 30);

		// While alive (Prompt 60): the capsule takes the hits; the body mesh has no collision and no physics updates.
		if (AGSEnemyCharacter* Cop = S->Cops[0].Get())
		{
			const USkeletalMeshComponent* Mesh = Cop->GetMesh();
			TestTrue(TEXT("Alive: the body mesh has no collision"), Mesh->GetCollisionEnabled() == ECollisionEnabled::NoCollision);
			TestTrue(TEXT("Alive: its physics bodies don't follow the animation"), Mesh->KinematicBonesUpdateType == EKinematicBonesUpdateToPhysics::SkipAllBones);
			TestTrue(TEXT("Alive: off screen, no pose update"), Mesh->VisibilityBasedAnimTickOption == EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered);
			TestTrue(TEXT("Alive: animation rate optimization on"), Mesh->bEnableUpdateRateOptimizations);
			TestFalse(TEXT("Alive: no capsule overlap events"), Cop->GetCapsuleComponent()->GetGenerateOverlapEvents());
			TestTrue(TEXT("Alive: the capsule blocks the player's shots (Visibility)"), Cop->GetCapsuleComponent()->GetCollisionResponseToChannel(ECC_Visibility) == ECR_Block);
		}
	});
	// Kill them one a frame, oldest first; after every kill there are at most 20 corpses.
	WaitUntil(this, TEXT("30 cops killed one at a time"), [this, S]()
	{
		UGSWaveDirector* Director = GetGameMode()->GetWaveDirector();
		if (S->Next < S->Cops.Num())
		{
			if (AGSEnemyCharacter* Cop = S->Cops[S->Next].Get())
			{
				ApplyDamage(Cop->GetAbilitySystemComponent(), 1000000.f, GetPlayerASC());
			}
			++S->Next;
			S->MostCorpses = FMath::Max(S->MostCorpses, Director->GetCorpseCount());
		}
		// The first corpse, a frame after its death: a ragdoll that starts from where the cop stood.
		if (!S->bRagdollChecked && S->Next >= 2)
		{
			S->bRagdollChecked = true;
			if (AGSEnemyCharacter* First = S->Cops[0].Get())
			{
				USkeletalMeshComponent* Mesh = First->GetMesh();
				TestTrue(TEXT("Dead: the body simulates (ragdoll)"), Mesh->IsSimulatingPhysics());
				TestTrue(TEXT("Dead: the body has collision again"), Mesh->GetCollisionEnabled() == ECollisionEnabled::QueryAndPhysics);
				const FBodyInstance* Pelvis = Mesh->GetBodyInstance(TEXT("pelvis"));
				const double Off = Pelvis ? FVector::Dist2D(Pelvis->GetUnrealWorldTransform().GetLocation(), S->Where[0]) : 1.0e9;
				TestTrue(*FString::Printf(TEXT("Dead: the ragdoll starts at the cop (pelvis %.0f cm away)"), Off), Off < 100.0);
			}
		}
		return S->Next >= S->Cops.Num();
	}, 30.0);
	Step([this, S]()
	{
		UGSWaveDirector* Director = GetGameMode()->GetWaveDirector();
		S->MostCorpses = FMath::Max(S->MostCorpses, Director->GetCorpseCount());
		TestEqual(TEXT("Never more than 20 corpses"), S->MostCorpses, 20);
		TestEqual(TEXT("20 corpses now"), Director->GetCorpseCount(), 20);
		TestEqual(TEXT("The limit removed 10"), Director->GetCorpsesRemovedByLimit() - S->RemovedBefore, 10);
		for (int32 Index = 0; Index < S->Cops.Num(); ++Index)
		{
			const AGSEnemyCharacter* Cop = S->Cops[Index].Get();
			const bool bThere = Cop && !Cop->IsActorBeingDestroyed();
			if (Index < 10 && bThere)
			{
				AddError(FString::Printf(TEXT("Corpse %d (one of the 10 oldest) is still there"), Index + 1));
			}
			if (Index >= 10 && !bThere)
			{
				AddError(FString::Printf(TEXT("Corpse %d (one of the 20 newest) was removed"), Index + 1));
			}
		}
		TestTrue(TEXT("Every kill counted"), GetGameState()->GetRunStats()->GetTotalKills() >= 30);
	});
	// The rest still go after CorpseLifetime.
	WaitUntil(this, TEXT("the corpses to time out"), []() { return GetGameMode()->GetWaveDirector()->GetCorpseCount() == 0; }, 30.0);
	Step([this]()
	{
		TestEqual(TEXT("No corpses after CorpseLifetime"), GetGameMode()->GetWaveDirector()->GetCorpseCount(), 0);
		GetGameMode()->SetHealthOrbDropChanceOverride(-1.f);
		RestoreWorldSpeed();
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// The Rusher (Prompt 61)
// ---------------------------------------------------------------------------

namespace GSRusherTests
{
	UGSEnemyData* Rusher() { return UGSDebugLibrary::FindEnemyData(TEXT("Rusher")); }

	/** Prompt 61h: the Rusher the waves send in this test (a copy in a test pool: the rounds' own Rushers are light cops). */
	TWeakObjectPtr<UGSEnemyData> GPackRusher;
	UGSEnemyData* WaveRusher() { return GPackRusher.IsValid() ? GPackRusher.Get() : Rusher(); }

	/** "6 BeatCop, 4 Rusher (1 pack), 3 PatrolOfficer" */
	FString DescribeByType(const TArray<TObjectPtr<UGSEnemyData>>& Queue, const TArray<int32>& Sizes)
	{
		TMap<FString, int32> Counts;
		TMap<FString, int32> Packs;
		int32 Next = 0;
		for (const int32 Size : Sizes)
		{
			const UGSEnemyData* Data = Queue.IsValidIndex(Next) ? Queue[Next].Get() : nullptr;
			FString Name = GetNameSafe(Data);
			Name.RemoveFromStart(TEXT("DA_Enemy_"));
			Counts.FindOrAdd(Name) += Size;
			if (Size > 1)
			{
				++Packs.FindOrAdd(Name);
			}
			Next += Size;
		}
		FString Out;
		for (const TCHAR* Type : { TEXT("BeatCop"), TEXT("Rusher"), TEXT("PatrolOfficer") })
		{
			const int32 Count = Counts.FindRef(Type);
			if (Count > 0)
			{
				Out += FString::Printf(TEXT("%s%d %s%s"), Out.IsEmpty() ? TEXT("") : TEXT(", "), Count, Type,
					Packs.Contains(Type) ? *FString::Printf(TEXT(" (%d pack%s)"), Packs[Type], Packs[Type] > 1 ? TEXT("s") : TEXT("")) : TEXT(""));
			}
		}
		return Out;
	}

	/** A Rusher standing still at Location (no AI), facing the player. */
	AGSEnemyCharacter* SpawnStillRusher(const FVector& Location)
	{
		const float HalfHeight = GetDefault<AGSEnemyCharacter>()->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		AGSEnemyCharacter* Enemy = AGSEnemyCharacter::SpawnEnemy(GetPIEWorld(), Rusher(), Location - FVector(0.f, 0.f, HalfHeight + 2.f),
			GetPlayer()->GetActorLocation());
		if (AAIController* AIC = Enemy ? Cast<AAIController>(Enemy->GetController()) : nullptr)
		{
			if (UBrainComponent* Brain = AIC->GetBrainComponent())
			{
				Brain->StopLogic(TEXT("Rusher test"));
			}
			AIC->StopMovement();
		}
		return Enemy;
	}

	bool IsMeleeActive(const AGSEnemyCharacter* Enemy)
	{
		const UAbilitySystemComponent* ASC = Enemy ? Enemy->GetAbilitySystemComponent() : nullptr;
		if (!ASC)
		{
			return false;
		}
		for (const FGameplayAbilitySpec& Spec : ASC->GetActivatableAbilities())
		{
			if (Spec.IsActive() && Spec.Ability && Spec.Ability->GetAssetTags().HasTag(GSGameplayTags::Ability_Attack_Melee))
			{
				return true;
			}
		}
		return false;
	}

	bool Swing(AGSEnemyCharacter* Enemy)
	{
		return Enemy && Enemy->GetAbilitySystemComponent()->TryActivateAbilitiesByTag(FGameplayTagContainer(GSGameplayTags::Ability_Attack_Melee));
	}

	int32 CountRushersAliveOrPending()
	{
		return GetGameMode()->GetWaveDirector()->GetAliveOfType(WaveRusher());
	}

	struct FState
	{
		TWeakObjectPtr<AGSEnemyCharacter> Cop;
		float Health = 0.f;
		double SwingAt = 0.0;
		double HitAt = -1.0;
		bool bGlowed = false;
		int32 BlockedBefore = 0;
		// Pack spawn
		bool bPackSeen = false;
		int32 PackPending = 0;
		float PackSpreadMax = 0.f;
		bool bSameSpawnTime = true;
		// Caps
		bool bCapBroken = false;
		bool bCutShort = false;
		TSet<TWeakObjectPtr<AGSEnemyCharacter>> RushersSeen;
		bool bTypeCapBroken = false;
		int32 MostRushers = 0;
		// Damage report
		double ReportStart = 0.0;
		float ReportHealth = 0.f;
		int32 ProfileCash = 0;
		int32 TotalXP = 0;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSEnemiesRusherTest, "BanditBaller.Enemies.Rusher", GSTests::TestFlags)
bool FGSEnemiesRusherTest::RunTest(const FString& Parameters)
{
	using namespace GSRusherTests;
	TSharedRef<FState> S = MakeShared<FState>();

	BeginPIE(this);
	// --- Data, packs in the waves, rounds 4 and 5 ---
	Step([this]()
	{
		AGSGameMode* GameMode = GetGameMode();
		const UGSEnemyData* Data = Rusher();
		const UGSEnemyData* Beat = UGSDebugLibrary::FindEnemyData(TEXT("BeatCop"));
		const UGSEnemyData* Patrol = UGSDebugLibrary::FindEnemyData(TEXT("PatrolOfficer"));
		if (!TestNotNull(TEXT("AGSGameMode"), GameMode) || !TestNotNull(TEXT("DA_Enemy_Rusher"), Data) || !Beat || !Patrol)
		{
			return;
		}
		GameMode->SetRoundTimerPaused(true);
		TestEqual(TEXT("Display name"), Data->DisplayName.ToString(), FString(TEXT("Rusher")));
		TestEqual(TEXT("30 health"), Data->MaxHealth, 30.f);
		TestEqual(TEXT("780 cm/s"), Data->MoveSpeed, 780.f);
		TestEqual(TEXT("±10% speed"), Data->MoveSpeedVariance, 0.1f, 0.0001f);
		TestEqual(TEXT("MinRound 4"), Data->MinRound, 4);
		TestEqual(TEXT("$5"), Data->CashValue, 5);
		TestEqual(TEXT("5 XP"), Data->XPValue, 5);
		TestEqual(TEXT("0.5 budget each"), Data->SpawnCost, 0.5f);
		TestEqual(TEXT("Packs of 4..."), Data->PackMin, 4);
		TestEqual(TEXT("...to 6"), Data->PackMax, 6);
		TestEqual(TEXT("Hit: 5 damage"), Data->AttackDamage, 5.f);
		TestEqual(TEXT("Hit: 0.25 s wind-up"), Data->AttackWindUp, 0.25f, 0.0001f);
		TestEqual(TEXT("Hit: 0.4 s recovery"), Data->AttackRecovery, 0.4f, 0.0001f);
		TestFalse(TEXT("Not ranged"), Data->bRanged);
		TestTrue(TEXT("The Beat Cop's melee AI and ability"), Data->StateTree == Beat->StateTree && Data->AbilitySet == Beat->AbilitySet);
		TestTrue(TEXT("SK_LowPolyBody with the same animations"), Data->Mesh == Beat->Mesh && Data->AnimClass == Beat->AnimClass);
		TestTrue(TEXT("Lean: the body is narrower, not taller"), Data->MeshScale.X < 1.f && Data->MeshScale.Y < 1.f && FMath::IsNearlyEqual(Data->MeshScale.Z, 1.f));
		TestTrue(TEXT("Its own top (not the Beat Cop's or the Patrol Officer's)"),
			Data->SlotMaterials.FindRef(FName("Top")) && Data->SlotMaterials.FindRef(FName("Top")) != Beat->SlotMaterials.FindRef(FName("Top"))
			&& Data->SlotMaterials.FindRef(FName("Top")) != Patrol->SlotMaterials.FindRef(FName("Top")));
		TSet<FString> Props;
		for (const FGSMeshAttachment& Prop : Data->MeshAttachments)
		{
			Props.Add(GetNameSafe(Prop.Mesh));
		}
		TestTrue(TEXT("Props: the vest and the headband"), Props.Contains(TEXT("SM_RusherVest")) && Props.Contains(TEXT("SM_RusherHeadband")));
		TestFalse(TEXT("No cap"), Props.Contains(TEXT("SM_PoliceCap")));
		TestTrue(TEXT("Prompt 60 switches on"), Data->bMeshCollisionOnlyWhenDead && Data->bSkipPoseWhenOffScreen && Data->bAnimUpdateRateOptimizations && Data->bNoCapsuleOverlapEvents);
		const UGSWaveSettings& Settings = GameMode->GetWaveDirector()->GetSettings();
		// Prompt 61h: the rounds' Rushers are light cops; the full Rusher is kept (by its asset name) but in no pool.
		TestFalse(TEXT("Not in the DA_WaveSettings pool (the rounds' Rushers are light cops)"), Settings.EnemyPool.Contains(Data));
		AddInfo(FString::Printf(TEXT("[rusher] MaxAliveOfType %d (0 = no limit)"), Data->MaxAliveOfType));

		// The pack purchase (any type can have packs), on the old pool and budgets (5 + 5 x round): no Rushers before round 4;
		// from round 4, Rushers only in packs of 4-6 (10 seeds x rounds 4-30).
		TArray<TObjectPtr<UGSEnemyData>> OldPool;
		OldPool.Add(const_cast<UGSEnemyData*>(Beat));
		OldPool.Add(const_cast<UGSEnemyData*>(Data));
		OldPool.Add(const_cast<UGSEnemyData*>(Patrol));
		for (int32 Round = 1; Round <= 3; ++Round)
		{
			FRandomStream Stream(Round);
			TArray<UGSEnemyData*> Wave;
			UGSWaveDirector::PurchaseWaveFromStream(Stream, OldPool, 100.f, Round, 200, Wave);
			TestFalse(*FString::Printf(TEXT("Round %d: no Rushers in a purchase"), Round), Wave.Contains(Data));
		}
		TSet<int32> SizesSeen;
		int32 Packs = 0;
		int32 WavesWithPacks = 0;
		for (int32 Seed = 1; Seed <= 10; ++Seed)
		{
			for (int32 Round = 4; Round <= 30; ++Round)
			{
				FRandomStream Stream(Seed * 1000 + Round);
				TArray<UGSEnemyData*> Wave;
				TArray<int32> Sizes;
				UGSWaveDirector::PurchaseWaveFromStream(Stream, OldPool, 5.f + 5.f * Round, Round, Settings.MaxGeneratedEnemies, Wave, nullptr,
					Settings.MaxRangedShare, &Sizes);
				int32 Next = 0;
				bool bAny = false;
				for (const int32 Size : Sizes)
				{
					if (Wave[Next] == Data)
					{
						bAny = true;
						++Packs;
						SizesSeen.Add(Size);
						if (Size < 4 || Size > 6)
						{
							AddError(FString::Printf(TEXT("Round %d: a Rusher pack of %d"), Round, Size));
						}
						for (int32 Index = Next; Index < Next + Size; ++Index)
						{
							if (Wave[Index] != Data)
							{
								AddError(TEXT("A pack mixes types"));
							}
						}
					}
					else if (Size != 1)
					{
						AddError(TEXT("A non-pack type bought more than one at a time"));
					}
					Next += Size;
				}
				TestEqual(TEXT("Arrivals add up to the wave"), Next, Wave.Num());
				WavesWithPacks += bAny ? 1 : 0;
			}
		}
		TestTrue(TEXT("Packs of 4, 5 and 6 all come up"), SizesSeen.Contains(4) && SizesSeen.Contains(5) && SizesSeen.Contains(6));
		TestTrue(*FString::Printf(TEXT("Most purchases have a pack (%d of 270)"), WavesWithPacks), WavesWithPacks > 200);
		AddInfo(FString::Printf(TEXT("[rusher] purchases, rounds 4-30, 10 seeds: %d packs in %d of 270 waves"), Packs, WavesWithPacks));

		// The rounds (Prompt 61h; was "DT_Waves rounds 4 and 5 hold a pack"): no round has a full Rusher, and light Rushers
		// come from round 4.
		UGSWaveDirector* Director = GameMode->GetWaveDirector();
		const UGSCrowdSettings* Crowd = GameMode->GetCrowdSettings();
		const int32 LightRusher = Crowd ? Crowd->FindType(TEXT("Rusher")) : INDEX_NONE;
		TestTrue(TEXT("The crowd has a Rusher type"), LightRusher != INDEX_NONE);
		for (int32 Round = 1; Round <= 30; ++Round)
		{
			TArray<TObjectPtr<UGSEnemyData>> Queue;
			TArray<uint8> Cops;
			Director->BuildRoundWave(Round, Queue, nullptr, nullptr, &Cops);
			TestFalse(*FString::Printf(TEXT("Round %d: no full Rusher"), Round), Queue.Contains(Data));
			const bool bLight = Cops.Contains(static_cast<uint8>(LightRusher));
			TestEqual(*FString::Printf(TEXT("Round %d: light Rushers %s"), Round, Round >= 4 ? TEXT("from round 4") : TEXT("not before round 4")), bLight, Round >= 4);
		}

		// The report: enemies by type in rounds 1-10 for three seeds.
		FString Table;
		for (const int32 Seed : { 6101, 6102, 6103 })
		{
			GameMode->RestartRunWithSeed(Seed);
			Table += FString::Printf(TEXT("\n  seed %d:"), Seed);
			for (int32 Round = 1; Round <= 10; ++Round)
			{
				TArray<TObjectPtr<UGSEnemyData>> Queue;
				TArray<int32> Sizes;
				TArray<uint8> Cops;
				Director->BuildRoundWave(Round, Queue, nullptr, &Sizes, &Cops);
				int32 LightRushers = 0;
				for (const uint8 Type : Cops)
				{
					LightRushers += Type == LightRusher ? 1 : 0;
				}
				Table += FString::Printf(TEXT("\n    round %2d: %4d light cops (%d Beat Cops, %d Rushers), specials: %s"), Round, Cops.Num(), Cops.Num() - LightRushers,
					LightRushers, Queue.IsEmpty() ? TEXT("none") : *DescribeByType(Queue, Sizes));
			}
		}
		AddInfo(TEXT("[rusher] enemies by type:") + Table);
		GameMode->SetRoundTimerPaused(true);
	});

	// --- One full Rusher: gs.Spawn by its asset name, its stats in play, its capsule ---
	Step([this]()
	{
		RemoveAllEnemies(GetPIEWorld());
		UGSDebugLibrary::SetGodMode(GetPC(), true);
		// Prompt 61h: "gs.Spawn Rusher" spawns light Rushers; the full one is spawned by its asset name.
		UGSCrowdSubsystem* Crowd = UGSCrowdSubsystem::Get(GetPIEWorld());
		const int32 LightRusher = GetGameMode()->GetCrowdSettings() ? GetGameMode()->GetCrowdSettings()->FindType(TEXT("Rusher")) : INDEX_NONE;
		const int32 LightBefore = Crowd ? Crowd->GetNumCopsOfType(LightRusher) : 0;
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("Spawn"), { TEXT("Rusher"), TEXT("3") });
		TestEqual(TEXT("gs.Spawn Rusher 3: three light Rushers"), Crowd ? Crowd->GetNumCopsOfType(LightRusher) - LightBefore : -1, 3);
		TestEqual(TEXT("gs.Spawn Rusher 3: no full enemy"), CountLivingEnemies(), 0);
		if (Crowd)
		{
			Crowd->RemoveCopsOfRound(0);
		}
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("Spawn"), { TEXT("DA_Enemy_Rusher"), TEXT("3") });
		int32 Found = 0;
		for (TActorIterator<AGSEnemyCharacter> It(GetPIEWorld()); It; ++It)
		{
			if (It->GetEnemyData() != Rusher())
			{
				continue;
			}
			++Found;
			const float Speed = It->GetCharacterMovement()->MaxWalkSpeed;
			TestTrue(*FString::Printf(TEXT("Speed %.0f within 780 ±10%%"), Speed), Speed >= 702.f - 0.5f && Speed <= 858.f + 0.5f);
			TestEqual(TEXT("30 health"), GetHealth(It->GetAbilitySystemComponent()), 30.f, 0.01f);
			TestTrue(TEXT("The lean body"), It->GetMesh()->GetRelativeScale3D().Equals(Rusher()->MeshScale));
			TestEqual(TEXT("Two props attached"), It->GetMeshAttachmentComponents().Num(), 2);
			// The capsule takes the hits (Prompt 60): the same capsule as the Beat Cop's, around a narrower body.
			TestEqual(TEXT("The Beat Cop's capsule"), It->GetCapsuleComponent()->GetScaledCapsuleRadius(),
				GetDefault<AGSEnemyCharacter>()->GetCapsuleComponent()->GetScaledCapsuleRadius(), 0.01f);
			TestFalse(TEXT("No body-mesh collision while alive"), It->GetMesh()->IsCollisionEnabled());
		}
		TestEqual(TEXT("gs.Spawn DA_Enemy_Rusher 3 spawns three full Rushers"), Found, 3);
		RemoveAllEnemies(GetPIEWorld());
	});

	// --- Its hit: 5, after a 0.25 s wind-up that glows ---
	Step([this, S]()
	{
		UGSDebugLibrary::SetGodMode(GetPC(), false);
		GetGameMode()->SetHealthOrbDropChanceOverride(0.f);
		GSEnemyShotTests::SetPlayerHealth(GetMaxHealth(GetPlayerASC()));
		const FVector Player = GetPlayer()->GetActorLocation();
		S->Cop = SpawnStillRusher(Player + GetPlayer()->GetActorForwardVector() * 120.f);
		S->Health = GetHealth(GetPlayerASC());
		S->SwingAt = GetPIEWorld()->GetTimeSeconds();
		TestTrue(TEXT("The Rusher swings"), Swing(S->Cop.Get()));
		S->bGlowed = S->Cop.IsValid() && S->Cop->IsTelegraphing();
	});
	WaitUntil(this, TEXT("the Rusher's hit"), [S]()
	{
		if (S->HitAt < 0.0 && GetHealth(GetPlayerASC()) < S->Health - 0.01f)
		{
			S->HitAt = GetPIEWorld()->GetTimeSeconds();
		}
		return S->HitAt >= 0.0 && !IsMeleeActive(S->Cop.Get());
	}, 5.0);
	Step([this, S]()
	{
		TestTrue(TEXT("Its wind-up glows"), S->bGlowed);
		TestEqual(TEXT("The hit does 5"), S->Health - GetHealth(GetPlayerASC()), 5.f, 0.01f);
		const double WindUp = S->HitAt - S->SwingAt;
		TestTrue(*FString::Printf(TEXT("It lands after the 0.25 s wind-up (%.3f s)"), WindUp), WindUp >= 0.24 && WindUp <= 0.4);

		// Dash invulnerability first: no damage, nothing used.
		S->Health = GetHealth(GetPlayerASC());
		GetPlayerASC()->AddLooseGameplayTag(GSGameplayTags::State_Invulnerable);
		TestTrue(TEXT("I-frames: it swings"), Swing(S->Cop.Get()));
	});
	WaitUntil(this, TEXT("the swing on i-frames"), [S]() { return !IsMeleeActive(S->Cop.Get()); }, 5.0);
	Step([this, S]()
	{
		TestEqual(TEXT("I-frames: no damage"), GetHealth(GetPlayerASC()), S->Health, 0.01f);
		GetPlayerASC()->RemoveLooseGameplayTag(GSGameplayTags::State_Invulnerable);

		// A Floating Shield takes it.
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("FloatingShield") });
		GetPlayerShields()->ResetShields();
		S->BlockedBefore = GetPlayerShields()->GetHitsBlocked();
		TestTrue(TEXT("Shield: it swings"), Swing(S->Cop.Get()));
	});
	WaitUntil(this, TEXT("the swing on a shield"), [S]() { return !IsMeleeActive(S->Cop.Get()); }, 5.0);
	Step([this, S]()
	{
		TestEqual(TEXT("Shield: blocked"), GetPlayerShields()->GetHitsBlocked() - S->BlockedBefore, 1);
		TestEqual(TEXT("Shield: no damage"), GetHealth(GetPlayerASC()), S->Health, 0.01f);

		// Second Wind saves a killing hit.
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("SecondWind") });
		GSEnemyShotTests::SetPlayerHealth(3.f);
		TestTrue(TEXT("Second Wind: it swings"), Swing(S->Cop.Get()));
	});
	WaitUntil(this, TEXT("the killing swing"), [S]() { return !IsMeleeActive(S->Cop.Get()); }, 5.0);
	Step([this, S]()
	{
		TestFalse(TEXT("Second Wind: the player survived"), GetPlayer()->GetHealthComponent()->IsDead());
		TestEqual(TEXT("Second Wind: back at 30%"), GetHealth(GetPlayerASC()), FMath::RoundToFloat(GetMaxHealth(GetPlayerASC()) * 0.3f), 0.01f);

		// Its kill pays like any enemy's: $5 and a 5 XP orb (combo x1, no health orb).
		UGSDebugLibrary::SetGodMode(GetPC(), true);
		S->ProfileCash = GetPlayerCash();
		S->TotalXP = GetPlayerTotalXP();
		if (UGSComboComponent* Combo = GetPC()->GetPlayerState<AGSPlayerState>()->GetComboComponent())
		{
			Combo->EndCombo(EGSComboEndReason::Reset);
		}
		ApplyDamage(S->Cop->GetAbilitySystemComponent(), 1000.f, GetPlayerASC());
		VacuumAllPickups();
	});
	WaitUntil(this, TEXT("its drops collected"), []() { return GetCashSubsystem()->GetNumActive() == 0; }, 10.0);
	Step([this, S]()
	{
		TestEqual(TEXT("A kill pays $5"), GetPlayerCash() - S->ProfileCash, 5);
		TestEqual(TEXT("A kill drops 5 XP"), GetPlayerTotalXP() - S->TotalXP, 5);
		GetPlayerShields()->ResetShields();
		RemoveAllEnemies(GetPIEWorld());

		// A pack from the wave director (Prompt 61h: the rounds send no full Rushers, so this runs on a test pool: a copy of
		// the full Rusher in packs of exactly 6, the only special; round 4's budget of 4 buys one pack, round 5's one too).
		SpeedUpWorld(4.f);
		GetPlayerASC()->SetNumericAttributeBase(UGSAttributeSet::GetXPGainAttribute(), 0.f);
		UGSEnemyData* PackRusher = DuplicateObject<UGSEnemyData>(Rusher(), GetTransientPackage());
		PackRusher->PackMin = 6;
		PackRusher->PackMax = 6;
		// Prompt 64b: the per-type share counts the specials only, and this pack is the only special, so the copy has none
		// (the share itself: Round.TypeShareCap).
		PackRusher->MaxWaveShare = 0.f;
		GPackRusher = PackRusher;
		UGSWaveDirector* Director = GetGameMode()->GetWaveDirector();
		UGSWaveSettings* Pool = DuplicateObject<UGSWaveSettings>(&Director->GetSettings(), GetTransientPackage());
		Pool->EnemyPool = { PackRusher };
		Director->SetWaveSettingsOverride(Pool);
		// No roll-over (each round alone) and a 3 s spawn window: test timers on this test's settings copy.
		UGSRoundSettings* Fast = OverrideRoundSettings(0.f);
		Fast->RoundSpawnWindow = 3.f;
		Fast->MaxSpawnGap = 0.3f;
		GetGameMode()->SetRoundTimerPaused(false);
		GetGameMode()->SetRound(4);
		GetGameMode()->AdvancePhase(); // Combat: round 4
	});
	WaitUntil(this, TEXT("round 4's Rusher pack"), [S]()
	{
		const UGSWaveDirector* Director = GetGameMode()->GetWaveDirector();
		TArray<const FGSPendingSpawn*> Pack;
		for (const FGSPendingSpawn& Pending : Director->GetPendingSpawns())
		{
			if (Pending.EnemyData == WaveRusher())
			{
				Pack.Add(&Pending);
			}
		}
		if (Pack.Num() > 0 && !S->bPackSeen)
		{
			S->bPackSeen = true;
			S->PackPending = Pack.Num();
			for (const FGSPendingSpawn* A : Pack)
			{
				S->bSameSpawnTime &= FMath::IsNearlyEqual(A->SpawnAt, Pack[0]->SpawnAt);
				for (const FGSPendingSpawn* B : Pack)
				{
					S->PackSpreadMax = FMath::Max(S->PackSpreadMax, static_cast<float>(FVector::Dist2D(A->Location, B->Location)));
				}
			}
		}
		return S->bPackSeen;
	}, 20.0);
	Step([this, S]()
	{
		TestEqual(TEXT("The pack of 6 telegraphs together"), S->PackPending, 6);
		TestTrue(TEXT("All at the same moment (one arrival)"), S->bSameSpawnTime);
		TestTrue(*FString::Printf(TEXT("Within a few metres of each other (%.0f cm apart at most)"), S->PackSpreadMax), S->PackSpreadMax > 50.f && S->PackSpreadMax <= 400.f);
		GetGameMode()->GetWaveDirector()->StopAll(true);
		RemoveAllEnemies(GetPIEWorld());

		// Packs respect the alive cap: round 5 (a pack of 6) under a cap of 3; the rest follows when there is room.
		IConsoleManager::Get().FindConsoleVariable(TEXT("gs.Wave.MaxAlive"))->Set(3);
		GetGameMode()->SetRound(5);
		GetGameMode()->AdvancePhase();
	});
	WaitUntil(this, TEXT("round 5's six Rushers under a cap of 3"), [S]()
	{
		UGSWaveDirector* Director = GetGameMode()->GetWaveDirector();
		S->bCapBroken |= Director->GetAlive() + Director->GetPending() > Director->GetMaxAlive();
		for (TActorIterator<AGSEnemyCharacter> It(GetPIEWorld()); It; ++It)
		{
			if (It->GetEnemyData() == WaveRusher() && It->GetWaveRound() == 5)
			{
				S->RushersSeen.Add(*It);
			}
		}
		// A pack cut short: fewer Rushers telegraphing than the pack while its rest still waits.
		int32 PendingRushers = 0;
		for (const FGSPendingSpawn& Pending : Director->GetPendingSpawns())
		{
			PendingRushers += Pending.EnemyData == WaveRusher() ? 1 : 0;
		}
		if (const FGSRoundWave* Wave5 = Director->FindRoundWave(5))
		{
			S->bCutShort |= PendingRushers > 0 && PendingRushers < 6 && Wave5->Queue.Contains(WaveRusher());
		}
		// Make room once things have spawned.
		if (Director->GetAlive() >= Director->GetMaxAlive())
		{
			KillAllEnemiesAsPlayer();
		}
		return S->RushersSeen.Num() >= 6;
	}, 30.0);
	Step([this, S]()
	{
		TestFalse(TEXT("Alive + telegraphing never above the cap of 3"), S->bCapBroken);
		TestTrue(TEXT("The pack was cut short by the cap"), S->bCutShort);
		TestEqual(TEXT("...and its rest followed: all 6 Rushers came"), S->RushersSeen.Num(), 6);
		IConsoleManager::Get().FindConsoleVariable(TEXT("gs.Wave.MaxAlive"))->Set(0);
		GetGameMode()->GetWaveDirector()->StopAll(true);
		RemoveAllEnemies(GetPIEWorld());

		// The per-type limit (MaxAliveOfType): 3 on the test pool's Rusher, round 4's pack of 6.
		WaveRusher()->MaxAliveOfType = 3;
		S->RushersSeen.Reset();
		GetGameMode()->SetRound(4);
		GetGameMode()->AdvancePhase();
		// Prompt 64b: a round buys no more of a type than its alive limit (and a pack of 4 doesn't fit under 3), so four
		// Rushers go in round 4's line by hand for the limit to hold back.
		UGSWaveDirector* Director = GetGameMode()->GetWaveDirector();
		for (int32 i = 0; i < 4; ++i)
		{
			TestTrue(TEXT("A Rusher is put in round 4's line"), Director->AddToQueueBackForTest(4, WaveRusher()));
		}
	});
	WaitUntil(this, TEXT("round 4's Rushers under a limit of 3"), [S]()
	{
		const int32 Rushers = CountRushersAliveOrPending();
		S->MostRushers = FMath::Max(S->MostRushers, Rushers);
		S->bTypeCapBroken |= Rushers > 3;
		for (TActorIterator<AGSEnemyCharacter> It(GetPIEWorld()); It; ++It)
		{
			const UGSHealthComponent* Health = It->GetHealthComponent();
			if (It->GetEnemyData() == WaveRusher() && It->GetWaveRound() == 4 && Health && !Health->IsDead())
			{
				S->RushersSeen.Add(*It);
				// Kill a Rusher only once three have come, so the fourth has to wait for room.
				if (S->RushersSeen.Num() >= 3 && S->MostRushers >= 3)
				{
					ApplyDamage(It->GetAbilitySystemComponent(), 1000000.f, GetPlayerASC());
				}
			}
		}
		return S->RushersSeen.Num() >= 4;
	}, 30.0);
	Step([this, S]()
	{
		TestFalse(TEXT("Never more than 3 Rushers alive or telegraphing"), S->bTypeCapBroken);
		TestEqual(TEXT("The limit was reached"), S->MostRushers, 3);
		TestEqual(TEXT("The fourth came once there was room"), S->RushersSeen.Num(), 4);
		GetGameMode()->GetWaveDirector()->StopAll(true);
		GetGameMode()->GetWaveDirector()->SetWaveSettingsOverride(nullptr);
		GPackRusher.Reset();
		RemoveAllEnemies(GetPIEWorld());
		GetGameMode()->SetRoundTimerPaused(true);
		GetGameMode()->SetRound(1); // round 1's countdown, held: the Rushers below get round 1's multipliers

		// The report: a pack of 5 on a player who stands still, 10 s (round 1's multipliers, the real AI).
		UGSDebugLibrary::SetGodMode(GetPC(), false);
		GetPlayerShields()->ResetShields();
		GetPlayerASC()->SetNumericAttributeBase(UGSAttributeSet::GetMaxHealthAttribute(), 100000.f);
		GSEnemyShotTests::SetPlayerHealth(100000.f);
		const FVector Player = GetPlayer()->GetActorLocation();
		const float HalfHeight = GetDefault<AGSEnemyCharacter>()->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		for (int32 Index = 0; Index < 5; ++Index)
		{
			const float Angle = 2.f * PI * Index / 5.f;
			AGSEnemyCharacter::SpawnEnemy(GetPIEWorld(), Rusher(), Player + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.f) * 600.f - FVector(0.f, 0.f, HalfHeight + 2.f), Player);
		}
		S->ReportStart = GetPIEWorld()->GetTimeSeconds();
		S->ReportHealth = GetHealth(GetPlayerASC());
	});
	WaitWorldSeconds(this, 10.0);
	Step([this, S]()
	{
		const float Taken = S->ReportHealth - GetHealth(GetPlayerASC());
		AddInfo(FString::Printf(TEXT("[rusher] a pack of 5, starting 6 m away, on a player who stands still: %.0f damage in %.1f s (%.0f hits of 5)"),
			Taken, GetPIEWorld()->GetTimeSeconds() - S->ReportStart, Taken / 5.f));
		TestTrue(TEXT("The pack hurt the player"), Taken > 0.f);
		RemoveAllEnemies(GetPIEWorld());
		GetGameMode()->SetHealthOrbDropChanceOverride(-1.f);
		RestoreWorldSpeed();
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// Camera presets, the aim view, camera collision, shots from every preset and tilt-shift (Prompt 61b)
// ---------------------------------------------------------------------------

namespace GSTests
{
	void SetCameraCVar(const TCHAR* Name, float Value)
	{
		if (IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(Name))
		{
			Var->Set(*FString::SanitizeFloat(Value), ECVF_SetByConsole);
		}
	}

	void ResetCameraCVars()
	{
		SetCameraCVar(TEXT("gs.Camera.Preset"), -1.f);
		SetCameraCVar(TEXT("gs.Camera.AimArm"), 0.f);
		SetCameraCVar(TEXT("gs.Camera.AimFOV"), 0.f);
		SetCameraCVar(TEXT("gs.Camera.TiltShift"), 0.f);
	}

	/** What each preset must give (the prompt's numbers). */
	struct FCameraPresetExpect
	{
		float Arm;
		float Pivot;
		float AimArm;
		float AimFOV;
		float AimPivot;
	};
	const FCameraPresetExpect CameraPresetExpect[4] = {
		{ 350.f, 0.f, 180.f, 65.f, 0.f },
		{ 525.f, 50.f, 300.f, 80.f, 25.f },
		{ 700.f, 100.f, 300.f, 80.f, 50.f },
		{ 875.f, 150.f, 300.f, 80.f, 75.f },
	};

	/** Put the player on a clear lane of the ring road facing along it: the camera behind is clear, targets go ahead. */
	bool PlaceCameraTestPlayer(FVector& OutLocation, FVector& OutDir)
	{
		FVector Start, Dir;
		if (!FindClearLane(4800.f, Start, Dir))
		{
			return false;
		}
		OutLocation = Start + Dir * 1300.f;
		OutDir = Dir;
		GetPlayer()->TeleportTo(OutLocation, Dir.Rotation());
		GetPC()->SetControlRotation(Dir.Rotation());
		return true;
	}

	/** Where the camera should be with no collision: pivot - forward x arm + rotated shoulder offset. */
	FVector GetUnblockedCameraLocation(float Arm)
	{
		const AGSCharacter* Player = GetPlayer();
		const FRotator Rotation = GetPC()->GetControlRotation();
		return Player->GetCameraPivotLocation() - Rotation.Vector() * Arm + FRotationMatrix(Rotation).TransformVector(Player->GetCameraBoom()->SocketOffset);
	}

	FVector GetViewLocation()
	{
		return GetPC()->PlayerCameraManager->GetCameraLocation();
	}

	/** A wall facing Dir (its front face Distance behind the player, wide and tall). */
	AStaticMeshActor* SpawnWallBehindPlayer(const FVector& PlayerLocation, const FVector& Dir, float Distance)
	{
		const bool bAlongY = FMath::Abs(Dir.Y) > FMath::Abs(Dir.X);
		const FVector Scale = bAlongY ? FVector(10.f, 0.4f, 10.f) : FVector(0.4f, 10.f, 10.f);
		const FVector Center = FVector(PlayerLocation.X, PlayerLocation.Y, 400.f) - Dir * (Distance + 20.f);
		return SpawnTestWall(Center, Scale);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSCameraPresetsTest, "BanditBaller.Camera.Presets", GSTests::TestFlags)
bool FGSCameraPresetsTest::RunTest(const FString& Parameters)
{
	struct FState
	{
		FVector PlayerLocation = FVector::ZeroVector;
		FVector Dir = FVector::ForwardVector;
		bool bPlaced = false;
		// Aim blend watch
		double StartTime = 0.0;
		double LastTime = 0.0;
		float LastArm = 0.f;
		float LastFOV = 0.f;
		int32 Frames = 0;
		bool bMonotonic = true;
		bool bWithinBlend = true;
		// Collision watch
		TWeakObjectPtr<AGSEnemyCharacter> Cop;
		TWeakObjectPtr<AStaticMeshActor> Wall;
		float FullDistance = 0.f;
		float LastDistance = 0.f;
		float MaxOutStepOverAllowed = 0.f;
		float FirstFrameDistance = -1.f;
		float MaxDrop = 0.f;
		float WorstWallGap = 1e9f;
		float WallFace = 0.f;
		// Narrow spots
		TArray<FVector> Spots;
		int32 SpotIndex = -1;
		bool bInsideGeometry = false;
		float MaxSpotOutStepOverAllowed = 0.f;
		float MaxSpotPullIn = 0.f;
		int32 SpotFramesPushedIn = 0;
		int32 SpotFrames = 0;
		int32 SpotBigPullIns = 0;
		// Hub walk (Prompt 61e)
		TArray<FVector> Waypoints;
		int32 WaypointIndex = 0;
		float BestDistance = 1e9f;
		double LastProgressTime = 0.0;
		int32 WalkSkipped = 0;
		float Walked = 0.f;
		FVector LastWalkLocation = FVector::ZeroVector;
		float WorstWalkStepOver = 0.f;
		FString WorstWalkStepWhere;
		bool bLastBoomFixed = false;
		float TownLoop = 0.f;
		FString WorstPullInWhere;
		double LastPollTime = 0.0;
	};
	TSharedRef<FState> S = MakeShared<FState>();

	// Walk (movement input, so walls and stalls really block) through S->Waypoints in preset 3, the camera turning at
	// most 180 deg/s to face the way the player walks; every frame checked against the boom's own camera-lagged origin
	// (worked back from its unfixed camera position: while walking the lag moves the camera relative to the pivot, and
	// that isn't collision). Never inside geometry; logs the frames pushed in, the one-frame pull-ins and steps out.
	auto AddWalk = [this, S](const TCHAR* Where)
	{
		const FString Label = Where;
		Step([S]()
		{
			SetCameraCVar(TEXT("gs.Camera.Preset"), 3.f);
			GetPlayer()->TeleportTo(S->Waypoints[0], FRotator::ZeroRotator);
			GetPC()->SetControlRotation(FRotator(-15.f, (S->Waypoints[1] - S->Waypoints[0]).Rotation().Yaw, 0.f));
			S->WaypointIndex = 1;
			S->BestDistance = 1e9f;
			S->WalkSkipped = 0;
			S->Walked = 0.f;
			S->LastWalkLocation = S->Waypoints[0];
			S->bInsideGeometry = false;
			S->MaxSpotOutStepOverAllowed = 0.f;
			S->MaxSpotPullIn = 0.f;
			S->SpotFramesPushedIn = 0;
			S->SpotFrames = 0;
			S->SpotBigPullIns = 0;
			S->LastDistance = -1.f;
			S->WorstWalkStepOver = 0.f;
			S->WorstWalkStepWhere = TEXT("nowhere");
			S->WorstPullInWhere = TEXT("nowhere");
			S->bLastBoomFixed = false;
		});
		WaitWorldSeconds(this, 1.0); // the camera lag settles after the teleport
		Step([S]() { S->StartTime = S->LastProgressTime = GetPIEWorld()->GetTimeSeconds(); });
		WaitUntil(this, TEXT("the walk"), [S]()
		{
			UWorld* World = GetPIEWorld();
			AGSCharacter* Player = GetPlayer();
			const double Now = World->GetTimeSeconds();
			if (S->WaypointIndex >= S->Waypoints.Num())
			{
				return true;
			}
			FVector To = S->Waypoints[S->WaypointIndex] - Player->GetActorLocation();
			To.Z = 0.f;
			const float Dist = To.Size();
			if (Dist < 80.f || Now - S->LastProgressTime > 2.0)
			{
				S->WalkSkipped += Dist < 80.f ? 0 : 1; // blocked: go on to the next point
				++S->WaypointIndex;
				S->BestDistance = 1e9f;
				S->LastProgressTime = Now;
				return false;
			}
			if (Dist < S->BestDistance - 50.f)
			{
				S->BestDistance = Dist;
				S->LastProgressTime = Now;
			}

			// Measured before this frame's turn, with the camera where the boom put it this tick (the camera manager's view can lag a frame while the camera turns).
			const USpringArmComponent* Boom = Player->GetCameraBoom();
			const FRotator BoomRotation = Boom->GetTargetRotation();
			const FVector LaggedOrigin = Boom->GetUnfixedCameraPosition() + BoomRotation.Vector() * Boom->TargetArmLength
				- FRotationMatrix(BoomRotation).TransformVector(Boom->SocketOffset);
			const FVector View = Player->GetFollowCamera()->GetComponentLocation(); // placed by the boom in the same tick
			FCollisionQueryParams Params(SCENE_QUERY_STAT(GSCameraInside), false, Player);
			S->bInsideGeometry |= World->OverlapAnyTestByChannel(View, FQuat::Identity, ECC_Camera, FCollisionShape::MakeSphere(4.f), Params);
			const float Distance = FVector::Dist(View, LaggedOrigin);
			const float Full = (FRotationMatrix(BoomRotation).TransformVector(Boom->SocketOffset) - BoomRotation.Vector() * 875.f).Size();
			if (S->LastDistance >= 0.f)
			{
				const float Allowed = (Full - S->LastDistance) * FMath::Min(static_cast<float>(Now - S->LastPollTime) * Player->GetMovementSettings()->CollisionPullOutSpeed, 1.f); // game time since the last poll (it can span two ticks)
				const float Over = (Distance - S->LastDistance) - Allowed;
				if (Over > S->WorstWalkStepOver)
				{
					S->WorstWalkStepOver = Over;
					S->WorstWalkStepWhere = FString::Printf(TEXT("at %s, %.0f -> %.0f cm, the boom's own probe %s"), *Player->GetActorLocation().ToCompactString(),
						S->LastDistance, Distance, S->bLastBoomFixed ? TEXT("had snapped the frame before and let go") : TEXT("hadn't snapped"));
				}
				S->MaxSpotOutStepOverAllowed = FMath::Max(S->MaxSpotOutStepOverAllowed, Over);
				if (S->LastDistance - Distance > S->MaxSpotPullIn)
				{
					S->MaxSpotPullIn = S->LastDistance - Distance;
					S->WorstPullInWhere = Player->GetActorLocation().ToCompactString();
				}
				S->SpotBigPullIns += S->LastDistance - Distance > 50.f ? 1 : 0;
			}
			S->bLastBoomFixed = Boom->IsCollisionFixApplied();
			S->SpotFramesPushedIn += Player->GetCameraCollisionFraction() < 0.99f ? 1 : 0;
			++S->SpotFrames;
			S->LastDistance = Distance;
			S->LastPollTime = Now;

			Player->AddMovementInput(To / Dist, 1.f);
			const float Yaw = FMath::FixedTurn(GetPC()->GetControlRotation().Yaw, To.Rotation().Yaw, 180.f * World->GetDeltaSeconds());
			GetPC()->SetControlRotation(FRotator(-15.f, Yaw, 0.f));
			S->Walked += FVector::Dist2D(Player->GetActorLocation(), S->LastWalkLocation);
			S->LastWalkLocation = Player->GetActorLocation();
			return false;
		}, 90.0);
		Step([this, S, Label]()
		{
			AddInfo(FString::Printf(TEXT("[camera] %s (preset 3, %.0f m in %.1f s, %d point(s) blocked): pushed in on %d of %d frames, %d frame(s) pulled in over 50 cm (largest %.0f cm, at %s), largest step out beyond the ease %.1f cm"),
				*Label, S->Walked / 100.f, GetPIEWorld()->GetTimeSeconds() - S->StartTime, S->WalkSkipped, S->SpotFramesPushedIn, S->SpotFrames, S->SpotBigPullIns,
				S->MaxSpotPullIn, *S->WorstPullInWhere, S->MaxSpotOutStepOverAllowed));
			TestFalse(FString::Printf(TEXT("%s: the camera never ends up inside geometry"), *Label), S->bInsideGeometry);
			TestTrue(FString::Printf(TEXT("%s: the camera always eases back out (no pop)"), *Label), S->MaxSpotOutStepOverAllowed < 3.f);
		});
	};

	// A full camera turn in 3 s (pitch -15) at each of S->Spots, every frame checked: never inside geometry, always
	// eases back out; logs the frames pushed in and the one-frame pull-ins.
	auto AddTurnSweep = [this, S](int32 SweepPreset, const TCHAR* Where)
	{
		const float SweepArm = CameraPresetExpect[SweepPreset].Arm;
		const FString Label = Where;
		Step([S, SweepPreset]()
		{
			SetCameraCVar(TEXT("gs.Camera.Preset"), static_cast<float>(SweepPreset));
			S->SpotIndex = -1;
			S->bInsideGeometry = false;
			S->MaxSpotOutStepOverAllowed = 0.f;
			S->MaxSpotPullIn = 0.f;
			S->SpotFramesPushedIn = 0;
			S->SpotFrames = 0;
			S->SpotBigPullIns = 0;
		});
		WaitUntil(this, TEXT("the camera turns at the spots"), [S, SweepArm]()
		{
			UWorld* World = GetPIEWorld();
			AGSCharacter* Player = GetPlayer();
			const double Now = World->GetTimeSeconds();
			if (S->SpotIndex < 0 || Now - S->StartTime >= 4.0)
			{
				if (++S->SpotIndex >= S->Spots.Num())
				{
					return true;
				}
				Player->TeleportTo(S->Spots[S->SpotIndex], FRotator::ZeroRotator);
				S->StartTime = Now;
				S->LastDistance = -1.f;
				return false;
			}
			const float T = static_cast<float>(Now - S->StartTime);
			if (T < 1.f)
			{
				GetPC()->SetControlRotation(FRotator(-15.f, 0.f, 0.f)); // the camera lag settles after the teleport
				return false;
			}
			GetPC()->SetControlRotation(FRotator(-15.f, (T - 1.f) * 120.f, 0.f));
			const FVector View = GetViewLocation();
			FCollisionQueryParams Params(SCENE_QUERY_STAT(GSCameraInside), false, Player);
			S->bInsideGeometry |= World->OverlapAnyTestByChannel(View, FQuat::Identity, ECC_Camera, FCollisionShape::MakeSphere(4.f), Params);
			const float Distance = FVector::Dist(View, Player->GetCameraPivotLocation());
			const float Full = FVector::Dist(GetUnblockedCameraLocation(SweepArm), Player->GetCameraPivotLocation());
			if (S->LastDistance >= 0.f)
			{
				const float Allowed = (Full - S->LastDistance) * FMath::Min(static_cast<float>(Now - S->LastPollTime) * Player->GetMovementSettings()->CollisionPullOutSpeed, 1.f); // game time since the last poll (it can span two ticks)
				S->MaxSpotOutStepOverAllowed = FMath::Max(S->MaxSpotOutStepOverAllowed, (Distance - S->LastDistance) - Allowed);
				S->MaxSpotPullIn = FMath::Max(S->MaxSpotPullIn, S->LastDistance - Distance);
				S->SpotBigPullIns += S->LastDistance - Distance > 50.f ? 1 : 0;
			}
			S->SpotFramesPushedIn += Player->GetCameraCollisionFraction() < 0.99f ? 1 : 0;
			++S->SpotFrames;
			S->LastDistance = Distance;
			S->LastPollTime = Now;
			return false;
		}, 60.0);
		Step([this, S, SweepPreset, Label]()
		{
			AddInfo(FString::Printf(TEXT("[camera] %s (%d spots, preset %d, a full turn each at 120 deg/s): pushed in on %d of %d frames, %d frame(s) pulled in over 50 cm (largest %.0f cm), largest step out beyond the ease %.1f cm"),
				*Label, S->Spots.Num(), SweepPreset, S->SpotFramesPushedIn, S->SpotFrames, S->SpotBigPullIns, S->MaxSpotPullIn, S->MaxSpotOutStepOverAllowed));
			if (SweepPreset == 3)
			{
				TestTrue(FString::Printf(TEXT("%s: the walls pushed the camera in on some frames"), *Label), S->SpotFramesPushedIn > 0);
			}
			TestFalse(FString::Printf(TEXT("%s, preset %d: the camera never ends up inside geometry"), *Label, SweepPreset), S->bInsideGeometry);
			TestTrue(FString::Printf(TEXT("%s, preset %d: the camera always eases back out (no pop)"), *Label, SweepPreset), S->MaxSpotOutStepOverAllowed < 3.f);
		});
	};

	BeginPIE(this);
	Step([this, S]()
	{
		ResetCameraCVars();
		// Blends are checked frame by frame against the blend's own step (dt-aware), so game time x2 checks the same.
		SpeedUpWorld(2.f);
		GetGameMode()->SetRoundTimerPaused(true);
		UGSDebugLibrary::SetGodMode(GetPC(), true);

		const UGSMovementSettings* Settings = GetPlayer()->GetMovementSettings();
		if (!TestNotNull(TEXT("Movement settings"), Settings))
		{
			return;
		}
		TestTrue(TEXT("Four camera presets in data"), Settings->GetNumCameraPresets() >= 4);
		TestEqual(TEXT("The default preset is 3 (since Prompt 61e)"), Settings->DefaultCameraPreset, 3);
		TestEqual(TEXT("gs.Camera.Preset defaults to -1 (the data's default)"), AGSCharacter::GetCameraPresetSetting(), -1);
		TestEqual(TEXT("The preset in use is the data's default"), GetPlayer()->GetCameraPresetIndex(), 3);
		for (int32 Index = 0; Index < 4; ++Index)
		{
			const FGSCameraPreset& Preset = Settings->GetCameraPreset(Index);
			const FCameraPresetExpect& E = CameraPresetExpect[Index];
			TestEqual(FString::Printf(TEXT("Preset %d: arm"), Index), Preset.ArmLength, E.Arm);
			TestEqual(FString::Printf(TEXT("Preset %d: pivot height"), Index), Preset.PivotHeight, E.Pivot);
			TestEqual(FString::Printf(TEXT("Preset %d: shoulder offset (0, 60, 60), as before"), Index), Preset.ShoulderOffset, FVector(0.f, 60.f, 60.f));
			TestEqual(FString::Printf(TEXT("Preset %d: FOV 90"), Index), Preset.DefaultFOV, 90.f);
			TestEqual(FString::Printf(TEXT("Preset %d: aim arm"), Index), Preset.AimArmLength, E.AimArm);
			TestEqual(FString::Printf(TEXT("Preset %d: aim FOV"), Index), Preset.AimFOV, E.AimFOV);
			TestEqual(FString::Printf(TEXT("Preset %d: aim pivot height"), Index), Preset.AimPivotHeight, E.AimPivot);
			if (Index > 0)
			{
				TestTrue(FString::Printf(TEXT("Preset %d: the aim view is closer than preset 0's normal view"), Index), Preset.AimArmLength < CameraPresetExpect[0].Arm);
				TestTrue(FString::Printf(TEXT("Preset %d: the aim view is wider than preset 0's aim view"), Index), Preset.AimFOV > CameraPresetExpect[0].AimFOV);
				TestTrue(FString::Printf(TEXT("Preset %d: aim height between the preset's and preset 0's"), Index), Preset.AimPivotHeight > 0.f && Preset.AimPivotHeight < Preset.PivotHeight);
			}
		}
		TestEqual(TEXT("Aim blend speed unchanged (12)"), Settings->AimInterpSpeed, 12.f);
		S->bPlaced = PlaceCameraTestPlayer(S->PlayerLocation, S->Dir);
		TestTrue(TEXT("A clear lane on the ring road"), S->bPlaced);
	});
	WaitWorldSeconds(this, 1.5); // the boom's camera lag catches up with the teleport
	// The camera may have been pushed in by cover at the PlayerStart: wait until it has eased all the way out.
	WaitUntil(this, TEXT("the camera to ease out to the full arm on the lane"), []() { return GetPlayer()->GetCameraCollisionFraction() >= 0.99999f; }, 15.0);

	// Every preset: the boom it gives, the aim view, a smooth blend in and out.
	for (int32 Index = 0; Index < 4; ++Index)
	{
		const FCameraPresetExpect E = CameraPresetExpect[Index];
		Step([S, Index]()
		{
			SetCameraCVar(TEXT("gs.Camera.Preset"), static_cast<float>(Index));
			GetPC()->SetControlRotation(S->Dir.Rotation());
		});
		WaitWorldSeconds(this, 0.5);
		Step([this, S, Index, E]()
		{
			const AGSCharacter* Player = GetPlayer();
			const USpringArmComponent* Boom = Player->GetCameraBoom();
			TestEqual(FString::Printf(TEXT("Preset %d is in use"), Index), Player->GetCameraPresetIndex(), Index);
			TestEqual(FString::Printf(TEXT("Preset %d: nothing pushes the camera in on the lane"), Index), Player->GetCameraCollisionFraction(), 1.f, 0.001f);
			TestEqual(FString::Printf(TEXT("Preset %d: boom arm"), Index), Boom->TargetArmLength, E.Arm, 0.01f);
			TestEqual(FString::Printf(TEXT("Preset %d: boom pivot height"), Index), static_cast<float>(Boom->TargetOffset.Z), E.Pivot, 0.01f);
			TestEqual(FString::Printf(TEXT("Preset %d: shoulder offset"), Index), Boom->SocketOffset, FVector(0.f, 60.f, 60.f), 0.01f);
			TestEqual(FString::Printf(TEXT("Preset %d: FOV"), Index), Player->GetFollowCamera()->FieldOfView, 90.f, 0.01f);
			const float Gap = FVector::Dist(GetViewLocation(), GetUnblockedCameraLocation(E.Arm));
			TestTrue(FString::Printf(TEXT("Preset %d: the camera sits arm %.0f behind, %.0f above the old pivot (%.1f cm off)"), Index, E.Arm, E.Pivot, Gap), Gap < 2.f);
			const FVector ToPlayer = Player->GetActorLocation() - GetViewLocation();
			const float Behind = FVector::DotProduct(ToPlayer, S->Dir);
			AddInfo(FString::Printf(TEXT("[camera] preset %d: camera %.0f cm behind and %.0f cm above the player's center, looking %.1f deg down to it"),
				Index, Behind, -ToPlayer.Z, FMath::RadiansToDegrees(FMath::Atan2(-ToPlayer.Z, Behind + KINDA_SMALL_NUMBER))));

			S->StartTime = S->LastTime = GetPIEWorld()->GetTimeSeconds();
			S->LastArm = Player->GetCameraArmLength();
			S->LastFOV = Player->GetCameraFOV();
			S->Frames = 0;
			S->bMonotonic = true;
			S->bWithinBlend = true;
			GetPlayer()->SetAimingForDebug(true);
		});
		// Aim in: every frame the arm and FOV move toward the aim view, never further than the blend allows (no pop).
		WaitUntil(this, TEXT("aim blend in"), [S, E]()
		{
			const AGSCharacter* Player = GetPlayer();
			const double Now = GetPIEWorld()->GetTimeSeconds();
			if (Now > S->LastTime)
			{
				const float Alpha = FMath::Min(static_cast<float>(Now - S->LastTime) * 12.f, 1.f);
				const float Arm = Player->GetCameraArmLength();
				const float FOV = Player->GetCameraFOV();
				S->bWithinBlend &= FMath::Abs(Arm - S->LastArm) <= FMath::Abs(E.AimArm - S->LastArm) * Alpha * 1.02f + 0.1f; // FInterpTo's last snap: under 1 mm
				S->bWithinBlend &= FMath::Abs(FOV - S->LastFOV) <= FMath::Abs(E.AimFOV - S->LastFOV) * Alpha * 1.02f + 0.01f;
				S->bMonotonic &= (Arm - S->LastArm) * (E.AimArm - E.Arm) >= -0.001f;
				S->bMonotonic &= (FOV - S->LastFOV) * (E.AimFOV - 90.f) >= -0.001f;
				S->LastArm = Arm;
				S->LastFOV = FOV;
				S->LastTime = Now;
				++S->Frames;
			}
			return Now - S->StartTime >= 1.0;
		});
		Step([this, S, Index, E]()
		{
			const AGSCharacter* Player = GetPlayer();
			const USpringArmComponent* Boom = Player->GetCameraBoom();
			TestTrue(FString::Printf(TEXT("Preset %d aim: blended over several frames (%d)"), Index, S->Frames), S->Frames >= 5);
			TestTrue(FString::Printf(TEXT("Preset %d aim: the arm and FOV only move toward the aim view"), Index), S->bMonotonic);
			TestTrue(FString::Printf(TEXT("Preset %d aim: no frame jumps further than the blend"), Index), S->bWithinBlend);
			TestEqual(FString::Printf(TEXT("Preset %d aim: arm"), Index), Boom->TargetArmLength, E.AimArm, 0.1f);
			TestEqual(FString::Printf(TEXT("Preset %d aim: FOV"), Index), Player->GetFollowCamera()->FieldOfView, E.AimFOV, 0.05f);
			TestEqual(FString::Printf(TEXT("Preset %d aim: pivot height"), Index), static_cast<float>(Boom->TargetOffset.Z), E.AimPivot, 0.05f);
			TestTrue(FString::Printf(TEXT("Preset %d aim: the camera is at the aim view"), Index), FVector::Dist(GetViewLocation(), GetUnblockedCameraLocation(E.AimArm)) < 2.f);
			S->StartTime = S->LastTime = GetPIEWorld()->GetTimeSeconds();
			S->LastArm = Player->GetCameraArmLength();
			S->LastFOV = Player->GetCameraFOV();
			S->Frames = 0;
			S->bMonotonic = true;
			S->bWithinBlend = true;
			GetPlayer()->SetAimingForDebug(false);
		});
		WaitUntil(this, TEXT("aim blend out"), [S, E]()
		{
			const AGSCharacter* Player = GetPlayer();
			const double Now = GetPIEWorld()->GetTimeSeconds();
			if (Now > S->LastTime)
			{
				const float Alpha = FMath::Min(static_cast<float>(Now - S->LastTime) * 12.f, 1.f);
				const float Arm = Player->GetCameraArmLength();
				S->bWithinBlend &= FMath::Abs(Arm - S->LastArm) <= FMath::Abs(E.Arm - S->LastArm) * Alpha * 1.02f + 0.1f; // FInterpTo's last snap: under 1 mm
				S->bMonotonic &= (Arm - S->LastArm) * (E.Arm - E.AimArm) >= -0.001f;
				S->LastArm = Arm;
				S->LastTime = Now;
				++S->Frames;
			}
			return Now - S->StartTime >= 1.0;
		});
		Step([this, S, Index, E]()
		{
			const USpringArmComponent* Boom = GetPlayer()->GetCameraBoom();
			TestTrue(FString::Printf(TEXT("Preset %d aim out: smooth and only toward the normal view"), Index), S->bMonotonic && S->bWithinBlend && S->Frames >= 5);
			TestEqual(FString::Printf(TEXT("Preset %d aim out: arm back"), Index), Boom->TargetArmLength, E.Arm, 0.1f);
			TestEqual(FString::Printf(TEXT("Preset %d aim out: pivot back"), Index), static_cast<float>(Boom->TargetOffset.Z), E.Pivot, 0.05f);
			TestEqual(FString::Printf(TEXT("Preset %d aim out: FOV back"), Index), GetPlayer()->GetFollowCamera()->FieldOfView, 90.f, 0.05f);
		});
	}

	// gs.Camera.AimArm / AimFOV override the aim view (any preset); 0 = the preset's.
	Step([S]()
	{
		SetCameraCVar(TEXT("gs.Camera.Preset"), 2.f);
		SetCameraCVar(TEXT("gs.Camera.AimArm"), 400.f);
		SetCameraCVar(TEXT("gs.Camera.AimFOV"), 70.f);
		GetPlayer()->SetAimingForDebug(true);
	});
	WaitWorldSeconds(this, 1.0);
	Step([this, S]()
	{
		TestEqual(TEXT("gs.Camera.AimArm 400"), GetPlayer()->GetCameraBoom()->TargetArmLength, 400.f, 0.1f);
		TestEqual(TEXT("gs.Camera.AimFOV 70"), GetPlayer()->GetFollowCamera()->FieldOfView, 70.f, 0.05f);
		SetCameraCVar(TEXT("gs.Camera.Preset"), 0.f);
	});
	WaitWorldSeconds(this, 0.5);
	Step([this, S]()
	{
		TestEqual(TEXT("The override applies in preset 0 too"), GetPlayer()->GetCameraBoom()->TargetArmLength, 400.f, 0.1f);
		SetCameraCVar(TEXT("gs.Camera.AimArm"), 0.f);
		SetCameraCVar(TEXT("gs.Camera.AimFOV"), 0.f);
	});
	WaitWorldSeconds(this, 1.0);
	Step([this, S]()
	{
		TestEqual(TEXT("Overrides at 0: preset 0's aim arm again"), GetPlayer()->GetCameraBoom()->TargetArmLength, 180.f, 0.1f);
		TestEqual(TEXT("Overrides at 0: preset 0's aim FOV again"), GetPlayer()->GetFollowCamera()->FieldOfView, 65.f, 0.05f);
		GetPlayer()->SetAimingForDebug(false);
		SetCameraCVar(TEXT("gs.Camera.Preset"), 1.f);
	});
	WaitWorldSeconds(this, 1.0);

	// A preset change applies at once (no blend).
	Step([S]() { SetCameraCVar(TEXT("gs.Camera.Preset"), 3.f); });
	WaitFrames(this, 1);
	Step([this, S]()
	{
		TestEqual(TEXT("Preset 1 -> 3: the arm is 875 on the next frame"), GetPlayer()->GetCameraBoom()->TargetArmLength, 875.f, 0.01f);
		TestEqual(TEXT("Preset 1 -> 3: the pivot is 150 on the next frame"), static_cast<float>(GetPlayer()->GetCameraBoom()->TargetOffset.Z), 150.f, 0.01f);

		// Cops and their corpses don't push the camera in. Preset 0: a cop 2 m behind stands on the boom's line.
		SetCameraCVar(TEXT("gs.Camera.Preset"), 0.f);
		S->Cop = SpawnFrozenCop(FVector(S->PlayerLocation.X, S->PlayerLocation.Y, 0.f) - S->Dir * 200.f);
		GetPC()->SetControlRotation(S->Dir.Rotation());
	});
	WaitWorldSeconds(this, 0.5);
	Step([this, S]()
	{
		if (!TestTrue(TEXT("A cop behind the player"), S->Cop.IsValid()))
		{
			return;
		}
		TestEqual(TEXT("A cop's capsule ignores the camera channel"), static_cast<int32>(S->Cop->GetCapsuleComponent()->GetCollisionResponseToChannel(ECC_Camera)), static_cast<int32>(ECR_Ignore));
		TestEqual(TEXT("A cop's body mesh ignores the camera channel"), static_cast<int32>(S->Cop->GetMesh()->GetCollisionResponseToChannel(ECC_Camera)), static_cast<int32>(ECR_Ignore));
		TestEqual(TEXT("A cop behind the player: the camera isn't pushed in"), GetPlayer()->GetCameraCollisionFraction(), 1.f, 0.001f);
		TestTrue(TEXT("A cop behind the player: the camera stays at the full arm"), FVector::Dist(GetViewLocation(), GetUnblockedCameraLocation(350.f)) < 2.f);
		ApplyDamage(S->Cop->GetAbilitySystemComponent(), 100000.f, GetPlayerASC());
	});
	WaitWorldSeconds(this, 0.75);
	Step([this, S]()
	{
		if (S->Cop.IsValid())
		{
			TestEqual(TEXT("A corpse ignores the camera channel"), static_cast<int32>(S->Cop->GetMesh()->GetCollisionResponseToChannel(ECC_Camera)), static_cast<int32>(ECR_Ignore));
		}
		TestTrue(TEXT("A corpse behind the player: the camera stays at the full arm"), FVector::Dist(GetViewLocation(), GetUnblockedCameraLocation(350.f)) < 2.f);
		RemoveAllEnemies(GetPIEWorld());

		// A wall 4 m behind the player in preset 2 (arm 7 m): the camera comes in to stay in front of it.
		SetCameraCVar(TEXT("gs.Camera.Preset"), 2.f);
		S->Wall = SpawnWallBehindPlayer(S->PlayerLocation, S->Dir, 400.f);
		TestTrue(TEXT("Spawned a wall behind the player"), S->Wall.IsValid());
	});
	WaitWorldSeconds(this, 1.0);
	Step([this, S]()
	{
		const AGSCharacter* Player = GetPlayer();
		const float Behind = -FVector::DotProduct(GetViewLocation() - Player->GetActorLocation(), S->Dir);
		AddInfo(FString::Printf(TEXT("[camera] wall 4 m behind: the camera is %.0f cm behind the player, arm fraction %.2f (soft probe %.2f)"),
			Behind, Player->GetCameraCollisionFraction(), Player->GetCameraSoftProbeFraction()));
		TestTrue(TEXT("Wall: the soft probe hits it"), Player->GetCameraSoftProbeFraction() < 1.f);
		TestTrue(TEXT("Wall: the arm eased in"), Player->GetCameraCollisionFraction() < 0.7f);
		TestTrue(TEXT("Wall: the camera is in front of the wall"), Behind < 400.f - 10.f);

		// The wall goes: the camera eases back out, never a jump.
		S->FullDistance = FVector::Dist(GetUnblockedCameraLocation(700.f), Player->GetCameraPivotLocation());
		S->LastDistance = FVector::Dist(GetViewLocation(), Player->GetCameraPivotLocation());
		S->LastTime = S->StartTime = GetPIEWorld()->GetTimeSeconds();
		S->MaxOutStepOverAllowed = 0.f;
		S->FirstFrameDistance = -1.f;
		S->Wall->Destroy();
	});
	WaitUntil(this, TEXT("the camera to ease back out"), [S]()
	{
		const AGSCharacter* Player = GetPlayer();
		const double Now = GetPIEWorld()->GetTimeSeconds();
		const float Distance = FVector::Dist(GetViewLocation(), Player->GetCameraPivotLocation());
		if (Now > S->LastTime)
		{
			const float Allowed = (S->FullDistance - S->LastDistance) * FMath::Min(static_cast<float>(Now - S->LastTime) * Player->GetMovementSettings()->CollisionPullOutSpeed, 1.f);
			S->MaxOutStepOverAllowed = FMath::Max(S->MaxOutStepOverAllowed, (Distance - S->LastDistance) - Allowed);
			if (S->FirstFrameDistance < 0.f)
			{
				S->FirstFrameDistance = Distance;
			}
			S->LastDistance = Distance;
			S->LastPollTime = Now;
			S->LastTime = Now;
		}
		return FMath::Abs(Distance - S->FullDistance) < 2.f || Now - S->StartTime > 4.0;
	});
	Step([this, S]()
	{
		AddInfo(FString::Printf(TEXT("[camera] the wall gone: first frame %.0f of %.0f cm, back to full in %.2f s"),
			S->FirstFrameDistance, S->FullDistance, GetPIEWorld()->GetTimeSeconds() - S->StartTime));
		TestTrue(TEXT("Wall gone: the first frame is no jump back out"), S->FirstFrameDistance < S->FullDistance * 0.75f);
		TestTrue(TEXT("Wall gone: every frame eases out (no step beyond the blend)"), S->MaxOutStepOverAllowed < 3.f);
		TestTrue(TEXT("Wall gone: the camera is back at the full arm"), FMath::Abs(S->LastDistance - S->FullDistance) < 2.f);

		// Backing up into a wall at a run (6 m/s) from 12 m: the camera comes in frame by frame, never through the wall.
		S->Wall = SpawnWallBehindPlayer(S->PlayerLocation, S->Dir, 1200.f);
		S->WallFace = 1200.f;
		S->MaxDrop = 0.f;
		S->WorstWallGap = 1e9f;
		S->LastDistance = FVector::Dist(GetViewLocation(), GetPlayer()->GetCameraPivotLocation());
		S->LastTime = S->StartTime = GetPIEWorld()->GetTimeSeconds();
	});
	WaitUntil(this, TEXT("backing into the wall"), [S]()
	{
		AGSCharacter* Player = GetPlayer();
		const double Now = GetPIEWorld()->GetTimeSeconds();
		const float Moved = FMath::Min(static_cast<float>(Now - S->StartTime) * 600.f, 1200.f - 150.f);
		Player->SetActorLocation(S->PlayerLocation - S->Dir * Moved);
		const FVector WallPoint = S->PlayerLocation - S->Dir * S->WallFace;
		S->WorstWallGap = FMath::Min(S->WorstWallGap, static_cast<float>(FVector::DotProduct(GetViewLocation() - WallPoint, S->Dir)));
		const float Distance = FVector::Dist(GetViewLocation(), Player->GetCameraPivotLocation());
		S->MaxDrop = FMath::Max(S->MaxDrop, S->LastDistance - Distance);
		S->LastDistance = Distance;
		return Moved >= 1200.f - 150.f && Now - S->StartTime > 2.5;
	}, 20.0);
	Step([this, S]()
	{
		AddInfo(FString::Printf(TEXT("[camera] backing into a wall at 6 m/s: largest one-frame pull-in %.0f cm, closest camera to the wall %.0f cm"), S->MaxDrop, S->WorstWallGap));
		TestTrue(TEXT("Backing into a wall: no big one-frame pull-in (< 60 cm)"), S->MaxDrop < 60.f);
		TestTrue(TEXT("Backing into a wall: the camera never goes through it"), S->WorstWallGap > 0.f);
		if (S->Wall.IsValid())
		{
			S->Wall->Destroy();
		}

		// The town's narrow spots: up to four pieces of cover near the centre, the player 80 cm from one side.
		S->Spots.Reset();
		for (TActorIterator<AStaticMeshActor> It(GetPIEWorld()); It && S->Spots.Num() < 4; ++It)
		{
			if (!It->GetActorLabel().StartsWith(TEXT("Cover_")) || It->GetActorLocation().Size2D() > 6000.f)
			{
				continue;
			}
			FVector Origin, Extent;
			It->GetActorBounds(true, Origin, Extent);
			const FVector Spot(Origin.X - Extent.X - 80.f, Origin.Y, GetPlayer()->GetActorLocation().Z);
			FCollisionQueryParams Params(SCENE_QUERY_STAT(GSCameraSpot), false, GetPlayer());
			if (!GetPIEWorld()->OverlapAnyTestByChannel(Spot, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(50.f, 90.f), Params))
			{
				S->Spots.Add(Spot);
			}
		}
		TestTrue(FString::Printf(TEXT("Narrow spots found next to the town's cover (%d)"), S->Spots.Num()), S->Spots.Num() >= 3);
		SpeedUpWorld(3.f); // the turns and walks below: game time x3 (the ease-out check is dt-aware)
	});
	// Each spot: a full turn of the camera in 3 s (pitch -15), every frame checked. Preset 3 (the default), then
	// preset 0 (the camera before 61b) at the same spots for comparison.
	AddTurnSweep(3, TEXT("town narrow spots"));
	AddTurnSweep(0, TEXT("town narrow spots"));
	// For comparison with the hub's walls (Prompt 61e): the same walk round the biggest piece of cover near the town's
	// centre, 1.5 m out from it.
	Step([this, S]()
	{
		const AStaticMeshActor* Biggest = nullptr;
		FVector BigOrigin(0.f), BigExtent(0.f);
		for (TActorIterator<AStaticMeshActor> It(GetPIEWorld()); It; ++It)
		{
			FVector Origin, Extent;
			It->GetActorBounds(true, Origin, Extent);
			if (It->GetActorLabel().StartsWith(TEXT("Cover_")) && Origin.Size2D() < 6000.f && Extent.X * Extent.Y > BigExtent.X * BigExtent.Y)
			{
				Biggest = *It;
				BigOrigin = Origin;
				BigExtent = Extent;
			}
		}
		if (!TestNotNull(TEXT("Town: a big piece of cover near the centre"), Biggest))
		{
			return;
		}
		const float Z = GetPlayer()->GetActorLocation().Z;
		const float Out = 150.f;
		const FVector C0(BigOrigin.X - BigExtent.X - Out, BigOrigin.Y - BigExtent.Y - Out, Z), C1(BigOrigin.X + BigExtent.X + Out, BigOrigin.Y - BigExtent.Y - Out, Z);
		const FVector C2(BigOrigin.X + BigExtent.X + Out, BigOrigin.Y + BigExtent.Y + Out, Z), C3(BigOrigin.X - BigExtent.X - Out, BigOrigin.Y + BigExtent.Y + Out, Z);
		S->Waypoints = { C0, C1, C2, C3, C0 };
		S->TownLoop = 4.f * (BigExtent.X + BigExtent.Y + 2.f * Out); // the loop's perimeter
		AddInfo(FString::Printf(TEXT("[camera] town walk: round %s (%.0f x %.0f m)"), *Biggest->GetActorLabel(), BigExtent.X / 50.f, BigExtent.Y / 50.f));
	});
	AddWalk(TEXT("town walk (1.5 m out round the biggest cover near the centre)"));
	Step([this, S]()
	{
		TestTrue(FString::Printf(TEXT("Town walk: most of the loop was walked (%.0f of %.0f m)"), S->Walked / 100.f, S->TownLoop / 100.f), S->Walked > S->TownLoop * 0.6f);
	});
	Step([]()
	{
		ResetCameraCVars();
		RestoreWorldSpeed();
	});
	EndPIE();
	WaitUntil(this, TEXT("PIE to end"), []() { return GetPIEWorld() == nullptr; }, 30.0);

	// The hub: the default preset (3) is in use there, and the preset switches there too.
	BeginPIE(this, HubMap);
	Step([this]()
	{
		TestEqual(TEXT("Hub: the default preset (3) -> arm 875"), GetPlayer()->GetCameraArmLength(), 875.f, 0.01f);
		TestEqual(TEXT("Hub: the default preset (3) -> pivot 150"), GetPlayer()->GetCameraPivotHeight(), 150.f, 0.01f);
		SetCameraCVar(TEXT("gs.Camera.Preset"), 2.f);
	});
	WaitFrames(this, 2);
	Step([this]()
	{
		TestEqual(TEXT("Hub: gs.Camera.Preset 2 -> arm 700"), GetPlayer()->GetCameraArmLength(), 700.f, 0.01f);
		TestEqual(TEXT("Hub: gs.Camera.Preset 2 -> pivot 100"), GetPlayer()->GetCameraPivotHeight(), 100.f, 0.01f);
		SetCameraCVar(TEXT("gs.Camera.Preset"), 0.f);
	});
	WaitFrames(this, 2);
	Step([this, S]()
	{
		TestEqual(TEXT("Hub: gs.Camera.Preset 0 -> arm 350"), GetPlayer()->GetCameraArmLength(), 350.f, 0.01f);
		TestEqual(TEXT("Hub: gs.Camera.Preset 0 -> pivot 0"), GetPlayer()->GetCameraPivotHeight(), 0.f, 0.01f);
		ResetCameraCVars(); // back to the default, preset 3, for the hub's walls and the portal

		// Prompt 61e: the hub in preset 3. Three turn spots (a corner, the middle of a wall, beside the portal) and a walk
		// 1.5 m inside every wall, then round the portal at 2.5 m.
		SpeedUpWorld(3.f);
		const AGSMapBoundary* Boundary = AGSMapBoundary::Find(GetPIEWorld());
		const AGSStartRunPortal* Portal = nullptr;
		for (TActorIterator<AGSStartRunPortal> It(GetPIEWorld()); It; ++It)
		{
			Portal = *It;
		}
		if (!TestNotNull(TEXT("Hub: the map boundary"), Boundary) || !TestNotNull(TEXT("Hub: the Start Run portal"), Portal))
		{
			return;
		}
		const FBox Box = Boundary->GetPlayBounds();
		const float Z = GetPlayer()->GetActorLocation().Z;
		const FVector P = Portal->GetActorLocation();
		S->Spots.Reset();
		FCollisionQueryParams Params(SCENE_QUERY_STAT(GSCameraHubSpot), false, GetPlayer());
		for (const FVector& Spot : { FVector(Box.Max.X - 100.f, Box.Max.Y - 100.f, Z), FVector(Box.Max.X - 100.f, Box.GetCenter().Y, Z), FVector(P.X + 300.f, P.Y, Z) })
		{
			if (!GetPIEWorld()->OverlapAnyTestByChannel(Spot, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(50.f, 90.f), Params))
			{
				S->Spots.Add(Spot);
			}
		}
		TestEqual(TEXT("Hub: three free turn spots"), S->Spots.Num(), 3);

		const float Inset = 150.f;
		const FVector C0(Box.Min.X + Inset, Box.Min.Y + Inset, Z), C1(Box.Max.X - Inset, Box.Min.Y + Inset, Z);
		const FVector C2(Box.Max.X - Inset, Box.Max.Y - Inset, Z), C3(Box.Min.X + Inset, Box.Max.Y - Inset, Z);
		S->Waypoints = { C0, C1, C2, C3, C0 };
		for (int32 Point = 0; Point <= 12; ++Point)
		{
			const float Angle = PI + 2.f * PI * Point / 12.f;
			S->Waypoints.Add(FVector(P.X + 250.f * FMath::Cos(Angle), P.Y + 250.f * FMath::Sin(Angle), Z));
		}
	});
	AddTurnSweep(3, TEXT("hub (corner, wall, portal)"));
	AddWalk(TEXT("hub walk (1.5 m inside every wall, then round the portal at 2.5 m)"));
	Step([this, S]()
	{
		TestTrue(TEXT("Hub walk: the loop and the portal circle were walked (over 150 m)"), S->Walked > 15000.f);
		TestEqual(TEXT("Hub walk: still in the hub (the portal wasn't entered)"), GetHubGameMode() != nullptr, true);
		RestoreWorldSpeed();
	});
	EndPIE();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSCameraShotsTest, "BanditBaller.Camera.ShotsHitCrosshair", GSTests::TestFlags)
bool FGSCameraShotsTest::RunTest(const FString& Parameters)
{
	struct FState
	{
		FVector PlayerLocation = FVector::ZeroVector;
		FVector Dir = FVector::ForwardVector;
		TWeakObjectPtr<AGSEnemyCharacter> Cop;
		TWeakObjectPtr<AStaticMeshActor> Wall;
		double StartTime = 0.0;
		float HealthBefore = 0.f;
		int32 Cases = 0;
		int32 Hits = 0;
		int32 AlongBefore = 0;
		float WorstBodyClearance = 1e9f;
		FString WorstBodyCase;
	};
	TSharedRef<FState> S = MakeShared<FState>();

	BeginPIE(this);
	Step([this, S]()
	{
		ResetCameraCVars();
		// Game time x4 (Prompt 61e; was x2): every wait here is game time for blends and the soft collision to settle,
		// and the shot itself is instant.
		SpeedUpWorld(4.f);
		GetGameMode()->SetRoundTimerPaused(true);
		UGSDebugLibrary::SetGodMode(GetPC(), true);
		// A zero-spread rifle, so "where the crosshair is" is one exact line.
		UGSWeaponData* Exact = DuplicateObject<UGSWeaponData>(UGSDebugLibrary::FindWeaponData(TEXT("Rifle")), GetTransientPackage());
		Exact->HipSpread = 0.f;
		Exact->ADSSpread = 0.f;
		UGSDebugLibrary::GiveWeaponTo(GetPC(), Exact);
		TestTrue(TEXT("A clear lane on the ring road"), PlaceCameraTestPlayer(S->PlayerLocation, S->Dir));
	});

	auto AimAtCopFor = [this, S](double Seconds)
	{
		Step([S]() { S->StartTime = GetPIEWorld()->GetTimeSeconds(); });
		WaitUntil(this, TEXT("the view to settle on the cop"), [S, Seconds]()
		{
			if (S->Cop.IsValid())
			{
				GetPC()->SetControlRotation(GetPlayer()->GetControlRotationToAim(S->Cop->GetActorLocation() + FVector(0.f, 0.f, 30.f)));
			}
			return GetPIEWorld()->GetTimeSeconds() - S->StartTime >= Seconds;
		});
	};

	// Every preset, hip and aiming, at 10 m and at 30 m: the crosshair is on the cop and the shot hits it.
	for (int32 Index = 0; Index < 4; ++Index)
	{
		for (const bool bAim : { false, true })
		{
			for (const float Distance : { 1000.f, 3000.f })
			{
				Step([S, Index, bAim, Distance]()
				{
					SetCameraCVar(TEXT("gs.Camera.Preset"), static_cast<float>(Index));
					GetPlayer()->SetAimingForDebug(bAim);
					GetPlayer()->TeleportTo(S->PlayerLocation, S->Dir.Rotation());
					S->Cop = SpawnToughCop(FVector(S->PlayerLocation.X, S->PlayerLocation.Y, 0.f) + S->Dir * Distance);
				});
				AimAtCopFor(1.0);
				Step([this, S, Index, bAim, Distance]()
				{
					const FString Case = FString::Printf(TEXT("preset %d, %s, %.0f m"), Index, bAim ? TEXT("aiming") : TEXT("hip"), Distance / 100.f);
					if (!TestTrue(FString::Printf(TEXT("%s: a cop ahead"), *Case), S->Cop.IsValid()))
					{
						return;
					}
					FCollisionQueryParams Params(SCENE_QUERY_STAT(GSCameraShotTest), false);
					Params.AddIgnoredActor(GetPlayer());
					Params.AddIgnoredActor(GetPlayer()->GetWeaponComponent()->GetCurrentWeapon());
					FHitResult Hit;
					const FVector View = GetViewLocation();
					GetPIEWorld()->LineTraceSingleByChannel(Hit, View, View + GetPC()->PlayerCameraManager->GetCameraRotation().Vector() * 10000.f, ECC_Visibility, Params);
					TestTrue(FString::Printf(TEXT("%s: the crosshair is on the cop (it is on %s, %.0f cm away; arm %.0f, camera %.0f cm from the cop, %.0f cm above the player)"), *Case, *GetNameSafe(Hit.GetActor()), Hit.Distance,
						GetPlayer()->GetCameraBoom()->TargetArmLength, FVector::Dist(View, S->Cop->GetActorLocation()), View.Z - GetPlayer()->GetActorLocation().Z), Hit.GetActor() == S->Cop.Get());
					S->HealthBefore = GetActorHealth(S->Cop.Get());
					TapInput(GSGameplayTags::Ability_Fire);
					const float Dealt = S->HealthBefore - GetActorHealth(S->Cop.Get());
					TestEqual(FString::Printf(TEXT("%s: the shot hits the cop (20)"), *Case), Dealt, 20.f, 0.01f);
					++S->Cases;
					S->Hits += Dealt > 0.f ? 1 : 0;
					S->Cop->Destroy();
				});
				WaitWorldSeconds(this, 0.2); // the burst ends before the next shot
			}
		}
	}

	// The crosshair never rests on the player: every preset, hip and aiming, both shoulders, looking down to up.
	for (int32 Index = 0; Index < 4; ++Index)
	{
		for (const bool bAim : { false, true })
		{
			for (const bool bLeft : { false, true })
			{
				Step([S, Index, bAim, bLeft]()
				{
					SetCameraCVar(TEXT("gs.Camera.Preset"), static_cast<float>(Index));
					GetPlayer()->SetAimingForDebug(bAim);
					if ((GetPlayer()->GetShoulderSide() < 0.f) != bLeft)
					{
						GetPlayer()->SwapShoulderForDebug();
					}
				});
				WaitWorldSeconds(this, 1.0); // aim and shoulder blends settle
				for (const float Pitch : { -60.f, -30.f, 0.f, 30.f })
				{
					Step([S, Pitch]() { GetPC()->SetControlRotation(FRotator(Pitch, S->Dir.Rotation().Yaw, 0.f)); });
					WaitWorldSeconds(this, 0.3); // the soft collision settles when the ground pushes the camera in
					Step([this, S, Index, bAim, bLeft, Pitch]()
					{
						const AGSCharacter* Player = GetPlayer();
						const UCapsuleComponent* Capsule = Player->GetCapsuleComponent();
						const FVector Up = FVector::UpVector * (Capsule->GetScaledCapsuleHalfHeight() - Capsule->GetScaledCapsuleRadius());
						const FVector View = GetViewLocation();
						const FVector RayEnd = View + GetPC()->PlayerCameraManager->GetCameraRotation().Vector() * 10000.f;
						FVector OnRay, OnAxis;
						FMath::SegmentDistToSegmentSafe(View, RayEnd, Player->GetActorLocation() - Up, Player->GetActorLocation() + Up, OnRay, OnAxis);
						const float Clearance = FVector::Dist(OnRay, OnAxis) - Capsule->GetScaledCapsuleRadius();
						const FString Case = FString::Printf(TEXT("preset %d, %s, %s shoulder, pitch %+.0f"), Index, bAim ? TEXT("aiming") : TEXT("hip"), bLeft ? TEXT("left") : TEXT("right"), Pitch);
						TestTrue(FString::Printf(TEXT("%s: the crosshair isn't on the player (%.0f cm clear)"), *Case, Clearance), Clearance > 0.f);
						if (Clearance < S->WorstBodyClearance)
						{
							S->WorstBodyClearance = Clearance;
							S->WorstBodyCase = Case;
						}
					});
				}
			}
		}
	}
	Step([this, S]()
	{
		AddInfo(FString::Printf(TEXT("[camera] crosshair vs the player's capsule: closest %.0f cm clear (%s)"), S->WorstBodyClearance, *S->WorstBodyCase));
		GetPlayer()->SetAimingForDebug(false);
		if (GetPlayer()->GetShoulderSide() < 0.f)
		{
			GetPlayer()->SwapShoulderForDebug();
		}
	});

	// Cover the crosshair clears but the gun's line doesn't (presets 2 and 3, the cop 10 m ahead): the shot goes along
	// the crosshair's ray and hits the cop. Cover that also blocks the crosshair: the shot hits the cover.
	for (const int32 Index : { 2, 3 })
	{
		Step([S, Index]()
		{
			SetCameraCVar(TEXT("gs.Camera.Preset"), static_cast<float>(Index));
			GetPlayer()->TeleportTo(S->PlayerLocation, S->Dir.Rotation());
			S->Cop = SpawnToughCop(FVector(S->PlayerLocation.X, S->PlayerLocation.Y, 0.f) + S->Dir * 1000.f);
		});
		AimAtCopFor(1.0);
		Step([this, S, Index]()
		{
			if (!TestTrue(TEXT("A cop ahead"), S->Cop.IsValid()))
			{
				return;
			}
			// Where the crosshair's ray and the gun's line pass 2.5 m ahead of the player.
			const FVector View = GetViewLocation();
			const FVector Forward = GetPC()->PlayerCameraManager->GetCameraRotation().Vector();
			FCollisionQueryParams Params(SCENE_QUERY_STAT(GSCameraCoverTest), false);
			Params.AddIgnoredActor(GetPlayer());
			Params.AddIgnoredActor(GetPlayer()->GetWeaponComponent()->GetCurrentWeapon());
			FHitResult AimHit;
			GetPIEWorld()->LineTraceSingleByChannel(AimHit, View, View + Forward * 10000.f, ECC_Visibility, Params);
			const FVector AimPoint = AimHit.ImpactPoint;
			const FVector Muzzle = GetPlayer()->GetWeaponComponent()->GetCurrentWeapon()->GetMuzzleLocation();
			const float Ahead = FVector::DotProduct(GetPlayer()->GetActorLocation() - View, S->Dir) + 250.f; // depth from the camera
			const FVector OnRay = View + Forward * (Ahead / FVector::DotProduct(Forward, S->Dir));
			const FVector GunDir = (AimPoint - Muzzle).GetSafeNormal();
			const float GunAhead = FVector::DotProduct(OnRay - Muzzle, S->Dir);
			const FVector OnGunLine = Muzzle + GunDir * (GunAhead / FVector::DotProduct(GunDir, S->Dir));
			AddInfo(FString::Printf(TEXT("[camera] preset %d: 2.5 m ahead the crosshair's ray is %.0f cm above the ground, the gun's line %.0f cm"), Index, OnRay.Z, OnGunLine.Z));
			// Low cover in front of the gun: its top halfway between the two lines.
			const float Top = (OnRay.Z + OnGunLine.Z) * 0.5f;
			const bool bAlongY = FMath::Abs(S->Dir.Y) > FMath::Abs(S->Dir.X);
			const FVector Center(OnGunLine.X, OnGunLine.Y, Top * 0.5f);
			S->Wall = SpawnTestWall(Center, bAlongY ? FVector(2.f, 0.2f, Top / 100.f) : FVector(0.2f, 2.f, Top / 100.f));
			FHitResult Check;
			TestTrue(TEXT("Setup: the cover blocks the gun's line"), GetPIEWorld()->LineTraceSingleByChannel(Check, Muzzle, AimPoint, ECC_Visibility, Params) && Check.GetActor() == S->Wall.Get());
			TestTrue(TEXT("Setup: the crosshair still sees the cop over it"), GetPIEWorld()->LineTraceSingleByChannel(Check, View, View + Forward * 10000.f, ECC_Visibility, Params) && Check.GetActor() == S->Cop.Get());
			S->HealthBefore = GetActorHealth(S->Cop.Get());
			S->AlongBefore = UGSGameplayAbility_Fire::GetShotsAlongCrosshair();
			TapInput(GSGameplayTags::Ability_Fire);
			TestEqual(FString::Printf(TEXT("Preset %d: cover the crosshair clears: the shot hits the cop"), Index), S->HealthBefore - GetActorHealth(S->Cop.Get()), 20.f, 0.01f);
			TestTrue(FString::Printf(TEXT("Preset %d: ... along the crosshair's ray"), Index), UGSGameplayAbility_Fire::WasLastShotAlongCrosshair() && UGSGameplayAbility_Fire::GetShotsAlongCrosshair() == S->AlongBefore + 1);
		});
		WaitWorldSeconds(this, 0.2);
		Step([this, S, Index]()
		{
			if (!S->Wall.IsValid() || !S->Cop.IsValid())
			{
				return;
			}
			// Make the cover tall enough to block the crosshair too: the crosshair is on the cover, the shot hits it.
			const FVector Scale = S->Wall->GetActorScale3D();
			S->Wall->SetActorScale3D(FVector(Scale.X, Scale.Y, 6.f));
			S->Wall->SetActorLocation(FVector(S->Wall->GetActorLocation().X, S->Wall->GetActorLocation().Y, 300.f));
			S->HealthBefore = GetActorHealth(S->Cop.Get());
			TapInput(GSGameplayTags::Ability_Fire);
			TestEqual(FString::Printf(TEXT("Preset %d: cover over the crosshair: the cop is untouched"), Index), S->HealthBefore - GetActorHealth(S->Cop.Get()), 0.f, 0.01f);
			TestFalse(FString::Printf(TEXT("Preset %d: ... and the shot wasn't moved onto the crosshair's ray"), Index), UGSGameplayAbility_Fire::WasLastShotAlongCrosshair());
			S->Wall->Destroy();
			S->Cop->Destroy();
		});
		WaitWorldSeconds(this, 0.2);
	}
	Step([this, S]()
	{
		TestEqual(TEXT("Every shot from every preset hit what the crosshair was on"), S->Hits, S->Cases);
		TestEqual(TEXT("16 cases (4 presets x hip / aiming x 10 m / 30 m)"), S->Cases, 16);
		ResetCameraCVars();
		RestoreWorldSpeed();
	});
	EndPIE();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSCameraTiltShiftTest, "BanditBaller.Camera.TiltShift", GSTests::TestFlags)
bool FGSCameraTiltShiftTest::RunTest(const FString& Parameters)
{
	BeginPIE(this);
	Step([this]()
	{
		ResetCameraCVars();
		SpeedUpWorld(2.f);
		GetGameMode()->SetRoundTimerPaused(true);
		const UGSMovementSettings* Settings = GetPlayer()->GetMovementSettings();
		const UMaterial* Material = Settings ? Cast<UMaterial>(Settings->TiltShiftMaterial.LoadSynchronous()) : nullptr;
		if (!TestNotNull(TEXT("M_TiltShift on the movement settings"), Material))
		{
			return;
		}
		TestEqual(TEXT("A post-process material (drawn before the HUD, crosshair and health bars)"), static_cast<int32>(Material->MaterialDomain), static_cast<int32>(MD_PostProcess));
		TestTrue(TEXT("The top band ends well above the crosshair"), Settings->TiltShiftTopBandEnd < 0.45f);
		TestTrue(TEXT("The bottom band starts well below the crosshair"), Settings->TiltShiftBottomBandStart > 0.55f);

		TestEqual(TEXT("gs.Camera.TiltShift defaults to 0"), AGSCharacter::GetTiltShiftSetting(), 0.f);
		TestEqual(TEXT("Off: strength 0"), GetPlayer()->GetTiltShiftStrength(), 0.f);
		TestFalse(TEXT("Off: no post-process pass"), GetPlayer()->IsTiltShiftPassActive());
		TestEqual(TEXT("Off: no blendables on the camera"), GetPlayer()->GetFollowCamera()->PostProcessSettings.WeightedBlendables.Array.Num(), 0);
		SetCameraCVar(TEXT("gs.Camera.TiltShift"), 0.15f);
	});
	WaitFrames(this, 2);
	Step([this]()
	{
		const AGSCharacter* Player = GetPlayer();
		TestEqual(TEXT("0.15: strength 0.15"), Player->GetTiltShiftStrength(), 0.15f, 0.0001f);
		TestTrue(TEXT("0.15: the pass is on"), Player->IsTiltShiftPassActive());
		// The bottom band starts below the player's feet on screen.
		int32 SizeX = 0, SizeY = 0;
		GetPC()->GetViewportSize(SizeX, SizeY);
		const FBox Box = Player->GetMesh()->Bounds.GetBox();
		float Lowest = 0.f;
		for (int32 Corner = 0; Corner < 4; ++Corner)
		{
			FVector2D Screen;
			if (GetPC()->ProjectWorldLocationToScreen(FVector((Corner & 1) ? Box.Max.X : Box.Min.X, (Corner & 2) ? Box.Max.Y : Box.Min.Y, Box.Min.Z), Screen, true) && SizeY > 0)
			{
				Lowest = FMath::Max(Lowest, static_cast<float>(Screen.Y / SizeY));
			}
		}
		AddInfo(FString::Printf(TEXT("[tiltshift] the player's feet at %.2f of the screen height, the bottom band starts at %.2f"), Lowest, Player->GetTiltShiftBottomBandStart()));
		TestTrue(TEXT("0.15: the bottom band starts below the player"), Player->GetTiltShiftBottomBandStart() > Lowest);
		GetPlayer()->SetAimingForDebug(true);
	});
	WaitWorldSeconds(this, 0.1);
	Step([this]()
	{
		const float Strength = GetPlayer()->GetTiltShiftStrength();
		TestTrue(FString::Printf(TEXT("Aiming: it fades (%.3f)"), Strength), Strength > 0.f && Strength < 0.15f);
	});
	WaitWorldSeconds(this, 1.5);
	Step([this]()
	{
		TestEqual(TEXT("Aimed: faded out"), GetPlayer()->GetTiltShiftStrength(), 0.f);
		TestFalse(TEXT("Aimed: no pass"), GetPlayer()->IsTiltShiftPassActive());
		GetPlayer()->SetAimingForDebug(false);
	});
	WaitWorldSeconds(this, 1.5);
	Step([this]()
	{
		TestEqual(TEXT("Aim released: back to 0.15"), GetPlayer()->GetTiltShiftStrength(), 0.15f, 0.001f);
		TestTrue(TEXT("Aim released: the pass is back"), GetPlayer()->IsTiltShiftPassActive());
		SetCameraCVar(TEXT("gs.Camera.TiltShift"), 0.f);
	});
	WaitFrames(this, 2);
	Step([this]()
	{
		TestEqual(TEXT("Back to 0: strength 0"), GetPlayer()->GetTiltShiftStrength(), 0.f);
		TestFalse(TEXT("Back to 0: the pass is removed"), GetPlayer()->IsTiltShiftPassActive());
		TestEqual(TEXT("Back to 0: no blendables left"), GetPlayer()->GetFollowCamera()->PostProcessSettings.WeightedBlendables.Array.Num(), 0);
		ResetCameraCVars();
		RestoreWorldSpeed();
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// Prompt 61c: a type's share of a generated wave (UGSEnemyData::MaxWaveShare; the Rusher 30%).
// ---------------------------------------------------------------------------

namespace GSTypeShareTests
{
	/** "10 BC, 21 R (4), 7 PO = 38": count per type, Rusher packs in brackets. Rushers = the real Rusher or its copy. */
	FString DescribeWaveByType(const TArray<UGSEnemyData*>& Wave, const TArray<int32>& Sizes, const UGSEnemyData* RusherA, const UGSEnemyData* RusherB)
	{
		int32 Beat = 0, Rush = 0, Patrol = 0, Packs = 0, Next = 0;
		for (const int32 Size : Sizes)
		{
			const UGSEnemyData* Data = Wave.IsValidIndex(Next) ? Wave[Next] : nullptr;
			if (Data && (Data == RusherA || Data == RusherB))
			{
				Rush += Size;
				++Packs;
			}
			else if (Data && Data->bRanged)
			{
				Patrol += Size;
			}
			else
			{
				Beat += Size;
			}
			Next += Size;
		}
		return FString::Printf(TEXT("%2d BC, %2d R (%2d), %2d PO = %2d"), Beat, Rush, Packs, Patrol, Wave.Num());
	}

	int32 CountOf(const TArray<UGSEnemyData*>& Wave, const UGSEnemyData* Type)
	{
		int32 Count = 0;
		for (const UGSEnemyData* Data : Wave)
		{
			Count += Data == Type ? 1 : 0;
		}
		return Count;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSRoundTypeShareCapTest, "BanditBaller.Round.TypeShareCap", GSTests::TestFlags)
bool FGSRoundTypeShareCapTest::RunTest(const FString& Parameters)
{
	using namespace GSTypeShareTests;
	BeginPIE(this);
	Step([this]()
	{
		AGSGameMode* GameMode = GetGameMode();
		UGSEnemyData* Rusher = UGSDebugLibrary::FindEnemyData(TEXT("Rusher"));
		UGSEnemyData* Beat = UGSDebugLibrary::FindEnemyData(TEXT("BeatCop"));
		UGSEnemyData* Patrol = UGSDebugLibrary::FindEnemyData(TEXT("PatrolOfficer"));
		if (!TestNotNull(TEXT("AGSGameMode"), GameMode) || !TestNotNull(TEXT("DA_Enemy_Rusher"), Rusher) || !TestNotNull(TEXT("DA_Enemy_BeatCop"), Beat)
			|| !TestNotNull(TEXT("DA_Enemy_PatrolOfficer"), Patrol))
		{
			return;
		}
		GameMode->SetRoundTimerPaused(true);
		UGSWaveDirector* Director = GameMode->GetWaveDirector();
		const UGSWaveSettings& Settings = Director->GetSettings();
		TestEqual(TEXT("DA_Enemy_Rusher: MaxWaveShare 0.3"), Rusher->MaxWaveShare, 0.3f, 0.0001f);
		TestEqual(TEXT("DA_Enemy_BeatCop: MaxWaveShare 0 (no limit)"), Beat->MaxWaveShare, 0.f);
		TestEqual(TEXT("DA_Enemy_PatrolOfficer: MaxWaveShare 0 (no limit)"), Patrol->MaxWaveShare, 0.f);
		TestEqual(TEXT("DA_WaveSettings: MaxRangedShare 0.5 (Prompt 64b)"), Settings.MaxRangedShare, 0.5f, 0.0001f);
		// Prompt 61h: the rounds' Rushers are light cops (their share: Crowd.Rounds). The per-type share is a rule of the
		// purchase, checked here on the old pool and budgets (Beat Cop, Rusher, Patrol Officer; 5 + 5 x round).
		TestFalse(TEXT("The full Rusher is in no pool"), Settings.EnemyPool.Contains(Rusher));
		TArray<TObjectPtr<UGSEnemyData>> OldPool = { Beat, Rusher, Patrol };

		// The same pool with the Rusher at MaxWaveShare 0: the purchase from before Prompt 61c.
		UGSEnemyData* Uncapped = DuplicateObject<UGSEnemyData>(Rusher, GetTransientPackage(),
			MakeUniqueObjectName(GetTransientPackage(), UGSEnemyData::StaticClass(), TEXT("DA_Enemy_Rusher_NoShare")));
		Uncapped->MaxWaveShare = 0.f;
		TArray<TObjectPtr<UGSEnemyData>> UncappedPool;
		for (UGSEnemyData* Data : OldPool)
		{
			UncappedPool.Add(Data == Rusher ? Uncapped : Data);
		}

		// The budget a wave leaves must not buy a type no cap holds back (the Beat Cop: not ranged, no share).
		float CheapestFree = TNumericLimits<float>::Max();
		for (const UGSEnemyData* Data : OldPool)
		{
			if (Data && !Data->bRanged && !Data->HasWaveShareLimit())
			{
				CheapestFree = FMath::Min(CheapestFree, Data->GetMinArrivalCost());
			}
		}

		// Rounds 6-30, 10 seeds: never above 30% Rushers or 40% ranged, packs of 4-6, the budget spent.
		int32 Waves = 0, WithRushers = 0, OverWithoutShare = 0;
		float Highest = 0.f, HighestWithoutShare = 0.f;
		for (int32 Seed = 1; Seed <= 10; ++Seed)
		{
			for (int32 Round = 6; Round <= 30; ++Round)
			{
				const float Budget = (5.f + 5.f * Round);
				FRandomStream Stream(Seed * 1000 + Round);
				TArray<UGSEnemyData*> Wave;
				TArray<int32> Sizes;
				float Left = 0.f;
				UGSWaveDirector::PurchaseWaveFromStream(Stream, OldPool, Budget, Round, Settings.MaxGeneratedEnemies, Wave, &Left,
					Settings.MaxRangedShare, &Sizes);
				++Waves;
				const float Share = UGSWaveDirector::GetTypeShare(Wave, Rusher);
				Highest = FMath::Max(Highest, Share);
				WithRushers += Share > 0.f ? 1 : 0;
				if (Share > 0.3f + 0.0001f)
				{
					AddError(FString::Printf(TEXT("Seed %d round %d: %.1f%% Rushers, above 30%%"), Seed, Round, Share * 100.f));
				}
				if (UGSWaveDirector::GetRangedShare(Wave) > Settings.MaxRangedShare + 0.0001f)
				{
					AddError(FString::Printf(TEXT("Seed %d round %d: %.1f%% ranged, above 40%%"), Seed, Round, UGSWaveDirector::GetRangedShare(Wave) * 100.f));
				}
				float Spent = 0.f;
				for (const UGSEnemyData* Data : Wave)
				{
					Spent += Data->SpawnCost;
				}
				if (Spent > Budget + 0.001f || (Wave.Num() < Settings.MaxGeneratedEnemies && Left >= CheapestFree))
				{
					AddError(FString::Printf(TEXT("Seed %d round %d: spent %.1f of %.1f, %.1f left"), Seed, Round, Spent, Budget, Left));
				}
				int32 Next = 0;
				for (const int32 Size : Sizes)
				{
					if (Wave[Next] == Rusher && (Size < Rusher->GetPackMin() || Size > Rusher->GetPackMax()))
					{
						AddError(FString::Printf(TEXT("Seed %d round %d: a Rusher pack of %d"), Seed, Round, Size));
					}
					Next += Size;
				}

				// The Rusher at MaxWaveShare 0, the same stream: not limited.
				FRandomStream Same(Seed * 1000 + Round);
				TArray<UGSEnemyData*> Free;
				UGSWaveDirector::PurchaseWaveFromStream(Same, UncappedPool, Budget, Round, Settings.MaxGeneratedEnemies, Free, nullptr, Settings.MaxRangedShare);
				const float FreeShare = UGSWaveDirector::GetTypeShare(Free, Uncapped);
				HighestWithoutShare = FMath::Max(HighestWithoutShare, FreeShare);
				OverWithoutShare += FreeShare > 0.3f + 0.0001f ? 1 : 0;
			}
		}
		TestEqual(TEXT("250 generated waves checked"), Waves, 250);
		TestTrue(*FString::Printf(TEXT("Rushers are still bought (%d of 250 waves)"), WithRushers), WithRushers > 225);
		TestTrue(*FString::Printf(TEXT("The share is used: the highest is close to 30%% (%.1f%%)"), Highest * 100.f), Highest > 0.25f);
		TestTrue(*FString::Printf(TEXT("MaxWaveShare 0 is no limit: the same waves go above 30%% (%d of 250, highest %.0f%%)"), OverWithoutShare,
			HighestWithoutShare * 100.f), OverWithoutShare > 200 && HighestWithoutShare > 0.5f);
		AddInfo(FString::Printf(TEXT("[wave] rounds 6-30, 10 seeds: highest Rusher share %.1f%% (cap 30%%); without the share %.1f%%, %d of 250 waves above 30%%"),
			Highest * 100.f, HighestWithoutShare * 100.f, OverWithoutShare));

		// A pool of only Beat Cops (no share): every enemy is one, the budget is spent.
		{
			FRandomStream Stream(61);
			TArray<TObjectPtr<UGSEnemyData>> BeatOnly = { Beat };
			TArray<UGSEnemyData*> Wave;
			UGSWaveDirector::PurchaseWaveFromStream(Stream, BeatOnly, 40.f, 10, Settings.MaxGeneratedEnemies, Wave, nullptr, Settings.MaxRangedShare);
			TestEqual(TEXT("No share: a Beat-Cop-only pool buys 40 Beat Cops with 40"), CountOf(Wave, Beat), 40);
		}
		// A pool of only capped Rushers: a pack of 4 is never 30% or less of the wave on its own, so nothing is bought.
		{
			FRandomStream Stream(62);
			TArray<TObjectPtr<UGSEnemyData>> RusherOnly = { Rusher };
			TArray<UGSEnemyData*> Wave;
			UGSWaveDirector::PurchaseWaveFromStream(Stream, RusherOnly, 100.f, 10, Settings.MaxGeneratedEnemies, Wave, nullptr, Settings.MaxRangedShare);
			TestEqual(TEXT("Room for fewer than PackMin: no pack is bought"), Wave.Num(), 0);
		}
		// Beat Cops and capped Rushers, budget 15: the share allows a pack only once 10 others are bought, and cuts it to fit.
		{
			int32 Cut = 0;
			for (int32 Seed = 1; Seed <= 200; ++Seed)
			{
				FRandomStream Stream(Seed);
				TArray<TObjectPtr<UGSEnemyData>> Mixed = { Beat, Rusher };
				TArray<UGSEnemyData*> Wave;
				TArray<int32> Sizes;
				UGSWaveDirector::PurchaseWaveFromStream(Stream, Mixed, 15.f, 10, Settings.MaxGeneratedEnemies, Wave, nullptr, Settings.MaxRangedShare, &Sizes);
				// Every arrival keeps the wave so far at or under 30% Rushers (the rule holds at every step, not only at the end).
				int32 Next = 0, Rushers = 0;
				for (const int32 Size : Sizes)
				{
					if (Wave[Next] == Rusher)
					{
						if (Rushers == 0 && Next < 10)
						{
							AddError(FString::Printf(TEXT("Seed %d: the first pack came after only %d others"), Seed, Next));
						}
						Rushers += Size;
						if (static_cast<float>(Rushers) > 0.3f * (Next + Size) + 0.0001f)
						{
							AddError(FString::Printf(TEXT("Seed %d: %d Rushers in the first %d enemies"), Seed, Rushers, Next + Size));
						}
						// A pack the share cut short: one more Rusher would not have fitted.
						Cut += (Size < Rusher->GetPackMax() && static_cast<float>(Rushers + 1) > 0.3f * (Next + Size + 1) + 0.0001f) ? 1 : 0;
					}
					Next += Size;
				}
			}
			AddInfo(FString::Printf(TEXT("[wave] Beat Cops + Rushers, budget 15, 200 seeds: %d pack(s) at the share's edge"), Cut));
		}

		// Prompt 61h (was "DT_Waves rows are not limited"): every round is built by the same rules; its specials (the
		// Patrol Officer) never include a full Rusher, and it has its crowd.
		for (int32 Round = 1; Round <= 5; ++Round)
		{
			TArray<TObjectPtr<UGSEnemyData>> Queue;
			TArray<uint8> Cops;
			Director->BuildRoundWave(Round, Queue, nullptr, nullptr, &Cops);
			TestFalse(*FString::Printf(TEXT("Round %d: no full Rusher"), Round), Queue.Contains(Rusher));
			TestEqual(*FString::Printf(TEXT("Round %d: its crowd is CopsByRound"), Round), Cops.Num(), GameMode->GetCrowdSettings()->GetCopsForRound(Round));
		}

		// Same seed, same waves; and the report: the purchase rule on the old pool, rounds 6-20 by type, before (no share)
		// and after, seeds 6101-6103, each from its round's own stream.
		FString Table;
		for (const int32 Seed : { 6101, 6102, 6103 })
		{
			GameMode->RestartRunWithSeed(Seed);
			Table += FString::Printf(TEXT("\n  seed %d:"), Seed);
			int32 TotalBefore = 0, TotalAfter = 0;
			for (int32 Round = 6; Round <= 20; ++Round)
			{
				TArray<TObjectPtr<UGSEnemyData>> Queue, Again;
				TArray<uint8> Cops, CopsAgain;
				Director->BuildRoundWave(Round, Queue, nullptr, nullptr, &Cops);
				Director->BuildRoundWave(Round, Again, nullptr, nullptr, &CopsAgain);
				TestTrue(*FString::Printf(TEXT("Seed %d round %d: the same seed gives the same round"), Seed, Round), Queue == Again && Cops == CopsAgain);

				FRandomStream AfterStream = UGSRunRandom::MakeRoundStream(GetPC(), Round);
				TArray<UGSEnemyData*> After;
				TArray<int32> Sizes;
				UGSWaveDirector::PurchaseWaveFromStream(AfterStream, OldPool, (5.f + 5.f * Round), Round, Settings.MaxGeneratedEnemies, After, nullptr,
					Settings.MaxRangedShare, &Sizes);
				TestTrue(*FString::Printf(TEXT("Seed %d round %d: the purchase is at most 30%% Rushers"), Seed, Round),
					UGSWaveDirector::GetTypeShare(After, Rusher) <= 0.3f + 0.0001f);

				FRandomStream Stream = UGSRunRandom::MakeRoundStream(GetPC(), Round);
				TArray<UGSEnemyData*> Before;
				TArray<int32> BeforeSizes;
				UGSWaveDirector::PurchaseWaveFromStream(Stream, UncappedPool, (5.f + 5.f * Round), Round, Settings.MaxGeneratedEnemies, Before, nullptr,
					Settings.MaxRangedShare, &BeforeSizes);
				TotalBefore += Before.Num();
				TotalAfter += After.Num();
				Table += FString::Printf(TEXT("\n    round %2d: before %s | after %s"), Round, *DescribeWaveByType(Before, BeforeSizes, Rusher, Uncapped),
					*DescribeWaveByType(After, Sizes, Rusher, Uncapped));
			}
			Table += FString::Printf(TEXT("\n    rounds 6-20 in total: before %d, after %d"), TotalBefore, TotalAfter);
		}
		AddInfo(TEXT("[wave] the purchase rule on the old pool, enemies by type (BC Beat Cop, R Rusher (packs), PO Patrol Officer):") + Table);
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------
// Prompt 61f: crowd test (light cops in UGSCrowdSubsystem)
// ---------------------------------------------------------------------------

namespace GSTests
{
	UGSCrowdSubsystem* GetCrowd()
	{
		return GetPIEWorld() ? GetPIEWorld()->GetSubsystem<UGSCrowdSubsystem>() : nullptr;
	}

	void CrowdConsole(const FString& Command)
	{
		GEngine->Exec(GetPIEWorld(), *Command);
	}

	/** Cops whose body (a capsule a little thinner than the agent radius) overlaps world geometry right now. */
	int32 CountCopsInsideGeometry(const UGSCrowdSubsystem* Crowd, FVector* OutFirst = nullptr)
	{
		const UGSCrowdSettings* Settings = Crowd->GetSettings();
		const float Radius = FMath::Max(Settings->AgentRadius - 5.f, 5.f);
		const FCollisionShape Capsule = FCollisionShape::MakeCapsule(Radius, 60.f);
		FCollisionObjectQueryParams Solid;
		Solid.AddObjectTypesToQuery(ECC_WorldStatic);
		Solid.AddObjectTypesToQuery(ECC_WorldDynamic);
		FCollisionQueryParams Params(SCENE_QUERY_STAT(GSCrowdTest), false);
		if (GetPlayer())
		{
			Params.AddIgnoredActor(GetPlayer());
		}
		int32 Inside = 0;
		for (const FVector& P : Crowd->GetPositions())
		{
			// Centre 100 cm up: the capsule spans 40-160 cm above the feet, inside the grid's obstacle band (30-170 cm).
			if (GetPIEWorld()->OverlapAnyTestByObjectType(P + FVector(0.f, 0.f, 100.f), FQuat::Identity, Solid, Capsule, Params))
			{
				if (Inside == 0 && OutFirst)
				{
					*OutFirst = P;
				}
				++Inside;
			}
		}
		return Inside;
	}

	float NearestCopDistance(const UGSCrowdSubsystem* Crowd, const FVector& To)
	{
		float Best = TNumericLimits<float>::Max();
		for (const FVector& P : Crowd->GetPositions())
		{
			Best = FMath::Min(Best, FVector::Dist2D(P, To));
		}
		return Best;
	}

	float ClosestCopPair(const UGSCrowdSubsystem* Crowd)
	{
		const TConstArrayView<FVector> P = Crowd->GetPositions();
		float Best = TNumericLimits<float>::Max();
		for (int32 i = 0; i < P.Num(); ++i)
		{
			for (int32 j = i + 1; j < P.Num(); ++j)
			{
				Best = FMath::Min(Best, FVector::Dist2D(P[i], P[j]));
			}
		}
		return Best;
	}

	struct FCrowdTestState
	{
		int32 EnemiesBefore = 0;
		int32 InsideFrames = 0;
		int32 InsideCops = 0;
		FVector FirstInside = FVector::ZeroVector;
		double WindowStart = 0.0;
		float LastHealth = 0.f;
		TArray<double> HitTimes;
		TArray<float> HitAmounts;
		FVector BuildingCenter = FVector::ZeroVector;
		FVector BuildingExtent = FVector::ZeroVector;
		FString BuildingName;
		FVector PlayerSpot = FVector::ZeroVector;
		int32 BehindPlaced = 0;
	};

	/** Poll every frame: count cops inside geometry (the crowd is never allowed in). */
	void TrackCrowdInsideGeometry(const TSharedRef<FCrowdTestState>& S)
	{
		if (const UGSCrowdSubsystem* Crowd = GetCrowd())
		{
			FVector First;
			const int32 Inside = CountCopsInsideGeometry(Crowd, &First);
			if (Inside > 0)
			{
				if (S->InsideFrames == 0)
				{
					S->FirstInside = First;
				}
				++S->InsideFrames;
				S->InsideCops = FMath::Max(S->InsideCops, Inside);
			}
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSCrowdTest, "BanditBaller.Crowd.Test", GSTests::TestFlags)
bool FGSCrowdTest::RunTest(const FString& Parameters)
{
	TSharedRef<FCrowdTestState> S = MakeShared<FCrowdTestState>();
	BeginPIE(this);
	Step([this, S]()
	{
		GetGameMode()->SetRoundTimerPaused(true); // stay in PreRound: no real cops
		SpeedUpWorld(4.f);
		CrowdConsole(TEXT("gs.God 1")); // the crowd would kill the player while closing in; god mode is off only for the touch window
		TestNotNull(TEXT("DA_CrowdSettings is set on BP_GSGameMode"), GetGameMode()->GetCrowdSettings());
		const UGSCrowdSettings* Settings = GetGameMode()->GetCrowdSettings();
		if (Settings)
		{
			TestNotNull(TEXT("Crowd mesh set (the Beat Cop type)"), Settings->Types.Num() > 0 ? Settings->Types[0].Mesh.Get() : nullptr);
			TestNotNull(TEXT("Crowd touch damage effect set"), Settings->DamageEffect.Get());
			TestEqual(TEXT("Touch damage 12 (the Beat Cop type)"), Settings->Types.Num() > 0 ? Settings->Types[0].TouchDamage : -1.f, 12.f);
			TestEqual(TEXT("Touch interval 0.5 s"), Settings->TouchInterval, 0.5f);
			TestEqual(TEXT("Spawn ring 20-60 m"), FVector2D(Settings->SpawnRingMin, Settings->SpawnRingMax), FVector2D(2000.f, 6000.f));
		}
		int32 Enemies = 0;
		for (TActorIterator<AGSEnemyCharacter> It(GetPIEWorld()); It; ++It)
		{
			++Enemies;
		}
		S->EnemiesBefore = Enemies;
		CrowdConsole(TEXT("gs.Crowd.Test 200"));

		UGSCrowdSubsystem* Crowd = GetCrowd();
		if (!TestNotNull(TEXT("Crowd subsystem"), Crowd))
		{
			return;
		}
		TestEqual(TEXT("gs.Crowd.Test 200 places 200 light cops"), Crowd->GetNumCops(), 200);
		TestEqual(TEXT("one instance per cop"), Crowd->GetNumInstances(), 200);
		int32 EnemiesAfter = 0;
		for (TActorIterator<AGSEnemyCharacter> It(GetPIEWorld()); It; ++It)
		{
			++EnemiesAfter;
		}
		TestEqual(TEXT("no AGSEnemyCharacter spawned"), EnemiesAfter, S->EnemiesBefore);
		const FVector PlayerLocation = GetPlayer()->GetActorLocation();
		int32 OffGround = 0, OutOfRing = 0, Unreachable = 0;
		for (const FVector& P : Crowd->GetPositions())
		{
			OffGround += Crowd->IsWalkable(P) ? 0 : 1;
			Unreachable += Crowd->GetFlowCost(P) >= 0 ? 0 : 1;
			const float D = FVector::Dist2D(P, PlayerLocation);
			OutOfRing += (D < Settings->SpawnRingMin - Settings->CellSize || D > Settings->SpawnRingMax + Settings->CellSize) ? 1 : 0;
		}
		TestEqual(TEXT("every cop starts on a walkable cell"), OffGround, 0);
		TestEqual(TEXT("every cop starts where the flow field reaches the player"), Unreachable, 0);
		TestEqual(TEXT("every cop starts 20-60 m from the player"), OutOfRing, 0);
		TestEqual(TEXT("no cop starts inside geometry"), CountCopsInsideGeometry(Crowd), 0);
		AddInfo(FString::Printf(TEXT("[crowd] nearest cop at the start: %.1f m"), NearestCopDistance(Crowd, PlayerLocation) / 100.f));
		S->WindowStart = GetPIEWorld()->GetTimeSeconds();
	});
	// They move toward the player: the nearest gets within 3 m within 20 s of game time, never inside geometry on the way.
	WaitUntil(this, TEXT("the nearest light cop within 3 m of the player"), [S]()
	{
		TrackCrowdInsideGeometry(S);
		const UGSCrowdSubsystem* Crowd = GetCrowd();
		return Crowd && GetPlayer() && NearestCopDistance(Crowd, GetPlayer()->GetActorLocation()) <= 300.f;
	}, 30.0);
	Step([this, S]()
	{
		const double Took = GetPIEWorld()->GetTimeSeconds() - S->WindowStart;
		TestTrue(FString::Printf(TEXT("the nearest gets within 3 m in under 20 s of game time (%.1f s)"), Took), Took <= 20.0);
		S->WindowStart = GetPIEWorld()->GetTimeSeconds();
	});
	// Let the crowd surround the player (game time), still checking geometry every frame.
	WaitUntil(this, TEXT("8 s of game time with the crowd closing in"), [S]()
	{
		TrackCrowdInsideGeometry(S);
		return GetPIEWorld()->GetTimeSeconds() - S->WindowStart >= 8.0;
	}, 30.0);
	Step([this, S]()
	{
		const UGSCrowdSubsystem* Crowd = GetCrowd();
		TestEqual(FString::Printf(TEXT("no light cop inside geometry while the crowd closes in (first at %s)"), *S->FirstInside.ToCompactString()), S->InsideFrames, 0);
		const float Sep = Crowd->GetSettings()->SeparationDistance;
		const float Closest = ClosestCopPair(Crowd);
		TestTrue(FString::Printf(TEXT("no two cops closer than %.0f cm - 10 cm (closest pair %.1f cm)"), Sep, Closest), Closest >= Sep - 10.f);
		int32 Near = 0;
		for (const FVector& P : Crowd->GetPositions())
		{
			Near += FVector::Dist2D(P, GetPlayer()->GetActorLocation()) <= 500.f ? 1 : 0;
		}
		AddInfo(FString::Printf(TEXT("[crowd] after 8 s round the player: %d within 5 m, closest pair %.1f cm, %d flow rebuilds"), Near, Closest, Crowd->GetFlowRebuilds()));
		TestTrue(TEXT("the crowd gathers round the player (at least 15 within 5 m)"), Near >= 15);

		// Touch damage: god off, record every Health loss for 2 s of game time.
		TestTrue(TEXT("the player is alive and at full health before the touch window"), GetHealth(GetPlayerASC()) >= GetMaxHealth(GetPlayerASC()) - 0.01f);
		CrowdConsole(TEXT("gs.God 0"));
		S->LastHealth = GetHealth(GetPlayerASC());
		S->WindowStart = GetPIEWorld()->GetTimeSeconds();
	});
	WaitUntil(this, TEXT("2 s of game time touching the crowd, god mode off"), [S]()
	{
		const float Health = GetHealth(GetPlayerASC());
		if (Health < S->LastHealth - 0.01f)
		{
			S->HitTimes.Add(GetPIEWorld()->GetTimeSeconds());
			S->HitAmounts.Add(S->LastHealth - Health);
		}
		S->LastHealth = Health;
		return GetPIEWorld()->GetTimeSeconds() - S->WindowStart >= 2.0;
	}, 30.0);
	Step([this, S]()
	{
		TestTrue(FString::Printf(TEXT("touch damage hurts the player (%d hits in 2 s)"), S->HitTimes.Num()), S->HitTimes.Num() >= 1);
		TestTrue(FString::Printf(TEXT("at most one hit every 0.5 s: %d hits in 2 s"), S->HitTimes.Num()), S->HitTimes.Num() <= 5);
		for (int32 i = 0; i < S->HitAmounts.Num(); ++i)
		{
			TestEqual(TEXT("each touch hit is 12"), S->HitAmounts[i], 12.f, 0.01f);
			if (i > 0)
			{
				TestTrue(FString::Printf(TEXT("hits %d and %d at least 0.5 s apart (%.3f s)"), i, i + 1, S->HitTimes[i] - S->HitTimes[i - 1]),
					S->HitTimes[i] - S->HitTimes[i - 1] >= 0.5 - 0.001);
			}
		}
		// God mode on: no Health lost while they keep touching.
		CrowdConsole(TEXT("gs.God 1"));
		S->LastHealth = GetHealth(GetPlayerASC());
		S->HitTimes.Reset();
		S->WindowStart = GetPIEWorld()->GetTimeSeconds();
	});
	WaitUntil(this, TEXT("2 s of game time touching the crowd, god mode on"), [S]()
	{
		if (GetHealth(GetPlayerASC()) < S->LastHealth - 0.01f)
		{
			S->HitTimes.Add(GetPIEWorld()->GetTimeSeconds());
		}
		return GetPIEWorld()->GetTimeSeconds() - S->WindowStart >= 2.0;
	}, 30.0);
	Step([this, S]()
	{
		TestEqual(TEXT("gs.God 1: no Health lost to touches"), S->HitTimes.Num(), 0);
		TestTrue(TEXT("still touching (the crowd is at the player)"), NearestCopDistance(GetCrowd(), GetPlayer()->GetActorLocation()) <= GetCrowd()->GetSettings()->TouchRange);

		// A building between them: the player on one side of the plaza building, cops on the far side.
		UWorld* World = GetPIEWorld();
		AActor* Building = nullptr;
		for (TActorIterator<AStaticMeshActor> It(World); It; ++It)
		{
			if (It->GetActorLabel().Contains(TEXT("PlazaBuilding")))
			{
				Building = *It;
				break;
			}
		}
		if (!TestNotNull(TEXT("the town's plaza building"), Building))
		{
			return;
		}
		Building->GetActorBounds(false, S->BuildingCenter, S->BuildingExtent);
		S->BuildingName = Building->GetActorLabel();
		UGSCrowdSubsystem* Crowd = GetCrowd();
		CrowdConsole(TEXT("gs.Crowd.Test 0"));
		// Player on the -X side, cops on the +X side (first walkable spots 2-8 m out from the faces).
		auto FindSpot = [&](float Sign, float Y) -> FVector
		{
			for (float Out = 200.f; Out <= 800.f; Out += 50.f)
			{
				const FVector P(S->BuildingCenter.X + Sign * (S->BuildingExtent.X + Out), S->BuildingCenter.Y + Y, S->BuildingCenter.Z);
				if (Crowd->IsWalkable(P))
				{
					return P;
				}
			}
			return FVector::ZeroVector;
		};
		const FVector PlayerSpot = FindSpot(-1.f, 0.f);
		if (!TestFalse(TEXT("a walkable spot beside the building for the player"), PlayerSpot.IsZero()))
		{
			return;
		}
		S->PlayerSpot = FVector(PlayerSpot.X, PlayerSpot.Y, GetPlayer()->GetActorLocation().Z + 50.f);
		GetPlayer()->TeleportTo(S->PlayerSpot, GetPlayer()->GetActorRotation());
		TArray<FVector> Behind;
		for (float Y = -300.f; Y <= 300.f; Y += 100.f)
		{
			const FVector Spot = FindSpot(1.f, Y);
			if (!Spot.IsZero())
			{
				Behind.Add(Spot);
			}
		}
		S->BehindPlaced = Crowd->SpawnCrowdAt(GetPC(), Behind);
		TestTrue(FString::Printf(TEXT("cops placed behind %s (%d)"), *S->BuildingName, S->BehindPlaced), S->BehindPlaced >= 5);
		// The straight line from each cop to the player crosses the building.
		FHitResult Hit;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(GSCrowdTestLine), false, GetPlayer());
		int32 Blocked = 0;
		for (const FVector& P : Crowd->GetPositions())
		{
			Blocked += World->LineTraceSingleByObjectType(Hit, P + FVector(0.f, 0.f, 100.f), FVector(S->PlayerSpot.X, S->PlayerSpot.Y, P.Z + 100.f),
				FCollisionObjectQueryParams(ECC_WorldStatic), Params) ? 1 : 0;
		}
		TestEqual(TEXT("the building is between every cop and the player"), Blocked, S->BehindPlaced);
		S->InsideFrames = 0;
		S->InsideCops = 0;
		S->WindowStart = World->GetTimeSeconds();
	});
	WaitUntil(this, TEXT("every cop round the building to within 3 m of the player"), [S]()
	{
		TrackCrowdInsideGeometry(S);
		const UGSCrowdSubsystem* Crowd = GetCrowd();
		if (!Crowd || Crowd->GetNumCops() == 0 || !GetPlayer())
		{
			return false;
		}
		for (const FVector& P : Crowd->GetPositions())
		{
			if (FVector::Dist2D(P, GetPlayer()->GetActorLocation()) > 300.f)
			{
				return false;
			}
		}
		return true;
	}, 40.0);
	Step([this, S]()
	{
		const UGSCrowdSubsystem* Crowd = GetCrowd();
		AddInfo(FString::Printf(TEXT("[crowd] %d cops went round %s (%.0f x %.0f m) in %.1f s of game time"), S->BehindPlaced, *S->BuildingName,
			S->BuildingExtent.X / 50.f, S->BuildingExtent.Y / 50.f, GetPIEWorld()->GetTimeSeconds() - S->WindowStart));
		TestEqual(FString::Printf(TEXT("no cop inside geometry going round the building (first at %s)"), *S->FirstInside.ToCompactString()), S->InsideFrames, 0);
		const float Closest = ClosestCopPair(Crowd);
		TestTrue(FString::Printf(TEXT("no two cops closer than the separation distance - 10 cm round the player (%.1f cm)"), Closest),
			Closest >= Crowd->GetSettings()->SeparationDistance - 10.f);

		// gs.Crowd.Test 0 removes them all.
		CrowdConsole(TEXT("gs.Crowd.Test 0"));
		TestEqual(TEXT("gs.Crowd.Test 0 removes every light cop"), GetCrowd()->GetNumCops(), 0);
		TestEqual(TEXT("and every instance"), GetCrowd()->GetNumInstances(), 0);
		CrowdConsole(TEXT("gs.God 0"));
		RestoreWorldSpeed();
	});
	EndPIE();
	return true;
}


// ---------------------------------------------------------------------------
// Prompt 61g: crowd combat (light cops can be hurt, killed and paid for)
// ---------------------------------------------------------------------------

namespace GSTests
{
	const UGSCrowdSettings* CrowdSettingsAsset()
	{
		return LoadObject<UGSCrowdSettings>(nullptr, TEXT("/Game/BanditBaller/Data/DA_CrowdSettings.DA_CrowdSettings"));
	}

	/** A copy of DA_CrowdSettings, edited, set as the GameMode's crowd settings (cleared at the end of the test). */
	UGSCrowdSettings* UseCrowdSettingsCopy(TFunction<void(UGSCrowdSettings&)> Edit)
	{
		UGSCrowdSettings* Copy = DuplicateObject<UGSCrowdSettings>(CrowdSettingsAsset(), GetTransientPackage());
		if (Edit)
		{
			Edit(*Copy);
		}
		GetGameMode()->SetCrowdSettingsOverride(Copy);
		return Copy;
	}

	/** Replace the crowd with frozen light cops at these points (each must be on a walkable cell); returns their ids. */
	TArray<int32> PlaceFrozenCrowd(FAutomationTestBase* Test, const TArray<FVector>& At)
	{
		TArray<int32> Ids;
		UGSCrowdSubsystem* Crowd = GetCrowd();
		const int32 Placed = Crowd ? Crowd->SpawnCrowdAt(GetPC(), At) : 0;
		Test->TestEqual(TEXT("every light cop placed on walkable ground"), Placed, At.Num());
		if (Crowd)
		{
			Crowd->SetFrozenForTest(true);
			for (int32 i = 0; i < Crowd->GetNumCops(); ++i)
			{
				Ids.Add(Crowd->GetCopId(i));
			}
		}
		return Ids;
	}

	FVector CopCenterOf(int32 Id)
	{
		FVector Center = FVector::ZeroVector;
		if (const UGSCrowdSubsystem* Crowd = GetCrowd())
		{
			Crowd->GetCopCenter(Id, Center);
		}
		return Center;
	}

	float CopHealthOf(int32 Id)
	{
		const UGSCrowdSubsystem* Crowd = GetCrowd();
		return Crowd ? Crowd->GetCopHealth(Id) : -1.f;
	}

	int32 CountLivingCops(const TArray<int32>& Ids)
	{
		int32 Alive = 0;
		for (int32 Id : Ids)
		{
			Alive += GetCrowd() && GetCrowd()->IsCopAlive(Id) ? 1 : 0;
		}
		return Alive;
	}

	float DamageBySource(EGSDamageSource Source)
	{
		const UGSRunStats* Stats = GetGameState() ? GetGameState()->GetRunStats() : nullptr;
		return Stats ? Stats->GetDamageDealtBy(Source) : 0.f;
	}

	void ResetPlayerUpgrades()
	{
		if (AGSPlayerState* PS = GetPC()->GetPlayerState<AGSPlayerState>())
		{
			PS->GetUpgradeComponent()->ResetUpgrades();
		}
	}

	struct FCrowdCombatState
	{
		FVector P = FVector::ZeroVector; // the player's feet
		TArray<int32> Cops;
		TWeakObjectPtr<AGSEnemyCharacter> Enemy;
		float EnemyBefore = 0.f;
		TArray<float> CopsBefore;
		float SourceBefore = 0.f;
		int32 Counter = 0;
		int32 Counter2 = 0;
		double Time = 0.0;
		int64 Xp = 0;
		int32 Cash = 0;
		TWeakObjectPtr<AStaticMeshActor> Wall;
	};

	/** A point on the ground at the player's feet + (X, Y) cm. */
	FVector CrowdSpot(const FCrowdCombatState& S, float X, float Y)
	{
		return FVector(S.P.X + X, S.P.Y + Y, S.P.Z);
	}

	struct FCrowdWeaponCase
	{
		const TCHAR* Upgrade;
		EGSDamageSource Source;
		TArray<FVector2D> Cops; // cm from the player
		bool bWithEnemy;        // an area weapon: a full enemy in the same attack
		FVector2D EnemyAt;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSCrowdCombatTest, "BanditBaller.Crowd.Combat", GSTests::TestFlags)
bool FGSCrowdCombatTest::RunTest(const FString& Parameters)
{
	TSharedRef<FCrowdCombatState> S = MakeShared<FCrowdCombatState>();
	BeginPIE(this);

	// Setup: PreRound (no real cops), god mode, the open ring road south of the town centre.
	Step([this, S]()
	{
		GetGameMode()->SetRoundTimerPaused(true);
		SpeedUpWorld(2.f);
		CrowdConsole(TEXT("gs.God 1"));
		GetGameMode()->SetHealthOrbDropChanceOverride(0.f); // no orb from a full enemy heals the player (Leech is checked exactly)
		GetPlayer()->TeleportTo(FVector(0.f, -8300.f, 150.f), FRotator::ZeroRotator);

		const UGSCrowdSettings* Asset = CrowdSettingsAsset();
		if (TestNotNull(TEXT("DA_CrowdSettings"), Asset) && TestTrue(TEXT("DA_CrowdSettings has the Beat Cop type"), Asset->Types.Num() > 0))
		{
			TestEqual(TEXT("Health 30"), Asset->Types[0].Health, 30.f);
			TestEqual(TEXT("$1 per kill"), Asset->Types[0].CashPerKill, 1);
			TestEqual(TEXT("1 XP per kill"), Asset->Types[0].XPPerKill, 1);
			TestEqual(TEXT("health orb chance 2%"), Asset->HealthOrbDropChance, 0.02f, 0.0001f);
			TestEqual(TEXT("Leech every 10 crowd kills"), Asset->KillsPerLeechHeal, 10);
			TestEqual(TEXT("drawn at 85%"), Asset->Types[0].DrawScale, 0.85f, 0.0001f);
			TestEqual(TEXT("piles merge within 2 m"), Asset->PileMergeRadius, 200.f);
			TestEqual(TEXT("at most 300 cash piles"), Asset->MaxCashPiles, 300);
			TestEqual(TEXT("at most 300 XP piles"), Asset->MaxXPPiles, 300);
			TestEqual(TEXT("at most 60 crowd damage numbers"), Asset->MaxDamageNumbers, 60);
			TestTrue(TEXT("dying (masked) materials for the fade"), Asset->Types[0].DyingMaterials.Num() > 0);
		}
		const UGSCombatSettings* Combat = GetGameMode()->GetCombatSettings();
		if (TestNotNull(TEXT("DA_CombatSettings"), Combat))
		{
			TestEqual(TEXT("a Powder Keg chain stops after 3 links"), Combat->MaxChainLinks, 3);
		}
	});
	WaitUntil(this, TEXT("the player on the ground"), []()
	{
		return GetPlayer() && GetPlayer()->GetCharacterMovement()->IsMovingOnGround();
	});

	// --- The hit shape and the gun's line ---
	Step([this, S]()
	{
		S->P = GetPlayer()->GetActorLocation() - FVector(0.f, 0.f, GetPlayer()->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
		UseCrowdSettingsCopy(nullptr);
		S->Cops = PlaceFrozenCrowd(this, { CrowdSpot(*S, 400.f, 0.f), CrowdSpot(*S, 650.f, 0.f) });
		UGSCrowdSubsystem* Crowd = GetCrowd();
		if (!TestEqual(TEXT("two cops"), S->Cops.Num(), 2))
		{
			return;
		}
		const UGSCrowdSettings* Settings = Crowd->GetSettings();
		const FBoxSphereBounds Bounds = Settings->Types[0].Mesh->GetBounds();
		const float DrawnHeight = (Bounds.Origin.Z + Bounds.BoxExtent.Z) * Settings->Types[0].DrawScale;
		TestEqual(TEXT("the hit capsule is the drawn body's height (85%)"), Crowd->GetHitHalfHeight() * 2.f, DrawnHeight, 1.f);
		TestTrue(FString::Printf(TEXT("the drawn cop is about 154 cm tall (%.0f)"), DrawnHeight), DrawnHeight > 140.f && DrawnHeight < 165.f);
		FTransform First;
		if (Crowd->GetInstances() && Crowd->GetInstances()->GetInstanceTransform(0, First, true))
		{
			TestEqual(TEXT("instances are drawn at 85%"), static_cast<float>(First.GetScale3D().Z), 0.85f, 0.001f);
		}

		const float Z = CopCenterOf(S->Cops[0]).Z;
		const FVector Start(S->P.X, S->P.Y, Z);
		const FVector End = Start + FVector(2000.f, 0.f, 0.f);
		FCollisionQueryParams Params(SCENE_QUERY_STAT(GSCrowdShot), false, GetPlayer());
		const FGSShotTrace One = UGSGameplayAbility_Fire::TraceShot(GetPIEWorld(), Start, End, 0, Params);
		TestTrue(TEXT("the shot hits the nearest cop on its line and stops there"), One.TargetHits.Num() == 1 && One.TargetCrowdIds.Num() == 1 && One.TargetCrowdIds[0] == S->Cops[0]);
		const FGSShotTrace Two = UGSGameplayAbility_Fire::TraceShot(GetPIEWorld(), Start, End, 1, Params);
		TestTrue(TEXT("with one Pierce it hits both, nearest first"), Two.TargetCrowdIds.Num() == 2 && Two.TargetCrowdIds[0] == S->Cops[0] && Two.TargetCrowdIds[1] == S->Cops[1]);
		const FGSShotTrace Above = UGSGameplayAbility_Fire::TraceShot(GetPIEWorld(), Start + FVector(0.f, 0.f, 150.f), End + FVector(0.f, 0.f, 150.f), 0, Params);
		TestEqual(TEXT("a shot over their heads hits nobody"), Above.TargetHits.Num(), 0);
		S->Wall = SpawnTestWall(FVector(S->P.X + 250.f, S->P.Y, Z), FVector(0.2f, 3.f, 3.f));
	});
	Step([this, S]()
	{
		const float Z = CopCenterOf(S->Cops[0]).Z;
		const FVector Start(S->P.X, S->P.Y, Z);
		FCollisionQueryParams Params(SCENE_QUERY_STAT(GSCrowdShot), false, GetPlayer());
		const FGSShotTrace Walled = UGSGameplayAbility_Fire::TraceShot(GetPIEWorld(), Start, Start + FVector(2000.f, 0.f, 0.f), 5, Params);
		TestTrue(TEXT("a wall in between blocks the shot"), Walled.TargetHits.Num() == 0 && Walled.BlockingHit.bBlockingHit);
		if (S->Wall.IsValid())
		{
			S->Wall->Destroy();
		}
		// A zero-spread pistol, aimed at the near cop.
		UGSWeaponData* Exact = DuplicateObject<UGSWeaponData>(UGSDebugLibrary::FindWeaponData(TEXT("Pistol")), GetTransientPackage());
		Exact->HipSpread = 0.f;
		Exact->ADSSpread = 0.f;
		UGSDebugLibrary::GiveWeaponTo(GetPC(), Exact);
		GetPlayerASC()->SetNumericAttributeBase(UGSAttributeSet::GetPickupRadiusAttribute(), 10.f); // drops stay on the ground for now
		S->Counter = 0;
	});
	WaitUntil(this, TEXT("aim at the near cop"), [S]()
	{
		GetPC()->SetControlRotation(GetPlayer()->GetControlRotationToAim(CopCenterOf(S->Cops[0])));
		return ++S->Counter >= 8;
	});
	Step([this, S]()
	{
		S->Xp = GetPlayerTotalXP();
		S->Cash = GetPlayerCash();
		S->Counter = GetPlayerAmmo();
		S->Counter2 = GetGameState()->GetRunStats()->GetCurrentRound().Kills;
		S->SourceBefore = DamageBySource(EGSDamageSource::Gun);
		GetCashSubsystem()->ReleaseAll();
		GetPlayerCombo()->EndCombo(EGSComboEndReason::Reset);
		TapInput(GSGameplayTags::Ability_Fire);
	});
	WaitUntil(this, TEXT("the pistol shot to kill the near cop"), [S]() { return !GetCrowd()->IsCopAlive(S->Cops[0]); }, 5.0);
	Step([this, S]()
	{
		TestEqual(TEXT("one pistol shot"), S->Counter - GetPlayerAmmo(), 1);
		TestEqual(TEXT("the cop behind it is untouched"), CopHealthOf(S->Cops[1]), 30.f);
		TestEqual(TEXT("the kill counts for the combo"), GetPlayerCombo()->GetComboCount(), 1);
		TestEqual(TEXT("and for the round's kills"), GetGameState()->GetRunStats()->GetCurrentRound().Kills, S->Counter2 + 1);
		TestEqual(TEXT("its 30 health counts as gun damage"), DamageBySource(EGSDamageSource::Gun) - S->SourceBefore, 30.f, 0.01f);
		TestEqual(TEXT("$1 on the ground"), static_cast<int32>(GetCashSubsystem()->GetPileValue(EGSPickupKind::Cash)), 1);
		TestEqual(TEXT("1 XP on the ground"), static_cast<int32>(GetCashSubsystem()->GetPileValue(EGSPickupKind::XP)), 1);
		TestEqual(TEXT("no XP before the pickup"), GetPlayerTotalXP(), static_cast<int32>(S->Xp));
		TestEqual(TEXT("no cash before the pickup"), GetPlayerCash(), S->Cash);
		VacuumAllPickups();
	});
	WaitUntil(this, TEXT("the piles to fly in"), []()
	{
		return GetCashSubsystem()->GetNumPiles(EGSPickupKind::Cash) + GetCashSubsystem()->GetNumPiles(EGSPickupKind::XP) == 0;
	});
	Step([this, S]()
	{
		TestEqual(TEXT("1 XP gained at the pickup"), static_cast<int32>(GetPlayerTotalXP() - S->Xp), 1);
		TestEqual(TEXT("$1 gained at the pickup (combo x1)"), GetPlayerCash() - S->Cash, 1);
	});

	// --- The Damage attribute and crits: the same hit gives the same number on a full enemy and on a light cop ---
	Step([this, S]()
	{
		UseCrowdSettingsCopy([](UGSCrowdSettings& C) { C.Types[0].Health = 100000.f; });
		S->Cops = PlaceFrozenCrowd(this, { CrowdSpot(*S, 0.f, 150.f) });
		S->Enemy = SpawnToughCop(CrowdSpot(*S, 150.f, 0.f) + FVector(0.f, 0.f, 90.f));
		GetPlayerASC()->SetNumericAttributeBase(UGSAttributeSet::GetDamageAttribute(), 1.5f);
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("BarbedWire") });
	});
	for (const float CritChance : { 0.f, 1.f, 2.f })
	{
		Step([this, S, CritChance]()
		{
			GetPlayerASC()->SetNumericAttributeBase(UGSAttributeSet::GetCritChanceAttribute(), CritChance);
			S->EnemyBefore = GetActorHealth(S->Enemy.Get());
			S->CopsBefore = { CopHealthOf(S->Cops[0]) };
			S->SourceBefore = DamageBySource(EGSDamageSource::BarbedWire);
			S->Counter = GetPlayer()->GetBarbedWire()->GetTicks();
		});
		WaitUntil(this, TEXT("two Barbed Wire ticks"), [S]() { return GetPlayer()->GetBarbedWire()->GetTicks() >= S->Counter + 2; });
		Step([this, S, CritChance]()
		{
			const int32 Ticks = GetPlayer()->GetBarbedWire()->GetTicks() - S->Counter;
			const float Multiplier = CritChance >= 2.f ? 3.f : (CritChance >= 1.f ? 2.f : 1.f);
			const float Expected = 5.f * 1.5f * Multiplier * Ticks;
			const float OnEnemy = S->EnemyBefore - GetActorHealth(S->Enemy.Get());
			const float OnCop = S->CopsBefore[0] - CopHealthOf(S->Cops[0]);
			TestEqual(FString::Printf(TEXT("crit chance %.0f%%: the full enemy loses Barbed Wire x Damage 1.5 x crit, %d ticks"), CritChance * 100.f, Ticks), OnEnemy, Expected, 0.1f);
			TestEqual(FString::Printf(TEXT("crit chance %.0f%%: the light cop loses exactly as much"), CritChance * 100.f), OnCop, OnEnemy, 0.1f);
			TestEqual(TEXT("both count as Barbed Wire damage"), DamageBySource(EGSDamageSource::BarbedWire) - S->SourceBefore, OnEnemy + OnCop, 0.2f);
		});
	}
	Step([this, S]()
	{
		ResetPlayerUpgrades();
		GetPlayerASC()->SetNumericAttributeBase(UGSAttributeSet::GetDamageAttribute(), 1.f);
		GetPlayerASC()->SetNumericAttributeBase(UGSAttributeSet::GetCritChanceAttribute(), 0.f);
		RemoveAllEnemies(GetPIEWorld());
	});

	// --- Each weapon against light cops (tough copies so nothing dies; one weapon at a time) ---
	const TArray<FCrowdWeaponCase> Cases = {
		{ TEXT("FloatingGun"), EGSDamageSource::FloatingGun, { FVector2D(800.f, 0.f) }, false, FVector2D::ZeroVector },
		{ TEXT("RazorCards"), EGSDamageSource::RazorCards, { FVector2D(800.f, 0.f) }, false, FVector2D::ZeroVector },
		{ TEXT("LuckyCoin"), EGSDamageSource::LuckyCoin, { FVector2D(800.f, 0.f), FVector2D(1100.f, 0.f) }, false, FVector2D::ZeroVector },
		{ TEXT("Tomahawk"), EGSDamageSource::Tomahawk, { FVector2D(400.f, 0.f), FVector2D(700.f, 0.f), FVector2D(1000.f, 0.f) }, false, FVector2D::ZeroVector },
		{ TEXT("Dynamite"), EGSDamageSource::Dynamite, { FVector2D(800.f, 120.f), FVector2D(800.f, -120.f) }, true, FVector2D(800.f, 0.f) },
		{ TEXT("Molotov"), EGSDamageSource::Molotov, { FVector2D(600.f, 100.f), FVector2D(600.f, -100.f) }, true, FVector2D(600.f, 0.f) },
	};
	for (const FCrowdWeaponCase& Case : Cases)
	{
		Step([this, S, Case]()
		{
			UseCrowdSettingsCopy([](UGSCrowdSettings& C) { C.Types[0].Health = 100000.f; });
			TArray<FVector> At;
			for (const FVector2D& C : Case.Cops)
			{
				At.Add(CrowdSpot(*S, C.X, C.Y));
			}
			S->Cops = PlaceFrozenCrowd(this, At);
			S->CopsBefore.Reset();
			for (int32 Id : S->Cops)
			{
				S->CopsBefore.Add(CopHealthOf(Id));
			}
			S->Enemy = Case.bWithEnemy ? SpawnToughCop(CrowdSpot(*S, Case.EnemyAt.X, Case.EnemyAt.Y) + FVector(0.f, 0.f, 90.f)) : nullptr;
			S->EnemyBefore = S->Enemy.IsValid() ? GetActorHealth(S->Enemy.Get()) : 0.f;
			S->SourceBefore = DamageBySource(Case.Source);
			UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { Case.Upgrade });
		});
		WaitUntil(this, FString::Printf(TEXT("%s to hurt every light cop placed"), Case.Upgrade), [S, Case]()
		{
			for (int32 i = 0; i < S->Cops.Num(); ++i)
			{
				if (CopHealthOf(S->Cops[i]) >= S->CopsBefore[i])
				{
					return false;
				}
			}
			return !Case.bWithEnemy || (S->Enemy.IsValid() && GetActorHealth(S->Enemy.Get()) < S->EnemyBefore);
		}, 20.0);
		Step([this, S, Case]()
		{
			TestTrue(FString::Printf(TEXT("%s's damage on light cops counts as its own source"), Case.Upgrade), DamageBySource(Case.Source) > S->SourceBefore);
			if (Case.Source == EGSDamageSource::Dynamite)
			{
				TestTrue(TEXT("one Dynamite blast hit the full enemy and both light cops"), GetPlayer()->GetDynamite()->GetLastBlastHits() >= 3);
			}
			if (Case.Source == EGSDamageSource::LuckyCoin)
			{
				TestTrue(TEXT("the coin bounced from a light cop to a light cop"), GetPlayer()->GetLuckyCoin()->GetLastFlipCrowdHits().Num() >= 2);
			}
			ResetPlayerUpgrades();
			RemoveAllEnemies(GetPIEWorld());
			S->Time = GetPIEWorld()->GetTimeSeconds();
		});
		WaitUntil(this, TEXT("anything still in the air to land"), [S]() { return GetPIEWorld()->GetTimeSeconds() - S->Time > 2.0; });
	}

	// --- Powder Keg: one blast hits a full enemy and light cops ---
	Step([this, S]()
	{
		UseCrowdSettingsCopy([](UGSCrowdSettings& C) { C.Types[0].Health = 100000.f; });
		S->Cops = PlaceFrozenCrowd(this, { CrowdSpot(*S, 800.f, 120.f), CrowdSpot(*S, 800.f, -120.f) });
		S->Enemy = SpawnToughCop(CrowdSpot(*S, 800.f, 0.f) + FVector(0.f, 0.f, 90.f));
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("PowderKeg") });
		S->EnemyBefore = GetActorHealth(S->Enemy.Get());
		S->CopsBefore = { CopHealthOf(S->Cops[0]), CopHealthOf(S->Cops[1]) };
		S->SourceBefore = DamageBySource(EGSDamageSource::PowderKeg);
		const int32 Hit = GetGameMode()->ExplodePowderKeg(CrowdSpot(*S, 800.f, 0.f) + FVector(0.f, 0.f, 80.f), GetPC()->GetPlayerState<AGSPlayerState>());
		TestEqual(TEXT("the Powder Keg blast hits the full enemy and both light cops"), Hit, 3);
		TestEqual(TEXT("the full enemy loses 30"), S->EnemyBefore - GetActorHealth(S->Enemy.Get()), 30.f, 0.1f);
		TestEqual(TEXT("each light cop loses 30"), (S->CopsBefore[0] - CopHealthOf(S->Cops[0])) + (S->CopsBefore[1] - CopHealthOf(S->Cops[1])), 60.f, 0.1f);
		TestEqual(TEXT("all of it counts as Powder Keg damage"), DamageBySource(EGSDamageSource::PowderKeg) - S->SourceBefore, 90.f, 0.2f);
		ResetPlayerUpgrades();
		RemoveAllEnemies(GetPIEWorld());
	});

	// --- A kill pays $1 x the combo's multiplier ---
	Step([this, S]()
	{
		UseCrowdSettingsCopy([](UGSCrowdSettings& C) { C.HealthOrbDropChance = 0.f; });
		TArray<FVector> At;
		for (int32 i = 0; i < 10; ++i)
		{
			At.Add(CrowdSpot(*S, 1000.f + (i % 5) * 40.f, (i / 5) * 40.f));
		}
		S->Cops = PlaceFrozenCrowd(this, At);
		GetCashSubsystem()->ReleaseAll();
		GetPlayerCombo()->EndCombo(EGSComboEndReason::Reset);
		S->Counter2 = GetGameState()->GetRunStats()->GetCurrentRound().Kills;
		int32 Expected = 0;
		for (int32 Id : S->Cops)
		{
			GetCrowd()->KillCop(Id, GetPlayer());
			Expected += FMath::RoundToInt(1.f * GetPlayerCombo()->GetCashMultiplier());
		}
		TestEqual(TEXT("10 kills: combo 10"), GetPlayerCombo()->GetComboCount(), 10);
		TestTrue(FString::Printf(TEXT("the combo raised the pay ($%d for 10 kills)"), Expected), Expected > 10);
		TestEqual(TEXT("cash on the ground = $1 x the combo's multiplier at each kill"), static_cast<int32>(GetCashSubsystem()->GetPileValue(EGSPickupKind::Cash)), Expected);
		TestEqual(TEXT("10 XP on the ground (the combo doesn't multiply XP)"), static_cast<int32>(GetCashSubsystem()->GetPileValue(EGSPickupKind::XP)), 10);
		TestEqual(TEXT("10 kills in the round's stats"), GetGameState()->GetRunStats()->GetCurrentRound().Kills, S->Counter2 + 10);
		TestTrue(TEXT("counted as BeatCop kills (Prompt 61h: light cops count by type)"), GetGameState()->GetRunStats()->GetKillsOf(TEXT("BeatCop")) >= 10);
		GetCashSubsystem()->ReleaseAll();
	});

	// --- Drops in bulk: 50 kills inside 2 m leave a few piles; a lowered limit holds and nothing is lost ---
	Step([this, S]()
	{
		UGSComboSettings* NoCombo = DuplicateObject<UGSComboSettings>(GetGameMode()->GetComboSettings(), GetTransientPackage());
		NoCombo->CashMultiplierSteps = { FGSComboStep(1, 1.f) };
		GetGameMode()->SetComboSettingsOverride(NoCombo);
		UseCrowdSettingsCopy([](UGSCrowdSettings& C) { C.HealthOrbDropChance = 0.f; });
		TArray<FVector> At;
		for (int32 i = 0; i < 50; ++i)
		{
			At.Add(CrowdSpot(*S, 1200.f + (i % 7) * 25.f, -80.f + (i / 7) * 25.f)); // all within 2 m of each other
		}
		S->Cops = PlaceFrozenCrowd(this, At);
		for (int32 Id : S->Cops)
		{
			GetCrowd()->KillCop(Id, GetPlayer());
		}
		const int32 CashPiles = GetCashSubsystem()->GetNumPiles(EGSPickupKind::Cash);
		const int32 XPPiles = GetCashSubsystem()->GetNumPiles(EGSPickupKind::XP);
		AddInfo(FString::Printf(TEXT("[crowd] 50 kills inside 2 m: %d cash pile(s), %d XP pile(s)"), CashPiles, XPPiles));
		TestTrue(TEXT("50 kills inside 2 m leave a few cash piles"), CashPiles >= 1 && CashPiles <= 5);
		TestTrue(TEXT("and a few XP piles"), XPPiles >= 1 && XPPiles <= 5);
		TestEqual(TEXT("cash piles add up to $50"), static_cast<int32>(GetCashSubsystem()->GetPileValue(EGSPickupKind::Cash)), 50);
		TestEqual(TEXT("XP piles add up to 50"), static_cast<int32>(GetCashSubsystem()->GetPileValue(EGSPickupKind::XP)), 50);
		float MaxScale = 0.f;
		for (const AGSCashPickup* Pickup : GetCashSubsystem()->GetActivePickups())
		{
			MaxScale = (Pickup && Pickup->IsPile()) ? FMath::Max(MaxScale, Pickup->GetPileScale()) : MaxScale;
		}
		TestTrue(FString::Printf(TEXT("a big pile is drawn bigger (x%.2f)"), MaxScale), MaxScale > 1.5f);
		GetCashSubsystem()->ReleaseAll();

		// The cap: two piles of each kind, and drops that would each start a pile (a 1 cm merge radius).
		UseCrowdSettingsCopy([](UGSCrowdSettings& C) { C.MaxCashPiles = 2; C.MaxXPPiles = 2; C.PileMergeRadius = 1.f; C.HealthOrbDropChance = 0.f; });
		At.Reset();
		for (int32 i = 0; i < 50; ++i)
		{
			At.Add(CrowdSpot(*S, 1200.f + (i % 10) * 60.f, -150.f + (i / 10) * 60.f));
		}
		S->Cops = PlaceFrozenCrowd(this, At);
		for (int32 Id : S->Cops)
		{
			GetCrowd()->KillCop(Id, GetPlayer());
		}
		TestEqual(TEXT("with the limit lowered to 2: 2 cash piles"), GetCashSubsystem()->GetNumPiles(EGSPickupKind::Cash), 2);
		TestEqual(TEXT("and 2 XP piles"), GetCashSubsystem()->GetNumPiles(EGSPickupKind::XP), 2);
		TestEqual(TEXT("still $50 in them"), static_cast<int32>(GetCashSubsystem()->GetPileValue(EGSPickupKind::Cash)), 50);
		TestEqual(TEXT("still 50 XP in them"), static_cast<int32>(GetCashSubsystem()->GetPileValue(EGSPickupKind::XP)), 50);
		GetCashSubsystem()->ReleaseAll();
		GetGameMode()->SetComboSettingsOverride(nullptr);
	});

	// --- Health orbs: the crowd's own chance ---
	Step([this, S]()
	{
		for (const float Chance : { 0.f, 1.f })
		{
			UseCrowdSettingsCopy([Chance](UGSCrowdSettings& C) { C.HealthOrbDropChance = Chance; });
			TArray<FVector> At;
			for (int32 i = 0; i < 10; ++i)
			{
				At.Add(CrowdSpot(*S, 1000.f + i * 50.f, 300.f));
			}
			S->Cops = PlaceFrozenCrowd(this, At);
			const int32 Before = GetCashSubsystem()->GetNumHealthOrbsDropped();
			for (int32 Id : S->Cops)
			{
				GetCrowd()->KillCop(Id, GetPlayer());
			}
			TestEqual(FString::Printf(TEXT("health orb chance %.0f: %d orbs for 10 kills"), Chance, FMath::RoundToInt(Chance * 10.f)),
				GetCashSubsystem()->GetNumHealthOrbsDropped() - Before, FMath::RoundToInt(Chance * 10.f));
			GetCashSubsystem()->ReleaseAll();
		}
	});

	// --- Leech: 1 health per 10 crowd kills per point; a full enemy still heals on every kill ---
	Step([this, S]()
	{
		UseCrowdSettingsCopy([](UGSCrowdSettings& C) { C.HealthOrbDropChance = 0.f; });
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("Leech") });
		GetPC()->GetPlayerState<AGSPlayerState>()->ResetCrowdLeech();
		GetPlayerASC()->SetNumericAttributeBase(UGSAttributeSet::GetHealthAttribute(), 50.f);
		TArray<FVector> At;
		for (int32 i = 0; i < 20; ++i)
		{
			At.Add(CrowdSpot(*S, 1000.f + (i % 10) * 50.f, -300.f - (i / 10) * 50.f));
		}
		S->Cops = PlaceFrozenCrowd(this, At);
		for (int32 i = 0; i < 9; ++i)
		{
			GetCrowd()->KillCop(S->Cops[i], GetPlayer());
		}
		TestEqual(TEXT("Leech 1: 9 crowd kills heal nothing yet"), GetHealth(GetPlayerASC()), 50.f);
		GetCrowd()->KillCop(S->Cops[9], GetPlayer());
		TestEqual(TEXT("the 10th heals 1"), GetHealth(GetPlayerASC()), 51.f);
		for (int32 i = 10; i < 20; ++i)
		{
			GetCrowd()->KillCop(S->Cops[i], GetPlayer());
		}
		TestEqual(TEXT("20 crowd kills heal 2"), GetHealth(GetPlayerASC()), 52.f);
		KillTestEnemyAsPlayer(this);
		TestEqual(TEXT("a full enemy still heals 1"), GetHealth(GetPlayerASC()), 53.f);
		ResetPlayerUpgrades();
		RemoveAllEnemies(GetPIEWorld());
		GetPlayerASC()->SetNumericAttributeBase(UGSAttributeSet::GetHealthAttribute(), 100.f);
		GetCashSubsystem()->ReleaseAll();
	});

	// --- Powder Keg at 100% in a dense line: the chain stops after 3 links ---
	Step([this, S]()
	{
		UGSCombatSettings* Sure = DuplicateObject<UGSCombatSettings>(GetGameMode()->GetCombatSettings(), GetTransientPackage());
		Sure->ChancePerStack = 1.f; // one stack = exactly 100%: no dice, no double-size roll
		GetGameMode()->SetCombatSettingsOverride(Sure);
		UseCrowdSettingsCopy([](UGSCrowdSettings& C) { C.HealthOrbDropChance = 0.f; });
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("UpgradeGrant"), { TEXT("PowderKeg") });
		TArray<FVector> At;
		for (int32 i = 0; i < 10; ++i)
		{
			At.Add(CrowdSpot(*S, 1000.f + i * 250.f, 0.f)); // 2.5 m apart: each blast (3 m) reaches the next cop only
		}
		S->Cops = PlaceFrozenCrowd(this, At);
		S->Counter = GetGameMode()->GetPowderKegBlasts();
		GetCrowd()->KillCop(S->Cops[0], GetPlayer());
		S->Time = GetPIEWorld()->GetTimeSeconds();
	});
	WaitUntil(this, TEXT("the chain to end"), [S]()
	{
		return GetGameMode()->GetPendingPowderKegs() == 0 && GetPIEWorld()->GetTimeSeconds() - S->Time > 1.0;
	});
	Step([this, S]()
	{
		TestEqual(TEXT("3 blasts: the kill that starts it, then at most 3 links"), GetGameMode()->GetPowderKegBlasts() - S->Counter, 3);
		TestEqual(TEXT("the first 4 cops died (the kill + 3 links); the other 6 are untouched"), CountLivingCops(S->Cops), 6);
		TestTrue(TEXT("the 5th cop is alive"), GetCrowd()->IsCopAlive(S->Cops[4]));
		GetGameMode()->SetCombatSettingsOverride(nullptr);
		ResetPlayerUpgrades();
		GetCashSubsystem()->ReleaseAll();
	});

	// --- A dead cop stops hurting at once and is gone within 1.5 s ---
	Step([this, S]()
	{
		UseCrowdSettingsCopy([](UGSCrowdSettings& C) { C.HealthOrbDropChance = 0.f; });
		S->Cops = PlaceFrozenCrowd(this, { CrowdSpot(*S, 60.f, 0.f), CrowdSpot(*S, 1500.f, 0.f) });
		CrowdConsole(TEXT("gs.God 0"));
		S->Counter = GetCrowd()->GetTouchHits();
	});
	WaitUntil(this, TEXT("the near cop to touch the player"), [S]() { return GetCrowd()->GetTouchHits() > S->Counter; });
	Step([this, S]()
	{
		GetCrowd()->KillCop(S->Cops[0], GetPlayer());
		TestEqual(TEXT("one cop left at once"), GetCrowd()->GetNumCops(), 1);
		S->Counter = GetCrowd()->GetTouchHits();
		S->Time = GetPIEWorld()->GetTimeSeconds();
	});
	WaitUntil(this, TEXT("the dead cop to fade and go"), [S]()
	{
		return GetCrowd()->GetNumDying() == 0 && GetCrowd()->GetNumInstances() == 1 && GetPIEWorld()->GetTimeSeconds() - S->Time > 0.05;
	});
	Step([this, S]()
	{
		const double Gone = GetPIEWorld()->GetTimeSeconds() - S->Time;
		TestTrue(FString::Printf(TEXT("gone within 1.5 s (%.2f s)"), Gone), Gone <= 1.5);
		S->Time = GetPIEWorld()->GetTimeSeconds();
	});
	WaitUntil(this, TEXT("a second"), [S]() { return GetPIEWorld()->GetTimeSeconds() - S->Time > 1.0; });
	Step([this, S]()
	{
		TestEqual(TEXT("the dead cop never touched the player again"), GetCrowd()->GetTouchHits(), S->Counter);
		TestEqual(TEXT("one living cop"), GetCrowd()->GetNumCops(), 1);
		TestEqual(TEXT("one instance"), GetCrowd()->GetNumInstances(), 1);
		CrowdConsole(TEXT("gs.God 1"));
		GetPlayerASC()->SetNumericAttributeBase(UGSAttributeSet::GetHealthAttribute(), 100.f);
	});

	// --- At most 60 crowd damage numbers; an area attack shows one ---
	Step([this, S]()
	{
		UseCrowdSettingsCopy([](UGSCrowdSettings& C) { C.Types[0].Health = 100000.f; });
		TArray<FVector> At;
		for (int32 i = 0; i < 100; ++i)
		{
			At.Add(CrowdSpot(*S, 600.f + (i % 10) * 50.f, -250.f + (i / 10) * 50.f));
		}
		S->Cops = PlaceFrozenCrowd(this, At);
		UGSHUDWidget* HUD = GetHUD();
		if (!TestNotNull(TEXT("HUD"), HUD))
		{
			return;
		}
		const int32 Added = HUD->GetCrowdDamageNumbersAdded();
		FGSTargetHit Hit;
		Hit.SourceASC = GetPlayerASC();
		Hit.Amount = 5.f;
		Hit.SourceTag = GSGameplayTags::Damage_Source_Gun;
		for (int32 Id : S->Cops)
		{
			GSTargets::DamageTarget(GetPIEWorld(), FGSTarget::FromCrowd(Id), Hit);
		}
		TestEqual(TEXT("100 single hits: 100 numbers asked for"), HUD->GetCrowdDamageNumbersAdded() - Added, 100);
		TestEqual(TEXT("at most 60 on screen"), HUD->GetActiveCrowdDamageNumbers(), 60);
		{
			GSTargets::FAreaHitScope Area(GetPIEWorld(), CrowdSpot(*S, 800.f, 0.f));
			for (int32 i = 0; i < 30; ++i)
			{
				GSTargets::DamageTarget(GetPIEWorld(), FGSTarget::FromCrowd(S->Cops[i]), Hit);
			}
		}
		TestEqual(TEXT("an area attack on 30 light cops shows one total"), HUD->GetCrowdDamageNumbersAdded() - Added, 101);
		TestEqual(TEXT("still at most 60"), HUD->GetActiveCrowdDamageNumbers(), 60);
	});

	// --- gs.KillAll kills the crowd as the player's; gs.Crowd.Test spawns no full enemy ---
	Step([this, S]()
	{
		UseCrowdSettingsCopy([](UGSCrowdSettings& C) { C.HealthOrbDropChance = 0.f; });
		S->Cops = PlaceFrozenCrowd(this, { CrowdSpot(*S, 1000.f, 0.f), CrowdSpot(*S, 1100.f, 0.f), CrowdSpot(*S, 1200.f, 0.f) });
		const int32 KillsBefore = GetGameState()->GetRunStats()->GetTotalKills();
		CrowdConsole(TEXT("gs.KillAll"));
		TestEqual(TEXT("gs.KillAll kills every light cop"), CountLivingCops(S->Cops), 0);
		TestEqual(TEXT("as the player's kills"), GetGameState()->GetRunStats()->GetTotalKills() - KillsBefore, 3);
		GetCashSubsystem()->ReleaseAll();

		GetGameMode()->SetCrowdSettingsOverride(nullptr);
		int32 Before = 0;
		for (TActorIterator<AGSEnemyCharacter> It(GetPIEWorld()); It; ++It)
		{
			++Before;
		}
		CrowdConsole(TEXT("gs.Crowd.Test 50"));
		int32 After = 0;
		for (TActorIterator<AGSEnemyCharacter> It(GetPIEWorld()); It; ++It)
		{
			++After;
		}
		TestEqual(TEXT("gs.Crowd.Test 50 places 50 light cops"), GetCrowd()->GetNumCops(), 50);
		TestEqual(TEXT("and spawns no AGSEnemyCharacter"), After, Before);
		CrowdConsole(TEXT("gs.Crowd.Test 0"));
		GetGameMode()->SetHealthOrbDropChanceOverride(-1.f);
		CrowdConsole(TEXT("gs.God 0"));
		RestoreWorldSpeed();
	});
	EndPIE();
	return true;
}


// ---------------------------------------------------------------------------
// Prompt 61h: the crowd in rounds
// ---------------------------------------------------------------------------

namespace GSCrowdRoundsTests
{
	using namespace GSTests;

	struct FState
	{
		// Cap while rounds overlap.
		bool bCapBroken = false;
		bool bHeldAtCap = false;
		int32 MaxOpen = 0;
		// A kill counted for its own round.
		int32 Round5KillsBefore = 0;
		int32 Round6KillsBefore = 0;
		int32 Crowd5KilledBefore = 0;
		// Left behind.
		int32 FarId = INDEX_NONE;
		float FarHealth = 0.f;
		int32 FarRound = 0;
		int32 RelocationsBefore = 0;
		// Fast clear.
		int32 FastRound = 0;
		int32 SlowRound = 0;
		int32 TouchHitsBefore = 0;
		// Breather.
		int32 PlacedAtBreather = 0;
		int32 LeftoversAtBreather = 0;
		bool bSpawnedInBreather = false;
		TArray<int32> LeftoverIds;
		bool bRolledInto11 = false;
	};

	/** Living light cops of a type that belong to Round. */
	TArray<int32> CopsOf(int32 Round, int32 Type = INDEX_NONE)
	{
		TArray<int32> Ids;
		if (const UGSCrowdSubsystem* Crowd = UGSCrowdSubsystem::Get(GetPIEWorld()))
		{
			for (int32 i = 0; i < Crowd->GetPositions().Num(); ++i)
			{
				const int32 Id = Crowd->GetCopId(i);
				if (Crowd->IsCopAlive(Id) && Crowd->GetCopRound(Id) == Round && (Type == INDEX_NONE || Crowd->GetCopType(Id) == Type))
				{
					Ids.Add(Id);
				}
			}
		}
		return Ids;
	}

	FVector PlayerFeet()
	{
		return GetPlayer()->GetActorLocation() - FVector(0.f, 0.f, GetPlayer()->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSCrowdRoundsTest, "BanditBaller.Crowd.Rounds", GSTests::TestFlags)
bool FGSCrowdRoundsTest::RunTest(const FString& Parameters)
{
	using namespace GSCrowdRoundsTests;
	TSharedRef<FState> S = MakeShared<FState>();

	BeginPIE(this);

	// --- The data: two types, the count curve, the specials, every round built by the same rules ---
	Step([this]()
	{
		AGSGameMode* GameMode = GetGameMode();
		const UGSCrowdSettings* Crowd = GameMode ? GameMode->GetCrowdSettings() : nullptr;
		if (!TestNotNull(TEXT("AGSGameMode"), GameMode) || !TestNotNull(TEXT("DA_CrowdSettings"), Crowd) || !TestEqual(TEXT("Two light cop types"), Crowd->Types.Num(), 2))
		{
			return;
		}
		GameMode->SetRoundTimerPaused(true);
		const FGSCrowdCopType& Beat = Crowd->Types[0];
		const FGSCrowdCopType& Rusher = Crowd->Types[1];
		TestEqual(TEXT("Type 0 is the Beat Cop"), Beat.Name, FName(TEXT("BeatCop")));
		TestEqual(TEXT("Beat Cop: 30 health"), Beat.Health, 30.f);
		TestEqual(TEXT("Beat Cop: 520 cm/s"), Beat.Speed, 520.f);
		TestEqual(TEXT("Beat Cop: touch 12"), Beat.TouchDamage, 12.f);
		TestTrue(TEXT("Beat Cop: $1 and 1 XP"), Beat.CashPerKill == 1 && Beat.XPPerKill == 1);
		TestEqual(TEXT("Beat Cop: drawn at 85%"), Beat.DrawScale, 0.85f, 0.0001f);
		TestEqual(TEXT("Type 1 is the Rusher"), Rusher.Name, FName(TEXT("Rusher")));
		TestEqual(TEXT("Rusher: 15 health"), Rusher.Health, 15.f);
		TestEqual(TEXT("Rusher: 780 cm/s"), Rusher.Speed, 780.f);
		TestEqual(TEXT("Rusher: +-10% speed"), Rusher.SpeedVariance, 0.1f, 0.0001f);
		TestEqual(TEXT("Rusher: touch 5"), Rusher.TouchDamage, 5.f);
		TestTrue(TEXT("Rusher: $1 and 1 XP"), Rusher.CashPerKill == 1 && Rusher.XPPerKill == 1);
		TestEqual(TEXT("Rusher: drawn at 80%"), Rusher.DrawScale, 0.8f, 0.0001f);
		TestTrue(TEXT("Rusher: lean (narrower than its height)"), Rusher.WidthScale < 1.f);
		TestEqual(TEXT("Rusher: from round 4"), Rusher.MinRound, 4);
		TestTrue(TEXT("Rusher: 20-30% of a round's crowd"), FMath::IsNearlyEqual(Rusher.RoundShareMin, 0.2f) && FMath::IsNearlyEqual(Rusher.RoundShareMax, 0.3f));
		TestTrue(TEXT("Rusher: its own mesh and colours"), Rusher.Mesh && Rusher.Mesh != Beat.Mesh && Rusher.Materials.Num() > 0 && Rusher.DyingMaterials.Num() == Rusher.Materials.Num());
		TestTrue(TEXT("Both: a run loop and an attack loop baked"), Beat.AttackStartFrame > Beat.RunEndFrame && Rusher.AttackStartFrame > Rusher.RunEndFrame);
		TestTrue(TEXT("Spawn ring 35-60 m"), FMath::IsNearlyEqual(Crowd->RoundSpawnRingMin, 3500.f) && FMath::IsNearlyEqual(Crowd->RoundSpawnRingMax, 6000.f));
		TestEqual(TEXT("Left behind past 90 m"), Crowd->LeftBehindDistance, 9000.f);

		// Counts: 50 / 500 / 1,500 / 3,000 / 3,000 for rounds 1 / 10 / 20 / 30 / 35, straight lines between.
		const int32 Counts[][2] = { { 1, 50 }, { 10, 500 }, { 20, 1500 }, { 30, 3000 }, { 35, 3000 }, { 5, 250 }, { 15, 1000 }, { 25, 2250 } };
		for (const auto& Count : Counts)
		{
			TestEqual(*FString::Printf(TEXT("Round %d sends %d light cops"), Count[0], Count[1]), Crowd->GetCopsForRound(Count[0]), Count[1]);
		}

		// The full Beat Cop and Rusher are kept, but in no round.
		const UGSEnemyData* FullBeat = UGSDebugLibrary::FindEnemyData(TEXT("BeatCop"));
		const UGSEnemyData* FullRusher = UGSDebugLibrary::FindEnemyData(TEXT("Rusher"));
		TestNotNull(TEXT("DA_Enemy_BeatCop still exists"), FullBeat);
		TestNotNull(TEXT("DA_Enemy_Rusher still exists"), FullRusher);
		UGSWaveDirector* Director = GameMode->GetWaveDirector();
		const UGSWaveSettings& Settings = Director->GetSettings();
		TestFalse(TEXT("Neither is in the pool"), Settings.EnemyPool.Contains(FullBeat) || Settings.EnemyPool.Contains(FullRusher));
		TestEqual(TEXT("The specials' cap: 60 alive"), Director->GetMaxAlive(), 60);

		// Rounds 1-30 over 10 seeds: the counts, no Rusher before round 4 and 20-30% from it, the specials spend crowd / 25.
		float LowestShare = 1.f, HighestShare = 0.f;
		for (int32 Seed = 1; Seed <= 10; ++Seed)
		{
			GameMode->RestartRunWithSeed(6200 + Seed);
			GameMode->SetRoundTimerPaused(true);
			for (int32 Round = 1; Round <= 30; ++Round)
			{
				TArray<TObjectPtr<UGSEnemyData>> Specials;
				TArray<uint8> Cops;
				Director->BuildRoundWave(Round, Specials, nullptr, nullptr, &Cops);
				if (Cops.Num() != Crowd->GetCopsForRound(Round))
				{
					AddError(FString::Printf(TEXT("Seed %d round %d: %d light cops, not %d"), Seed, Round, Cops.Num(), Crowd->GetCopsForRound(Round)));
				}
				if (Specials.Contains(FullBeat) || Specials.Contains(FullRusher))
				{
					AddError(FString::Printf(TEXT("Seed %d round %d: a full Beat Cop or Rusher"), Seed, Round));
				}
				int32 Rushers = 0;
				for (const uint8 Type : Cops)
				{
					Rushers += Type == 1 ? 1 : 0;
				}
				const float Share = Cops.Num() > 0 ? static_cast<float>(Rushers) / Cops.Num() : 0.f;
				if (Round < 4 && Rushers > 0)
				{
					AddError(FString::Printf(TEXT("Seed %d round %d: %d Rushers before round 4"), Seed, Round, Rushers));
				}
				if (Round >= 4)
				{
					LowestShare = FMath::Min(LowestShare, Share);
					HighestShare = FMath::Max(HighestShare, Share);
					const float Slack = 1.f / Cops.Num(); // rounding to whole cops
					if (Share < 0.2f - Slack || Share > 0.3f + Slack)
					{
						AddError(FString::Printf(TEXT("Seed %d round %d: %.1f%% Rushers"), Seed, Round, Share * 100.f));
					}
				}
				// Prompt 64b: the specials cost 2 to 6 (the Heavy), so the budget (crowd / 25) is checked as spent: within it,
				// and less left than the cheapest unlocked arrival with no alive limit (a Patrol Officer, a Shield; none in round 1).
				const float Budget = Settings.GetSpecialsBudget(Cops.Num());
				float Spent = 0.f;
				for (const UGSEnemyData* Data : Specials)
				{
					Spent += Data ? Data->SpawnCost : 0.f;
				}
				float Cheapest = TNumericLimits<float>::Max();
				for (const UGSEnemyData* Data : Settings.EnemyPool)
				{
					if (Data && Data->MinRound <= Round && Data->MaxAliveOfType <= 0)
					{
						Cheapest = FMath::Min(Cheapest, Data->GetMinArrivalCost());
					}
				}
				if (!FMath::IsNearlyEqual(Budget, Cops.Num() / 25.f, 0.001f) || Spent > Budget + 0.001f
					|| (Specials.Num() < Settings.MaxGeneratedEnemies && Budget - Spent >= Cheapest - 0.001f))
				{
					AddError(FString::Printf(TEXT("Seed %d round %d: %d specials spent %.1f of crowd / 25 = %.1f"), Seed, Round, Specials.Num(), Spent, Budget));
				}
			}
		}
		TestTrue(*FString::Printf(TEXT("The Rusher share spreads over 20-30%% (%.1f%%-%.1f%%)"), LowestShare * 100.f, HighestShare * 100.f),
			LowestShare < 0.23f && HighestShare > 0.27f);

		// The same seed gives the same counts, Rusher shares and specials; another seed another mix.
		GameMode->RestartRunWithSeed(6301);
		TArray<TObjectPtr<UGSEnemyData>> SpecialsA, SpecialsB, SpecialsC;
		TArray<uint8> CopsA, CopsB, CopsC;
		Director->BuildRoundWave(12, SpecialsA, nullptr, nullptr, &CopsA);
		GameMode->RestartRunWithSeed(6301);
		Director->BuildRoundWave(12, SpecialsB, nullptr, nullptr, &CopsB);
		GameMode->RestartRunWithSeed(6302);
		Director->BuildRoundWave(12, SpecialsC, nullptr, nullptr, &CopsC);
		TestTrue(TEXT("Same seed: the same light cops in the same order, the same specials"), CopsA == CopsB && SpecialsA == SpecialsB);
		TestFalse(TEXT("Another seed: another mix"), CopsA == CopsC);

		// The report: rounds 1-30 (seed 6301).
		GameMode->RestartRunWithSeed(6301);
		GameMode->SetRoundTimerPaused(true);
		const UGSWeaponData* Pistol = UGSDebugLibrary::FindWeaponData(TEXT("Pistol"));
		const float PistolDamage = Pistol ? Pistol->Damage : 45.f;
		FString Table;
		for (int32 Round = 1; Round <= 30; ++Round)
		{
			TArray<TObjectPtr<UGSEnemyData>> Specials;
			TArray<uint8> Cops;
			Director->BuildRoundWave(Round, Specials, nullptr, nullptr, &Cops);
			int32 Rushers = 0;
			for (const uint8 Type : Cops)
			{
				Rushers += Type == 1 ? 1 : 0;
			}
			const float Health = Beat.Health * GameMode->GetEnemyHealthMultiplier(Round);
			const float Touch = Beat.TouchDamage * GameMode->GetEnemyDamageMultiplier(Round);
			Table += FString::Printf(TEXT("\n  round %2d: %4d Beat Cops, %3d Rushers, %2d specials | Beat Cop health %5.1f, touch %4.1f, pistol shots %d"),
				Round, Cops.Num() - Rushers, Rushers, Specials.Num(), Health, Touch, FMath::CeilToInt32(Health / PistolDamage - KINDA_SMALL_NUMBER));
		}
		AddInfo(TEXT("[crowd] rounds 1-30 (seed 6301):") + Table);
	});

	// --- Round 1: 50 light cops, no full Beat Cop or Rusher, spawned 35-60 m out on reachable cells ---
	Step([this]()
	{
		AGSGameMode* GameMode = GetGameMode();
		SpeedUpWorld(4.f);
		UGSDebugLibrary::SetGodMode(GetPC(), true);
		GetPlayerASC()->SetNumericAttributeBase(UGSAttributeSet::GetXPGainAttribute(), 0.f);
		GameMode->RestartRunWithSeed(6311);
		GameMode->SetRoundTimerPaused(false);
		RemoveAllEnemies(GetPIEWorld());
		GetPlayer()->TeleportTo(FVector(0.f, 0.f, 100.f), FRotator::ZeroRotator);
		UGSRoundSettings* Copy = OverrideRoundSettings(0.f); // round 1 alone
		Copy->RoundSpawnWindow = 4.f;
		GameMode->AdvancePhase(); // round 1 Combat
	});
	WaitUntil(this, TEXT("round 1's 50 light cops placed"), []()
	{
		const FGSRoundWave* Wave = GetGameMode()->GetWaveDirector()->FindRoundWave(1);
		return Wave && Wave->CrowdQueue.IsEmpty();
	}, 20.0);
	Step([this]()
	{
		const UGSWaveDirector* Director = GetGameMode()->GetWaveDirector();
		const FGSRoundWave* Wave = Director->FindRoundWave(1);
		UGSCrowdSubsystem* Crowd = UGSCrowdSubsystem::Get(GetPIEWorld());
		TestEqual(TEXT("Round 1 sends 50 light cops"), Wave ? Wave->CrowdTotal : -1, 50);
		TestEqual(TEXT("All 50 alive in round 1"), Crowd ? Crowd->GetAliveInRound(1) : -1, 50);
		TestEqual(TEXT("No full enemy in round 1"), CountLivingEnemies() + Director->GetPending(), 0);
		TestEqual(TEXT("No Rusher in round 1"), CopsOf(1, 1).Num(), 0);
		TestEqual(TEXT("The HUD round line: cops and specials"), GetHUD()->GetEnemiesText().ToString(), FString(TEXT("50 cops · 0 specials")));
		GetGameMode()->GetWaveDirector()->StopAll(true);

		// Placement: 200 cops of round 1 placed at once and frozen, checked where they appear.
		Crowd->SetFrozenForTest(true);
		FRandomStream Stream(77);
		TArray<uint8> Types;
		Types.Init(0, 200);
		const FVector Feet = PlayerFeet();
		TestEqual(TEXT("200 placed"), Crowd->SpawnRoundCops(GetPC(), 1, Types, Stream), 200);
		int32 Outside = 0, Unreachable = 0;
		for (const int32 Id : CopsOf(1))
		{
			FVector Center;
			Crowd->GetCopCenter(Id, Center);
			const float Dist = FVector::Dist2D(Center, Feet);
			Outside += (Dist < 3500.f - 60.f || Dist > 6000.f + 60.f) ? 1 : 0;
			Unreachable += Crowd->GetFlowCost(Center) < 0 ? 1 : 0;
		}
		TestEqual(TEXT("Every one 35-60 m from the player"), Outside, 0);
		TestEqual(TEXT("Every one on a cell the flow field reaches"), Unreachable, 0);
		Crowd->RemoveCopsOfRound(1);
		Crowd->SetFrozenForTest(false);
	});

	// --- Health and touch follow the round's multipliers; the Rusher is faster, 15 health, touch 5 ---
	Step([this, S]()
	{
		AGSGameMode* GameMode = GetGameMode();
		UGSCrowdSubsystem* Crowd = UGSCrowdSubsystem::Get(GetPIEWorld());
		const UGSCrowdSettings* Settings = GameMode->GetCrowdSettings();
		Crowd->SetFrozenForTest(true);
		for (const int32 Round : { 1, 10, 25 })
		{
			FRandomStream Stream(Round);
			TArray<uint8> Types = { 0, 0, 1, 1 };
			Crowd->SpawnRoundCops(GetPC(), Round, Types, Stream);
			for (const int32 Type : { 0, 1 })
			{
				const FGSCrowdCopType& CopType = Settings->Types[Type];
				for (const int32 Id : CopsOf(Round, Type))
				{
					TestEqual(*FString::Printf(TEXT("Round %d %s: health = %.0f x %.2f"), Round, *CopType.Name.ToString(), CopType.Health, GameMode->GetEnemyHealthMultiplier(Round)),
						Crowd->GetCopHealth(Id), CopType.Health * GameMode->GetEnemyHealthMultiplier(Round), 0.01f);
					TestEqual(*FString::Printf(TEXT("Round %d %s: touch = %.0f x %.2f"), Round, *CopType.Name.ToString(), CopType.TouchDamage, GameMode->GetEnemyDamageMultiplier(Round)),
						Crowd->GetCopTouchDamage(Id), CopType.TouchDamage * GameMode->GetEnemyDamageMultiplier(Round), 0.01f);
					const float Speed = Crowd->GetCopSpeed(Id);
					TestTrue(*FString::Printf(TEXT("%s speed %.0f within its +-%.0f%%"), *CopType.Name.ToString(), Speed, CopType.SpeedVariance * 100.f),
						Speed >= CopType.Speed * (1.f - CopType.SpeedVariance) - 0.5f && Speed <= CopType.Speed * (1.f + CopType.SpeedVariance) + 0.5f);
				}
			}
			Crowd->RemoveCopsOfRound(Round);
		}
		TestTrue(TEXT("Round 25's cops are tougher than round 1's"), GameMode->GetEnemyHealthMultiplier(25) > GameMode->GetEnemyHealthMultiplier(1));
		TestTrue(TEXT("The Rusher is faster than the Beat Cop"), Settings->Types[1].Speed * 0.9f > Settings->Types[0].Speed * 1.15f);

		// Touch: one hit for the crowd, the nearest touching cop's damage (a Rusher at 50 cm, a Beat Cop at 90 cm).
		UGSDebugLibrary::SetGodMode(GetPC(), false);
		GSEnemyShotTests::SetPlayerHealth(GetMaxHealth(GetPlayerASC()));
		const FVector Feet = PlayerFeet();
		S->TouchHitsBefore = Crowd->GetTouchHits();
		Crowd->SpawnCrowdAt(GetPC(), { Feet + FVector(90.f, 0.f, 0.f) }, 0);
		FRandomStream Stream(5);
		TArray<uint8> One = { 1 };
		Crowd->SpawnRoundCops(GetPC(), 1, One, Stream);
		const TArray<int32> Rushers = CopsOf(1, 1);
		if (Rushers.Num() == 1)
		{
			Crowd->SetCopLocationForTest(Rushers[0], Feet + FVector(-50.f, 0.f, 0.f));
		}
	});
	WaitUntil(this, TEXT("a touch hit"), [S]() { return UGSCrowdSubsystem::Get(GetPIEWorld())->GetTouchHits() > S->TouchHitsBefore; }, 5.0);
	Step([this]()
	{
		UGSCrowdSubsystem* Crowd = UGSCrowdSubsystem::Get(GetPIEWorld());
		const UGSCrowdSettings* Settings = GetGameMode()->GetCrowdSettings();
		TestEqual(TEXT("The touch is the nearest cop's (the Rusher's 5 x round 1)"), Crowd->GetLastTouchDamage(),
			Settings->Types[1].TouchDamage * GetGameMode()->GetEnemyDamageMultiplier(1), 0.01f);
		UGSDebugLibrary::SetGodMode(GetPC(), true);
		Crowd->RemoveCopsOfRound(0);
		Crowd->RemoveCopsOfRound(1);
		Crowd->SetFrozenForTest(false);

		// gs.Spawn BeatCop 5: five light cops, no AGSEnemyCharacter.
		RemoveAllEnemies(GetPIEWorld());
		const int32 Before = Crowd->GetNumCopsOfType(0);
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("Spawn"), { TEXT("BeatCop"), TEXT("5") });
		TestEqual(TEXT("gs.Spawn BeatCop 5: five light Beat Cops"), Crowd->GetNumCopsOfType(0) - Before, 5);
		TestEqual(TEXT("gs.Spawn BeatCop 5: no AGSEnemyCharacter"), CountLivingEnemies(), 0);
		Crowd->RemoveCopsOfRound(0);

		// The Patrol Officer, the one special today, is drawn at 110% with its capsule to match.
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("Spawn"), { TEXT("PatrolOfficer"), TEXT("1") });
		int32 Found = 0;
		for (TActorIterator<AGSEnemyCharacter> It(GetPIEWorld()); It; ++It)
		{
			const UGSEnemyData* Data = It->GetEnemyData();
			if (!Data || !Data->bRanged)
			{
				continue;
			}
			++Found;
			const AGSEnemyCharacter* Defaults = It->GetClass()->GetDefaultObject<AGSEnemyCharacter>();
			TestTrue(TEXT("Patrol Officer: drawn at 110%"), It->GetMesh()->GetRelativeScale3D().Equals(FVector(1.1f), 0.001f));
			TestEqual(TEXT("Patrol Officer: capsule radius x 1.1"), It->GetCapsuleComponent()->GetUnscaledCapsuleRadius(),
				Defaults->GetCapsuleComponent()->GetUnscaledCapsuleRadius() * 1.1f, 0.01f);
			TestEqual(TEXT("Patrol Officer: capsule half height x 1.1"), It->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight(),
				Defaults->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight() * 1.1f, 0.01f);
			TestEqual(TEXT("Patrol Officer: the body still stands on the capsule's bottom"), static_cast<float>(It->GetMesh()->GetRelativeLocation().Z),
				static_cast<float>(Defaults->GetMesh()->GetRelativeLocation().Z) * 1.1f, 0.01f);
		}
		TestEqual(TEXT("gs.Spawn PatrolOfficer 1"), Found, 1);
		RemoveAllEnemies(GetPIEWorld());
	});

	// --- The crowd cap while rounds overlap: rounds every 0.5 s, nothing killed ---
	Step([this]()
	{
		AGSGameMode* GameMode = GetGameMode();
		UGSRoundSettings* Copy = OverrideRoundSettings(0.f, 0.5f);
		Copy->RoundSpawnWindow = 0.5f;
		Copy->BreatherDuration = 100.f;
		GameMode->SetRound(1);
		GameMode->AdvancePhase();
	});
	WaitUntil(this, TEXT("rounds overlapping at the crowd cap"), [S]()
	{
		const UGSWaveDirector* Director = GetGameMode()->GetWaveDirector();
		const UGSCrowdSubsystem* Crowd = UGSCrowdSubsystem::Get(GetPIEWorld());
		S->bCapBroken |= Crowd->GetNumRoundCops() > Director->GetCrowdCap();
		S->MaxOpen = FMath::Max(S->MaxOpen, Director->GetActiveRounds().Num());
		int32 Queued = 0;
		for (const FGSRoundWave& Wave : Director->GetActiveRounds())
		{
			Queued += Wave.CrowdQueue.Num();
		}
		S->bHeldAtCap |= Crowd->GetNumRoundCops() == Director->GetCrowdCap() && Queued > 0 && Director->GetActiveRounds().Num() >= 3;
		return S->bHeldAtCap && S->MaxOpen >= 3;
	}, 30.0);
	Step([this, S]()
	{
		TestFalse(TEXT("Light cops alive never above the newest round's count (every round together)"), S->bCapBroken);
		TestTrue(TEXT("At the cap with cops still to come: the stream waits"), S->bHeldAtCap);
		TestTrue(*FString::Printf(TEXT("Rounds overlapped (%d open)"), S->MaxOpen), S->MaxOpen >= 3);
		AddInfo(FString::Printf(TEXT("[crowd] at the cap: %d light cops alive (cap %d) in %d open rounds"), UGSCrowdSubsystem::Get(GetPIEWorld())->GetNumRoundCops(),
			GetGameMode()->GetWaveDirector()->GetCrowdCap(), GetGameMode()->GetWaveDirector()->GetActiveRounds().Num()));

		// A kill counts for the cop's own round while a later round runs: round 5 open, round 6 newer.
		AGSGameMode* GameMode = GetGameMode();
		OverrideRoundSettings(0.f, 1.f)->RoundSpawnWindow = 0.5f;
		GameMode->SetRound(5);
		GameMode->AdvancePhase();
	});
	WaitUntil(this, TEXT("round 6 starts at round 5's time limit"), []() { return GetGameMode()->GetWaveDirector()->FindRoundWave(6) != nullptr; }, 15.0);
	Step([this, S]()
	{
		const UGSRunStats* Stats = GetGameState()->GetRunStats();
		const FGSRoundWave* Wave5 = GetGameMode()->GetWaveDirector()->FindRoundWave(5);
		S->Round5KillsBefore = Stats->FindRound(5) ? Stats->FindRound(5)->Kills : -1;
		S->Round6KillsBefore = Stats->FindRound(6) ? Stats->FindRound(6)->Kills : -1;
		S->Crowd5KilledBefore = Wave5 ? Wave5->CrowdKilled : -1;
		const TArray<int32> Round5 = CopsOf(5);
		if (TestTrue(TEXT("Round 5 has light cops"), Round5.Num() > 0))
		{
			UGSCrowdSubsystem::Get(GetPIEWorld())->KillCop(Round5[0], GetPlayer());
		}
		TestEqual(TEXT("The kill counts for round 5"), Stats->FindRound(5) ? Stats->FindRound(5)->Kills : -1, S->Round5KillsBefore + 1);
		TestEqual(TEXT("...not round 6"), Stats->FindRound(6) ? Stats->FindRound(6)->Kills : -1, S->Round6KillsBefore);
		TestEqual(TEXT("...and for round 5's enemies left"), Wave5 ? Wave5->CrowdKilled : -1, S->Crowd5KilledBefore + 1);

		// Left behind: a round 5 cop taken more than 90 m away comes back 35-60 m out, with its health and round.
		const TArray<int32> More = CopsOf(5);
		UGSCrowdSubsystem* Crowd = UGSCrowdSubsystem::Get(GetPIEWorld());
		if (More.Num() > 0)
		{
			S->FarId = More[0];
			S->FarHealth = Crowd->GetCopHealth(S->FarId) - 1.f;
			Crowd->DamageCop(S->FarId, FGSCrowdHit{ GetPlayerASC(), 1.f });
			S->FarRound = Crowd->GetCopRound(S->FarId);
			S->RelocationsBefore = Crowd->GetRelocations();
			Crowd->SetCopLocationForTest(S->FarId, PlayerFeet() + FVector(9500.f, 0.f, 0.f));
		}
	});
	WaitUntil(this, TEXT("the cop left behind brought back"), [S]()
	{
		const UGSCrowdSubsystem* Crowd = UGSCrowdSubsystem::Get(GetPIEWorld());
		FVector Center;
		return Crowd->GetCopCenter(S->FarId, Center) && FVector::Dist2D(Center, PlayerFeet()) < 9000.f;
	}, 10.0);
	Step([this, S]()
	{
		const UGSCrowdSubsystem* Crowd = UGSCrowdSubsystem::Get(GetPIEWorld());
		FVector Center;
		Crowd->GetCopCenter(S->FarId, Center);
		const float Dist = FVector::Dist2D(Center, PlayerFeet());
		TestTrue(TEXT("Relocated (not removed)"), Crowd->IsCopAlive(S->FarId) && Crowd->GetRelocations() > S->RelocationsBefore);
		TestTrue(*FString::Printf(TEXT("At a fresh spot by the spawn rule (%.1f m)"), Dist / 100.f), Dist >= 3500.f - 60.f - 800.f && Dist <= 6000.f + 60.f);
		TestEqual(TEXT("Its health kept"), Crowd->GetCopHealth(S->FarId), S->FarHealth, 0.01f);
		TestEqual(TEXT("Its round kept"), Crowd->GetCopRound(S->FarId), S->FarRound);
		TestTrue(TEXT("On a reachable cell"), Crowd->GetFlowCost(Center) >= 0);

		// Fast clear: a round cleared inside its time limit pays it, one cleared after it doesn't (a 3 s limit on a copy,
		// a 0.5 s spawn window so a round can be killed off fast).
		AGSGameMode* GameMode = GetGameMode();
		OverrideRoundSettings(0.f, 3.f)->RoundSpawnWindow = 0.5f;
		GameMode->SetRound(2);
		GameMode->AdvancePhase();
		S->FastRound = 2;
	});
	WaitUntil(this, TEXT("round 2 killed off fast"), [S]()
	{
		KillRoundAsPlayer(S->FastRound);
		const FGSRoundStats* Round = GetGameState()->GetRunStats()->FindRound(S->FastRound);
		return Round && Round->bCleared;
	}, 15.0);
	Step([this, S]()
	{
		const FGSRoundStats* Round = GetGameState()->GetRunStats()->FindRound(S->FastRound);
		TestTrue(FString::Printf(TEXT("Cleared inside the limit (%.2f s of %.1f s): fast clear paid"), Round->Payout.ClearTime, Round->Payout.FastClearTime),
			Round->Payout.ClearTime <= Round->Payout.FastClearTime && Round->Payout.bFastClear && Round->Payout.FastClearBonus > 0);
		S->SlowRound = GetGameState()->GetRoundNumber(); // the round that started at round 2's clear
	});
	// Nothing of it killed until its 3 s are up.
	WaitUntil(this, TEXT("the next round past its time limit"), [S]()
	{
		const FGSRoundWave* Wave = GetGameMode()->GetWaveDirector()->FindRoundWave(S->SlowRound);
		return Wave && GetPIEWorld()->GetTimeSeconds() - Wave->StartTime > 3.2;
	}, 15.0);
	WaitUntil(this, TEXT("then killed off"), [S]()
	{
		KillRoundAsPlayer(S->SlowRound);
		const FGSRoundStats* Round = GetGameState()->GetRunStats()->FindRound(S->SlowRound);
		return Round && Round->bCleared;
	}, 15.0);
	Step([this, S]()
	{
		const FGSRoundStats* Round = GetGameState()->GetRunStats()->FindRound(S->SlowRound);
		TestTrue(FString::Printf(TEXT("Round %d cleared after the limit (%.2f s of %.1f s): no fast clear"), S->SlowRound, Round->Payout.ClearTime, Round->Payout.FastClearTime),
			Round->Payout.ClearTime > Round->Payout.FastClearTime && !Round->Payout.bFastClear && Round->Payout.FastClearBonus == 0);

		// Round 10: no roll-over; the breather by the same rule (here its 2 s limit, nothing killed); nothing spawns in it;
		// its leftovers alive after it; round 11 follows.
		AGSGameMode* GameMode = GetGameMode();
		UGSRoundSettings* Copy = OverrideRoundSettings(GameMode->GetRoundSettings().RollOverShare, 2.f);
		Copy->RoundSpawnWindow = 1.f;
		Copy->BreatherDuration = 2.f;
		GameMode->SetRound(10);
		GameMode->AdvancePhase();
	});
	WaitUntil(this, TEXT("round 10's time limit -> Breather"), [S]()
	{
		S->bRolledInto11 |= GetGameMode()->GetWaveDirector()->FindRoundWave(11) != nullptr;
		return IsPhase(EGSRoundPhase::Breather);
	}, 15.0);
	Step([this, S]()
	{
		const FGSRoundWave* Wave10 = GetGameMode()->GetWaveDirector()->FindRoundWave(10);
		TestFalse(TEXT("No roll-over from round 10"), S->bRolledInto11);
		TestTrue(TEXT("Round 10 still open in the breather"), Wave10 != nullptr);
		S->PlacedAtBreather = Wave10 ? Wave10->CrowdSpawned : 0;
		S->LeftoversAtBreather = UGSCrowdSubsystem::Get(GetPIEWorld())->GetAliveInRound(10);
		S->LeftoverIds = CopsOf(10);
		TestTrue(TEXT("Leftovers alive as the breather starts"), S->LeftoversAtBreather > 0);
	});
	WaitUntil(this, TEXT("the breather to end"), [S]()
	{
		if (IsPhase(EGSRoundPhase::Breather))
		{
			const UGSWaveDirector* Director = GetGameMode()->GetWaveDirector();
			const FGSRoundWave* Wave10 = Director->FindRoundWave(10);
			S->bSpawnedInBreather |= Director->GetPending() > 0 || (Wave10 && Wave10->CrowdSpawned != S->PlacedAtBreather);
			return false;
		}
		return true;
	}, 15.0);
	Step([this, S]()
	{
		TestFalse(TEXT("Nothing spawned in the breather"), S->bSpawnedInBreather);
		TestEqual(TEXT("Round 11 follows"), GetGameState()->GetRoundNumber(), 11);
		int32 StillAlive = 0;
		for (const int32 Id : S->LeftoverIds)
		{
			StillAlive += UGSCrowdSubsystem::Get(GetPIEWorld())->IsCopAlive(Id) ? 1 : 0;
		}
		TestTrue(FString::Printf(TEXT("Round 10's leftovers all still alive after the breather (%d of %d)"), StillAlive, S->LeftoverIds.Num()),
			StillAlive == S->LeftoverIds.Num() && S->LeftoverIds.Num() == S->LeftoversAtBreather);
		GetGameMode()->GetWaveDirector()->StopAll(true);
		UGSDebugLibrary::SetGodMode(GetPC(), false);
		RestoreWorldSpeed();
	});
	EndPIE();
	return true;
}


// ---------------------------------------------------------------------------
// gs.Crowd.Hold (Prompt 61i): keep a count of light cops alive for measuring
// ---------------------------------------------------------------------------

namespace GSCrowdHoldTests
{
	using namespace GSTests;

	struct FState
	{
		int32 KilledBefore = 0;
		int32 PlacedBefore = 0;
		int32 MaxIdBefore = INDEX_NONE;
		double KilledAt = 0.0;
		double RefilledAt = -1.0;
		float ClosestNew = TNumericLimits<float>::Max();
		float FarthestNew = 0.f;
		int32 NewChecked = 0;
		double OffAt = 0.0;
		bool bCameBack = false;
	};

	/** Every held (round-0) cop has its type's health and touch at Round's multipliers. */
	void CheckHeldStats(FAutomationTestBase* Test, int32 Round, const TCHAR* What)
	{
		const AGSGameMode* GameMode = GetGameMode();
		const UGSCrowdSubsystem* Crowd = UGSCrowdSubsystem::Get(GetPIEWorld());
		const UGSCrowdSettings* Settings = GameMode->GetCrowdSettings();
		const float HealthX = GameMode->GetEnemyHealthMultiplier(Round);
		const float DamageX = GameMode->GetEnemyDamageMultiplier(Round);
		int32 Wrong = 0;
		const TArray<int32> Held = GSCrowdRoundsTests::CopsOf(0);
		for (const int32 Id : Held)
		{
			const FGSCrowdCopType* Type = Settings->GetType(Crowd->GetCopType(Id));
			if (!Type || !FMath::IsNearlyEqual(Crowd->GetCopHealth(Id), Type->Health * HealthX, 0.01f)
				|| !FMath::IsNearlyEqual(Crowd->GetCopTouchDamage(Id), Type->TouchDamage * DamageX, 0.01f))
			{
				++Wrong;
			}
		}
		Test->TestEqual(FString::Printf(TEXT("%s: every held cop has round %d's health (x%.2f) and touch (x%.2f)"), What, Round, HealthX, DamageX), Wrong, 0);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSCrowdHoldTest, "BanditBaller.Crowd.Hold", GSTests::TestFlags)
bool FGSCrowdHoldTest::RunTest(const FString& Parameters)
{
	using namespace GSCrowdHoldTests;
	using GSCrowdRoundsTests::CopsOf;
	using GSCrowdRoundsTests::PlayerFeet;
	TSharedRef<FState> S = MakeShared<FState>();

	BeginPIE(this);

	// gs.Crowd.Hold 300: 300 light cops, 30% Rushers, in no round, at round 1's health, 35-60 m out.
	Step([this]()
	{
		AGSGameMode* GameMode = GetGameMode();
		const UGSCrowdSettings* Settings = GameMode ? GameMode->GetCrowdSettings() : nullptr;
		UGSCrowdSubsystem* Crowd = UGSCrowdSubsystem::Get(GetPIEWorld());
		if (!TestNotNull(TEXT("AGSGameMode"), GameMode) || !TestNotNull(TEXT("DA_CrowdSettings"), Settings) || !TestNotNull(TEXT("Crowd"), Crowd))
		{
			return;
		}
		TestEqual(TEXT("DA_CrowdSettings: held cops are 30% Rushers"), Settings->HoldRusherShare, 0.3f, 0.0001f);
		SpeedUpWorld(4.f);
		GameMode->RestartRunWithSeed(6191);
		GameMode->SetRoundTimerPaused(true); // PreRound: no round sends cops
		RemoveAllEnemies(GetPIEWorld());
		UGSDebugLibrary::SetGodMode(GetPC(), true);
		GetPlayerASC()->SetNumericAttributeBase(UGSAttributeSet::GetXPGainAttribute(), 0.f);

		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("CrowdHold"), { TEXT("300") });
		TestTrue(TEXT("gs.Crowd.Hold 300: holding"), Crowd->IsHolding());
		TestEqual(TEXT("Holding 300"), Crowd->GetHoldCount(), 300);
		TestEqual(TEXT("At round 1 by default"), Crowd->GetHoldRound(), 1);
		TestEqual(TEXT("300 light cops alive at once"), Crowd->GetNumCops(), 300);
		TestEqual(TEXT("All in no round (round 0)"), Crowd->GetAliveInRound(0), 300);
		TestEqual(TEXT("None counts for a round"), Crowd->GetNumRoundCops(), 0);
		const int32 Rushers = CopsOf(0, 1).Num();
		TestTrue(FString::Printf(TEXT("About 30%% Rushers (%d of 300)"), Rushers), Rushers >= 89 && Rushers <= 91);
		TestEqual(TEXT("The rest Beat Cops"), CopsOf(0, 0).Num(), 300 - Rushers);
		CheckHeldStats(this, 1, TEXT("Hold 300"));

		// Placed by the round rule: 35-60 m out, on cells the flow field reaches.
		const FVector Feet = PlayerFeet();
		float Closest = TNumericLimits<float>::Max(), Farthest = 0.f;
		int32 Unreachable = 0;
		for (const int32 Id : CopsOf(0))
		{
			FVector Center;
			Crowd->GetCopCenter(Id, Center);
			const float Dist = FVector::Dist2D(Center, Feet);
			Closest = FMath::Min(Closest, Dist);
			Farthest = FMath::Max(Farthest, Dist);
			Unreachable += Crowd->GetFlowCost(Center) < 0 ? 1 : 0;
		}
		TestTrue(FString::Printf(TEXT("Placed 35-60 m out (%.0f-%.0f cm)"), Closest, Farthest),
			Closest >= Settings->RoundSpawnRingMin - 100.f && Farthest <= Settings->RoundSpawnRingMax + 100.f);
		TestEqual(TEXT("All on cells the flow field reaches"), Unreachable, 0);
	});

	// Kill 100: the hold places new ones by the same rule, back at 300 within 2 s of game time.
	Step([this, S]()
	{
		UGSCrowdSubsystem* Crowd = UGSCrowdSubsystem::Get(GetPIEWorld());
		S->KilledBefore = Crowd->GetCopsKilled();
		S->PlacedBefore = Crowd->GetHoldPlaced();
		for (const int32 Id : CopsOf(0))
		{
			S->MaxIdBefore = FMath::Max(S->MaxIdBefore, Id);
		}
		const TArray<int32> Held = CopsOf(0);
		for (int32 i = 0; i < 100 && i < Held.Num(); ++i)
		{
			Crowd->KillCop(Held[i], GetPlayer());
		}
		S->KilledAt = GetPIEWorld()->GetTimeSeconds();
		TestEqual(TEXT("100 held cops killed (as the player)"), Crowd->GetCopsKilled() - S->KilledBefore, 100);
		TestEqual(TEXT("200 left right after the kills"), Crowd->GetAliveInRound(0), 200);
	});
	WaitUntil(this, TEXT("the hold back at 300"), [S]()
	{
		UGSCrowdSubsystem* Crowd = UGSCrowdSubsystem::Get(GetPIEWorld());
		if (Crowd->GetAliveInRound(0) < 300)
		{
			return false;
		}
		S->RefilledAt = GetPIEWorld()->GetTimeSeconds();
		// The new ones, the frame they were placed.
		const FVector Feet = GSCrowdRoundsTests::PlayerFeet();
		for (const int32 Id : GSCrowdRoundsTests::CopsOf(0))
		{
			if (Id > S->MaxIdBefore)
			{
				FVector Center;
				Crowd->GetCopCenter(Id, Center);
				const float Dist = FVector::Dist2D(Center, Feet);
				S->ClosestNew = FMath::Min(S->ClosestNew, Dist);
				S->FarthestNew = FMath::Max(S->FarthestNew, Dist);
				++S->NewChecked;
			}
		}
		return true;
	}, 10.0);
	Step([this, S]()
	{
		const UGSCrowdSubsystem* Crowd = UGSCrowdSubsystem::Get(GetPIEWorld());
		const UGSCrowdSettings* Settings = GetGameMode()->GetCrowdSettings();
		TestTrue(FString::Printf(TEXT("Back at 300 within 2 s of game time (%.2f s)"), S->RefilledAt - S->KilledAt), S->RefilledAt - S->KilledAt <= 2.0);
		TestEqual(TEXT("100 new ones placed"), Crowd->GetHoldPlaced() - S->PlacedBefore, 100);
		TestEqual(TEXT("100 new ones seen"), S->NewChecked, 100);
		TestTrue(FString::Printf(TEXT("The new ones placed 35-60 m out (%.0f-%.0f cm)"), S->ClosestNew, S->FarthestNew),
			S->ClosestNew >= Settings->RoundSpawnRingMin - 100.f && S->FarthestNew <= Settings->RoundSpawnRingMax + 100.f);
		const int32 Rushers = CopsOf(0, 1).Num();
		TestTrue(FString::Printf(TEXT("Still about 30%% Rushers (%d of 300)"), Rushers), Rushers >= 88 && Rushers <= 92);
		TestEqual(TEXT("Still none in a round"), Crowd->GetNumRoundCops(), 0);
	});

	// A lower count removes the extra ones; another round replaces them all at that round's health.
	Step([this]()
	{
		UGSCrowdSubsystem* Crowd = UGSCrowdSubsystem::Get(GetPIEWorld());
		const int32 KilledBefore = Crowd->GetCopsKilled();
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("CrowdHold"), { TEXT("100") });
		TestEqual(TEXT("gs.Crowd.Hold 100: 100 alive"), Crowd->GetAliveInRound(0), 100);
		TestEqual(TEXT("The extra ones removed, not killed"), Crowd->GetCopsKilled(), KilledBefore);
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("CrowdHold"), { TEXT("300"), TEXT("30") });
		TestEqual(TEXT("gs.Crowd.Hold 300 30: at round 30"), Crowd->GetHoldRound(), 30);
		TestEqual(TEXT("gs.Crowd.Hold 300 30: 300 alive"), Crowd->GetAliveInRound(0), 300);
		CheckHeldStats(this, 30, TEXT("Hold 300 30"));
		const int32 Rushers = CopsOf(0, 1).Num();
		TestTrue(FString::Printf(TEXT("About 30%% Rushers at round 30 (%d of 300)"), Rushers), Rushers >= 89 && Rushers <= 91);

		// Round 1 starts: its enemies left are its own, the held cops count for no round.
		GetGameMode()->AdvancePhase(); // PreRound -> Combat
	});
	WaitUntil(this, TEXT("round 1's first light cops"), []()
	{
		const FGSRoundWave* Wave = GetGameMode()->GetWaveDirector()->FindRoundWave(1);
		return Wave && Wave->CrowdSpawned >= 5;
	}, 10.0);
	Step([this]()
	{
		const UGSCrowdSubsystem* Crowd = UGSCrowdSubsystem::Get(GetPIEWorld());
		const FGSRoundWave* Wave = GetGameMode()->GetWaveDirector()->FindRoundWave(1);
		if (!TestNotNull(TEXT("Round 1 open"), Wave))
		{
			return;
		}
		TestEqual(TEXT("Round 1's enemies left = its own wave (nothing killed): the held cops aren't in it"), Wave->GetRemaining(), Wave->GetTotalAll());
		TestEqual(TEXT("Round 1's living cops are its own"), Crowd->GetAliveInRound(1), Wave->CrowdSpawned - Wave->CrowdKilled - Wave->CrowdLost);
		TestEqual(TEXT("The hold still 300, beside round 1's"), Crowd->GetAliveInRound(0), 300);
		TestEqual(TEXT("The GameState's enemies left is round 1's"), GetGameState()->GetWaveEnemiesRemaining(), Wave->GetRemaining());
	});

	// gs.Crowd.Hold 0: off and the held cops gone; none come back.
	Step([this, S]()
	{
		UGSCrowdSubsystem* Crowd = UGSCrowdSubsystem::Get(GetPIEWorld());
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("CrowdHold"), { TEXT("0") });
		TestFalse(TEXT("gs.Crowd.Hold 0: not holding"), Crowd->IsHolding());
		TestEqual(TEXT("gs.Crowd.Hold 0: the held cops removed"), Crowd->GetAliveInRound(0), 0);
		TestTrue(TEXT("Round 1's cops stay"), Crowd->GetAliveInRound(1) > 0);
		S->OffAt = GetPIEWorld()->GetTimeSeconds();
		S->bCameBack = false;
	});
	WaitUntil(this, TEXT("1 s with the hold off"), [S]()
	{
		S->bCameBack |= UGSCrowdSubsystem::Get(GetPIEWorld())->GetAliveInRound(0) > 0;
		return GetPIEWorld()->GetTimeSeconds() - S->OffAt >= 1.0;
	}, 10.0);
	Step([this, S]()
	{
		TestFalse(TEXT("None placed after gs.Crowd.Hold 0"), S->bCameBack);

		// A new run turns it off.
		UGSCrowdSubsystem* Crowd = UGSCrowdSubsystem::Get(GetPIEWorld());
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("CrowdHold"), { TEXT("300") });
		TestEqual(TEXT("Holding 300 again"), Crowd->GetAliveInRound(0), 300);
		GetGameMode()->RestartRunWithSeed(6192);
		GetGameMode()->SetRoundTimerPaused(true);
		TestFalse(TEXT("A new run: not holding"), Crowd->IsHolding());
		TestEqual(TEXT("A new run: no light cops"), Crowd->GetNumCops(), 0);
		S->OffAt = GetPIEWorld()->GetTimeSeconds();
		S->bCameBack = false;
	});
	WaitUntil(this, TEXT("1 s into the new run"), [S]()
	{
		S->bCameBack |= UGSCrowdSubsystem::Get(GetPIEWorld())->GetAliveInRound(0) > 0;
		return GetPIEWorld()->GetTimeSeconds() - S->OffAt >= 1.0;
	}, 10.0);
	Step([this, S]()
	{
		TestFalse(TEXT("None placed in the new run"), S->bCameBack);
		UGSDebugLibrary::SetGodMode(GetPC(), false);
		RestoreWorldSpeed();
	});
	EndPIE();
	return true;
}


// ---------------------------------------------------------------------------------------------------------------------
// Prompt 62: the Shield. Four checks: a pistol shot from the front hits the shield, not the body; the same shot into its
// back hits the body; a Dynamite blast in front of it hits the body; the shield breaks at 0 and the enemy then moves at
// the full Beat Cop's speed.
namespace GSShieldTests
{
	using namespace GSTests;

	UGSEnemyData* ShieldData()
	{
		return LoadObject<UGSEnemyData>(nullptr, TEXT("/Game/BanditBaller/Enemies/DA_Enemy_Shield.DA_Enemy_Shield"));
	}

	/** A Shield standing still at Location, facing FaceTowards: no brain, no movement, no turning. */
	AGSEnemyCharacter* SpawnStillShield(const FVector& Location, const FVector& FaceTowards)
	{
		AGSEnemyCharacter* Enemy = AGSEnemyCharacter::SpawnEnemy(GetPIEWorld(), ShieldData(), Location, FaceTowards);
		if (!Enemy)
		{
			return nullptr;
		}
		if (AAIController* AIC = Cast<AAIController>(Enemy->GetController()))
		{
			if (UBrainComponent* Brain = AIC->GetBrainComponent())
			{
				Brain->StopLogic(TEXT("Shield test"));
			}
			AIC->StopMovement();
		}
		Enemy->GetCharacterMovement()->DisableMovement();
		Enemy->GetShieldComponent()->SetComponentTickEnabled(false); // it would turn toward the player
		return Enemy;
	}

	float BodyHealth(const AGSEnemyCharacter* Enemy)
	{
		return Enemy ? Enemy->GetAbilitySystemComponent()->GetNumericAttribute(UGSAttributeSet::GetHealthAttribute()) : -1.f;
	}

	float BodyMaxHealth(const AGSEnemyCharacter* Enemy)
	{
		return Enemy ? Enemy->GetAbilitySystemComponent()->GetNumericAttribute(UGSAttributeSet::GetMaxHealthAttribute()) : -1.f;
	}

	struct FState
	{
		FVector P = FVector::ZeroVector; // the player's feet
		TWeakObjectPtr<AGSEnemyCharacter> Front, Back, Blast, Break;
		float PistolDamage = 0.f;
		int32 Frames = 0;
		double AimStart = 0.0;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSEnemiesShieldTest, "BanditBaller.Enemies.Shield", GSTests::TestFlags)
bool FGSEnemiesShieldTest::RunTest(const FString& Parameters)
{
	using namespace GSShieldTests;
	BeginPIE(this);
	TSharedRef<FState> S = MakeShared<FState>();

	Step([this, S]()
	{
		UGSEnemyData* Data = ShieldData();
		if (!TestNotNull(TEXT("DA_Enemy_Shield exists"), Data) || !TestTrue(TEXT("...with a riot shield"), Data->HasShield()))
		{
			return;
		}
		UGSDebugLibrary::SetGodMode(GetPC(), true);
		GetGameMode()->SetRoundTimerPaused(true); // round 1's PreRound: health x1, no cops
		// The player on the ring road, a zero-spread pistol.
		const float HalfHeight = GetPlayer()->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		GetPlayer()->SetActorLocation(FVector(0.f, -8300.f, HalfHeight + 2.f), false, nullptr, ETeleportType::TeleportPhysics);
		S->P = FVector(0.f, -8300.f, 0.f);
		UGSWeaponData* Exact = DuplicateObject<UGSWeaponData>(UGSDebugLibrary::FindWeaponData(TEXT("Pistol")), GetTransientPackage());
		Exact->HipSpread = 0.f;
		Exact->ADSSpread = 0.f;
		UGSDebugLibrary::GiveWeaponTo(GetPC(), Exact);
		S->PistolDamage = Exact->Damage;
		// Four still Shields 7 m out, apart from each other: one facing the player, one facing away, two facing it.
		S->Front = SpawnStillShield(S->P + FVector(700.f, 0.f, 0.f), S->P);
		S->Back = SpawnStillShield(S->P + FVector(-700.f, 0.f, 0.f), S->P + FVector(-1400.f, 0.f, 0.f));
		S->Blast = SpawnStillShield(S->P + FVector(0.f, 700.f, 0.f), S->P);
		S->Break = SpawnStillShield(S->P + FVector(0.f, -700.f, 0.f), S->P);
	});

	auto ShootAt = [this, S](TFunction<AGSEnemyCharacter*()> Target, const TCHAR* What)
	{
		Step([S]() { S->Frames = 0; S->AimStart = GetPIEWorld()->GetTimeSeconds(); });
		WaitUntil(this, *FString::Printf(TEXT("aim at %s"), What), [S, Target]()
		{
			if (AGSEnemyCharacter* Enemy = Target())
			{
				GetPC()->SetControlRotation(GetPlayer()->GetControlRotationToAim(Enemy->GetActorLocation() + FVector(0.f, 0.f, 30.f)));
			}
			// The camera settles on the boom, and the pistol just equipped is ready to fire.
			return ++S->Frames >= 10 && GetPIEWorld()->GetTimeSeconds() - S->AimStart >= 0.6;
		});
		Step([]() { TapInput(GSGameplayTags::Ability_Fire); });
		WaitUntil(this, *FString::Printf(TEXT("the shot at %s lands"), What), [Target]()
		{
			const AGSEnemyCharacter* Enemy = Target();
			const UGSEnemyShieldComponent* Shield = Enemy ? Enemy->GetShieldComponent() : nullptr;
			return !Enemy || BodyHealth(Enemy) < BodyMaxHealth(Enemy) || (Shield && Shield->GetShieldHealth() < Shield->GetMaxShieldHealth());
		}, 3.0);
	};

	// 1) A pistol shot from the front: the shield takes it, the body doesn't.
	ShootAt([S]() { return S->Front.Get(); }, TEXT("the Shield facing the player"));
	Step([this, S]()
	{
		const AGSEnemyCharacter* Enemy = S->Front.Get();
		const UGSEnemyShieldComponent* Shield = Enemy ? Enemy->GetShieldComponent() : nullptr;
		if (TestNotNull(TEXT("the front Shield"), Shield))
		{
			TestEqual(TEXT("1) a pistol shot from the front takes the pistol's damage off the shield"), Shield->GetShieldHealth(), Shield->GetMaxShieldHealth() - S->PistolDamage, 0.01f);
			TestEqual(TEXT("1) ...and none off the body"), BodyHealth(Enemy), BodyMaxHealth(Enemy), 0.01f);
		}
	});

	// 2) The same shot into its back: the body takes it, the shield doesn't.
	ShootAt([S]() { return S->Back.Get(); }, TEXT("the Shield facing away"));
	Step([this, S]()
	{
		const AGSEnemyCharacter* Enemy = S->Back.Get();
		const UGSEnemyShieldComponent* Shield = Enemy ? Enemy->GetShieldComponent() : nullptr;
		if (TestNotNull(TEXT("the back Shield"), Shield))
		{
			TestEqual(TEXT("2) a pistol shot into its back takes the pistol's damage off the body"), BodyHealth(Enemy), BodyMaxHealth(Enemy) - S->PistolDamage, 0.01f);
			TestEqual(TEXT("2) ...and none off the shield"), Shield->GetShieldHealth(), Shield->GetMaxShieldHealth(), 0.01f);
		}
	});

	// 3) A Dynamite blast in front of it (area damage): the body takes it.
	Step([this, S]()
	{
		AGSEnemyCharacter* Enemy = S->Blast.Get();
		UGSDynamiteComponent* Dynamite = GetPlayer()->GetDynamite();
		if (!TestNotNull(TEXT("the blast Shield"), Enemy) || !TestNotNull(TEXT("the player's Dynamite"), Dynamite))
		{
			return;
		}
		const FVector TowardPlayer = (S->P - Enemy->GetActorLocation()).GetSafeNormal2D();
		const float BlastDamage = 40.f;
		Dynamite->Explode(Enemy->GetActorLocation() + TowardPlayer * 100.f, 250.f, BlastDamage);
		const UGSEnemyShieldComponent* Shield = Enemy->GetShieldComponent();
		TestEqual(TEXT("3) a Dynamite blast in front of it takes its damage off the body"), BodyHealth(Enemy), BodyMaxHealth(Enemy) - BlastDamage, 0.01f);
		TestEqual(TEXT("3) ...and none off the shield"), Shield->GetShieldHealth(), Shield->GetMaxShieldHealth(), 0.01f);
	});

	// 4) Gun damage from the front down to 0: the shield breaks, and the enemy moves at the full Beat Cop's speed.
	Step([this, S]()
	{
		AGSEnemyCharacter* Enemy = S->Break.Get();
		UGSEnemyShieldComponent* Shield = Enemy ? Enemy->GetShieldComponent() : nullptr;
		const UGSDynamiteSettings* Settings = GetGameMode()->GetDynamiteSettings();
		if (!TestNotNull(TEXT("the break Shield"), Shield) || !TestNotNull(TEXT("a damage effect"), Settings))
		{
			return;
		}
		FHitResult Hit(Enemy, nullptr, Enemy->GetActorLocation(), FVector::UpVector);
		Hit.ImpactPoint = Enemy->GetActorLocation();
		Hit.TraceStart = GetPlayer()->GetActorLocation();
		Hit.TraceEnd = Enemy->GetActorLocation();
		FGSTargetHit TargetHit;
		TargetHit.SourceASC = GetPlayerASC();
		TargetHit.DamageEffect = Settings->DamageEffect;
		TargetHit.Amount = Shield->GetMaxShieldHealth();
		TargetHit.SourceTag = GSGameplayTags::Damage_Source_Gun;
		TargetHit.HitResult = &Hit;
		GSTargets::DamageTarget(GetPIEWorld(), FGSTarget::FromEnemy(Enemy), TargetHit);

		const UGSEnemyData* BeatCop = LoadObject<UGSEnemyData>(nullptr, TEXT("/Game/BanditBaller/Enemies/DA_Enemy_BeatCop.DA_Enemy_BeatCop"));
		TestTrue(TEXT("4) the shield breaks at 0"), Shield->IsBroken() && !Shield->IsShieldUp() && Shield->GetShieldHealth() <= 0.f);
		TestEqual(TEXT("4) ...the body took none of it"), BodyHealth(Enemy), BodyMaxHealth(Enemy), 0.01f);
		if (TestNotNull(TEXT("DA_Enemy_BeatCop"), BeatCop))
		{
			TestEqual(TEXT("4) ...and it moves at the full Beat Cop's speed (its own rolled factor)"), Enemy->GetCharacterMovement()->MaxWalkSpeed,
				BeatCop->MoveSpeed * Enemy->GetSpeedFactor(), 0.5f);
		}
	});

	Step([S]()
	{
		for (const TWeakObjectPtr<AGSEnemyCharacter>& Enemy : { S->Front, S->Back, S->Blast, S->Break })
		{
			if (AGSEnemyCharacter* E = Enemy.Get())
			{
				E->Destroy();
			}
		}
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------------------------------------------------
// Prompt 63: the Heavy. Three checks: never more than 3 alive (from a wave); the ground slam takes 30 from a player inside
// its circle and nothing from one who left it; a Heavy always drops a health orb.
namespace GSHeavyTests
{
	using namespace GSTests;

	UGSEnemyData* HeavyData()
	{
		return LoadObject<UGSEnemyData>(nullptr, TEXT("/Game/BanditBaller/Enemies/DA_Enemy_Heavy.DA_Enemy_Heavy"));
	}

	/** A Heavy standing still on the ground at Feet, facing FaceTowards (no brain, no movement). */
	AGSEnemyCharacter* SpawnStillHeavy(const FVector& Feet, const FVector& FaceTowards)
	{
		AGSEnemyCharacter* Enemy = AGSEnemyCharacter::SpawnEnemy(GetPIEWorld(), HeavyData(), Feet, FaceTowards);
		if (AAIController* AIC = Enemy ? Cast<AAIController>(Enemy->GetController()) : nullptr)
		{
			if (UBrainComponent* Brain = AIC->GetBrainComponent())
			{
				Brain->StopLogic(TEXT("Heavy test"));
			}
			AIC->StopMovement();
		}
		if (Enemy)
		{
			Enemy->GetCharacterMovement()->DisableMovement();
		}
		return Enemy;
	}

	bool IsAttacking(const AGSEnemyCharacter* Enemy)
	{
		return Enemy && Enemy->GetAbilitySystemComponent()->HasMatchingGameplayTag(GSGameplayTags::State_Attacking);
	}

	float PlayerHealth()
	{
		return GetPlayerASC()->GetNumericAttribute(UGSAttributeSet::GetHealthAttribute());
	}

	struct FState
	{
		FVector P = FVector::ZeroVector; // the player's feet
		TSet<TWeakObjectPtr<AGSEnemyCharacter>> Seen;
		int32 Most = 0;
		bool bCapBroken = false;
		TWeakObjectPtr<AGSEnemyCharacter> Slammer;
		float HealthBefore = 0.f;
		int32 OrbsBefore = 0;
		// Prompt 63b: a Patrol Officer behind the queued Heavies.
		int32 HeaviesQueuedBehind = 0;
		int32 HeaviesWhenOfficerCame = 0;
		bool bHeavyKilledBefore = false;
	};

	UGSEnemyData* PatrolOfficerData()
	{
		return LoadObject<UGSEnemyData>(nullptr, TEXT("/Game/BanditBaller/Enemies/DA_Enemy_PatrolOfficer.DA_Enemy_PatrolOfficer"));
	}

	int32 CountQueued(const UGSEnemyData* Data)
	{
		int32 Count = 0;
		for (const TObjectPtr<UGSEnemyData>& Queued : GetGameMode()->GetWaveDirector()->GetSpawnQueue())
		{
			Count += Queued == Data ? 1 : 0;
		}
		return Count;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSEnemiesHeavyTest, "BanditBaller.Enemies.Heavy", GSTests::TestFlags)
bool FGSEnemiesHeavyTest::RunTest(const FString& Parameters)
{
	using namespace GSHeavyTests;
	BeginPIE(this);
	TSharedRef<FState> S = MakeShared<FState>();

	// 1) Never more than 3 alive: a wave of only Heavies (a test pool and a bigger specials budget on a settings copy).
	Step([this, S]()
	{
		UGSEnemyData* Data = HeavyData();
		if (!TestNotNull(TEXT("DA_Enemy_Heavy exists"), Data))
		{
			return;
		}
		TestEqual(TEXT("DA_Enemy_Heavy: at most 3 alive"), Data->MaxAliveOfType, 3);
		UGSDebugLibrary::SetGodMode(GetPC(), true);
		SpeedUpWorld(4.f);
		GetPlayerASC()->SetNumericAttributeBase(UGSAttributeSet::GetXPGainAttribute(), 0.f);
		UGSWaveDirector* Director = GetGameMode()->GetWaveDirector();
		UGSWaveSettings* Pool = DuplicateObject<UGSWaveSettings>(&Director->GetSettings(), GetTransientPackage());
		Pool->EnemyPool = { Data };
		Pool->CrowdPerBudgetPoint = 10.f; // round 10: 500 light cops -> a budget of 50, eight Heavies
		Director->SetWaveSettingsOverride(Pool);
		UGSRoundSettings* Fast = OverrideRoundSettings(0.f);
		Fast->RoundSpawnWindow = 3.f;
		Fast->MaxSpawnGap = 0.3f;
		GetGameMode()->SetRoundTimerPaused(false);
		GetGameMode()->SetRound(10);
		GetGameMode()->AdvancePhase(); // Combat
		// Prompt 64b: a round buys at most 3 Heavies (its alive limit), so two more go in the line by hand for the limit to hold back.
		TestTrue(TEXT("Round 10 bought 3 Heavies, and two more are put in its line"), Director->FindRoundWave(10) && Director->FindRoundWave(10)->Total == 3
			&& Director->AddToQueueBackForTest(10, Data) && Director->AddToQueueBackForTest(10, Data));
	});
	// Prompt 63b: with 3 Heavies alive and Heavies next in line, a Patrol Officer at the back of the same round's line
	// still arrives.
	WaitUntil(this, TEXT("3 Heavies alive or arriving"), []()
	{
		return GetGameMode()->GetWaveDirector()->GetAliveOfType(HeavyData()) >= 3;
	}, 15.0);
	Step([this, S]()
	{
		UGSWaveDirector* Director = GetGameMode()->GetWaveDirector();
		S->HeaviesQueuedBehind = CountQueued(HeavyData());
		TestTrue(TEXT("1b) Heavies are still queued at the limit"), S->HeaviesQueuedBehind > 0);
		TestTrue(TEXT("1b) a Patrol Officer is put at the back of round 10's line"), Director->AddToQueueBackForTest(10, PatrolOfficerData()));
	});
	WaitUntil(this, TEXT("the Patrol Officer arrives past the waiting Heavies"), [S]()
	{
		UGSWaveDirector* Director = GetGameMode()->GetWaveDirector();
		S->bHeavyKilledBefore |= Director->GetAliveOfType(HeavyData()) < 3;
		S->HeaviesWhenOfficerCame = Director->GetAliveOfType(HeavyData());
		return Director->GetAliveOfType(PatrolOfficerData()) >= 1;
	}, 10.0);
	Step([this, S]()
	{
		TestTrue(TEXT("1b) the Patrol Officer arrived while 3 Heavies were alive and none had died"),
			!S->bHeavyKilledBefore && S->HeaviesWhenOfficerCame == 3 && CountQueued(HeavyData()) == S->HeaviesQueuedBehind);
	});
	WaitUntil(this, TEXT("round 10's Heavies under the limit of 3"), [S]()
	{
		UGSEnemyData* Data = HeavyData();
		UGSWaveDirector* Director = GetGameMode()->GetWaveDirector();
		const int32 Heavies = Director->GetAliveOfType(Data);
		S->Most = FMath::Max(S->Most, Heavies);
		S->bCapBroken |= Heavies > 3;
		for (TActorIterator<AGSEnemyCharacter> It(GetPIEWorld()); It; ++It)
		{
			const UGSHealthComponent* Health = It->GetHealthComponent();
			if (It->GetEnemyData() == Data && Health && !Health->IsDead())
			{
				S->Seen.Add(*It);
				// Kill one only once three have come, so the fourth has to wait for room.
				if (S->Seen.Num() >= 3 && S->Most >= 3)
				{
					ApplyDamage(It->GetAbilitySystemComponent(), 1000000.f, GetPlayerASC());
				}
			}
		}
		return S->Seen.Num() >= 4;
	}, 30.0);
	Step([this, S]()
	{
		TestFalse(TEXT("1) never more than 3 Heavies alive or arriving"), S->bCapBroken);
		TestEqual(TEXT("1) ...the limit was reached"), S->Most, 3);
		TestEqual(TEXT("1) ...and a fourth came once there was room"), S->Seen.Num(), 4);
		UGSWaveDirector* Director = GetGameMode()->GetWaveDirector();
		Director->StopAll(true);
		Director->SetWaveSettingsOverride(nullptr);
		RemoveAllEnemies(GetPIEWorld());
		GetCrowd()->ClearCrowd();
		RestoreWorldSpeed();
		GetGameMode()->SetRoundTimerPaused(true);
		GetGameMode()->SetRound(1); // round 1's countdown, held: round 1's multipliers

		// 2) The slam: the player 3 m in front of a still Heavy, god mode off, lots of health, no shields.
		UGSDebugLibrary::SetGodMode(GetPC(), false);
		GetPlayerShields()->ResetShields();
		GetPlayerASC()->SetNumericAttributeBase(UGSAttributeSet::GetMaxHealthAttribute(), 1000.f);
		GSEnemyShotTests::SetPlayerHealth(1000.f);
		const float HalfHeight = GetPlayer()->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		GetPlayer()->SetActorLocation(FVector(0.f, -8300.f, HalfHeight + 2.f), false, nullptr, ETeleportType::TeleportPhysics);
		S->P = FVector(0.f, -8300.f, 0.f);
		S->Slammer = SpawnStillHeavy(S->P + FVector(300.f, 0.f, 0.f), S->P);
	});
	Step([this, S]()
	{
		S->HealthBefore = PlayerHealth();
		AGSEnemyCharacter* Heavy = S->Slammer.Get();
		TestTrue(TEXT("the slam starts"), Heavy && Heavy->GetAbilitySystemComponent()->TryActivateAbilitiesByTag(FGameplayTagContainer(GSGameplayTags::Ability_Attack_Melee)));
	});
	WaitUntil(this, TEXT("the first slam lands"), [S]() { return PlayerHealth() < S->HealthBefore || !IsAttacking(S->Slammer.Get()); }, 5.0);
	Step([this, S]()
	{
		TestEqual(TEXT("2) a player inside the circle when the slam lands takes 30"), S->HealthBefore - PlayerHealth(), 30.f, 0.01f);
	});
	WaitUntil(this, TEXT("the slam's recovery ends"), [S]() { return !IsAttacking(S->Slammer.Get()); }, 5.0);
	Step([this, S]()
	{
		S->HealthBefore = PlayerHealth();
		AGSEnemyCharacter* Heavy = S->Slammer.Get();
		TestTrue(TEXT("the second slam starts"), Heavy && Heavy->GetAbilitySystemComponent()->TryActivateAbilitiesByTag(FGameplayTagContainer(GSGameplayTags::Ability_Attack_Melee)));
		// The player steps out of the circle during the wind-up (5 m further back; the circle stays where it was put).
		const float HalfHeight = GetPlayer()->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		GetPlayer()->SetActorLocation(S->P + FVector(-500.f, 0.f, HalfHeight + 2.f), false, nullptr, ETeleportType::TeleportPhysics);
	});
	WaitUntil(this, TEXT("the second slam ends"), [S]() { return !IsAttacking(S->Slammer.Get()); }, 5.0);
	Step([this, S]()
	{
		TestEqual(TEXT("2) a player who left the circle takes nothing"), PlayerHealth(), S->HealthBefore, 0.01f);
		UGSDebugLibrary::SetGodMode(GetPC(), true);

		// 3) The health orb: with the drop chance at 0, a dead Heavy still drops exactly one.
		GetGameMode()->SetHealthOrbDropChanceOverride(0.f);
		S->OrbsBefore = GetCashSubsystem()->GetNumHealthOrbsDropped();
		if (AGSEnemyCharacter* Heavy = S->Slammer.Get())
		{
			ApplyDamage(Heavy->GetAbilitySystemComponent(), 1000000.f, GetPlayerASC());
		}
	});
	WaitUntil(this, TEXT("the Heavy dies"), [S]()
	{
		const AGSEnemyCharacter* Heavy = S->Slammer.Get();
		return !Heavy || (Heavy->GetHealthComponent() && Heavy->GetHealthComponent()->IsDead());
	}, 3.0);
	Step([this, S]()
	{
		TestEqual(TEXT("3) a dead Heavy always drops one health orb"), GetCashSubsystem()->GetNumHealthOrbsDropped() - S->OrbsBefore, 1);
		GetGameMode()->SetHealthOrbDropChanceOverride(-1.f);
		RemoveAllEnemies(GetPIEWorld());
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------------------------------------------------
// Prompt 64: the Grenadier. Four checks: the circle shows for the 1.5 s before the blast; a player inside takes 25 and a
// player who left takes none; cover between the grenade and the player blocks it; no light cop and no full enemy inside
// the circle is hurt.
namespace GSGrenadierTests
{
	using namespace GSTests;

	UGSEnemyData* GrenadierData()
	{
		return LoadObject<UGSEnemyData>(nullptr, TEXT("/Game/BanditBaller/Enemies/DA_Enemy_Grenadier.DA_Enemy_Grenadier"));
	}

	/** An enemy standing still at Feet, facing FaceTowards (no brain, no movement). */
	AGSEnemyCharacter* SpawnStill(UGSEnemyData* Data, const FVector& Feet, const FVector& FaceTowards)
	{
		AGSEnemyCharacter* Enemy = AGSEnemyCharacter::SpawnEnemy(GetPIEWorld(), Data, Feet, FaceTowards);
		if (AAIController* AIC = Enemy ? Cast<AAIController>(Enemy->GetController()) : nullptr)
		{
			if (UBrainComponent* Brain = AIC->GetBrainComponent())
			{
				Brain->StopLogic(TEXT("Grenadier test"));
			}
			AIC->StopMovement();
		}
		if (Enemy)
		{
			Enemy->GetCharacterMovement()->DisableMovement();
		}
		return Enemy;
	}

	float PlayerHealth()
	{
		return GetPlayerASC()->GetNumericAttribute(UGSAttributeSet::GetHealthAttribute());
	}

	void PutPlayerAt(const FVector& Feet)
	{
		const float HalfHeight = GetPlayer()->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		GetPlayer()->SetActorLocation(Feet + FVector(0.f, 0.f, HalfHeight + 2.f), false, nullptr, ETeleportType::TeleportPhysics);
	}

	struct FState
	{
		FVector P = FVector::ZeroVector; // the player's feet
		TWeakObjectPtr<AGSEnemyCharacter> Thrower;
		TWeakObjectPtr<AGSGroundMarker> Marker;
		TSubclassOf<UGameplayEffect> Effect;
		double ThrownAt = 0.0;
		double BlastAt = 0.0;
		int32 BlastsBefore = 0;
		bool bMarkerMissing = false;
		float HealthBefore = 0.f;
		TWeakObjectPtr<AStaticMeshActor> Wall;
		TWeakObjectPtr<AGSEnemyCharacter> Enemy;
		TArray<int32> Cops;
		float EnemyBefore = 0.f;
		float CopBefore = 0.f;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSEnemiesGrenadierTest, "BanditBaller.Enemies.Grenadier", GSTests::TestFlags)
bool FGSEnemiesGrenadierTest::RunTest(const FString& Parameters)
{
	using namespace GSGrenadierTests;
	BeginPIE(this);
	TSharedRef<FState> S = MakeShared<FState>();

	// The player on the ring road, round 1 (Damage x1), god mode off with lots of health and no shields; a still Grenadier
	// 15 m away throws by hand (the ability's own throw, without its interval).
	Step([this, S]()
	{
		UGSEnemyData* Data = GrenadierData();
		if (!TestNotNull(TEXT("DA_Enemy_Grenadier exists"), Data) || !TestTrue(TEXT("...with a grenade"), Data->HasGrenade()))
		{
			return;
		}
		SpeedUpWorld(1.f); // no editor throttling: real frames for the timing
		GetGameMode()->SetRoundTimerPaused(true);
		UGSDebugLibrary::SetGodMode(GetPC(), false);
		GetPlayerShields()->ResetShields();
		GetPlayerASC()->SetNumericAttributeBase(UGSAttributeSet::GetMaxHealthAttribute(), 1000.f);
		GSEnemyShotTests::SetPlayerHealth(1000.f);
		S->P = FVector(0.f, -8300.f, 0.f);
		PutPlayerAt(S->P);
		S->Thrower = SpawnStill(Data, S->P + FVector(-1500.f, 0.f, 0.f), S->P);
		S->Effect = GetGameMode()->GetDynamiteSettings()->DamageEffect; // GE_Damage
	});

	// Throw at Where, then watch the circle every frame until the blast.
	auto ThrowAndWait = [this, S](TFunction<FVector()> Where, TFunction<void()> AfterThrow, const TCHAR* What)
	{
		Step([this, S, Where, AfterThrow]()
		{
			S->BlastsBefore = UGSGameplayAbility_GrenadeThrow::GetGrenadeBlasts();
			S->HealthBefore = PlayerHealth();
			S->bMarkerMissing = false;
			S->ThrownAt = GetPIEWorld()->GetTimeSeconds();
			AGSEnemyCharacter* Thrower = S->Thrower.Get();
			S->Marker = Thrower ? UGSGameplayAbility_GrenadeThrow::ThrowGrenade(*Thrower, Where(), S->Effect) : nullptr;
			TestTrue(TEXT("the grenade is thrown and its circle appears"), S->Marker.IsValid());
			if (AfterThrow)
			{
				AfterThrow();
			}
		});
		WaitUntil(this, *FString::Printf(TEXT("the blast (%s)"), What), [S]()
		{
			if (UGSGameplayAbility_GrenadeThrow::GetGrenadeBlasts() > S->BlastsBefore)
			{
				S->BlastAt = GetPIEWorld()->GetTimeSeconds();
				return true;
			}
			S->bMarkerMissing |= !S->Marker.IsValid() || S->Marker->IsHidden();
			return false;
		}, 5.0);
	};

	// 1) The circle shows for the 1.5 s before the blast; 2) a player inside takes 25.
	ThrowAndWait([S]() { return GetPlayer()->GetActorLocation(); }, nullptr, TEXT("at the player"));
	Step([this, S]()
	{
		const UGSEnemyData* Data = GrenadierData();
		TestEqual(TEXT("1) the circle is the blast's 3 m radius"), Data->GrenadeRadius, 300.f);
		TestTrue(TEXT("1) the circle shows every frame from the throw to the blast"), !S->bMarkerMissing);
		TestEqual(TEXT("1) ...and the blast comes 1.5 s after the throw"), S->BlastAt - S->ThrownAt, 1.5, 0.1);
		TestFalse(TEXT("1) ...and the circle goes with the blast"), S->Marker.IsValid());
		TestEqual(TEXT("2) a player inside the circle takes 25"), S->HealthBefore - PlayerHealth(), 25.f, 0.01f);
	});

	// 2) A player who left the circle during the fuse takes none.
	ThrowAndWait([S]() { return GetPlayer()->GetActorLocation(); }, [S]() { PutPlayerAt(S->P + FVector(600.f, 0.f, 0.f)); },
		TEXT("the player left"));
	Step([this, S]()
	{
		TestEqual(TEXT("2) a player who left the circle takes none"), PlayerHealth(), S->HealthBefore, 0.01f);
		// 3) Cover: the grenade lands 2.2 m from the player (inside the circle) with a wall between them.
		PutPlayerAt(S->P);
		S->Wall = SpawnTestWall(S->P + FVector(110.f, 0.f, 150.f), FVector(0.2f, 3.f, 3.f));
	});
	ThrowAndWait([S]() { return S->P + FVector(220.f, 0.f, 100.f); }, nullptr, TEXT("behind cover"));
	Step([this, S]()
	{
		TestEqual(TEXT("3) a wall between the grenade and the player blocks the blast"), PlayerHealth(), S->HealthBefore, 0.01f);
		TestEqual(TEXT("3) ...the player was inside the circle, shielded"), UGSGameplayAbility_GrenadeThrow::GetLastBlastBlocked(), 1);
		if (AStaticMeshActor* Wall = S->Wall.Get())
		{
			Wall->Destroy();
		}
		// 4) A light cop and a full enemy inside the circle, the player 6 m away.
		const FVector Q = S->P + FVector(600.f, 0.f, 0.f);
		S->Cops = PlaceFrozenCrowd(this, { Q + FVector(100.f, 0.f, 0.f) });
		S->Enemy = SpawnStill(LoadObject<UGSEnemyData>(nullptr, TEXT("/Game/BanditBaller/Enemies/DA_Enemy_BeatCop.DA_Enemy_BeatCop")), Q + FVector(-80.f, 60.f, 0.f), S->P);
		S->CopBefore = S->Cops.Num() > 0 ? GetCrowd()->GetCopHealth(S->Cops[0]) : -1.f;
		S->EnemyBefore = S->Enemy.IsValid() ? S->Enemy->GetAbilitySystemComponent()->GetNumericAttribute(UGSAttributeSet::GetHealthAttribute()) : -1.f;
	});
	ThrowAndWait([S]() { return S->P + FVector(600.f, 0.f, 100.f); }, nullptr, TEXT("on the enemies"));
	Step([this, S]()
	{
		TestTrue(TEXT("4) a light cop was inside the circle"), S->Cops.Num() == 1 && S->CopBefore > 0.f);
		TestTrue(TEXT("4) a full enemy was inside the circle"), S->Enemy.IsValid() && S->EnemyBefore > 0.f);
		const float CopAfter = S->Cops.Num() > 0 ? GetCrowd()->GetCopHealth(S->Cops[0]) : -2.f;
		const float EnemyAfter = S->Enemy.IsValid() ? S->Enemy->GetAbilitySystemComponent()->GetNumericAttribute(UGSAttributeSet::GetHealthAttribute()) : -2.f;
		TestTrue(TEXT("4) no light cop and no full enemy inside the circle is hurt"), CopAfter == S->CopBefore && EnemyAfter == S->EnemyBefore);
		TestEqual(TEXT("4) ...and the player, 6 m away, isn't either"), PlayerHealth(), S->HealthBefore, 0.01f);

		GetCrowd()->SetFrozenForTest(false);
		GetCrowd()->ClearCrowd();
		RemoveAllEnemies(GetPIEWorld());
		UGSDebugLibrary::SetGodMode(GetPC(), true);
		RestoreWorldSpeed();
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------------------------------------------------
// Prompt 64c: a round clears with its crowd. Four checks: a round whose crowd is dead clears and pays its bonus while one of
// its Patrol Officers is alive; that Patrol Officer, killed afterwards, pays and counts for its own round; the next round
// starts at 10% of the crowd left with all the round's specials alive; the breather after round 10 starts with a special
// alive and nothing arrives during it.
namespace GSCrowdClearTests
{
	using namespace GSTests;

	/** Kill (as the player) up to Max living light cops of Round; returns how many died. */
	int32 KillCrowdOfRound(int32 Round, int32 Max)
	{
		UGSCrowdSubsystem* Crowd = GetCrowd();
		if (!Crowd)
		{
			return 0;
		}
		TArray<int32> Ids;
		for (int32 i = 0; i < Crowd->GetPositions().Num() && Ids.Num() < Max; ++i)
		{
			const int32 Id = Crowd->GetCopId(i);
			if (Crowd->IsCopAlive(Id) && Crowd->GetCopRound(Id) == Round)
			{
				Ids.Add(Id);
			}
		}
		int32 Killed = 0;
		for (const int32 Id : Ids)
		{
			Killed += Crowd->KillCop(Id, GetPlayer()) ? 1 : 0;
		}
		return Killed;
	}

	const FGSRoundWave* Wave(int32 Round)
	{
		return GetGameMode()->GetWaveDirector()->FindRoundWave(Round);
	}

	/** All of Round's light cops placed and all of its specials alive (none still to come). */
	bool AllArrived(int32 Round)
	{
		const FGSRoundWave* W = Wave(Round);
		return W && W->CrowdQueue.IsEmpty() && W->Queue.IsEmpty() && W->Pending == 0 && W->GetAlive() == W->Total && W->Total > 0;
	}

	const FGSRoundStats* Record(int32 Round)
	{
		const UGSRunStats* Stats = GetGameState() ? GetGameState()->GetRunStats() : nullptr;
		return Stats ? Stats->FindRound(Round) : nullptr;
	}

	/** Start Round in Combat on this test's fast settings copy (its enemies over 2 s, RollOverShare 10%, no time limit). */
	void StartFastRound(int32 Round)
	{
		UGSRoundSettings* Fast = OverrideRoundSettings(0.1f);
		Fast->RoundSpawnWindow = 2.f;
		Fast->MaxSpawnGap = 0.2f;
		Fast->BreatherDuration = 3.f;
		GetGameMode()->SetRound(Round);
		GetGameMode()->AdvancePhase(); // Combat
	}

	struct FState
	{
		TWeakObjectPtr<AGSEnemyCharacter> Officer;
		int32 KillsBefore = 0;
		int32 CashBefore = 0;
		int32 RemainingAtRollOver = -1;
		int32 SpecialsAliveAtRollOver = -1;
		int32 SpecialsTotal = 0;
		bool bRolledOver = false;
		int32 SpawnedAtBreather = 0;
		int32 CrowdSpawnedAtBreather = 0;
		bool bArrivedInBreather = false;
		bool bSpecialAliveAtBreather = false;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSRoundCrowdClearTest, "BanditBaller.Round.CrowdClear", GSTests::TestFlags)
bool FGSRoundCrowdClearTest::RunTest(const FString& Parameters)
{
	using namespace GSCrowdClearTests;
	BeginPIE(this);
	TSharedRef<FState> S = MakeShared<FState>();

	// 1) Round 2 (100 light cops, two Patrol Officers): kill its crowd only, once everything has arrived.
	Step([]()
	{
		SpeedUpWorld(4.f);
		UGSDebugLibrary::SetGodMode(GetPC(), true);
		GetPlayerASC()->SetNumericAttributeBase(UGSAttributeSet::GetXPGainAttribute(), 0.f); // no level-up pause
		GetGameMode()->RestartRunWithSeed(6440);
		StartFastRound(2);
	});
	WaitUntil(this, TEXT("round 2's crowd and specials all arrived"), []() { return AllArrived(2); }, 15.0);
	Step([this]()
	{
		KillCrowdOfRound(2, 100000);
	});
	WaitUntil(this, TEXT("round 2 clears"), []() { return Record(2) && Record(2)->bCleared; }, 5.0);
	WaitUntil(this, TEXT("the clear's pickups landed"), []() { return GetCashSubsystem()->GetNumActive() == 0; }, 10.0);
	Step([this, S]()
	{
		const FGSRoundStats* R2 = Record(2);
		const FGSRoundWave* W2 = Wave(2);
		TestTrue(TEXT("1) round 2 clears with its crowd dead and pays its bonus"), R2 && R2->bCleared && R2->Payout.Round == 2 && R2->Payout.GetTotal() > 0);
		TestTrue(TEXT("1) ...while its Patrol Officers are still alive (it stays open for them)"), W2 && W2->bCleared && W2->GetAlive() > 0);
		for (TActorIterator<AGSEnemyCharacter> It(GetPIEWorld()); It; ++It)
		{
			if (It->GetWaveRound() == 2 && It->GetHealthComponent() && !It->GetHealthComponent()->IsDead())
			{
				S->Officer = *It;
				break;
			}
		}
		// 2) Kill it now (no combo, so it pays its flat cash) and collect its drop.
		if (UGSComboComponent* Combo = GetPC()->GetPlayerState<AGSPlayerState>()->GetComboComponent())
		{
			Combo->EndCombo(EGSComboEndReason::Reset);
		}
		S->KillsBefore = R2 ? R2->Kills : 0;
		S->CashBefore = R2 ? R2->CashCollected : 0;
		if (AGSEnemyCharacter* Officer = S->Officer.Get())
		{
			ApplyDamage(Officer->GetAbilitySystemComponent(), 1000000.f, GetPlayerASC());
		}
		VacuumAllPickups();
	});
	WaitUntil(this, TEXT("its drop collected"), []() { return GetCashSubsystem()->GetNumActive() == 0; }, 10.0);
	Step([this, S]()
	{
		const FGSRoundStats* R2 = Record(2);
		const UGSEnemyData* Officer = UGSDebugLibrary::FindEnemyData(TEXT("PatrolOfficer"));
		TestTrue(TEXT("2) the Patrol Officer killed after its round cleared counts for round 2 and pays its cash there"),
			R2 && Officer && R2->Kills == S->KillsBefore + 1 && R2->CashCollected == S->CashBefore + Officer->CashValue);

		// 3) Round 4 (200 light cops, four Patrol Officers): its crowd down to 10% with every special alive.
		GetGameMode()->GetWaveDirector()->StopAll(true);
		GetCrowd()->ClearCrowd();
		StartFastRound(4);
	});
	WaitUntil(this, TEXT("round 4's crowd and specials all arrived"), []() { return AllArrived(4); }, 15.0);
	WaitUntil(this, TEXT("round 5 starts as round 4's crowd goes"), [S]()
	{
		const FGSRoundWave* W4 = Wave(4);
		if (GetGameMode()->GetWaveDirector()->GetNewestRound() >= 5)
		{
			S->bRolledOver = true;
			return true;
		}
		if (!W4)
		{
			return false;
		}
		S->RemainingAtRollOver = W4->GetRemaining() - 1;
		S->SpecialsAliveAtRollOver = W4->GetAlive();
		S->SpecialsTotal = W4->Total;
		KillCrowdOfRound(4, W4->GetRemaining() > 35 ? 10 : 1); // one at a time near the 10% point
		return false;
	}, 10.0);
	Step([this, S]()
	{
		const FGSRoundWave* W4 = Wave(4);
		const int32 Crowd = W4 ? W4->CrowdTotal : 200;
		TestTrue(*FString::Printf(TEXT("3) round 5 starts at 10%% of round 4's crowd left (%d of %d) with all its %d specials alive (%d)"), S->RemainingAtRollOver, Crowd,
			S->SpecialsTotal, S->SpecialsAliveAtRollOver),
			S->bRolledOver && S->RemainingAtRollOver == FMath::FloorToInt32(Crowd * 0.1f) && S->SpecialsAliveAtRollOver == S->SpecialsTotal && S->SpecialsTotal > 0);

		// 4) Round 10 (a breather round): its crowd down to 10% with a special alive and one more still in line.
		GetGameMode()->GetWaveDirector()->StopAll(true);
		GetCrowd()->ClearCrowd();
		StartFastRound(10);
	});
	WaitUntil(this, TEXT("round 10's crowd and specials all arrived"), []() { return AllArrived(10); }, 15.0);
	Step([this]()
	{
		TestTrue(TEXT("a Patrol Officer is put in round 10's line"),
			GetGameMode()->GetWaveDirector()->AddToQueueBackForTest(10, UGSDebugLibrary::FindEnemyData(TEXT("PatrolOfficer"))));
	});
	WaitUntil(this, TEXT("the breather starts as round 10's crowd goes"), [S]()
	{
		if (GetGameState()->GetRoundPhase() == EGSRoundPhase::Breather)
		{
			const FGSRoundWave* W10 = Wave(10);
			S->bSpecialAliveAtBreather = W10 && W10->GetAlive() > 0;
			S->SpawnedAtBreather = W10 ? W10->Spawned + W10->Pending : -1;
			S->CrowdSpawnedAtBreather = W10 ? W10->CrowdSpawned : -1;
			return true;
		}
		const FGSRoundWave* W10 = Wave(10);
		KillCrowdOfRound(10, W10 && W10->GetRemaining() > 60 ? 20 : 1);
		return false;
	}, 10.0);
	WaitUntil(this, TEXT("the breather ends"), [S]()
	{
		const bool bBreather = GetGameState()->GetRoundPhase() == EGSRoundPhase::Breather;
		if (bBreather)
		{
			const FGSRoundWave* W10 = Wave(10);
			S->bArrivedInBreather |= !W10 || W10->Spawned + W10->Pending != S->SpawnedAtBreather || W10->CrowdSpawned != S->CrowdSpawnedAtBreather
				|| Wave(11) != nullptr;
		}
		return !bBreather;
	}, 10.0);
	Step([this, S]()
	{
		TestTrue(TEXT("4) the breather after round 10 starts with one of its specials alive"), S->bSpecialAliveAtBreather);
		TestFalse(TEXT("4) ...and nothing arrives during it (one more Patrol Officer was still in line)"), S->bArrivedInBreather);
		GetGameMode()->GetWaveDirector()->StopAll(true);
		GetCrowd()->ClearCrowd();
		RestoreWorldSpeed();
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------------------------------------------------
// Prompt 65: the Sniper. Four checks: it stays 30-45 m from a player who stands still; the laser follows the player and
// then holds still for 0.4 s before the shot; a player who stays put takes 40 and one who moves sideways during the lock
// takes none; never more than 2 alive.
namespace GSSniperTests
{
	using namespace GSTests;

	UGSEnemyData* SniperData()
	{
		return LoadObject<UGSEnemyData>(nullptr, TEXT("/Game/BanditBaller/Enemies/DA_Enemy_Sniper.DA_Enemy_Sniper"));
	}

	/** A Sniper standing still at Feet, facing FaceTowards (no brain, no movement; its controller still knows the target). */
	AGSEnemyCharacter* SpawnStillSniper(const FVector& Feet, const FVector& FaceTowards)
	{
		AGSEnemyCharacter* Enemy = AGSEnemyCharacter::SpawnEnemy(GetPIEWorld(), SniperData(), Feet, FaceTowards);
		if (AAIController* AIC = Enemy ? Cast<AAIController>(Enemy->GetController()) : nullptr)
		{
			if (UBrainComponent* Brain = AIC->GetBrainComponent())
			{
				Brain->StopLogic(TEXT("Sniper test"));
			}
			AIC->StopMovement();
		}
		if (Enemy)
		{
			Enemy->GetCharacterMovement()->DisableMovement();
		}
		return Enemy;
	}

	float PlayerHealth()
	{
		return GetPlayerASC()->GetNumericAttribute(UGSAttributeSet::GetHealthAttribute());
	}

	void PutPlayerAt(const FVector& Feet)
	{
		const float HalfHeight = GetPlayer()->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		GetPlayer()->SetActorLocation(Feet + FVector(0.f, 0.f, HalfHeight + 2.f), false, nullptr, ETeleportType::TeleportPhysics);
	}

	struct FState
	{
		FVector P = FVector::ZeroVector; // the player's feet, on the ring road
		TWeakObjectPtr<AGSEnemyCharacter> Sniper;
		double Start = 0.0;
		float Closest = 1.0e9f;
		float Farthest = 0.f;
		int32 ShotsBefore = 0;
		// The aim
		float FollowError = 0.f;
		int32 FollowFrames = 0;
		FVector FirstFollowEnd = FVector::ZeroVector;
		float FollowMoved = 0.f;
		bool bLocked = false;
		double LockedAt = 0.0;
		FVector LockedEnd = FVector::ZeroVector;
		float LockedDrift = 0.f;
		int32 LockedFrames = 0;
		double ShotAt = 0.0;
		float HealthBefore = 0.f;
		// The limit
		TSet<TWeakObjectPtr<AGSEnemyCharacter>> Seen;
		int32 Most = 0;
		bool bCapBroken = false;
	};

	/** The Sniper's chest-high aim point on the player. */
	FVector PlayerChest(const AGSEnemyCharacter& Sniper)
	{
		return Sniper.GetAimPoint(*GetPlayer());
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSEnemiesSniperTest, "BanditBaller.Enemies.Sniper", GSTests::TestFlags)
bool FGSEnemiesSniperTest::RunTest(const FString& Parameters)
{
	using namespace GSSniperTests;
	BeginPIE(this);
	TSharedRef<FState> S = MakeShared<FState>();

	// 1) It stays 30-45 m away: a Sniper from gs.Spawn (its own ring) with its AI, the player standing still on the ring road.
	Step([this, S]()
	{
		UGSEnemyData* Data = SniperData();
		if (!TestNotNull(TEXT("DA_Enemy_Sniper exists"), Data) || !TestTrue(TEXT("...with a sniper aim"), Data->HasSniperAim()))
		{
			return;
		}
		TestTrue(TEXT("DA_Enemy_Sniper: its own spawn ring 30-45 m, kept 30-45 m, backs off inside 15 m"),
			Data->SpawnRingMin == 3000.f && Data->SpawnRingMax == 4500.f && Data->PreferredRangeMin == 3000.f && Data->PreferredRangeMax == 4500.f
			&& Data->RetreatRange == 1500.f);
		GetGameMode()->SetRoundTimerPaused(true);
		UGSDebugLibrary::SetGodMode(GetPC(), true);
		GetPlayerASC()->SetNumericAttributeBase(UGSAttributeSet::GetXPGainAttribute(), 0.f);
		SpeedUpWorld(2.f);
		S->P = FVector(0.f, -8300.f, 0.f);
		PutPlayerAt(S->P);
		const TArray<AGSEnemyCharacter*> Spawned = UGSDebugLibrary::SpawnEnemiesAround(GetPC(), Data, 1);
		S->Sniper = Spawned.Num() > 0 ? Spawned[0] : nullptr;
		TestTrue(TEXT("a Sniper spawned"), S->Sniper.IsValid());
		S->Start = GetPIEWorld()->GetTimeSeconds();
		S->ShotsBefore = UGSGameplayAbility_SniperShot::GetShotsFired();
	});
	WaitUntil(this, TEXT("12 s of game time with the Sniper's AI running"), [S]()
	{
		const AGSEnemyCharacter* Sniper = S->Sniper.Get();
		if (!Sniper)
		{
			return true;
		}
		const float Dist = FVector::Dist2D(Sniper->GetActorLocation(), GetPlayer()->GetActorLocation());
		S->Closest = FMath::Min(S->Closest, Dist);
		S->Farthest = FMath::Max(S->Farthest, Dist);
		return GetPIEWorld()->GetTimeSeconds() - S->Start >= 12.0;
	}, 30.0);
	Step([this, S]()
	{
		AddInfo(FString::Printf(TEXT("Sniper distance over 12 s: %.1f-%.1f m, %d shot(s)"), S->Closest / 100.f, S->Farthest / 100.f,
			UGSGameplayAbility_SniperShot::GetShotsFired() - S->ShotsBefore));
		TestTrue(FString::Printf(TEXT("1) the Sniper stays 30-45 m from the player (%.1f-%.1f m)"), S->Closest / 100.f, S->Farthest / 100.f),
			S->Sniper.IsValid() && S->Closest >= 3000.f && S->Farthest <= 4500.f);
		RemoveAllEnemies(GetPIEWorld());
		RestoreWorldSpeed();
		SpeedUpWorld(1.f); // no editor throttling: real frames for the timing

		// 2) The aim: a still Sniper 36 m along the ring road, god mode off, lots of health, no shields.
		UGSDebugLibrary::SetGodMode(GetPC(), false);
		GetPlayerShields()->ResetShields();
		GetPlayerASC()->SetNumericAttributeBase(UGSAttributeSet::GetMaxHealthAttribute(), 1000.f);
		GSEnemyShotTests::SetPlayerHealth(1000.f);
		PutPlayerAt(S->P);
		S->Sniper = SpawnStillSniper(FVector(3500.f, -7520.f, 0.f), S->P);
	});
	Step([this, S]()
	{
		AGSEnemyCharacter* Sniper = S->Sniper.Get();
		TestTrue(TEXT("the still Sniper has a clear line to the player"), Sniper && Sniper->HasClearShotAt(*GetPlayer()));
		S->HealthBefore = PlayerHealth();
		S->ShotsBefore = UGSGameplayAbility_SniperShot::GetShotsFired();
		S->Start = GetPIEWorld()->GetTimeSeconds();
		TestTrue(TEXT("the aim starts"), Sniper && Sniper->GetAbilitySystemComponent()->TryActivateAbilitiesByTag(FGameplayTagContainer(GSGameplayTags::Ability_Attack_Ranged)));
	});
	// The player sways sideways while the laser follows, then steps 3 m sideways once it locks.
	WaitUntil(this, TEXT("the Sniper's shot"), [S]()
	{
		const AGSEnemyCharacter* Sniper = S->Sniper.Get();
		if (!Sniper || UGSGameplayAbility_SniperShot::GetShotsFired() > S->ShotsBefore)
		{
			S->ShotAt = GetPIEWorld()->GetTimeSeconds();
			return true;
		}
		const double Now = GetPIEWorld()->GetTimeSeconds();
		const EGSAimLaserMode Mode = Sniper->GetAimLaserMode();
		if (Mode == EGSAimLaserMode::Follow)
		{
			// Measured before this frame's move: the laser was drawn after the last one.
			if (S->FollowFrames++ == 0)
			{
				S->FirstFollowEnd = Sniper->GetAimLaserEnd();
			}
			S->FollowError = FMath::Max(S->FollowError, static_cast<float>(FVector::Dist(Sniper->GetAimLaserEnd(), PlayerChest(*Sniper))));
			S->FollowMoved = FMath::Max(S->FollowMoved, static_cast<float>(FVector::Dist(Sniper->GetAimLaserEnd(), S->FirstFollowEnd)));
			PutPlayerAt(S->P + FVector(0.f, -150.f * FMath::Sin(2.f * PI * 0.6f * static_cast<float>(Now - S->Start)), 0.f));
		}
		else if (Mode == EGSAimLaserMode::Locked)
		{
			if (!S->bLocked)
			{
				S->bLocked = true;
				S->LockedAt = UGSGameplayAbility_SniperShot::GetLastLockTime();
				S->LockedEnd = Sniper->GetAimLaserEnd();
				PutPlayerAt(S->P + FVector(0.f, 300.f, 0.f)); // out of the locked line
			}
			++S->LockedFrames;
			S->LockedDrift = FMath::Max(S->LockedDrift, static_cast<float>(FVector::Dist(Sniper->GetAimLaserEnd(), S->LockedEnd)));
		}
		return false;
	}, 10.0);
	WaitWorldSeconds(this, 0.6); // the shot flies past (36 m at 200 m/s) and ends
	Step([this, S]()
	{
		AddInfo(FString::Printf(TEXT("Follow: %d frames, error %.1f cm, laser end moved %.0f cm; lock: %d frames, %.3f s, drift %.2f cm"),
			S->FollowFrames, S->FollowError, S->FollowMoved, S->LockedFrames, S->ShotAt - S->LockedAt, S->LockedDrift));
		TestTrue(TEXT("2) the laser follows the player's chest while aiming (within 5 cm, and it moved with the player)"),
			S->FollowFrames > 10 && S->FollowError <= 5.f && S->FollowMoved >= 100.f);
		TestTrue(TEXT("2) ...then locks and holds still until the shot"), S->bLocked && S->LockedFrames > 3 && S->LockedDrift <= 1.f);
		TestEqual(TEXT("2) ...for 0.4 s"), S->ShotAt - S->LockedAt, 0.4, 0.05);
		TestEqual(TEXT("3) a player who moved sideways during the lock takes none"), PlayerHealth(), S->HealthBefore, 0.01f);

		// 3) A player who stays put takes 40: a fresh Sniper (its 3 s wait after a shot doesn't apply).
		RemoveAllEnemies(GetPIEWorld());
		PutPlayerAt(S->P);
		S->Sniper = SpawnStillSniper(FVector(3500.f, -7520.f, 0.f), S->P);
	});
	Step([this, S]()
	{
		AGSEnemyCharacter* Sniper = S->Sniper.Get();
		S->HealthBefore = PlayerHealth();
		S->ShotsBefore = UGSGameplayAbility_SniperShot::GetShotsFired();
		TestTrue(TEXT("the second aim starts"), Sniper && Sniper->GetAbilitySystemComponent()->TryActivateAbilitiesByTag(FGameplayTagContainer(GSGameplayTags::Ability_Attack_Ranged)));
	});
	WaitUntil(this, TEXT("the second shot"), [S]() { return UGSGameplayAbility_SniperShot::GetShotsFired() > S->ShotsBefore; }, 10.0);
	WaitWorldSeconds(this, 0.6);
	Step([this, S]()
	{
		TestEqual(TEXT("3) a player who stays put takes 40"), S->HealthBefore - PlayerHealth(), 40.f, 0.01f);
		RemoveAllEnemies(GetPIEWorld());
		UGSDebugLibrary::SetGodMode(GetPC(), true);

		// 4) Never more than 2 alive: round 12 with a pool of only Snipers, two more put in its line by hand.
		UGSEnemyData* Data = SniperData();
		TestEqual(TEXT("DA_Enemy_Sniper: at most 2 alive"), Data->MaxAliveOfType, 2);
		SpeedUpWorld(4.f);
		UGSWaveDirector* Director = GetGameMode()->GetWaveDirector();
		UGSWaveSettings* Pool = DuplicateObject<UGSWaveSettings>(&Director->GetSettings(), GetTransientPackage());
		Pool->EnemyPool = { Data };
		Director->SetWaveSettingsOverride(Pool);
		UGSRoundSettings* Fast = OverrideRoundSettings(0.f);
		Fast->RoundSpawnWindow = 3.f;
		Fast->MaxSpawnGap = 0.3f;
		GetGameMode()->SetRoundTimerPaused(false);
		GetGameMode()->SetRound(12);
		GetGameMode()->AdvancePhase(); // Combat
		TestTrue(TEXT("Round 12 bought 2 Snipers, and two more are put in its line"), Director->FindRoundWave(12) && Director->FindRoundWave(12)->Total == 2
			&& Director->AddToQueueBackForTest(12, Data) && Director->AddToQueueBackForTest(12, Data));
	});
	WaitUntil(this, TEXT("a third Sniper once one has died"), [S]()
	{
		UGSEnemyData* Data = SniperData();
		const int32 Snipers = GetGameMode()->GetWaveDirector()->GetAliveOfType(Data);
		S->Most = FMath::Max(S->Most, Snipers);
		S->bCapBroken |= Snipers > 2;
		for (TActorIterator<AGSEnemyCharacter> It(GetPIEWorld()); It; ++It)
		{
			const UGSHealthComponent* Health = It->GetHealthComponent();
			if (It->GetEnemyData() == Data && Health && !Health->IsDead())
			{
				S->Seen.Add(*It);
				// Kill one only once two have come, so the third has to wait for room.
				if (S->Seen.Num() >= 2 && S->Most >= 2)
				{
					ApplyDamage(It->GetAbilitySystemComponent(), 1000000.f, GetPlayerASC());
				}
			}
		}
		return S->Seen.Num() >= 3;
	}, 30.0);
	Step([this, S]()
	{
		TestFalse(TEXT("4) never more than 2 Snipers alive or arriving"), S->bCapBroken);
		TestEqual(TEXT("4) ...the limit was reached"), S->Most, 2);
		UGSWaveDirector* Director = GetGameMode()->GetWaveDirector();
		Director->StopAll(true);
		Director->SetWaveSettingsOverride(nullptr);
		RemoveAllEnemies(GetPIEWorld());
		GetCrowd()->ClearCrowd();
		RestoreWorldSpeed();
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------------------------------------------------
// Prompt 66: the Drone. Five checks: it beeps (its light flashing) for 0.7 s before each burst and never fires without it;
// shot down, it damages a full enemy and light cops within 2.5 m and not the player; never more than 4 alive; a new run
// removes it; (Prompt 66f) the Molotov and the Tomahawk throw at an enemy on the ground, not a nearer Drone, and with only
// a Drone in range don't throw.
namespace GSDroneTests
{
	using namespace GSTests;

	UGSEnemyData* DroneData()
	{
		return LoadObject<UGSEnemyData>(nullptr, TEXT("/Game/BanditBaller/Enemies/DA_Enemy_Drone.DA_Enemy_Drone"));
	}

	/** An enemy of Data held still (no brain, no movement) on the ground point Feet (a Drone: at its hover height over it). */
	AGSEnemyCharacter* SpawnStill(UGSEnemyData* Data, const FVector& Feet, const FVector& FaceTowards)
	{
		AGSEnemyCharacter* Enemy = Data ? AGSEnemyCharacter::SpawnEnemy(GetPIEWorld(), Data, Feet, FaceTowards) : nullptr;
		if (AAIController* AIC = Enemy ? Cast<AAIController>(Enemy->GetController()) : nullptr)
		{
			if (UBrainComponent* Brain = AIC->GetBrainComponent())
			{
				Brain->StopLogic(TEXT("Drone test"));
			}
			AIC->StopMovement();
		}
		if (Enemy)
		{
			Enemy->GetCharacterMovement()->DisableMovement();
		}
		return Enemy;
	}

	float HealthOf(const AGSEnemyCharacter* Enemy)
	{
		return Enemy ? Enemy->GetAbilitySystemComponent()->GetNumericAttribute(UGSAttributeSet::GetHealthAttribute()) : -1.f;
	}

	int32 LivingDrones()
	{
		int32 Count = 0;
		for (TActorIterator<AGSEnemyCharacter> It(GetPIEWorld()); It; ++It)
		{
			const UGSHealthComponent* Health = It->GetHealthComponent();
			Count += (It->GetEnemyData() == DroneData() && Health && !Health->IsDead()) ? 1 : 0;
		}
		return Count;
	}

	struct FState
	{
		FVector P = FVector::ZeroVector; // the player's feet on the ring road
		TWeakObjectPtr<AGSEnemyCharacter> Drone;
		double Start = 0.0;
		// 1) the beep before each burst
		bool bWasTelegraphing = false;
		double TelegraphOnAt = -1.0;
		int32 Telegraphs = 0;
		int32 BeepsBefore = 0;
		int32 ShotsBefore = 0;
		int32 LastShots = 0;
		int32 ShotsSinceTelegraph = 0;
		int32 Bursts = 0;
		int32 ShotsWithoutBeep = 0;
		float WorstBeepLength = 0.f; // how far a beep's length was from 0.7 s
		float WorstFirstShot = 0.f;  // how far a burst's first shot was from 0.7 s after its beep began
		float LowestHeight = 1.0e9f;
		float HighestHeight = 0.f;
		// 2) the blast
		TWeakObjectPtr<AGSEnemyCharacter> Near;
		TWeakObjectPtr<AGSEnemyCharacter> Far;
		TArray<int32> NearCops;
		int32 FarCop = INDEX_NONE;
		float PlayerHealthBefore = 0.f;
		int32 BlastsBefore = 0;
		// 3) the limit
		TSet<TWeakObjectPtr<AGSEnemyCharacter>> Seen;
		int32 Most = 0;
		bool bCapBroken = false;
		// 5) the Molotov and the Tomahawk
		int32 MolotovThrows = 0;
		int32 TomahawkThrows = 0;
	};

	void PutPlayerAt(const FVector& Feet)
	{
		const float HalfHeight = GetPlayer()->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		GetPlayer()->SetActorLocation(Feet + FVector(0.f, 0.f, HalfHeight + 2.f), false, nullptr, ETeleportType::TeleportPhysics);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSEnemiesDroneTest, "BanditBaller.Enemies.Drone", GSTests::TestFlags)
bool FGSEnemiesDroneTest::RunTest(const FString& Parameters)
{
	using namespace GSDroneTests;
	BeginPIE(this);
	TSharedRef<FState> S = MakeShared<FState>();

	// 1) The beep: a Drone from gs.Spawn with its AI flying round a player standing still on the ring road (god mode).
	Step([this, S]()
	{
		UGSEnemyData* Data = DroneData();
		if (!TestNotNull(TEXT("DA_Enemy_Drone exists"), Data) || !TestTrue(TEXT("...and flies"), Data->IsFlying()))
		{
			return;
		}
		TestTrue(TEXT("DA_Enemy_Drone: beeps 0.7 s, bursts of 3, then waits 2.5 s, with a beep sound and a flashing light"),
			FMath::IsNearlyEqual(Data->AimTelegraphTime, 0.7f) && Data->BurstCount == 3 && FMath::IsNearlyEqual(Data->BurstRecovery, 2.5f)
			&& Data->AimTelegraphSound != nullptr && Data->TelegraphFlashRate > 0.f);
		GetGameMode()->SetRoundTimerPaused(true);
		UGSDebugLibrary::SetGodMode(GetPC(), true);
		GetPlayerASC()->SetNumericAttributeBase(UGSAttributeSet::GetXPGainAttribute(), 0.f);
		SpeedUpWorld(2.f);
		S->P = FVector(0.f, -8300.f, 0.f);
		PutPlayerAt(S->P);
		const TArray<AGSEnemyCharacter*> Spawned = UGSDebugLibrary::SpawnEnemiesAround(GetPC(), Data, 1);
		S->Drone = Spawned.Num() > 0 ? Spawned[0] : nullptr;
		TestTrue(TEXT("a Drone spawned"), S->Drone.IsValid());
		S->Start = GetPIEWorld()->GetTimeSeconds();
		S->BeepsBefore = UGSGameplayAbility_EnemyFire::GetBeepsPlayed();
		S->ShotsBefore = GetProjectiles()->GetNumFired();
		S->LastShots = S->ShotsBefore;
	});
	WaitUntil(this, TEXT("14 s of game time with the Drone's AI running"), [S]()
	{
		const AGSEnemyCharacter* Drone = S->Drone.Get();
		if (!Drone)
		{
			return true;
		}
		const double Now = GetPIEWorld()->GetTimeSeconds();
		const UGSEnemyData* Data = Drone->GetEnemyData();
		const bool bTelegraphing = Drone->IsTelegraphing();
		if (bTelegraphing && !S->bWasTelegraphing)
		{
			S->TelegraphOnAt = Now;
			++S->Telegraphs;
			S->ShotsSinceTelegraph = 0;
		}
		else if (!bTelegraphing && S->bWasTelegraphing && S->TelegraphOnAt >= 0.0)
		{
			S->WorstBeepLength = FMath::Max(S->WorstBeepLength, static_cast<float>(FMath::Abs(Now - S->TelegraphOnAt - Data->AimTelegraphTime)));
		}
		S->bWasTelegraphing = bTelegraphing;
		const int32 Shots = GetProjectiles()->GetNumFired();
		for (int32 Shot = S->LastShots; Shot < Shots; ++Shot)
		{
			// A shot belongs to the burst after the last beep; a 4th shot, or one with no beep before it, came without one.
			if (S->Telegraphs == 0 || S->ShotsSinceTelegraph >= Data->BurstCount)
			{
				++S->ShotsWithoutBeep;
			}
			else if (S->ShotsSinceTelegraph++ == 0)
			{
				++S->Bursts;
				S->WorstFirstShot = FMath::Max(S->WorstFirstShot, static_cast<float>(FMath::Abs(Now - S->TelegraphOnAt - Data->AimTelegraphTime)));
			}
		}
		S->LastShots = Shots;
		float GroundZ = 0.f;
		if (AGSEnemyCharacter::FindGroundBelow(GetPIEWorld(), Drone->GetActorLocation(), 0.f, GroundZ, Drone) && Now - S->Start > 3.0)
		{
			const float Height = static_cast<float>(Drone->GetActorLocation().Z) - GroundZ;
			S->LowestHeight = FMath::Min(S->LowestHeight, Height);
			S->HighestHeight = FMath::Max(S->HighestHeight, Height);
		}
		return Now - S->Start >= 14.0;
	}, 30.0);
	Step([this, S]()
	{
		const int32 Beeps = UGSGameplayAbility_EnemyFire::GetBeepsPlayed() - S->BeepsBefore;
		AddInfo(FString::Printf(TEXT("Drone: %d beeps, %d bursts, %d shots; beep length off by at most %.3f s, first shot off by at most %.3f s; height %.0f-%.0f cm"),
			Beeps, S->Bursts, S->LastShots - S->ShotsBefore, S->WorstBeepLength, S->WorstFirstShot, S->LowestHeight, S->HighestHeight));
		TestTrue(FString::Printf(TEXT("1) it beeped before each of its bursts (%d beeps, %d bursts, at least 2) and never fired without a beep (%d)"), Beeps, S->Bursts, S->ShotsWithoutBeep),
			S->Bursts >= 2 && Beeps == S->Telegraphs && S->Bursts <= S->Telegraphs && S->ShotsWithoutBeep == 0);
		TestTrue(FString::Printf(TEXT("1) ...each beep (the light flashing) lasted 0.7 s and the burst began 0.7 s after it started (off by %.3f / %.3f s)"),
			S->WorstBeepLength, S->WorstFirstShot), S->WorstBeepLength <= 0.08f && S->WorstFirstShot <= 0.08f);
		RemoveAllEnemies(GetPIEWorld());

		// 2) Shot down: a still Drone over the road; a Beat Cop and two light cops within 2.5 m, one of each farther out,
		// and the player within 2.5 m with god mode off.
		const FVector Under = S->P + FVector(600.f, 0.f, 0.f);
		S->Drone = SpawnStill(DroneData(), Under, S->P);
		S->Near = SpawnStill(UGSDebugLibrary::FindEnemyData(TEXT("DA_Enemy_BeatCop")), Under + FVector(150.f, 0.f, 0.f), S->P);
		S->Far = SpawnStill(UGSDebugLibrary::FindEnemyData(TEXT("DA_Enemy_BeatCop")), Under + FVector(380.f, 0.f, 0.f), S->P);
		const TArray<int32> Ids = PlaceFrozenCrowd(this, { Under + FVector(60.f, -180.f, 0.f), Under + FVector(-120.f, 150.f, 0.f), Under + FVector(0.f, 420.f, 0.f) });
		S->NearCops = { Ids.IsValidIndex(0) ? Ids[0] : INDEX_NONE, Ids.IsValidIndex(1) ? Ids[1] : INDEX_NONE };
		S->FarCop = Ids.IsValidIndex(2) ? Ids[2] : INDEX_NONE;
		UGSDebugLibrary::SetGodMode(GetPC(), false);
		GetPlayerShields()->ResetShields();
		PutPlayerAt(Under + FVector(-180.f, 0.f, 0.f));
	});
	Step([this, S]()
	{
		S->PlayerHealthBefore = GetPlayerASC()->GetNumericAttribute(UGSAttributeSet::GetHealthAttribute());
		S->BlastsBefore = AGSEnemyCharacter::GetDeathBlasts();
		TestTrue(TEXT("the Drone hovers 3 m over the road"), S->Drone.IsValid() && FMath::IsNearlyEqual(static_cast<float>(S->Drone->GetActorLocation().Z), 300.f, 5.f));
		ApplyDamage(S->Drone.IsValid() ? S->Drone->GetAbilitySystemComponent() : nullptr, 1000000.f, GetPlayerASC()); // shot down by the player
	});
	Step([this, S]()
	{
		const float Damage = DroneData()->DeathBlastDamage;
		const float BeatCopMax = UGSDebugLibrary::FindEnemyData(TEXT("DA_Enemy_BeatCop"))->MaxHealth;
		const float CopMax = CrowdSettingsAsset()->Types[0].Health;
		AddInfo(FString::Printf(TEXT("Blast: %d hit; Beat Cop %.0f / %.0f (near / far), light cops %.0f, %.0f / %.0f, player %.0f -> %.0f"),
			AGSEnemyCharacter::GetLastDeathBlastHits(), HealthOf(S->Near.Get()), HealthOf(S->Far.Get()), CopHealthOf(S->NearCops[0]), CopHealthOf(S->NearCops[1]),
			CopHealthOf(S->FarCop), S->PlayerHealthBefore, GetPlayerASC()->GetNumericAttribute(UGSAttributeSet::GetHealthAttribute())));
		TestTrue(FString::Printf(TEXT("2) shot down, it exploded at once: the Beat Cop within 2.5 m took %.0f, the one at 3.8 m none"), Damage),
			AGSEnemyCharacter::GetDeathBlasts() == S->BlastsBefore + 1 && FMath::IsNearlyEqual(HealthOf(S->Near.Get()), BeatCopMax - Damage, 0.01f)
			&& FMath::IsNearlyEqual(HealthOf(S->Far.Get()), BeatCopMax, 0.01f));
		TestTrue(TEXT("2) ...both light cops within 2.5 m took it too, the one at 4.2 m none, and the player within 2.5 m none"),
			FMath::IsNearlyEqual(CopHealthOf(S->NearCops[0]), CopMax - Damage, 0.01f) && FMath::IsNearlyEqual(CopHealthOf(S->NearCops[1]), CopMax - Damage, 0.01f)
			&& FMath::IsNearlyEqual(CopHealthOf(S->FarCop), CopMax, 0.01f)
			&& FMath::IsNearlyEqual(GetPlayerASC()->GetNumericAttribute(UGSAttributeSet::GetHealthAttribute()), S->PlayerHealthBefore, 0.01f));
		RemoveAllEnemies(GetPIEWorld());
		GetCrowd()->ClearCrowd();
		GetCrowd()->SetFrozenForTest(false);
		UGSDebugLibrary::SetGodMode(GetPC(), true);
		PutPlayerAt(S->P);

		// 3) Never more than 4 alive: round 14 with a pool of only Drones, two more put in its line by hand.
		UGSEnemyData* Data = DroneData();
		TestEqual(TEXT("DA_Enemy_Drone: at most 4 alive"), Data->MaxAliveOfType, 4);
		SpeedUpWorld(4.f);
		UGSWaveDirector* Director = GetGameMode()->GetWaveDirector();
		UGSWaveSettings* Pool = DuplicateObject<UGSWaveSettings>(&Director->GetSettings(), GetTransientPackage());
		Pool->EnemyPool = { Data };
		Director->SetWaveSettingsOverride(Pool);
		UGSRoundSettings* Fast = OverrideRoundSettings(0.f);
		Fast->RoundSpawnWindow = 3.f;
		Fast->MaxSpawnGap = 0.3f;
		GetGameMode()->SetRoundTimerPaused(false);
		GetGameMode()->SetRound(14);
		GetGameMode()->AdvancePhase(); // Combat
		TestTrue(TEXT("Round 14 bought 4 Drones, and two more are put in its line"), Director->FindRoundWave(14) && Director->FindRoundWave(14)->Total == 4
			&& Director->AddToQueueBackForTest(14, Data) && Director->AddToQueueBackForTest(14, Data));
	});
	WaitUntil(this, TEXT("a fifth Drone once one has died"), [S]()
	{
		UGSEnemyData* Data = DroneData();
		const int32 Drones = GetGameMode()->GetWaveDirector()->GetAliveOfType(Data);
		S->Most = FMath::Max(S->Most, Drones);
		S->bCapBroken |= Drones > 4 || LivingDrones() > 4;
		for (TActorIterator<AGSEnemyCharacter> It(GetPIEWorld()); It; ++It)
		{
			const UGSHealthComponent* Health = It->GetHealthComponent();
			if (It->GetEnemyData() == Data && Health && !Health->IsDead())
			{
				S->Seen.Add(*It);
				// Kill one only once four have come, so the fifth has to wait for room.
				if (S->Seen.Num() >= 4 && S->Most >= 4 && S->Seen.Num() < 5)
				{
					ApplyDamage(It->GetAbilitySystemComponent(), 1000000.f, GetPlayerASC());
					break;
				}
			}
		}
		return S->Seen.Num() >= 5;
	}, 30.0);
	Step([this, S]()
	{
		TestFalse(TEXT("3) never more than 4 Drones alive or arriving"), S->bCapBroken);
		TestEqual(TEXT("3) ...the limit was reached"), S->Most, 4);
		TestTrue(TEXT("Drones of the round are alive before the new run"), LivingDrones() > 0);

		// 4) A new run removes it: no Drone left, none explodes on the way out.
		S->BlastsBefore = AGSEnemyCharacter::GetDeathBlasts();
		UGSWaveDirector* Director = GetGameMode()->GetWaveDirector();
		Director->SetWaveSettingsOverride(nullptr);
		GetGameMode()->RestartRunWithSeed(6601);
	});
	WaitWorldSeconds(this, 0.5);
	Step([this, S]()
	{
		int32 Left = 0;
		for (TActorIterator<AGSEnemyCharacter> It(GetPIEWorld()); It; ++It)
		{
			Left += (It->GetEnemyData() == DroneData() && !It->IsActorBeingDestroyed()) ? 1 : 0;
		}
		TestTrue(FString::Printf(TEXT("4) a new run removes every Drone (%d left) and none explodes on the way out"), Left),
			Left == 0 && AGSEnemyCharacter::GetDeathBlasts() == S->BlastsBefore);
		GetGameMode()->GetWaveDirector()->StopAll(true);
		RemoveAllEnemies(GetPIEWorld());
		GetCrowd()->ClearCrowd();

		// 5) Prompt 66f: the Molotov and the Tomahawk don't aim at a Drone. A still Drone 5 m away (3 m up) and a still Beat
		// Cop on the ground 9 m away; both weapons granted.
		GetGameMode()->SetRoundTimerPaused(true);
		PutPlayerAt(S->P);
		TestFalse(TEXT("DA_MolotovSettings may not target flying enemies"), GetGameMode()->GetMolotovSettings()->bCanTargetFlyingEnemies);
		TestFalse(TEXT("DA_TomahawkSettings may not target flying enemies"), GetGameMode()->GetTomahawkSettings()->bCanTargetFlyingEnemies);
		S->Drone = SpawnStill(DroneData(), S->P + FVector(500.f, 0.f, 0.f), S->P);
		S->Near = SpawnStill(UGSDebugLibrary::FindEnemyData(TEXT("DA_Enemy_BeatCop")), S->P + FVector(900.f, 0.f, 0.f), S->P);
		UGSDebugLibrary::GrantUpgradeTo(GetPC(), TEXT("Molotov"), 1, EGSUpgradeRarity::Common);
		UGSDebugLibrary::GrantUpgradeTo(GetPC(), TEXT("Tomahawk"), 1, EGSUpgradeRarity::Common);
	});
	WaitUntil(this, TEXT("the Molotov and the Tomahawk throw"), []()
	{
		return GetMolotov()->GetThrows() > 0 && GetTomahawk()->GetThrows() > 0;
	}, 10.0);
	Step([this, S]()
	{
		const TArray<FGSTarget>& Tomahawks = GetTomahawk()->GetLastAnyTargets();
		TestTrue(TEXT("5) with a Drone nearer, the Molotov threw at the Beat Cop on the ground"),
			S->Near.IsValid() && GetMolotov()->GetLastTarget() == S->Near.Get());
		TestTrue(TEXT("5) ...and so did the Tomahawk (and at nothing else)"),
			S->Near.IsValid() && Tomahawks.Num() > 0 && Tomahawks.Num() == Tomahawks.FilterByPredicate([S](const FGSTarget& T) { return T.GetEnemy() == S->Near.Get(); }).Num());
		// Only the Drone left in range: neither throws.
		if (AGSEnemyCharacter* Ground = S->Near.Get())
		{
			Ground->Destroy();
		}
		S->MolotovThrows = GetMolotov()->GetThrows();
		S->TomahawkThrows = GetTomahawk()->GetThrows();
	});
	WaitWorldSeconds(this, 6.0); // longer than both weapons' intervals (5 s and 3 s)
	Step([this, S]()
	{
		TestTrue(FString::Printf(TEXT("5) with only the Drone in range neither throws (Molotov %d -> %d, Tomahawk %d -> %d)"), S->MolotovThrows,
			GetMolotov()->GetThrows(), S->TomahawkThrows, GetTomahawk()->GetThrows()),
			S->Drone.IsValid() && GetMolotov()->GetThrows() == S->MolotovThrows && GetTomahawk()->GetThrows() == S->TomahawkThrows
			&& !GetMolotov()->FindAnyTarget().IsSet() && GetTomahawk()->FindAnyTargets(1).Num() == 0);
		RemoveAllEnemies(GetPIEWorld());
		RestoreWorldSpeed();
	});
	EndPIE();
	return true;
}

// ---------------------------------------------------------------------------------------------------------------------
// Prompt 66b: a run starts with the pistol only. Four checks: a new run has the pistol in slot 1 and nothing in slot 2; the
// swap input does nothing; giving the rifle fills slot 2 and swapping then works; the next new run (hub -> Start Run) starts
// with the pistol only again.
namespace GSPistolStartTests
{
	using namespace GSTests;

	const UGSWeaponData* Pistol() { return UGSDebugLibrary::FindWeaponData(TEXT("DA_Pistol")); }
	const UGSWeaponData* Rifle() { return UGSDebugLibrary::FindWeaponData(TEXT("DA_Rifle")); }

	UGSWeaponComponent* Weapons()
	{
		AGSCharacter* Player = GetPlayer();
		return Player ? Player->GetWeaponComponent() : nullptr;
	}

	/** The pistol in slot 1, equipped, and nothing in slot 2. */
	bool HasPistolOnly()
	{
		const UGSWeaponComponent* W = Weapons();
		return W && W->GetNumWeapons() == 1 && W->GetWeaponDataAt(0) == Pistol() && W->GetWeaponDataAt(1) == nullptr
			&& W->GetCurrentWeaponData() == Pistol();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSWeaponsPistolStartTest, "BanditBaller.Weapons.PistolStart", GSTests::TestFlags)
bool FGSWeaponsPistolStartTest::RunTest(const FString& Parameters)
{
	using namespace GSPistolStartTests;
	BeginPIE(this);
	TSharedRef<TWeakObjectPtr<UWorld>> PreviousWorld = MakeShared<TWeakObjectPtr<UWorld>>();

	Step([this, PreviousWorld]()
	{
		GetGameMode()->SetRoundTimerPaused(true);
		UGSDebugLibrary::SetGodMode(GetPC(), true);
		if (!TestNotNull(TEXT("DA_Pistol and DA_Rifle exist"), Pistol()) || !TestNotNull(TEXT("DA_Rifle exists"), Rifle()))
		{
			return;
		}
		// 1) A new run: the pistol in slot 1 and nothing in slot 2.
		TestTrue(TEXT("1) a new run has the pistol in slot 1 (equipped) and nothing in slot 2"), HasPistolOnly());
		TestEqual(TEXT("HUD: the pistol"), GetHUD() ? GetHUD()->GetAmmoText() : FString(), FString::Printf(TEXT("%d / %d"), Pistol()->MagazineSize, Pistol()->MagazineSize));

		// 2) The swap input does nothing.
		TapInput(GSGameplayTags::Ability_SwapWeapon);
		TestTrue(TEXT("2) the swap input does nothing with one gun"), HasPistolOnly() && Weapons()->GetCurrentIndex() == 0);

		// 3) gs.GiveWeapon Rifle fills slot 2; swapping then works both ways.
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("GiveWeapon"), { TEXT("Rifle") });
		UGSWeaponComponent* W = Weapons();
		const bool bFilled = W->GetNumWeapons() == 2 && W->GetWeaponDataAt(0) == Pistol() && W->GetWeaponDataAt(1) == Rifle();
		const UGSWeaponData* AfterGive = W->GetCurrentWeaponData();
		TapInput(GSGameplayTags::Ability_SwapWeapon);
		const UGSWeaponData* AfterSwap = W->GetCurrentWeaponData();
		TapInput(GSGameplayTags::Ability_SwapWeapon);
		const UGSWeaponData* AfterSecondSwap = W->GetCurrentWeaponData();
		TestTrue(TEXT("3) gs.GiveWeapon Rifle fills slot 2 (and equips it), and the swap input then changes guns both ways"),
			bFilled && AfterGive == Rifle() && AfterSwap == Pistol() && AfterSecondSwap == Rifle());

		// 4) The next new run: to the hub and through Start Run.
		*PreviousWorld = GetPIEWorld();
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("MarketTeleport"), {});
	});
	WaitForMapTravel(this, PreviousWorld, HubMap);
	WaitUntil(this, TEXT("the player in the hub"), []() { return Weapons() && Weapons()->GetNumWeapons() > 0; });
	Step([this, PreviousWorld]()
	{
		AddInfo(FString::Printf(TEXT("Hub: %d gun(s), %s"), Weapons()->GetNumWeapons(), *GetNameSafe(Weapons()->GetCurrentWeaponData())));
		TestTrue(TEXT("The hub: the pistol only"), HasPistolOnly());
		*PreviousWorld = GetPIEWorld();
		UGSDebugLibrary::ExecuteDebugCommand(GetPC(), TEXT("MarketReturn"), {});
	});
	WaitForMapTravel(this, PreviousWorld, TownMap);
	WaitUntil(this, TEXT("the player in the new run"), []() { return Weapons() && Weapons()->GetNumWeapons() > 0; });
	Step([this]()
	{
		UGSDebugLibrary::SetGodMode(GetPC(), true);
		TestTrue(TEXT("4) the next new run starts with the pistol only again"), HasPistolOnly());
	});
	EndPIE();
	return true;
}
#endif // WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
