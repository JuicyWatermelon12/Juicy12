// BanditBaller

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GSMovementSettings.generated.h"

class UMaterialInterface;

/**
 * One camera preset (Prompt 61b): the over-the-shoulder boom while not aiming, and the aim view it blends to.
 * The height is the boom's pivot (spring arm TargetOffset Z, world space), so the camera stays that much higher at
 * every mouse pitch; the shoulder offset (socket offset) keeps the player beside the crosshair.
 */
USTRUCT(BlueprintType)
struct FGSCameraPreset
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera")
	FText DisplayName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "0", Units = "cm"))
	float ArmLength = 350.f;

	/** Spring arm socket offset (X fwd, Y right, Z up). Y is mirrored by the shoulder swap. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera")
	FVector ShoulderOffset = FVector(0.f, 60.f, 60.f);

	/** Boom pivot above the capsule center (world Z), on top of the shoulder offset. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera", meta = (Units = "cm"))
	float PivotHeight = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "5", ClampMax = "170"))
	float DefaultFOV = 90.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Aim", meta = (ClampMin = "0", Units = "cm"))
	float AimArmLength = 180.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Aim", meta = (ClampMin = "5", ClampMax = "170"))
	float AimFOV = 65.f;

	/** Boom pivot height while aiming. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Aim", meta = (Units = "cm"))
	float AimPivotHeight = 0.f;
};

/**
 * All player movement and camera tuning. Assigned on BP_GSCharacter (DA_PlayerMovementSettings).
 * MaxWalkSpeed seeds the GAS MoveSpeed attribute, which then drives CharacterMovement so buffs still apply.
 */
