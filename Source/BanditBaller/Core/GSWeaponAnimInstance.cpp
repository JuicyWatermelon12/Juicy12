// BanditBaller

#include "GSWeaponAnimInstance.h"
#include "AbilitySystemComponent.h"
#include "Animation/AimOffsetBlendSpace.h"
#include "Animation/AnimSequence.h"
#include "Animation/BlendSpace.h"
#include "AnimationRuntime.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "GSCharacter.h"
#include "GSGameplayTags.h"
#include "GSWeapon.h"
#include "GSWeaponAnimSet.h"
#include "GSWeaponComponent.h"
#include "GSWeaponData.h"

// ---------------------------------------------------------------------------
// FGSDirectionalAnims
// ---------------------------------------------------------------------------

const UAnimSequence* FGSDirectionalAnims::Get(int32 Index) const
{
	switch (((Index % 8) + 8) % 8)
	{
	case 0: return Fwd;
	case 1: return FwdRight;
	case 2: return Right;
	case 3: return BwdRight;
	case 4: return Bwd;
	case 5: return BwdLeft;
	case 6: return Left;
	default: return FwdLeft;
	}
}

void FGSDirectionalAnims::Pick(float Angle, int32& OutA, int32& OutB, float& OutWeightB) const
{
	const float Wrapped = FMath::Fmod(FMath::Fmod(Angle, 360.f) + 360.f, 360.f);
	const float Slot = Wrapped / 45.f;
	OutA = FMath::FloorToInt(Slot) % 8;
	OutB = (OutA + 1) % 8;
	OutWeightB = Slot - FMath::FloorToFloat(Slot);
}

float FGSDirectionalAnims::GetLength(float Angle) const
{
	int32 A, B;
	float WeightB;
	Pick(Angle, A, B, WeightB);
	const float LengthA = Get(A) ? Get(A)->GetPlayLength() : 1.f;
	const float LengthB = Get(B) ? Get(B)->GetPlayLength() : LengthA;
	return FMath::Lerp(LengthA, LengthB, WeightB);
}

// ---------------------------------------------------------------------------
// Pose helpers (file-local names unique to this file: unity build)
// ---------------------------------------------------------------------------

namespace
{
	/** The "no change" value of an additive bone (scale is stored as a delta). */
	const FTransform WeaponAnimAdditiveIdentity(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector);

	float WeaponAnimApproach(float Current, float Target, float DeltaSeconds, float BlendTime)
	{
		const float Step = BlendTime > 0.f ? DeltaSeconds / BlendTime : 1.f;
		return Current < Target ? FMath::Min(Current + Step, Target) : FMath::Max(Current - Step, Target);
	}

	/** Samples Sequence into Out at Time. The root is held still: CharacterMovement moves the capsule, not the clips. */
	void WeaponAnimSample(const UAnimSequenceBase* Sequence, float Time, bool bLoop, FPoseContext& Out, bool bAdditive)
	{
		if (!Sequence)
		{
			Out.ResetToRefPose();
			return;
		}
		const float Length = Sequence->GetPlayLength();
		float At = Time;
		if (Length > 0.f)
		{
			At = bLoop ? FMath::Fmod(FMath::Fmod(Time, Length) + Length, Length) : FMath::Clamp(Time, 0.f, Length);
		}
		FAnimationPoseData Data = { Out.Pose, Out.Curve, Out.CustomAttributes };
		Sequence->GetAnimationPose(Data, FAnimExtractContext(static_cast<double>(At), false, FDeltaTimeRecord(), bLoop));
		Out.Pose[FCompactPoseBoneIndex(0)] = bAdditive ? WeaponAnimAdditiveIdentity : FTransform::Identity;
	}

	/** InOut = lerp(InOut, Target, Alpha x Mask) per bone (no mask = every bone). */
	void WeaponAnimLerp(FCompactPose& InOut, const FCompactPose& Target, float Alpha, const TArray<float>* Mask)
	{
		if (Alpha <= 0.f)
		{
			return;
		}
		for (const FCompactPoseBoneIndex Bone : InOut.ForEachBoneIndex())
		{
			const float Weight = Alpha * (Mask ? (*Mask)[Bone.GetInt()] : 1.f);
			if (Weight >= 1.f)
			{
				InOut[Bone] = Target[Bone];
			}
			else if (Weight > 0.f)
			{
				InOut[Bone].BlendWith(Target[Bone], Weight);
			}
		}
	}

