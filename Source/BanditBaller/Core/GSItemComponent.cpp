// BanditBaller

#include "GSItemComponent.h"
#include "GSRunStats.h"
#include "GameFramework/GameStateBase.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "BanditBaller.h"
#include "GameplayEffect.h"
#include "GSGameMode.h"
#include "GSUpgradeData.h"
#include "GSUpgradePool.h"

UGSItemComponent::UGSItemComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

const UGSUpgradePool* UGSItemComponent::GetUpgradePool() const
{
	const UWorld* World = GetWorld();
	const AGSGameMode* GameMode = World ? World->GetAuthGameMode<AGSGameMode>() : nullptr;
	const UGSUpgradePool* Pool = GameMode ? GameMode->GetUpgradePool() : nullptr;
	return Pool ? Pool : GetDefault<UGSUpgradePool>(); // the rarity multipliers are the cards' (Prompt 78)
}

const FGSUpgradeStack* UGSItemComponent::FindItem(const UGSUpgradeData* Item) const
{
	return Items.FindByPredicate([Item](const FGSUpgradeStack& S) { return S.Upgrade == Item; });
}

float UGSItemComponent::GetItemTotal(const UGSUpgradeData* Item) const
{
	const FGSUpgradeStack* Entry = FindItem(Item);
	return Entry ? Entry->TotalValue : 0.f;
}

int32 UGSItemComponent::GetItemGrants(const UGSUpgradeData* Item) const
{
	const FGSUpgradeStack* Entry = FindItem(Item);
	return Entry ? Entry->Stacks : 0;
}

bool UGSItemComponent::IsAtLimit(const UGSUpgradeData* Item) const
{
	return Item && Item->ItemLimit > 0.f && GetItemTotal(Item) >= Item->ItemLimit - KINDA_SMALL_NUMBER;
}

bool UGSItemComponent::CanGrantItem(const UGSUpgradeData* Item, EGSUpgradeRarity Rarity, FString* OutWhy) const
{
	auto Fail = [OutWhy](const FString& Why) { if (OutWhy) { *OutWhy = Why; } return false; };
	if (!Item || !Item->IsItem())
	{
		return Fail(FString::Printf(TEXT("%s is not an item"), *GetNameSafe(Item)));
	}
	if (!Item->Effect)
	{
		return Fail(FString::Printf(TEXT("%s has no Effect"), *Item->GetName()));
	}
	if (Item->bLegendaryOnly && Rarity != EGSUpgradeRarity::Legendary)
	{
		return Fail(FString::Printf(TEXT("%s comes only as Legendary"), *Item->GetName()));
	}
	if (IsAtLimit(Item))
	{
		return Fail(FString::Printf(TEXT("%s is at its limit (%s)"), *Item->GetName(), *Item->FormatValue(Item->ItemLimit)));
	}
	if (GetUpgradePool()->GetItemValue(Item, Rarity) <= 0.f)
	{
		return Fail(FString::Printf(TEXT("%s has no %s value"), *Item->GetName(), *UGSUpgradeData::GetRarityName(Rarity)));
	}
	return true;
}

