// BanditBaller

#pragma once

#include "CoreMinimal.h"
#include "BanditBallerPlayerController.h"
#include "Engine/NetSerialization.h"
#include "GSPlayerController.generated.h"

class UGameplayEffect;
class UGSHUDWidget;
class UGSUpgradeChoiceWidget;
class UGSRunSummaryWidget;
class UGSSlotMachineWidget;
class UGSBlackjackWidget;
class AGSSlotMachine;
class AGSBlackjackTable;
class AGSBookie;
class UGSBookieWidget;
class AGSPokerCard;
class AGSPokerHandIn;
class UGSPokerWidget;
class AGSRouletteWheel;
class UGSRouletteWidget;
class UUserWidget;
class FGSAutoPlay;

/**
 * Game player controller. Inherits input-mapping setup from the template controller,
 * owns the HUD, the summaries and the choice screen for the local player, and relays hit feedback.
 */
UCLASS()
class BANDITBALLER_API AGSPlayerController : public ABanditBallerPlayerController
{
	GENERATED_BODY()

public:
	/** Server -> owning client: the player died; show the run summary (WBP_RunSummary) with UI input and the cursor. */
	UFUNCTION(Client, Reliable)
	void ClientShowRunSummary(TSubclassOf<UGSRunSummaryWidget> WidgetClass);

	/** Run summary -> server: leave the run for the hub (only honored while dead; AGSGameMode::RequestReturnToHub). */
	UFUNCTION(Server, Reliable)
	void ServerRequestReturnToHub();

	/** Server -> attacker's client: damage number + hit marker for damage this player dealt. */
	UFUNCTION(Client, Unreliable)
	void ClientNotifyDamageDealt(FVector_NetQuantize WorldLocation, float Damage, uint8 CritLevel, bool bKilled);

	/** Server -> collector's client: floating "+$N" where a cash pickup was collected. */
	UFUNCTION(Client, Unreliable)
	void ClientNotifyCashCollected(FVector_NetQuantize WorldLocation, int32 Amount);

	/** An XP orb was collected at WorldLocation: the next "+N XP" popup appears there (local HUD). */
	void NotifyXPCollected(const FVector& WorldLocation);

	/** Prompt 61g: damage on a light cop (UGSCrowdSubsystem::DamageCop): its number (crowd pool) and, for a single hit, the hit marker. Local, not an RPC (TODO(co-op)). */
	void NotifyCrowdDamage(const FVector& WorldLocation, float Damage, uint8 CritLevel, bool bKilled, bool bHitMarker);

	/** Prompt 62: a riot shield stopped Damage from this player at WorldLocation: a grey number. Local, not an RPC (TODO(co-op)). */
	void NotifyShieldHit(const FVector& WorldLocation, float Damage);

	/** A health orb healed Healed at WorldLocation: green "+N" popup there (local HUD, not an RPC; TODO(co-op)). */
	void NotifyHealthCollected(const FVector& WorldLocation, float Healed);

	/** Debug (gs.Damage.Self): apply DebugDamageEffect to our own ASC on the server. */
	UFUNCTION(Server, Reliable)
	void ServerDebugDamageSelf(float Amount);

	UGSHUDWidget* GetGSHUD() const;

	/** The level-up choice screen (local player; created at BeginPlay, shows itself when an offer opens). */
	UGSUpgradeChoiceWidget* GetUpgradeChoiceWidget() const { return UpgradeChoiceWidget; }

	/** Prompt 79: the slot machine prompt and screen (local player; created at BeginPlay). */
	UGSSlotMachineWidget* GetSlotMachineWidget() const { return SlotMachineWidget; }

	/** Prompt 85: the blackjack prompt and screen (local player; created at BeginPlay). */
	UGSBlackjackWidget* GetBlackjackWidget() const { return BlackjackWidget; }

	/** Prompt 86: the bookie prompt, screen, bet tracker and result pop-up (local player; created at BeginPlay). */
	UGSBookieWidget* GetBookieWidget() const { return BookieWidget; }

	/** Prompt 87: the poker prompts, the HUD hand and the swap and hand-in screens (local player; created at BeginPlay). */
	UGSPokerWidget* GetPokerWidget() const { return PokerWidget; }

	/** Prompt 88: the roulette prompt, spin tracker and result pop-up (local player; created at BeginPlay). */
	UGSRouletteWidget* GetRouletteWidget() const { return RouletteWidget; }

	/**
	 * The Use input (E, gamepad D-pad up; Prompt 85): use the nearest usable thing in reach (UGSUseSubsystem::FindUsable: a
	 * slot machine or a blackjack table). False if none is in reach or it was refused.
	 */
	bool TryUse();

	/**
	 * Prompt 79 (85: called by TryUse through IGSUsable): open Machine (AGSGameMode::OpenSlotMachine pauses the game) and show
	 * its screen. False if refused. TODO(co-op): calls the GameMode directly.
	 */
	bool UseSlotMachine(AGSSlotMachine* Machine);

	/** Prompt 85: open Table (AGSGameMode::OpenBlackjackTable pauses the game) and show its screen. False if refused. TODO(co-op). */
	bool UseBlackjackTable(AGSBlackjackTable* Table);

	/** Prompt 86: open Bookie (AGSGameMode::OpenBookie pauses the game) and show his screen. False if refused. TODO(co-op). */
	bool UseBookie(AGSBookie* Bookie);

