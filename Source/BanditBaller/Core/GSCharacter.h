// BanditBaller

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "BanditBallerCharacter.h"
#include "GameplayTagContainer.h"
#include "GSMeshAttachment.h"
#include "GSCharacter.generated.h"

class UAbilitySystemComponent;
class UGSAbilitySet;
class UGSInputConfig;
class UCameraShakeBase;
class UGSHealthComponent;
class UGSFloatingShieldsComponent;
class UGSFloatingGunComponent;
class UGSRazorCardsComponent;
class UGSBarbedWireComponent;
class UGSDynamiteComponent;
class UGSLuckyCoinComponent;
class UGSMolotovComponent;
class UGSTomahawkComponent;
class UGSDashSettings;
class UGSMovementSettings;
class UGSSlideSettings;
class UGSWeaponComponent;
class UInputAction;
class UGSProgressionComponent;
class UGSWeaponAnimInstance;
class UAnimInstance;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UNiagaraSystem;
class USoundBase;
struct FOnAttributeChangeData;
struct FGSCameraPreset;

/**
 * Player character. Third-person camera/movement/input come from the template character.
 * The ASC lives on AGSPlayerState; this pawn is its avatar.
 * Adds an over-the-shoulder camera with ADS and shoulder swap, aim/fire facing, coyote time,
 * and routes ability inputs to the ASC by gameplay tag. All tuning is in UGSMovementSettings.
 */