float UGSItemComponent::GrantItem(const UGSUpgradeData* Item, EGSUpgradeRarity Rarity, const TCHAR* Source)
{
	AActor* Owner = GetOwner();
	if (!Owner || !Owner->HasAuthority())
	{
		return 0.f;
	}
	FString Why;
	if (!CanGrantItem(Item, Rarity, &Why))
	{
		UE_LOG(LogBanditBaller, Warning, TEXT("[item] %s: %s %s not granted: %s."), *GetNameSafe(Owner), *GetNameSafe(Item), *UGSUpgradeData::GetRarityName(Rarity), *Why);
		return 0.f;
	}
	UAbilitySystemComponent* ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Owner);
	if (!ASC)
	{
		return 0.f;
	}

	float Value = GetUpgradePool()->GetItemValue(Item, Rarity);
	const float Before = GetItemTotal(Item);
	if (Item->ItemLimit > 0.f)
	{
		Value = FMath::Min(Value, Item->ItemLimit - Before); // up to the limit
	}

	const int32 EntryIndex = Items.IndexOfByPredicate([Item](const FGSUpgradeStack& S) { return S.Upgrade == Item; });
	FGSUpgradeStack NewEntry;
	FGSUpgradeStack& Entry = EntryIndex != INDEX_NONE ? Items[EntryIndex] : NewEntry;
	Entry.Upgrade = Item;
	Entry.Picks.Add(FGSUpgradePick{ Rarity, Value });
	Entry.Stacks += 1;
	Entry.TotalValue = UGSUpgradeComponent::CombinePicks(Item, Entry.Picks);
	if (!UGSUpgradeComponent::ApplyStackEffect(ASC, Entry))
	{
		Entry.Picks.Pop();
		Entry.Stacks -= 1;
		Entry.TotalValue = UGSUpgradeComponent::CombinePicks(Item, Entry.Picks);
		UE_LOG(LogBanditBaller, Warning, TEXT("[item] %s: applying %s failed."), *GetNameSafe(Owner), *GetNameSafe(Item->Effect));
		return 0.f;
	}
	if (EntryIndex == INDEX_NONE)
	{
		Items.Add(MoveTemp(NewEntry));
	}
	++RunGrants;
	const FGSUpgradeStack& Added = EntryIndex != INDEX_NONE ? Items[EntryIndex] : Items.Last();
	UE_LOG(LogBanditBaller, Log, TEXT("[item] %s: %s x%d (%s, %s %s, total %s%s)"), *GetNameSafe(Owner), *Item->GetName(), Added.Stacks, Source,
		*UGSUpgradeData::GetRarityName(Rarity), *Item->FormatValue(Value), *Item->FormatValue(Added.TotalValue),
		Item->ItemLimit > 0.f ? *FString::Printf(TEXT(" of %s"), *Item->FormatValue(Item->ItemLimit)) : TEXT(""));
	OnItemChanged.Broadcast(Item, Added.TotalValue);
	// Prompt 89: the run log's items won, by game.
	const AGameStateBase* GameState = GetWorld() ? GetWorld()->GetGameState() : nullptr;
	if (UGSRunStats* Stats = GameState ? GameState->FindComponentByClass<UGSRunStats>() : nullptr)
	{
		const FString From = FCString::Strcmp(Source, TEXT("SlotMachine")) == 0 ? FString(TEXT("slot machine"))
			: FCString::Strcmp(Source, TEXT("Debug")) == 0 ? FString(TEXT("debug grant")) : FString(Source).ToLower();
		const FString Name = Item->DisplayName.IsEmpty() ? Item->GetName() : Item->DisplayName.ToString();
		Stats->RecordItemWon(Name, UGSUpgradeData::GetRarityName(Rarity), From);
	}
	return Value;
}

const UGSUpgradeData* UGSItemComponent::RemoveStackByEffect(TSubclassOf<UGameplayEffect> EffectClass, const TCHAR* Reason)
{
	AActor* Owner = GetOwner();
	if (!EffectClass || !Owner || !Owner->HasAuthority())
	{
		return nullptr;
	}
	const int32 Index = Items.IndexOfByPredicate([EffectClass](const FGSUpgradeStack& S)
	{
		return S.Upgrade && S.Upgrade->Effect && S.Upgrade->Effect->IsChildOf(EffectClass) && S.Stacks > 0;
	});
	if (Index == INDEX_NONE)
	{
		return nullptr;
	}
	FGSUpgradeStack& Entry = Items[Index];
	const UGSUpgradeData* Item = Entry.Upgrade;
	if (Entry.Picks.Num() > 0)
	{
		Entry.Picks.Pop();
	}
	Entry.TotalValue = UGSUpgradeComponent::CombinePicks(Item, Entry.Picks);
	const int32 Left = --Entry.Stacks;
	const float Total = Entry.TotalValue;
	UAbilitySystemComponent* ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Owner);
	if (Left <= 0)
	{
		if (ASC)
		{
			ASC->RemoveActiveGameplayEffect(Entry.EffectHandle);
		}
		Items.RemoveAt(Index);
	}
	else if (ASC)
	{
		UGSUpgradeComponent::ApplyStackEffect(ASC, Entry); // the same effect, one grant less
	}
	UE_LOG(LogBanditBaller, Log, TEXT("[item] %s: %s used up (%s), %d left"), *GetNameSafe(Owner), *GetNameSafe(Item), Reason, Left);
	OnItemChanged.Broadcast(Item, Left > 0 ? Total : 0.f);
	return Item;
}

void UGSItemComponent::ResetItems()
{
	AActor* Owner = GetOwner();
	if (!Owner || !Owner->HasAuthority())
	{
		return;
	}
	if (UAbilitySystemComponent* ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Owner))
	{
		for (const FGSUpgradeStack& Entry : Items)
		{
			ASC->RemoveActiveGameplayEffect(Entry.EffectHandle);
		}
	}
	const TArray<FGSUpgradeStack> Removed = MoveTemp(Items);
	Items.Reset();
	RunGrants = 0;
	if (Removed.Num() > 0)
	{
		UE_LOG(LogBanditBaller, Log, TEXT("[item] %s: reset, removed %d item(s)."), *GetNameSafe(Owner), Removed.Num());
	}
	for (const FGSUpgradeStack& Entry : Removed)
	{
		OnItemChanged.Broadcast(Entry.Upgrade, 0.f);
	}
}
