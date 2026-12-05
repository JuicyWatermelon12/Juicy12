// BanditBaller

#include "GSCharacter.h"
#include "AbilitySystemComponent.h"
#include "BanditBaller.h"
#include "Camera/CameraComponent.h"
#include "EnhancedInputComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GSAbilitySystemComponent.h"
#include "GSAttributeSet.h"
#include "GSGameplayAbility_Slide.h"
#include "GSGameplayTags.h"
#include "GSInputConfig.h"
#include "GSPlayerController.h"
#include "GSMovementAbilitySettings.h"
#include "GSMovementSettings.h"
#include "GSPlayerState.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GSFloatingGunComponent.h"
#include "GSFloatingShieldsComponent.h"
#include "GSRazorCardsComponent.h"
#include "GSBarbedWireComponent.h"
#include "GSDynamiteComponent.h"
#include "GSLuckyCoinComponent.h"
#include "GSMolotovComponent.h"
#include "GSTomahawkComponent.h"
#include "GSHealthComponent.h"
#include "GSWeaponComponent.h"
#include "GSWeaponAnimInstance.h"
#include "GSWeaponData.h"
#include "GSProgressionComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "NiagaraFunctionLibrary.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"

namespace
{
	// Camera settings the player picks by playing (Prompt 61b). Plain cvars (not cheats), read every frame, so a change
	// applies at once in the hub and in a run.
	TAutoConsoleVariable<int32> CVarGSCameraPreset(
		TEXT("gs.Camera.Preset"), -1,
		TEXT("Camera preset from DA_PlayerMovementSettings CameraPresets: 0 = the camera before Prompt 61b, 1-3 = further back and higher. ")
		TEXT("-1 = the asset's DefaultCameraPreset."));

	TAutoConsoleVariable<float> CVarGSCameraAimArm(
		TEXT("gs.Camera.AimArm"), 0.f,
		TEXT("Arm length (cm) while aiming, overriding the preset's AimArmLength. 0 = the preset's."));

	TAutoConsoleVariable<float> CVarGSCameraAimFOV(
		TEXT("gs.Camera.AimFOV"), 0.f,
		TEXT("Field of view while aiming, overriding the preset's AimFOV. 0 = the preset's."));

	TAutoConsoleVariable<float> CVarGSCameraTiltShift(
		TEXT("gs.Camera.TiltShift"), 0.f,
		TEXT("Tilt-shift strength 0..1: soft blur in a band at the top and the bottom of the picture (0.15 = very low). ")
		TEXT("0 = off, no post-process pass. Fades out while aiming."));

	/** Below this effective strength the tilt-shift pass is removed. */
	constexpr float TiltShiftCharacterMinStrength = 0.001f;
}

int32 AGSCharacter::GetCameraPresetSetting()
{
	return CVarGSCameraPreset.GetValueOnGameThread();
}

float AGSCharacter::GetTiltShiftSetting()
{
	return FMath::Clamp(CVarGSCameraTiltShift.GetValueOnGameThread(), 0.f, 1.f);
}

AGSCharacter::AGSCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	WeaponComponent = CreateDefaultSubobject<UGSWeaponComponent>(TEXT("WeaponComponent"));
	HealthComponent = CreateDefaultSubobject<UGSHealthComponent>(TEXT("HealthComponent"));
	FloatingShields = CreateDefaultSubobject<UGSFloatingShieldsComponent>(TEXT("FloatingShields"));
	FloatingShields->SetupAttachment(GetRootComponent());
	FloatingGuns = CreateDefaultSubobject<UGSFloatingGunComponent>(TEXT("FloatingGuns"));
	RazorCards = CreateDefaultSubobject<UGSRazorCardsComponent>(TEXT("RazorCards"));
	BarbedWire = CreateDefaultSubobject<UGSBarbedWireComponent>(TEXT("BarbedWire"));
	Dynamite = CreateDefaultSubobject<UGSDynamiteComponent>(TEXT("Dynamite"));
	LuckyCoin = CreateDefaultSubobject<UGSLuckyCoinComponent>(TEXT("LuckyCoin"));
	Molotov = CreateDefaultSubobject<UGSMolotovComponent>(TEXT("Molotov"));
	Tomahawk = CreateDefaultSubobject<UGSTomahawkComponent>(TEXT("Tomahawk"));
	WeaponAnimClass = UGSWeaponAnimInstance::StaticClass();

	// Slides use crouch for the low capsule.
	GetCharacterMovement()->GetNavAgentPropertiesRef().bCanCrouch = true;

	// By default movement ticks before its owner (the engine adds that prerequisite). Slide/dash set
	// velocity in our Tick, so we need the opposite order; BeginPlay adds "movement after character".
	// Leaving this on would make that a cycle (LogTick warning) and the engine would drop our ordering.
	GetCharacterMovement()->bTickBeforeOwner = false;
}

UAbilitySystemComponent* AGSCharacter::GetAbilitySystemComponent() const
{
	return CachedAbilitySystem.Get();
}

void AGSCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	// The owning client sets these locally before telling the server.
	DOREPLIFETIME_CONDITION(AGSCharacter, bFacingCamera, COND_SkipOwner);
	DOREPLIFETIME_CONDITION(AGSCharacter, bAimingReplicated, COND_SkipOwner);
}

void AGSCharacter::BeginPlay()
{
	Super::BeginPlay();

	// Prompt 81: the mesh's own rotation, which the wall run's lean tilts and gives back.
	if (GetMesh())
	{
		BaseMeshRelativeQuat = GetMesh()->GetRelativeRotation().Quaternion();
		bHasBaseMeshRotation = true;
	}

	ApplyMovementSettings();
	ApplyFacingMode();

	// Slide/dash override velocity in our Tick; make sure movement runs after it every frame
	// (requires bTickBeforeOwner = false, set in the constructor).
	GetCharacterMovement()->PrimaryComponentTick.AddPrerequisite(this, PrimaryActorTick);

	HealthComponent->OnHealthChanged.AddDynamic(this, &AGSCharacter::OnHealthChanged);
	HealthComponent->OnDeathStarted.AddDynamic(this, &AGSCharacter::OnDeathStarted);

	// Prompt 66g: the active gun picks the animation. The weapon component equipped its starting guns in its own
	// BeginPlay (before this), so look once now, then on every change.
	DefaultAnimClass = GetMesh() ? GetMesh()->GetAnimClass() : nullptr;
	WeaponComponent->OnWeaponStateChanged.AddDynamic(this, &AGSCharacter::HandleWeaponStateChanged);
	RefreshWeaponAnimation();
}

void AGSCharacter::HandleWeaponStateChanged()
{
	RefreshWeaponAnimation();
}

void AGSCharacter::RefreshWeaponAnimation()
{
	USkeletalMeshComponent* MeshComp = GetMesh();
	if (!MeshComp || !WeaponComponent || (HealthComponent && HealthComponent->IsDead()))
	{
		return; // a ragdoll keeps whatever it had
	}
	const UGSWeaponData* Data = WeaponComponent->GetCurrentWeaponData();
	const UGSWeaponAnimSet* Set = Data ? Data->AnimSet.Get() : nullptr;
	if (Set && WeaponAnimClass)
	{
		if (MeshComp->GetAnimClass() != WeaponAnimClass)
		{
			MeshComp->SetAnimInstanceClass(WeaponAnimClass);
		}
		if (UGSWeaponAnimInstance* Anim = Cast<UGSWeaponAnimInstance>(MeshComp->GetAnimInstance()))
		{
			Anim->SetWeapon(Set, Data);
		}
	}
	else if (DefaultAnimClass && MeshComp->GetAnimClass() != DefaultAnimClass)
	{
		MeshComp->SetAnimInstanceClass(DefaultAnimClass);
	}
}

bool AGSCharacter::IsUsingWeaponAnimation() const
{
	const UGSWeaponAnimInstance* Anim = GetMesh() ? Cast<UGSWeaponAnimInstance>(GetMesh()->GetAnimInstance()) : nullptr;
	return Anim && Anim->GetAnimSet() != nullptr;
}

void AGSCharacter::OnHealthChanged(UGSHealthComponent* InHealthComponent, float OldHealth, float NewHealth, AActor* DamageInstigator)
{
	if (NewHealth < OldHealth && IsLocallyControlled() && HitCameraShake)
	{
		if (APlayerController* PC = Cast<APlayerController>(GetController()))
		{
			PC->ClientStartCameraShake(HitCameraShake);
		}
	}
}

void AGSCharacter::OnDeathStarted(AActor* DeadActor, AActor* Killer)
{
	// Stop moving and acting.
	bAimHeld = false;
	bFireHeld = false;
	if (UGSAbilitySystemComponent* ASC = Cast<UGSAbilitySystemComponent>(CachedAbilitySystem.Get()))
	{
		ASC->ClearAbilityInput();
	}

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		DisableInput(PC);
	}

	UCharacterMovementComponent* CMC = GetCharacterMovement();
	CMC->StopMovementImmediately();
	CMC->DisableMovement();
	CMC->SetComponentTickEnabled(false);

	// Ragdoll (runs on every machine; the capsule stays put so the camera keeps its pivot).
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	USkeletalMeshComponent* MeshComp = GetMesh();
	MeshComp->SetCollisionProfileName(TEXT("Ragdoll"));
	MeshComp->SetAllBodiesSimulatePhysics(true);
	MeshComp->SetSimulatePhysics(true);
	MeshComp->WakeAllRigidBodies();
	MeshComp->bBlendPhysics = true;
}

// ---------------------------------------------------------------------------
// Ability system
// ---------------------------------------------------------------------------

void AGSCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	// Server: bind avatar, then grant the startup set once per PlayerState.
	InitAbilitySystem();

	AGSPlayerState* PS = GetPlayerState<AGSPlayerState>();
	if (PS && PS->GrantStartupAbilitySet(StartupAbilitySet) && MovementSettings)
	{
		// Seed MoveSpeed from the movement settings; GAS owns it from here so buffs/debuffs apply.
		if (UAbilitySystemComponent* ASC = PS->GetAbilitySystemComponent())
		{
			ASC->SetNumericAttributeBase(UGSAttributeSet::GetMoveSpeedAttribute(), MovementSettings->MaxWalkSpeed);
		}
	}
}