	/** Base += Additive x Weight. */
	void WeaponAnimAccumulate(FPoseContext& Base, FPoseContext& Additive, float Weight, EAdditiveAnimationType Type)
	{
		FAnimationPoseData BaseData = { Base.Pose, Base.Curve, Base.CustomAttributes };
		const FAnimationPoseData AdditiveData = { Additive.Pose, Additive.Curve, Additive.CustomAttributes };
		FAnimationRuntime::AccumulateAdditivePose(BaseData, AdditiveData, Weight, Type);
	}

	/** Keeps an additive to the masked bones (the rest becomes "no change"). */
	void WeaponAnimMaskAdditive(FCompactPose& Additive, const TArray<float>& Mask)
	{
		for (const FCompactPoseBoneIndex Bone : Additive.ForEachBoneIndex())
		{
			if (Mask[Bone.GetInt()] <= 0.f)
			{
				Additive[Bone] = WeaponAnimAdditiveIdentity;
			}
		}
	}

	/** One directional set at the shared phase: the two animations either side of the moving direction, blended. */
	void WeaponAnimSampleDirectional(const FGSDirectionalAnims& Set, const FGSWeaponAnimFrame& Frame, FPoseContext& Out)
	{
		int32 A, B;
		float WeightB;
		Set.Pick(Frame.Direction, A, B, WeightB);
		const UAnimSequence* AnimA = Set.Get(A);
		WeaponAnimSample(AnimA, Frame.LocoPhase * (AnimA ? AnimA->GetPlayLength() : 0.f), true, Out, false);
		const UAnimSequence* AnimB = Set.Get(B);
		if (WeightB > 0.f && AnimB)
		{
			FPoseContext Other(Out);
			WeaponAnimSample(AnimB, Frame.LocoPhase * AnimB->GetPlayLength(), true, Other, false);
			WeaponAnimLerp(Out.Pose, Other.Pose, WeightB, nullptr);
		}
	}
}

// ---------------------------------------------------------------------------
// FGSWeaponAnimInstanceProxy (worker thread)
// ---------------------------------------------------------------------------

void FGSWeaponAnimInstanceProxy::CacheMasks(const FBoneContainer& Bones)
{
	const int32 Num = Bones.GetCompactPoseNumBones();
	if (bCached && CachedSerial == Bones.GetSerialNumber() && UpperBodyMask.Num() == Num && CachedAttachBone == Frame.AttachBone)
	{
		return;
	}
	bCached = true;
	CachedSerial = Bones.GetSerialNumber();
	CachedAttachBone = Frame.AttachBone;

	auto ToCompact = [&Bones](FName Name) -> int32
	{
		const int32 MeshIndex = Name.IsNone() ? INDEX_NONE : Bones.GetPoseBoneIndexForBoneName(Name);
		if (MeshIndex == INDEX_NONE)
		{
			return INDEX_NONE;
		}
		const FCompactPoseBoneIndex Compact = Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(MeshIndex));
		return Compact.IsValid() ? Compact.GetInt() : INDEX_NONE;
	};

	TSet<int32> Roots;
	for (const FName Name : AnimSet->UpperBodyBones)
	{
		const int32 Index = ToCompact(Name);
		if (Index != INDEX_NONE)
		{
			Roots.Add(Index);
		}
	}
	// Compact poses list parents before children, so one pass marks every bone under a root.
	UpperBodyMask.Init(0.f, Num);
	for (int32 Index = 0; Index < Num; ++Index)
	{
		const FCompactPoseBoneIndex Parent = Bones.GetParentBoneIndex(FCompactPoseBoneIndex(Index));
		const bool bUpper = Roots.Contains(Index) || (Parent.IsValid() && UpperBodyMask[Parent.GetInt()] > 0.f);
		UpperBodyMask[Index] = bUpper ? 1.f : 0.f;
	}
	HandIndex = ToCompact(Frame.AttachBone);
	LowerSpineIndex = ToCompact(AnimSet->AimCorrectionLowerBone);
	UpperSpineIndex = ToCompact(AnimSet->AimCorrectionUpperBone);
}

