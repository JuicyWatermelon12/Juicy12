// BanditBaller

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GSEventSpot.generated.h"

/** The Strip's parts (Prompt 67): the four suit quarters and the roulette plaza in the middle. */
UENUM(BlueprintType)
enum class EGSQuarter : uint8
{
	Plaza,
	Diamonds, // north-east
	Hearts,   // north-west
	Clubs,    // south-east
	Spades    // south-west
};

/**
 * A place in the run map where an event can be put (Prompt 67; markers only, no event is built yet). Events built later
 * pick from these spots at random each run. Each spot belongs to a quarter of the Strip (or the plaza).
 *
 * Placed in the level on flat open ground (3 m clear all round, on the NavMesh, not in an alley, on a ramp or a roof,
 * at least 25 m from the next spot). Invisible in the game; gs.Map.ShowEventSpots 1 draws them.
 */
UCLASS()
class BANDITBALLER_API AGSEventSpot : public AActor
{
	GENERATED_BODY()

public:
	AGSEventSpot();

	virtual void Tick(float DeltaSeconds) override;

	/** The quarter (or the plaza) this spot belongs to. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Event Spot")
	EGSQuarter Quarter = EGSQuarter::Plaza;

	EGSQuarter GetQuarter() const { return Quarter; }

	/** "Diamonds", "Hearts", "Clubs", "Spades" or "Plaza". */
	static FString GetQuarterName(EGSQuarter InQuarter);

	/** Every event spot in World, optionally only those of one quarter. */
	static TArray<AGSEventSpot*> GetAll(const UWorld* World);
	static TArray<AGSEventSpot*> GetAllInQuarter(const UWorld* World, EGSQuarter InQuarter);

	/** The colour the debug draw uses for a quarter (its sign colour on the Strip). */
	static FColor GetQuarterDebugColor(EGSQuarter InQuarter);

	/**
	 * Prompt 85 (from the slot machines' placement, Prompt 79): sort Spots by position (X, then Y, then Z) and drop empty
	 * entries, so picks don't depend on the level's actor order and the same seed picks the same spots.
	 */
	static void SortByLocation(TArray<AGSEventSpot*>& Spots);

	/**
	 * Prompt 85 (from Prompt 79): take one spot from Candidates (removed from them), random on Stream among those at least
	 * MinSpacing (flat) from every spot of Picked; where none is, the one farthest from them. Null if Candidates is empty.
	 */
	static AGSEventSpot* TakeSpaced(TArray<AGSEventSpot*>& Candidates, const TArray<AGSEventSpot*>& Picked, FRandomStream& Stream, float MinSpacing);

	/**
	 * Prompt 86 (from the blackjack tables, Prompt 85): Count spots of InQuarter from Spots that aren't in Used (other events'
	 * spots), from Stream: sorted, then TakeSpaced one by one. The same spots and stream give the same picks.
	 */
	static TArray<AGSEventSpot*> PickFreeInQuarter(TArray<AGSEventSpot*> Spots, const TArray<const AGSEventSpot*>& Used, FRandomStream& Stream, int32 Count,
		float MinSpacing, EGSQuarter InQuarter);

protected:
	UPROPERTY(VisibleAnywhere, Category = "Event Spot")
	TObjectPtr<USceneComponent> Root;

#if WITH_EDITORONLY_DATA
	UPROPERTY()
	TObjectPtr<class UBillboardComponent> Sprite;
#endif
};