void AGSCharacter::UnPossessed()
{
	if (UGSAbilitySystemComponent* ASC = Cast<UGSAbilitySystemComponent>(CachedAbilitySystem.Get()))
	{
		ASC->ClearAbilityInput();
	}

	ClearAbilitySystem();
	Super::UnPossessed();
}

void AGSCharacter::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();

	// Client: bind avatar once the PlayerState has replicated (granting is server-only).
	InitAbilitySystem();
}

void AGSCharacter::InitAbilitySystem()
{
	AGSPlayerState* PS = GetPlayerState<AGSPlayerState>();
	UAbilitySystemComponent* ASC = PS ? PS->GetAbilitySystemComponent() : nullptr;
	if (!ASC)
	{
		return;
	}

	ClearAbilitySystem();

	ASC->InitAbilityActorInfo(PS, this);
	CachedAbilitySystem = ASC;
	HealthComponent->InitializeWithAbilitySystem(ASC);

	MoveSpeedChangedHandle = ASC->GetGameplayAttributeValueChangeDelegate(UGSAttributeSet::GetMoveSpeedAttribute())
		.AddUObject(this, &AGSCharacter::OnMoveSpeedChanged);

	ExtraJumpsChangedHandle = ASC->GetGameplayAttributeValueChangeDelegate(UGSAttributeSet::GetExtraJumpsAttribute())
		.AddUObject(this, &AGSCharacter::OnExtraJumpsChanged);

	// Already initialized (e.g. respawn): sync immediately. A 0 value means stats aren't applied yet.
	ApplyMoveSpeed(ASC->GetNumericAttribute(UGSAttributeSet::GetMoveSpeedAttribute()));
	ApplyExtraJumps(ASC->GetNumericAttribute(UGSAttributeSet::GetExtraJumpsAttribute()));

	// Level-up glow on this pawn (server and every client see it; OnLevelUp also fires from replication).
	if (UGSProgressionComponent* Progression = PS->GetProgressionComponent())
	{
		Progression->OnLevelUp.AddUniqueDynamic(this, &AGSCharacter::HandleLevelUp);
		CachedProgression = Progression;
	}
}

void AGSCharacter::ClearAbilitySystem()
{
	if (UAbilitySystemComponent* ASC = CachedAbilitySystem.Get())
	{
		ASC->GetGameplayAttributeValueChangeDelegate(UGSAttributeSet::GetMoveSpeedAttribute()).Remove(MoveSpeedChangedHandle);
		ASC->GetGameplayAttributeValueChangeDelegate(UGSAttributeSet::GetExtraJumpsAttribute()).Remove(ExtraJumpsChangedHandle);
	}
	if (UGSProgressionComponent* Progression = CachedProgression.Get())
	{
		Progression->OnLevelUp.RemoveDynamic(this, &AGSCharacter::HandleLevelUp);
	}

	MoveSpeedChangedHandle.Reset();
	ExtraJumpsChangedHandle.Reset();
	CachedAbilitySystem.Reset();
	CachedProgression.Reset();
}

void AGSCharacter::HandleLevelUp(int32 NewLevel)
{
	// Cosmetic only; several level-ups in one frame just restart it.
	USkeletalMeshComponent* MeshComp = GetMesh();
	if (!LevelUpGlowMaterial || !MeshComp || GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	if (!LevelUpGlowMID)
	{
		LevelUpGlowMID = UMaterialInstanceDynamic::Create(LevelUpGlowMaterial, this);
	}
	LevelUpGlowMID->SetScalarParameterValue(LevelUpGlowParameter, 1.f);
	MeshComp->SetOverlayMaterial(LevelUpGlowMID);
	LevelUpGlowRemaining = LevelUpGlowDuration;
}

void AGSCharacter::TickLevelUpGlow(float DeltaSeconds)
{
	LevelUpGlowRemaining = FMath::Max(LevelUpGlowRemaining - DeltaSeconds, 0.f);
	const float Alpha = LevelUpGlowDuration > 0.f ? LevelUpGlowRemaining / LevelUpGlowDuration : 0.f;
	if (LevelUpGlowMID)
	{
		LevelUpGlowMID->SetScalarParameterValue(LevelUpGlowParameter, Alpha);
	}
	if (LevelUpGlowRemaining <= 0.f && GetMesh())
	{
		GetMesh()->SetOverlayMaterial(nullptr);
	}
}

void AGSCharacter::OnMoveSpeedChanged(const FOnAttributeChangeData& Data)
{
	ApplyMoveSpeed(Data.NewValue);
}

void AGSCharacter::ApplyMoveSpeed(float NewSpeed)
{
	if (NewSpeed > 0.f)
	{
		GetCharacterMovement()->MaxWalkSpeed = NewSpeed;
	}
}

void AGSCharacter::OnExtraJumpsChanged(const FOnAttributeChangeData& Data)
{
	ApplyExtraJumps(Data.NewValue);
}

void AGSCharacter::ApplyExtraJumps(float NewExtraJumps)
{
	// Takes effect at once, also mid-air (a jump granted while falling can be used right away).
	JumpMaxCount = 1 + FMath::Max(0, FMath::RoundToInt(NewExtraJumps));
}

void AGSCharacter::OnJumped_Implementation()
{
	Super::OnJumped_Implementation();

	// JumpCurrentCount already includes this jump: 1 = the ground (or coyote) jump; 2+ = an air jump. Walking off a
	// ledge past the coyote window makes the first press count 2 as well (the engine skips the missed ground jump).
	if (JumpCurrentCount < 2 || !MovementSettings)
	{
		return;
	}

	// Same upward speed for every air jump, however fast we are falling (the engine alone only raises a slower Z).
	UCharacterMovementComponent* CMC = GetCharacterMovement();
	CMC->Velocity.Z = FMath::Max(MovementSettings->AirJumpZVelocity, 0.f);
	LastAirJumpZVelocity = CMC->Velocity.Z;
	++AirJumpsSinceLanded;

	// Cosmetics once per real jump, not again when a client replays saved moves.
	if (!bClientUpdating)
	{
		PlayAirJumpFeedback();
	}
}

void AGSCharacter::PlayAirJumpFeedback()
{
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	// TODO(co-op): only the machines that simulate this jump (owner + server) see it; multicast it in M6.
	const FVector Feet = GetActorLocation() - FVector(0.f, 0.f, GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	if (AirJumpEffect)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, AirJumpEffect, Feet, FRotator::ZeroRotator, AirJumpEffectScale);
	}
	if (AirJumpSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, AirJumpSound, Feet);
	}
	++AirJumpFeedbackCount;
}

// ---------------------------------------------------------------------------
// Input
// ---------------------------------------------------------------------------

void AGSCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	// Template binds Move / Look / MouseLook / Jump.
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!EIC)
	{
		return;
	}

	if (AimAction)
	{
		EIC->BindAction(AimAction, ETriggerEvent::Started, this, &AGSCharacter::OnAimStarted);
		EIC->BindAction(AimAction, ETriggerEvent::Completed, this, &AGSCharacter::OnAimCompleted);
		EIC->BindAction(AimAction, ETriggerEvent::Canceled, this, &AGSCharacter::OnAimCompleted);
	}

	if (ShoulderSwapAction)
	{
		EIC->BindAction(ShoulderSwapAction, ETriggerEvent::Started, this, &AGSCharacter::OnShoulderSwap);
	}

	if (UseAction)
	{
		EIC->BindAction(UseAction, ETriggerEvent::Started, this, &AGSCharacter::OnUse);
	}

	if (InputConfig)
	{
		for (const FGSInputAction& Entry : InputConfig->AbilityInputActions)
		{
			if (Entry.InputAction && Entry.InputTag.IsValid())
			{
				EIC->BindAction(Entry.InputAction, ETriggerEvent::Started, this, &AGSCharacter::OnAbilityInputPressed, Entry.InputTag);
				EIC->BindAction(Entry.InputAction, ETriggerEvent::Completed, this, &AGSCharacter::OnAbilityInputReleased, Entry.InputTag);
				EIC->BindAction(Entry.InputAction, ETriggerEvent::Canceled, this, &AGSCharacter::OnAbilityInputReleased, Entry.InputTag);
			}
		}
	}
	else
	{
		UE_LOG(LogBanditBaller, Warning, TEXT("%s has no InputConfig; ability inputs are unbound."), *GetNameSafe(this));
	}
}

void AGSCharacter::OnAbilityInputPressed(FGameplayTag InputTag)
{
	if (InputTag == GSGameplayTags::Ability_Fire)
	{
		bFireHeld = true;
		UpdateFacingFromInput();
	}

	if (UGSAbilitySystemComponent* ASC = Cast<UGSAbilitySystemComponent>(CachedAbilitySystem.Get()))
	{
		ASC->AbilityInputTagPressed(InputTag);
	}
}

void AGSCharacter::OnAbilityInputReleased(FGameplayTag InputTag)
{
	if (InputTag == GSGameplayTags::Ability_Fire)
	{
		bFireHeld = false;
		UpdateFacingFromInput();
	}

	if (UGSAbilitySystemComponent* ASC = Cast<UGSAbilitySystemComponent>(CachedAbilitySystem.Get()))
	{
		ASC->AbilityInputTagReleased(InputTag);
	}
}

void AGSCharacter::OnAimStarted()
{
	bAimHeld = true;
	UpdateFacingFromInput();
}

void AGSCharacter::OnAimCompleted()
{
	bAimHeld = false;
	UpdateFacingFromInput();
}

void AGSCharacter::OnShoulderSwap()
{
	ShoulderSide = -ShoulderSide;
}

void AGSCharacter::OnUse()
{
	if (AGSPlayerController* PC = Cast<AGSPlayerController>(GetController()))
	{
		PC->TryUse(); // Prompt 85: the nearest usable thing (a slot machine, a blackjack table)
	}
}

// ---------------------------------------------------------------------------
// Movement / facing
// ---------------------------------------------------------------------------