bool FGSWeaponAnimInstanceProxy::Evaluate(FPoseContext& Output)
{
	if (!AnimSet)
	{
		Output.ResetToRefPose();
		return true;
	}
	const UGSWeaponAnimSet& Set = *AnimSet;
	const FGSWeaponAnimFrame& F = Frame;
	CacheMasks(Output.Pose.GetBoneContainer());

	// 1. On the ground: the idle, with walking / jogging blended over it by speed.
	WeaponAnimSample(Set.Idle, F.IdleTime, true, Output, false);
	if (F.LocoAlpha > 0.f)
	{
		FPoseContext Moving(Output);
		if (F.JogAlpha >= 1.f)
		{
			WeaponAnimSampleDirectional(Set.Jog, F, Moving);
		}
		else
		{
			WeaponAnimSampleDirectional(Set.Walk, F, Moving);
			if (F.JogAlpha > 0.f)
			{
				FPoseContext Jogging(Output);
				WeaponAnimSampleDirectional(Set.Jog, F, Jogging);
				WeaponAnimLerp(Moving.Pose, Jogging.Pose, F.JogAlpha, nullptr);
			}
		}
		WeaponAnimLerp(Output.Pose, Moving.Pose, F.LocoAlpha, nullptr);
	}

	// 2. In the air: the jump start (after a jump), then the fall loop.
	if (F.AirAlpha > 0.f && Set.FallLoop)
	{
		FPoseContext Air(Output);
		const float StartLength = Set.JumpStart ? Set.JumpStart->GetPlayLength() : 0.f;
		if (F.bJumpStart && F.AirTime < StartLength)
		{
			WeaponAnimSample(Set.JumpStart, F.AirTime, false, Air, false);
		}
		else
		{
			const float FallTime = F.bJumpStart ? F.AirTime - StartLength : F.AirTime;
			WeaponAnimSample(Set.FallLoop, FallTime, true, Air, false);
			if (F.bJumpStart && Set.JumpStart && FallTime < Set.AirBlendTime)
			{
				FPoseContext StartEnd(Output);
				WeaponAnimSample(Set.JumpStart, StartLength, false, StartEnd, false);
				WeaponAnimLerp(StartEnd.Pose, Air.Pose, FallTime / Set.AirBlendTime, nullptr);
				Air.Pose.CopyBonesFrom(StartEnd.Pose);
			}
		}
		WeaponAnimLerp(Output.Pose, Air.Pose, F.AirAlpha, nullptr);
	}

	// 3. Landing: the recovery additive, fading out as it plays.
	if (F.LandTime >= 0.f && Set.LandAdditive)
	{
		const float Length = Set.LandAdditive->GetPlayLength();
		if (Length > 0.f && F.LandTime < Length)
		{
			FPoseContext Land(Output, true);
			WeaponAnimSample(Set.LandAdditive, F.LandTime, false, Land, true);
			const float Weight = (1.f - F.LandTime / Length) * (1.f - F.AirAlpha);
			WeaponAnimAccumulate(Output, Land, Weight, Set.LandAdditive->GetAdditiveAnimType());
			Output.Pose.NormalizeRotations(); // the blends below expect normalized rotations
		}
	}

	// 4. Upper body: the steady aim pose while raised.
	if (F.RaiseAlpha > 0.f && Set.AimPose)
	{
		FPoseContext Aim(Output);
		WeaponAnimSample(Set.AimPose, F.IdleTime, true, Aim, false);
		WeaponAnimLerp(Output.Pose, Aim.Pose, F.RaiseAlpha, &UpperBodyMask);
	}

	// 5. Upper body: the reload, stretched to the reload's length.
	if (F.ReloadAlpha > 0.f && Set.Reload)
	{
		FPoseContext Reload(Output);
		WeaponAnimSample(Set.Reload, F.ReloadAnimTime, false, Reload, false);
		WeaponAnimLerp(Output.Pose, Reload.Pose, F.ReloadAlpha, &UpperBodyMask);
	}

	// 6. Upper body: the fire kick (the newest, and one cut short by it fading out).
	if (Set.Fire)
	{
		for (int32 Slot = 0; Slot < 2; ++Slot)
		{
			if (F.FireWeight[Slot] > 0.f && F.FireTime[Slot] >= 0.f)
			{
				FPoseContext Kick(Output, true);
				WeaponAnimSample(Set.Fire, F.FireTime[Slot], false, Kick, true);
				WeaponAnimMaskAdditive(Kick.Pose, UpperBodyMask);
				WeaponAnimAccumulate(Output, Kick, F.FireWeight[Slot], Set.Fire->GetAdditiveAnimType());
			}
		}
	}

	// 7. Upper body: the pitch aim offset.
	if (Set.AimOffset)
	{
		TArray<FBlendSampleData> Samples;
		int32 Triangle = INDEX_NONE;
		if (Set.AimOffset->GetSamplesFromBlendInput(FVector(0.f, F.AimInput, 0.f), Samples, Triangle, false))
		{
			FPoseContext Offset(Output, true);
			FAnimationPoseData Data = { Offset.Pose, Offset.Curve, Offset.CustomAttributes };
			Set.AimOffset->GetAnimationPose(Samples, FAnimExtractContext(0.0), Data);
			Offset.Pose[FCompactPoseBoneIndex(0)] = WeaponAnimAdditiveIdentity;
			WeaponAnimMaskAdditive(Offset.Pose, UpperBodyMask);
			const EAdditiveAnimationType Type = Set.AimOffset->IsA<UAimOffsetBlendSpace>() ? AAT_RotationOffsetMeshSpace : AAT_LocalSpaceBase;
			WeaponAnimAccumulate(Output, Offset, 1.f, Type);
		}
	}
	Output.Pose.NormalizeRotations();

	// 8. While raised: the chest turns the rest of the way to the crosshair.
	ApplyAimCorrection(Output.Pose);
	return true;
}

