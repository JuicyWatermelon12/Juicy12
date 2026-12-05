// BanditBaller

#include "GSPlayerController.h"
#include "GSAutoPlay.h"
#include "AbilitySystemComponent.h"
#include "BanditBaller.h"
#include "Blueprint/UserWidget.h"
#include "Engine/Engine.h"
#include "GameFramework/Character.h"
#include "GameplayEffect.h"
#include "TimerManager.h"
#include "GSAbilitySystemComponent.h"
#include "GSCharacter.h"
#include "GSDebugLibrary.h"
#include "GSGameMode.h"
#include "GSCrowdSettings.h"
#include "GSGameplayTags.h"
#include "GSHUDWidget.h"
#include "GSUpgradeChoiceWidget.h"
#include "GSRunSummaryWidget.h"
#include "GSSlotMachine.h"
#include "GSSlotMachineWidget.h"
#include "GSBlackjackTable.h"
#include "GSBlackjackWidget.h"
#include "GSBookie.h"
#include "GSBookieWidget.h"
#include "GSPokerCard.h"
#include "GSPokerHandComponent.h"
#include "GSPokerHandIn.h"
#include "GSPokerSettings.h"
#include "GSPokerWidget.h"
#include "GSRouletteWheel.h"
#include "GSRouletteWidget.h"
#include "GSUsable.h"
#include "GSPlayerState.h"
#include "HAL/IConsoleManager.h"

#if !UE_BUILD_SHIPPING
namespace
{
	/** The world we should act on: the given one if it is a game world, else the first PIE/game world. */
	UWorld* FindGameWorld(UWorld* World)
	{
		if (World && World->IsGameWorld())
		{
			return World;
		}

		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			if (Context.World() && Context.World()->IsGameWorld())
			{
				return Context.World();
			}
		}
		return nullptr;
	}

	void DamageSelfCommand(const TArray<FString>& Args, UWorld* World)
	{
		const float Amount = Args.Num() > 0 ? FCString::Atof(*Args[0]) : 10.f;
		UWorld* GameWorld = FindGameWorld(World);
		AGSPlayerController* PC = GameWorld ? Cast<AGSPlayerController>(GameWorld->GetFirstPlayerController()) : nullptr;
		if (!PC)
		{
			UE_LOG(LogBanditBaller, Warning, TEXT("gs.Damage.Self: no local AGSPlayerController (is the game running?)"));
			return;
		}
		PC->ServerDebugDamageSelf(Amount);
	}

	FAutoConsoleCommandWithWorldAndArgs GSDamageSelfCommand(
		TEXT("gs.Damage.Self"),
		TEXT("Apply <amount> damage to the local player through GAS (GE_Damage). Usage: gs.Damage.Self 25"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&DamageSelfCommand),
		ECVF_Cheat);
}
#endif