void AGSCharacter::ApplyMovementSettings()
{
	if (!MovementSettings)
	{
		UE_LOG(LogBanditBaller, Warning, TEXT("%s has no MovementSettings; using template defaults."), *GetNameSafe(this));
		return;
	}

	const UGSMovementSettings& S = *MovementSettings;
	UCharacterMovementComponent* CMC = GetCharacterMovement();

	// MaxWalkSpeed is owned by the MoveSpeed attribute; this is only the value until GAS syncs.
	CMC->MaxWalkSpeed = S.MaxWalkSpeed;
	CMC->MaxAcceleration = S.MaxAcceleration;
	CMC->BrakingDecelerationWalking = S.BrakingDecelerationWalking;
	CMC->GroundFriction = S.GroundFriction;
	CMC->AirControl = S.AirControl;
	CMC->AirControlBoostMultiplier = S.AirControlBoostMultiplier;
	CMC->BrakingDecelerationFalling = S.BrakingDecelerationFalling;
	CMC->GravityScale = S.GravityScale;
	CMC->JumpZVelocity = S.JumpZVelocity;

	const FGSCameraPreset& Preset = S.GetCameraPreset(GetCameraPresetIndex());
	USpringArmComponent* Boom = GetCameraBoom();
	Boom->TargetArmLength = Preset.ArmLength;
	Boom->SocketOffset = FVector(Preset.ShoulderOffset.X, Preset.ShoulderOffset.Y * ShoulderSide, Preset.ShoulderOffset.Z);
	Boom->TargetOffset = FVector(0.f, 0.f, Preset.PivotHeight);
	Boom->bEnableCameraLag = S.bEnableCameraLag;
	Boom->CameraLagSpeed = S.CameraLagSpeed;

	GetFollowCamera()->SetFieldOfView(Preset.DefaultFOV);

	CurrentAimBlend = 0.f;
	CurrentArmLength = Preset.ArmLength;
	CurrentShoulderY = Preset.ShoulderOffset.Y * ShoulderSide;
	CurrentFOV = Preset.DefaultFOV;
	CurrentPivotHeight = Preset.PivotHeight;
	CameraCollisionFraction = 1.f;
}

int32 AGSCharacter::GetCameraPresetIndex() const
{
	if (!MovementSettings)
	{
		return 0;
	}
	const int32 Setting = GetCameraPresetSetting();
	const int32 Index = Setting >= 0 ? Setting : MovementSettings->DefaultCameraPreset;
	return FMath::Clamp(Index, 0, FMath::Max(MovementSettings->GetNumCameraPresets() - 1, 0));
}

float AGSCharacter::GetTargetAimArmLength(const FGSCameraPreset& Preset)
{
	const float Override = CVarGSCameraAimArm.GetValueOnGameThread();
	return Override > 0.f ? Override : Preset.AimArmLength;
}

float AGSCharacter::GetTargetAimFOV(const FGSCameraPreset& Preset)
{
	const float Override = CVarGSCameraAimFOV.GetValueOnGameThread();
	return Override > 0.f ? FMath::Clamp(Override, 5.f, 170.f) : Preset.AimFOV;
}

FVector AGSCharacter::GetCameraPivotLocation() const
{
	return GetCameraBoom()->GetComponentLocation() + GetCameraBoom()->TargetOffset;
}

FRotator AGSCharacter::GetControlRotationToAim(const FVector& Target) const
{
	// The view ray always passes through pivot + rotated socket offset (the camera sits on the line behind that point),
	// so solve for a rotation whose ray through that point meets Target. Converges in a few steps.
	const USpringArmComponent* Boom = GetCameraBoom();
	const FVector Pivot = GetCameraPivotLocation();
	const FVector Socket = Boom->SocketOffset;
	FRotator Rotation = GetControlRotation();
	for (int32 Step = 0; Step < 8; ++Step)
	{
		const FVector Through = Pivot + FRotationMatrix(Rotation).TransformVector(Socket);
		const FVector ToTarget = Target - Through;
		if (ToTarget.IsNearlyZero())
		{
			break;
		}
		Rotation = ToTarget.Rotation();
	}
	Rotation.Roll = 0.f;
	return Rotation;
}

void AGSCharacter::UpdateFacingFromInput()
{
	const bool bNewFacingCamera = bAimHeld || bFireHeld;
	if (bNewFacingCamera == bFacingCamera && bAimHeld == bAimingReplicated)
	{
		return;
	}

	bFacingCamera = bNewFacingCamera;
	bAimingReplicated = bAimHeld;
	ApplyFacingMode();

	if (!HasAuthority())
	{
		ServerSetAimState(bAimHeld, bNewFacingCamera);
	}
}

void AGSCharacter::ServerSetAimState_Implementation(bool bNewAiming, bool bNewFacingCamera)
{
	bAimingReplicated = bNewAiming;
	bFacingCamera = bNewFacingCamera;
	ApplyFacingMode();
}

void AGSCharacter::OnRep_FacingCamera()
{
	ApplyFacingMode();
}

void AGSCharacter::ApplyFacingMode()
{
	UCharacterMovementComponent* CMC = GetCharacterMovement();
	CMC->bOrientRotationToMovement = !bFacingCamera;
	CMC->bUseControllerDesiredRotation = bFacingCamera;

	if (MovementSettings)
	{
		const float Rate = bFacingCamera ? MovementSettings->AimRotationRate : MovementSettings->MoveRotationRate;
		CMC->RotationRate = FRotator(0.f, Rate, 0.f);
	}
}

void AGSCharacter::OnMovementModeChanged(EMovementMode PrevMovementMode, uint8 PreviousCustomMode)
{
	Super::OnMovementModeChanged(PrevMovementMode, PreviousCustomMode);

	// Walked off a ledge (a jump would already have counted) -> start the coyote window.
	const bool bWasGrounded = PrevMovementMode == MOVE_Walking || PrevMovementMode == MOVE_NavWalking;
	if (bWasGrounded && GetCharacterMovement()->IsFalling() && JumpCurrentCount == 0)
	{
		LastGroundedTime = GetWorld()->GetTimeSeconds();
	}

	// Landed: the engine resets JumpCurrentCount (ResetJumpState); air jumps are available again.
	if (GetCharacterMovement()->IsMovingOnGround())
	{
		AirJumpsSinceLanded = 0;
		WallKicksSinceLanded = 0; // Prompt 80: kicks are per jump
		EndWallKickCarry();
		bHasBlockedWallRunWall = false; // Prompt 81: any wall can be run again after landing
		WallRunsSinceLanded = 0;        // Prompt 81d: the runs per jump come back
	}
	// Prompt 81: something else changed the mode mid-run (death, a teleport): the run is over.
	if (bWallRunning && GetCharacterMovement()->MovementMode != MOVE_Flying)
	{
		EndWallRun(TEXT("ModeChanged"));
	}

	// Slide-hop: airborne once the jump leaves the ground; its landing may slide on (HandleHopLanded).
	if (HopState == EHopState::Pending && GetCharacterMovement()->IsFalling())
	{
		HopState = EHopState::Airborne;
	}
	else if (HopState == EHopState::Airborne && GetCharacterMovement()->IsMovingOnGround())
	{
		HandleHopLanded();
	}
	else if (HopState != EHopState::None && !GetCharacterMovement()->IsFalling() && !GetCharacterMovement()->IsMovingOnGround())
	{
		// Flying, swimming or no movement (death): the hop is over.
		EndHopMomentum();
	}
}

bool AGSCharacter::CanJumpWhileFalling() const
{
	if (!MovementSettings || JumpCurrentCount != 0)
	{
		return Super::CanJumpWhileFalling();
	}

	return (GetWorld()->GetTimeSeconds() - LastGroundedTime) <= MovementSettings->CoyoteTime;
}

// ---------------------------------------------------------------------------
// Camera
// ---------------------------------------------------------------------------

void AGSCharacter::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	GSMeshAttachments::Apply(this, GetMesh(), MeshAttachments, MeshAttachmentComponents);
}

void AGSCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Runs before CharacterMovement ticks this frame, so the velocity we set is what it moves with.
	if (IsSliding())
	{
		TickSlide(DeltaSeconds);
	}
	if (HopState != EHopState::None)
	{
		UCharacterMovementComponent* CMC = GetCharacterMovement();
		if (HopState == EHopState::Pending && CMC->IsMovingOnGround() && GetWorld()->GetTimeSeconds() - HopStartTime > 0.2)
		{
			// The jump never left the ground: give the friction back.
			EndHopMomentum();
		}
		else if (!IsSliding() && !IsDashing())
		{
			// No air braking above running speed; at or below it the air brakes as usual.
			CMC->BrakingDecelerationFalling = CMC->Velocity.Size2D() > CMC->MaxWalkSpeed + 1.f ? 0.f : SavedBrakingDecelerationFalling;
		}
	}
	if (bWallKickCarry)
	{
		// Prompt 80: a kick carries for WallKickCarryTime with no air braking (after the hop's rule, which would brake it).
		if (GetWorld()->GetTimeSeconds() >= WallKickCarryEndTime || !GetCharacterMovement()->IsFalling())
		{
			EndWallKickCarry();
		}
		else if (!IsDashing())
		{
			GetCharacterMovement()->BrakingDecelerationFalling = 0.f;
		}
	}
	// Prompt 81: before CharacterMovement moves this frame, so the run's velocity is what it moves with.
	TickWallRun(DeltaSeconds);
	TickWallRunLean(DeltaSeconds);
	if (IsDashing())
	{
		TickDash(DeltaSeconds);
	}
	if (LevelUpGlowRemaining > 0.f)
	{
		TickLevelUpGlow(DeltaSeconds);
	}

	if (IsLocallyControlled())
	{
		UpdateCamera(DeltaSeconds);

		// Full-auto: keep re-activating abilities whose input is held.
		if (UGSAbilitySystemComponent* ASC = Cast<UGSAbilitySystemComponent>(CachedAbilitySystem.Get()))
		{
			ASC->ProcessHeldAbilityInput();
		}
	}
}