void FGSWeaponAnimInstanceProxy::ApplyAimCorrection(FCompactPose& Pose)
{
	LastCorrectionDegrees = 0.f;
	const FGSWeaponAnimFrame& F = Frame;
	if (F.CorrectionAlpha <= 0.f || !AnimSet || AnimSet->AimCorrectionMaxAngle <= 0.f
		|| HandIndex == INDEX_NONE || LowerSpineIndex == INDEX_NONE || UpperSpineIndex == INDEX_NONE)
	{
		return;
	}

	// Component-space transforms (parents before children).
	TArray<FTransform, TInlineAllocator<128>> Component;
	Component.SetNum(Pose.GetNumBones());
	for (const FCompactPoseBoneIndex Bone : Pose.ForEachBoneIndex())
	{
		const FCompactPoseBoneIndex Parent = Pose.GetParentBoneIndex(Bone);
		Component[Bone.GetInt()] = Parent.IsValid() ? Pose[Bone] * Component[Parent.GetInt()] : Pose[Bone];
	}

	const FTransform Gun = F.WeaponAttach * Component[HandIndex];
	const FVector Muzzle = Gun.TransformPosition(F.MuzzleOffset);
	const FVector Barrel = Gun.GetUnitAxis(EAxis::X);
	FVector Desired = (F.AimTargetCS - Muzzle).GetSafeNormal();
	if (Desired.IsNearlyZero())
	{
		return;
	}
	if (!F.bFullCorrection)
	{
		// The body doesn't face the camera: only the pitch follows the crosshair, the gun keeps its heading.
		const FVector Flat = FVector(Barrel.X, Barrel.Y, 0.f).GetSafeNormal();
		if (Flat.IsNearlyZero())
		{
			return;
		}
		const float Pitch = FMath::Asin(FMath::Clamp(Desired.Z, -1.f, 1.f));
		Desired = Flat * FMath::Cos(Pitch) + FVector::UpVector * FMath::Sin(Pitch);
	}

	const FQuat Delta = FQuat::FindBetweenNormals(Barrel, Desired);
	const float Angle = FMath::RadiansToDegrees(Delta.GetAngle());
	if (Angle < KINDA_SMALL_NUMBER)
	{
		return;
	}
	const float Scale = F.CorrectionAlpha * FMath::Min(1.f, AnimSet->AimCorrectionMaxAngle / Angle);
	LastCorrectionDegrees = Angle * Scale;

	// Half the turn on each spine bone: rotating a bone by Q in component space turns everything under it (the arms and
	// the gun) by Q, so the two halves add up to the whole turn. Each bone's new local rotation, from the original
	// component-space rotations: Parent^-1 * Half * Bone.
	const FQuat Half = FQuat::Slerp(FQuat::Identity, Delta, 0.5f * Scale);
	for (const int32 Index : { LowerSpineIndex, UpperSpineIndex })
	{
		const FCompactPoseBoneIndex Bone(Index);
		const FCompactPoseBoneIndex Parent = Pose.GetParentBoneIndex(Bone);
		const FQuat ParentRotation = Parent.IsValid() ? Component[Parent.GetInt()].GetRotation() : FQuat::Identity;
		Pose[Bone].SetRotation((ParentRotation.Inverse() * Half * Component[Index].GetRotation()).GetNormalized());
	}
}

