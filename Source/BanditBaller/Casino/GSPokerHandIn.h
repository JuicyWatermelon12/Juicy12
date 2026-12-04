// BanditBaller

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GSEventSpot.h"
#include "GSUsable.h"
#include "GSPokerHandIn.generated.h"

class UBoxComponent;
class UGSPokerSettings;
class UPointLightComponent;
class UStaticMeshComponent;

/**
 * Prompt 87: a place to hand in the poker hand (AGSGameMode::PlacePokerHandIns puts HandInCount on Hearts event spots no
 * other event uses). A small card table (SM_PokerTable) with a dealer (SM_BlackjackDealer, static, can't be hurt), under a
 * tall orange neon column (SM_SlotBeacon with MI_Poker_HandInNeon) with a turning heart (SM_PokerPipHearts, scaled up).
 * Usable only with a full hand (IsInUseRange): the Use input opens the hand-in screen (AGSPlayerController::UsePokerHandIn).
 * Authority only. TODO(co-op): not replicated.
 */
UCLASS()
class BANDITBALLER_API AGSPokerHandIn : public AActor, public IGSUsable
{
	GENERATED_BODY()

public:
	AGSPokerHandIn();

	virtual void Tick(float DeltaSeconds) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	void InitHandIn(const UGSPokerSettings* InSettings, const AGSEventSpot* InSpot, int32 InIndex);

	int32 GetHandInIndex() const { return HandInIndex; }
	EGSQuarter GetQuarter() const { return Quarter; }
	const AGSEventSpot* GetSpot() const { return Spot.Get(); }
	/** "Hand-in 1 (Hearts)". */
	FString Describe() const;

	// --- IGSUsable: only with a full hand ---
	virtual bool IsInUseRange(const APawn* Pawn) const override;
	virtual bool UseBy(AGSPlayerController* Controller) override;
	/** In reach whatever the hand holds (tests). */
	bool IsNear(const APawn* Pawn) const;

	static TArray<AGSPokerHandIn*> GetAll(const UWorld* World);

protected:
	UPROPERTY(VisibleAnywhere, Category = "Poker")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Poker")
	TObjectPtr<UStaticMeshComponent> TableMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Poker")
	TObjectPtr<UStaticMeshComponent> DealerMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Poker")
	TObjectPtr<UBoxComponent> Blocker;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Poker")
	TObjectPtr<UStaticMeshComponent> BeaconMesh;

	/** The heart on top of the column; turns at HeartTurnSpeed (cosmetic). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Poker")
	TObjectPtr<UStaticMeshComponent> HeartMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Poker")
	TObjectPtr<UPointLightComponent> Glow;

	UPROPERTY(EditDefaultsOnly, Category = "Poker")
	float HeartTurnSpeed = 60.f;

private:
	UPROPERTY(Transient)
	TObjectPtr<const UGSPokerSettings> Settings;

	TWeakObjectPtr<const AGSEventSpot> Spot;
	int32 HandInIndex = 0;
	EGSQuarter Quarter = EGSQuarter::Hearts;
};
