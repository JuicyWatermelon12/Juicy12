// BanditBaller

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GSBlackjack.h"
#include "GSBlackjackWidget.generated.h"

class AGSBlackjackTable;
class AGSPlayerState;
class UButton;
class UHorizontalBox;
class UTextBlock;
class UVerticalBox;
class UWidget;

/**
 * Prompt 85: a blackjack table's prompt and screen (AGSPlayerController adds it at start, beside the slot machine's, above
 * the HUD). Its layout is built in C++ like UGSSlotMachineWidget's (a WBP child may restyle it through the defaults below).
 *
 * - Prompt: while a table is the nearest usable thing in reach (UGSUseSubsystem) with the screen closed, "[E] Play
 *   blackjack" shows at the bottom of the screen.
 * - Screen: AGSPlayerController::UseBlackjackTable opens it after AGSGameMode::OpenBlackjackTable (which pauses the game).
 *   It shows the table, run cash, the dealer's cards (the hole card face down until the player's hands are done), each hand
 *   with its cards, total, stake and what it won, the moves (Hit, Stand, Double, Split: greyed out when not allowed or not
 *   paid for) and the three stakes with their prices and item rarities (the player's Luck included). A deal can't be left
 *   half-played; after it the player deals again or leaves with E or Esc.
 * TODO(co-op): calls the table and the GameMode directly (single-player / listen-server host).
 */
UCLASS()
class BANDITBALLER_API UGSBlackjackWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual bool Initialize() override;

	/** Show the screen for the table the owning player has open (AGSPlayerState::GetActiveBlackjackTable). */
	bool OpenScreen();

	/** Close the screen and the table (AGSGameMode::CloseBlackjackTable). False while a deal is half played. */
	bool CloseScreen();

	/** Deal StakeIndex (button / key path). False while closed, locked, mid-deal or refused. */
	bool TryDeal(int32 StakeIndex);

	/** Make Move (button / key path). False while closed, locked or refused. */
	bool TryMove(EGSBlackjackMove Move);

	/** Keyboard / gamepad handling (NativeOnKeyDown; public for tests). True if the key was consumed. */
	bool HandleBlackjackKey(const FKey& Key);

	// --- Shown state (tests, PIE checks) ---
	bool IsScreenOpen() const { return bScreenOpen; }
	bool IsPromptShown() const { return bPromptShown; }
	bool IsMoveEnabled(EGSBlackjackMove Move) const;
	bool IsStakeEnabled(int32 StakeIndex) const;
	FText GetResultText() const;
	FText GetRunCashText() const;
	FText GetStakeText(int32 StakeIndex) const;
	/** "Win: R 70%  E 22%  L 8%" for the stake with the player's Luck. */
	FText GetStakeOddsText(int32 StakeIndex) const;

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

	/** Real seconds input is ignored after the screen opens (so the Use press that opened it can't close it). */
	UPROPERTY(EditDefaultsOnly, Category = "Blackjack", meta = (ClampMin = "0", Units = "s"))
	float InputLockDuration = 0.25f;

	/** Keys that deal stake 1, 2, 3. */
	UPROPERTY(EditDefaultsOnly, Category = "Blackjack|Input")
	TArray<FKey> StakeKeys = { EKeys::One, EKeys::Two, EKeys::Three };

	UPROPERTY(EditDefaultsOnly, Category = "Blackjack|Input")
	TArray<FKey> StakeKeysAlt = { EKeys::NumPadOne, EKeys::NumPadTwo, EKeys::NumPadThree };

	UPROPERTY(EditDefaultsOnly, Category = "Blackjack|Input")
	TArray<FKey> StakeKeysGamepad = { EKeys::Gamepad_DPad_Left, EKeys::Gamepad_DPad_Down, EKeys::Gamepad_DPad_Right };

	/** Hit, Stand, Double, Split. */
	UPROPERTY(EditDefaultsOnly, Category = "Blackjack|Input")
	TArray<FKey> MoveKeys = { EKeys::H, EKeys::S, EKeys::D, EKeys::P };

	UPROPERTY(EditDefaultsOnly, Category = "Blackjack|Input")
	TArray<FKey> MoveKeysGamepad = { EKeys::Gamepad_FaceButton_Bottom, EKeys::Gamepad_FaceButton_Left, EKeys::Gamepad_FaceButton_Top, EKeys::Gamepad_RightShoulder };

	/** Keys that leave the table (the Use keys E and gamepad D-pad up, Esc, gamepad B); refused mid-deal. */
	UPROPERTY(EditDefaultsOnly, Category = "Blackjack|Input")
	TArray<FKey> CloseKeys = { EKeys::E, EKeys::Escape, EKeys::Gamepad_FaceButton_Right, EKeys::Gamepad_DPad_Up };

	/** Rarity colours (the cards'). */
	UPROPERTY(EditDefaultsOnly, Category = "Blackjack")
	TMap<EGSUpgradeRarity, FLinearColor> RarityColors = {
		{ EGSUpgradeRarity::Common, FLinearColor(0.75f, 0.75f, 0.78f) },
		{ EGSUpgradeRarity::Rare, FLinearColor(0.25f, 0.55f, 1.f) },
		{ EGSUpgradeRarity::Epic, FLinearColor(0.72f, 0.35f, 1.f) },
		{ EGSUpgradeRarity::Legendary, FLinearColor(1.f, 0.75f, 0.1f) } };

private:
	void BuildTree();
	void Refresh();
	void HideScreen();
	void FillCardRow(UHorizontalBox* Row, const TArray<uint8>& Cards, int32 FaceDownFrom);
	UWidget* MakeCardWidget(uint8 Card, bool bFaceDown);
	FString DescribeHandResult(const FGSBlackjackHand& Hand) const;
	AGSPlayerState* GetGSPlayerState() const;
	AGSBlackjackTable* GetTable() const;
	float GetLuck() const;
	double GetRealTime() const;

	UFUNCTION()
	void HandleHitClicked();
	UFUNCTION()
	void HandleStandClicked();
	UFUNCTION()
	void HandleDoubleClicked();
	UFUNCTION()
	void HandleSplitClicked();
	UFUNCTION()
	void HandleStake0Clicked();
	UFUNCTION()
	void HandleStake1Clicked();
	UFUNCTION()
	void HandleStake2Clicked();

	UPROPERTY(Transient)
	TObjectPtr<UWidget> PromptRoot;
	UPROPERTY(Transient)
	TObjectPtr<UWidget> ScreenRoot;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TitleText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> RunCashText;
	UPROPERTY(Transient)
	TObjectPtr<UHorizontalBox> DealerRow;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> DealerTotalText;
	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> HandsBox;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> ResultText;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UButton>> MoveButtons;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UButton>> StakeButtons;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> StakeTexts;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> StakeOddsTexts;

	bool bScreenOpen = false;
	bool bPromptShown = false;
	double InputUnlockTime = 0.0;
	/** A message for the result line until the next action ("Finish the hand first"). */
	FString Notice;
};
