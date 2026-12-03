// BanditBaller

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GSMovementAbilitySettings.generated.h"

/**
 * Tuning for GA_Slide (DA_SlideSettings). The speeds are the values at the base Move Speed: AGSCharacter scales
 * SpeedBoost, MaxSpeed, EndSpeed and the ramp cap by its speed ratio (MoveSpeed / base walk speed, at least 1) when a
 * slide starts, and the chain cap when a hop leaves.
 */
UCLASS(BlueprintType, Const)
class BANDITBALLER_API UGSSlideSettings : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** SpeedBoost, MaxSpeed and EndSpeed for a speed ratio (AGSCharacter::GetMoveSpeedRatio). */
	float GetSpeedBoost(float SpeedRatio) const { return SpeedBoost * SpeedRatio; }
	float GetMaxSpeed(float SpeedRatio) const { return MaxSpeed * SpeedRatio; }
	float GetEndSpeed(float SpeedRatio) const { return EndSpeed * SpeedRatio; }

	/** Minimum ground speed (cm/s) needed to start a slide. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Slide", meta = (ClampMin = "0", Units = "cm/s"))
	float MinStartSpeed = 300.f;

	/** Speed added on top of the current speed when the slide starts. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Slide", meta = (ClampMin = "0", Units = "cm/s"))
	float SpeedBoost = 600.f;

	/** Cap on the slide's starting speed. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Slide", meta = (ClampMin = "0", Units = "cm/s"))
	float MaxSpeed = 1600.f;

	/** Speed the slide decays to by the end of Duration. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Slide", meta = (ClampMin = "0", Units = "cm/s"))
	float EndSpeed = 600.f;

	/** How long the boost takes to decay; the slide ends after this. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Slide", meta = (ClampMin = "0.05", Units = "s"))
	float Duration = 0.8f;

	/** Decay curve exponent: 1 = linear, 2 = fast early falloff. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Slide", meta = (ClampMin = "0.1"))
	float DecayExponent = 2.f;

	/** How fast the slide can be steered toward the movement input (deg/s). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Slide", meta = (ClampMin = "0"))
	float SteerRate = 90.f;

	/** Horizontal speed multiplier applied when jumping out of a slide (never past MaxChainSpeed; see GetHopSpeed). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Slide", meta = (ClampMin = "0"))
	float SlideHopSpeedMultiplier = 1.1f;

	/** MaxChainSpeed and MaxRampSpeed for a speed ratio (AGSCharacter::GetMoveSpeedRatio). */
	float GetMaxChainSpeed(float SpeedRatio) const { return MaxChainSpeed * SpeedRatio; }
	float GetMaxRampSpeed(float SpeedRatio) const { return MaxRampSpeed * SpeedRatio; }

	/**
	 * The horizontal speed a hop out of a slide leaves with: Speed x SlideHopSpeedMultiplier, but never past the chain cap.
	 * A speed already above the cap (from a ramp) is kept: the cap only stops hops from adding more.
	 */
	float GetHopSpeed(float Speed, float SpeedRatio) const
	{
		const float Cap = GetMaxChainSpeed(SpeedRatio);
		return Speed >= Cap ? Speed : FMath::Min(Speed * SlideHopSpeedMultiplier, Cap);
	}

	/** Slide-hop chain (Prompt 71): hops can't raise the speed past this (2 x the base running speed of 900). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Slide Hop", meta = (ClampMin = "0", Units = "cm/s"))
	float MaxChainSpeed = 1800.f;

	/** A hop that lands with the slide input held, or pressed this long before landing, slides on at once (no cooldown). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Slide Hop", meta = (ClampMin = "0", Units = "s"))
	float ChainSlideBufferTime = 0.15f;

	/** A slide started on a hop's landing keeps its landing speed this long before it starts to slow. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Slide Hop", meta = (ClampMin = "0", Units = "s"))
	float ChainSlideHoldTime = 0.25f;

	/** Ramp boost (Prompt 71): a slide moving down a slope steeper than this doesn't slow or time out, and speeds up. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ramp Boost", meta = (ClampMin = "0", ClampMax = "60", Units = "deg"))
	float RampMinAngle = 5.f;

	/** Speed gained per second on a ramp: this x the sine of the slope along the slide (20 deg: +581 cm/s a second). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ramp Boost", meta = (ClampMin = "0"))
	float RampAcceleration = 1700.f;

	/** A ramp can't raise the slide past this (2.5 x the base running speed of 900). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ramp Boost", meta = (ClampMin = "0", Units = "cm/s"))
	float MaxRampSpeed = 2250.f;

	/** Capsule half-height while sliding (standing is 96). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Slide", meta = (ClampMin = "20", Units = "cm"))
	float CapsuleHalfHeight = 48.f;

	/** How far the camera dips during the slide (the capsule drop is compensated). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Slide", meta = (ClampMin = "0", Units = "cm"))
	float CameraDip = 20.f;

	/** Cooldown from slide start (GE_Cooldown_Slide). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Slide", meta = (ClampMin = "0", Units = "s"))
	float Cooldown = 1.f;
};

/**
 * Tuning for GA_Dash (DA_DashSettings). Distance and ExitSpeed are the values at the base Move Speed: AGSCharacter
 * scales them by its speed ratio (MoveSpeed / base walk speed, at least 1) when a dash starts. Duration doesn't
 * scale, so a faster player's dash covers more ground in the same time.
 */
UCLASS(BlueprintType, Const)
class BANDITBALLER_API UGSDashSettings : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Distance, ExitSpeed and the dash's speed (distance / duration) for a speed ratio (AGSCharacter::GetMoveSpeedRatio). */
	float GetDistance(float SpeedRatio = 1.f) const { return Distance * SpeedRatio; }
	float GetExitSpeed(float SpeedRatio = 1.f) const { return ExitSpeed * SpeedRatio; }
	float GetDashSpeed(float SpeedRatio = 1.f) const { return GetDistance(SpeedRatio) / FMath::Max(Duration, 0.01f); }

	/** Distance covered by one dash. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dash", meta = (ClampMin = "0", Units = "cm"))
	float Distance = 600.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dash", meta = (ClampMin = "0.02", Units = "s"))
	float Duration = 0.15f;

	/** Horizontal speed kept when the dash ends. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dash", meta = (ClampMin = "0", Units = "cm/s"))
	float ExitSpeed = 900.f;

	/** Damage is ignored (State.Invulnerable) for this long after the dash starts. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dash", meta = (ClampMin = "0", Units = "s"))
	float InvulnerabilityDuration = 0.25f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dash")
	bool bAllowInAir = true;

	/**
	 * Charges the player starts a run with. The Dash Charge upgrade adds the ExtraDashCharges attribute on top. 0 (the
	 * asset since Prompt 61d): the dash is earned in a run; with no charge the dash input does nothing.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Charges", meta = (ClampMin = "0"))
	int32 MaxCharges = 2;

	/** Seconds to recharge one charge (charges recharge one after another). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Charges", meta = (ClampMin = "0", Units = "s"))
	float RechargeTime = 3.f;
};