void AGSPlayerController::BeginPlay()
{
	Super::BeginPlay();

	// The run summary switches to UI-only input with the cursor, which makes the game viewport ignore input. The
	// viewport survives the map travel to the hub, so without this the player there can't move.
	if (IsLocalPlayerController())
	{
		SetInputMode(FInputModeGameOnly());
		SetShowMouseCursor(false);
	}

	if (IsLocalPlayerController() && HUDWidgetClass)
	{
		HUDWidget = CreateWidget<UUserWidget>(this, HUDWidgetClass);
		if (HUDWidget)
		{
			HUDWidget->AddToPlayerScreen(0);
		}
	}

	if (IsLocalPlayerController() && UpgradeChoiceWidgetClass)
	{
		UpgradeChoiceWidget = CreateWidget<UGSUpgradeChoiceWidget>(this, UpgradeChoiceWidgetClass);
		if (UpgradeChoiceWidget)
		{
			UpgradeChoiceWidget->AddToPlayerScreen(10); // above the HUD, below the run summary
		}
	}

	// Prompt 79: the slot machine prompt and screen (between the HUD and the choice screen). Its layout is built in C++.
	if (IsLocalPlayerController())
	{
		SlotMachineWidget = CreateWidget<UGSSlotMachineWidget>(this, SlotMachineWidgetClass ? SlotMachineWidgetClass.Get() : UGSSlotMachineWidget::StaticClass());
		if (SlotMachineWidget)
		{
			SlotMachineWidget->AddToPlayerScreen(5);
		}
		// Prompt 85: the blackjack prompt and screen, beside it (only one casino screen is ever open).
		BlackjackWidget = CreateWidget<UGSBlackjackWidget>(this, BlackjackWidgetClass ? BlackjackWidgetClass.Get() : UGSBlackjackWidget::StaticClass());
		if (BlackjackWidget)
		{
			BlackjackWidget->AddToPlayerScreen(5);
		}
		// Prompt 86: the bookie's prompt and screen, and the running bet's HUD tracker and pop-up.
		BookieWidget = CreateWidget<UGSBookieWidget>(this, BookieWidgetClass ? BookieWidgetClass.Get() : UGSBookieWidget::StaticClass());
		if (BookieWidget)
		{
			BookieWidget->AddToPlayerScreen(5);
		}
		// Prompt 87: the poker prompts, the HUD hand and the swap and hand-in screens.
		PokerWidget = CreateWidget<UGSPokerWidget>(this, PokerWidgetClass ? PokerWidgetClass.Get() : UGSPokerWidget::StaticClass());
		if (PokerWidget)
		{
			PokerWidget->AddToPlayerScreen(5);
		}
		// Prompt 88: the roulette prompt, spin tracker and result pop-up.
		RouletteWidget = CreateWidget<UGSRouletteWidget>(this, RouletteWidgetClass ? RouletteWidgetClass.Get() : UGSRouletteWidget::StaticClass());
		if (RouletteWidget)
		{
			RouletteWidget->AddToPlayerScreen(5);
		}
	}
}

UGSHUDWidget* AGSPlayerController::GetGSHUD() const
{
	return Cast<UGSHUDWidget>(HUDWidget);
}

void AGSPlayerController::ClientShowRunSummary_Implementation(TSubclassOf<UGSRunSummaryWidget> WidgetClass)
{
	if (!WidgetClass || RunSummaryWidget)
	{
		return;
	}

	RunSummaryWidget = CreateWidget<UGSRunSummaryWidget>(this, WidgetClass);
	if (!RunSummaryWidget)
	{
		return;
	}

	RunSummaryWidget->AddToPlayerScreen(100); // above everything else

	// Release held buttons (fire, aim), then UI-only input with the cursor so the summary gets its button and keys.
	FlushPressedKeys();
	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(RunSummaryWidget->TakeWidget());
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::LockAlways);
	SetInputMode(InputMode);
	SetShowMouseCursor(true);
}

void AGSPlayerController::ServerRequestReturnToHub_Implementation()
{
	if (AGSGameMode* GameMode = GetWorld()->GetAuthGameMode<AGSGameMode>())
	{
		GameMode->RequestReturnToHub(this);
	}
}

void AGSPlayerController::ClientNotifyDamageDealt_Implementation(FVector_NetQuantize WorldLocation, float Damage, uint8 CritLevel, bool bKilled)
{
	if (UGSHUDWidget* HUD = GetGSHUD())
	{
		HUD->AddDamageNumber(WorldLocation, Damage, CritLevel);
		HUD->ShowHitMarker(bKilled); // kills give no XP themselves (it comes from the dropped orb)
	}
}

void AGSPlayerController::NotifyCrowdDamage(const FVector& WorldLocation, float Damage, uint8 CritLevel, bool bKilled, bool bHitMarker)
{
	// TODO(co-op): local HUD only (no RPC, single-player first).
	if (UGSHUDWidget* HUD = GetGSHUD())
	{
		const AGSGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AGSGameMode>() : nullptr;
		const UGSCrowdSettings* Crowd = GameMode ? GameMode->GetCrowdSettings() : nullptr;
		HUD->AddCrowdDamageNumber(WorldLocation, Damage, CritLevel, Crowd ? Crowd->MaxDamageNumbers : 60);
		if (bHitMarker)
		{
			HUD->ShowHitMarker(bKilled);
		}
	}
}

