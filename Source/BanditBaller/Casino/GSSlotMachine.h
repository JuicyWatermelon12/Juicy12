// BanditBaller

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GSEventSpot.h"
#include "GSSlotMachineSettings.h"
#include "GSSlotMachine.generated.h"

class AGSPlayerState;
class UGSItemComponent;
class UGSItemPool;
class UPointLightComponent;
class UStaticMeshComponent;

/** Prompt 79: what one spin did (AGSSlotMachine::Spin). */
USTRUCT(BlueprintType)
struct FGSSlotResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Slots")
	EGSSlotOutcome Outcome = EGSSlotOutcome::Nothing;

	UPROPERTY(BlueprintReadOnly, Category = "Slots")
	int32 BetIndex = INDEX_NONE;

	/** What the spin cost. */
	UPROPERTY(BlueprintReadOnly, Category = "Slots")
	int32 Price = 0;

	/** Cash paid back (Cash only). */
	UPROPERTY(BlueprintReadOnly, Category = "Slots")
	int32 CashWon = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Slots")
	bool bJackpot = false;

	/** The item won and its rarity (Item only). */
	UPROPERTY(BlueprintReadOnly, Category = "Slots")
	TObjectPtr<const UGSUpgradeData> Item;

	UPROPERTY(BlueprintReadOnly, Category = "Slots")
	EGSUpgradeRarity Rarity = EGSUpgradeRarity::Common;

	/** What the grant added (charges, shields, ...). */
	UPROPERTY(BlueprintReadOnly, Category = "Slots")
	float ItemValue = 0.f;

	/** The run's first item (a movement item). */
	UPROPERTY(BlueprintReadOnly, Category = "Slots")
	bool bFirstItem = false;
};

/**
 * Prompt 79: a slot machine on the run map. AGSGameMode::PlaceSlotMachines spawns UGSSlotMachineSettings::MachineCount of
 * them on AGSEventSpot markers at each run's start (PickSpots, on the run stream) and removes the last run's.
 *
 * Each machine keeps its own bet prices: a spin of a bet raises that bet's price on this machine by PriceRaisePerSpin.
 * Spin pays from the player's run cash (AGSPlayerState::TrySpendRunCash), rolls on the run stream (the outcome, the cash
 * multiplier, the item's rarity with the player's Luck, the item) and pays out: cash through AddRunCash, an item through
 * UGSItemComponent::GrantItem (PickItem leaves out what CanGrantItem refuses). The player uses it within UseRadius
 * (the Use input, E: AGSPlayerController::TryUseSlotMachine opens UGSSlotMachineWidget and pauses the game).
 *
 * The look: SM_SlotMachine (blocks pawns), a tall neon beacon (SM_SlotBeacon) with a turning coin (SM_SlotCoin) on top and
 * a green light. gs.Slots.Show marks the machines.
 *
 * Authority only (the GameMode spawns it). TODO(co-op): not replicated; the screen calls the GameMode directly.
 */
UCLASS()
class BANDITBALLER_API AGSSlotMachine : public AActor
{
	GENERATED_BODY()

public:
	AGSSlotMachine();

	virtual void Tick(float DeltaSeconds) override;

	/** Set up on a spot (prices from Settings, its number and quarter). */
	void InitMachine(const UGSSlotMachineSettings* InSettings, const AGSEventSpot* InSpot, int32 InIndex);

	const UGSSlotMachineSettings* GetSettings() const { return Settings.Get(); }
	int32 GetMachineIndex() const { return MachineIndex; }
	EGSQuarter GetQuarter() const { return Quarter; }
	const AGSEventSpot* GetSpot() const { return Spot.Get(); }
	/** "Machine 2 (Hearts)". */
	FString Describe() const;

	int32 GetNumBets() const { return BetPrices.Num(); }
	/** The bet's price now on this machine (0 if no such bet). */
	int32 GetBetPrice(int32 BetIndex) const { return BetPrices.IsValidIndex(BetIndex) ? BetPrices[BetIndex] : 0; }
	/** Spins of the bet on this machine. */
	int32 GetBetSpins(int32 BetIndex) const { return BetSpins.IsValidIndex(BetIndex) ? BetSpins[BetIndex] : 0; }

	/** True if Pawn stands within the use distance. */
	bool IsInUseRange(const APawn* Pawn) const;

	/**
	 * One spin of BetIndex for Player: pays the price from run cash (false and nothing changes if it can't), raises the
	 * bet's price, rolls and pays out (cash or an item), records the run stats. Authority only.
	 */
	bool Spin(AGSPlayerState* Player, int32 BetIndex, FGSSlotResult& OutResult);

	/**
	 * The item a spin at Rarity gives Items' owner (null if none can be given), from Stream: every item of Pool that
	 * CanGrantItem accepts, equally likely. On a Legendary, one time in LegendaryOnlyChance a Legendary-only item. The run's
	 * first item (Items has no grant yet) is one of FirstItemChoices (Dash, Extra Jump), each equally likely. Pure apart from Stream.
	 */
	static const UGSUpgradeData* PickItem(FRandomStream& Stream, const UGSItemPool& Pool, const UGSItemComponent& Items,
		EGSUpgradeRarity Rarity, const UGSSlotMachineSettings& Settings, bool* bOutFirstItem = nullptr);

	/**
	 * Count spots from Spots for the machines, from Stream: one in each suit quarter first (Diamonds, Hearts, Clubs, Spades),
	 * then any spot (the plaza too). Each is at least MinSpacing from those already picked where the spots allow; where none
	 * is, the one farthest from them. The same spots and stream give the same picks.
	 */
	static TArray<AGSEventSpot*> PickSpots(TArray<AGSEventSpot*> Spots, FRandomStream& Stream, int32 Count, float MinSpacing);

	/** Every machine in World. */
	static TArray<AGSSlotMachine*> GetAll(const UWorld* World);
	/** The machine nearest Location (null if none), optionally only within MaxDistance (cm, flat; < 0 = any). */
	static AGSSlotMachine* FindNearest(const UWorld* World, const FVector& Location, float MaxDistance = -1.f);
	/** The machine Pawn can use now (in range), the nearest if several. */
	static AGSSlotMachine* FindUsable(const APawn* Pawn);

	/** gs.Slots.Show: draw a marker over every machine. */
	static void SetShowMarkers(bool bShow);
	static bool AreMarkersShown();

protected:
	UPROPERTY(VisibleAnywhere, Category = "Slot Machine")
	TObjectPtr<USceneComponent> Root;

	/** SM_SlotMachine: blocks pawns. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Slot Machine")
	TObjectPtr<UStaticMeshComponent> MachineMesh;

	/** SM_SlotBeacon above the machine (no collision). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Slot Machine")
	TObjectPtr<UStaticMeshComponent> BeaconMesh;

	/** SM_SlotCoin on top of the beacon; turns at CoinTurnSpeed (cosmetic). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Slot Machine")
	TObjectPtr<UStaticMeshComponent> CoinMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Slot Machine")
	TObjectPtr<UPointLightComponent> Glow;

	/** Degrees a second the coin turns. */
	UPROPERTY(EditDefaultsOnly, Category = "Slot Machine")
	float CoinTurnSpeed = 90.f;

private:
	UPROPERTY(Transient)
	TObjectPtr<const UGSSlotMachineSettings> Settings;

	TWeakObjectPtr<const AGSEventSpot> Spot;
	TArray<int32> BetPrices;
	TArray<int32> BetSpins;
	int32 MachineIndex = 0;
	EGSQuarter Quarter = EGSQuarter::Plaza;
};