// ---------------------------------------------------------------------------
// UGSWeaponAnimInstance (game thread)
// ---------------------------------------------------------------------------

FAnimInstanceProxy* UGSWeaponAnimInstance::CreateAnimInstanceProxy()
{
	return new FGSWeaponAnimInstanceProxy(this);
}

void UGSWeaponAnimInstance::DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy)
{
	delete static_cast<FGSWeaponAnimInstanceProxy*>(InProxy);
}

void UGSWeaponAnimInstance::SetWeapon(const UGSWeaponAnimSet* InAnimSet, const UGSWeaponData* InWeaponData)
{
	if (AnimSet == InAnimSet && WeaponData == InWeaponData)
	{
		return;
	}
	AnimSet = InAnimSet;
	WeaponData = InWeaponData;
	bSynced = false; // the shot / reload counters are picked up next update: equipping plays no kick or reload
	GetProxyOnGameThread<FGSWeaponAnimInstanceProxy>().SetAnimSet(InAnimSet);
}

float UGSWeaponAnimInstance::GetLastCorrectionDegrees() const
{
	return GetProxyOnGameThread<FGSWeaponAnimInstanceProxy>().LastCorrectionDegrees;
}

void UGSWeaponAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	const AGSCharacter* Character = Cast<AGSCharacter>(TryGetPawnOwner());
	if (Character && AnimSet)
	{
		if (!bSynced)
		{
			LastShotsSeen = Character->GetShotsFiredCount();
			LastReloadsSeen = Character->GetReloadsStartedCount();
			LastJumpCount = Character->JumpCurrentCount;
			bWasFalling = Character->GetCharacterMovement() && Character->GetCharacterMovement()->IsFalling();
			bSynced = true;
		}
		UpdateLocomotion(*Character, DeltaSeconds);
		UpdateAir(*Character, DeltaSeconds);
		UpdateUpperBody(*Character, DeltaSeconds);
		UpdateAimCorrection(*Character);
	}
	GetProxyOnGameThread<FGSWeaponAnimInstanceProxy>().Frame = Frame;
}

void UGSWeaponAnimInstance::UpdateLocomotion(const AGSCharacter& Character, float DeltaSeconds)
{
	const UGSWeaponAnimSet& Set = *AnimSet;
	Frame.IdleTime += DeltaSeconds;

	const FVector Velocity = Character.GetVelocity();
	const FVector Local = Character.GetActorTransform().InverseTransformVectorNoScale(FVector(Velocity.X, Velocity.Y, 0.f));
	const float Speed = Local.Size2D();
	const bool bMoving = Speed > Set.MovingSpeed;
	if (bMoving)
	{
		const float Target = FMath::RadiansToDegrees(FMath::Atan2(Local.Y, Local.X));
		const float Turn = FRotator::NormalizeAxis(Target - Frame.Direction);
		const float MaxStep = Set.DirectionTurnRate * DeltaSeconds;
		Frame.Direction = FRotator::NormalizeAxis(Frame.Direction + FMath::Clamp(Turn, -MaxStep, MaxStep));
	}
	const float TargetLoco = bMoving ? FMath::Clamp(Speed / Set.FullyMovingSpeed, 0.f, 1.f) : 0.f;
	Frame.LocoAlpha = WeaponAnimApproach(Frame.LocoAlpha, TargetLoco, DeltaSeconds, Set.StartStopBlendTime);
	if (bMoving)
	{
		Frame.JogAlpha = FMath::Clamp((Speed - Set.WalkSpeed) / FMath::Max(Set.JogSpeed - Set.WalkSpeed, 1.f), 0.f, 1.f);
		const float SetSpeed = FMath::Lerp(Set.WalkSpeed, Set.JogSpeed, Frame.JogAlpha);
		const float Rate = FMath::Clamp(Speed / SetSpeed, Set.MinPlayRate, Set.MaxPlayRate);
		const float Length = FMath::Lerp(Set.Walk.GetLength(Frame.Direction), Set.Jog.GetLength(Frame.Direction), Frame.JogAlpha);
		Frame.LocoPhase = FMath::Frac(Frame.LocoPhase + DeltaSeconds * Rate / FMath::Max(Length, 0.1f));
	}
}