void AGSPlayerController::NotifyShieldHit(const FVector& WorldLocation, float Damage)
{
	// TODO(co-op): local HUD only (no RPC, single-player first).
	if (UGSHUDWidget* HUD = GetGSHUD())
	{
		HUD->AddShieldDamageNumber(WorldLocation, Damage);
	}
}

void AGSPlayerController::NotifyXPCollected(const FVector& WorldLocation)
{
	// TODO(co-op): local HUD only (no RPC, single-player first); a remote client's popup falls back to above its pawn.
	if (UGSHUDWidget* HUD = GetGSHUD())
	{
		HUD->NotifyXPSource(WorldLocation);
	}
}

void AGSPlayerController::NotifyHealthCollected(const FVector& WorldLocation, float Healed)
{
	// TODO(co-op): local HUD only (no RPC, single-player first).
	if (UGSHUDWidget* HUD = GetGSHUD())
	{
		HUD->AddHealthPopup(WorldLocation, FMath::RoundToInt(Healed));
	}
}

void AGSPlayerController::ClientNotifyCashCollected_Implementation(FVector_NetQuantize WorldLocation, int32 Amount)
{
	if (UGSHUDWidget* HUD = GetGSHUD())
	{
		HUD->AddCashPopup(WorldLocation, Amount);
	}
}

void AGSPlayerController::ServerDebugDamageSelf_Implementation(float Amount)
{
#if !UE_BUILD_SHIPPING
	const AGSPlayerState* PS = GetPlayerState<AGSPlayerState>();
	UAbilitySystemComponent* ASC = PS ? PS->GetAbilitySystemComponent() : nullptr;
	if (!ASC || !DebugDamageEffect || Amount <= 0.f)
	{
		UE_LOG(LogBanditBaller, Warning, TEXT("gs.Damage.Self: missing ASC or DebugDamageEffect on %s"), *GetNameSafe(this));
		return;
	}

	FGameplayEffectSpecHandle Spec = ASC->MakeOutgoingSpec(DebugDamageEffect, 1.f, ASC->MakeEffectContext());
	if (Spec.IsValid())
	{
		Spec.Data->SetSetByCallerMagnitude(GSGameplayTags::Data_Damage, Amount);
		ASC->ApplyGameplayEffectSpecToSelf(*Spec.Data);
		UE_LOG(LogBanditBaller, Log, TEXT("gs.Damage.Self: applied %.1f damage to %s"), Amount, *GetNameSafe(GetPawn()));
	}
#endif
}

void AGSPlayerController::ServerExecDebugCommand_Implementation(const FString& Command, const TArray<FString>& Args)
{
#if !UE_BUILD_SHIPPING
	UGSDebugLibrary::ExecuteDebugCommand(this, Command, Args);
#endif
}

namespace GSPlayerControllerLocal
{
	TAutoConsoleVariable<int32> CVarAutoFire(
		TEXT("gs.Debug.AutoFire"), 0,
		TEXT("Measuring aid (Prompt 61i): 1 = press and release fire every frame (as GSFire). The weapon fires at its own rate, with its reloads, at whatever the crosshair is on."),
		ECVF_Cheat);
}

void AGSPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
#if !UE_BUILD_SHIPPING
	if (GSPlayerControllerLocal::CVarAutoFire.GetValueOnGameThread() != 0 && IsLocalController())
	{
		GSFire();
	}
	// Prompt 89: the automatic player (gs.Debug.AutoPlay), on the server's local player.
	if (GSAutoPlay::IsEnabled() && IsLocalController() && HasAuthority())
	{
		if (!AutoPlay.IsValid())
		{
			AutoPlay = MakeShared<FGSAutoPlay>();
		}
		AutoPlay->Tick(*this, DeltaTime);
	}
	else if (AutoPlay.IsValid())
	{
		AutoPlay.Reset();
	}
#endif
}

