// BanditBaller

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GSUpgradeData.h"
#include "GSRouletteSettings.generated.h"

class AGSRouletteWheel;
class UStaticMesh;

/** Prompt 88: a pocket's colour. */
UENUM(BlueprintType)
enum class EGSRouletteColor : uint8
{
	Green,
	Red,
	Black
};

/**
 * Prompt 88: the roulette plaza's bet (DA_RouletteSettings, set as RouletteSettings on BP_GSGameMode). The Strip's 40 m wheel
 * (SM_RouletteWheel, scenery since Prompt 67) becomes a game played in real time: the player starts a spin at the post in its
 * middle, a light runs round the pockets and stops on the winning one, and the pocket the player stands on then pays.
 * The pockets: PocketNumbers in their order round the wheel, the first centred on the wheel's +X, each next one 360 / N degrees
 * further in PocketDirection (yaw), between PocketInnerRadius and PocketOuterRadius.
 */
UCLASS(BlueprintType, Const)
class BANDITBALLER_API UGSRouletteSettings : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UGSRouletteSettings();

	/** The actor that runs the bet (BP_GSRouletteWheel). None = no roulette. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Wheel")
	TSubclassOf<AGSRouletteWheel> WheelClass;

	/** The map's wheel (scenery): the bet is placed on the static mesh actor showing this mesh. A map without it has no roulette. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Wheel")
	TSoftObjectPtr<UStaticMesh> WheelMesh;

	/** The pockets' numbers in their order round the wheel (European: 0, 32, 15, 19, ...). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pockets")
	TArray<int32> PocketNumbers;

	/** The red numbers (0 is green; every other number is black). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pockets")
	TArray<int32> RedNumbers;

	/** The pocket ring's inner and outer radius (cm, from the wheel's centre). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pockets", meta = (ClampMin = "0", Units = "cm"))
	float PocketInnerRadius = 800.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pockets", meta = (ClampMin = "0", Units = "cm"))
	float PocketOuterRadius = 1950.f;

	/** The first pocket's centre (degrees of yaw from the wheel's +X). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pockets")
	float FirstPocketYaw = 0.f;

	/** +1: each next pocket at a larger yaw; -1: at a smaller one (SM_RouletteWheel from Blender: -1). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pockets", meta = (ClampMin = "-1", ClampMax = "1"))
	int32 PocketDirection = -1;

	/** The player is on a pocket only with their feet at most this high above the wheel (cm). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pockets", meta = (ClampMin = "0", Units = "cm"))
	float MaxPocketHeight = 300.f;

	/** The player can start a spin within this distance of the post (cm, flat) ... */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Use", meta = (ClampMin = "0", Units = "cm"))
	float UseRadius = 250.f;

	/** ... and within this height of the wheel (cm). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Use", meta = (ClampMin = "0", Units = "cm"))
	float UseHeight = 250.f;

	/** The first spin's price (run cash). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Price", meta = (ClampMin = "1"))
	int32 StartPrice = 1000;

	/** Each spin raises the price by this share (0.2 = 20%), rounded to whole dollars. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Price", meta = (ClampMin = "0"))
	float PriceRaisePerSpin = 0.2f;

	/** Game seconds the light runs before it stops on the winning pocket (a pause stops it). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spin", meta = (ClampMin = "0.1", Units = "s"))
	float SpinDuration = 10.f;

	/** Whole laps the light runs before the last part to the winning pocket. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spin", meta = (ClampMin = "0"))
	int32 SpinLaps = 4;

	/** How the light slows: its position follows 1 - (1 - t)^SlowdownPower (1 = a steady speed, 3 = fast, then slow). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spin", meta = (ClampMin = "1"))
	float SlowdownPower = 3.f;

	/** Game seconds the winning pocket flashes after the stop. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spin", meta = (ClampMin = "0", Units = "s"))
	float FlashDuration = 4.f;

	/** Flashes a second. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spin", meta = (ClampMin = "0.1"))
	float FlashRate = 4.f;

	/** On the winning pocket itself: this many items of JackpotRarity (instead of the colour win). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Prizes", meta = (ClampMin = "0"))
	int32 JackpotItems = 5;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Prizes")
	EGSUpgradeRarity JackpotRarity = EGSUpgradeRarity::Legendary;

	/** On another pocket of the winning colour (red or black): this many items, each rolled on its own. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Prizes", meta = (ClampMin = "0"))
	int32 ColorWinItems = 3;

	/** A colour win's rarity: DA_SlotMachineSettings' bet at this index (2 = High: Epic 80 / Legendary 20, Luck included) ... */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Prizes", meta = (ClampMin = "0"))
	int32 ColorWinSlotBet = 2;

	/** ... and never below this. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Prizes")
	EGSUpgradeRarity ColorWinMinRarity = EGSUpgradeRarity::Epic;

	/** A prize item that can't be given (every item at its limit) pays the spin's price x this in run cash. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Prizes", meta = (ClampMin = "0"))
	float NoItemStakeMultiplier = 1.f;

	/** Real seconds the result pop-up shows. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Screen", meta = (ClampMin = "0", Units = "s"))
	float ResultPopupTime = 6.f;

	int32 GetPocketCount() const { return PocketNumbers.Num(); }
	/** The number on pocket Index (INDEX_NONE if out of range). */
	int32 GetPocketNumber(int32 Index) const { return PocketNumbers.IsValidIndex(Index) ? PocketNumbers[Index] : INDEX_NONE; }
	/** The pocket showing Number (INDEX_NONE if none). */
	int32 FindPocket(int32 Number) const { return PocketNumbers.IndexOfByKey(Number); }
	EGSRouletteColor GetPocketColor(int32 Index) const;
	/** "17 black", "0 green". */
	FString DescribePocket(int32 Index) const;
	/** Pocket Index's centre, in degrees of yaw from the wheel's +X. */
	float GetPocketYaw(int32 Index) const;
	/** The pocket at a yaw from the wheel's +X (always one: the ring has no gaps). */
	int32 GetPocketAtYaw(float Yaw) const;
	/** The price after one more spin at Price. */
	int32 GetRaisedPrice(int32 Price) const;

	static FString GetColorName(EGSRouletteColor Color);
};