void UGSWeaponAnimInstance::UpdateAir(const AGSCharacter& Character, float DeltaSeconds)
{
	const UGSWeaponAnimSet& Set = *AnimSet;
	const UCharacterMovementComponent* Movement = Character.GetCharacterMovement();
	const bool bFalling = Movement && Movement->IsFalling();
	const int32 Jumps = Character.JumpCurrentCount;

	// Leaving the ground, or an air jump: the jump start (or straight into the fall after walking off a ledge).
	if (bFalling && (!bWasFalling || Jumps > LastJumpCount))
	{
		Frame.AirTime = 0.f;
		Frame.bJumpStart = Character.GetVelocity().Z > 10.f;
		Frame.LandTime = -1.f;
	}
	else if (bFalling)
	{
		Frame.AirTime += DeltaSeconds;
	}
	LastJumpCount = Jumps;

	if (!bFalling && bWasFalling)
	{
		Frame.LandTime = 0.f;
	}
	else if (Frame.LandTime >= 0.f)
	{
		Frame.LandTime += DeltaSeconds;
		if (!Set.LandAdditive || Frame.LandTime >= Set.LandAdditive->GetPlayLength())
		{
			Frame.LandTime = -1.f;
		}
	}
	Frame.AirAlpha = WeaponAnimApproach(Frame.AirAlpha, bFalling ? 1.f : 0.f, DeltaSeconds, Set.AirBlendTime);
	bWasFalling = bFalling;
}

void UGSWeaponAnimInstance::UpdateUpperBody(const AGSCharacter& Character, float DeltaSeconds)
{
	const UGSWeaponAnimSet& Set = *AnimSet;
	const double Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;

	// Fire: one kick per shot, restarted by the next one; the one it cuts short fades out. Never queued, so at any fire
	// rate the kicks stay with the shots.
	const int32 Shots = Character.GetShotsFiredCount();
	if (Shots > LastShotsSeen)
	{
		Frame.FireTime[1] = Frame.FireTime[0];
		Frame.FireWeight[1] = Frame.FireWeight[0];
		Frame.FireTime[0] = 0.f;
		Frame.FireWeight[0] = 1.f;
		++FireKicksStarted;
		LastShotTime = Now;
	}
	LastShotsSeen = Shots;
	const float FireLength = Set.Fire ? Set.Fire->GetPlayLength() : 0.f;
	if (Frame.FireWeight[0] > 0.f)
	{
		Frame.FireTime[0] += DeltaSeconds * Set.FirePlayRate;
		if (Frame.FireTime[0] >= FireLength)
		{
			Frame.FireWeight[0] = 0.f;
		}
	}
	if (Frame.FireWeight[1] > 0.f)
	{
		Frame.FireTime[1] += DeltaSeconds * Set.FirePlayRate;
		Frame.FireWeight[1] -= DeltaSeconds / Set.FireCrossfadeTime;
		if (Frame.FireWeight[1] <= 0.f || Frame.FireTime[1] >= FireLength)
		{
			Frame.FireWeight[1] = 0.f;
		}
	}

	// The steady aim pose: while aiming or firing (both turn the body to the camera) and a moment after a shot.
	const bool bRaise = Character.IsFacingCamera() || Now - LastShotTime < Set.RaiseHoldAfterShot;
	Frame.RaiseAlpha = WeaponAnimApproach(Frame.RaiseAlpha, bRaise ? 1.f : 0.f, DeltaSeconds, bRaise ? Set.RaiseTime : Set.LowerTime);

	// The aim offset follows the camera's pitch.
	const float Pitch = FRotator::NormalizeAxis(Character.GetBaseAimRotation().Pitch);
	Frame.AimInput = FMath::Clamp(Pitch / Set.AimOffsetPitchRange, -1.f, 1.f);

	// Reload: from its start, stretched to its length; blends in at the start and out before the end, so it is done when
	// the reload is. A reload that stops early (State.Reloading gone) blends out from where it is.
	const int32 Reloads = Character.GetReloadsStartedCount();
	if (Reloads != LastReloadsSeen)
	{
		LastReloadsSeen = Reloads;
		bReloadActive = true;
		ReloadElapsed = 0.f;
		ReloadDuration = FMath::Max(Character.GetLastReloadDuration(), 0.01f);
		++ReloadsStarted;
	}
	if (bReloadActive)
	{
		ReloadElapsed = FMath::Min(ReloadElapsed + DeltaSeconds, ReloadDuration);
		const UAbilitySystemComponent* ASC = Character.GetAbilitySystemComponent();
		const bool bStillReloading = ASC && ASC->HasMatchingGameplayTag(GSGameplayTags::State_Reloading);
		if (ReloadElapsed >= ReloadDuration || (!bStillReloading && ReloadElapsed > 0.05f))
		{
			bReloadActive = false;
		}
	}
	if (bReloadActive)
	{
		const float In = ReloadElapsed / Set.ReloadBlendIn;
		const float Out = (ReloadDuration - ReloadElapsed) / Set.ReloadBlendOut;
		Frame.ReloadAlpha = FMath::Clamp(FMath::Min(In, Out), 0.f, 1.f);
	}
	else
	{
		Frame.ReloadAlpha = WeaponAnimApproach(Frame.ReloadAlpha, 0.f, DeltaSeconds, Set.ReloadBlendOut);
	}
	Frame.ReloadAnimTime = (Set.Reload ? Set.Reload->GetPlayLength() : 0.f) * GetReloadProgress();
}