UCLASS(BlueprintType, Const)
class BANDITBALLER_API UGSMovementSettings : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	// --- Ground ---

	/** Starting value of the MoveSpeed attribute (cm/s). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ground", meta = (ClampMin = "0", Units = "cm/s"))
	float MaxWalkSpeed = 900.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ground", meta = (ClampMin = "0"))
	float MaxAcceleration = 6000.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ground", meta = (ClampMin = "0"))
	float BrakingDecelerationWalking = 4000.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ground", meta = (ClampMin = "0"))
	float GroundFriction = 10.f;

	// --- Air ---

	/** 0..1, how much lateral control the player has while falling. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Air", meta = (ClampMin = "0", ClampMax = "1"))
	float AirControl = 0.9f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Air", meta = (ClampMin = "0"))
	float AirControlBoostMultiplier = 2.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Air", meta = (ClampMin = "0"))
	float BrakingDecelerationFalling = 1500.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Air", meta = (ClampMin = "0"))
	float GravityScale = 1.75f;

	// --- Jump ---

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Jump", meta = (ClampMin = "0"))
	float JumpZVelocity = 800.f;

	/** Seconds after walking off a ledge during which a jump is still allowed. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Jump", meta = (ClampMin = "0", Units = "s"))
	float CoyoteTime = 0.12f;

	/**
	 * Upward speed each air jump (ExtraJumps attribute) sets, the same for every air jump whether the player is still
	 * rising or already falling fast, so each one adds the same height from where it starts.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Jump", meta = (ClampMin = "0", Units = "cm/s"))
	float AirJumpZVelocity = 800.f;

	// --- Wall kick (Prompt 80, the Wall Kick item: WallKicks attribute) ---

	/** A wall kick needs a wall within this distance of the capsule's side (cm). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Wall Kick", meta = (ClampMin = "0", Units = "cm"))
	float WallKickReach = 60.f;

	/** ... steeper than this (degrees from the ground; 90 = a vertical wall). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Wall Kick", meta = (ClampMin = "0", ClampMax = "90", Units = "deg"))
	float WallKickMinSteepness = 70.f;

	/**
	 * Speed straight away from the wall, x the running speed (MaxWalkSpeed). The speed along the wall is kept, so the kick
	 * leaves at the running speed or more.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Wall Kick", meta = (ClampMin = "0"))
	float WallKickAwaySpeedScale = 1.f;

	/** Upward speed a kick sets; 0 = the normal jump's (JumpZVelocity), the same height as a jump from the ground. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Wall Kick", meta = (ClampMin = "0", Units = "cm/s"))
	float WallKickZVelocity = 0.f;

	/** No air braking for this long after a kick (s), so the kick carries across a gap without stick input. Landing ends it. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Wall Kick", meta = (ClampMin = "0", Units = "s"))
	float WallKickCarryTime = 0.4f;

	/** At least this long between two kicks (s), so a mashed jump button doesn't spend every kick on one wall at once. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Wall Kick", meta = (ClampMin = "0", Units = "s"))
	float WallKickCooldown = 0.2f;

	// --- Wall run (Prompt 81, the Wall Run item: WallRunTime attribute) ---

	/** A wall run lasts this + the WallRunTime attribute (s), when that is above 0 (one Common Wall Run: 1 + 0.5 = 1.5 s). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Wall Run", meta = (ClampMin = "0", Units = "s"))
	float WallRunBaseTime = 1.f;

	/** A wall run needs a wall within this distance of the capsule's side (cm), and keeps it in reach. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Wall Run", meta = (ClampMin = "0", Units = "cm"))
	float WallRunReach = 60.f;

	/** ... steeper than this (degrees from the ground). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Wall Run", meta = (ClampMin = "0", ClampMax = "90", Units = "deg"))
	float WallRunMinSteepness = 80.f;

	/** ... with at least this much wall around the character's height (cm): from half of it below the capsule's centre to half above. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Wall Run", meta = (ClampMin = "0", Units = "cm"))
	float WallRunMinWallHeight = 300.f;

	/** It starts at an air speed of at least this x the running speed (MaxWalkSpeed; Prompt 81e: the whole speed, not only the part along the wall); "running speed or more", with a little slack. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Wall Run", meta = (ClampMin = "0"))
	float WallRunStartSpeedScale = 0.9f;

	/** It ends when the speed along the wall falls below this x the running speed (something in the way). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Wall Run", meta = (ClampMin = "0"))
	float WallRunEndSpeedScale = 0.6f;

	/**
	 * It starts only with the move input within this angle of the run direction toward the wall (deg; Prompt 81e: 70, so W+A
	 * with the wall on the left starts it even with the camera a bit off); away from the wall, WallRunLeaveAngle. It ends
	 * when the input is let go or turns back past 80 deg.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Wall Run", meta = (ClampMin = "0", ClampMax = "90", Units = "deg"))
	float WallRunMaxInputAngle = 70.f;

	/**
	 * Prompt 81e: it starts only when moving along the wall, at most this far into it (deg; 70: at least a third of the speed
	 * along it). The run goes at the whole air speed (at least WallRunStartSpeedScale x running), turned along the wall.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Wall Run", meta = (ClampMin = "0", ClampMax = "89", Units = "deg"))
	float WallRunMaxApproachAngle = 70.f;

	/** A jump during a wall run pushes off: away at this x the running speed, up at WallRunPushZVelocity (0 = the jump's), the speed along the wall kept. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Wall Run", meta = (ClampMin = "0"))
	float WallRunPushAwaySpeedScale = 1.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Wall Run", meta = (ClampMin = "0", Units = "cm/s"))
	float WallRunPushZVelocity = 0.f;

	/**
	 * Prompt 81c: move input pointing away from the wall by more than this from the run direction (deg; W+A or A alone with
	 * the wall on the right) steps off the wall: the run ends with a sidestep away.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Wall Run", meta = (ClampMin = "0", ClampMax = "90", Units = "deg"))
	float WallRunLeaveAngle = 30.f;

	/** The sidestep off the wall: away from it at this x the running speed, no lift, the speed along the wall kept. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Wall Run", meta = (ClampMin = "0"))
	float WallRunLeaveSpeedScale = 0.5f;

	/**
	 * Prompt 81d: after a run ends (jumped, stepped or timed off) or a kick off a wall, a new run on that same wall waits this
	 * long (s), so the player doesn't snap straight back on. Another wall: no wait. Runs per jump: the WallRuns attribute.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Wall Run", meta = (ClampMin = "0", Units = "s"))
	float WallRunReattachDelay = 0.3f;

	/** How far the body tilts while running on a wall (deg; about the capsule's centre: feet toward the wall, head away), and how fast it tilts in and out (deg/s). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Wall Run", meta = (ClampMin = "0", ClampMax = "60", Units = "deg"))
	float WallRunLeanAngle = 20.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Wall Run", meta = (ClampMin = "0"))
	float WallRunLeanSpeed = 120.f;

	// --- Rotation ---

	/** Yaw rate (deg/s) when orienting to movement. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rotation", meta = (ClampMin = "0"))
	float MoveRotationRate = 900.f;

	/** Yaw rate (deg/s) when turning to face the camera while aiming/firing. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rotation", meta = (ClampMin = "0"))
	float AimRotationRate = 1440.f;

	// --- Camera ---

	/**
	 * The camera presets (Prompt 61b), picked with gs.Camera.Preset (-1 = DefaultCameraPreset). Index 0 is the camera
	 * from before 61b, aiming included. The class default fills four: see the constructor.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera")
	TArray<FGSCameraPreset> CameraPresets;

	/** The preset used while gs.Camera.Preset is -1 (its default). 3 since Prompt 61e (was 2). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "0"))
	int32 DefaultCameraPreset = 3;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera")
	bool bEnableCameraLag = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "0"))
	float CameraLagSpeed = 15.f;

	/** Interp speed when swapping shoulders. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "0"))
	float ShoulderSwapInterpSpeed = 10.f;

	/** Interp speed for the blend in and out of aim (arm, FOV, pivot height and the tilt-shift fade). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Aim", meta = (ClampMin = "0"))
	float AimInterpSpeed = 12.f;

	/**
	 * Where the shot's spread cone starts, behind the player along the crosshair's ray (Prompt 61b). The weapon's spread
	 * is an angle; from a camera further back the same angle would cover a wider patch at the target and miss more. These
	 * are the arms from before 61b (hip 350, aiming 180), so spread lands the same at any target in every preset. A camera
	 * closer than this starts the cone at the camera, as before.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Aim", meta = (ClampMin = "0", Units = "cm"))
	float HipSpreadApexDistance = 350.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Aim", meta = (ClampMin = "0", Units = "cm"))
	float AimSpreadApexDistance = 180.f;

	// --- Camera collision (Prompt 61b) ---

	/**
	 * Radius of the soft probe swept from the boom's pivot to the camera each frame. It is wider than the boom's own
	 * probe (12 cm, the hard limit that still snaps), so the camera starts easing in before the hard probe would hit.
	 * 0 = no soft probe (only the boom's snap, as before 61b).
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera Collision", meta = (ClampMin = "0", Units = "cm"))
	float SoftProbeRadius = 30.f;

	/** How fast the arm shortens when the soft probe hits (FInterpTo speed on the arm fraction). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera Collision", meta = (ClampMin = "0"))
	float CollisionPullInSpeed = 18.f;

	/** How fast the arm grows back once the way is clear. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera Collision", meta = (ClampMin = "0"))
	float CollisionPullOutSpeed = 4.f;

	// --- Tilt-shift (Prompt 61b; strength from gs.Camera.TiltShift, 0 = off and no pass) ---

	/** Post-process material (M_TiltShift): scalars Strength, TopBandEnd, BottomBandStart, MaxBlur. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tilt Shift")
	TSoftObjectPtr<UMaterialInterface> TiltShiftMaterial;

	/** Where the top band's blur has faded to nothing (0 = top of the screen, 0.5 = the crosshair). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tilt Shift", meta = (ClampMin = "0", ClampMax = "0.45"))
	float TiltShiftTopBandEnd = 0.25f;

	/**
	 * Where the bottom band's blur starts at the earliest (1 = bottom of the screen). It starts lower when the player's
	 * feet are lower on the screen than this, plus TiltShiftPlayerMargin, so the player is never blurred.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tilt Shift", meta = (ClampMin = "0.55", ClampMax = "1"))
	float TiltShiftBottomBandStart = 0.78f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tilt Shift", meta = (ClampMin = "0", ClampMax = "0.2"))
	float TiltShiftPlayerMargin = 0.03f;

	/** Blur radius at the screen's edge at strength 1, as a fraction of the screen height. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tilt Shift", meta = (ClampMin = "0", ClampMax = "0.05"))
	float TiltShiftMaxBlur = 0.012f;

	UGSMovementSettings();

	/** The preset at Index, clamped to the list (a default preset when the list is empty). */
	const FGSCameraPreset& GetCameraPreset(int32 Index) const;
	int32 GetNumCameraPresets() const { return CameraPresets.Num(); }
};