void AGSPlayerController::GSFire()
{
#if !UE_BUILD_SHIPPING
	const AGSPlayerState* PS = GetPlayerState<AGSPlayerState>();
	if (UGSAbilitySystemComponent* ASC = PS ? PS->GetGSAbilitySystemComponent() : nullptr)
	{
		ASC->AbilityInputTagPressed(GSGameplayTags::Ability_Fire);
		ASC->AbilityInputTagReleased(GSGameplayTags::Ability_Fire);
	}
#endif
}

void AGSPlayerController::GSPress(const FString& InputTagName)
{
#if !UE_BUILD_SHIPPING
	const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(FName(*InputTagName), false);
	const AGSPlayerState* PS = GetPlayerState<AGSPlayerState>();
	UGSAbilitySystemComponent* ASC = PS ? PS->GetGSAbilitySystemComponent() : nullptr;
	if (!Tag.IsValid() || !ASC)
	{
		UE_LOG(LogBanditBaller, Warning, TEXT("GSPress: unknown tag '%s' or no ASC"), *InputTagName);
		return;
	}

	ASC->AbilityInputTagPressed(Tag);
	ASC->AbilityInputTagReleased(Tag);
#endif
}

void AGSPlayerController::GSJump()
{
#if !UE_BUILD_SHIPPING
	ACharacter* MyCharacter = GetCharacter();
	if (!MyCharacter)
	{
		UE_LOG(LogBanditBaller, Warning, TEXT("GSJump: no character"));
		return;
	}
	MyCharacter->Jump();
	TWeakObjectPtr<ACharacter> WeakCharacter = MyCharacter;
	GetWorldTimerManager().SetTimerForNextTick([WeakCharacter]()
	{
		if (ACharacter* C = WeakCharacter.Get())
		{
			C->StopJumping();
		}
	});
#endif
}

void AGSPlayerController::GSAim(int32 bOn)
{
#if !UE_BUILD_SHIPPING
	if (AGSCharacter* MyCharacter = Cast<AGSCharacter>(GetCharacter()))
	{
		MyCharacter->SetAimingForDebug(bOn != 0);
	}
#endif
}

void AGSPlayerController::GSSwapShoulder()
{
#if !UE_BUILD_SHIPPING
	if (AGSCharacter* MyCharacter = Cast<AGSCharacter>(GetCharacter()))
	{
		MyCharacter->SwapShoulderForDebug();
	}
#endif
}

void AGSPlayerController::GSRun(float Seconds)
{
#if !UE_BUILD_SHIPPING
	ACharacter* MyCharacter = GetCharacter();
	if (!MyCharacter || Seconds <= 0.f)
	{
		return;
	}
	const double EndTime = GetWorld()->GetTimeSeconds() + Seconds;
	TWeakObjectPtr<ACharacter> WeakCharacter = MyCharacter;
	TWeakObjectPtr<AGSPlayerController> WeakThis = this;
	TSharedRef<FTimerHandle> HandleRef = MakeShared<FTimerHandle>();
	GetWorldTimerManager().SetTimer(*HandleRef, FTimerDelegate::CreateLambda([WeakCharacter, WeakThis, EndTime, HandleRef]()
	{
		ACharacter* C = WeakCharacter.Get();
		AGSPlayerController* PC = WeakThis.Get();
		if (!C || !PC || C->GetWorld()->GetTimeSeconds() >= EndTime)
		{
			if (PC)
			{
				PC->GetWorldTimerManager().ClearTimer(*HandleRef);
			}
			return;
		}
		const FRotator Yaw(0.f, PC->GetControlRotation().Yaw, 0.f);
		C->AddMovementInput(Yaw.Vector(), 1.f);
	}), 1.f / 120.f, true);
#endif
}