UCLASS()
class BANDITBALLER_API AGSCharacter : public ABanditBallerCharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	AGSCharacter();

	//~ IAbilitySystemInterface
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	//~ AActor
	virtual void Tick(float DeltaSeconds) override;
	/** Builds the cosmetic MeshAttachments (also in the editor's Blueprint preview). */
	virtual void OnConstruction(const FTransform& Transform) override;

	/** The worn props built from MeshAttachments, in the same order (tests / debug). */
	const TArray<TObjectPtr<UStaticMeshComponent>>& GetMeshAttachmentComponents() const { return MeshAttachmentComponents; }
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Aiming down sights. Local input on the owning client, replicated value elsewhere (server uses it for spread). */
	UFUNCTION(BlueprintPure, Category = "Camera")
	bool IsAiming() const { return IsLocallyControlled() ? bAimHeld : bAimingReplicated; }

	UFUNCTION(BlueprintPure, Category = "Weapons")
	UGSWeaponComponent* GetWeaponComponent() const { return WeaponComponent; }

	UFUNCTION(BlueprintPure, Category = "Health")
	UGSHealthComponent* GetHealthComponent() const { return HealthComponent; }

	/** The Floating Shields you see (visual only; the shields' state is the PlayerState's UGSShieldComponent). */
	UGSFloatingShieldsComponent* GetFloatingShields() const { return FloatingShields; }

	/** The Floating Guns (spawned from the FloatingGunLevel attribute). */
	UGSFloatingGunComponent* GetFloatingGuns() const { return FloatingGuns; }

	/** Razor Cards (throws while the RazorCardsLevel attribute is 1 or more). */
	UGSRazorCardsComponent* GetRazorCards() const { return RazorCards; }

	/** Barbed Wire (a damaging ring while the BarbedWireLevel attribute is 1 or more). */
	UGSBarbedWireComponent* GetBarbedWire() const { return BarbedWire; }

	/** Dynamite (lobs sticks while the DynamiteLevel attribute is 1 or more). */
	UGSDynamiteComponent* GetDynamite() const { return Dynamite; }

	/** Lucky Coin (flips bouncing coins while the LuckyCoinLevel attribute is 1 or more). */
	UGSLuckyCoinComponent* GetLuckyCoin() const { return LuckyCoin; }

	/** Molotov (throws bottles that leave fire while the MolotovLevel attribute is 1 or more). */
	UGSMolotovComponent* GetMolotov() const { return Molotov; }

	/** Tomahawk (throws tomahawks that come back while the TomahawkLevel attribute is 1 or more). */
	UGSTomahawkComponent* GetTomahawk() const { return Tomahawk; }

	// --- Camera debug / tests (local player): the same as the aim and shoulder-swap inputs ---
	void SetAimingForDebug(bool bAim) { bAim ? OnAimStarted() : OnAimCompleted(); }
	void SwapShoulderForDebug() { OnShoulderSwap(); }
	/** +1 camera over the right shoulder, -1 over the left. */
	float GetShoulderSide() const { return ShoulderSide; }

	// --- Camera presets and tilt-shift (Prompt 61b) ---

	/** gs.Camera.Preset as set (-1 = the asset's DefaultCameraPreset). */
	static int32 GetCameraPresetSetting();
	/** gs.Camera.TiltShift, clamped to 0..1 (before the fade while aiming). */
	static float GetTiltShiftSetting();
	/** The preset in use (gs.Camera.Preset, else DefaultCameraPreset), clamped to the asset's list. */
	int32 GetCameraPresetIndex() const;
	/** The aim arm / FOV in use for a preset: gs.Camera.AimArm / AimFOV when above 0, else the preset's. */
	static float GetTargetAimArmLength(const FGSCameraPreset& Preset);
	static float GetTargetAimFOV(const FGSCameraPreset& Preset);
	/** 0 = not aiming, 1 = fully in the aim view (blends at AimInterpSpeed). */
	float GetAimBlend() const { return CurrentAimBlend; }
	/** The arm, FOV and pivot height the preset and aim blend give (before camera collision). */
	float GetCameraArmLength() const { return CurrentArmLength; }
	float GetCameraFOV() const { return CurrentFOV; }
	float GetCameraPivotHeight() const { return CurrentPivotHeight; }
	/** The shoulder offset's Y as blended now (+ right, - left; the shoulder swap eases it across). */
	float GetCameraShoulderY() const { return CurrentShoulderY; }
	/** The boom's pivot in the world (component location + TargetOffset). */
	FVector GetCameraPivotLocation() const;
	/** The soft collision's arm fraction (1 = full length) and the last soft probe's hit fraction. */
	float GetCameraCollisionFraction() const { return CameraCollisionFraction; }
	float GetCameraSoftProbeFraction() const { return CameraSoftProbeFraction; }
	/** A control rotation whose view ray (crosshair) meets Target, for this boom (debug aim / tests). */
	FRotator GetControlRotationToAim(const FVector& Target) const;
	/** The tilt-shift strength applied this frame (setting x the aim fade; 0 = off). */
	float GetTiltShiftStrength() const { return TiltShiftStrength; }
	/** True while the tilt-shift material is in the camera's post-process blendables. */
	bool IsTiltShiftPassActive() const;
	/** Where the bottom band's blur starts this frame (0..1 of the screen height). */
	float GetTiltShiftBottomBandStart() const { return TiltShiftBottomBandStart; }

	/** True while the pawn turns to face the camera (aiming or firing). */
	UFUNCTION(BlueprintPure, Category = "Movement")
	bool IsFacingCamera() const { return bFacingCamera; }

	// --- Weapon animations (Prompt 66g; cosmetic, local) ---

	/** GA_Fire: one shot fired (the fire kick). */
	void NotifyShotFired() { ++ShotsFiredCount; }
	/** GA_Reload: a reload of Duration seconds started (the reload animation is fitted to it). */
	void NotifyReloadStarted(float Duration) { ++ReloadsStartedCount; LastReloadDuration = Duration; }
	int32 GetShotsFiredCount() const { return ShotsFiredCount; }
	int32 GetReloadsStartedCount() const { return ReloadsStartedCount; }
	float GetLastReloadDuration() const { return LastReloadDuration; }

	/**
	 * The active gun's anim set (UGSWeaponData::AnimSet) drives the mesh through WeaponAnimClass; a gun without one (the
	 * rifle) gets the mesh's default anim class back (ABP_Unarmed). Called when the guns change; not after death.
	 */
	void RefreshWeaponAnimation();
	/** True while the mesh runs WeaponAnimClass for the active gun. */
	bool IsUsingWeaponAnimation() const;
	TSubclassOf<UAnimInstance> GetDefaultAnimClass() const { return DefaultAnimClass; }

	// --- Movement abilities (driven by GA_Slide / GA_Dash; runs on owner and server) ---

	bool CanStartSlide(float MinSpeed) const;
	void StartSlide(const UGSSlideSettings& Settings);
	void StopSlide();
	bool IsSliding() const { return ActiveSlide.IsValid(); }

	/** Movement input direction (flattened), else camera forward. */
	FVector GetDashDirection() const;
	void StartDash(const FVector& Direction, const UGSDashSettings& Settings);
	void StopDash();
	bool IsDashing() const { return ActiveDash.IsValid(); }

	/**
	 * Speed ratio for the slide and dash: the MoveSpeed attribute / DA_PlayerMovementSettings MaxWalkSpeed, never
	 * below 1 (1 without an ASC or settings). Read live; a slide or dash keeps the value it started with.
	 */
	float GetMoveSpeedRatio() const;

	/** The ratio the current (or last) slide / dash started with (tests / debug). */
	float GetSlideSpeedRatio() const { return SlideSpeedRatio; }
	float GetDashSpeedRatio() const { return DashSpeedRatio; }
	/** Prompt 84: the horizontal speed the current (or last) dash began with, and the exit speed it ends at. */
	float GetDashEntrySpeed() const { return DashEntrySpeed; }
	float GetDashExitSpeed() const { return DashExitSpeed; }
	/** Prompt 84: the current (or last) dash was made in the air during a slide-hop and kept the hop going. */
	bool DidDashKeepHop() const { return bDashKeptHop; }
	/**
	 * Prompt 84: the exit speed a dash begun at EntrySpeed ends at: the larger of the dash's own exit speed (min(ExitSpeed,
	 * dash speed) x the speed ratio) and EntrySpeed, the kept part never past the ramp cap (the slide's MaxRampSpeed x the
	 * ratio; without a slide ability nothing is kept).
	 */
	float GetDashExitSpeedFor(const UGSDashSettings& Settings, float EntrySpeed, float SpeedRatio) const;
	/** Speed the current (or last) slide started at, after its MaxSpeed cap (a chain slide: its landing speed). */
	float GetSlideStartSpeed() const { return SlideStartSpeed; }
	/** The current (or last) slide's horizontal speed as it last set it. */
	float GetSlideSpeed() const { return SlideSpeed; }
	/** The current slide is on a ramp (moving down a slope past RampMinAngle) this frame. */
	bool IsRampBoosting() const { return bSlideOnRamp; }
	/** The current (or last) slide was started on a slide-hop's landing. */
	bool IsChainSlide() const { return bChainSlide; }

	// --- Slide-hop chain (Prompt 71; tests / debug) ---

	/** GA_Slide asks while it activates: a slide on a slide-hop's landing isn't held back by the cooldown. */
	bool IsChainSlideRequested() const { return bChainSlideRequested; }
	/** A slide-hop is under way: from the jump out of the slide until it lands. Air braking is off above running speed. */
	bool IsHopMomentumActive() const { return HopState != EHopState::None; }
	/** Horizontal speed the last slide-hop left with (after SlideHopSpeedMultiplier and the chain cap). */
	float GetLastHopSpeed() const { return LastHopSpeed; }
	/** Horizontal speed the last slide-hop had the moment it landed. */
	float GetLastHopLandingSpeed() const { return LastHopLandingSpeed; }
	/** Slide-hops and the slides started on their landings, this session. */
	int32 GetSlideHops() const { return SlideHops; }
	int32 GetChainSlides() const { return ChainSlides; }

	/** Fired when the slide/dash ends for any reason. */
	FSimpleMulticastDelegate OnSlideFinished;
	FSimpleMulticastDelegate OnDashFinished;

	//~ ACharacter
	/**
	 * Jumping during a slide ends it and keeps the momentum (slide-hop: x SlideHopSpeedMultiplier up to the chain cap,
	 * no air braking above running speed until it lands; landing with the slide input held or just pressed slides on at
	 * once). Jumping during a dash is queued and happens
	 * when the dash ends (the dash would otherwise overwrite the jump's upward speed and waste the jump).
	 */
	virtual void Jump() override;

	// --- Extra jumps (ExtraJumps attribute -> JumpMaxCount; tests / debug) ---

	/** Air jumps taken since the player last stood on the ground. */
	int32 GetAirJumpsSinceLanded() const { return AirJumpsSinceLanded; }

	/** Upward speed the most recent air jump set. */
	float GetLastAirJumpZVelocity() const { return LastAirJumpZVelocity; }

	/** Air-jump puffs / sounds played so far (cosmetic). */
	int32 GetAirJumpFeedbackCount() const { return AirJumpFeedbackCount; }

	// --- Wall kick (Prompt 80) ---

	/** Wall kicks taken since the player last stood on the ground. */
	int32 GetWallKicksSinceLanded() const { return WallKicksSinceLanded; }

	/** Wall kicks per jump (the WallKicks attribute, rounded). */
	int32 GetWallKicksPerJump() const;

	/** Wall kicks done this life (tests) and the wall normal of the last one. */
	int32 GetWallKickCount() const { return WallKickCount; }
	FVector GetLastWallKickNormal() const { return LastWallKickNormal; }

	/**
	 * The nearest wall a kick could use now: within WallKickReach of the capsule's side, steeper than WallKickMinSteepness,
	 * world geometry only (WorldStatic / WorldDynamic: towers and props count; pawns and the map boundary don't). False if none.
	 */
	bool FindWallKickWall(FVector& OutNormal, FVector& OutPoint) const;

	/**
	 * The nearest wall within Reach of the capsule's side and steeper than MinSteepness (degrees from the ground): rays out
	 * from the capsule in 16 directions at three heights, world geometry only (WorldStatic / WorldDynamic; not pawns or the
	 * map boundary). False if none.
	 */
	bool FindNearbyWall(float Reach, float MinSteepness, FHitResult& OutHit) const;

	// --- Wall run (Prompt 81) ---

	bool IsWallRunning() const { return bWallRunning; }
	/** How long a wall run lasts now: WallRunBaseTime + the WallRunTime attribute, or 0 without the item. */
	float GetWallRunDuration() const;
	/** Wall runs started this life, how long the last one lasted (game s), why it ended, and push-offs (tests). */
	int32 GetWallRunCount() const { return WallRunCount; }
	/** Prompt 81d: wall runs per jump (the WallRuns attribute: one per Wall Run grant) and runs started since landing. */
	int32 GetWallRunsPerJump() const;
	int32 GetWallRunsSinceLanded() const { return WallRunsSinceLanded; }
	float GetLastWallRunTime() const { return LastWallRunTime; }
	FName GetLastWallRunEndReason() const { return LastWallRunEndReason; }
	int32 GetWallRunPushCount() const { return WallRunPushCount; }
	/** The running wall's normal (flat) and the run direction (flat). */
	FVector GetWallRunNormal() const { return WallRunNormal; }
	FVector GetWallRunDirection() const { return WallRunDir; }

	/** A jump was pressed during the dash and will happen when it ends. */
	bool IsJumpQueuedAfterDash() const { return bJumpQueuedAfterDash; }

	const UGSMovementSettings* GetMovementSettings() const { return MovementSettings; }

