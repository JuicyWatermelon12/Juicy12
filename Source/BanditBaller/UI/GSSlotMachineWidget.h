// BanditBaller

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GSSlotMachine.h"
#include "GSSlotMachineWidget.generated.h"

class UBorder;
class UButton;
class UTextBlock;
class UWidget;

/**
 * Prompt 79: a slot machine's prompt and screen (AGSPlayerController adds it at start, above the HUD, below the choice
 * screen). Its layout is built in C++ (no designer tree needed; a WBP child may restyle it through the defaults below).
 *
 * - Prompt: while the player stands in a machine's use range (and it is the nearest usable thing: UGSUseSubsystem) with the screen closed,
 *   "[E] Play the slot machine" shows at the bottom of the screen.
 * - Screen: AGSPlayerController::UseSlotMachine opens it after AGSGameMode::OpenSlotMachine (which pauses the game). It
 *   shows the machine, the run cash, three reels, the last result and the three bets with their prices and odds (the
 *   player's Luck in the rarity shares). A bet the player can't afford is greyed out. A spin (a bet button or 1 / 2 / 3)
 *   calls AGSGameMode::SpinSlotMachine at once and spins the reels for SpinDuration (real time, the game is paused), then
 *   shows the result. Use (E) or Esc closes it (during a spin the first press stops the reels at the result); it stays open
 *   for as many spins as the player wants.
 * TODO(co-op): calls the GameMode directly (single-player / listen-server host).
 */
UCLASS()
class BANDITBALLER_API UGSSlotMachineWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual bool Initialize() override;

	/** Show the screen for the machine the owning player has open (AGSPlayerState::GetActiveSlotMachine). */
	bool OpenScreen();

	/** Close the screen and the machine (AGSGameMode::CloseSlotMachine). */
	void CloseScreen();

	/** Spin bet BetIndex (button / key path). False while closed, locked, spinning or refused (can't afford it). */
	bool TrySpin(int32 BetIndex);

	/** Stop the reels at the result now. */
	void FinishSpin();

	/** Keyboard / gamepad handling (NativeOnKeyDown; public for tests). True if the key was consumed. */
	bool HandleSlotKey(const FKey& Key);

	// --- Shown state (tests, PIE checks) ---
	bool IsScreenOpen() const { return bScreenOpen; }
	bool IsSpinning() const { return SpinElapsed >= 0.f; }
	bool IsPromptShown() const { return bPromptShown; }
	bool IsBetEnabled(int32 BetIndex) const;
	FText GetBetText(int32 BetIndex) const;
	FText GetOddsText(int32 BetIndex) const;
	FText GetResultText() const;
	FText GetRunCashText() const;
	const FGSSlotResult& GetLastResult() const { return LastResult; }

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

	/** Real seconds input is ignored after the screen opens (so the Use press that opened it can't close it). */
	UPROPERTY(EditDefaultsOnly, Category = "Slot Machine", meta = (ClampMin = "0", Units = "s"))
	float InputLockDuration = 0.25f;

	/** Keys that spin bet 1, 2, 3. */
	UPROPERTY(EditDefaultsOnly, Category = "Slot Machine|Input")
	TArray<FKey> BetKeys = { EKeys::One, EKeys::Two, EKeys::Three };

	UPROPERTY(EditDefaultsOnly, Category = "Slot Machine|Input")
	TArray<FKey> BetKeysAlt = { EKeys::NumPadOne, EKeys::NumPadTwo, EKeys::NumPadThree };

	/** Keys that close the screen (the Use keys E and gamepad D-pad up, Esc, gamepad B). */
	UPROPERTY(EditDefaultsOnly, Category = "Slot Machine|Input")
	TArray<FKey> CloseKeys = { EKeys::E, EKeys::Escape, EKeys::Gamepad_FaceButton_Right, EKeys::Gamepad_DPad_Up };

	/** Rarity colours (the cards'). */
	UPROPERTY(EditDefaultsOnly, Category = "Slot Machine")
	TMap<EGSUpgradeRarity, FLinearColor> RarityColors = {
		{ EGSUpgradeRarity::Common, FLinearColor(0.75f, 0.75f, 0.78f) },
		{ EGSUpgradeRarity::Rare, FLinearColor(0.25f, 0.55f, 1.f) },
		{ EGSUpgradeRarity::Epic, FLinearColor(0.72f, 0.35f, 1.f) },
		{ EGSUpgradeRarity::Legendary, FLinearColor(1.f, 0.75f, 0.1f) } };

private:
	void BuildTree();
	void Refresh();
	void SetReel(int32 Reel, const FString& Symbol, const FLinearColor& Color);
	void ShowFinalReels();
	void HideScreen();
	class AGSPlayerState* GetGSPlayerState() const;
	AGSSlotMachine* GetMachine() const;
	float GetLuck() const;
	double GetRealTime() const;

	UFUNCTION()
	void HandleBet0Clicked();
	UFUNCTION()
	void HandleBet1Clicked();
	UFUNCTION()
	void HandleBet2Clicked();

	UPROPERTY(Transient)
	TObjectPtr<UWidget> PromptRoot;
	UPROPERTY(Transient)
	TObjectPtr<UWidget> ScreenRoot;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TitleText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> RunCashText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> ResultText;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> ReelTexts;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UButton>> BetButtons;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> BetTexts;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> OddsTexts;

	FGSSlotResult LastResult;
	bool bHasResult = false;
	bool bScreenOpen = false;
	bool bPromptShown = false;
	/** Real seconds into the reels' spin; < 0 when not spinning. */
	float SpinElapsed = -1.f;
	float SpinDuration = 1.5f;
	float SymbolTimer = 0.f;
	TArray<FString> FinalSymbols;
	TArray<FLinearColor> FinalColors;
	double InputUnlockTime = 0.0;
};