void AGSCharacter::UpdateCamera(float DeltaSeconds)
{
	if (!MovementSettings)
	{
		return;
	}

	const UGSMovementSettings& S = *MovementSettings;
	const FGSCameraPreset& Preset = S.GetCameraPreset(GetCameraPresetIndex());

	// One aim blend drives the arm, the FOV and the pivot height. FInterpTo is linear in its value, so blending the
	// arm and FOV through it follows exactly the curve the old per-value blends did (preset 0 = the old camera).
	// A preset change applies at once (gs.Camera.Preset).
	CurrentAimBlend = FMath::FInterpTo(CurrentAimBlend, bAimHeld ? 1.f : 0.f, DeltaSeconds, S.AimInterpSpeed);
	CurrentArmLength = FMath::Lerp(Preset.ArmLength, GetTargetAimArmLength(Preset), CurrentAimBlend);
	CurrentFOV = FMath::Lerp(Preset.DefaultFOV, GetTargetAimFOV(Preset), CurrentAimBlend);
	CurrentPivotHeight = FMath::Lerp(Preset.PivotHeight, Preset.AimPivotHeight, CurrentAimBlend);

	const float TargetShoulderY = Preset.ShoulderOffset.Y * ShoulderSide;
	CurrentShoulderY = FMath::FInterpTo(CurrentShoulderY, TargetShoulderY, DeltaSeconds, S.ShoulderSwapInterpSpeed);

	// Slide: the shrunk capsule drops the boom; raise it back so the net dip is the slide's CameraDip.
	CurrentCameraHeightOffset = FMath::FInterpTo(CurrentCameraHeightOffset, bIsCrouched ? TargetCameraHeightOffset : 0.f, DeltaSeconds, 12.f);

	USpringArmComponent* Boom = GetCameraBoom();
	const FVector Socket(Preset.ShoulderOffset.X, CurrentShoulderY, Preset.ShoulderOffset.Z);
	Boom->TargetOffset = FVector(0.f, 0.f, CurrentPivotHeight + CurrentCameraHeightOffset);

	// Soft collision: a wider probe than the boom's own sweeps pivot -> camera; the arm eases in when it hits and back
	// out when clear. Only the arm shortens: the socket offset has no forward part, so the camera still stops at the
	// depth the probe found, and the crosshair's ray keeps passing the shoulder offset beside the player (it never
	// lands on the player's body when the ground or a wall pushes the camera in). The boom's own 12 cm probe still
	// snaps the camera in if something is closer than this has eased to.
	// If the boom's own probe snapped the camera in last frame, start from where it put the camera, so that when the
	// obstacle clears the camera eases back out from there instead of jumping to the soft probe's length.
	if (Boom->IsCollisionFixApplied())
	{
		const FVector Pivot = GetCameraPivotLocation();
		const float Unfixed = FVector::Dist(Boom->GetUnfixedCameraPosition(), Pivot);
		if (Unfixed > KINDA_SMALL_NUMBER)
		{
			const float Fixed = FVector::Dist(GetFollowCamera()->GetComponentLocation(), Pivot);
			CameraCollisionFraction *= FMath::Clamp(Fixed / Unfixed, 0.f, 1.f);
		}
	}

	float TargetFraction = 1.f;
	if (S.SoftProbeRadius > 0.f && CurrentArmLength > 0.f)
	{
		const FVector Origin = GetCameraPivotLocation();
		const FRotator Rotation = Boom->GetTargetRotation();
		const FVector Desired = Origin - Rotation.Vector() * CurrentArmLength + FRotationMatrix(Rotation).TransformVector(Socket);
		FCollisionQueryParams Params(SCENE_QUERY_STAT(GSCameraSoftProbe), false, this);
		FHitResult Hit;
		if (GetWorld()->SweepSingleByChannel(Hit, Origin, Desired, FQuat::Identity, Boom->ProbeChannel, FCollisionShape::MakeSphere(S.SoftProbeRadius), Params)
			&& !Hit.bStartPenetrating)
		{
			TargetFraction = FMath::Clamp(Hit.Time, 0.f, 1.f);
		}
	}
	const float PullSpeed = TargetFraction < CameraCollisionFraction ? S.CollisionPullInSpeed : S.CollisionPullOutSpeed;
	CameraCollisionFraction = PullSpeed > 0.f ? FMath::FInterpTo(CameraCollisionFraction, TargetFraction, DeltaSeconds, PullSpeed) : TargetFraction;
	CameraSoftProbeFraction = TargetFraction;

	Boom->TargetArmLength = CurrentArmLength * CameraCollisionFraction;
	Boom->SocketOffset = Socket;

	GetFollowCamera()->SetFieldOfView(CurrentFOV);

	UpdateTiltShift();
}

void AGSCharacter::UpdateTiltShift()
{
	UCameraComponent* Camera = GetFollowCamera();
	const UGSMovementSettings* S = MovementSettings;
	TiltShiftStrength = S ? GetTiltShiftSetting() * (1.f - CurrentAimBlend) : 0.f;

	TArray<FWeightedBlendable>& Blendables = Camera->PostProcessSettings.WeightedBlendables.Array;
	const int32 Existing = TiltShiftMID ? Blendables.IndexOfByPredicate([this](const FWeightedBlendable& B) { return B.Object == TiltShiftMID; }) : INDEX_NONE;

	if (TiltShiftStrength < TiltShiftCharacterMinStrength)
	{
		// Off: no blendable at all, so no post-process pass and no cost.
		TiltShiftStrength = 0.f;
		if (Existing != INDEX_NONE)
		{
			Blendables.RemoveAt(Existing);
		}
		return;
	}

	if (!TiltShiftMID)
	{
		UMaterialInterface* Material = S->TiltShiftMaterial.LoadSynchronous();
		if (!Material)
		{
			TiltShiftStrength = 0.f;
			return;
		}
		TiltShiftMID = UMaterialInstanceDynamic::Create(Material, this);
	}
	if (Existing == INDEX_NONE)
	{
		Blendables.Add(FWeightedBlendable(1.f, TiltShiftMID));
	}

	// The bottom band starts below the player's lowest point on screen, so the player stays sharp.
	TiltShiftBottomBandStart = S->TiltShiftBottomBandStart;
	if (const APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		int32 SizeX = 0;
		int32 SizeY = 0;
		PC->GetViewportSize(SizeX, SizeY);
		if (SizeY > 0)
		{
			const FBox Box = GetMesh()->Bounds.GetBox();
			float LowestY = 0.f;
			for (int32 Corner = 0; Corner < 4; ++Corner)
			{
				const FVector Point((Corner & 1) ? Box.Max.X : Box.Min.X, (Corner & 2) ? Box.Max.Y : Box.Min.Y, Box.Min.Z);
				FVector2D Screen;
				if (PC->ProjectWorldLocationToScreen(Point, Screen, true))
				{
					LowestY = FMath::Max(LowestY, static_cast<float>(Screen.Y / SizeY));
				}
			}
			TiltShiftBottomBandStart = FMath::Clamp(FMath::Max(TiltShiftBottomBandStart, LowestY + S->TiltShiftPlayerMargin), 0.55f, 1.f);
		}
	}

	TiltShiftMID->SetScalarParameterValue(TEXT("Strength"), TiltShiftStrength);
	TiltShiftMID->SetScalarParameterValue(TEXT("TopBandEnd"), FMath::Clamp(S->TiltShiftTopBandEnd, 0.f, 0.45f));
	TiltShiftMID->SetScalarParameterValue(TEXT("BottomBandStart"), TiltShiftBottomBandStart);
	TiltShiftMID->SetScalarParameterValue(TEXT("MaxBlur"), S->TiltShiftMaxBlur);
}

bool AGSCharacter::IsTiltShiftPassActive() const
{
	return TiltShiftMID && GetFollowCamera()->PostProcessSettings.WeightedBlendables.Array.ContainsByPredicate(
		[this](const FWeightedBlendable& B) { return B.Object == TiltShiftMID; });
}

// ---------------------------------------------------------------------------
// Slide / dash movement
// ---------------------------------------------------------------------------

FVector AGSCharacter::GetMovementInputDirection() const
{
	// Local input first; on the server for remote players, the replicated acceleration.
	FVector Input = GetLastMovementInputVector();
	if (Input.IsNearlyZero())
	{
		Input = GetCharacterMovement()->GetCurrentAcceleration();
	}
	Input.Z = 0.f;
	return Input.GetSafeNormal();
}

void AGSCharacter::SaveAndClearFriction()
{
	UCharacterMovementComponent* CMC = GetCharacterMovement();
	if (FrictionOverrideCount++ == 0)
	{
		SavedGroundFriction = CMC->GroundFriction;
		SavedBrakingDecelerationWalking = CMC->BrakingDecelerationWalking;
		SavedBrakingDecelerationFalling = CMC->BrakingDecelerationFalling;
	}

	// We drive the speed ourselves; stop CharacterMovement from braking it away.
	CMC->GroundFriction = 0.f;
	CMC->BrakingDecelerationWalking = 0.f;
	CMC->BrakingDecelerationFalling = 0.f;
}

void AGSCharacter::RestoreFriction()
{
	if (FrictionOverrideCount > 0 && --FrictionOverrideCount == 0)
	{
		UCharacterMovementComponent* CMC = GetCharacterMovement();
		CMC->GroundFriction = SavedGroundFriction;
		CMC->BrakingDecelerationWalking = SavedBrakingDecelerationWalking;
		CMC->BrakingDecelerationFalling = SavedBrakingDecelerationFalling;
	}
}

float AGSCharacter::GetMoveSpeedRatio() const
{
	const UAbilitySystemComponent* ASC = CachedAbilitySystem.Get();
	const float BaseSpeed = MovementSettings ? MovementSettings->MaxWalkSpeed : 0.f;
	if (!ASC || BaseSpeed <= 0.f || !ASC->HasAttributeSetForAttribute(UGSAttributeSet::GetMoveSpeedAttribute()))
	{
		return 1.f;
	}
	return FMath::Max(ASC->GetNumericAttribute(UGSAttributeSet::GetMoveSpeedAttribute()) / BaseSpeed, 1.f);
}

