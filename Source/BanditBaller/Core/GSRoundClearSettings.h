// BanditBaller

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GSRoundClearSettings.generated.h"

/**
 * Round-clear payout (DA_RoundClearSettings, set as RoundClearSettings on BP_GSGameMode), paid by AGSGameMode when a
 * round's Combat ends (RoundClear) into the profile.
 * - Every round pays the same amounts: nothing here grows with the round number (flat economy).
 * - No-damage bonus: nobody lost health this round.
 * - Fast-clear bonus (Prompt 61h): the round was cleared within DA_RoundSettings RoundTimeLimit (45 s) of its start.
 */
UCLASS(BlueprintType, Const)
class BANDITBALLER_API UGSRoundClearSettings : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Paid for every cleared round. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bonus", meta = (ClampMin = "0"))
	int32 BaseBonus = 20;

	/** Paid when no damage was taken this round (health actually lost; blocked hits don't count). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bonus", meta = (ClampMin = "0"))
	int32 NoDamageBonus = 15;

	/** Paid when Combat was cleared within the fast-clear time. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bonus", meta = (ClampMin = "0"))
	int32 FastClearBonus = 15;

};
