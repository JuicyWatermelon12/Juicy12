// BanditBaller

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GSUpgradeData.h"
#include "GSItemPool.generated.h"

class UGSItemComponent;

/**
 * Prompt 78: every item a run can win (DA_ItemPool, set as ItemPool on BP_GSGameMode). An item is a UGSUpgradeData with
 * Category Item: its name, description, icon, BaseValue (one Common), bWholeUnits, ItemLimit, bLegendaryOnly,
 * bMovementItem and its GE_Upgrade_* effect. Rarity values come from DA_UpgradePool (UGSUpgradePool::GetItemValue).
 *
 * Prompt 85: also the one place every gambling game picks its prize item (PickPrize: the slot machines, the blackjack
 * tables), with the rules for it (LegendaryOnlyChance, the run's first item from FirstItemChoices). Before Prompt 85 these
 * lived on DA_SlotMachineSettings (AGSSlotMachine::PickItem).
 */
UCLASS(BlueprintType, Const)
class BANDITBALLER_API UGSItemPool : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** The items (duplicates, empty entries and non-items are ignored). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pool")
	TArray<TObjectPtr<UGSUpgradeData>> Items;

	/** On a Legendary prize, the chance (0..1) it is a Legendary-only item (Second Wind, Trample) when one can be given. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Prizes", meta = (ClampMin = "0", ClampMax = "1"))
	float LegendaryOnlyChance = 0.25f;

	/** The first item of a run (from any gambling game) is one of FirstItemChoices (Dash or Extra Jump), each equally likely. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Prizes")
	bool bFirstItemIsMovement = true;

	/** The items the run's first item is picked from (Dash, Extra Jump). Empty = every movement item (bMovementItem). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Prizes")
	TArray<TObjectPtr<UGSUpgradeData>> FirstItemChoices;

	/** The item called Name: its asset name, its asset name without DA_Upgrade_ / DA_Item_, or its display name without spaces (case-insensitive). */
	UGSUpgradeData* FindItem(const FString& Name) const;

	/**
	 * The prize item a gambling game gives Items' owner at Rarity (null if none can be given), from Stream: every item that
	 * CanGrantItem accepts at that rarity, equally likely. On a Legendary, one time in LegendaryOnlyChance a Legendary-only
	 * item. The run's first item (Items has no grant yet) is one of FirstItemChoices, each equally likely. Pure apart from Stream.
	 */
	const UGSUpgradeData* PickPrize(FRandomStream& Stream, const UGSItemComponent& Owner, EGSUpgradeRarity Rarity, bool* bOutFirstItem = nullptr) const;
};
