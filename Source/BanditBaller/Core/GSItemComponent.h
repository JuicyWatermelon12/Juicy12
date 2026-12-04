// BanditBaller

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GSUpgradeComponent.h"
#include "GSItemComponent.generated.h"

class UGSItemPool;
class UGSUpgradeData;
class UGSUpgradePool;

/** Prompt 78: an item's total changed (0 = gone, a new run). */
DECLARE_MULTICAST_DELEGATE_TwoParams(FGSOnItemChanged, const UGSUpgradeData* /*Item*/, float /*NewTotal*/);

/**
 * Prompt 78: the items this run (on AGSPlayerState, run state: AGSGameMode::StartRun calls ResetItems). An item is a
 * UGSUpgradeData with Category Item (DA_ItemPool). GrantItem adds one grant at a rarity: its value is
 * UGSUpgradePool::GetItemValue (x1 / x1.5 / x2 / x3, whole units +1 / +1 / +2 / +3; Legendary-only items only as
 * Legendary), cut to the item's ItemLimit. The item's one GE (GE_Upgrade_*, as an upgrade's) gets the total as SetByCaller
 * values, through the same code as level-up upgrades (UGSUpgradeComponent::ApplyStackEffect). Items never come from cards.
 *
 * Authority only. TODO(co-op): not replicated.
 */
UCLASS(ClassGroup = (BanditBaller), meta = (BlueprintSpawnableComponent))
class BANDITBALLER_API UGSItemComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UGSItemComponent();

	/** Grant Item at Rarity (Source for the log). Returns the value added: 0 if refused (not an item, at its limit, a
	 * Legendary-only item at another rarity). A grant that would pass the limit gives up to it. */
	float GrantItem(const UGSUpgradeData* Item, EGSUpgradeRarity Rarity, const TCHAR* Source = TEXT("Code"));

	/** Whether GrantItem would add anything now (and why not). */
	bool CanGrantItem(const UGSUpgradeData* Item, EGSUpgradeRarity Rarity, FString* OutWhy = nullptr) const;

	/** The item's total (charges, shields, damage per hit, ...); 0 if not held. */
	float GetItemTotal(const UGSUpgradeData* Item) const;
	/** Grants of the item this run. */
	int32 GetItemGrants(const UGSUpgradeData* Item) const;
	bool IsAtLimit(const UGSUpgradeData* Item) const;
	const FGSUpgradeStack* FindItem(const UGSUpgradeData* Item) const;
	/** Every item held, in the order first granted. */
	const TArray<FGSUpgradeStack>& GetItems() const { return Items; }
	/** Prompt 79: item grants this run (every source; a used Second Wind doesn't take one back). 0 = the run's first item is next. */
	int32 GetRunGrants() const { return RunGrants; }

	/** Take back the last grant of the item whose effect is EffectClass (a used Second Wind). The item left, or null. */
	const UGSUpgradeData* RemoveStackByEffect(TSubclassOf<UGameplayEffect> EffectClass, const TCHAR* Reason = TEXT("Code"));

	/** A new run: every item's effect removed, none held. */
	void ResetItems();

	FGSOnItemChanged OnItemChanged;

private:
	const UGSUpgradePool* GetUpgradePool() const;

	UPROPERTY()
	TArray<FGSUpgradeStack> Items;

	int32 RunGrants = 0;
};