void UGSWeaponAnimInstance::UpdateAimCorrection(const AGSCharacter& Character)
{
	const UGSWeaponAnimSet& Set = *AnimSet;
	if (WeaponData)
	{
		Frame.WeaponAttach = WeaponData->MeshTransform;
		Frame.MuzzleOffset = WeaponData->MuzzleOffset;
		Frame.AttachBone = WeaponData->AttachSocket;
	}
	Frame.CorrectionAlpha = Frame.RaiseAlpha * (1.f - Frame.ReloadAlpha);
	const USkeletalMeshComponent* Mesh = GetSkelMeshComponent();
	const AGSWeapon* Weapon = Character.GetWeaponComponent() ? Character.GetWeaponComponent()->GetCurrentWeapon() : nullptr;
	const AController* Controller = Character.GetController();
	if (Frame.CorrectionAlpha <= 0.f || !Mesh || !Weapon || !WeaponData || !Controller || !GetWorld())
	{
		Frame.CorrectionAlpha = 0.f;
		return;
	}

	// What the crosshair is on: the view ray from level with the player (as GA_Fire's camera trace), else its end.
	FVector ViewLocation;
	FRotator ViewRotation;
	Controller->GetPlayerViewPoint(ViewLocation, ViewRotation);
	const FVector Forward = ViewRotation.Vector();
	const float Along = FVector::DotProduct(Character.GetActorLocation() - ViewLocation, Forward);
	const FVector Start = ViewLocation + Forward * FMath::Max(Along, 0.f);
	const FVector End = Start + Forward * Set.AimTraceDistance;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(GSWeaponAnimAim), false, &Character);
	Params.AddIgnoredActor(Weapon);
	FHitResult Hit;
	FVector Target = GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params) ? FVector(Hit.ImpactPoint) : End;
	const FVector Muzzle = Weapon->GetMuzzleLocation();
	if (FVector::Dist(Muzzle, Target) < Set.AimCorrectionMinDistance)
	{
		Target = Muzzle + Forward * Set.AimCorrectionMinDistance;
	}
	Frame.AimTargetCS = Mesh->GetComponentTransform().InverseTransformPosition(Target);

	// The heading follows too only once the body faces the camera (aiming or firing turns it there).
	const float YawGap = FMath::Abs(FRotator::NormalizeAxis(ViewRotation.Yaw - Character.GetActorRotation().Yaw));
	Frame.bFullCorrection = Character.IsFacingCamera() && YawGap < 45.f;
}
