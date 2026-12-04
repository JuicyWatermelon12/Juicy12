// BanditBaller

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GSRouletteSettings.h"
#include "GSUsable.h"
#include "GSRouletteWheel.generated.h"

class AGSPlayerState;
class UBoxComponent;
class UPointLightComponent;
class UStaticMeshComponent;

/** Prompt 88: where the roulette wheel's spin is. */
UENUM(BlueprintType)
enum class EGSRoulettePhase : uint8
{
	/** No spin: the post takes one. */
	Idle,
	/** The light runs round the pockets (game time; a pause stops it). */
	Spinning,
	/** The spin is over: the winning pocket flashes (a new spin can start). */
	Flashing
};

/** Prompt 88: what a spin gave. */
USTRUCT(BlueprintType)
struct FGSRouletteResult
{
	GENERATED_BODY()

	/** The winning pocket (an index round the wheel; UGSRouletteSettings::GetPocketNumber gives its number). */
	UPROPERTY(BlueprintReadOnly, Category = "Roulette")
	int32 WinningPocket = INDEX_NONE;

	/** The pocket the player stood on when it stopped (INDEX_NONE: off the pockets, too high, or dead). */
	UPROPERTY(BlueprintReadOnly, Category = "Roulette")
	int32 PlayerPocket = INDEX_NONE;

	/** On the winning pocket itself. */
	UPROPERTY(BlueprintReadOnly, Category = "Roulette")
	bool bJackpot = false;

	/** On another pocket of the winning colour. */
	UPROPERTY(BlueprintReadOnly, Category = "Roulette")
	bool bColorWin = false;

	/** The spin's price. */
	UPROPERTY(BlueprintReadOnly, Category = "Roulette")
	int32 Stake = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Roulette")
	TArray<TObjectPtr<const UGSUpgradeData>> Items;

	UPROPERTY(BlueprintReadOnly, Category = "Roulette")
	TArray<EGSUpgradeRarity> Rarities;

	/** Run cash paid for prize items that couldn't be given. */
	UPROPERTY(BlueprintReadOnly, Category = "Roulette")
	int32 Cash = 0;

	/** Why nothing was won ("off the wheel", "on 4 red", ...); empty on a win. */
	UPROPERTY(BlueprintReadOnly, Category = "Roulette")
	FString Reason;

	bool IsWin() const { return bJackpot || bColorWin; }
};

/**
 * Prompt 88: the roulette plaza's bet, on the Strip's 40 m wheel (AGSGameMode::PlaceRouletteWheel puts this actor on the map's
 * SM_RouletteWheel at StartRun; a map without it has none). A short post with a glowing button in the wheel's middle (on the
 * hub) under a tall red neon column with a ball circling its top. Within UseRadius, "[E] Spin the wheel: $1,000" starts a
 * spin (AGSPlayerController::UseRouletteWheel -> AGSGameMode::StartRouletteSpin): paid from run cash, the price raised by
 * PriceRaisePerSpin; one spin at a time. The game does not pause.
 *
 * A spin: the winning pocket is rolled on the run stream at once (every pocket equally likely, not shown); a light runs round
 * the pockets (PocketMarker + PocketLight, turned to the lit pocket), fast and slowing, for SpinDuration of game time, stops on
 * the winner and flashes. Then the pocket under the bettor pays (FinishSpin): the winner itself JackpotItems of JackpotRarity;
 * another pocket of the winning colour ColorWinItems (Epic or better); anything else nothing. Items by UGSItemPool::PickPrize.
 * Authority only. TODO(co-op): not replicated; the bettor alone is paid.
 */
UCLASS()
class BANDITBALLER_API AGSRouletteWheel : public AActor, public IGSUsable
{
	GENERATED_BODY()

public:
	AGSRouletteWheel();

	virtual void Tick(float DeltaSeconds) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	void InitWheel(const UGSRouletteSettings* InSettings);
	const UGSRouletteSettings* GetSettings() const { return Settings; }

	/** The next spin's price. */
	int32 GetPrice() const { return Price; }
	EGSRoulettePhase GetPhase() const { return Phase; }
	bool IsSpinning() const { return Phase == EGSRoulettePhase::Spinning; }
	/** Game seconds left in the running spin (0 when none runs). */
	float GetTimeLeft() const;
	/** The pocket the light is on now (INDEX_NONE before the first spin). */
	int32 GetLitPocket() const { return LitPocket; }
	/** The running spin's bettor. */
	AGSPlayerState* GetBettor() const { return Bettor.Get(); }