	/** Prompt 87: take Card into the hand, or with a full hand open the swap screen for it (paused). False if refused. TODO(co-op). */
	bool UsePokerCard(AGSPokerCard* Card);

	/** Prompt 87: with a full hand, open the hand-in screen at Place (paused). False if refused. TODO(co-op). */
	bool UsePokerHandIn(AGSPokerHandIn* Place);

	/** Prompt 88: start a spin at Wheel (AGSGameMode::StartRouletteSpin; the game doesn't pause). False if refused. TODO(co-op). */
	bool UseRouletteWheel(AGSRouletteWheel* Wheel);

	/** The run summary after death (local player; null until ClientShowRunSummary). */
	UGSRunSummaryWidget* GetRunSummaryWidget() const { return RunSummaryWidget; }

	/** Debug: press + release the Fire input once (goes through the ASC like the real button). */
	UFUNCTION(Exec)
	void GSFire();

	/** Debug: press + release any ability input tag once, e.g. "GSPress Ability.Dash". */
	UFUNCTION(Exec)
	void GSPress(const FString& InputTagName);

	/** Debug: point the camera at a world location. */
	UFUNCTION(Exec)
	void GSAimAt(float X, float Y, float Z);

	/** Debug: tap the jump input once (Jump, then StopJumping on the next tick), e.g. to try air jumps from the console. */
	UFUNCTION(Exec)
	void GSJump();

	/** Debug: aim down sights on (1) or off (0), as holding / releasing the aim input does. */
	UFUNCTION(Exec)
	void GSAim(int32 bOn);

	/** Debug: swap the camera to the other shoulder, as the shoulder-swap input does. */
	UFUNCTION(Exec)
	void GSSwapShoulder();

	/** Debug: hold the move input toward where the camera faces for Seconds (game time), e.g. "GSRun 2" then
	 *  "GSPress Ability.Slide" to slide from a full run. MCP can't hold a key, so runs and slides come from here. */
	UFUNCTION(Exec)
	void GSRun(float Seconds);

	/** Debug console commands (gs.Spawn, gs.God, ...) from a client run on the server through this. */
	UFUNCTION(Server, Reliable)
	void ServerExecDebugCommand(const FString& Command, const TArray<FString>& Args);

	TSubclassOf<UGameplayEffect> GetDebugDamageEffect() const { return DebugDamageEffect; }

	/** Server: gs.God state for this player (adds/removes one State.Invulnerable count). */
	bool IsDebugGodMode() const { return bDebugGodMode; }

	/** Prompt 89: the automatic player while gs.Debug.AutoPlay is on (null otherwise). */
	const FGSAutoPlay* GetAutoPlay() const { return AutoPlay.Get(); }
	void SetDebugGodMode(bool bEnabled) { bDebugGodMode = bEnabled; }

protected:
	virtual void BeginPlay() override;
	/** Prompt 61i: gs.Debug.AutoFire (measuring aid) presses fire every frame. */
	virtual void PlayerTick(float DeltaTime) override;

	/** HUD widget added to the local player's screen (WBP_HUD). */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UUserWidget> HUDWidgetClass;

	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> HUDWidget;

	UPROPERTY(Transient)
	TObjectPtr<UGSRunSummaryWidget> RunSummaryWidget;

	/** Level-up upgrade choice screen (WBP_UpgradeChoice), above the HUD. */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UGSUpgradeChoiceWidget> UpgradeChoiceWidgetClass;

	UPROPERTY(Transient)
	TObjectPtr<UGSUpgradeChoiceWidget> UpgradeChoiceWidget;

	/** Prompt 79: the slot machine prompt and screen (UGSSlotMachineWidget builds its own layout; a WBP child may restyle it). */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UGSSlotMachineWidget> SlotMachineWidgetClass;

	UPROPERTY(Transient)
	TObjectPtr<UGSSlotMachineWidget> SlotMachineWidget;

	/** Prompt 85: the blackjack prompt and screen (UGSBlackjackWidget builds its own layout; a WBP child may restyle it). */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UGSBlackjackWidget> BlackjackWidgetClass;

	UPROPERTY(Transient)
	TObjectPtr<UGSBlackjackWidget> BlackjackWidget;

	/** Prompt 86: the bookie widget (UGSBookieWidget builds its own layout; a WBP child may restyle it). */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UGSBookieWidget> BookieWidgetClass;

	UPROPERTY(Transient)
	TObjectPtr<UGSBookieWidget> BookieWidget;

	/** Prompt 87: the poker widget (UGSPokerWidget builds its own layout). */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UGSPokerWidget> PokerWidgetClass;

	UPROPERTY(Transient)
	TObjectPtr<UGSPokerWidget> PokerWidget;

	/** Prompt 88: the roulette widget (UGSRouletteWidget builds its own layout). */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UGSRouletteWidget> RouletteWidgetClass;

	UPROPERTY(Transient)
	TObjectPtr<UGSRouletteWidget> RouletteWidget;

	/** Damage GE used by gs.Damage.Self and gs.KillAll (GE_Damage, SetByCaller Data.Damage). */
	UPROPERTY(EditDefaultsOnly, Category = "Debug")
	TSubclassOf<UGameplayEffect> DebugDamageEffect;

	bool bDebugGodMode = false;

	/** Prompt 89: gs.Debug.AutoPlay (made when it turns on, dropped when it turns off). */
	TSharedPtr<FGSAutoPlay> AutoPlay;
};