bool AGSCharacter::CanStartSlide(float MinSpeed) const
{
	const UCharacterMovementComponent* CMC = GetCharacterMovement();
	return !IsSliding() && CMC->IsMovingOnGround() && CMC->Velocity.Size2D() >= MinSpeed;
}

void AGSCharacter::StartSlide(const UGSSlideSettings& Settings)
{
	if (IsSliding())
	{
		return;
	}

	UCharacterMovementComponent* CMC = GetCharacterMovement();
	const FVector FlatVelocity(CMC->Velocity.X, CMC->Velocity.Y, 0.f);
	SlideDirection = FlatVelocity.IsNearlyZero() ? GetActorForwardVector() : FlatVelocity.GetSafeNormal();
	// Faster than the base walk speed (Move Speed picks): the boost, cap and end speed grow with it for this slide.
	SlideSpeedRatio = GetMoveSpeedRatio();
	// A slide on a slide-hop's landing goes on at the landing speed (no boost, no MaxSpeed cap) and holds it a moment,
	// so hopping again in that window loses nothing.
	bChainSlide = bChainSlideRequested;
	SlideStartSpeed = bChainSlide ? FlatVelocity.Size()
		: FMath::Min(FlatVelocity.Size() + Settings.GetSpeedBoost(SlideSpeedRatio), Settings.GetMaxSpeed(SlideSpeedRatio));
	SlideHoldRemaining = bChainSlide ? Settings.ChainSlideHoldTime : 0.f;
	SlideSpeed = SlideStartSpeed;
	SlideDecayStartSpeed = SlideStartSpeed;
	SlideDecayElapsed = 0.f;
	bSlideOnRamp = false;
	SlideElapsed = 0.f;
	ActiveSlide = &Settings;

	SaveAndClearFriction();

	// Low capsule via crouch; keep the camera dip to CameraDip.
	const float StandingHalfHeight = GetClass()->GetDefaultObject<ACharacter>()->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight();
	CMC->SetCrouchedHalfHeight(Settings.CapsuleHalfHeight);
	TargetCameraHeightOffset = FMath::Max(StandingHalfHeight - Settings.CapsuleHalfHeight - Settings.CameraDip, 0.f);
	Crouch();

	CMC->Velocity = SlideDirection * SlideStartSpeed + FVector(0.f, 0.f, CMC->Velocity.Z);
}

void AGSCharacter::TickSlide(float DeltaSeconds)
{
	const UGSSlideSettings* Settings = ActiveSlide.Get();
	UCharacterMovementComponent* CMC = GetCharacterMovement();
	if (!Settings || !CMC->IsMovingOnGround())
	{
		// Left the ground (slid off a ledge or jumped): keep momentum, end the slide.
		StopSlide();
		return;
	}

	SlideElapsed += DeltaSeconds;

	// Ramp boost: moving down a slope past RampMinAngle the slide neither slows nor times out, and gains speed with the
	// slope's sine, up to the ramp cap. Off the ramp the decay starts over from the speed it has.
	const float DownhillAngle = GetDownhillAngle(SlideDirection);
	bSlideOnRamp = DownhillAngle > Settings->RampMinAngle;
	float Alpha = 0.f;
	if (bSlideOnRamp)
	{
		const float RampCap = Settings->GetMaxRampSpeed(SlideSpeedRatio);
		if (SlideSpeed < RampCap)
		{
			const float Gain = Settings->RampAcceleration * FMath::Sin(FMath::DegreesToRadians(DownhillAngle)) * DeltaSeconds;
			SlideSpeed = FMath::Min(SlideSpeed + Gain, RampCap);
		}
		SlideDecayStartSpeed = SlideSpeed;
		SlideDecayElapsed = 0.f;
		SlideHoldRemaining = 0.f;
	}
	else if (SlideHoldRemaining > 0.f)
	{
		// A chain slide holds its landing speed for its first moment.
		SlideHoldRemaining -= DeltaSeconds;
	}
	else
	{
		SlideDecayElapsed += DeltaSeconds;
		Alpha = FMath::Clamp(SlideDecayElapsed / Settings->Duration, 0.f, 1.f);
		const float EndSpeed = Settings->GetEndSpeed(SlideSpeedRatio);
		// A slide that started below its end speed (a slow chain landing) just keeps its speed until it ends.
		SlideSpeed = SlideDecayStartSpeed <= EndSpeed ? SlideDecayStartSpeed
			: EndSpeed + (SlideDecayStartSpeed - EndSpeed) * FMath::Pow(1.f - Alpha, Settings->DecayExponent);
	}
	const float Speed = SlideSpeed;

	// Gentle steering toward the movement input.
	const FVector Input = GetMovementInputDirection();
	if (!Input.IsNearlyZero() && Settings->SteerRate > 0.f)
	{
		const float MaxRadians = FMath::DegreesToRadians(Settings->SteerRate * DeltaSeconds);
		const float Angle = FMath::Acos(FMath::Clamp(FVector::DotProduct(SlideDirection, Input), -1.f, 1.f));
		if (Angle > KINDA_SMALL_NUMBER)
		{
			const FVector Axis = FVector::CrossProduct(SlideDirection, Input).GetSafeNormal();
			if (!Axis.IsNearlyZero())
			{
				SlideDirection = SlideDirection.RotateAngleAxisRad(FMath::Min(Angle, MaxRadians), Axis).GetSafeNormal2D();
			}
		}
	}

	CMC->Velocity = SlideDirection * Speed + FVector(0.f, 0.f, CMC->Velocity.Z);

	if (Alpha >= 1.f)
	{
		StopSlide();
	}
}

void AGSCharacter::StopSlide()
{
	if (!IsSliding())
	{
		return;
	}

	ActiveSlide.Reset();
	UnCrouch();
	RestoreFriction();
	OnSlideFinished.Broadcast();
}

void AGSCharacter::Jump()
{
	// The dash drives velocity every tick (and zeroes Z), so a jump now would be eaten but still counted.
	if (IsDashing())
	{
		bJumpQueuedAfterDash = true;
		return;
	}

	// Prompt 81: a jump during a wall run pushes off (part of the run: no Wall Kick, no air jump).
	if (TryWallRunPushOff())
	{
		return;
	}

	// Prompt 80: in the air a wall kick comes before any air jump, and doesn't use one up.
	if (TryWallKick())
	{
		return;
	}

	if (const UGSSlideSettings* Settings = ActiveSlide.Get())
	{
		// Slide-hop: leave the slide and carry its speed into the jump, x SlideHopSpeedMultiplier up to the chain cap (a
		// speed already past the cap, from a ramp, is kept). The hop keeps a friction override until it lands, so the
		// air doesn't brake it back to running speed.
		UCharacterMovementComponent* CMC = GetCharacterMovement();
		const FVector Flat(CMC->Velocity.X, CMC->Velocity.Y, 0.f);
		const float HopSpeed = Settings->GetHopSpeed(Flat.Size(), GetMoveSpeedRatio());
		const FVector HopDirection = Flat.IsNearlyZero() ? SlideDirection : Flat.GetSafeNormal();
		CMC->Velocity.X = HopDirection.X * HopSpeed;
		CMC->Velocity.Y = HopDirection.Y * HopSpeed;

		if (HopState != EHopState::None)
		{
			EndHopMomentum();
		}
		SaveAndClearFriction();
		HopState = EHopState::Pending;
		HopStartTime = GetWorld()->GetTimeSeconds();
		HopSettings = Settings;
		LastHopSpeed = HopSpeed;
		++SlideHops;
		StopSlide();
	}

	Super::Jump();
}

float AGSCharacter::GetDownhillAngle(const FVector& Direction) const
{
	const UCharacterMovementComponent* CMC = GetCharacterMovement();
	const FFindFloorResult& Floor = CMC->CurrentFloor;
	if (!CMC->IsMovingOnGround() || !Floor.IsWalkableFloor() || !Floor.HitResult.bBlockingHit)
	{
		return 0.f;
	}
	const FVector Normal = Floor.HitResult.ImpactNormal;
	if (Normal.Z <= KINDA_SMALL_NUMBER)
	{
		return 0.f;
	}
	// The floor drops by (Direction . flat normal) / Normal.Z per unit moved along Direction.
	const FVector Flat = Direction.GetSafeNormal2D();
	const float Drop = (Flat.X * Normal.X + Flat.Y * Normal.Y) / Normal.Z;
	return FMath::RadiansToDegrees(FMath::Atan(Drop));
}

void AGSCharacter::EndHopMomentum()
{
	if (HopState == EHopState::None)
	{
		return;
	}
	HopState = EHopState::None;
	HopSettings.Reset();
	RestoreFriction();
}

void AGSCharacter::HandleHopLanded()
{
	UCharacterMovementComponent* CMC = GetCharacterMovement();
	LastHopLandingSpeed = CMC->Velocity.Size2D();

	// Slide on at once when the slide input is held, or was pressed just before landing; the cooldown doesn't hold it
	// back. The slide keeps the hop's speed (its friction override is taken over before the hop's is given back).
	const UGSSlideSettings* Settings = HopSettings.Get();
	UGSAbilitySystemComponent* ASC = Cast<UGSAbilitySystemComponent>(CachedAbilitySystem.Get());
	if (Settings && ASC && !IsSliding())
	{
		const bool bHeld = ASC->IsAbilityInputHeld(GSGameplayTags::Ability_Slide);
		const bool bJustPressed = GetWorld()->GetTimeSeconds() - ASC->GetLastInputPressTime(GSGameplayTags::Ability_Slide)
			<= Settings->ChainSlideBufferTime;
		if (bHeld || bJustPressed)
		{
			FGameplayAbilitySpecHandle SlideHandle;
			for (const FGameplayAbilitySpec& Spec : ASC->GetActivatableAbilities())
			{
				if (Spec.Ability && Spec.Ability->IsA<UGSGameplayAbility_Slide>())
				{
					SlideHandle = Spec.Handle;
					break;
				}
			}
			if (SlideHandle.IsValid())
			{
				TGuardValue<bool> Request(bChainSlideRequested, true);
				ASC->TryActivateAbility(SlideHandle);
			}
			if (IsSliding())
			{
				++ChainSlides;
				UE_LOG(LogBanditBaller, Verbose, TEXT("[slide] chain slide %d at %.0f cm/s (hop %d)"), ChainSlides, SlideStartSpeed, SlideHops);
			}
		}
	}

	EndHopMomentum();
}