	/** True if Player could start a spin now (no spin running, enough run cash). */
	bool CanStartSpin(const AGSPlayerState* Player) const;

	/**
	 * Start a spin for Player: pays Price from run cash, raises it, rolls the winner on the run stream (ForcedPocket, an index
	 * round the wheel, sets it instead: gs.Roulette.Spin, tests). False if a spin runs or the cash isn't there.
	 */
	bool StartSpin(AGSPlayerState* Player, int32 ForcedPocket = INDEX_NONE);

	/** The pocket at Location (an index round the wheel): on the ring and at most MaxPocketHeight above the wheel; else INDEX_NONE. */
	int32 GetPocketAt(const FVector& Location) const;
	/** The pocket under Pawn's feet (INDEX_NONE if none). */
	int32 GetPocketUnder(const APawn* Pawn) const;
	/** Pocket Index's middle on the wheel (world; RadiusAlpha 0 = the inner edge, 1 = the outer edge). */
	FVector GetPocketLocation(int32 Index, float RadiusAlpha = 0.5f) const;

	/** The last finished spin's result, and how many spins have finished (the HUD shows a new result when it rises). */
	const FGSRouletteResult& GetLastResult() const { return LastResult; }
	int32 GetSpinsFinished() const { return SpinsFinished; }
	/** The running spin's winning pocket (tests and gs.Roulette.Show only; INDEX_NONE when none runs). */
	int32 GetWinningPocketForDebug() const { return IsSpinning() ? WinningPocket : INDEX_NONE; }

	/** "Roulette wheel at (0, 0)". */
	FString Describe() const;

	// --- IGSUsable ---
	virtual bool IsInUseRange(const APawn* Pawn) const override;
	virtual bool UseBy(AGSPlayerController* Controller) override;

	static TArray<AGSRouletteWheel*> GetAll(const UWorld* World);
	/** The run's wheel (the first; null if none). */
	static AGSRouletteWheel* Get(const UWorld* World);

protected:
	UPROPERTY(VisibleAnywhere, Category = "Roulette")
	TObjectPtr<USceneComponent> Root;

	/** The post with its glowing button (SM_RoulettePost), on the wheel's hub. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Roulette")
	TObjectPtr<UStaticMeshComponent> PostMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Roulette")
	TObjectPtr<UBoxComponent> Blocker;

	/** The tall red neon column (SM_SlotBeacon with MI_Roulette_Neon). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Roulette")
	TObjectPtr<UStaticMeshComponent> BeaconMesh;

	/** Turns at BallTurnSpeed at the column's top; the ball circles with it. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Roulette")
	TObjectPtr<USceneComponent> BallPivot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Roulette")
	TObjectPtr<UStaticMeshComponent> BallMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Roulette")
	TObjectPtr<UPointLightComponent> Glow;

	/** Turned to the lit pocket (its yaw); the marker and the light hang under it. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Roulette")
	TObjectPtr<USceneComponent> LightPivot;

	/** The bright frame round the lit pocket (SM_RoulettePocketLight, modelled on the pocket at the wheel's +X). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Roulette")
	TObjectPtr<UStaticMeshComponent> PocketMarker;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Roulette")
	TObjectPtr<UPointLightComponent> PocketLight;

	/** Degrees a second the ball circles the column's top. */
	UPROPERTY(EditDefaultsOnly, Category = "Roulette")
	float BallTurnSpeed = 120.f;

	/** The pocket light's brightness while it runs and while it flashes on. */
	UPROPERTY(EditDefaultsOnly, Category = "Roulette")
	float PocketLightIntensity = 40000.f;

private:
	void FinishSpin();
	void SetLitPocket(int32 Index);
	void SetLightShown(bool bShown);

	UPROPERTY(Transient)
	TObjectPtr<const UGSRouletteSettings> Settings;

	int32 Price = 0;
	EGSRoulettePhase Phase = EGSRoulettePhase::Idle;
	TWeakObjectPtr<AGSPlayerState> Bettor;
	int32 Stake = 0;
	int32 WinningPocket = INDEX_NONE;
	int32 LitPocket = INDEX_NONE;
	/** Game seconds since the spin started, or since the flashing started. */
	float Elapsed = 0.f;
	/** Where the light started and how many pockets it runs in all. */
	int32 StartPocket = 0;
	int32 TotalSteps = 0;
	FGSRouletteResult LastResult;
	int32 SpinsFinished = 0;
};
