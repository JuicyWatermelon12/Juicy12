// BanditBaller

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GSBookieBetComponent.h"
#include "GSBookieSettings.h"
#include "GSEventSpot.h"
#include "GSUsable.h"
#include "GSBookie.generated.h"

class AGSPlayerState;
class UBoxComponent;
class UPointLightComponent;
class UStaticMeshComponent;

/**
 * Prompt 86: a bookie on the run map, the third gambling event after the slot machines and the blackjack tables.
 * AGSGameMode::PlaceBookies spawns UGSBookieSettings::BookieCount of them on AGSEventSpot markers of the Clubs quarter that
 * no other event uses (after the machines and the tables, on the run stream) and removes the last run's.
 *
 * He offers three bets at once (easy, medium, hard: RollOffers, on the run stream), each with its own challenge (three
 * different ones of those available this round) and the item it wins (UGSItemPool::PickPrize at the tier's rarity: Rare,
 * Epic, Legendary). The offers stay until a bet is taken; when that bet is over he rolls three new ones. TakeBet pays the
 * tier's price from run cash (that bet's price at this bookie then rises PriceRaisePerBet) and starts the bettor's
 * UGSBookieBetComponent. Only one bet runs in the whole run (AGSGameMode::IsAnyBookieBetRunning): while one runs, every
 * bookie offers nothing.
 *
 * The look: SM_BookieBooth and SM_BookieFigure (a box blocks pawns; nothing can hurt him), a tall violet neon column
 * (SM_SlotBeacon with MI_Bookie_Neon) with a turning club (SM_BookieClub) and a violet light. gs.Bookie.Show marks them.
 * Authority only. TODO(co-op): not replicated; the screen calls the bookie directly.
 */
UCLASS()
class BANDITBALLER_API AGSBookie : public AActor, public IGSUsable
{
	GENERATED_BODY()

public:
	AGSBookie();

	virtual void Tick(float DeltaSeconds) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	void InitBookie(const UGSBookieSettings* InSettings, const AGSEventSpot* InSpot, int32 InIndex);

	const UGSBookieSettings* GetSettings() const { return Settings.Get(); }
	int32 GetBookieIndex() const { return BookieIndex; }
	EGSQuarter GetQuarter() const { return Quarter; }
	const AGSEventSpot* GetSpot() const { return Spot.Get(); }
	/** "Bookie 2 (Clubs)". */
	FString Describe() const;

	int32 GetNumTiers() const { return TierPrices.Num(); }
	int32 GetTierPrice(int32 Tier) const { return TierPrices.IsValidIndex(Tier) ? TierPrices[Tier] : 0; }
	int32 GetTierBets(int32 Tier) const { return TierBets.IsValidIndex(Tier) ? TierBets[Tier] : 0; }

	// --- IGSUsable ---
	virtual bool IsInUseRange(const APawn* Pawn) const override;
	virtual bool UseBy(AGSPlayerController* Controller) override;

	// --- The offers ---
	/** Roll the offers for Player if there are none yet (the first time his screen opens). */
	void EnsureOffers(const AGSPlayerState* Player);
	/** Roll three new offers for Player (on the run stream): three different challenges, an item per tier. */
	void RollOffers(const AGSPlayerState* Player);
	bool HasOffers() const { return bHasOffers; }
	const TArray<FGSBookieOffer>& GetOffers() const { return Offers; }
	const FGSBookieOffer* GetOffer(int32 Tier) const { return Offers.IsValidIndex(Tier) ? &Offers[Tier] : nullptr; }

	/** The challenge's target and description for an offer now (the round's crowd count changes them until it is taken). */
	float GetOfferTarget(int32 Tier) const;
	FText DescribeOffer(int32 Tier) const;

	/** True if Player can take Tier now: offers rolled, no bet running anywhere, an item offered, the price in run cash. */
	bool CanTakeBet(const AGSPlayerState* Player, int32 Tier) const;
	/** Take Tier's bet for Player (see the class comment). False and nothing changes if CanTakeBet says no. */
	bool TakeBet(AGSPlayerState* Player, int32 Tier);

	/** Tests: give offer Tier the challenge ChallengeIndex (keeps its item). */
	void SetOfferChallengeForTest(int32 Tier, int32 ChallengeIndex);

	// --- Static helpers ---
	static TArray<AGSBookie*> GetAll(const UWorld* World);
	static AGSBookie* FindNearest(const UWorld* World, const FVector& Location);
	static void SetShowMarkers(bool bShow);
	static bool AreMarkersShown();

protected:
	UPROPERTY(VisibleAnywhere, Category = "Bookie")
	TObjectPtr<USceneComponent> Root;

	/** SM_BookieBooth (no collision: Blocker blocks). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bookie")
	TObjectPtr<UStaticMeshComponent> BoothMesh;

	/** SM_BookieFigure behind the counter (no collision; can't be hurt). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bookie")
	TObjectPtr<UStaticMeshComponent> FigureMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bookie")
	TObjectPtr<UBoxComponent> Blocker;

	/** The neon column behind the booth (SM_SlotBeacon with MI_Bookie_Neon; no collision). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bookie")
	TObjectPtr<UStaticMeshComponent> BeaconMesh;

	/** SM_BookieClub on top of the column; turns at ClubTurnSpeed (cosmetic). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bookie")
	TObjectPtr<UStaticMeshComponent> ClubMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bookie")
	TObjectPtr<UPointLightComponent> Glow;

	UPROPERTY(EditDefaultsOnly, Category = "Bookie")
	float ClubTurnSpeed = 60.f;

private:
	FGSBookieContext MakeContext() const;

	UPROPERTY(Transient)
	TObjectPtr<const UGSBookieSettings> Settings;

	TWeakObjectPtr<const AGSEventSpot> Spot;
	TArray<int32> TierPrices;
	TArray<int32> TierBets;
	int32 BookieIndex = 0;
	EGSQuarter Quarter = EGSQuarter::Clubs;

	UPROPERTY(Transient)
	TArray<FGSBookieOffer> Offers;
	bool bHasOffers = false;
};
