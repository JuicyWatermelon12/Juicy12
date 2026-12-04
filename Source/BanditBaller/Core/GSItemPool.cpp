// BanditBaller

#include "GSItemPool.h"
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