bool AGSCharacter::CanJumpInternal_Implementation() const
{
	// Still crouched for a frame after leaving a slide (uncrouch is pending) - allow the jump anyway.
	if (bIsCrouched && !GetCharacterMovement()->bWantsToCrouch)
	{
		return JumpIsAllowedInternal();
	}
	return Super::CanJumpInternal_Implementation();
}

FVector AGSCharacter::GetDashDirection() const
{
	const FVector Input = GetMovementInputDirection();
	if (!Input.IsNearlyZero())
	{
		return Input;
	}

	const FRotator ControlYaw(0.f, GetControlRotation().Yaw, 0.f);
	return ControlYaw.Vector();
}

void AGSCharacter::StartDash(const FVector& Direction, const UGSDashSettings& Settings)
{
	if (IsDashing())
	{
		// Chaining dashes: keep a queued jump for the end of the new dash instead of firing it into it.
		const bool bKeepQueuedJump = bJumpQueuedAfterDash;
		bJumpQueuedAfterDash = false;
		StopDash();
		bJumpQueuedAfterDash = bKeepQueuedJump;
	}

	UCharacterMovementComponent* CMC = GetCharacterMovement();
	// Prompt 84: the speed the dash begins with (a chained dash: the last one's exit speed; a slide: its speed, read
	// before it ends). The dash never ends slower than this, up to the ramp cap.
	DashEntrySpeed = CMC->Velocity.Size2D();
	if (IsSliding())
	{
		StopSlide();
	}
	// Prompt 84: a dash in the air during a slide-hop keeps the hop going (no air braking above running speed until it
	// lands; a held slide chains on at the landing). Its friction override stays: the dash adds and gives back its own.
	// On the ground a dash still ends the hop.
	bDashKeptHop = HopState != EHopState::None && CMC->IsFalling();
	if (!bDashKeptHop)
	{
		EndHopMomentum();
	}

	DashDirection = Direction.GetSafeNormal2D();
	if (DashDirection.IsNearlyZero())
	{
		DashDirection = GetActorForwardVector();
	}
	DashElapsed = 0.f;
	DashStartLocation = GetActorLocation();
	DashLastTraveled = 0.f;
	DashLastRequested = 0.f;
	// Faster than the base walk speed (Move Speed picks): the distance and exit speed grow with it for this dash,
	// the duration doesn't.
	DashSpeedRatio = GetMoveSpeedRatio();
	DashExitSpeed = GetDashExitSpeedFor(Settings, DashEntrySpeed, DashSpeedRatio);
	ActiveDash = &Settings;

	SaveAndClearFriction();
	SavedGravityScale = CMC->GravityScale;
	CMC->GravityScale = 0.f;

	// TickDash sets the (distance-capped) dash velocity before movement runs; hold still until then
	// so a full-speed frame can't slip through.
	CMC->Velocity = FVector::ZeroVector;
}

float AGSCharacter::GetDashExitSpeedFor(const UGSDashSettings& Settings, float EntrySpeed, float SpeedRatio) const
{
	const float OwnExit = FMath::Min(Settings.GetExitSpeed(SpeedRatio), Settings.GetDashSpeed(SpeedRatio));
	const UGSGameplayAbility_Slide* Slide = UGSGameplayAbility_Slide::FindGrantedSlide(CachedAbilitySystem.Get());
	const UGSSlideSettings* SlideSettings = Slide ? Slide->GetSettings() : nullptr;
	const float Cap = SlideSettings ? SlideSettings->GetMaxRampSpeed(SpeedRatio) : 0.f;
	return FMath::Max(OwnExit, FMath::Min(EntrySpeed, Cap));
}

void AGSCharacter::TickDash(float DeltaSeconds)
{
	const UGSDashSettings* Settings = ActiveDash.Get();
	if (!Settings)
	{
		StopDash();
		return;
	}

	// Measure actual progress along the dash, so frame hitches and collisions can't skew the distance.
	const float Traveled = FVector::DotProduct(GetActorLocation() - DashStartLocation, DashDirection);
	const float Remaining = Settings->GetDistance(DashSpeedRatio) - Traveled;

	// Blocked: last frame asked for real movement but we barely moved (wall / obstacle).
	const bool bBlocked = DashLastRequested > 5.f && (Traveled - DashLastTraveled) < DashLastRequested * 0.1f;

	// Done (CharacterMovement then moves with the exit speed this frame). The time cap is only a fallback.
	if (Remaining <= 1.f || bBlocked || DashElapsed >= Settings->Duration + 1.f)
	{
		StopDash();
		return;
	}

	// Frame-rate independent: never move further this frame than the distance left.
	const float Speed = Settings->GetDashSpeed(DashSpeedRatio);
	const float FrameSpeed = DeltaSeconds > 0.f ? FMath::Min(Speed, Remaining / DeltaSeconds) : Speed;

	GetCharacterMovement()->Velocity = DashDirection * FrameSpeed;
	DashLastTraveled = Traveled;
	DashLastRequested = FrameSpeed * DeltaSeconds;
	DashElapsed += DeltaSeconds;
}

void AGSCharacter::StopDash()
{
	const UGSDashSettings* Settings = ActiveDash.Get();
	if (!IsDashing())
	{
		return;
	}

	UCharacterMovementComponent* CMC = GetCharacterMovement();
	// Prompt 84: the exit speed fixed at the start (never slower than the dash began, up to the ramp cap).
	const float ExitSpeed = Settings ? DashExitSpeed : 0.f;
	CMC->Velocity = DashDirection * ExitSpeed;
	CMC->GravityScale = SavedGravityScale;

	ActiveDash.Reset();
	RestoreFriction();
	OnDashFinished.Broadcast();

	// A jump pressed during the dash happens now (ground jump, coyote jump or air jump as usual).
	if (bJumpQueuedAfterDash)
	{
		bJumpQueuedAfterDash = false;
		Jump();
	}
}

// ---------------------------------------------------------------------------
// Wall kick (Prompt 80, the Wall Kick item)
// ---------------------------------------------------------------------------

int32 AGSCharacter::GetWallKicksPerJump() const
{
	const UAbilitySystemComponent* ASC = CachedAbilitySystem.Get();
	if (!ASC || !ASC->HasAttributeSetForAttribute(UGSAttributeSet::GetWallKicksAttribute()))
	{
		return 0;
	}
	return FMath::Max(0, FMath::RoundToInt(ASC->GetNumericAttribute(UGSAttributeSet::GetWallKicksAttribute())));
}

bool AGSCharacter::FindWallKickWall(FVector& OutNormal, FVector& OutPoint) const
{
	FHitResult Hit;
	if (!MovementSettings || !FindNearbyWall(MovementSettings->WallKickReach, MovementSettings->WallKickMinSteepness, Hit))
	{
		return false;
	}
	OutNormal = FVector(Hit.ImpactNormal.X, Hit.ImpactNormal.Y, 0.f).GetSafeNormal();
	OutPoint = Hit.ImpactPoint;
	return true;
}

bool AGSCharacter::FindNearbyWall(float InReach, float MinSteepness, FHitResult& OutHit) const
{
	const UCapsuleComponent* Capsule = GetCapsuleComponent();
	const float Radius = Capsule->GetScaledCapsuleRadius();
	const float HalfHeight = Capsule->GetScaledCapsuleHalfHeight();
	const float Reach = Radius + FMath::Max(InReach, 0.f);
	// A wall's surface normal must be within (90 - steepness) degrees of the horizontal.
	const float MaxNormalZ = FMath::Cos(FMath::DegreesToRadians(FMath::Clamp(MinSteepness, 0.f, 90.f)));

	FCollisionObjectQueryParams Objects;
	Objects.AddObjectTypesToQuery(ECC_WorldStatic);
	Objects.AddObjectTypesToQuery(ECC_WorldDynamic); // not the map boundary (its own object type) or pawns
	FCollisionQueryParams Params(SCENE_QUERY_STAT(GSNearbyWall), false, this);

	// Rays out from the capsule at three heights in 16 directions; the nearest steep hit is the wall.
	const FVector Centre = GetActorLocation();
	float BestDistance = TNumericLimits<float>::Max();
	bool bFound = false;
	for (const float Height : { -0.5f, 0.f, 0.5f })
	{
		const FVector Start = Centre + FVector(0.f, 0.f, Height * HalfHeight);
		for (int32 i = 0; i < 16; ++i)
		{
			const float Angle = 2.f * PI * i / 16.f;
			const FVector Dir(FMath::Cos(Angle), FMath::Sin(Angle), 0.f);
			FHitResult Hit;
			if (!GetWorld()->LineTraceSingleByObjectType(Hit, Start, Start + Dir * Reach, Objects, Params))
			{
				continue;
			}
			if (FMath::Abs(Hit.ImpactNormal.Z) > MaxNormalZ + KINDA_SMALL_NUMBER || Hit.Distance >= BestDistance
				|| FVector(Hit.ImpactNormal.X, Hit.ImpactNormal.Y, 0.f).IsNearlyZero())
			{
				continue; // too flat (a floor, a ramp)
			}
			BestDistance = Hit.Distance;
			OutHit = Hit;
			bFound = true;
		}
	}
	return bFound;
}

