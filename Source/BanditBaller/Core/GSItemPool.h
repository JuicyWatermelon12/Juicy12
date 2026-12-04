// BanditBaller

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GSItemPool.generated.h"

class UGSUpgradeData;

/**
 * Prompt 78: every item a run can win (DA_ItemPool, set as ItemPool on BP_GSGameMode). An item is a UGSUpgradeData with
 * Category Item: its name, description, icon, BaseValue (one Common), bWholeUnits, ItemLimit, bLegendaryOnly,
 * bMovementItem and its GE_Upgrade_* effect. Rarity values come from DA_UpgradePool (UGSUpgradePool::GetItemValue).
 * The slot machines (Prompt 79) will draw from this list.
 */
UCLASS(BlueprintType, Const)
class BANDITBALLER_API UGSItemPool : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** The items (duplicates, empty entries and non-items are ignored). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pool")
	TArray<TObjectPtr<UGSUpgradeData>> Items;

	/** The item called Name: its asset name, its asset name without DA_Upgrade_ / DA_Item_, or its display name without spaces (case-insensitive). */
	UGSUpgradeData* FindItem(const FString& Name) const;
};
