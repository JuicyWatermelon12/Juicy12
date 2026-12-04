// BanditBaller

#include "GSUpgradePool.h"
#include "GameplayEffect.h"

UGSUpgradePool::UGSUpgradePool()
{
	StatBoostRarityWeights.Add(EGSUpgradeRarity::Common, 100.f);
	StatBoostRarityWeights.Add(EGSUpgradeRarity::Rare, 20.f);
	StatBoostRarityWeights.Add(EGSUpgradeRarity::Epic, 6.f);
	StatBoostRarityWeights.Add(EGSUpgradeRarity::Legendary, 1.f);
	WeaponRarityWeights = StatBoostRarityWeights;

	AbilityRarityWeights.Add(EGSUpgradeRarity::Common, 100.f);
	AbilityRarityWeights.Add(EGSUpgradeRarity::Rare, 10.f);
	AbilityRarityWeights.Add(EGSUpgradeRarity::Epic, 3.f);
	AbilityRarityWeights.Add(EGSUpgradeRarity::Legendary, 0.5f);

	RarityValueMultipliers.Add(EGSUpgradeRarity::Common, 1.f);
	RarityValueMultipliers.Add(EGSUpgradeRarity::Rare, 1.5f);
	RarityValueMultipliers.Add(EGSUpgradeRarity::Epic, 2.f);
	RarityValueMultipliers.Add(EGSUpgradeRarity::Legendary, 3.f);

	WholeUnitValues.Add(EGSUpgradeRarity::Common, 1.f);
	WholeUnitValues.Add(EGSUpgradeRarity::Epic, 2.f);
	WholeUnitValues.Add(EGSUpgradeRarity::Legendary, 3.f);
}

const TMap<EGSUpgradeRarity, float>& UGSUpgradePool::GetRarityWeights(EGSUpgradeCategory Category) const
{
	switch (Category)
	{
	case EGSUpgradeCategory::Ability: return AbilityRarityWeights;
	case EGSUpgradeCategory::Weapon: return WeaponRarityWeights;
	default: return StatBoostRarityWeights;
	}
}

float UGSUpgradePool::GetRarityWeight(EGSUpgradeCategory Category, EGSUpgradeRarity Rarity) const
{
	const float* Weight = GetRarityWeights(Category).Find(Rarity);
	return Weight ? FMath::Max(*Weight, 0.f) : 0.f;
}

EGSUpgradeRarity UGSUpgradePool::ResolveRarity(const UGSUpgradeData* Upgrade, EGSUpgradeRarity Rarity) const
{
	return HasRarity(Upgrade, Rarity) ? Rarity : EGSUpgradeRarity::Common;
}

EGSUpgradeRarity UGSUpgradePool::RollRarity(FRandomStream& Stream, EGSUpgradeCategory Category, float Luck) const
{
	// Prompt 74: Luck multiplies every weight above Common.
	auto LuckyWeight = [this, Category, Luck](EGSUpgradeRarity Rarity)
	{
		const float Weight = GetRarityWeight(Category, Rarity);
		return Rarity == EGSUpgradeRarity::Common ? Weight : Weight * (1.f + FMath::Max(Luck, 0.f));
	};
	const TArray<EGSUpgradeRarity> Rarities = GetAllRarities();
	float Total = 0.f;
	for (const EGSUpgradeRarity Rarity : Rarities)
	{
		Total += LuckyWeight(Rarity);
	}
	if (Total <= 0.f)
	{
		return EGSUpgradeRarity::Common;
	}
	const float Roll = Stream.FRandRange(0.f, Total);
	float Cumulative = 0.f;
	EGSUpgradeRarity Last = EGSUpgradeRarity::Common;
	for (const EGSUpgradeRarity Rarity : Rarities)
	{
		const float Weight = LuckyWeight(Rarity);
		if (Weight <= 0.f)
		{
			continue;
		}
		Last = Rarity;
		Cumulative += Weight;
		if (Roll < Cumulative)
		{
			return Rarity;
		}
	}
	return Last;
}

