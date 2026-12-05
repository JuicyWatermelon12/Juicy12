// BanditBaller

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GSEventSpot.h"
#include "GSUsable.h"
#include "GSPokerCard.generated.h"

class UGSPokerSettings;
class UMaterialInterface;
class UPointLightComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UTextRenderComponent;

/**
 * Prompt 87: a playing card lying on the Strip for the poker hand (AGSGameMode::DealPokerCards puts eight on event spots,
 * two per suit quarter). A large card (SM_PokerCard, 42 x 60 cm) stands face up 80 cm off the ground and turns slowly;
 * each face shows the rank (a text) and the suit (SM_PokerPip*, red or black). A thin, short neon column above it
 * (SM_SlotBeacon with MI_Poker_Neon) marks it. It is never picked up by touching it (no collision, no pickup): within
 * UseRadius the Use input takes it (AGSPlayerController::UsePokerCard), or opens the swap screen with a full hand.
 * Authority only. TODO(co-op): not replicated.
 */
UCLASS()
class BANDITBALLER_API AGSPokerCard : public AActor, public IGSUsable
{
	GENERATED_BODY()

public:
	AGSPokerCard();

	virtual void Tick(float DeltaSeconds) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	void InitCard(const UGSPokerSettings* InSettings, const AGSEventSpot* InSpot, uint8 InCard);

	/** The card (GSBlackjack's numbers: 0..51). */
	uint8 GetCard() const { return Card; }
	/** Show another card in this place (a swap leaves the dropped card here). */
	void SetCard(uint8 InCard);
	EGSQuarter GetQuarter() const { return Quarter; }
	const AGSEventSpot* GetSpot() const { return Spot.Get(); }
	/** "7S (Clubs)". */
	FString Describe() const;

	// --- IGSUsable ---
	virtual bool IsInUseRange(const APawn* Pawn) const override;
	virtual bool UseBy(AGSPlayerController* Controller) override;

	static TArray<AGSPokerCard*> GetAll(const UWorld* World);
	/** gs.Poker.Show. */
	static void SetShowMarkers(bool bShow);
	static bool AreMarkersShown();

protected:
	UPROPERTY(VisibleAnywhere, Category = "Poker")
	TObjectPtr<USceneComponent> Root;

	/** Turns at SpinSpeed; the card and its faces hang under it. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Poker")
	TObjectPtr<USceneComponent> Spinner;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Poker")
	TObjectPtr<UStaticMeshComponent> CardMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Poker")
	TObjectPtr<UTextRenderComponent> RankFront;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Poker")
	TObjectPtr<UTextRenderComponent> RankBack;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Poker")
	TObjectPtr<UStaticMeshComponent> PipFront;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Poker")
	TObjectPtr<UStaticMeshComponent> PipBack;

	/** The thin neon column above the card (SM_SlotBeacon with MI_Poker_Neon; shorter than the other events'). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Poker")
	TObjectPtr<UStaticMeshComponent> BeaconMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Poker")
	TObjectPtr<UPointLightComponent> Glow;

	/** The suit meshes: spades, hearts, diamonds, clubs (SM_PokerPipSpades, ...). */
	UPROPERTY(EditDefaultsOnly, Category = "Poker")
	TArray<TObjectPtr<UStaticMesh>> PipMeshes;

	/** Hearts and diamonds (MI_Poker_PipRed); spades and clubs (MI_Poker_PipBlack). */
	UPROPERTY(EditDefaultsOnly, Category = "Poker")
	TObjectPtr<UMaterialInterface> RedPipMaterial;

	UPROPERTY(EditDefaultsOnly, Category = "Poker")
	TObjectPtr<UMaterialInterface> BlackPipMaterial;

	/** The rank's colours (the text). */
	UPROPERTY(EditDefaultsOnly, Category = "Poker")
	FColor RedRankColor = FColor(200, 10, 10);

	UPROPERTY(EditDefaultsOnly, Category = "Poker")
	FColor BlackRankColor = FColor(15, 15, 18);

	/** Degrees a second the card turns. */
	UPROPERTY(EditDefaultsOnly, Category = "Poker")
	float SpinSpeed = 30.f;

private:
	UPROPERTY(Transient)
	TObjectPtr<const UGSPokerSettings> Settings;

	TWeakObjectPtr<const AGSEventSpot> Spot;
	EGSQuarter Quarter = EGSQuarter::Plaza;
	uint8 Card = 0;
};
