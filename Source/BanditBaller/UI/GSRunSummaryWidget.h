// BanditBaller

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GSRunSummaryWidget.generated.h"

class AGSGameState;
class UButton;
class UGSProfileSubsystem;
class UGSRunStats;
class UGSUpgradeComponent;
class UGSUpgradeIconWidget;
class UPanelWidget;
class UTextBlock;

/**
 * Run summary after death (WBP_RunSummary derives from this; AGSPlayerController::ClientShowRunSummary adds it when the
 * player dies and the run is in GameOver). Replaces the old "YOU DIED" screen.
 *
 * Shows the run's stats (UGSRunStats: rounds cleared, level reached, kills, best combo, cash earned, run time), the
 * upgrades picked this run with their stacks (the owning player's UGSUpgradeComponent, one UpgradeIconWidgetClass
 * icon each), the total cash (UGSProfileSubsystem) and the run seed (AGSGameState). It only reads them, refreshing on
 * UGSRunStats::OnStatsChanged and the profile's OnCashChanged.
 *
 * One action, "Return to Market": the ReturnButton, or ReturnKeys (R, gamepad Start / Y). It is ignored for
 * InputLockDuration after the screen appears (so a held reload key can't skip it) and for key repeats. It fades the
 * screen out and asks the server to go back to the hub (AGSPlayerController::ServerRequestReturnToHub ->
 * AGSGameMode::RequestReturnToHub, which fades the camera and opens the hub map).
 * TODO(co-op): reads server-side upgrades / best combo (not replicated yet) and this machine's profile.
 */
