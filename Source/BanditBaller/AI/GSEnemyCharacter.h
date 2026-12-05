// BanditBaller

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "GameFramework/Character.h"
#include "GSEnemyCharacter.generated.h"

class UAbilitySystemComponent;
class UGSAttributeSet;
class UGSEnemyData;
class UGSEnemyShieldComponent;
class UGSHealthComponent;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;
class UWidgetComponent;
struct FOnAttributeChangeData;

/** Prompt 65: what the aim laser shows (a sniper aim). */
enum class EGSAimLaserMode : uint8
{
	Off,
	/** From the muzzle to the target's chest, every frame. */
	Follow,
	/** Held still on the locked line, bright and flashing. */
	Locked,
};

/**
 * Base enemy. Owns its ASC + UGSAttributeSet, initialized from UGSEnemyData on spawn
 * (stats, mesh, abilities, StateTree). Dies through UGSHealthComponent (OnEnemyKilled).
 */
UCLASS()
class BANDITBALLER_API AGSEnemyCharacter : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	AGSEnemyCharacter();

	//~ IAbilitySystemInterface
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintPure, Category = "Enemy")
	const UGSEnemyData* GetEnemyData() const { return EnemyData; }

	/** Set the enemy type before BeginPlay (e.g. on a deferred spawn). Ignored once play has begun. */
	void SetEnemyData(UGSEnemyData* InEnemyData);

	/**
	 * Server: spawn an enemy of EnemyData standing on NavLocation (a NavMesh point, e.g. from
	 * UGSSpawnLocationFinder), facing FaceTowards. Used by the wave director and gs.Spawn.
	 */
	static AGSEnemyCharacter* SpawnEnemy(UWorld* World, UGSEnemyData* EnemyData, const FVector& NavLocation, const FVector& FaceTowards, int32 WaveRound = 0);

	UFUNCTION(BlueprintPure, Category = "Enemy")
	UGSHealthComponent* GetHealthComponent() const { return HealthComponent; }

	/** Server: show/hide the attack wind-up telegraph (replicated to clients). */
	void SetTelegraphing(bool bInTelegraphing);

	/** What enemy shots collide with: world geometry and pawns (players ignore the Visibility channel). */
	static FCollisionObjectQueryParams GetShotObjectQueryParams();

	/** World-space muzzle of the ranged weapon (falls back to chest height in front of the enemy). */
	FVector GetMuzzleLocation() const;

	/** Server -> all: cosmetic shot (muzzle effect, sound, debug line; the impact belongs to the projectile). */
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastShotFired(FVector_NetQuantize Start, FVector_NetQuantize End, bool bHit);

	virtual void Tick(float DeltaSeconds) override;

	/** The props from EnemyData->MeshAttachments (cap, baton), one component each (tests). */
	const TArray<TObjectPtr<UStaticMeshComponent>>& GetMeshAttachmentComponents() const { return MeshAttachmentComponents; }

	/** The gun mesh of a ranged enemy (EnemyData->Weapon->Mesh); no mesh for melee enemies (tests). */
	UStaticMeshComponent* GetWeaponMeshComponent() const { return WeaponMeshComponent; }

	/** The aim laser beam (tests: shown while aiming). */
	UStaticMeshComponent* GetAimLaserComponent() const { return AimLaserComponent; }

	/**
	 * Prompt 65, the sniper aim's laser (shown only with EnemyData->AimLaserMaterial). Follow: from the muzzle to Target's
	 * chest every frame. Locked: held on Start..End, bright and flashing. Off hides it. Local only (TODO(co-op)).
	 */
	void SetAimLaserFollow(AActor* Target);
	void SetAimLaserLocked(const FVector& Start, const FVector& End);
	void ClearAimLaser();
	EGSAimLaserMode GetAimLaserMode() const { return AimLaserMode; }
	/** Where the laser ended when it was last drawn (tests). */
	FVector GetAimLaserEnd() const { return AimLaserDrawnEnd; }

	/** Where this enemy's shots aim on Target: its chest (EnemyData->AimHeightOffset above its centre). */
	FVector GetAimPoint(const AActor& Target) const;

	/**
	 * Prompt 65: nothing solid (WorldStatic / WorldDynamic; pawns don't count, the shot passes through them) between this
	 * enemy's shoulder and Target's chest.
	 */
	bool HasClearShotAt(const AActor& Target) const;

	/** The dynamic body materials that carry TelegraphAmount, one per mesh slot (tests). */
	const TArray<TObjectPtr<UMaterialInstanceDynamic>>& GetBodyMaterials() const { return BodyMaterials; }

	bool IsTelegraphing() const { return bTelegraphing; }

	/** Prompt 62: the riot shield (the Shield type; idle on every other type). */
	UGSEnemyShieldComponent* GetShieldComponent() const { return ShieldComponent; }

	/**
	 * Prompt 62: the data the enemy fights with: its own, or once its riot shield has broken the broken-shield data
	 * (UGSEnemyData::ShieldBrokenData, the full Beat Cop). The melee attack and the attack range read it.
	 */
	const UGSEnemyData* GetCombatData() const;

	/** Prompt 62: the riot shield broke: speed and turning become the broken-shield data's (the shield component calls it). */
	void HandleShieldBroken();

	/** The factor this enemy rolled on its type's speed (1 +- MoveSpeedVariance). */
	float GetSpeedFactor() const { return SpeedFactor; }

	/** The round whose wave this enemy belongs to (0 = not from a wave, e.g. gs.Spawn). Set by UGSWaveDirector. */
	int32 GetWaveRound() const { return WaveRound; }
	void SetWaveRound(int32 Round) { WaveRound = Round; }

	/** Prompt 66: a flying type (UGSEnemyData::bFlying, the Drone). */
	bool IsFlying() const;

	/** Prompt 66: the static body (UGSEnemyData::StaticBodyMesh); no mesh on the walking types (tests). */
	UStaticMeshComponent* GetStaticBodyComponent() const { return StaticBodyComponent; }

	/**
	 * Prompt 66: the top of whatever is under Location (world geometry: WorldStatic / WorldDynamic; pawns don't count),
	 * traced down from FromHeight above Location's Z. False if nothing is there.
	 */
	static bool FindGroundBelow(const UWorld* World, const FVector& Location, float FromHeight, float& OutGroundZ, const AActor* Ignore = nullptr);

	// Prompt 66, tests and debug: every death blast (the Drone's) in this process, and what the last one hit.
	static int32 GetDeathBlasts();
	static int32 GetLastDeathBlastHits();