bool AGSCharacter::TryWallKick()
{
	UCharacterMovementComponent* CMC = GetCharacterMovement();
	if (!MovementSettings || !CMC || !CMC->IsFalling() || WallKicksSinceLanded >= GetWallKicksPerJump())
	{
		return false;
	}
	if (GetWorld()->GetTimeSeconds() - LastWallKickTime < MovementSettings->WallKickCooldown)
	{
		return false; // too soon after the last kick (a mashed button)
	}
	// The ground jump still to come (coyote time after walking off a ledge) is a jump, not a kick.
	if (JumpCurrentCount == 0 && CanJumpWhileFalling())
	{
		return false;
	}
	FHitResult WallHit;
	if (!FindNearbyWall(MovementSettings->WallKickReach, MovementSettings->WallKickMinSteepness, WallHit))
	{
		return false;
	}
	const FVector Normal = FVector(WallHit.ImpactNormal.X, WallHit.ImpactNormal.Y, 0.f).GetSafeNormal();
	const FVector Point = WallHit.ImpactPoint;
	// Prompt 81d: a wall run on the wall kicked off waits WallRunReattachDelay.
	bHasBlockedWallRunWall = true;
	BlockedWallRunComponent = WallHit.GetComponent();
	BlockedWallRunItem = WallHit.Item;
	BlockedWallRunNormal = Normal;
	BlockedWallRunTime = GetWorld()->GetTimeSeconds();

	// Away from the wall at the running speed (x WallKickAwaySpeedScale) and up at a normal jump's speed; the speed along
	// the wall is kept, so it leaves at the running speed or more. The speed into or out of the wall is replaced.
	const FVector Flat(CMC->Velocity.X, CMC->Velocity.Y, 0.f);
	const FVector Along = Flat - Normal * FVector::DotProduct(Flat, Normal);
	const float AwaySpeed = CMC->MaxWalkSpeed * FMath::Max(MovementSettings->WallKickAwaySpeedScale, 0.f);
	const float UpSpeed = MovementSettings->WallKickZVelocity > 0.f ? MovementSettings->WallKickZVelocity : CMC->JumpZVelocity;
	CMC->Velocity = Along + Normal * AwaySpeed + FVector(0.f, 0.f, UpSpeed);

	++WallKicksSinceLanded;
	++WallKickCount;
	LastWallKickNormal = Normal;
	LastWallKickTime = GetWorld()->GetTimeSeconds();
	if (MovementSettings->WallKickCarryTime > 0.f)
	{
		if (!bWallKickCarry)
		{
			SaveAndClearFriction();
			bWallKickCarry = true;
		}
		WallKickCarryEndTime = LastWallKickTime + MovementSettings->WallKickCarryTime;
	}
	UE_LOG(LogBanditBaller, Log, TEXT("[jump] wall kick %d of %d: away %.0f, along %.0f, up %.0f cm/s"), WallKicksSinceLanded, GetWallKicksPerJump(),
		AwaySpeed, Along.Size(), UpSpeed);
	// TODO(co-op): the kick changes velocity locally (single-player / the listen-server host); clients need it predicted (M6).
	PlayWallKickFeedback(Point, Normal);
	return true;
}

void AGSCharacter::PlayWallKickFeedback(const FVector& Point, const FVector& Normal)
{
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	UNiagaraSystem* Effect = WallKickEffect ? WallKickEffect.Get() : AirJumpEffect.Get();
	USoundBase* Sound = WallKickSound ? WallKickSound.Get() : AirJumpSound.Get();
	if (Effect)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, Effect, Point, Normal.Rotation(), AirJumpEffectScale);
	}
	if (Sound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, Sound, Point);
	}
}

void AGSCharacter::EndWallKickCarry()
{
	if (bWallKickCarry)
	{
		bWallKickCarry = false;
		RestoreFriction();
	}
}

// ---------------------------------------------------------------------------
// Wall run (Prompt 81, the Wall Run item)
// ---------------------------------------------------------------------------

float AGSCharacter::GetWallRunDuration() const
{
	const UAbilitySystemComponent* ASC = CachedAbilitySystem.Get();
	if (!MovementSettings || !ASC || !ASC->HasAttributeSetForAttribute(UGSAttributeSet::GetWallRunTimeAttribute()))
	{
		return 0.f;
	}
	const float Extra = ASC->GetNumericAttribute(UGSAttributeSet::GetWallRunTimeAttribute());
	return Extra > KINDA_SMALL_NUMBER ? MovementSettings->WallRunBaseTime + Extra : 0.f;
}

FVector AGSCharacter::GetWallRunInput() const
{
	FVector Input = GetPendingMovementInputVector();
	if (Input.SizeSquared2D() < 0.01f)
	{
		Input = GetLastMovementInputVector();
	}
	Input.Z = 0.f;
	return Input.SizeSquared() < 0.01f ? FVector::ZeroVector : Input.GetSafeNormal();
}

bool AGSCharacter::IsBlockedWallRunWall(const FHitResult& Hit) const
{
	if (!bHasBlockedWallRunWall)
	{
		return false;
	}
	const FVector Normal = FVector(Hit.ImpactNormal.X, Hit.ImpactNormal.Y, 0.f).GetSafeNormal();
	const float Delay = MovementSettings ? MovementSettings->WallRunReattachDelay : 0.f;
	return GetWorld()->GetTimeSeconds() - BlockedWallRunTime < Delay // Prompt 81d: only for a moment
		&& Hit.GetComponent() == BlockedWallRunComponent.Get() && Hit.Item == BlockedWallRunItem
		&& FVector::DotProduct(Normal, BlockedWallRunNormal) > FMath::Cos(FMath::DegreesToRadians(30.f));
}

void AGSCharacter::TickWallRun(float DeltaSeconds)
{
	if (!bWallRunning)
	{
		TryStartWallRun();
		return;
	}
	UCharacterMovementComponent* CMC = GetCharacterMovement();
	const float RunSpeedRef = FMath::Max(CMC->MaxWalkSpeed, 1.f);
	if (GetWorld()->GetTimeSeconds() - WallRunStartTime >= WallRunLimit)
	{
		EndWallRun(TEXT("Time"));
		return;
	}
	if (IsDashing() || !Controller)
	{
		EndWallRun(TEXT("Dash"));
		return;
	}
	const FVector Input = GetWallRunInput();
	// Prompt 81c: the input pointing away from the wall (more than WallRunLeaveAngle off the run) steps off it: a sidestep
	// away (no lift), the speed along the wall kept. Judged on the world direction of the move input (camera-relative).
	if (IsWallRunLeaveInput(Input))
	{
		const FVector Leave = WallRunDir * WallRunSpeed + WallRunNormal * (RunSpeedRef * MovementSettings->WallRunLeaveSpeedScale);
		EndWallRun(TEXT("Leave"));
		CMC->Velocity = Leave; // no lift: it falls from here
		return;
	}
	if (Input.IsZero() || FVector::DotProduct(Input, WallRunDir) < FMath::Cos(FMath::DegreesToRadians(80.f)))
	{
		EndWallRun(TEXT("Input"));
		return;
	}
	// Something in the way slowed the last move (CharacterMovement sets the velocity from the actual move).
	const float Along = FVector::DotProduct(FVector(CMC->Velocity.X, CMC->Velocity.Y, 0.f), WallRunDir);
	if (Along < MovementSettings->WallRunEndSpeedScale * RunSpeedRef)
	{
		EndWallRun(TEXT("Slowed"));
		return;
	}

	// Still a wall beside us? (A corner or the wall's end ends the run.)
	const UCapsuleComponent* Capsule = GetCapsuleComponent();
	const float Radius = Capsule->GetScaledCapsuleRadius();
	const FVector Centre = GetActorLocation();
	FCollisionObjectQueryParams Objects;
	Objects.AddObjectTypesToQuery(ECC_WorldStatic);
	Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(GSWallRun), false, this);
	FHitResult Hit;
	const float MaxNormalZ = FMath::Cos(FMath::DegreesToRadians(MovementSettings->WallRunMinSteepness));
	if (!GetWorld()->LineTraceSingleByObjectType(Hit, Centre, Centre - WallRunNormal * (Radius + MovementSettings->WallRunReach + 30.f), Objects, Params)
		|| FMath::Abs(Hit.ImpactNormal.Z) > MaxNormalZ + KINDA_SMALL_NUMBER)
	{
		EndWallRun(TEXT("WallEnded"));
		return;
	}
	// Ground under the feet (the floor rose to meet us): land instead.
	FHitResult Floor;
	if (GetWorld()->LineTraceSingleByObjectType(Floor, Centre, Centre - FVector(0.f, 0.f, Capsule->GetScaledCapsuleHalfHeight() + 5.f), Objects, Params)
		&& Floor.ImpactNormal.Z > 0.7f)
	{
		EndWallRun(TEXT("Ground"));
		return;
	}

	// Follow the wall (a gentle curve), keep the speed along it, the distance from it and the height.
	const FVector NewNormal = FVector(Hit.ImpactNormal.X, Hit.ImpactNormal.Y, 0.f).GetSafeNormal();
	if (!NewNormal.IsNearlyZero())
	{
		WallRunNormal = NewNormal;
		WallRunLeanNormal = NewNormal;
		const FVector NewDir = (WallRunDir - WallRunNormal * FVector::DotProduct(WallRunDir, WallRunNormal)).GetSafeNormal();
		WallRunDir = NewDir.IsNearlyZero() ? WallRunDir : NewDir;
	}
	const float Distance = FVector::DotProduct(Centre - Hit.ImpactPoint, WallRunNormal);
	const float ToDistance = FMath::Clamp((WallRunDistance - Distance) * 8.f, -300.f, 300.f);
	const float ToHeight = FMath::Clamp((WallRunHeight - Centre.Z) * 8.f, -300.f, 300.f);
	CMC->Velocity = WallRunDir * WallRunSpeed + WallRunNormal * ToDistance + FVector(0.f, 0.f, ToHeight);
}