UCLASS(Abstract)
class BANDITBALLER_API UGSRunSummaryWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** "Return to Market" (button / key path). False while locked or once requested. */
	bool TryReturnToHub();

	/** Keyboard / gamepad handling (NativeOnKeyDown; public for tests). True if the key was consumed. */
	bool HandleReturnKey(const FKey& Key, bool bIsRepeat = false);

	// --- Shown state (tests) ---
	bool IsInputLocked() const;
	bool IsReturnRequested() const { return bReturnRequested; }
	/** Current opacity of the whole screen (fades in, then out after Return to Market). */
	float GetScreenOpacity() const;
	FText GetRoundsClearedText() const;
	FText GetLevelReachedText() const;
	FText GetKillsText() const;
	FText GetBestComboText() const;
	FText GetCashEarnedText() const;
	/** Prompt 77: run cash spent (slot machines) and the run cash banked when the run ended. */
	FText GetCashSpentText() const;
	FText GetCashBankedText() const;
	FText GetTotalCashText() const;
	FText GetRunTimeText() const;
	FText GetSeedText() const;
	/** "Damage x2, Extra Jump x1" in pick order, or "None" (weapons are listed apart). */
	FText GetUpgradesText() const;
	/** "Floating Gun, Razor Cards" in the order they were picked, or "None". */
	FText GetWeaponsText() const;
	/** Prompt 79: "6 spins, $2,400 bet, $560 won" or "None". */
	FText GetSlotsText() const;
	/** Prompt 85: "4 deals, $1,150 staked, $300 won, 3 items", or "None". */
	FText GetBlackjackText() const;
	/** Prompt 86: "3 bets, 2 won, $950 staked", or "None". */
	FText GetBookieText() const;
	/** Prompt 87: "2 hands, best: Flush", or "None". */
	FText GetPokerText() const;
	/** Prompt 88: "2 spins, $2,200 staked, 3 items", or "None". */
	FText GetRouletteText() const;
	/** Prompt 79: the items held at the run's end, "Dash x3, Leech x1" (whole units: the total, else the grants), or "None". */
	FText GetItemsText() const;
	int32 GetUpgradeIconCount() const { return UpgradeIcons.Num(); }
	UGSUpgradeIconWidget* GetUpgradeIcon(int32 Index) const { return UpgradeIcons.IsValidIndex(Index) ? UpgradeIcons[Index] : nullptr; }

	/** "4:07" (or "1:02:03" from an hour). */
	static FText FormatRunTime(float Seconds);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

	/** Everything that shows (dim + panel); faded in and out as a whole. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> ScreenRoot;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RoundsClearedValue;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> LevelReachedValue;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> KillsValue;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> BestComboValue;

	/** "$540": cash earned this run (pickups + round-clear bonuses). */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> CashEarnedValue;

	/** Prompt 77: "$0": run cash spent this run. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> CashSpentValue;

	/** Prompt 77: "$540": the run cash left, banked when the run ended. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> CashBankedValue;

	/** "$1,880": the banked cash (the profile), with this run's added. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TotalCashValue;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RunTimeValue;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SeedValue;

	/** Upgrade icons are created into this panel (a WrapBox or HorizontalBox). */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UPanelWidget> UpgradesBox;

	/** "None", shown instead of the icons when no upgrade was picked. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> NoUpgradesText;

	/** The weapons held ("Floating Gun", or "None"). */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> WeaponsValue;

	/** Prompt 79: the slot machines this run (GetSlotsText). */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SlotsValue;

	/** Prompt 85: the blackjack tables this run (GetBlackjackText). */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> BlackjackValue;

	/** Prompt 86: the bookie bets this run (GetBookieText). */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> BookieValue;

	/** Prompt 87: the poker hands this run (GetPokerText). */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> PokerValue;

	/** Prompt 88: the roulette spins this run (GetRouletteText). */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RouletteValue;

	/** Prompt 79: the items held at the end (GetItemsText). */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ItemsValue;

	/** "Return to Market" (non-focusable; keys are handled here). */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> ReturnButton;

	/** One icon per picked upgrade (WBP_UpgradeIcon). */
	UPROPERTY(EditDefaultsOnly, Category = "Run Summary")
	TSubclassOf<UGSUpgradeIconWidget> UpgradeIconWidgetClass;

	/** Space after each upgrade icon in UpgradesBox. */
	UPROPERTY(EditDefaultsOnly, Category = "Run Summary", meta = (ClampMin = "0"))
	float UpgradeIconSpacing = 8.f;

	/** Keys that press "Return to Market" (the old death screen's restart keys). */
	UPROPERTY(EditDefaultsOnly, Category = "Run Summary|Input")
	TArray<FKey> ReturnKeys = { EKeys::R, EKeys::Gamepad_Special_Right, EKeys::Gamepad_FaceButton_Top };

	/** Real seconds after the screen appears before the button and keys work (R is also reload). */
	UPROPERTY(EditDefaultsOnly, Category = "Run Summary|Input", meta = (ClampMin = "0", Units = "s"))
	float InputLockDuration = 1.f;

	/** Real seconds the screen takes to fade in. */
	UPROPERTY(EditDefaultsOnly, Category = "Run Summary", meta = (ClampMin = "0", Units = "s"))
	float FadeInTime = 0.4f;

	/** Real seconds the screen takes to fade out after Return to Market (match AGSGameMode::ReturnToHubFadeTime). */
	UPROPERTY(EditDefaultsOnly, Category = "Run Summary", meta = (ClampMin = "0", Units = "s"))
	float FadeOutTime = 0.5f;

private:
	bool TryBind();
	void Unbind();
	void Refresh();
	void RefreshUpgrades();
	double GetRealTime() const;

	UFUNCTION()
	void HandleStatsChanged();

	UFUNCTION()
	void HandleCashChanged(int32 NewCash, int32 Delta);

	UFUNCTION()
	void HandleReturnClicked();

	const UGSUpgradeComponent* GetUpgrades() const;

	TWeakObjectPtr<AGSGameState> BoundGameState;
	TWeakObjectPtr<UGSRunStats> BoundStats;
	TWeakObjectPtr<UGSProfileSubsystem> BoundProfile;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UGSUpgradeIconWidget>> UpgradeIcons;

	double InputUnlockTime = 0.0;
	float FadeInElapsed = 0.f;
	float FadeOutElapsed = 0.f;
	bool bReturnRequested = false;
};