TArray<EGSUpgradeCategory> UGSUpgradePool::GetAllCategories()
{
	TArray<EGSUpgradeCategory> Result;
	const UEnum* Enum = StaticEnum<EGSUpgradeCategory>();
	for (int32 Index = 0; Index < Enum->NumEnums() - 1; ++Index) // last entry is the generated _MAX
	{
		Result.Add(static_cast<EGSUpgradeCategory>(Enum->GetValueByIndex(Index)));
	}
	return Result;
}

float UGSUpgradePool::GetRarityValueMultiplier(EGSUpgradeRarity Rarity) const
{
	const float* Multiplier = RarityValueMultipliers.Find(Rarity);
	return Multiplier ? FMath::Max(*Multiplier, 0.f) : 0.f;
}

bool UGSUpgradePool::HasRarity(const UGSUpgradeData* Upgrade, EGSUpgradeRarity Rarity) const
{
	if (!Upgrade)
	{
		return false;
	}
	if (Upgrade->bLegendaryAbility)
	{
		return true; // no rarities: any pick is one charge
	}
	return Upgrade->bWholeUnits ? WholeUnitValues.Contains(Rarity) : RarityValueMultipliers.Contains(Rarity);
}

float UGSUpgradePool::GetPickValue(const UGSUpgradeData* Upgrade, EGSUpgradeRarity Rarity, int32 PicksBefore) const
{
	if (!HasRarity(Upgrade, Rarity))
	{
		return 0.f;
	}
	if (Upgrade->bLegendaryAbility)
	{
		return Upgrade->BaseValue;
	}
	if (Upgrade->bWholeUnits)
	{
		return Upgrade->BaseValue * FMath::Max(WholeUnitValues.FindChecked(Rarity), 0.f);
	}
	const float Multiplier = GetRarityValueMultiplier(Rarity);
	if (Upgrade->Category == EGSUpgradeCategory::Weapon && PicksBefore < FMath::Max(Upgrade->WeaponGivingPicks, 1))
	{
		return Upgrade->BaseValue * FMath::Max(Multiplier - 1.f, 0.f); // this pick gives the weapon (or a gun of it)
	}
	return Upgrade->BaseValue * Multiplier;
}

TArray<EGSUpgradeRarity> UGSUpgradePool::GetAllRarities()
{
	TArray<EGSUpgradeRarity> Result;
	const UEnum* Enum = StaticEnum<EGSUpgradeRarity>();
	for (int32 Index = 0; Index < Enum->NumEnums() - 1; ++Index) // last entry is the generated _MAX
	{
		Result.Add(static_cast<EGSUpgradeRarity>(Enum->GetValueByIndex(Index)));
	}
	return Result;
}

namespace
{
	/** One of Candidates by Weight (AppearanceWeight after the falling chance; nullptr if none has a weight above 0). */
	UGSUpgradeData* PickByWeight(FRandomStream& Stream, const TArray<UGSUpgradeData*>& Candidates, TFunctionRef<float(const UGSUpgradeData*)> Weight)
	{
		float Total = 0.f;
		for (const UGSUpgradeData* Upgrade : Candidates)
		{
			Total += FMath::Max(Weight(Upgrade), 0.f);
		}
		if (Total <= 0.f)
		{
			return nullptr;
		}
		const float Roll = Stream.FRandRange(0.f, Total);
		float Cumulative = 0.f;
		UGSUpgradeData* Last = nullptr;
		for (UGSUpgradeData* Upgrade : Candidates)
		{
			const float UpgradeWeight = FMath::Max(Weight(Upgrade), 0.f);
			if (UpgradeWeight <= 0.f)
			{
				continue;
			}
			Last = Upgrade;
			Cumulative += UpgradeWeight;
			if (Roll < Cumulative)
			{
				return Upgrade;
			}
		}
		return Last;
	}
}

