// BanditBaller

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GSUpgradeData.h"
#include "GSBookieWidget.generated.h"

class AGSBookie;
class AGSPlayerState;
class UBorder;
class UButton;
class UGSBookieBetComponent;
class UImage;
class UProgressBar;
class UTextBlock;
class UWidget;

/**
 * Prompt 86: the bookie's prompt and screen, and the running bet's HUD tracker and result pop-up (AGSPlayerController adds
 * it at start, beside the other casino widgets). Its layout is built in C++ like UGSSlotMachineWidget's.
 *
 * - Prompt: while a bookie is the nearest usable thing in reach (UGSUseSubsystem), "[E] Talk to the bookie".
 * - Screen: AGSPlayerController::UseBookie opens it after AGSGameMode::OpenBookie (which pauses the game): the bookie, run
 *   cash and his three offers side by side (the bet and its stake, the item's icon, name and rarity, the challenge). An offer
 *   the player can't afford is greyed out; while a bet runs anywhere he says so and offers nothing. Taking a bet (a button,
 *   1 / 2 / 3) pays it and closes the screen (the game unpauses). E or Esc leaves.
 * - Tracker: while the owner's bet runs, a panel at the top right: the challenge, its progress and the time left.
 * - Pop-up: when a bet ends, "BET WON" with the item or "BET LOST" with the stake, for ResultPopupTime (real time).
 * TODO(co-op): reads the local player's bet; calls the bookie and the GameMode directly.
 */
UCLASS()
class BANDITBALLER_API UGSBookieWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual bool Initialize() override;

	/** Show the screen for the bookie the owning player has open (AGSPlayerState::GetActiveBookie). */
	bool OpenScreen();
	/** Close the screen and the bookie (AGSGameMode::CloseBookie). */
	void CloseScreen();
	/** Take Tier's bet (button / key path): pays and closes the screen. False while closed, locked or refused. */
	bool TryTake(int32 Tier);
	/** Keyboard / gamepad handling (NativeOnKeyDown; public for tests). True if the key was consumed. */
	bool HandleBookieKey(const FKey& Key);

	// --- Shown state (tests, PIE checks) ---
	bool IsScreenOpen() const { return bScreenOpen; }
	bool IsPromptShown() const { return bPromptShown; }
	bool IsTrackerShown() const { return bTrackerShown; }
	bool IsPopupShown() const { return PopupUntil > 0.0; }
	FText GetPopupText() const;
	FText GetTrackerText() const;
	bool IsOfferEnabled(int32 Tier) const;

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

	UPROPERTY(EditDefaultsOnly, Category = "Bookie", meta = (ClampMin = "0", Units = "s"))
	float InputLockDuration = 0.25f;

	UPROPERTY(EditDefaultsOnly, Category = "Bookie|Input")
	TArray<FKey> TakeKeys = { EKeys::One, EKeys::Two, EKeys::Three };

	UPROPERTY(EditDefaultsOnly, Category = "Bookie|Input")
	TArray<FKey> TakeKeysAlt = { EKeys::NumPadOne, EKeys::NumPadTwo, EKeys::NumPadThree };

	UPROPERTY(EditDefaultsOnly, Category = "Bookie|Input")
	TArray<FKey> TakeKeysGamepad = { EKeys::Gamepad_DPad_Left, EKeys::Gamepad_DPad_Down, EKeys::Gamepad_DPad_Right };

	UPROPERTY(EditDefaultsOnly, Category = "Bookie|Input")
	TArray<FKey> CloseKeys = { EKeys::E, EKeys::Escape, EKeys::Gamepad_FaceButton_Right, EKeys::Gamepad_DPad_Up };

	UPROPERTY(EditDefaultsOnly, Category = "Bookie")
	TMap<EGSUpgradeRarity, FLinearColor> RarityColors = {
		{ EGSUpgradeRarity::Common, FLinearColor(0.75f, 0.75f, 0.78f) },
		{ EGSUpgradeRarity::Rare, FLinearColor(0.25f, 0.55f, 1.f) },
		{ EGSUpgradeRarity::Epic, FLinearColor(0.72f, 0.35f, 1.f) },
		{ EGSUpgradeRarity::Legendary, FLinearColor(1.f, 0.75f, 0.1f) } };

private:
	void BuildTree();
	void Refresh();
	void RefreshTracker();
	void HideScreen();
	void ShowPopup(const FString& Text, const FLinearColor& Color);
	AGSPlayerState* GetGSPlayerState() const;
	AGSBookie* GetBookie() const;
	UGSBookieBetComponent* GetBets() const;
	double GetRealTime() const;

	UFUNCTION()
	void HandleTake0Clicked();
	UFUNCTION()
	void HandleTake1Clicked();
	UFUNCTION()
	void HandleTake2Clicked();

	UPROPERTY(Transient)
	TObjectPtr<UWidget> PromptRoot;
	UPROPERTY(Transient)
	TObjectPtr<UWidget> ScreenRoot;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TitleText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> RunCashText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> NoticeText;
	UPROPERTY(Transient)
	TObjectPtr<UWidget> OffersRow;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UButton>> OfferButtons;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> OfferStakeTexts;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UImage>> OfferIcons;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> OfferItemTexts;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> OfferChallengeTexts;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> OfferDescriptionTexts;

	UPROPERTY(Transient)
	TObjectPtr<UWidget> TrackerRoot;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TrackerTitle;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TrackerDescription;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TrackerProgress;
	UPROPERTY(Transient)
	TObjectPtr<UProgressBar> TrackerBar;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TrackerTime;

	UPROPERTY(Transient)
	TObjectPtr<UWidget> PopupRoot;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> PopupText;

	bool bScreenOpen = false;
	bool bPromptShown = false;
	bool bTrackerShown = false;
	double InputUnlockTime = 0.0;
	double PopupUntil = 0.0;
	/** The bet component's ended-bet count last seen (a new end shows the pop-up). */
	int32 SeenBetsEnded = 0;
};