protected:
	virtual bool CanJumpInternal_Implementation() const override;
	/** Air jumps (JumpCurrentCount >= 2) set the same upward speed every time and play the air-jump feedback. */
	virtual void OnJumped_Implementation() override;
	//~ AActor / APawn / ACharacter
	virtual void BeginPlay() override;
	virtual void PossessedBy(AController* NewController) override;
	virtual void UnPossessed() override;
	virtual void OnRep_PlayerState() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void OnMovementModeChanged(EMovementMode PrevMovementMode, uint8 PreviousCustomMode = 0) override;
	virtual bool CanJumpWhileFalling() const override;

	/** Abilities/effects granted on first spawn (e.g. DA_PlayerAbilitySet with GE_InitPlayerStats). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Abilities")
	TObjectPtr<UGSAbilitySet> StartupAbilitySet;

	/** Movement + camera tuning (DA_PlayerMovementSettings). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement")
	TObjectPtr<UGSMovementSettings> MovementSettings;

	/** Input actions that activate abilities by tag (DA_PlayerInputConfig). */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UGSInputConfig> InputConfig;

	/** Hold to aim down sights (local camera + facing; not an ability). */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> AimAction;

	/** Press to swap the camera to the other shoulder. */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> ShoulderSwapAction;

	/** Prompt 79: press to use what is in reach, the nearest first (AGSPlayerController::TryUse: a slot machine, a blackjack table). IA_Use, E, gamepad D-pad up. */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> UseAction;

	/** Loadout: up to 2 weapons with per-weapon ammo. Starting weapons are set on BP_GSCharacter. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapons")
	TObjectPtr<UGSWeaponComponent> WeaponComponent;

	/** Shared health/death logic (listens to the PlayerState ASC's Health). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Health")
	TObjectPtr<UGSHealthComponent> HealthComponent;

	/** Floating Shield visuals: mesh, material, orbit and block / return feedback are set on BP_GSCharacter. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Upgrades")
	TObjectPtr<UGSFloatingShieldsComponent> FloatingShields;

	/** Floating Gun: spawns the guns for the player's FloatingGunLevel (tuning in DA_FloatingGunSettings). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Upgrades")
	TObjectPtr<UGSFloatingGunComponent> FloatingGuns;

	/** Razor Cards: throws homing cards for the player's RazorCardsLevel (tuning in DA_RazorCardsSettings). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Upgrades")
	TObjectPtr<UGSRazorCardsComponent> RazorCards;

	/** Barbed Wire: the damaging ring for the player's BarbedWireLevel (tuning in DA_BarbedWireSettings). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Upgrades")
	TObjectPtr<UGSBarbedWireComponent> BarbedWire;

	/** Dynamite: lobs sticks at the biggest group for the player's DynamiteLevel (tuning in DA_DynamiteSettings). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Upgrades")
	TObjectPtr<UGSDynamiteComponent> Dynamite;

	/** Lucky Coin: flips bouncing coins for the player's LuckyCoinLevel (tuning in DA_LuckyCoinSettings). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Upgrades")
	TObjectPtr<UGSLuckyCoinComponent> LuckyCoin;

	/** Molotov: throws bottles that leave fire patches for the player's MolotovLevel (tuning in DA_MolotovSettings). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Upgrades")
	TObjectPtr<UGSMolotovComponent> Molotov;

	/** Tomahawk: throws tomahawks that come back for the player's TomahawkLevel (tuning in DA_TomahawkSettings). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Upgrades")
	TObjectPtr<UGSTomahawkComponent> Tomahawk;

	/** Played on the local player's camera when they take damage (CS_PlayerHit). */
	UPROPERTY(EditDefaultsOnly, Category = "Health")
	TSubclassOf<UCameraShakeBase> HitCameraShake;

	/** Cosmetic props worn on the mesh (the robber's ski mask and loot bag; set on BP_GSCharacter). No collision. */
	UPROPERTY(EditDefaultsOnly, Category = "Appearance")
	TArray<FGSMeshAttachment> MeshAttachments;

	/** Prompt 66g: the anim class that plays a gun's UGSWeaponAnimSet (UGSWeaponAnimInstance). */
	UPROPERTY(EditDefaultsOnly, Category = "Appearance")
	TSubclassOf<UGSWeaponAnimInstance> WeaponAnimClass;

