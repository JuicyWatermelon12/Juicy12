// BanditBaller

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GSGroundMarker.generated.h"

class UStaticMeshComponent;

/**
 * Prompt 63: a warning circle on the ground for an attack that lands after a delay (the Heavy's ground slam; the
 * Grenadier's grenade next). A bright red outline ring at the full radius and a darker red disc that grows from the centre
 * to the ring as the time runs out, so the player sees where and when. It stays where it is put; the attack removes it
 * (Finish) or it removes itself shortly after its time. Flat, a little above the ground, no collision, no shadow.
 * Not replicated (single-player first; TODO(co-op)).
 */
UCLASS()
class BANDITBALLER_API AGSGroundMarker : public AActor
{
	GENERATED_BODY()

public:
	AGSGroundMarker();

	/** Spawn a marker on the ground at Location (its centre) with Radius, filling over Duration seconds. */
	static AGSGroundMarker* SpawnMarker(UWorld* World, const FVector& Location, float Radius, float Duration);

	/** Start (or restart) the fill. */
	void Start(float InRadius, float InDuration);

	/** The attack landed or was cancelled: remove the marker. */
	void Finish();

	float GetRadius() const { return Radius; }
	float GetDuration() const { return Duration; }
	/** 0 at the start, 1 when the time is up. */
	float GetFill() const;

	virtual void Tick(float DeltaSeconds) override;

protected:
	/** The outline at the full radius (a 1 m ring mesh, scaled). */
	UPROPERTY(VisibleAnywhere, Category = "Marker")
	TObjectPtr<UStaticMeshComponent> Ring;

	/** The disc that grows to the ring (a 1 m disc mesh, scaled). */
	UPROPERTY(VisibleAnywhere, Category = "Marker")
	TObjectPtr<UStaticMeshComponent> Fill;

	/** Height above the ground of the ring and the fill (the fill just under the ring). */
	UPROPERTY(EditDefaultsOnly, Category = "Marker", meta = (Units = "cm"))
	float RingHeight = 3.f;

	UPROPERTY(EditDefaultsOnly, Category = "Marker", meta = (Units = "cm"))
	float FillHeight = 2.f;

	/** The fill starts at this share of the radius, so it is visible from the first frame. */
	UPROPERTY(EditDefaultsOnly, Category = "Marker", meta = (ClampMin = "0", ClampMax = "1"))
	float FillStart = 0.08f;

	/** How long a marker outlives its time if nobody finishes it (a lost attack). */
	UPROPERTY(EditDefaultsOnly, Category = "Marker", meta = (Units = "s"))
	float LingerTime = 0.25f;

private:
	void ApplyScale();

	float Radius = 100.f;
	float Duration = 1.f;
	float Age = 0.f;
};