int32 UGSUpgradePool::CountOwnedWeapons(TFunctionRef<int32(const UGSUpgradeData*)> GetStacks) const
{
	TSet<const UGSUpgradeData*> Owned;
	for (const UGSUpgradeData* Upgrade : Upgrades)
	{
		if (Upgrade && Upgrade->Category == EGSUpgradeCategory::Weapon && GetStacks(Upgrade) > 0)
		{
			Owned.Add(Upgrade);
		}
	}
	return Owned.Num();
}

bool UGSUpgradePool::CanOfferWeapon(const UGSUpgradeData* Weapon, TFunctionRef<int32(const UGSUpgradeData*)> GetStacks) const
{
	return GetStacks(Weapon) > 0 || CountOwnedWeapons(GetStacks) < MaxWeapons;
}

void UGSUpgradePool::GatherCandidates(TFunctionRef<int32(const UGSUpgradeData*)> GetStacks, const TSet<const UGSUpgradeData*>* Excluded,
	TArray<UGSUpgradeData*>& OutLegendary, TArray<UGSUpgradeData*>& OutNormal) const
{
	// A weapon the player doesn't own is left out once they hold MaxWeapons weapons; banished upgrades (Excluded) too.
	const bool bWeaponSlotFree = CountOwnedWeapons(GetStacks) < MaxWeapons;
	for (UGSUpgradeData* Upgrade : Upgrades)
	{
		if (!Upgrade || !Upgrade->Effect || OutLegendary.Contains(Upgrade) || OutNormal.Contains(Upgrade))
		{
			continue;
		}
		if (Excluded && Excluded->Contains(Upgrade))
		{
			continue;
		}
		if (Upgrade->Category == EGSUpgradeCategory::Weapon && GetStacks(Upgrade) <= 0 && !bWeaponSlotFree)
		{
			continue;
		}
		(Upgrade->bLegendaryAbility ? OutLegendary : OutNormal).Add(Upgrade);
	}
}

float UGSUpgradePool::GetLegendaryAbilityChance(float Luck) const
{
	return FMath::Clamp(LegendaryAbilityChance * (1.f + FMath::Max(Luck, 0.f)), 0.f, 1.f);
}

bool UGSUpgradePool::RollOneCard(FRandomStream& Stream, TFunctionRef<int32(const UGSUpgradeData*)> GetStacks, float Luck,
	TArray<UGSUpgradeData*>& Legendary, TArray<UGSUpgradeData*>& Normal, FGSUpgradeChoice& OutCard) const
{
	// Prompt 74: the falling chance (each pick of an upgrade lowers its weight).
	auto Weight = [&GetStacks](const UGSUpgradeData* U) { return U->GetAppearanceWeight(GetStacks(U)); };

	// 1. A Legendary ability (no rarity roll: it always comes as itself). Luck raises the chance (Prompt 74).
	const float Chance = GetLegendaryAbilityChance(Luck);
	const bool bLegendaryCard = Chance > 0.f && Stream.FRand() < Chance;
	UGSUpgradeData* Upgrade = bLegendaryCard ? PickByWeight(Stream, Legendary, Weight) : nullptr;
	EGSUpgradeRarity Rarity = EGSUpgradeRarity::Legendary;

	// 2. Otherwise a stat boost, ability or weapon by weight, then its rarity from its category's weights (x Luck).
	if (!Upgrade)
	{
		Upgrade = PickByWeight(Stream, Normal, Weight);
		if (Upgrade)
		{
			Rarity = ResolveRarity(Upgrade, RollRarity(Stream, Upgrade->Category, Luck)); // whole units: Rare -> Common
		}
	}
	// Nothing but Legendary abilities left: one of those.
	if (!Upgrade)
	{
		Upgrade = PickByWeight(Stream, Legendary, Weight);
		Rarity = EGSUpgradeRarity::Legendary;
	}
	if (!Upgrade)
	{
		return false;
	}
	OutCard = FGSUpgradeChoice{ Upgrade, Rarity };
	Legendary.Remove(Upgrade);
	Normal.Remove(Upgrade);
	return true;
}