private:
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> MeshAttachmentComponents;

	// --- Ability system ---
	void InitAbilitySystem();
	void ClearAbilitySystem();
	void OnMoveSpeedChanged(const FOnAttributeChangeData& Data);
	void ApplyMoveSpeed(float NewSpeed);
	void OnExtraJumpsChanged(const FOnAttributeChangeData& Data);
	/** JumpMaxCount = 1 + ExtraJumps (rounded, never below 1). */
	void ApplyExtraJumps(float NewExtraJumps);

	/** Placeholder puff + sound at the feet (local cosmetic; skipped during client move replays). */
	void PlayAirJumpFeedback();
	/** Prompt 80: in the air with a kick left and a wall in reach, kick off it (before any air jump). True if it kicked. */
	bool TryWallKick();
	void PlayWallKickFeedback(const FVector& Point, const FVector& Normal);

	// --- Input ---
	void OnAbilityInputPressed(FGameplayTag InputTag);
	void OnAbilityInputReleased(FGameplayTag InputTag);
	void OnAimStarted();
	void OnAimCompleted();
	void OnShoulderSwap();
	void OnUse();

	// --- Health / death ---
	UFUNCTION()
	void OnHealthChanged(UGSHealthComponent* InHealthComponent, float OldHealth, float NewHealth, AActor* DamageInstigator);

	UFUNCTION()
	void OnDeathStarted(AActor* DeadActor, AActor* Killer);

	// --- Weapon animations (Prompt 66g) ---
	UFUNCTION()
	void HandleWeaponStateChanged();

	int32 ShotsFiredCount = 0;
	int32 ReloadsStartedCount = 0;
	float LastReloadDuration = 0.f;

	/** The mesh's anim class from the Blueprint (ABP_Unarmed), used for guns without an anim set. */
	UPROPERTY(Transient)
	TSubclassOf<UAnimInstance> DefaultAnimClass;

	// --- Movement / camera ---
	void ApplyMovementSettings();
	void UpdateFacingFromInput();
	void ApplyFacingMode();
	void UpdateCamera(float DeltaSeconds);

	UFUNCTION(Server, Reliable)
	void ServerSetAimState(bool bNewAiming, bool bNewFacingCamera);

	UFUNCTION()
	void OnRep_FacingCamera();

	/** Replicated so the server and other clients simulate the same rotation mode. */
	UPROPERTY(ReplicatedUsing = OnRep_FacingCamera)
	bool bFacingCamera = false;

	/** Replicated aim state for non-owning machines (server spread, other clients' animation later). */
	UPROPERTY(Replicated)
	bool bAimingReplicated = false;

	// Local-only input state.
	bool bAimHeld = false;
	bool bFireHeld = false;

	// Local-only camera state. ShoulderSide: +1 right, -1 left.
	float ShoulderSide = 1.f;
	float CurrentShoulderY = 0.f;
	float CurrentArmLength = 0.f;
	float CurrentFOV = 90.f;
	float CurrentAimBlend = 0.f;
	float CurrentPivotHeight = 0.f;
	float CameraCollisionFraction = 1.f;
	float CameraSoftProbeFraction = 1.f;

	// Tilt-shift (local only).
	void UpdateTiltShift();
	float TiltShiftStrength = 0.f;
	float TiltShiftBottomBandStart = 1.f;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> TiltShiftMID;

	/** World time when the pawn last left the ground without jumping (for coyote time). */
	double LastGroundedTime = -1000.0;

	// --- Slide / dash state ---
	void TickSlide(float DeltaSeconds);
	void TickDash(float DeltaSeconds);
	void SaveAndClearFriction();
	void RestoreFriction();
	FVector GetMovementInputDirection() const;

	TWeakObjectPtr<const UGSSlideSettings> ActiveSlide;
	FVector SlideDirection = FVector::ForwardVector;
	float SlideStartSpeed = 0.f;
	float SlideElapsed = 0.f;
	/** The slide's speed now; the decay curve runs from DecayStartSpeed over DecayElapsed (restarted after a ramp). */
	float SlideSpeed = 0.f;
	float SlideDecayStartSpeed = 0.f;
	float SlideDecayElapsed = 0.f;
	/** A chain slide keeps its speed this long before the decay starts. */
	float SlideHoldRemaining = 0.f;
	bool bSlideOnRamp = false;
	bool bChainSlide = false;

	// --- Slide-hop chain ---
	enum class EHopState : uint8 { None, Pending, Airborne };
	/** Slope of the floor along Direction in degrees, positive downhill (0 off the ground or on flat floor). */
	float GetDownhillAngle(const FVector& Direction) const;
	/** A hop landed (or was dropped): start a chain slide if the slide input is held or was just pressed, then release
	 *  the hop's friction override. */
	void HandleHopLanded();
	/** Ends the hop state and gives back its friction override. */
	void EndHopMomentum();
	EHopState HopState = EHopState::None;
	double HopStartTime = 0.0;
	TWeakObjectPtr<const UGSSlideSettings> HopSettings;
	bool bChainSlideRequested = false;
	float LastHopSpeed = 0.f;
	float LastHopLandingSpeed = 0.f;
	int32 SlideHops = 0;
	int32 ChainSlides = 0;
	/** GetMoveSpeedRatio() when the slide started; scales SpeedBoost, MaxSpeed and EndSpeed for the whole slide. */
	float SlideSpeedRatio = 1.f;
	/** GetMoveSpeedRatio() when the dash started; scales Distance and ExitSpeed for the whole dash. */
	float DashSpeedRatio = 1.f;
	/** Prompt 84: the speed the dash began with and the exit speed it ends at (fixed at the start). */
	float DashEntrySpeed = 0.f;
	float DashExitSpeed = 0.f;
	bool bDashKeptHop = false;

	TWeakObjectPtr<const UGSDashSettings> ActiveDash;
	FVector DashDirection = FVector::ForwardVector;
	float DashElapsed = 0.f;
	/** Where the dash started; distance is measured from here so hitches and walls can't skew it. */
	FVector DashStartLocation = FVector::ZeroVector;
	/** Distance moved along the dash direction as of the previous tick (to detect being blocked). */
	float DashLastTraveled = 0.f;
	/** Distance requested for the previous frame. */
	float DashLastRequested = 0.f;
	float SavedGravityScale = 1.f;

	int32 FrictionOverrideCount = 0;
	float SavedGroundFriction = 0.f;
	float SavedBrakingDecelerationWalking = 0.f;
	float SavedBrakingDecelerationFalling = 0.f;

	/** Camera height compensation while the capsule is shrunk (local only). */
	float CurrentCameraHeightOffset = 0.f;
	float TargetCameraHeightOffset = 0.f;

	TWeakObjectPtr<UAbilitySystemComponent> CachedAbilitySystem;
	FDelegateHandle MoveSpeedChangedHandle;
	FDelegateHandle ExtraJumpsChangedHandle;

	// --- Extra jump state ---
	int32 AirJumpsSinceLanded = 0;
	float LastAirJumpZVelocity = 0.f;
	int32 AirJumpFeedbackCount = 0;
	int32 WallKicksSinceLanded = 0;
	int32 WallKickCount = 0;
	FVector LastWallKickNormal = FVector::ZeroVector;
	double LastWallKickTime = -1000.0;
	/** A kick's carry window (no air braking) is on until this time or landing. */
	bool bWallKickCarry = false;
	double WallKickCarryEndTime = 0.0;
	void EndWallKickCarry();

	// --- Wall run (Prompt 81) ---
	/** Start (in the air, running along a tall wall with the input along it), keep (height, speed, distance) or end the run. */
	void TickWallRun(float DeltaSeconds);
	bool TryStartWallRun();
	/** Back to falling; a new run on this wall waits WallRunReattachDelay (Prompt 81d). */
	void EndWallRun(FName Reason);
	/** Jump during a wall run: push off away and up (no Wall Kick, no air jump). True if it pushed. */
	bool TryWallRunPushOff();
	/** The move input this frame (pending, else the last consumed), flat. */
	FVector GetWallRunInput() const;
	/** Prompt 81c: Input points away from the running wall by more than WallRunLeaveAngle from the run direction. */
	bool IsWallRunLeaveInput(const FVector& Input) const;
	/** True if Hit is the wall last left (same component and instance, normal within 30 deg) less than WallRunReattachDelay ago. */
	bool IsBlockedWallRunWall(const FHitResult& Hit) const;
	void TickWallRunLean(float DeltaSeconds);

	bool bWallRunning = false;
	double WallRunStartTime = 0.0;
	float WallRunLimit = 0.f;
	float WallRunSpeed = 0.f;
	float WallRunHeight = 0.f;
	float WallRunDistance = 0.f;
	FVector WallRunNormal = FVector::ZeroVector;
	FVector WallRunDir = FVector::ZeroVector;
	TWeakObjectPtr<UPrimitiveComponent> WallRunComponent;
	int32 WallRunItem = INDEX_NONE;
	/** Prompt 81d: the wall last left (a run's end or a kick) and when: a new run on it waits WallRunReattachDelay. Landing clears it. */
	bool bHasBlockedWallRunWall = false;
	TWeakObjectPtr<UPrimitiveComponent> BlockedWallRunComponent;
	int32 BlockedWallRunItem = INDEX_NONE;
	FVector BlockedWallRunNormal = FVector::ZeroVector;
	double BlockedWallRunTime = -1000.0;
	/** Prompt 81d: wall runs started since the player last stood on the ground. */
	int32 WallRunsSinceLanded = 0;
	float SavedMaxFlySpeed = 0.f;
	float SavedBrakingDecelerationFlying = 0.f;
	int32 WallRunCount = 0;
	int32 WallRunPushCount = 0;
	float LastWallRunTime = 0.f;
	FName LastWallRunEndReason = NAME_None;
	/** The wall-run tilt (deg, eased; feet toward the wall, head away) and the mesh's own relative rotation it tilts from. */
	float WallRunLean = 0.f;
	FVector WallRunLeanNormal = FVector::ZeroVector;
	FQuat BaseMeshRelativeQuat = FQuat::Identity;
	bool bHasBaseMeshRotation = false;
	bool bJumpQueuedAfterDash = false;

	// --- Level-up glow (cosmetic, every machine; bound to this player's UGSProgressionComponent::OnLevelUp) ---
	UFUNCTION()
	void HandleLevelUp(int32 NewLevel);
	void TickLevelUpGlow(float DeltaSeconds);

	TWeakObjectPtr<UGSProgressionComponent> CachedProgression;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> LevelUpGlowMID;

	float LevelUpGlowRemaining = 0.f;

