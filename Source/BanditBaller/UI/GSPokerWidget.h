// BanditBaller

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GSPokerHandComponent.h"
#include "GSPokerWidget.generated.h"

class AGSPlayerState;
class UButton;
class UHorizontalBox;
class UTextBlock;
class UVerticalBox;
class UWidget;

/**
 * Prompt 87: the poker hand's prompts, the HUD hand and the swap and hand-in screens (AGSPlayerController adds it at start,
 * beside the other casino widgets; its layout is built in C++).
 *
 * - Prompt: while a card is the nearest usable thing, "[E] Pick up the 7 of spades" ("[E] Swap in ..." with a full hand);
 *   at a hand-in place with a full hand, "[E] Hand in your cards".
 * - HUD hand (bottom left, in a run with the poker hand): five card slots and the best hand the cards make so far.
 * - Swap screen (paused): the new card, the five held, and under each what the hand would be after swapping it out; a card
 *   (button, 1-5) drops it; E or Esc backs out (nothing changes).
 * - Hand-in screen (paused): the hand, its name and the prize; Confirm (Enter, Space, gamepad A) hands it in and shows what
 *   it gave; E or Esc leaves.
 * TODO(co-op): reads the local player's hand; calls the GameMode directly.
 */
UCLASS()
class BANDITBALLER_API UGSPokerWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual bool Initialize() override;

	/** Show the screen the owning player has open (UGSPokerHandComponent::GetOpenScreen). */
	bool OpenScreen();
	/** Close it (AGSGameMode::ClosePokerScreen: backing out of a swap changes nothing). */
	void CloseScreen();
	/** Swap screen: drop the held card at Index. */
	bool TryDrop(int32 Index);
	/** Hand-in screen: hand the cards in. */
	bool TryConfirm();
	bool HandlePokerKey(const FKey& Key);

	bool IsScreenOpen() const { return bScreenOpen; }
	bool IsPromptShown() const { return bPromptShown; }
	FText GetPromptText() const;
	bool IsHandShown() const { return bHandShown; }
	FText GetHandNameText() const;

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

	UPROPERTY(EditDefaultsOnly, Category = "Poker", meta = (ClampMin = "0", Units = "s"))
	float InputLockDuration = 0.25f;

	UPROPERTY(EditDefaultsOnly, Category = "Poker|Input")
	TArray<FKey> DropKeys = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five };

	UPROPERTY(EditDefaultsOnly, Category = "Poker|Input")
	TArray<FKey> ConfirmKeys = { EKeys::Enter, EKeys::SpaceBar, EKeys::Gamepad_FaceButton_Bottom };

	UPROPERTY(EditDefaultsOnly, Category = "Poker|Input")
	TArray<FKey> CloseKeys = { EKeys::E, EKeys::Escape, EKeys::Gamepad_FaceButton_Right, EKeys::Gamepad_DPad_Up };

	UPROPERTY(EditDefaultsOnly, Category = "Poker")
	TMap<EGSUpgradeRarity, FLinearColor> RarityColors = {
		{ EGSUpgradeRarity::Common, FLinearColor(0.75f, 0.75f, 0.78f) },
		{ EGSUpgradeRarity::Rare, FLinearColor(0.25f, 0.55f, 1.f) },
		{ EGSUpgradeRarity::Epic, FLinearColor(0.72f, 0.35f, 1.f) },
		{ EGSUpgradeRarity::Legendary, FLinearColor(1.f, 0.75f, 0.1f) } };

private:
	void BuildTree();
	void Refresh();
	void RefreshHud();
	void HideScreen();
	UWidget* MakeCard(uint8 Card, float Width, float Height, int32 FontSize);
	UWidget* MakeEmptySlot(float Width, float Height);
	AGSPlayerState* GetGSPlayerState() const;
	UGSPokerHandComponent* GetHand() const;
	FString DescribePrize(EGSPokerHand Hand) const;
	double GetRealTime() const;

	UFUNCTION()
	void HandleDrop0Clicked();
	UFUNCTION()
	void HandleDrop1Clicked();
	UFUNCTION()
	void HandleDrop2Clicked();
	UFUNCTION()
	void HandleDrop3Clicked();
	UFUNCTION()
	void HandleDrop4Clicked();
	UFUNCTION()
	void HandleConfirmClicked();
	UFUNCTION()
	void HandleBackClicked();

	UPROPERTY(Transient)
	TObjectPtr<UWidget> PromptRoot;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> PromptText;
	UPROPERTY(Transient)
	TObjectPtr<UWidget> HudRoot;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> HudHandName;
	UPROPERTY(Transient)
	TObjectPtr<UHorizontalBox> HudCards;

	UPROPERTY(Transient)
	TObjectPtr<UWidget> ScreenRoot;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TitleText;
	UPROPERTY(Transient)
	TObjectPtr<UWidget> NewCardRow;
	UPROPERTY(Transient)
	TObjectPtr<UHorizontalBox> NewCardBox;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> HintText;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UButton>> DropButtons;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UVerticalBox>> DropContents;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> HandNameText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> PrizeText;
	UPROPERTY(Transient)
	TObjectPtr<UButton> ConfirmButton;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> BackText;

	bool bScreenOpen = false;
	bool bPromptShown = false;
	bool bHandShown = false;
	double InputUnlockTime = 0.0;
	EGSPokerScreen ShownScreen = EGSPokerScreen::None;
	/** The hand-in count when the hand-in screen opened (a rise means this screen handed in: show the result). */
	int32 HandInsAtOpen = 0;
	/** The cards the HUD shows (rebuilt when they change). */
	TArray<uint8> HudShownCards;
	bool bHudBuilt = false;
};