bool AGSCharacter::TryStartWallRun()
{
	UCharacterMovementComponent* CMC = GetCharacterMovement();
	if (!MovementSettings || !CMC || !CMC->IsFalling() || IsDashing() || IsSliding())
	{
		return false;
	}
	const float Limit = GetWallRunDuration();
	if (Limit <= 0.f || WallRunsSinceLanded >= GetWallRunsPerJump())
	{
		return false; // no Wall Run, or this jump's runs are used (Prompt 81d: one per Wall Run grant)
	}
	const FVector Input = GetWallRunInput();
	if (Input.IsZero())
	{
		return false;
	}
	FHitResult Hit;
	if (!FindNearbyWall(MovementSettings->WallRunReach, MovementSettings->WallRunMinSteepness, Hit) || IsBlockedWallRunWall(Hit))
	{
		return false;
	}
	const FVector Normal = FVector(Hit.ImpactNormal.X, Hit.ImpactNormal.Y, 0.f).GetSafeNormal();
	const FVector Flat(CMC->Velocity.X, CMC->Velocity.Y, 0.f);
	const FVector Along = Flat - Normal * FVector::DotProduct(Flat, Normal);
	// Prompt 81e: the whole air speed counts (a diagonal approach into the wall caps the part along it at ~70%), and the
	// run goes at that full speed along the wall. The approach must still be along it: at most WallRunMaxApproachAngle
	// into the wall, so the run has a direction.
	const float FlatSpeed = Flat.Size();
	const float AlongSpeed = Along.Size();
	if (FlatSpeed < MovementSettings->WallRunStartSpeedScale * CMC->MaxWalkSpeed
		|| AlongSpeed < FlatSpeed * FMath::Cos(FMath::DegreesToRadians(MovementSettings->WallRunMaxApproachAngle)))
	{
		return false; // too slow, or straight into the wall
	}
	const FVector Dir = Along / AlongSpeed;
	// The input: up to WallRunMaxInputAngle off the run toward the wall (W+A with the wall on the left), at most
	// WallRunLeaveAngle away from it (any further would step off at once, Prompt 81c).
	const bool bInputAway = FVector::DotProduct(Input, Normal) > 0.f;
	const float InputAngleLimit = bInputAway ? MovementSettings->WallRunLeaveAngle : MovementSettings->WallRunMaxInputAngle;
	if (FVector::DotProduct(Input, Dir) < FMath::Cos(FMath::DegreesToRadians(InputAngleLimit)))
	{
		return false; // the input isn't along the wall (or into it)
	}

	// Tall enough: wall all the way from half the minimum height below the centre to half above.
	const UCapsuleComponent* Capsule = GetCapsuleComponent();
	const float RayLength = Capsule->GetScaledCapsuleRadius() + MovementSettings->WallRunReach + 30.f;
	FCollisionObjectQueryParams Objects;
	Objects.AddObjectTypesToQuery(ECC_WorldStatic);
	Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(GSWallRunHeight), false, this);
	const FVector Centre = GetActorLocation();
	const float Half = MovementSettings->WallRunMinWallHeight * 0.5f;
	for (const float Offset : { -Half, -Half * 0.5f, Half * 0.5f, Half })
	{
		FHitResult Probe;
		const FVector Start = Centre + FVector(0.f, 0.f, Offset);
		if (!GetWorld()->LineTraceSingleByObjectType(Probe, Start, Start - Normal * RayLength, Objects, Params)
			|| FMath::Abs(Probe.ImpactNormal.Z) > FMath::Cos(FMath::DegreesToRadians(MovementSettings->WallRunMinSteepness)) + KINDA_SMALL_NUMBER)
		{
			return false; // a low wall, a car, a rail
		}
	}

	// Run: Flying (no gravity; the anim plays the run cycle since we aren't falling), the jump count kept.
	const int32 SavedJumpCount = JumpCurrentCount;
	const int32 SavedJumpCountPreJump = JumpCurrentCountPreJump;
	bWallRunning = true;
	WallRunStartTime = GetWorld()->GetTimeSeconds();
	WallRunLimit = Limit;
	WallRunSpeed = FlatSpeed; // Prompt 81e: the whole speed, turned along the wall
	WallRunHeight = Centre.Z;
	WallRunNormal = Normal;
	WallRunLeanNormal = Normal;
	WallRunDir = Dir;
	WallRunDistance = FVector::DotProduct(Centre - Hit.ImpactPoint, Normal);
	WallRunComponent = Hit.GetComponent();
	WallRunItem = Hit.Item;
	SavedMaxFlySpeed = CMC->MaxFlySpeed;
	SavedBrakingDecelerationFlying = CMC->BrakingDecelerationFlying;
	CMC->MaxFlySpeed = FlatSpeed; // the kept speed: the move input adds nothing on top (and nothing lower clamps it)
	CMC->BrakingDecelerationFlying = 0.f;
	SaveAndClearFriction();
	CMC->SetMovementMode(MOVE_Flying);
	JumpCurrentCount = SavedJumpCount; // the engine resets it when leaving Falling; a run uses no jumps
	JumpCurrentCountPreJump = SavedJumpCountPreJump;
	CMC->Velocity = Dir * FlatSpeed;
	++WallRunCount;
	++WallRunsSinceLanded;
	UE_LOG(LogBanditBaller, Log, TEXT("[jump] wall run %d (%d of %d this jump): %.0f cm/s along %s, %.1f s"), WallRunCount, WallRunsSinceLanded, GetWallRunsPerJump(),
		FlatSpeed, *GetNameSafe(Hit.GetActor()), Limit);
	return true;
}

void AGSCharacter::EndWallRun(FName Reason)
{
	if (!bWallRunning)
	{
		return;
	}
	bWallRunning = false;
	UCharacterMovementComponent* CMC = GetCharacterMovement();
	LastWallRunTime = static_cast<float>(GetWorld()->GetTimeSeconds() - WallRunStartTime);
	LastWallRunEndReason = Reason;
	// Prompt 81d: a new run on this wall waits WallRunReattachDelay (it needs a run left too: one per Wall Run per jump).
	bHasBlockedWallRunWall = true;
	BlockedWallRunTime = GetWorld()->GetTimeSeconds();
	BlockedWallRunComponent = WallRunComponent;
	BlockedWallRunItem = WallRunItem;
	BlockedWallRunNormal = WallRunNormal;

	CMC->MaxFlySpeed = SavedMaxFlySpeed;
	CMC->BrakingDecelerationFlying = SavedBrakingDecelerationFlying;
	RestoreFriction();
	if (CMC->MovementMode == MOVE_Flying)
	{
		const int32 SavedJumpCount = JumpCurrentCount;
		const int32 SavedJumpCountPreJump = JumpCurrentCountPreJump;
		CMC->SetMovementMode(MOVE_Falling); // falls as normal from here
		JumpCurrentCount = SavedJumpCount;
		JumpCurrentCountPreJump = SavedJumpCountPreJump;
		CMC->Velocity.Z = FMath::Min(CMC->Velocity.Z, 0.f);
	}
	UE_LOG(LogBanditBaller, Log, TEXT("[jump] wall run %d ended (%s) after %.2f s"), WallRunCount, *Reason.ToString(), LastWallRunTime);
}

bool AGSCharacter::TryWallRunPushOff()
{
	if (!bWallRunning || !MovementSettings)
	{
		return false;
	}
	UCharacterMovementComponent* CMC = GetCharacterMovement();
	const FVector Normal = WallRunNormal;
	const FVector Push = WallRunDir * WallRunSpeed + Normal * (CMC->MaxWalkSpeed * MovementSettings->WallRunPushAwaySpeedScale)
		+ FVector(0.f, 0.f, MovementSettings->WallRunPushZVelocity > 0.f ? MovementSettings->WallRunPushZVelocity : CMC->JumpZVelocity);
	EndWallRun(TEXT("Jump"));
	CMC->Velocity = Push;
	++WallRunPushCount;
	PlayWallKickFeedback(GetActorLocation() - Normal * GetCapsuleComponent()->GetScaledCapsuleRadius(), Normal);
	return true;
}

void AGSCharacter::TickWallRunLean(float DeltaSeconds)
{
	USkeletalMeshComponent* MeshComp = GetMesh();
	if (!MovementSettings || !MeshComp || !bHasBaseMeshRotation || WallRunLeanNormal.IsZero())
	{
		return;
	}
	const float Target = bWallRunning ? MovementSettings->WallRunLeanAngle : 0.f;
	WallRunLean = FMath::FInterpConstantTo(WallRunLean, Target, DeltaSeconds, MovementSettings->WallRunLeanSpeed);
	// The mesh's resting place (ACharacter's base offset: it follows crouching).
	const FVector BaseLocation = GetBaseTranslationOffset();
	if (!bWallRunning && WallRunLean <= KINDA_SMALL_NUMBER)
	{
		WallRunLean = 0.f;
		MeshComp->SetRelativeLocationAndRotation(BaseLocation, BaseMeshRelativeQuat);
		WallRunLeanNormal = FVector::ZeroVector; // upright again: nothing to do until the next run
		return;
	}
	// The body tilts about the capsule's centre with the feet toward the wall and the head away from it: its up turns
	// toward +Normal, so the feet (below the centre) swing in toward the wall.
	const float Radians = FMath::DegreesToRadians(WallRunLean);
	const FVector NewUp = (FVector::UpVector * FMath::Cos(Radians) + WallRunLeanNormal * FMath::Sin(Radians)).GetSafeNormal();
	const FQuat WorldLean = FQuat::FindBetweenNormals(FVector::UpVector, NewUp);
	const FQuat CapsuleQuat = GetCapsuleComponent()->GetComponentQuat();
	const FQuat LocalLean = CapsuleQuat.Inverse() * WorldLean * CapsuleQuat;
	MeshComp->SetRelativeLocationAndRotation(LocalLean.RotateVector(BaseLocation), LocalLean * BaseMeshRelativeQuat);
}

bool AGSCharacter::IsWallRunLeaveInput(const FVector& Input) const
{
	if (!bWallRunning || !MovementSettings || Input.IsZero())
	{
		return false;
	}
	// Away from the wall (toward its normal) and far enough off the run direction: W+A or A alone with the wall on the right.
	return FVector::DotProduct(Input, WallRunNormal) > KINDA_SMALL_NUMBER
		&& FVector::DotProduct(Input, WallRunDir) < FMath::Cos(FMath::DegreesToRadians(MovementSettings->WallRunLeaveAngle));
}

int32 AGSCharacter::GetWallRunsPerJump() const
{
	const UAbilitySystemComponent* ASC = CachedAbilitySystem.Get();
	if (!ASC || !ASC->HasAttributeSetForAttribute(UGSAttributeSet::GetWallRunsAttribute()))
	{
		return 0;
	}
	return FMath::Max(0, FMath::RoundToInt(ASC->GetNumericAttribute(UGSAttributeSet::GetWallRunsAttribute())));
}