public:
	/** Level-up glow playing on the mesh (tests). */
	bool IsLevelUpGlowActive() const { return LevelUpGlowRemaining > 0.f; }

protected:
	/** Placeholder level-up flash: overlay material on the mesh (M_LevelUpGlow, scalar "Glow" faded 1 -> 0). */
	UPROPERTY(EditDefaultsOnly, Category = "Level Up")
	TObjectPtr<UMaterialInterface> LevelUpGlowMaterial;

	UPROPERTY(EditDefaultsOnly, Category = "Level Up", meta = (Units = "s"))
	float LevelUpGlowDuration = 0.8f;

	UPROPERTY(EditDefaultsOnly, Category = "Level Up")
	FName LevelUpGlowParameter = TEXT("Glow");

	/** Placeholder puff spawned at the feet on each air jump (optional). */
	UPROPERTY(EditDefaultsOnly, Category = "Jump")
	TObjectPtr<UNiagaraSystem> AirJumpEffect;

	UPROPERTY(EditDefaultsOnly, Category = "Jump")
	FVector AirJumpEffectScale = FVector(0.4f);

	/** Placeholder sound played at the feet on each air jump (optional). */
	UPROPERTY(EditDefaultsOnly, Category = "Jump")
	TObjectPtr<USoundBase> AirJumpSound;

	/** Prompt 80: puff at the wall on each wall kick (none set: the air jump's, AirJumpEffect). */
	UPROPERTY(EditDefaultsOnly, Category = "Jump")
	TObjectPtr<UNiagaraSystem> WallKickEffect;

	/** Prompt 80: sound on each wall kick (none set: the air jump's, AirJumpSound). */
	UPROPERTY(EditDefaultsOnly, Category = "Jump")
	TObjectPtr<USoundBase> WallKickSound;
};