int32 UGSUpgradePool::CountOfferable(TFunctionRef<int32(const UGSUpgradeData*)> GetStacks, const TSet<const UGSUpgradeData*>* Excluded) const
{
	TArray<UGSUpgradeData*> Legendary;
	TArray<UGSUpgradeData*> Normal;
	GatherCandidates(GetStacks, Excluded, Legendary, Normal);
	int32 Count = 0;
	for (const UGSUpgradeData* Upgrade : Legendary)
	{
		Count += Upgrade->AppearanceWeight > 0.f ? 1 : 0;
	}
	for (const UGSUpgradeData* Upgrade : Normal)
	{
		Count += Upgrade->AppearanceWeight > 0.f ? 1 : 0;
	}
	return Count;
}

bool UGSUpgradePool::RollCard(FRandomStream& Stream, TFunctionRef<int32(const UGSUpgradeData*)> GetStacks, const TSet<const UGSUpgradeData*>& Excluded,
	bool bWeaponOnly, FGSUpgradeChoice& OutCard, float Luck) const
{
	TArray<UGSUpgradeData*> Legendary;
	TArray<UGSUpgradeData*> Normal;
	GatherCandidates(GetStacks, &Excluded, Legendary, Normal);
	if (bWeaponOnly)
	{
		const TArray<UGSUpgradeData*> Weapons = Normal.FilterByPredicate([](const UGSUpgradeData* U) { return U->Category == EGSUpgradeCategory::Weapon; });
		if (UGSUpgradeData* Weapon = PickByWeight(Stream, Weapons, [&GetStacks](const UGSUpgradeData* U) { return U->GetAppearanceWeight(GetStacks(U)); }))
		{
			OutCard = FGSUpgradeChoice{ Weapon, ResolveRarity(Weapon, RollRarity(Stream, Weapon->Category, Luck)) };
			return true;
		}
	}
	return RollOneCard(Stream, GetStacks, Luck, Legendary, Normal, OutCard);
}

TArray<FGSUpgradeChoice> UGSUpgradePool::RollOffer(FRandomStream& Stream, TFunctionRef<int32(const UGSUpgradeData*)> GetStacks, bool bWeaponCard,
	const TSet<const UGSUpgradeData*>* Excluded, float Luck) const
{
	// Everything that could be offered right now, split into Legendary abilities and the rest.
	TArray<UGSUpgradeData*> Legendary;
	TArray<UGSUpgradeData*> Normal;
	GatherCandidates(GetStacks, Excluded, Legendary, Normal);

	// The first offer of a run: one weapon card first, put in at a random position at the end.
	FGSUpgradeChoice WeaponCard;
	if (bWeaponCard && ChoicesPerOffer > 0)
	{
		const TArray<UGSUpgradeData*> Weapons = Normal.FilterByPredicate([](const UGSUpgradeData* U) { return U->Category == EGSUpgradeCategory::Weapon; });
		if (UGSUpgradeData* Weapon = PickByWeight(Stream, Weapons, [&GetStacks](const UGSUpgradeData* U) { return U->GetAppearanceWeight(GetStacks(U)); }))
		{
			WeaponCard = FGSUpgradeChoice{ Weapon, ResolveRarity(Weapon, RollRarity(Stream, Weapon->Category, Luck)) };
			Normal.Remove(Weapon);
		}
	}
	const int32 OtherCards = ChoicesPerOffer - (WeaponCard.Upgrade ? 1 : 0);

	TArray<FGSUpgradeChoice> Offer;
	while (Offer.Num() < OtherCards)
	{
		FGSUpgradeChoice Card;
		if (!RollOneCard(Stream, GetStacks, Luck, Legendary, Normal, Card))
		{
			break; // fewer upgrades available than choices
		}
		Offer.Add(Card);
	}
	if (WeaponCard.Upgrade)
	{
		Offer.Insert(WeaponCard, Stream.RandRange(0, Offer.Num()));
	}
	return Offer;
}
