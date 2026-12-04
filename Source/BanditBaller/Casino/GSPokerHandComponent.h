// BanditBaller

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GSPoker.h"
#include "GSUpgradeData.h"
#include "GSPokerHandComponent.generated.h"

/** Prompt 87: which poker screen the player has open. */
UENUM(BlueprintType)
enum class EGSPokerScreen : uint8
{
	None,
	/** Five held and Use on another card: pick one to drop for it, or back out. */
	Swap,
	/** At a hand-in place with five held. */
	HandIn
};

/** Prompt 87: what a hand-in gave. */
USTRUCT(BlueprintType)
struct FGSPokerHandInResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Poker")
	EGSPokerHand Hand = EGSPokerHand::None;

	/** The cards handed in. */
	UPROPERTY(BlueprintReadOnly, Category = "Poker")
	TArray<uint8> Cards;

	UPROPERTY(BlueprintReadOnly, Category = "Poker")
	TArray<TObjectPtr<const UGSUpgradeData>> Items;

	UPROPERTY(BlueprintReadOnly, Category = "Poker")
	TArray<EGSUpgradeRarity> Rarities;

	/** Run cash paid for prize items that couldn't be given. */
	UPROPERTY(BlueprintReadOnly, Category = "Poker")
	int32 Cash = 0;
};

/**
 * Prompt 87: the player's poker hand (run state on the PlayerState; AGSGameMode changes it: PickUpPokerCard,
 * SwapPokerCard, HandInPokerHand; StartRun empties it). Also which poker screen is open (it pauses the game) and its target.
 * TODO(co-op): not replicated; the HUD reads it locally.
 */
UCLASS(ClassGroup = (BanditBaller))
class BANDITBALLER_API UGSPokerHandComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	const TArray<uint8>& GetCards() const { return Cards; }
	bool HasCard(uint8 Card) const { return Cards.Contains(Card); }
	/** The best hand the cards make so far. */
	EGSPokerHand GetBestHand() const { return GSPoker::EvaluateHand(Cards); }

	/** The hand if the card at DropIndex were swapped for NewCard. */
	EGSPokerHand GetHandAfterSwap(int32 DropIndex, uint8 NewCard) const;

	// --- For AGSGameMode (and tests / debug) ---
	void AddCard(uint8 Card) { Cards.Add(Card); }
	/** Put NewCard at Index; returns the card that was there. */
	uint8 ReplaceCard(int32 Index, uint8 NewCard);
	void ClearCards() { Cards.Reset(); }
	void SetCardsForTest(const TArray<uint8>& InCards) { Cards = InCards; }

	EGSPokerScreen GetOpenScreen() const { return OpenScreen; }
	AActor* GetScreenTarget() const { return ScreenTarget.Get(); }
	void SetOpenScreen(EGSPokerScreen Screen, AActor* Target) { OpenScreen = Screen; ScreenTarget = Target; }

	const FGSPokerHandInResult& GetLastHandIn() const { return LastHandIn; }
	/** Hand-ins this run (the screen shows a new result when it rises). */
	int32 GetHandIns() const { return HandIns; }
	void RecordHandIn(const FGSPokerHandInResult& Result) { LastHandIn = Result; ++HandIns; }

	/** A new run: no cards, no screen, no hand-ins. */
	void ResetForRun();

private:
	TArray<uint8> Cards;
	EGSPokerScreen OpenScreen = EGSPokerScreen::None;
	TWeakObjectPtr<AActor> ScreenTarget;
	FGSPokerHandInResult LastHandIn;
	int32 HandIns = 0;
};
