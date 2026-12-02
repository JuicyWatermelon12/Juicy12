// BanditBaller

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GSWeaponAnimSet.generated.h"

class UAnimSequence;
class UBlendSpace;

/** One looping set in eight directions (Prompt 66g). Angles: 0 forward, 90 right, 180 back, 270 (-90) left. */
USTRUCT(BlueprintType)
struct FGSDirectionalAnims
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, Category = "Directions")
	TObjectPtr<UAnimSequence> Fwd;

	UPROPERTY(EditDefaultsOnly, Category = "Directions")
	TObjectPtr<UAnimSequence> FwdRight;

	UPROPERTY(EditDefaultsOnly, Category = "Directions")
	TObjectPtr<UAnimSequence> Right;

	UPROPERTY(EditDefaultsOnly, Category = "Directions")
	TObjectPtr<UAnimSequence> BwdRight;

	UPROPERTY(EditDefaultsOnly, Category = "Directions")
	TObjectPtr<UAnimSequence> Bwd;

	UPROPERTY(EditDefaultsOnly, Category = "Directions")
	TObjectPtr<UAnimSequence> BwdLeft;

	UPROPERTY(EditDefaultsOnly, Category = "Directions")
	TObjectPtr<UAnimSequence> Left;

	UPROPERTY(EditDefaultsOnly, Category = "Directions")
	TObjectPtr<UAnimSequence> FwdLeft;

	/** The animation 45 x Index degrees round from forward (0 = Fwd, 1 = FwdRight, ... 7 = FwdLeft). */
	const UAnimSequence* Get(int32 Index) const;

	/** The two animations either side of Angle (degrees, 0 = forward, clockwise) and the second one's weight. */
	void Pick(float Angle, int32& OutA, int32& OutB, float& OutWeightB) const;

	/** Play length at Angle (the two neighbours' lengths blended), for the shared phase. */
	float GetLength(float Angle) const;
};

/**
 * How the player holds, moves with, aims, fires and reloads one kind of gun (Prompt 66g). Set on a weapon's
 * UGSWeaponData::AnimSet; while that weapon is the active gun the player's mesh runs UGSWeaponAnimInstance with it.
 * A weapon without one (the rifle today) keeps the character's default animation blueprint (ABP_Unarmed).
 * Every number here is tuning; the animations are the engine mannequin's pistol set.
 */