void AGSPlayerController::GSAimAt(float X, float Y, float Z)
{
#if !UE_BUILD_SHIPPING
	// Solve on the boom (Prompt 61b): from a camera far behind the pivot, aiming from the current camera spot misses
	// once the camera swings round to the new rotation.
	if (const AGSCharacter* MyCharacter = Cast<AGSCharacter>(GetCharacter()))
	{
		SetControlRotation(MyCharacter->GetControlRotationToAim(FVector(X, Y, Z)));
		return;
	}
	FVector ViewLocation;
	FRotator ViewRotation;
	GetPlayerViewPoint(ViewLocation, ViewRotation);
	SetControlRotation((FVector(X, Y, Z) - ViewLocation).Rotation());
#endif
}

bool AGSPlayerController::TryUse()
{
	// Prompt 85: the nearest usable thing in reach. TODO(co-op): a client needs a Server RPC here (M6).
	AActor* Target = UGSUseSubsystem::FindUsableFor(GetPawn());
	IGSUsable* Usable = Cast<IGSUsable>(Target);
	return Usable && Usable->UseBy(this);
}

bool AGSPlayerController::UseSlotMachine(AGSSlotMachine* Machine)
{
	// Prompt 79. TODO(co-op): a client needs a Server RPC here (M6).
	AGSPlayerState* PS = GetPlayerState<AGSPlayerState>();
	AGSGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AGSGameMode>() : nullptr;
	if (!PS || !Machine || !GameMode || !GameMode->OpenSlotMachine(PS, Machine))
	{
		return false;
	}
	if (SlotMachineWidget)
	{
		SlotMachineWidget->OpenScreen();
	}
	return true;
}

bool AGSPlayerController::UseBlackjackTable(AGSBlackjackTable* Table)
{
	AGSPlayerState* PS = GetPlayerState<AGSPlayerState>();
	AGSGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AGSGameMode>() : nullptr;
	if (!PS || !Table || !GameMode || !GameMode->OpenBlackjackTable(PS, Table))
	{
		return false;
	}
	if (BlackjackWidget)
	{
		BlackjackWidget->OpenScreen();
	}
	return true;
}

bool AGSPlayerController::UseBookie(AGSBookie* Bookie)
{
	AGSPlayerState* PS = GetPlayerState<AGSPlayerState>();
	AGSGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AGSGameMode>() : nullptr;
	if (!PS || !Bookie || !GameMode || !GameMode->OpenBookie(PS, Bookie))
	{
		return false;
	}
	if (BookieWidget)
	{
		BookieWidget->OpenScreen();
	}
	return true;
}

bool AGSPlayerController::UsePokerCard(AGSPokerCard* Card)
{
	AGSPlayerState* PS = GetPlayerState<AGSPlayerState>();
	AGSGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AGSGameMode>() : nullptr;
	const UGSPokerSettings* Settings = GameMode ? GameMode->GetPokerSettings() : nullptr;
	const UGSPokerHandComponent* Hand = PS ? PS->GetPokerHandComponent() : nullptr;
	if (!Card || !Settings || !Hand)
	{
		return false;
	}
	if (Hand->GetCards().Num() < Settings->HandSize)
	{
		return GameMode->PickUpPokerCard(PS, Card);
	}
	if (!GameMode->OpenPokerSwap(PS, Card))
	{
		return false;
	}
	if (PokerWidget)
	{
		PokerWidget->OpenScreen();
	}
	return true;
}

bool AGSPlayerController::UsePokerHandIn(AGSPokerHandIn* Place)
{
	AGSPlayerState* PS = GetPlayerState<AGSPlayerState>();
	AGSGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AGSGameMode>() : nullptr;
	if (!PS || !Place || !GameMode || !GameMode->OpenPokerHandIn(PS, Place))
	{
		return false;
	}
	if (PokerWidget)
	{
		PokerWidget->OpenScreen();
	}
	return true;
}

bool AGSPlayerController::UseRouletteWheel(AGSRouletteWheel* Wheel)
{
	// Prompt 88: no screen, no pause; the spin runs in the world. TODO(co-op): a client needs a Server RPC here (M6).
	AGSPlayerState* PS = GetPlayerState<AGSPlayerState>();
	AGSGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AGSGameMode>() : nullptr;
	return PS && Wheel && GameMode && GameMode->StartRouletteSpin(PS, Wheel);
}
