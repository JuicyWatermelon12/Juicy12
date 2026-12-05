// BanditBaller

#include "GSItemPool.h"
#include "GSItemComponent.h"
#include "GSUpgradeData.h"

UGSUpgradeData* UGSItemPool::FindItem(const FString& Name) const
{
	for (UGSUpgradeData* Item : Items)
	{
		if (!Item || !Item->IsItem())
		{
			continue;
		}
		FString Short = Item->GetName();
		Short.RemoveFromStart(TEXT("DA_Upgrade_"));
		Short.RemoveFromStart(TEXT("DA_Item_"));
		const FString Display = Item->DisplayName.ToString().Replace(TEXT(" "), TEXT(""));
		if (Name.Equals(Item->GetName(), ESearchCase::IgnoreCase) || Name.Equals(Short, ESearchCase::IgnoreCase) || Name.Equals(Display, ESearchCase::IgnoreCase))
		{
			return Item;
		}
	}
	return nullptr;
}

const UGSUpgradeData* UGSItemPool::PickPrize(FRandomStream& Stream, const UGSItemComponent& Owner, EGSUpgradeRarity Rarity, bool* bOutFirstItem) const
{
	// Prompt 85: moved here unchanged from AGSSlotMachine::PickItem (Prompt 79), so every gambling game picks alike and the
	// slot machines draw the same numbers from the run stream as before.
	if (bOutFirstItem)
	{
		*bOutFirstItem = false;
	}
	TArray<const UGSUpgradeData*> Normal;
	TArray<const UGSUpgradeData*> LegendaryOnly;
	TArray<const UGSUpgradeData*> Movement;
	for (const UGSUpgradeData* Item : Items)
	{
		if (!Item || !Item->IsItem() || Normal.Contains(Item) || LegendaryOnly.Contains(Item) || !Owner.CanGrantItem(Item, Rarity))
		{
			continue; // at its limit, or a Legendary-only item at another rarity
		}
		(Item->bLegendaryOnly ? LegendaryOnly : Normal).Add(Item);
		// Prompt 80: the first item's choices are listed (Dash, Extra Jump; Wall Kick is a movement item but not one of them).
		if (FirstItemChoices.IsEmpty() ? Item->bMovementItem : FirstItemChoices.Contains(Item))
		{
			Movement.Add(Item);
		}
	}

	// The run's first item is Dash or Extra Jump (FirstItemChoices), each equally likely, at the rarity rolled.
	if (bFirstItemIsMovement && Owner.GetRunGrants() == 0 && Movement.Num() > 0)
	{
		if (bOutFirstItem)
		{
			*bOutFirstItem = true;
		}
		return Movement[Stream.RandRange(0, Movement.Num() - 1)];
	}

	// A Legendary is a Legendary-only item one time in four (LegendaryOnlyChance), when one can be given.
	const bool bLegendaryOnly = Rarity == EGSUpgradeRarity::Legendary && LegendaryOnly.Num() > 0
		&& (Normal.IsEmpty() || Stream.FRand() < LegendaryOnlyChance);
	const TArray<const UGSUpgradeData*>& From = bLegendaryOnly ? LegendaryOnly : Normal;
	return From.Num() > 0 ? From[Stream.RandRange(0, From.Num() - 1)] : nullptr;
}