UCLASS(BlueprintType, Const)
class BANDITBALLER_API UGSWeaponAnimSet : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	// --- Locomotion ---

	/** Standing still (full body, looping). */
	UPROPERTY(EditDefaultsOnly, Category = "Locomotion")
	TObjectPtr<UAnimSequence> Idle;

	UPROPERTY(EditDefaultsOnly, Category = "Locomotion")
	FGSDirectionalAnims Walk;

	UPROPERTY(EditDefaultsOnly, Category = "Locomotion")
	FGSDirectionalAnims Jog;

	/** Ground speed the walk set was made for (cm/s); it plays at speed / WalkSpeed. */
	UPROPERTY(EditDefaultsOnly, Category = "Locomotion", meta = (ClampMin = "1", Units = "cm/s"))
	float WalkSpeed = 300.f;

	/** Ground speed the jog set was made for (cm/s); between WalkSpeed and this the two sets blend. */
	UPROPERTY(EditDefaultsOnly, Category = "Locomotion", meta = (ClampMin = "1", Units = "cm/s"))
	float JogSpeed = 600.f;

	/** Below this ground speed the player stands (idle). */
	UPROPERTY(EditDefaultsOnly, Category = "Locomotion", meta = (ClampMin = "0", Units = "cm/s"))
	float MovingSpeed = 10.f;

	/** At this ground speed and above the idle is fully replaced by walking. */
	UPROPERTY(EditDefaultsOnly, Category = "Locomotion", meta = (ClampMin = "1", Units = "cm/s"))
	float FullyMovingSpeed = 150.f;

	/** Seconds to blend from standing into moving and back. */
	UPROPERTY(EditDefaultsOnly, Category = "Locomotion", meta = (ClampMin = "0.01", Units = "s"))
	float StartStopBlendTime = 0.15f;

	/** The legs never play slower or faster than this (the slide and the dash cap at the top). */
	UPROPERTY(EditDefaultsOnly, Category = "Locomotion", meta = (ClampMin = "0.1"))
	float MinPlayRate = 0.6f;

	UPROPERTY(EditDefaultsOnly, Category = "Locomotion", meta = (ClampMin = "0.1"))
	float MaxPlayRate = 1.6f;

	/** How fast the moving direction follows the velocity (degrees per second). */
	UPROPERTY(EditDefaultsOnly, Category = "Locomotion", meta = (ClampMin = "1", Units = "Degrees"))
	float DirectionTurnRate = 720.f;

	// --- Jumping ---

	/** Leaving the ground with a jump (played once, then FallLoop). */
	UPROPERTY(EditDefaultsOnly, Category = "Jump")
	TObjectPtr<UAnimSequence> JumpStart;

	UPROPERTY(EditDefaultsOnly, Category = "Jump")
	TObjectPtr<UAnimSequence> FallLoop;

	/** Played on landing as an additive over the ground pose, fading out over its length. */
	UPROPERTY(EditDefaultsOnly, Category = "Jump")
	TObjectPtr<UAnimSequence> LandAdditive;

	/** Seconds to blend into and out of the air poses. */
	UPROPERTY(EditDefaultsOnly, Category = "Jump", meta = (ClampMin = "0.01", Units = "s"))
	float AirBlendTime = 0.12f;

	// --- Aiming ---

	/** The steady aim pose (upper body) while aiming, while firing and just after a shot. */
	UPROPERTY(EditDefaultsOnly, Category = "Aim")
	TObjectPtr<UAnimSequence> AimPose;

	/** Pitch aim offset (mesh-space additive), input Y = camera pitch / AimOffsetPitchRange. */
	UPROPERTY(EditDefaultsOnly, Category = "Aim")
	TObjectPtr<UBlendSpace> AimOffset;

	/** Camera pitch (degrees) that is a full +1 / -1 on the aim offset. */
	UPROPERTY(EditDefaultsOnly, Category = "Aim", meta = (ClampMin = "1", Units = "Degrees"))
	float AimOffsetPitchRange = 90.f;

	/** Seconds to raise the gun into the aim pose, and to lower it again. */
	UPROPERTY(EditDefaultsOnly, Category = "Aim", meta = (ClampMin = "0.01", Units = "s"))
	float RaiseTime = 0.1f;

	UPROPERTY(EditDefaultsOnly, Category = "Aim", meta = (ClampMin = "0.01", Units = "s"))
	float LowerTime = 0.25f;

	/** The gun stays raised this long after a shot. */
	UPROPERTY(EditDefaultsOnly, Category = "Aim", meta = (ClampMin = "0", Units = "s"))
	float RaiseHoldAfterShot = 0.6f;

	/**
	 * While raised, the chest turns the rest of the way so the muzzle points at what the crosshair is on (split over the two
	 * spine bones below), at most this many degrees. 0 = off (the aim offset alone).
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Aim", meta = (ClampMin = "0", Units = "Degrees"))
	float AimCorrectionMaxAngle = 25.f;

	UPROPERTY(EditDefaultsOnly, Category = "Aim")
	FName AimCorrectionLowerBone = TEXT("spine_03");

	UPROPERTY(EditDefaultsOnly, Category = "Aim")
	FName AimCorrectionUpperBone = TEXT("spine_05");

	/** What the crosshair is on is found with a trace this long; nearer than AimCorrectionMinDistance to the gun it is pushed out. */
	UPROPERTY(EditDefaultsOnly, Category = "Aim", meta = (ClampMin = "100", Units = "cm"))
	float AimTraceDistance = 10000.f;

	UPROPERTY(EditDefaultsOnly, Category = "Aim", meta = (ClampMin = "0", Units = "cm"))
	float AimCorrectionMinDistance = 300.f;

	// --- Firing and reloading (upper body only) ---

	/** One kick per shot (mesh-space additive), restarted by the next shot. */
	UPROPERTY(EditDefaultsOnly, Category = "Fire")
	TObjectPtr<UAnimSequence> Fire;

	UPROPERTY(EditDefaultsOnly, Category = "Fire", meta = (ClampMin = "0.1"))
	float FirePlayRate = 1.f;

	/** A kick cut short by the next shot fades out over this long instead of popping. */
	UPROPERTY(EditDefaultsOnly, Category = "Fire", meta = (ClampMin = "0.01", Units = "s"))
	float FireCrossfadeTime = 0.06f;

	/** Stretched to the reload's length (the weapon's ReloadTime / the ReloadSpeed attribute). */
	UPROPERTY(EditDefaultsOnly, Category = "Reload")
	TObjectPtr<UAnimSequence> Reload;

	UPROPERTY(EditDefaultsOnly, Category = "Reload", meta = (ClampMin = "0.01", Units = "s"))
	float ReloadBlendIn = 0.1f;

	UPROPERTY(EditDefaultsOnly, Category = "Reload", meta = (ClampMin = "0.01", Units = "s"))
	float ReloadBlendOut = 0.15f;

	/** The upper body (aim pose, fire, reload, aim offset) is these bones and everything under them. */
	UPROPERTY(EditDefaultsOnly, Category = "Layering")
	TArray<FName> UpperBodyBones = { TEXT("spine_01"), TEXT("ik_hand_root") };
};
