// BanditBaller

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "GSWeaponAnimInstance.generated.h"

class AGSCharacter;
class UGSWeaponAnimSet;
class UGSWeaponData;

/** Everything one evaluation needs, worked out on the game thread each frame (Prompt 66g). */
struct FGSWeaponAnimFrame
{
	// Locomotion
	float IdleTime = 0.f;
	float LocoPhase = 0.f;    // 0..1 through the walk / jog loops
	float LocoAlpha = 0.f;    // idle (0) -> moving (1)
	float JogAlpha = 0.f;     // walk (0) -> jog (1)
	float Direction = 0.f;    // degrees, 0 forward, 90 right
	// Air
	float AirAlpha = 0.f;
	float AirTime = 0.f;
	bool bJumpStart = false;
	float LandTime = -1.f;    // seconds since landing, < 0 = none
	// Upper body
	float RaiseAlpha = 0.f;   // the steady aim pose
	float AimInput = 0.f;     // aim offset Y (-1 down .. 1 up)
	float FireTime[2] = { -1.f, -1.f };
	float FireWeight[2] = { 0.f, 0.f };
	float ReloadAnimTime = 0.f;
	float ReloadAlpha = 0.f;
	// Aim correction (component space)
	float CorrectionAlpha = 0.f;
	bool bFullCorrection = false;
	FVector AimTargetCS = FVector::ZeroVector;
	FTransform WeaponAttach = FTransform::Identity; // the gun on its bone (UGSWeaponData::MeshTransform)
	FVector MuzzleOffset = FVector::ZeroVector;
	FName AttachBone = NAME_None;
};

/** Evaluates the pistol pose in code (no anim graph): see UGSWeaponAnimInstance. */
struct FGSWeaponAnimInstanceProxy : public FAnimInstanceProxy
{
	FGSWeaponAnimInstanceProxy() = default;
	explicit FGSWeaponAnimInstanceProxy(UAnimInstance* InAnimInstance) : FAnimInstanceProxy(InAnimInstance) {}

	/** Game thread, outside evaluation. */
	void SetAnimSet(const UGSWeaponAnimSet* InAnimSet) { AnimSet = InAnimSet; bCached = false; }

	const UGSWeaponAnimSet* AnimSet = nullptr;
	FGSWeaponAnimFrame Frame;

	/** Degrees the last evaluation's aim correction turned the chest (tests / debug; written on the worker thread). */
	float LastCorrectionDegrees = 0.f;

protected:
	virtual bool Evaluate(FPoseContext& Output) override;

private:
	void CacheMasks(const FBoneContainer& Bones);
	void ApplyAimCorrection(FCompactPose& Pose);
	FName CachedAttachBone = NAME_None;

	uint16 CachedSerial = 0;
	bool bCached = false;
	TArray<float> UpperBodyMask;
	int32 HandIndex = INDEX_NONE;
	int32 LowerSpineIndex = INDEX_NONE;
	int32 UpperSpineIndex = INDEX_NONE;
};

/**
 * Prompt 66g: the player's animation while a gun with an anim set (UGSWeaponData::AnimSet; the pistol) is the active gun.
 * A C++ anim instance with no anim graph: its proxy samples the set's sequences directly and layers them:
 *   1. Legs and body: idle, the walk and jog loops in eight directions on one shared phase (play rate follows the ground
 *      speed), the jump start and fall loop in the air, the landing additive after it.
 *   2. Upper body (UpperBodyBones and below): the steady aim pose while aiming, firing or just after a shot; the reload
 *      stretched to the reload's length; one fire kick (mesh-space additive) per shot; the pitch aim offset.
 *   3. While raised, a small chest turn so the muzzle points at what the crosshair is on.
 * The root is held still (the sets' root motion is ignored: CharacterMovement moves the capsule).
 * AGSCharacter switches its mesh to this class (and back to its default anim class) when the active gun changes.
 * Cosmetic only and local (TODO(co-op): the fire and reload counters it reads aren't replicated).
 */
UCLASS(Transient, NotBlueprintable)
class BANDITBALLER_API UGSWeaponAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	/** The set to play (null = the reference pose) and the gun it's for (its attach transform and muzzle). */
	void SetWeapon(const UGSWeaponAnimSet* InAnimSet, const UGSWeaponData* InWeaponData);

	const UGSWeaponAnimSet* GetAnimSet() const { return AnimSet; }
	const UGSWeaponData* GetWeaponData() const { return WeaponData; }

	// --- Tests / debug (game thread) ---
	int32 GetFireKicksStarted() const { return FireKicksStarted; }
	bool IsFireKickPlaying() const { return Frame.FireWeight[0] > 0.f; }
	float GetFireKickTime() const { return Frame.FireTime[0]; }
	int32 GetReloadsStarted() const { return ReloadsStarted; }
	bool IsReloadPlaying() const { return bReloadActive; }
	float GetReloadDuration() const { return ReloadDuration; }
	/** How far through the reload animation (0..1). */
	float GetReloadProgress() const { return ReloadDuration > 0.f ? FMath::Clamp(ReloadElapsed / ReloadDuration, 0.f, 1.f) : 0.f; }
	float GetAimInput() const { return Frame.AimInput; }
	float GetRaiseAlpha() const { return Frame.RaiseAlpha; }
	float GetLastCorrectionDegrees() const;
	const FGSWeaponAnimFrame& GetFrame() const { return Frame; }

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

private:
	void UpdateLocomotion(const AGSCharacter& Character, float DeltaSeconds);
	void UpdateAir(const AGSCharacter& Character, float DeltaSeconds);
	void UpdateUpperBody(const AGSCharacter& Character, float DeltaSeconds);
	void UpdateAimCorrection(const AGSCharacter& Character);

	UPROPERTY(Transient)
	TObjectPtr<const UGSWeaponAnimSet> AnimSet;

	UPROPERTY(Transient)
	TObjectPtr<const UGSWeaponData> WeaponData;

	FGSWeaponAnimFrame Frame;

	bool bWasFalling = false;
	int32 LastJumpCount = 0;
	int32 LastShotsSeen = 0;
	int32 LastReloadsSeen = 0;
	double LastShotTime = -1000.0;
	int32 FireKicksStarted = 0;
	int32 ReloadsStarted = 0;
	bool bReloadActive = false;
	float ReloadElapsed = 0.f;
	float ReloadDuration = 0.f;
	bool bSynced = false;
};
