// BanditBaller

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GSRouletteSettings.h"
#include "GSRouletteWidget.generated.h"

class AGSPlayerState;
class AGSRouletteWheel;
class UTextBlock;
class UWidget;
struct FGSRouletteResult;

/**
 * Prompt 88: the roulette plaza's prompt, spin tracker and result pop-up (AGSPlayerController adds it at start, beside the
 * other casino widgets; its layout is built in C++). It has no screen: the game never pauses for the roulette.
 *
 * - Prompt: while the wheel's post is the nearest usable thing, "[E] Spin the wheel: $1,000" (greyed, "not enough run cash",
 *   without the cash).
 * - Tracker (top middle) while the owner's spin runs: "ROULETTE", "Stand on red or black", the pocket under the player
 *   ("You: 17 BLACK" / "You: off the wheel") and the time left.
 * - Pop-up when a spin ends: the winning pocket and what it gave (the jackpot, the colour win's items, or nothing and why),
 *   for ResultPopupTime (real time).
 * TODO(co-op): shows every spin's result (single-player: the owner's).
 */
UCLASS()
class BANDITBALLER_API UGSRouletteWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual bool Initialize() override;

	// --- Shown state (tests, PIE checks) ---
	bool IsPromptShown() const { return bPromptShown; }
	bool IsTrackerShown() const { return bTrackerShown; }
	bool IsPopupShown() const { return PopupUntil > 0.0; }
	FText GetPromptText() const;
	FText GetTrackerText() const;
	FText GetPopupText() const;

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(EditDefaultsOnly, Category = "Roulette")
	TMap<EGSUpgradeRarity, FLinearColor> RarityColors = {
		{ EGSUpgradeRarity::Common, FLinearColor(0.75f, 0.75f, 0.78f) },
		{ EGSUpgradeRarity::Rare, FLinearColor(0.25f, 0.55f, 1.f) },
		{ EGSUpgradeRarity::Epic, FLinearColor(0.72f, 0.35f, 1.f) },
		{ EGSUpgradeRarity::Legendary, FLinearColor(1.f, 0.75f, 0.1f) } };

private:
	void BuildTree();
	void RefreshPrompt();
	void RefreshTracker();
	void ShowResult(const AGSRouletteWheel& Wheel, const FGSRouletteResult& Result);
	AGSPlayerState* GetGSPlayerState() const;
	FLinearColor GetPocketColor(const UGSRouletteSettings* Settings, int32 Pocket) const;
	double GetRealTime() const;

	UPROPERTY(Transient)
	TObjectPtr<UWidget> PromptRoot;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> PromptText;
	UPROPERTY(Transient)
	TObjectPtr<UWidget> TrackerRoot;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TrackerPocket;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TrackerTime;
	UPROPERTY(Transient)
	TObjectPtr<UWidget> PopupRoot;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> PopupPocket;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> PopupText;

	bool bPromptShown = false;
	bool bTrackerShown = false;
	double PopupUntil = 0.0;
	/** The wheel and its finished-spin count last seen (a rise shows the pop-up). */
	TWeakObjectPtr<AGSRouletteWheel> SeenWheel;
	int32 SeenSpinsFinished = 0;
};