protected:
	virtual void BeginPlay() override;

	/** Enemy type definition (DA_Enemy_*). Set on the Blueprint or per placed instance. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy")
	TObjectPtr<UGSEnemyData> EnemyData;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Abilities")
	TObjectPtr<UAbilitySystemComponent> AbilitySystemComponent;

	UPROPERTY()
	TObjectPtr<UGSAttributeSet> AttributeSet;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Health")
	TObjectPtr<UGSHealthComponent> HealthComponent;

	/** Screen-space health bar; hidden until the enemy takes damage. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Health")
	TObjectPtr<UWidgetComponent> HealthBarComponent;

	/** Ranged enemies: gun mesh from EnemyData->Weapon, attached to its AttachSocket. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ranged")
	TObjectPtr<UStaticMeshComponent> WeaponMeshComponent;

	/** Thin beam shown from the muzzle while aiming (telegraph). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ranged")
	TObjectPtr<UStaticMeshComponent> AimLaserComponent;

	/** Prompt 62: the riot shield (active only when EnemyData->ShieldHealth > 0). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shield")
	TObjectPtr<UGSEnemyShieldComponent> ShieldComponent;

	/** Prompt 66: a static body (the Drone), used instead of the skeletal mesh when EnemyData->StaticBodyMesh is set. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Look")
	TObjectPtr<UStaticMeshComponent> StaticBodyComponent;

private:
	/** Prompt 66: the Drone's blast when it dies (EnemyData->DeathBlastRadius > 0). */
	void ExplodeOnDeath(AActor* Killer);
	/** Prompt 66: a flashing wind-up glow (EnemyData->TelegraphFlashRate). */
	bool IsFlashingTelegraph() const;
	void UpdateAimLaser();
	void ApplyEnemyDataVisuals();
	void InitializeStats();
	void UpdateHealthBar();
	void ApplyTelegraphVisual();

	void OnMoveSpeedChanged(const FOnAttributeChangeData& Data);

	UFUNCTION()
	void OnHealthChanged(UGSHealthComponent* InHealthComponent, float OldHealth, float NewHealth, AActor* DamageInstigator);

	UFUNCTION()
	void OnDeathStarted(AActor* DeadActor, AActor* Killer);

	UFUNCTION()
	void OnRep_Telegraphing();

	UPROPERTY(ReplicatedUsing = OnRep_Telegraphing)
	bool bTelegraphing = false;

	/** When the wind-up glow last came on (a flashing glow starts at its brightest). */
	double TelegraphStartTime = 0.0;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> BodyMaterials;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> MeshAttachmentComponents;

	/** The laser's own material, for its Intensity (follow / locked flash). */
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> AimLaserMID;

	EGSAimLaserMode AimLaserMode = EGSAimLaserMode::Off;
	TWeakObjectPtr<AActor> AimLaserTarget;
	FVector AimLaserStart = FVector::ZeroVector;
	FVector AimLaserEnd = FVector::ZeroVector;
	FVector AimLaserDrawnEnd = FVector::ZeroVector;
	double AimLaserLockTime = 0.0;

	int32 WaveRound = 0;
	float SpeedFactor = 1.f;
};
