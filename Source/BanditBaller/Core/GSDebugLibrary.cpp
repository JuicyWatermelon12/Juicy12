// BanditBaller

#include "GSDebugLibrary.h"
#include "AbilitySystemComponent.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "BanditBaller.h"
#include "Containers/Ticker.h"
#include "HAL/IConsoleManager.h"
#include "Components/CapsuleComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameplayEffect.h"
#include "GSAttributeSet.h"
#include "GSCharacter.h"
#include "GSComboComponent.h"
#include "GSCrowdSettings.h"
#include "GSCrowdSubsystem.h"
#include "GSEnemyCharacter.h"
#include "GSEnemyData.h"
#include "GSCombatSettings.h"
#include "GSCriticalHit.h"
#include "GSGameMode.h"
#include "GSFloatingGun.h"
#include "GSFloatingGunComponent.h"
#include "GSRazorCardsComponent.h"
#include "GSRazorCardsSettings.h"
#include "GSBarbedWireComponent.h"
#include "GSBarbedWireSettings.h"
#include "GSDynamiteComponent.h"
#include "GSDynamiteSettings.h"
#include "GSLuckyCoinComponent.h"
#include "GSLuckyCoinSettings.h"
#include "GSMolotovComponent.h"
#include "GSMolotovSettings.h"
#include "GSTomahawkComponent.h"
#include "GSTomahawkSettings.h"
#include "GSSecondWindComponent.h"
#include "GSShieldComponent.h"
#include "GSSlotMachine.h"
#include "GSBlackjackTable.h"
#include "GSBookie.h"
#include "GSBookieBetComponent.h"
#include "GSPoker.h"
#include "GSPokerCard.h"
#include "GSPokerHandComponent.h"
#include "GSPokerHandIn.h"
#include "GSPokerSettings.h"
#include "GSRouletteSettings.h"
#include "GSRouletteWheel.h"
#include "GSGameplayAbility_Dash.h"
#include "GSGameplayAbility_Slide.h"
#include "GSGameplayTags.h"
#include "GSMovementAbilitySettings.h"
#include "GSGameState.h"
#include "GSHealthComponent.h"
#include "GSHubGameMode.h"
#include "GSPlayerController.h"
#include "GSPlayerState.h"
#include "GSItemComponent.h"
#include "GSItemPool.h"
#include "GSProfileSubsystem.h"
#include "GSProgressionComponent.h"
#include "GSRunRandom.h"
#include "GSSpawnLocationFinder.h"
#include "GSUpgradeComponent.h"
#include "GSUpgradeData.h"
#include "GSUpgradePool.h"
#include "GSWeaponComponent.h"
#include "GSWeaponData.h"
#include "GSRunStats.h"
#include "GSRunLog.h"
#include "GSAutoPlay.h"
#include "GSWaveDirector.h"
#include "GSXPCurve.h"
#include "NavigationSystem.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/Skeleton.h"
#include "GSMeshAttachment.h"

namespace GSDebug
{
	/** "DA_Enemy_BeatCop" -> "beatcop"; also strips DA_Weapon_ / DA_. */
	FString NormalizeAssetName(FString Name)
	{
		Name = Name.TrimStartAndEnd().ToLower();
		for (const TCHAR* Prefix : { TEXT("da_enemy_"), TEXT("da_weapon_"), TEXT("da_upgrade_"), TEXT("da_") })
		{
			if (Name.StartsWith(Prefix))
			{
				Name.RightChopInline(FCString::Strlen(Prefix));
				break;
			}
		}
		return Name;
	}

	TArray<FAssetData> GetAssetsOfClass(const UClass* Class)
	{
		TArray<FAssetData> Assets;
		IAssetRegistry::GetChecked().GetAssetsByClass(Class->GetClassPathName(), Assets, /*bSearchSubClasses*/ true);
		return Assets;
	}

	UObject* FindAssetByName(const UClass* Class, const FString& Name)
	{
		const FString Wanted = NormalizeAssetName(Name);
		for (const FAssetData& Asset : GetAssetsOfClass(Class))
		{
			if (NormalizeAssetName(Asset.AssetName.ToString()) == Wanted)
			{
				return Asset.GetAsset();
			}
		}
		return nullptr;
	}

	TArray<FString> GetAssetNames(const UClass* Class)
	{
		TArray<FString> Names;
		for (const FAssetData& Asset : GetAssetsOfClass(Class))
		{
			Names.Add(Asset.AssetName.ToString());
		}
		Names.Sort();
		return Names;
	}

	UAbilitySystemComponent* GetPlayerASC(const AGSPlayerController* PC)
	{
		const AGSPlayerState* PS = PC ? PC->GetPlayerState<AGSPlayerState>() : nullptr;
		return PS ? PS->GetAbilitySystemComponent() : nullptr;
	}

	FGameplayAttribute FindAttribute(const FString& Name)
	{
		for (TFieldIterator<FProperty> It(UGSAttributeSet::StaticClass()); It; ++It)
		{
			if (FGameplayAttribute::IsGameplayAttributeDataProperty(*It) && It->GetName().Equals(Name, ESearchCase::IgnoreCase))
			{
				return FGameplayAttribute(*It);
			}
		}
		return FGameplayAttribute();
	}

	bool IsAlive(const AGSEnemyCharacter& Enemy)
	{
		const UGSHealthComponent* Health = Enemy.GetHealthComponent();
		return IsValid(&Enemy) && (!Health || !Health->IsDead());
	}

	bool CheckAuthority(const AGSPlayerController* PC, const TCHAR* What)
	{
		if (!PC)
		{
			UE_LOG(LogBanditBaller, Warning, TEXT("%s: no player controller (is the game running?)"), What);
			return false;
		}
		if (!PC->HasAuthority())
		{
			UE_LOG(LogBanditBaller, Warning, TEXT("%s must run on the server."), What);
			return false;
		}
		return true;
	}
}

// ---------------------------------------------------------------------------
// Lookup
// ---------------------------------------------------------------------------

UWorld* UGSDebugLibrary::FindGameWorld(UWorld* World)
{
	if (World && World->IsGameWorld())
	{
		return World;
	}
	if (GEngine)
	{
		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			if (Context.World() && Context.World()->IsGameWorld())
			{
				return Context.World();
			}
		}
	}
	return nullptr;
}

UGSEnemyData* UGSDebugLibrary::FindEnemyData(const FString& Name)
{
	return Cast<UGSEnemyData>(GSDebug::FindAssetByName(UGSEnemyData::StaticClass(), Name));
}

UGSWeaponData* UGSDebugLibrary::FindWeaponData(const FString& Name)
{
	return Cast<UGSWeaponData>(GSDebug::FindAssetByName(UGSWeaponData::StaticClass(), Name));
}

UGSUpgradeData* UGSDebugLibrary::FindUpgradeData(const FString& Name)
{
	return Cast<UGSUpgradeData>(GSDebug::FindAssetByName(UGSUpgradeData::StaticClass(), Name));
}

TArray<FString> UGSDebugLibrary::GetUpgradeDataNames()
{
	return GSDebug::GetAssetNames(UGSUpgradeData::StaticClass());
}

int32 UGSDebugLibrary::GrantUpgradeTo(AGSPlayerController* PC, const FString& UpgradeName, int32 Count, EGSUpgradeRarity Rarity)
{
#if !UE_BUILD_SHIPPING
	UGSRunStats::NoteCheat(PC, TEXT("gs.Upgrade.Grant"), false); // Prompt 89: the run log's cheats
	const AGSPlayerState* PS = PC ? PC->GetPlayerState<AGSPlayerState>() : nullptr;
	UGSUpgradeComponent* Upgrades = PS ? PS->GetUpgradeComponent() : nullptr;
	if (!GSDebug::CheckAuthority(PC, TEXT("gs.Upgrade.Grant")) || !Upgrades)
	{
		return 0;
	}
	const UGSUpgradeData* Upgrade = FindUpgradeData(UpgradeName);
	if (!Upgrade)
	{
		UE_LOG(LogBanditBaller, Warning, TEXT("gs.Upgrade.Grant: unknown upgrade '%s'. Upgrades: %s"), *UpgradeName, *FString::Join(GetUpgradeDataNames(), TEXT(", ")));
		return 0;
	}
	int32 Granted = 0;
	for (int32 Index = 0; Index < FMath::Max(Count, 1); ++Index)
	{
		if (!Upgrades->GrantUpgrade(Upgrade, Rarity, TEXT("Debug")))
		{
			break; // no such rarity (whole units have no Rare)
		}
		++Granted;
	}
	if (Count > 1 || Rarity != EGSUpgradeRarity::Common)
	{
		UE_LOG(LogBanditBaller, Log, TEXT("gs.Upgrade.Grant: %s x%d %s granted (now %d pick(s), total %s)."), *Upgrade->GetName(), Granted,
			*UGSUpgradeData::GetRarityName(Rarity), Upgrades->GetStacks(Upgrade), *Upgrade->FormatValue(Upgrades->GetTotalValue(Upgrade)));
	}
	return Granted;
#else
	return 0;
#endif
}

float UGSDebugLibrary::GrantItemTo(AGSPlayerController* PC, const FString& ItemName, EGSUpgradeRarity Rarity)
{
#if !UE_BUILD_SHIPPING
	UGSRunStats::NoteCheat(PC, TEXT("gs.Item.Grant"), false); // Prompt 89: the run log's cheats
	const AGSGameMode* GameMode = PC ? PC->GetWorld()->GetAuthGameMode<AGSGameMode>() : nullptr;
	const UGSItemPool* Pool = GameMode ? GameMode->GetItemPool() : nullptr;
	AGSPlayerState* PS = PC ? PC->GetPlayerState<AGSPlayerState>() : nullptr;
	UGSItemComponent* Items = PS ? PS->GetItemComponent() : nullptr;
	if (!Pool || !Items)
	{
		UE_LOG(LogBanditBaller, Warning, TEXT("gs.Item.Grant: only in a run (no ItemPool or item component)."));
		return 0.f;
	}
	const UGSUpgradeData* Item = Pool->FindItem(ItemName);
	if (!Item)
	{
		FString Names;
		for (const UGSUpgradeData* Each : Pool->Items)
		{
			Names += Each ? FString::Printf(TEXT("%s%s"), Names.IsEmpty() ? TEXT("") : TEXT(", "), *Each->DisplayName.ToString().Replace(TEXT(" "), TEXT(""))) : FString();
		}
		UE_LOG(LogBanditBaller, Warning, TEXT("gs.Item.Grant: no item '%s'. Items: %s"), *ItemName, *Names);
		return 0.f;
	}
	const float Added = Items->GrantItem(Item, Rarity, TEXT("Debug"));
	if (Added > 0.f)
	{
		UE_LOG(LogBanditBaller, Log, TEXT("gs.Item.Grant: %s %s -> %s (now %s)."), *Item->DisplayName.ToString(), *UGSUpgradeData::GetRarityName(Rarity),
			*Item->FormatValue(Added), *Item->FormatNowText(Items->GetItemTotal(Item)).ToString());
	}
	return Added;
#else
	return 0.f;
#endif
}

void UGSDebugLibrary::ListItems(AGSPlayerController* PC)
{
#if !UE_BUILD_SHIPPING
	const AGSGameMode* GameMode = PC ? PC->GetWorld()->GetAuthGameMode<AGSGameMode>() : nullptr;
	const UGSItemPool* Pool = GameMode ? GameMode->GetItemPool() : nullptr;
	const AGSPlayerState* PS = PC ? PC->GetPlayerState<AGSPlayerState>() : nullptr;
	const UGSItemComponent* Items = PS ? PS->GetItemComponent() : nullptr;
	if (!Pool)
	{
		UE_LOG(LogBanditBaller, Warning, TEXT("gs.Item.List: no ItemPool (only in a run)."));
		return;
	}
	FString Text = FString::Printf(TEXT("Items (DA_ItemPool, %d):"), Pool->Items.Num());
	for (const UGSUpgradeData* Item : Pool->Items)
	{
		if (!Item)
		{
			continue;
		}
		const FGSUpgradeStack* Entry = Items ? Items->FindItem(Item) : nullptr;
		Text += FString::Printf(TEXT("\n  %s (%s%s%s%s): %d grant(s), %s; %s %s; %s"), *Item->DisplayName.ToString(), *Item->GetCategoryName(),
			Item->bWholeUnits ? TEXT(", whole units") : TEXT(""),
			Item->ItemLimit > 0.f ? *FString::Printf(TEXT(", limit %s"), *Item->FormatValue(Item->ItemLimit)) : TEXT(""),
			Items && Items->IsAtLimit(Item) ? TEXT(", AT LIMIT") : TEXT(""),
			Entry ? Entry->Stacks : 0, *Item->FormatNowText(Entry ? Entry->TotalValue : 0.f).ToString(),
			Item->bLegendaryOnly ? TEXT("Legendary") : TEXT("Common"), *Item->FormatValue(Item->BaseValue),
			*Item->Description.ToString());
	}
	if (const UAbilitySystemComponent* ASC = GSDebug::GetPlayerASC(PC))
	{
		Text += FString::Printf(TEXT("\n  Spiked Jacket: %.1f per hit (x Damage %.2f), %d hit(s) returned this run"),
			ASC->GetNumericAttribute(UGSAttributeSet::GetSpikedJacketAttribute()), ASC->GetNumericAttribute(UGSAttributeSet::GetDamageAttribute()),
			GameMode->GetSpikedJacketHits());
	}
	UE_LOG(LogBanditBaller, Log, TEXT("%s"), *Text);
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 10.f, FColor::Cyan, Text);
	}
#endif
}

void UGSDebugLibrary::ShowSlotMachines(AGSPlayerController* PC, int32 bShow)
{
#if !UE_BUILD_SHIPPING
	const bool bNewShow = bShow < 0 ? !AGSSlotMachine::AreMarkersShown() : bShow != 0;
	AGSSlotMachine::SetShowMarkers(bNewShow);
	const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	const TArray<AGSSlotMachine*> Machines = AGSSlotMachine::GetAll(PC ? PC->GetWorld() : nullptr);
	FString Text = FString::Printf(TEXT("gs.Slots.Show %d: %d slot machine(s)"), bNewShow ? 1 : 0, Machines.Num());
	for (const AGSSlotMachine* Machine : Machines)
	{
		const FVector L = Machine->GetActorLocation();
		FString Prices;
		for (int32 i = 0; i < Machine->GetNumBets(); ++i)
		{
			Prices += FString::Printf(TEXT("%s$%d (%d spins)"), i > 0 ? TEXT(", ") : TEXT(""), Machine->GetBetPrice(i), Machine->GetBetSpins(i));
		}
		Text += FString::Printf(TEXT("\n  %s at (%.0f, %.0f, %.0f), %.0f m away; bets %s"), *Machine->Describe(), L.X, L.Y, L.Z,
			Pawn ? FVector::Dist2D(Pawn->GetActorLocation(), L) / 100.f : 0.f, *Prices);
	}
	UE_LOG(LogBanditBaller, Log, TEXT("%s"), *Text);
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 10.f, FColor::Green, Text);
	}
#endif
}

int32 UGSDebugLibrary::SpinNearestSlotMachine(AGSPlayerController* PC, const FString& BetName, int32 Count)
{
#if !UE_BUILD_SHIPPING
	const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	AGSPlayerState* PS = PC ? PC->GetPlayerState<AGSPlayerState>() : nullptr;
	AGSSlotMachine* Machine = Pawn ? AGSSlotMachine::FindNearest(Pawn->GetWorld(), Pawn->GetActorLocation()) : nullptr;
	const int32 Bet = Machine && Machine->GetSettings() ? Machine->GetSettings()->FindBet(BetName) : INDEX_NONE;
	if (!PS || !Machine || Bet == INDEX_NONE)
	{
		UE_LOG(LogBanditBaller, Warning, TEXT("gs.Slots.Spin %s: %s."), *BetName, !Machine ? TEXT("no slot machine in this map") : TEXT("no such bet (low, mid, high)"));
		return 0;
	}
	int32 Spins = 0;
	for (int32 i = 0; i < Count; ++i)
	{
		FGSSlotResult Result;
		if (!Machine->Spin(PS, Bet, Result))
		{
			break; // can't afford it (logged)
		}
		++Spins;
	}
	return Spins;
#else
	return 0;
#endif
}

void UGSDebugLibrary::ShowBlackjackTables(AGSPlayerController* PC, int32 bShow)
{
#if !UE_BUILD_SHIPPING
	const bool bNewShow = bShow < 0 ? !AGSBlackjackTable::AreMarkersShown() : bShow != 0;
	AGSBlackjackTable::SetShowMarkers(bNewShow);
	const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	const TArray<AGSBlackjackTable*> Tables = AGSBlackjackTable::GetAll(PC ? PC->GetWorld() : nullptr);
	FString Text = FString::Printf(TEXT("gs.Blackjack.Show %d: %d blackjack table(s)"), bNewShow ? 1 : 0, Tables.Num());
	for (const AGSBlackjackTable* Table : Tables)
	{
		const FVector L = Table->GetActorLocation();
		FString Prices;
		for (int32 i = 0; i < Table->GetNumStakes(); ++i)
		{
			Prices += FString::Printf(TEXT("%s$%d (%d deals)"), i > 0 ? TEXT(", ") : TEXT(""), Table->GetStakePrice(i), Table->GetStakeDeals(i));
		}
		Text += FString::Printf(TEXT("\n  %s at (%.0f, %.0f, %.0f), %.0f m away; stakes %s"), *Table->Describe(), L.X, L.Y, L.Z,
			Pawn ? FVector::Dist2D(Pawn->GetActorLocation(), L) / 100.f : 0.f, *Prices);
	}
	UE_LOG(LogBanditBaller, Log, TEXT("%s"), *Text);
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 10.f, FColor(205, 235, 255), Text);
	}
#endif
}

bool UGSDebugLibrary::SetBlackjackDeck(const FString& Cards)
{
#if !UE_BUILD_SHIPPING
	TArray<uint8> Parsed;
	if (!GSBlackjack::ParseCards(Cards, Parsed))
	{
		UE_LOG(LogBanditBaller, Warning, TEXT("gs.Blackjack.Deck: can't read \"%s\" (ranks A 2..10 J Q K, optional suit s h d c: \"8 8 10 6 3 10 10\")."), *Cards);
		return false;
	}
	AGSBlackjackTable::SetNextDeckForTest(Parsed);
	FString Names;
	for (const uint8 Card : Parsed)
	{
		Names += GSBlackjack::GetCardName(Card) + TEXT(" ");
	}
	UE_LOG(LogBanditBaller, Log, TEXT("gs.Blackjack.Deck: the next deal deals %s(player, dealer up, player, dealer down, then draws), then a shuffled deck."),
		Parsed.IsEmpty() ? TEXT("nothing set ") : *Names);
	return true;
#else
	return false;
#endif
}

void UGSDebugLibrary::ShowBookies(AGSPlayerController* PC, int32 bShow)
{
#if !UE_BUILD_SHIPPING
	const bool bNewShow = bShow < 0 ? !AGSBookie::AreMarkersShown() : bShow != 0;
	AGSBookie::SetShowMarkers(bNewShow);
	const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	const TArray<AGSBookie*> Bookies = AGSBookie::GetAll(PC ? PC->GetWorld() : nullptr);
	FString Text = FString::Printf(TEXT("gs.Bookie.Show %d: %d bookie(s)"), bNewShow ? 1 : 0, Bookies.Num());
	for (const AGSBookie* Bookie : Bookies)
	{
		const FVector L = Bookie->GetActorLocation();
		FString Offers;
		for (int32 i = 0; i < Bookie->GetNumTiers(); ++i)
		{
			const FGSBookieOffer* Offer = Bookie->GetOffer(i);
			Offers += FString::Printf(TEXT("\n    %d) $%d (%d bets): %s"), i + 1, Bookie->GetTierPrice(i), Bookie->GetTierBets(i),
				Offer ? *FString::Printf(TEXT("%s for %s %s"), *Bookie->DescribeOffer(i).ToString(), *UGSUpgradeData::GetRarityName(Offer->Rarity), *GetNameSafe(Offer->Item))
					: TEXT("not rolled yet"));
		}
		Text += FString::Printf(TEXT("\n  %s at (%.0f, %.0f, %.0f), %.0f m away%s"), *Bookie->Describe(), L.X, L.Y, L.Z,
			Pawn ? FVector::Dist2D(Pawn->GetActorLocation(), L) / 100.f : 0.f, *Offers);
	}
	UE_LOG(LogBanditBaller, Log, TEXT("%s"), *Text);
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 10.f, FColor(180, 120, 255), Text);
	}
#endif
}

bool UGSDebugLibrary::TakeNearestBookieBet(AGSPlayerController* PC, const FString& TierName)
{
#if !UE_BUILD_SHIPPING
	const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	AGSPlayerState* PS = PC ? PC->GetPlayerState<AGSPlayerState>() : nullptr;
	AGSBookie* Bookie = Pawn ? AGSBookie::FindNearest(Pawn->GetWorld(), Pawn->GetActorLocation()) : nullptr;
	const int32 Tier = Bookie && Bookie->GetSettings() ? Bookie->GetSettings()->FindTier(TierName) : INDEX_NONE;
	if (!PS || !Bookie || Tier == INDEX_NONE)
	{
		UE_LOG(LogBanditBaller, Warning, TEXT("gs.Bookie.Take %s: %s."), *TierName, !Bookie ? TEXT("no bookie in this map") : TEXT("no such bet (easy, medium, hard)"));
		return false;
	}
	Bookie->EnsureOffers(PS);
	const bool bTaken = Bookie->TakeBet(PS, Tier);
	if (!bTaken)
	{
		UE_LOG(LogBanditBaller, Warning, TEXT("gs.Bookie.Take %s: refused at %s (a bet running, no offer or not enough run cash: $%d)."), *TierName, *Bookie->Describe(),
			PS->GetRunCash());
	}
	return bTaken;
#else
	return false;
#endif
}

bool UGSDebugLibrary::FinishBookieBet(AGSPlayerController* PC, bool bWin)
{
#if !UE_BUILD_SHIPPING
	AGSPlayerState* PS = PC ? PC->GetPlayerState<AGSPlayerState>() : nullptr;
	UGSBookieBetComponent* Bets = PS ? PS->GetBookieBetComponent() : nullptr;
	if (!Bets || !Bets->IsBetRunning())
	{
		UE_LOG(LogBanditBaller, Warning, TEXT("gs.Bookie.Finish: no bet is running."));
		return false;
	}
	Bets->EndBet(bWin, TEXT("gs.Bookie.Finish"));
	return true;
#else
	return false;
#endif
}

void UGSDebugLibrary::ShowPoker(AGSPlayerController* PC, int32 bShow)
{
#if !UE_BUILD_SHIPPING
	const bool bNewShow = bShow < 0 ? !AGSPokerCard::AreMarkersShown() : bShow != 0;
	AGSPokerCard::SetShowMarkers(bNewShow);
	const UWorld* World = PC ? PC->GetWorld() : nullptr;
	const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	const AGSPlayerState* PS = PC ? PC->GetPlayerState<AGSPlayerState>() : nullptr;
	const UGSPokerHandComponent* Hand = PS ? PS->GetPokerHandComponent() : nullptr;
	const TArray<AGSPokerCard*> Cards = AGSPokerCard::GetAll(World);
	FString Text = FString::Printf(TEXT("gs.Poker.Show %d: %d card(s) on the map"), bNewShow ? 1 : 0, Cards.Num());
	for (const AGSPokerCard* Card : Cards)
	{
		const FVector L = Card->GetActorLocation();
		Text += FString::Printf(TEXT("\n  %s at (%.0f, %.0f, %.0f), %.0f m away"), *Card->Describe(), L.X, L.Y, L.Z,
			Pawn ? FVector::Dist2D(Pawn->GetActorLocation(), L) / 100.f : 0.f);
	}
	for (const AGSPokerHandIn* Place : AGSPokerHandIn::GetAll(World))
	{
		const FVector L = Place->GetActorLocation();
		Text += FString::Printf(TEXT("\n  %s at (%.0f, %.0f, %.0f), %.0f m away"), *Place->Describe(), L.X, L.Y, L.Z,
			Pawn ? FVector::Dist2D(Pawn->GetActorLocation(), L) / 100.f : 0.f);
	}
	FString Held;
	for (const uint8 Card : Hand ? Hand->GetCards() : TArray<uint8>())
	{
		Held += GSBlackjack::GetCardName(Card) + TEXT(" ");
	}
	Text += FString::Printf(TEXT("\n  Hand: %s(%s)"), Held.IsEmpty() ? TEXT("empty ") : *Held, Hand ? *GSPoker::GetHandName(Hand->GetBestHand()) : TEXT("-"));
	UE_LOG(LogBanditBaller, Log, TEXT("%s"), *Text);
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 10.f, FColor(255, 150, 60), Text);
	}
#endif
}

bool UGSDebugLibrary::GivePokerCard(AGSPlayerController* PC, const FString& CardName)
{
#if !UE_BUILD_SHIPPING
	AGSPlayerState* PS = PC ? PC->GetPlayerState<AGSPlayerState>() : nullptr;
	AGSGameMode* GameMode = PC ? PC->GetWorld()->GetAuthGameMode<AGSGameMode>() : nullptr;
	const UGSPokerSettings* Settings = GameMode ? GameMode->GetPokerSettings() : nullptr;
	UGSPokerHandComponent* Hand = PS ? PS->GetPokerHandComponent() : nullptr;
	TArray<uint8> Parsed;
	if (!Hand || !Settings || !GSBlackjack::ParseCards(CardName, Parsed) || Parsed.Num() != 1)
	{
		UE_LOG(LogBanditBaller, Warning, TEXT("gs.Poker.Give %s: give one card, rank A 2..10 J Q K and suit S H D C (AS, 10H, QD)."), *CardName);
		return false;
	}
	if (Hand->GetCards().Num() >= Settings->HandSize || Hand->HasCard(Parsed[0]))
	{
		UE_LOG(LogBanditBaller, Warning, TEXT("gs.Poker.Give %s: the hand is full or holds it already."), *CardName);
		return false;
	}
	for (AGSPokerCard* Card : AGSPokerCard::GetAll(PC->GetWorld()))
	{
		if (Card->GetCard() == Parsed[0])
		{
			Card->Destroy(); // no card twice
		}
	}
	Hand->AddCard(Parsed[0]);
	UE_LOG(LogBanditBaller, Log, TEXT("gs.Poker.Give: %s into the hand (%d card(s), %s)."), *GSBlackjack::GetCardName(Parsed[0]), Hand->GetCards().Num(),
		*GSPoker::GetHandName(Hand->GetBestHand()));
	return true;
#else
	return false;
#endif
}

bool UGSDebugLibrary::HandInPokerNow(AGSPlayerController* PC)
{
#if !UE_BUILD_SHIPPING
	AGSPlayerState* PS = PC ? PC->GetPlayerState<AGSPlayerState>() : nullptr;
	AGSGameMode* GameMode = PC ? PC->GetWorld()->GetAuthGameMode<AGSGameMode>() : nullptr;
	FGSPokerHandInResult Result;
	if (!GameMode || !GameMode->HandInPokerHand(PS, Result))
	{
		UE_LOG(LogBanditBaller, Warning, TEXT("gs.Poker.HandIn: the hand isn't full."));
		return false;
	}
	return true;
#else
	return false;
#endif
}

void UGSDebugLibrary::ShowRoulette(AGSPlayerController* PC)
{
#if !UE_BUILD_SHIPPING
	const AGSRouletteWheel* Wheel = PC ? AGSRouletteWheel::Get(PC->GetWorld()) : nullptr;
	const UGSRouletteSettings* Settings = Wheel ? Wheel->GetSettings() : nullptr;
	FString Text;
	if (!Settings)
	{
		Text = TEXT("gs.Roulette.Show: no roulette wheel in this run.");
	}
	else
	{
		const APawn* Pawn = PC->GetPawn();
		const int32 Pocket = Wheel->GetPocketUnder(Pawn);
		const FVector L = Wheel->GetActorLocation();
		Text = FString::Printf(TEXT("gs.Roulette.Show: %s, next spin $%d. Under the player: %s"), *Wheel->Describe(), Wheel->GetPrice(),
			Pocket == INDEX_NONE ? TEXT("no pocket") : *FString::Printf(TEXT("pocket %s"), *Settings->DescribePocket(Pocket)));
		if (Pawn)
		{
			Text += FString::Printf(TEXT(" (%.1f m from the middle)"), FVector::Dist2D(Pawn->GetActorLocation(), L) / 100.f);
		}
		if (Wheel->IsSpinning())
		{
			Text += FString::Printf(TEXT("\n  Spinning: %.1f s left, the light on %s, the winner %s"), Wheel->GetTimeLeft(),
				*Settings->DescribePocket(Wheel->GetLitPocket()), *Settings->DescribePocket(Wheel->GetWinningPocketForDebug()));
		}
	}
	UE_LOG(LogBanditBaller, Log, TEXT("%s"), *Text);
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 10.f, FColor(255, 60, 50), Text);
	}
#endif
}

bool UGSDebugLibrary::SpinRoulette(AGSPlayerController* PC, int32 PocketNumber)
{
#if !UE_BUILD_SHIPPING
	AGSRouletteWheel* Wheel = PC ? AGSRouletteWheel::Get(PC->GetWorld()) : nullptr;
	AGSPlayerState* PS = PC ? PC->GetPlayerState<AGSPlayerState>() : nullptr;
	AGSGameMode* GameMode = PC ? PC->GetWorld()->GetAuthGameMode<AGSGameMode>() : nullptr;
	const UGSRouletteSettings* Settings = Wheel ? Wheel->GetSettings() : nullptr;
	if (!Settings || !GameMode)
	{
		UE_LOG(LogBanditBaller, Warning, TEXT("gs.Roulette.Spin: no roulette wheel in this run."));
		return false;
	}
	const int32 Forced = PocketNumber == INDEX_NONE ? INDEX_NONE : Settings->FindPocket(PocketNumber);
	if (PocketNumber != INDEX_NONE && Forced == INDEX_NONE)
	{
		UE_LOG(LogBanditBaller, Warning, TEXT("gs.Roulette.Spin %d: no such pocket (0-36)."), PocketNumber);
		return false;
	}
	if (!GameMode->StartRouletteSpin(PS, Wheel, Forced))
	{
		UE_LOG(LogBanditBaller, Warning, TEXT("gs.Roulette.Spin: refused (a spin runs, or $%d of run cash is missing, or a screen is open)."), Wheel->GetPrice());
		return false;
	}
	return true;
#else
	return false;
#endif
}

void UGSDebugLibrary::ListUpgrades(AGSPlayerController* PC)
{
#if !UE_BUILD_SHIPPING
	const AGSPlayerState* PS = PC ? PC->GetPlayerState<AGSPlayerState>() : nullptr;
	const UGSUpgradeComponent* Upgrades = PS ? PS->GetUpgradeComponent() : nullptr;
	const UAbilitySystemComponent* ASC = GSDebug::GetPlayerASC(PC);

	FString Text = FString::Printf(TEXT("Upgrades this run: %d pick(s)"), Upgrades ? Upgrades->GetTotalPicks() : 0);

	// Grouped by category: Stat Boosts, Abilities, Legendary abilities, Weapons.
	TArray<const UGSUpgradeData*> All;
	for (const FString& Name : GetUpgradeDataNames())
	{
		if (const UGSUpgradeData* Upgrade = FindUpgradeData(Name))
		{
			All.Add(Upgrade);
		}
	}
	// Prompt 78: items aren't upgrades any more (gs.Item.List).
	auto GroupOf = [](const UGSUpgradeData* Upgrade)
	{
		switch (Upgrade->Category)
		{
		case EGSUpgradeCategory::StatBoost: return 0;
		case EGSUpgradeCategory::Weapon: return 1;
		default: return -1;
		}
	};
	const TCHAR* GroupNames[] = { TEXT("Stat Boosts"), TEXT("Weapons") };
	for (int32 Group = 0; Group < UE_ARRAY_COUNT(GroupNames); ++Group)
	{
		Text += FString::Printf(TEXT("\n  %s:"), GroupNames[Group]);
		for (const UGSUpgradeData* Upgrade : All)
		{
			if (GroupOf(Upgrade) != Group)
			{
				continue;
			}
			const FGSUpgradeStack* Entry = Upgrades ? Upgrades->FindEntry(Upgrade) : nullptr;
			const int32 Picks = Entry ? Entry->Stacks : 0;
			FString PickRarities;
			for (const EGSUpgradeRarity Rarity : UGSUpgradePool::GetAllRarities())
			{
				const int32 Count = Entry ? Entry->Picks.FilterByPredicate([Rarity](const FGSUpgradePick& P) { return P.Rarity == Rarity; }).Num() : 0;
				if (Count > 0)
				{
					PickRarities += FString::Printf(TEXT("%s%d %s"), PickRarities.IsEmpty() ? TEXT("") : TEXT(", "), Count, *UGSUpgradeData::GetRarityName(Rarity));
				}
			}
			Text += FString::Printf(TEXT("\n    %s: %d pick(s)%s, total %s (Common pick %s%s): %s"), *Upgrade->GetName(), Picks,
				PickRarities.IsEmpty() ? TEXT("") : *FString::Printf(TEXT(" (%s)"), *PickRarities),
				*Upgrade->FormatNowText(Entry ? Entry->TotalValue : 0.f).ToString(), *Upgrade->FormatValue(Upgrade->BaseValue),
				Upgrade->bWholeUnits ? TEXT(", whole units") : TEXT(""),
				*Upgrade->GetFormattedDescription(Picks).ToString());
		}
	}
	if (Upgrades)
	{
		const AGSGameMode* PoolOwner = PC->GetWorld()->GetAuthGameMode<AGSGameMode>();
		const UGSUpgradePool* Pool = PoolOwner && PoolOwner->GetUpgradePool() ? PoolOwner->GetUpgradePool() : GetDefault<UGSUpgradePool>();
		const TArray<const UGSUpgradeData*> Weapons = Upgrades->GetOwnedWeapons();
		FString Slots;
		for (int32 Index = 0; Index < FMath::Max(Pool->MaxWeapons, Weapons.Num()); ++Index)
		{
			Slots += FString::Printf(TEXT("%s%s"), Index > 0 ? TEXT(", ") : TEXT(""), Weapons.IsValidIndex(Index) ? *Weapons[Index]->DisplayName.ToString() : TEXT("-"));
		}
		Text += FString::Printf(TEXT("\n  Weapon slots (MaxWeapons %d): %s; first offer's weapon card %s"), Pool->MaxWeapons, *Slots,
			Upgrades->IsFirstOfferPending() ? TEXT("still pending") : TEXT("done"));
		FString BanishedNames;
		for (const UGSUpgradeData* Banished : Upgrades->GetBanished())
		{
			BanishedNames += FString::Printf(TEXT("%s%s"), BanishedNames.IsEmpty() ? TEXT("") : TEXT(", "), *Banished->DisplayName.ToString());
		}
		Text += FString::Printf(TEXT("\n  Rerolls: %d left (+1 every %d levels); banishes: %d left; banished: %s"), Upgrades->GetRerollsLeft(), Pool->RerollEveryLevels,
			Upgrades->GetBanishesLeft(), BanishedNames.IsEmpty() ? TEXT("none") : *BanishedNames);
	}
	if (ASC)
	{
		Text += FString::Printf(TEXT("\n  Stats: ReloadSpeed %.2f, Damage %.2f, FireRate %.2f, MoveSpeed %.0f, PickupRadius %.0f, ExtraJumps %.0f, MagazineSizeMultiplier %.3f, HealthOnKill %.0f, CritChance %.3f, Pierce %.0f, PowderKeg %g, Shields %.0f, SecondWinds %.0f, FloatingGunLevel %.0f, FloatingGunPower %g, RazorCardsLevel %.0f, RazorCardsPower %g, BarbedWireLevel %.0f, BarbedWirePower %g"),
			ASC->GetNumericAttribute(UGSAttributeSet::GetReloadSpeedAttribute()),
			ASC->GetNumericAttribute(UGSAttributeSet::GetDamageAttribute()),
			ASC->GetNumericAttribute(UGSAttributeSet::GetFireRateAttribute()),
			ASC->GetNumericAttribute(UGSAttributeSet::GetMoveSpeedAttribute()),
			ASC->GetNumericAttribute(UGSAttributeSet::GetPickupRadiusAttribute()),
			ASC->GetNumericAttribute(UGSAttributeSet::GetExtraJumpsAttribute()),
			ASC->GetNumericAttribute(UGSAttributeSet::GetMagazineSizeMultiplierAttribute()),
			ASC->GetNumericAttribute(UGSAttributeSet::GetHealthOnKillAttribute()),
			ASC->GetNumericAttribute(UGSAttributeSet::GetCritChanceAttribute()),
			ASC->GetNumericAttribute(UGSAttributeSet::GetPierceAttribute()),
			ASC->GetNumericAttribute(UGSAttributeSet::GetPowderKegAttribute()),
			ASC->GetNumericAttribute(UGSAttributeSet::GetShieldsAttribute()),
			ASC->GetNumericAttribute(UGSAttributeSet::GetSecondWindsAttribute()),
			ASC->GetNumericAttribute(UGSAttributeSet::GetFloatingGunLevelAttribute()),
			ASC->GetNumericAttribute(UGSAttributeSet::GetFloatingGunPowerAttribute()),
			ASC->GetNumericAttribute(UGSAttributeSet::GetRazorCardsLevelAttribute()),
			ASC->GetNumericAttribute(UGSAttributeSet::GetRazorCardsPowerAttribute()),
			ASC->GetNumericAttribute(UGSAttributeSet::GetBarbedWireLevelAttribute()),
			ASC->GetNumericAttribute(UGSAttributeSet::GetBarbedWirePowerAttribute()));
		Text += FString::Printf(TEXT(", MolotovLevel %.0f, MolotovPower %g, TomahawkLevel %.0f, TomahawkPower %g"),
			ASC->GetNumericAttribute(UGSAttributeSet::GetMolotovLevelAttribute()),
			ASC->GetNumericAttribute(UGSAttributeSet::GetMolotovPowerAttribute()),
			ASC->GetNumericAttribute(UGSAttributeSet::GetTomahawkLevelAttribute()),
			ASC->GetNumericAttribute(UGSAttributeSet::GetTomahawkPowerAttribute()));
		// Prompt 74: the number cards.
		Text += FString::Printf(TEXT(", XPGain %.3f, MaxHealth %.0f, HealthRegen %g/s, Armor %.4f, Luck %.3f, KillCashMultiplier %.3f, ProjectileCount %.2f, Size %.3f, RaiseTheStakes %.2f"),
			ASC->GetNumericAttribute(UGSAttributeSet::GetXPGainAttribute()),
			ASC->GetNumericAttribute(UGSAttributeSet::GetMaxHealthAttribute()),
			ASC->GetNumericAttribute(UGSAttributeSet::GetHealthRegenAttribute()),
			ASC->GetNumericAttribute(UGSAttributeSet::GetArmorAttribute()),
			ASC->GetNumericAttribute(UGSAttributeSet::GetLuckAttribute()),
			ASC->GetNumericAttribute(UGSAttributeSet::GetKillCashMultiplierAttribute()),
			ASC->GetNumericAttribute(UGSAttributeSet::GetProjectileCountAttribute()),
			ASC->GetNumericAttribute(UGSAttributeSet::GetSizeAttribute()),
			ASC->GetNumericAttribute(UGSAttributeSet::GetRaiseTheStakesAttribute()));
		Text += FString::Printf(TEXT(", DynamiteLevel %.0f, DynamitePower %g, LuckyCoinLevel %.0f, LuckyCoinPower %g"),
			ASC->GetNumericAttribute(UGSAttributeSet::GetDynamiteLevelAttribute()),
			ASC->GetNumericAttribute(UGSAttributeSet::GetDynamitePowerAttribute()),
			ASC->GetNumericAttribute(UGSAttributeSet::GetLuckyCoinLevelAttribute()),
			ASC->GetNumericAttribute(UGSAttributeSet::GetLuckyCoinPowerAttribute()));
		if (const AGSCharacter* Character = Cast<AGSCharacter>(PC->GetPawn()))
		{
			// Slide and dash scale with Move Speed (at least x1); a slide or dash keeps the ratio it started with.
			const float SpeedRatio = Character->GetMoveSpeedRatio();
			const UGSGameplayAbility_Slide* Slide = UGSGameplayAbility_Slide::FindGrantedSlide(ASC);
			const UGSGameplayAbility_Dash* Dash = UGSGameplayAbility_Dash::FindGrantedDash(ASC);
			const UGSSlideSettings* SlideSettings = Slide ? Slide->GetSettings() : nullptr;
			const UGSDashSettings* DashSettings = Dash ? Dash->GetSettings() : nullptr;
			Text += FString::Printf(TEXT(", speed ratio x%.2f, slide cap %.0f cm/s, dash distance %.0f cm"), SpeedRatio,
				SlideSettings ? SlideSettings->GetMaxSpeed(SpeedRatio) : 0.f, DashSettings ? DashSettings->GetDistance(SpeedRatio) : 0.f);

			if (const UGSWeaponComponent* Weapons = Character->GetWeaponComponent())
			{
				Text += FString::Printf(TEXT("\n  Magazine: %d / %d"), Weapons->GetCurrentAmmo(), Weapons->GetCurrentMagazineSize());
			}
		}
		if (const UGSGameplayAbility_Dash* Dash = UGSGameplayAbility_Dash::FindGrantedDash(ASC))
		{
			const UGSDashSettings* DashSettings = Dash->GetSettings();
			Text += FString::Printf(TEXT("\n  Dash charges: %d (base %d + ExtraDashCharges %.0f), %d ready"),
				Dash->GetMaxCharges(ASC->AbilityActorInfo.Get()), DashSettings ? DashSettings->MaxCharges : 1,
				ASC->GetNumericAttribute(UGSAttributeSet::GetExtraDashChargesAttribute()),
				Dash->GetAvailableCharges(ASC->AbilityActorInfo.Get()));
		}
		if (const UGSShieldComponent* Shields = PS ? PS->GetShieldComponent() : nullptr)
		{
			FString Cooldowns;
			for (int32 Index = 0; Index < Shields->GetNumShields(); ++Index)
			{
				Cooldowns += FString::Printf(TEXT("%s%s"), Cooldowns.IsEmpty() ? TEXT("") : TEXT(", "),
					Shields->IsShieldReady(Index) ? TEXT("ready") : *FString::Printf(TEXT("%.1f s"), Shields->GetCooldownRemaining(Index)));
			}
			Text += FString::Printf(TEXT("\n  Floating shields: %d (%d ready%s%s), %d hit(s) blocked this run"), Shields->GetNumShields(),
				Shields->GetNumReady(), Cooldowns.IsEmpty() ? TEXT("") : TEXT(": "), *Cooldowns, Shields->GetHitsBlocked());
		}
		if (const AGSCharacter* GunOwner = Cast<AGSCharacter>(PC->GetPawn()))
		{
			if (const UGSFloatingGunComponent* Guns = GunOwner->GetFloatingGuns())
			{
				FString GunText;
				for (const AGSFloatingGun* Gun : Guns->GetGuns())
				{
					if (Gun)
					{
						GunText += FString::Printf(TEXT("%s%s shoulder: %d shot(s), target %s"), GunText.IsEmpty() ? TEXT("") : TEXT("; "),
							Gun->GetSide() > 0.f ? TEXT("right") : TEXT("left"), Gun->GetShotsFired(), *GetNameSafe(Gun->GetTarget()));
					}
				}
				const AGSFloatingGun* FirstGun = Guns->GetGun(0);
				const FString Rate = FirstGun ? FString::Printf(TEXT(", x%.2f damage, %.2f shots/s each"), FirstGun->GetDamageMultiplier(),
					FirstGun->GetShotInterval() > 0.0 ? 1.0 / FirstGun->GetShotInterval() : 0.0) : FString();
				Text += FString::Printf(TEXT("\n  Floating Gun: %d pick(s), power %g, %d gun(s)%s%s%s"), Guns->GetLevel(), Guns->GetPower(), Guns->GetGuns().Num(), *Rate,
					GunText.IsEmpty() ? TEXT("") : TEXT(": "), *GunText);
			}
			if (const UGSRazorCardsComponent* Cards = GunOwner->GetRazorCards())
			{
				const UGSRazorCardsSettings* CardSettings = Cards->GetSettings();
				const double Interval = Cards->GetThrowInterval();
				Text += FString::Printf(TEXT("\n  Razor Cards: %d pick(s), power %g, x%.2f damage (%.1f per card), %.2f cards/s, %d card(s) thrown, target %s"),
					Cards->GetLevel(), Cards->GetPower(), Cards->GetDamageMultiplier(),
					CardSettings ? CardSettings->Damage * Cards->GetDamageMultiplier() : 0.f, Interval > 0.0 ? 1.0 / Interval : 0.0,
					Cards->GetCardsThrown(), *GetNameSafe(Cards->GetTarget()));
			}
			if (const UGSBarbedWireComponent* Wire = GunOwner->GetBarbedWire())
			{
				const UGSBarbedWireSettings* WireSettings = Wire->GetSettings();
				Text += FString::Printf(TEXT("\n  Barbed Wire: %d pick(s), power %g, radius %.0f cm, x%.2f damage (%.2f per tick x Damage), every %.2f s, %d tick(s), %d hit(s), %d inside last tick"),
					Wire->GetLevel(), Wire->GetPower(), Wire->GetRadius(), Wire->GetDamageMultiplier(),
					WireSettings ? WireSettings->Damage * Wire->GetDamageMultiplier() : 0.f, WireSettings ? WireSettings->TickInterval : 0.f,
					Wire->GetTicks(), Wire->GetHitsDealt(), Wire->GetLastTickHits());
			}
			if (const UGSDynamiteComponent* Dynamite = GunOwner->GetDynamite())
			{
				Text += FString::Printf(TEXT("\n  Dynamite: %d pick(s), power %g, x%.2f damage (%.1f per blast x Damage), blast radius %.0f cm, every %.2f s, lead x%.2f, %d thrown, %d blast(s) (%d caught their target), %d hit(s), %d hit by the last blast"),
					Dynamite->GetLevel(), Dynamite->GetPower(), Dynamite->GetDamageMultiplier(),
					Dynamite->GetSettings() ? Dynamite->GetSettings()->Damage * Dynamite->GetDamageMultiplier() : 0.f, Dynamite->GetBlastRadius(),
					Dynamite->GetThrowInterval(), Dynamite->GetSettings() ? Dynamite->GetSettings()->LeadFactor : 0.f, Dynamite->GetThrows(), Dynamite->GetBlasts(),
					Dynamite->GetTargetHits(), Dynamite->GetHitsDealt(), Dynamite->GetLastBlastHits());
			}
			if (const UGSLuckyCoinComponent* Coin = GunOwner->GetLuckyCoin())
			{
				Text += FString::Printf(TEXT("\n  Lucky Coin: %d pick(s), power %g, x%.2f damage (%.1f per hit x Damage), %d bounce(s) (up to %d hits a flip), every %.2f s, %d flip(s), %d hit(s), %d hit by the last flip, target %s"),
					Coin->GetLevel(), Coin->GetPower(), Coin->GetDamageMultiplier(),
					Coin->GetSettings() ? Coin->GetSettings()->Damage * Coin->GetDamageMultiplier() : 0.f, Coin->GetBounces(), 1 + Coin->GetBounces(),
					Coin->GetFlipInterval(), Coin->GetFlips(), Coin->GetHitsDealt(), Coin->GetLastFlipHits().Num(), *GetNameSafe(Coin->GetTarget()));
			}
			if (const UGSMolotovComponent* Molotov = GunOwner->GetMolotov())
			{
				const UGSMolotovSettings* MolotovSettings = Molotov->GetSettings();
				Text += FString::Printf(TEXT("\n  Molotov: %d pick(s), power %g, x%.2f damage (%.2f per burn x Damage), patch radius %.0f cm, every %.2f s, lead x%.2f, %d thrown, %d patch(es) lit (%d caught their target at the first burn), %d burning now, %d burn(s), %d hit(s)"),
					Molotov->GetLevel(), Molotov->GetPower(), Molotov->GetDamageMultiplier(),
					MolotovSettings ? MolotovSettings->BurnDamage * Molotov->GetDamageMultiplier() : 0.f, Molotov->GetPatchRadius(), Molotov->GetThrowInterval(),
					MolotovSettings ? MolotovSettings->LeadFactor : 0.f, Molotov->GetThrows(), Molotov->GetPatchesLit(), Molotov->GetFirstBurnTargetHits(),
					Molotov->GetActivePatches().Num(), Molotov->GetBurns(), Molotov->GetHitsDealt());
			}
			if (const UGSTomahawkComponent* Tomahawk = GunOwner->GetTomahawk())
			{
				const UGSTomahawkSettings* TomahawkSettings = Tomahawk->GetSettings();
				Text += FString::Printf(TEXT("\n  Tomahawk: %d pick(s), power %g, x%.2f damage (%.1f per hit x Damage), %d tomahawk(s) a throw, every %.2f s, %d throw(s), %d tomahawk(s) thrown, %d in the air, %d hit(s)"),
					Tomahawk->GetLevel(), Tomahawk->GetPower(), Tomahawk->GetDamageMultiplier(),
					TomahawkSettings ? TomahawkSettings->Damage * Tomahawk->GetDamageMultiplier() : 0.f, Tomahawk->GetTomahawksPerThrow(), Tomahawk->GetThrowInterval(),
					Tomahawk->GetThrows(), Tomahawk->GetTomahawksThrown(), Tomahawk->GetActiveTomahawks().Num(), Tomahawk->GetHitsDealt());
			}
		}
		if (const UGSSecondWindComponent* SecondWind = PS ? PS->GetSecondWindComponent() : nullptr)
		{
			Text += FString::Printf(TEXT("\n  Second Wind: %d left, %d used this run"), SecondWind->GetSecondWindsLeft(), SecondWind->GetUsesThisRun());
		}
		if (const AGSGameMode* GameMode = PC->GetWorld()->GetAuthGameMode<AGSGameMode>())
		{
			const UGSCombatSettings* Combat = GameMode->GetCombatSettings() ? GameMode->GetCombatSettings() : GetDefault<UGSCombatSettings>();
			const float Kegs = ASC->GetNumericAttribute(UGSAttributeSet::GetPowderKegAttribute());
			Text += FString::Printf(TEXT("\n  Powder Keg: %g stack(s), %.1f%% chance per kill (%.0f%% per stack), blast %.0f damage x Damage %.2f in %.1f m"),
				Kegs, Combat->GetRawExplodeChance(Kegs) * 100.f, Combat->ChancePerStack * 100.f, Combat->BlastDamage,
				ASC->GetNumericAttribute(UGSAttributeSet::GetDamageAttribute()), Combat->BlastRadius / 100.f);
			if (Combat->GetDoubleBlastChance(Kegs) > 0.f)
			{
				Text += FString::Printf(TEXT("; past 100%%: every kill explodes, %.1f%% of blasts double size (%.1f m), %d so far"),
					Combat->GetDoubleBlastChance(Kegs) * 100.f, Combat->BlastRadius * Combat->DoubleBlastRadiusMultiplier / 100.f,
					GameMode->GetDoublePowderKegBlasts());
			}
			const float Crit = ASC->GetNumericAttribute(UGSAttributeSet::GetCritChanceAttribute());
			Text += FString::Printf(TEXT("\n  Loaded Dice: %.1f%% crit chance (x%.1f)"), Crit * 100.f, Combat->CritMultiplier);
			if (GSCombat::GetTripleCritChance(Crit) > 0.f)
			{
				Text += FString::Printf(TEXT("; past 100%%: every hit crits, %.1f%% of them triple (x%.1f)"),
					GSCombat::GetTripleCritChance(Crit) * 100.f, Combat->TripleCritMultiplier);
			}
		}
	}

	TArray<FString> Lines;
	Text.ParseIntoArrayLines(Lines);
	for (const FString& Line : Lines)
	{
		UE_LOG(LogBanditBaller, Log, TEXT("%s"), *Line);
	}
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 8.f, FColor::Cyan, Text);
	}
#endif
}

void UGSDebugLibrary::PrintUpgradeOffer(AGSPlayerController* PC)
{
#if !UE_BUILD_SHIPPING
	const AGSPlayerState* PS = PC ? PC->GetPlayerState<AGSPlayerState>() : nullptr;
	const UGSUpgradeComponent* Upgrades = PS ? PS->GetUpgradeComponent() : nullptr;
	if (!Upgrades)
	{
		return;
	}
	FString Text = Upgrades->DescribeOffer();
	const TArray<FGSUpgradeChoice>& Choices = Upgrades->GetCurrentOffer();
	for (int32 Index = 0; Index < Choices.Num(); ++Index)
	{
		const FGSUpgradeChoice& Choice = Choices[Index];
		Text += FString::Printf(TEXT("\n  [%d] %s %s (%s): %s. %s"), Index, *UGSUpgradeData::GetRarityName(Choice.Rarity),
			*Choice.Upgrade->DisplayName.ToString(), *Choice.Upgrade->GetCategoryName(), *Choice.Upgrade->FormatValue(Upgrades->GetChoiceValue(Choice)),
			*Choice.Upgrade->GetFormattedDescription(Upgrades->GetStacks(Choice.Upgrade)).ToString());
	}
	TArray<FString> Lines;
	Text.ParseIntoArrayLines(Lines);
	for (const FString& Line : Lines)
	{
		UE_LOG(LogBanditBaller, Log, TEXT("%s"), *Line);
	}
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 8.f, FColor::Cyan, Text);
	}
#endif
}

namespace
{
	TAutoConsoleVariable<int32> CVarAutoPickUpgrades(
		TEXT("gs.Debug.AutoPickUpgrades"),
		0,
		TEXT("1 = take every upgrade offer automatically a frame after it opens (debug playtests): an unowned weapon while a ")
		TEXT("slot is free, else an owned weapon, else the rarest card; an all-Common offer without a weapon is rerolled first ")
		TEXT("while rerolls last."),
		ECVF_Cheat);

	bool GAutoPickScheduled = false;
}

int32 UGSDebugLibrary::ChooseUpgradeForAutoPick(const TArray<FGSUpgradeChoice>& Offer, const UGSUpgradeComponent* Upgrades, int32 MaxWeapons, bool bCanReroll)
{
	if (Offer.IsEmpty() || !Upgrades)
	{
		return INDEX_NONE;
	}
	const int32 OwnedWeapons = Upgrades->GetOwnedWeapons().Num();
	int32 NewWeapon = INDEX_NONE, OwnedWeapon = INDEX_NONE, Rarest = 0;
	for (int32 Index = 0; Index < Offer.Num(); ++Index)
	{
		const FGSUpgradeChoice& Choice = Offer[Index];
		if (!Choice.Upgrade)
		{
			continue;
		}
		if (Choice.Upgrade->Category == EGSUpgradeCategory::Weapon)
		{
			const bool bOwned = Upgrades->GetStacks(Choice.Upgrade) > 0;
			if (!bOwned && OwnedWeapons < MaxWeapons && NewWeapon == INDEX_NONE)
			{
				NewWeapon = Index;
			}
			else if (bOwned && OwnedWeapon == INDEX_NONE)
			{
				OwnedWeapon = Index;
			}
		}
		if (static_cast<int32>(Choice.Rarity) > static_cast<int32>(Offer[Rarest].Rarity))
		{
			Rarest = Index;
		}
	}
	if (NewWeapon != INDEX_NONE)
	{
		return NewWeapon;
	}
	if (OwnedWeapon != INDEX_NONE)
	{
		return OwnedWeapon;
	}
	if (bCanReroll && Offer[Rarest].Rarity == EGSUpgradeRarity::Common)
	{
		return INDEX_NONE; // nothing but plain Common cards: try a reroll
	}
	return Rarest;
}

void UGSDebugLibrary::ScheduleAutoPickUpgrades(AGSGameMode* GameMode)
{
#if !UE_BUILD_SHIPPING
	if ((CVarAutoPickUpgrades.GetValueOnGameThread() == 0 && !GSAutoPlay::IsEnabled()) || !GameMode || GAutoPickScheduled)
	{
		return;
	}
	// A frame later (the core ticker runs while the game is paused for the choice), outside the offer events.
	GAutoPickScheduled = true;
	TWeakObjectPtr<AGSGameMode> WeakGameMode(GameMode);
	FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([WeakGameMode](float) -> bool
	{
		GAutoPickScheduled = false;
		AGSGameMode* Mode = WeakGameMode.Get();
		const AGSGameState* GS = Mode ? Mode->GetGameState<AGSGameState>() : nullptr;
		if (!GS || (CVarAutoPickUpgrades.GetValueOnGameThread() == 0 && !GSAutoPlay::IsEnabled()))
		{
			return false;
		}
		const int32 MaxWeapons = Mode->GetUpgradePool() ? Mode->GetUpgradePool()->MaxWeapons : 3;
		for (APlayerState* BasePS : GS->PlayerArray)
		{
			AGSPlayerState* PS = Cast<AGSPlayerState>(BasePS);
			UGSUpgradeComponent* Upgrades = PS ? PS->GetUpgradeComponent() : nullptr;
			// Prompt 89: gs.Debug.AutoPlay 2 keeps the build fixed: the offers are dropped, not picked.
			if (Upgrades && Upgrades->HasOpenOffer() && GSAutoPlay::GetMode() == 2)
			{
				Upgrades->DropOffers(TEXT("gs.Debug.AutoPlay 2 (a fixed build)"));
				Mode->UpdateUpgradeChoicePause();
				continue;
			}
			// Every queued offer in turn (each pick opens the next); at most a few rerolls per offer.
			for (int32 Guard = 0; Upgrades && Upgrades->HasOpenOffer() && Guard < 1000; ++Guard)
			{
				const int32 Index = ChooseUpgradeForAutoPick(Upgrades->GetCurrentOffer(), Upgrades, MaxWeapons, Upgrades->GetRerollsLeft() > 0);
				if (Index == INDEX_NONE)
				{
					UE_LOG(LogBanditBaller, Log, TEXT("[upgrade] auto-pick (debug): reroll (%d left)"), Upgrades->GetRerollsLeft());
					if (!Mode->RerollUpgradeOffer(PS))
					{
						Mode->ChooseUpgrade(PS, 0);
					}
					continue;
				}
				const FGSUpgradeChoice Choice = Upgrades->GetCurrentOffer()[Index];
				UE_LOG(LogBanditBaller, Log, TEXT("[upgrade] auto-pick (debug): card %d, %s %s"), Index, *UGSUpgradeData::GetRarityName(Choice.Rarity),
					*GetNameSafe(Choice.Upgrade));
				Mode->ChooseUpgrade(PS, Index);
			}
		}
		return false; // one shot
	}));
#endif
}

int32 UGSDebugLibrary::GetStandardBuildLevel(const AGSGameMode* GameMode, int32 Round, int64* OutXP)
{
	const UGSCrowdSettings* Crowd = GameMode ? GameMode->GetCrowdSettings() : nullptr;
	const UGSXPCurve* Curve = GameMode ? GameMode->GetXPCurve() : nullptr;
	if (!Crowd || !Curve || !Crowd->GetType(0))
	{
		return 1;
	}
	double XP = 0.0;
	for (int32 R = 1; R < Round; ++R)
	{
		// Each type's share at the middle of its range (type 0 takes the rest), times its XP.
		double Rest = 1.0, PerGuard = 0.0;
		for (int32 T = 1; Crowd->GetType(T); ++T)
		{
			const FGSCrowdCopType* Type = Crowd->GetType(T);
			if (Type->MinRound <= R && Type->RoundShareMax > 0.f)
			{
				const double Share = 0.5 * (Type->RoundShareMin + FMath::Max(Type->RoundShareMin, Type->RoundShareMax));
				Rest -= Share;
				PerGuard += Share * Type->XPPerKill;
			}
		}
		PerGuard += FMath::Max(Rest, 0.0) * Crowd->GetType(0)->XPPerKill;
		XP += Crowd->GetCopsForRound(R) * PerGuard;
	}
	int32 Level = 1;
	while (Level < 100000 && static_cast<double>(Curve->GetTotalXPToReachLevel(Level + 1)) <= XP + KINDA_SMALL_NUMBER)
	{
		++Level;
	}
	if (OutXP)
	{
		*OutXP = static_cast<int64>(XP + 0.5);
	}
	return Level;
}

bool UGSDebugLibrary::StartStandardRound(AGSPlayerController* PC, int32 Round, float Seconds)
{
#if !UE_BUILD_SHIPPING
	AGSGameMode* GameMode = PC ? PC->GetWorld()->GetAuthGameMode<AGSGameMode>() : nullptr;
	AGSPlayerState* PS = PC ? PC->GetPlayerState<AGSPlayerState>() : nullptr;
	UGSUpgradeComponent* Upgrades = PS ? PS->GetUpgradeComponent() : nullptr;
	UAbilitySystemComponent* ASC = PS ? PS->GetAbilitySystemComponent() : nullptr;
	const UGSUpgradePool* Pool = GameMode ? GameMode->GetUpgradePool() : nullptr;
	if (!GameMode || !Upgrades || !ASC || !Pool || Round < 1)
	{
		UE_LOG(LogBanditBaller, Warning, TEXT("gs.Balance.StandardRound: only in a run (no GameMode, player, upgrades or pool)."));
		return false;
	}
	// The level, without its offers (the build below is the whole of its picks).
	int64 XP = 0;
	const int32 Level = GetStandardBuildLevel(GameMode, Round, &XP);
	Upgrades->ResetUpgrades();
	GameMode->SetPlayerLevelForDebug(PS, Level);
	Upgrades->DropOffers(TEXT("gs.Balance.StandardRound"));
	GameMode->UpdateUpgradeChoicePause();

	// A third of the picks to the three weapons (at least one each), the rest spread over the number cards.
	const int32 Picks = FMath::Max(Level - 1, 0);
	const int32 WeaponPicks = FMath::Max(3, FMath::RoundToInt(Picks / 3.f));
	const TCHAR* WeaponNames[] = { TEXT("Dynamite"), TEXT("RazorCards"), TEXT("BarbedWire") };
	TArray<FString> BuildText;
	for (int32 Index = 0; Index < 3; ++Index)
	{
		const UGSUpgradeData* Weapon = FindUpgradeData(WeaponNames[Index]);
		const int32 Count = WeaponPicks / 3 + (Index < WeaponPicks % 3 ? 1 : 0);
		int32 Granted = 0;
		for (int32 Pick = 0; Weapon && Pick < Count; ++Pick)
		{
			Granted += Upgrades->GrantUpgrade(Weapon, EGSUpgradeRarity::Common, TEXT("StandardBuild")) ? 1 : 0;
		}
		BuildText.Add(FString::Printf(TEXT("%s x%d"), WeaponNames[Index], Granted));
	}
	TArray<const UGSUpgradeData*> Numbers;
	for (const UGSUpgradeData* Upgrade : Pool->Upgrades)
	{
		if (Upgrade && Upgrade->Category == EGSUpgradeCategory::StatBoost)
		{
			Numbers.Add(Upgrade);
		}
	}
	const int32 NumberPicks = FMath::Max(Picks - WeaponPicks, 0);
	for (int32 Index = 0; Index < Numbers.Num(); ++Index)
	{
		const int32 Count = NumberPicks / Numbers.Num() + (Index < NumberPicks % Numbers.Num() ? 1 : 0);
		int32 Granted = 0;
		for (int32 Pick = 0; Pick < Count; ++Pick)
		{
			Granted += Upgrades->GrantUpgrade(Numbers[Index], EGSUpgradeRarity::Common, TEXT("StandardBuild")) ? 1 : 0;
		}
		if (Granted > 0)
		{
			BuildText.Add(FString::Printf(TEXT("%s x%d"), *Numbers[Index]->GetName().Replace(TEXT("DA_Upgrade_"), TEXT("")), Granted));
		}
	}
	// God mode that still counts the damage taken: a pool of health nothing in a minute empties.
	ASC->SetNumericAttributeBase(UGSAttributeSet::GetMaxHealthAttribute(), 10000000.f);
	ASC->SetNumericAttributeBase(UGSAttributeSet::GetHealthAttribute(), ASC->GetNumericAttribute(UGSAttributeSet::GetMaxHealthAttribute()));

	UE_LOG(LogBanditBaller, Log, TEXT("[balance] standard build for round %d: level %d (%lld XP from the guards of rounds 1-%d), %d picks: %s; all Common; no items; MaxHealth %.0f"),
		Round, Level, XP, Round - 1, Picks, *FString::Join(BuildText, TEXT(", ")), ASC->GetNumericAttribute(UGSAttributeSet::GetMaxHealthAttribute()));
	GameMode->SetRound(Round);
	GameMode->SetRoundTimerPaused(false);
	StartBalanceWindow(PC, Seconds, FString::Printf(TEXT("standard round %d"), Round));
	return true;
#else
	return false;
#endif
}

void UGSDebugLibrary::StartBalanceWindow(AGSPlayerController* PC, float Seconds, const FString& Label)
{
#if !UE_BUILD_SHIPPING
	UWorld* World = PC ? PC->GetWorld() : nullptr;
	if (!World || !World->GetAuthGameMode<AGSGameMode>())
	{
		return;
	}
	struct FBalanceWindow
	{
		bool bStarted = false;
		double Start = 0.0;
		int32 StartRound = 0;
		int32 LightKills = 0;
		int32 SpecialKills = 0;
		int32 GuardsAlive = 0;
		float DamageTaken = 0.f;
		FGSNamedAmounts Taken;
		float Dealt[GSDamageSource::Num] = {};
		FTimerHandle Timer;
	};
	TSharedRef<FBalanceWindow> W = MakeShared<FBalanceWindow>();
	TWeakObjectPtr<UWorld> WeakWorld(World);
	const float Length = FMath::Max(Seconds, 1.f);
	World->GetTimerManager().SetTimer(W->Timer, FTimerDelegate::CreateLambda([W, WeakWorld, Length, Label]()
	{
		// Clearing the timer destroys this lambda and what it captured: keep them alive for the rest of this call.
		const TSharedRef<FBalanceWindow> Window = W;
		const FString WindowLabel = Label;
		UWorld* WindowWorld = WeakWorld.Get();
		AGSGameMode* GameMode = WindowWorld ? WindowWorld->GetAuthGameMode<AGSGameMode>() : nullptr;
		const AGSGameState* GS = GameMode ? GameMode->GetGameState<AGSGameState>() : nullptr;
		const UGSRunStats* Stats = GS ? GS->GetRunStats() : nullptr;
		const UGSCrowdSubsystem* Crowd = UGSCrowdSubsystem::Get(WindowWorld);
		if (!Stats || !Crowd || GS->GetRoundPhase() == EGSRoundPhase::GameOver)
		{
			if (WindowWorld)
			{
				WindowWorld->GetTimerManager().ClearTimer(Window->Timer);
			}
			return;
		}
		const double Now = WindowWorld->GetTimeSeconds();
		if (!Window->bStarted)
		{
			if (GS->GetRoundPhase() != EGSRoundPhase::Combat)
			{
				return; // from the round's Combat
			}
			Window->bStarted = true;
			Window->Start = Now;
			Window->StartRound = GS->GetRoundNumber();
			Window->LightKills = Stats->GetLightKills();
			Window->SpecialKills = Stats->GetSpecialKills();
			Window->GuardsAlive = Crowd->GetNumCops();
			Window->DamageTaken = Stats->GetDamageTaken();
			Window->Taken = Stats->GetDamageTakenBySource();
			FMemory::Memcpy(Window->Dealt, Stats->GetDamageDealtBySourceArray(), sizeof(Window->Dealt));
			UE_LOG(LogBanditBaller, Log, TEXT("[balance] %s: a %.0f s window starts in round %d"), *WindowLabel, Length, Window->StartRound);
			return;
		}
		if (Now - Window->Start < Length)
		{
			return;
		}
		WindowWorld->GetTimerManager().ClearTimer(Window->Timer);
		const float Secs = static_cast<float>(Now - Window->Start);
		const int32 Light = Stats->GetLightKills() - Window->LightKills;
		const int32 Special = Stats->GetSpecialKills() - Window->SpecialKills;
		const int32 Alive = Crowd->GetNumCops();
		const int32 Arrived = Light + Alive - Window->GuardsAlive;
		FGSNamedAmounts Taken;
		const FGSNamedAmounts& NowTaken = Stats->GetDamageTakenBySource();
		for (int32 Index = 0; Index < NowTaken.Names.Num(); ++Index)
		{
			const float Delta = NowTaken.Amounts[Index] - Window->Taken.Get(NowTaken.Names[Index]);
			if (Delta > 0.f)
			{
				Taken.Add(FString::Printf(TEXT("%s %.1f/s"), *NowTaken.Names[Index], Delta / Secs), Delta);
			}
		}
		float Dealt[GSDamageSource::Num] = {};
		for (int32 Index = 0; Index < GSDamageSource::Num; ++Index)
		{
			Dealt[Index] = Stats->GetDamageDealtBySourceArray()[Index] - Window->Dealt[Index];
		}
		TArray<FString> Open;
		for (const int32 Round : Stats->GetOpenRounds())
		{
			Open.Add(FString::FromInt(Round));
		}
		const float TakenTotal = Stats->GetDamageTaken() - Window->DamageTaken;
		UE_LOG(LogBanditBaller, Log, TEXT("[balance] %s: %.1f s from round %d to round %d (open now: %s) | kills %.2f/s (guards %d, specials %d) | guards arriving %.2f/s (%d) | alive at the end: %d guards, %d specials | damage taken %.1f/s (%.0f: %s) | damage dealt %.0f (%s), gun %.0f%%, automatic weapons %.0f%%"),
			*WindowLabel, Secs, Window->StartRound, GS->GetRoundNumber(), Open.IsEmpty() ? TEXT("none") : *FString::Join(Open, TEXT(", ")), (Light + Special) / Secs, Light, Special,
			Arrived / Secs, Arrived, Alive, GameMode->GetWaveDirector() ? GameMode->GetWaveDirector()->GetAlive() : 0, TakenTotal / Secs, TakenTotal, *Taken.Describe(),
			UGSRunStats::SumDamage(Dealt), *Stats->DescribeDamageBySource(Dealt), UGSRunStats::GetGunShare(Dealt) * 100.f, UGSRunStats::GetAutoWeaponShare(Dealt) * 100.f);
	}), 0.1f, /*bLoop*/ true);
#endif
}

FGSUpgradeOfferSimulation UGSDebugLibrary::SimulateUpgradeOffers(int32 Count, int32 Seed)
{
	return SimulateUpgradeOffersOwning(Count, Seed, TArray<FString>());
}

FString UGSDebugLibrary::DescribeRefPose(USkeletalMesh* Mesh, const TArray<FName>& Bones, int32 MaxBones)
{
	if (!Mesh)
	{
		return TEXT("No mesh");
	}
	const FReferenceSkeleton& RefSkeleton = Mesh->GetRefSkeleton();
	const TArray<FTransform>& Pose = RefSkeleton.GetRefBonePose();
	TArray<FString> Lines;
	Lines.Add(FString::Printf(TEXT("%s: %d bones, skeleton %s"), *Mesh->GetName(), RefSkeleton.GetNum(),
		Mesh->GetSkeleton() ? *Mesh->GetSkeleton()->GetName() : TEXT("none")));
	for (int32 Index = 0; Index < RefSkeleton.GetNum(); ++Index)
	{
		const FName Name = RefSkeleton.GetBoneName(Index);
		if (Bones.Num() > 0 ? !Bones.Contains(Name) : (MaxBones > 0 && Index >= MaxBones))
		{
			continue;
		}
		const FTransform& Local = Pose[Index];
		const FTransform Component = GSMeshAttachments::GetRefPoseComponentTransform(Mesh, Name);
		const FRotator Rot = Local.Rotator();
		Lines.Add(FString::Printf(TEXT("%s (parent %s): local T(%.2f, %.2f, %.2f) R(p %.1f, y %.1f, r %.1f) S(%.3f, %.3f, %.3f) | component T(%.2f, %.2f, %.2f)"),
			*Name.ToString(), *RefSkeleton.GetBoneName(FMath::Max(RefSkeleton.GetParentIndex(Index), 0)).ToString(),
			Local.GetLocation().X, Local.GetLocation().Y, Local.GetLocation().Z, Rot.Pitch, Rot.Yaw, Rot.Roll,
			Local.GetScale3D().X, Local.GetScale3D().Y, Local.GetScale3D().Z,
			Component.GetLocation().X, Component.GetLocation().Y, Component.GetLocation().Z));
	}
	return FString::Join(Lines, TEXT("\n"));
}

FGSUpgradeOfferSimulation UGSDebugLibrary::SimulateUpgradeOffersOwning(int32 Count, int32 Seed, const TArray<FString>& OwnedUpgrades)
{
	FGSUpgradeOfferSimulation Result;
	Result.Seed = Seed;
	TSet<const UGSUpgradeData*> Owned;
	for (const FString& Name : OwnedUpgrades)
	{
		if (const UGSUpgradeData* Upgrade = FindUpgradeData(Name))
		{
			Owned.Add(Upgrade);
			Result.Owned.Add(Upgrade->GetName());
		}
		else
		{
			UE_LOG(LogBanditBaller, Warning, TEXT("SimulateUpgradeOffers: unknown upgrade '%s' (not counted as owned)."), *Name);
		}
	}

	const TArray<FAssetData> Pools = GSDebug::GetAssetsOfClass(UGSUpgradePool::StaticClass());
	const UGSUpgradePool* Pool = Pools.Num() > 0 ? Cast<UGSUpgradePool>(Pools[0].GetAsset()) : nullptr;
	if (!Pool)
	{
		UE_LOG(LogBanditBaller, Warning, TEXT("SimulateUpgradeOffers: no UGSUpgradePool asset found."));
		return Result;
	}
	Result.Pool = Pool->GetName();
	Result.ChoicesPerOffer = Pool->ChoicesPerOffer;

	// Every rarity, category and pooled upgrade starts at 0, so ones that never come up are reported too.
	auto CategoryKey = [](const UGSUpgradeData* Upgrade) { return Upgrade->GetCategoryName(); };
	for (const EGSUpgradeRarity Rarity : UGSUpgradePool::GetAllRarities())
	{
		Result.RarityChoices.Add(UGSUpgradeData::GetRarityName(Rarity), 0);
		Result.RarityOffers.Add(UGSUpgradeData::GetRarityName(Rarity), 0);
	}
	for (const UGSUpgradeData* Upgrade : Pool->Upgrades)
	{
		if (Upgrade)
		{
			Result.UpgradeOffers.Add(Upgrade->GetName(), 0);
			Result.UpgradeChoices.Add(Upgrade->GetName(), 0);
			Result.CategoryChoices.Add(CategoryKey(Upgrade), 0);
			Result.CategoryOffers.Add(CategoryKey(Upgrade), 0);
			for (const EGSUpgradeRarity Rarity : UGSUpgradePool::GetAllRarities())
			{
				Result.CategoryRarityChoices.Add(CategoryKey(Upgrade) + TEXT(" / ") + UGSUpgradeData::GetRarityName(Rarity), 0);
			}
		}
	}

	// A private stream: the run stream is never touched.
	FRandomStream Stream(Seed);
	for (int32 OfferIndex = 0; OfferIndex < FMath::Max(Count, 0); ++OfferIndex)
	{
		const TArray<FGSUpgradeChoice> Offer = Pool->RollOffer(Stream, [&Owned](const UGSUpgradeData* Upgrade) { return Owned.Contains(Upgrade) ? 1 : 0; });
		++Result.Offers;
		Result.TotalChoices += Offer.Num();
		Result.ShortOffers += Offer.Num() < Pool->ChoicesPerOffer ? 1 : 0;

		TSet<EGSUpgradeRarity> RaritiesInOffer;
		TSet<FString> CategoriesInOffer;
		for (const FGSUpgradeChoice& Choice : Offer)
		{
			const FString Category = CategoryKey(Choice.Upgrade);
			++Result.UpgradeOffers.FindOrAdd(Choice.Upgrade->GetName()); // at most once per offer (cards differ)
			++Result.UpgradeChoices.FindOrAdd(Choice.Upgrade->GetName());
			++Result.RarityChoices.FindOrAdd(UGSUpgradeData::GetRarityName(Choice.Rarity));
			++Result.CategoryChoices.FindOrAdd(Category);
			++Result.CategoryRarityChoices.FindOrAdd(Category + TEXT(" / ") + UGSUpgradeData::GetRarityName(Choice.Rarity));
			RaritiesInOffer.Add(Choice.Rarity);
			CategoriesInOffer.Add(Category);
		}
		for (const EGSUpgradeRarity Rarity : RaritiesInOffer)
		{
			++Result.RarityOffers.FindOrAdd(UGSUpgradeData::GetRarityName(Rarity));
		}
		for (const FString& Category : CategoriesInOffer)
		{
			++Result.CategoryOffers.FindOrAdd(Category);
		}
	}
	return Result;
}

FString UGSDebugLibrary::ToSpawnName(const FText& DisplayName)
{
	return DisplayName.ToString().Replace(TEXT(" "), TEXT(""));
}

UGSEnemyData* UGSDebugLibrary::FindEnemyDataBySpawnName(const FString& Name)
{
	const FString Wanted = Name.TrimStartAndEnd();
	if (Wanted.StartsWith(TEXT("DA_"), ESearchCase::IgnoreCase))
	{
		return FindEnemyData(Wanted); // a full asset name still works
	}
	const FString WantedSpawnName = Wanted.Replace(TEXT(" "), TEXT(""));
	for (const FAssetData& Asset : GSDebug::GetAssetsOfClass(UGSEnemyData::StaticClass()))
	{
		UGSEnemyData* Data = Cast<UGSEnemyData>(Asset.GetAsset());
		if (Data && !WantedSpawnName.IsEmpty() && ToSpawnName(Data->DisplayName).Equals(WantedSpawnName, ESearchCase::IgnoreCase))
		{
			return Data;
		}
	}
	return nullptr;
}

TArray<FString> UGSDebugLibrary::GetSpawnNames(const UObject* WorldContextObject)
{
	TArray<FString> Names;
	TSet<FString> CrowdNames;
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	const AGSGameMode* GameMode = World ? World->GetAuthGameMode<AGSGameMode>() : nullptr;
	if (const UGSCrowdSettings* Crowd = GameMode ? GameMode->GetCrowdSettings() : nullptr)
	{
		for (const FGSCrowdCopType& Type : Crowd->Types)
		{
			CrowdNames.Add(ToSpawnName(Type.DisplayName));
			Names.Add(ToSpawnName(Type.DisplayName) + TEXT(" (light)"));
		}
	}
	// A full enemy whose name a crowd type has (the full Bouncer and Runner) is spawned by its asset name.
	TArray<FString> Full;
	for (const FAssetData& Asset : GSDebug::GetAssetsOfClass(UGSEnemyData::StaticClass()))
	{
		if (const UGSEnemyData* Data = Cast<UGSEnemyData>(Asset.GetAsset()))
		{
			const FString SpawnName = ToSpawnName(Data->DisplayName);
			Full.Add(CrowdNames.Contains(SpawnName) ? Asset.AssetName.ToString() : SpawnName);
		}
	}
	Full.Sort();
	Names.Append(Full);
	return Names;
}

TArray<FString> UGSDebugLibrary::GetEnemyDataNames()
{
	return GSDebug::GetAssetNames(UGSEnemyData::StaticClass());
}

TArray<FString> UGSDebugLibrary::GetWeaponDataNames()
{
	return GSDebug::GetAssetNames(UGSWeaponData::StaticClass());
}

AGSPlayerController* UGSDebugLibrary::GetFirstPlayer(const UObject* WorldContextObject)
{
	UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	World = FindGameWorld(World);
	return World ? Cast<AGSPlayerController>(World->GetFirstPlayerController()) : nullptr;
}

// ---------------------------------------------------------------------------
// Server-side operations
// ---------------------------------------------------------------------------

TArray<AGSEnemyCharacter*> UGSDebugLibrary::SpawnEnemiesAround(AGSPlayerController* PC, UGSEnemyData* EnemyData, int32 Count)
{
	TArray<AGSEnemyCharacter*> Spawned;
#if !UE_BUILD_SHIPPING
	UGSRunStats::NoteCheat(PC, TEXT("gs.Spawn"), false); // Prompt 89: the run log's cheats
	if (!GSDebug::CheckAuthority(PC, TEXT("gs.Spawn")) || !EnemyData || Count <= 0)
	{
		return Spawned;
	}

	// Enemies only exist in the town; the Market District is a safe area.
	const AGSGameState* GameState = PC->GetWorld()->GetGameState<AGSGameState>();
	if (GameState && GameState->GetCurrentArea() != EGSArea::Town)
	{
		UE_LOG(LogBanditBaller, Warning, TEXT("gs.Spawn: refused, the party is in the Market District (enemies only spawn in town)."));
		return Spawned;
	}

	UWorld* World = PC->GetWorld();
	const APawn* Center = PC->GetPawn();
	const FVector Origin = Center ? Center->GetActorLocation() : FVector::ZeroVector;

	// Same location rules as round spawns (ring, NavMesh, reachable, spacing, off-screen, fallback).
	FGSSpawnSearchStats Stats;
	const TArray<FGSSpawnPoint> Points = UGSSpawnLocationFinder::FindSpawnLocations(PC, FMath::Min(Count, 200), &Stats,
		EnemyData->SpawnRingMin, EnemyData->SpawnRingMax); // a type's own ring (the Sniper's 30-45 m)
	for (const FGSSpawnPoint& Point : Points)
	{
		if (AGSEnemyCharacter* Enemy = AGSEnemyCharacter::SpawnEnemy(World, EnemyData, Point.Location, Origin))
		{
			Spawned.Add(Enemy);
		}
	}

	UE_LOG(LogBanditBaller, Log, TEXT("gs.Spawn: spawned %d x %s around %s at %s (%d ring, %d fallback)"),
		Spawned.Num(), *EnemyData->GetName(), *GetNameSafe(Center), *Origin.ToCompactString(), Stats.Ring, Stats.Fallback);
#endif
	return Spawned;
}

int32 UGSDebugLibrary::KillAllEnemies(AGSPlayerController* PC)
{
	int32 Killed = 0;
#if !UE_BUILD_SHIPPING
	UGSRunStats::NoteCheat(PC, TEXT("gs.KillAll"), false); // Prompt 89: the run log's cheats
	if (!GSDebug::CheckAuthority(PC, TEXT("gs.KillAll")))
	{
		return 0;
	}

	UAbilitySystemComponent* SourceASC = GSDebug::GetPlayerASC(PC);
	TSubclassOf<UGameplayEffect> DamageEffect = PC->GetDebugDamageEffect();
	if (!SourceASC || !DamageEffect)
	{
		UE_LOG(LogBanditBaller, Warning, TEXT("gs.KillAll: missing player ASC or DebugDamageEffect on %s"), *GetNameSafe(PC));
		return 0;
	}

	TArray<AGSEnemyCharacter*> Targets;
	for (TActorIterator<AGSEnemyCharacter> It(PC->GetWorld()); It; ++It)
	{
		if (GSDebug::IsAlive(**It))
		{
			Targets.Add(*It);
		}
	}

	for (AGSEnemyCharacter* Enemy : Targets)
	{
		UAbilitySystemComponent* TargetASC = Enemy->GetAbilitySystemComponent();
		if (!TargetASC)
		{
			continue;
		}
		// Through GE_Damage so the normal death flow (and OnEnemyKilled credit) runs.
		const float Lethal = TargetASC->GetNumericAttribute(UGSAttributeSet::GetMaxHealthAttribute()) * 10.f + 1000.f;
		FGameplayEffectSpecHandle Spec = SourceASC->MakeOutgoingSpec(DamageEffect, 1.f, SourceASC->MakeEffectContext());
		if (Spec.IsValid())
		{
			Spec.Data->SetSetByCallerMagnitude(GSGameplayTags::Data_Damage, Lethal);
			SourceASC->ApplyGameplayEffectSpecToTarget(*Spec.Data, TargetASC);
			++Killed;
		}
	}

	// Prompt 61g: the crowd's light cops too, as the player's kills.
	int32 CopsKilled = 0;
	if (UGSCrowdSubsystem* Crowd = UGSCrowdSubsystem::Get(PC))
	{
		CopsKilled = Crowd->KillAllCops(PC->GetPawn() ? static_cast<AActor*>(PC->GetPawn()) : SourceASC->GetOwnerActor());
		Killed += CopsKilled;
	}
	UE_LOG(LogBanditBaller, Log, TEXT("gs.KillAll: killed %d enemies (%d of them light cops)"), Killed, CopsKilled);
#endif
	return Killed;
}

bool UGSDebugLibrary::SetGodMode(AGSPlayerController* PC, bool bEnabled)
{
#if !UE_BUILD_SHIPPING
	if (bEnabled) { UGSRunStats::NoteCheat(PC, TEXT("gs.God"), false); } // Prompt 89: the run log's cheats
	UAbilitySystemComponent* ASC = GSDebug::GetPlayerASC(PC);
	if (!GSDebug::CheckAuthority(PC, TEXT("gs.God")) || !ASC)
	{
		return false;
	}

	// One loose-tag count of our own, so dash i-frames adding/removing theirs don't interfere.
	if (bEnabled != PC->IsDebugGodMode())
	{
		if (bEnabled)
		{
			ASC->AddLooseGameplayTag(GSGameplayTags::State_Invulnerable);
		}
		else
		{
			ASC->RemoveLooseGameplayTag(GSGameplayTags::State_Invulnerable);
		}
		PC->SetDebugGodMode(bEnabled);
	}
	UE_LOG(LogBanditBaller, Log, TEXT("gs.God: %s for %s"), bEnabled ? TEXT("ON") : TEXT("OFF"), *GetNameSafe(PC->GetPawn()));
	return true;
#else
	return false;
#endif
}

bool UGSDebugLibrary::GiveWeaponTo(AGSPlayerController* PC, UGSWeaponData* WeaponData)
{
#if !UE_BUILD_SHIPPING
	UGSRunStats::NoteCheat(PC, TEXT("gs.GiveWeapon"), false); // Prompt 89: the run log's cheats
	if (!GSDebug::CheckAuthority(PC, TEXT("gs.GiveWeapon")) || !WeaponData)
	{
		return false;
	}
	const AGSCharacter* Character = Cast<AGSCharacter>(PC->GetPawn());
	UGSWeaponComponent* Weapons = Character ? Character->GetWeaponComponent() : nullptr;
	const bool bGiven = Weapons && Weapons->GiveWeapon(WeaponData);
	UE_LOG(LogBanditBaller, Log, TEXT("gs.GiveWeapon: %s %s"), *WeaponData->GetName(), bGiven ? TEXT("equipped") : TEXT("FAILED (no pawn/weapon component)"));
	return bGiven;
#else
	return false;
#endif
}

bool UGSDebugLibrary::SetAttributeOn(AGSPlayerController* PC, const FString& AttributeName, float Value)
{
#if !UE_BUILD_SHIPPING
	UGSRunStats::NoteCheat(PC, TEXT("gs.SetAttr"), false); // Prompt 89: the run log's cheats
	UAbilitySystemComponent* ASC = GSDebug::GetPlayerASC(PC);
	if (!GSDebug::CheckAuthority(PC, TEXT("gs.SetAttr")) || !ASC)
	{
		return false;
	}

	const FGameplayAttribute Attribute = GSDebug::FindAttribute(AttributeName);
	if (!Attribute.IsValid())
	{
		TArray<FString> Names;
		for (TFieldIterator<FProperty> It(UGSAttributeSet::StaticClass()); It; ++It)
		{
			if (FGameplayAttribute::IsGameplayAttributeDataProperty(*It))
			{
				Names.Add(It->GetName());
			}
		}
		UE_LOG(LogBanditBaller, Warning, TEXT("gs.SetAttr: unknown attribute '%s'. Known: %s"), *AttributeName, *FString::Join(Names, TEXT(", ")));
		return false;
	}

	ASC->SetNumericAttributeBase(Attribute, Value);
	UE_LOG(LogBanditBaller, Log, TEXT("gs.SetAttr: %s = %.2f (current %.2f)"), *Attribute.GetName(), Value, ASC->GetNumericAttribute(Attribute));
	return true;
#else
	return false;
#endif
}

TMap<FString, float> UGSDebugLibrary::GetAttributesOf(const AGSPlayerController* PC)
{
	TMap<FString, float> Result;
	const UAbilitySystemComponent* ASC = GSDebug::GetPlayerASC(PC);
	if (!ASC)
	{
		return Result;
	}

	for (TFieldIterator<FProperty> It(UGSAttributeSet::StaticClass()); It; ++It)
	{
		if (FGameplayAttribute::IsGameplayAttributeDataProperty(*It))
		{
			Result.Add(It->GetName(), ASC->GetNumericAttribute(FGameplayAttribute(*It)));
		}
	}

	if (const AGSCharacter* Character = Cast<AGSCharacter>(PC->GetPawn()))
	{
		if (const UGSWeaponComponent* Weapons = Character->GetWeaponComponent())
		{
			Result.Add(TEXT("Ammo"), static_cast<float>(Weapons->GetCurrentAmmo()));
		}
	}
	if (const UGSProfileSubsystem* Profile = UGSProfileSubsystem::Get(PC))
	{
		Result.Add(TEXT("Cash"), static_cast<float>(Profile->GetCash())); // banked cash (profile)
	}
	if (const AGSPlayerState* CashPS = PC->GetPlayerState<AGSPlayerState>())
	{
		Result.Add(TEXT("RunCash"), static_cast<float>(CashPS->GetRunCash())); // Prompt 77
	}
	if (const AGSPlayerState* PS = PC->GetPlayerState<AGSPlayerState>())
	{
		if (const UGSProgressionComponent* Progression = PS->GetProgressionComponent())
		{
			Result.Add(TEXT("Level"), static_cast<float>(Progression->GetLevel()));
			Result.Add(TEXT("XP"), static_cast<float>(Progression->GetCurrentXP()));
			Result.Add(TEXT("XPForNextLevel"), static_cast<float>(Progression->GetXPForNextLevel()));
			Result.Add(TEXT("TotalXP"), static_cast<float>(Progression->GetTotalXP()));
		}
		if (const UGSComboComponent* Combo = PS->GetComboComponent())
		{
			Result.Add(TEXT("Combo"), static_cast<float>(Combo->GetComboCount()));
			Result.Add(TEXT("ComboMultiplier"), Combo->GetCashMultiplier());
			Result.Add(TEXT("ComboTimeLeft"), Combo->GetTimeRemaining());
		}
	}
	Result.Add(TEXT("God"), PC->IsDebugGodMode() ? 1.f : 0.f);
	Result.Add(TEXT("Invulnerable"), ASC->HasMatchingGameplayTag(GSGameplayTags::State_Invulnerable) ? 1.f : 0.f);
	Result.Add(TEXT("Dead"), ASC->HasMatchingGameplayTag(GSGameplayTags::State_Dead) ? 1.f : 0.f);
	return Result;
}

void UGSDebugLibrary::ExecuteDebugCommand(AGSPlayerController* PC, const FString& Command, const TArray<FString>& Args)
{
#if !UE_BUILD_SHIPPING
	if (!GSDebug::CheckAuthority(PC, *Command))
	{
		return;
	}
	// Prompt 89: a command that changes play is named in the run's log ("CHEATS USED").
	if (const FString CheatName = GSRunLog::GetCheatName(Command, Args); !CheatName.IsEmpty())
	{
		UGSRunStats::NoteCheat(PC, CheatName);
	}

	if (Command == TEXT("BalanceStandardRound"))
	{
		const int32 Round = Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 0;
		if (Round < 1)
		{
			UE_LOG(LogBanditBaller, Warning, TEXT("Usage: gs.Balance.StandardRound <Round> [Seconds=60]"));
			return;
		}
		StartStandardRound(PC, Round, Args.Num() > 1 ? FCString::Atof(*Args[1]) : 60.f);
		return;
	}
	if (Command == TEXT("BalanceWindow"))
	{
		StartBalanceWindow(PC, Args.Num() > 0 ? FCString::Atof(*Args[0]) : 60.f, TEXT("gs.Balance.Window"));
		return;
	}

	if (Command == TEXT("Spawn"))
	{
		if (Args.Num() < 1)
		{
			UE_LOG(LogBanditBaller, Warning, TEXT("Usage: gs.Spawn <Name> [Count=1] (locations from UGSSpawnLocationFinder). Names: %s"), *FString::Join(GetSpawnNames(PC), TEXT(", ")));
			return;
		}
		const int32 Count = Args.Num() > 1 ? FCString::Atoi(*Args[1]) : 1;
		// Prompt 61h / 66e: the on-screen names of the crowd's types (Bouncer, Runner) spawn light ones; a full enemy comes by
		// its on-screen name (ArmedGuard, Shield) or its asset name (gs.Spawn DA_Enemy_BeatCop for the full Bouncer).
		const AGSGameMode* CrowdGameMode = PC->GetWorld()->GetAuthGameMode<AGSGameMode>();
		const UGSCrowdSettings* CrowdSettings = CrowdGameMode ? CrowdGameMode->GetCrowdSettings() : nullptr;
		const int32 CrowdType = CrowdSettings ? CrowdSettings->FindTypeBySpawnName(Args[0]) : INDEX_NONE;
		if (CrowdType != INDEX_NONE)
		{
			if (UGSCrowdSubsystem* Crowd = UGSCrowdSubsystem::Get(PC))
			{
				Crowd->SpawnCopsOfType(PC, CrowdType, Count);
			}
			return;
		}
		UGSEnemyData* Data = FindEnemyDataBySpawnName(Args[0]);
		if (!Data)
		{
			UE_LOG(LogBanditBaller, Warning, TEXT("gs.Spawn: unknown enemy '%s'. Names: %s"), *Args[0], *FString::Join(GetSpawnNames(PC), TEXT(", ")));
			return;
		}
		SpawnEnemiesAround(PC, Data, Count);
	}
	else if (Command == TEXT("God"))
	{
		const bool bEnable = Args.Num() > 0 ? Args[0].ToBool() : !PC->IsDebugGodMode();
		SetGodMode(PC, bEnable);
	}
	else if (Command == TEXT("KillAll"))
	{
		KillAllEnemies(PC);
	}
	else if (Command == TEXT("GiveWeapon"))
	{
		UGSWeaponData* Data = Args.Num() > 0 ? FindWeaponData(Args[0]) : nullptr;
		if (!Data)
		{
			UE_LOG(LogBanditBaller, Warning, TEXT("Usage: gs.GiveWeapon <WeaponDataName>. Weapons: %s"), *FString::Join(GetWeaponDataNames(), TEXT(", ")));
			return;
		}
		GiveWeaponTo(PC, Data);
	}
	else if (Command == TEXT("SetAttr"))
	{
		if (Args.Num() < 2)
		{
			UE_LOG(LogBanditBaller, Warning, TEXT("Usage: gs.SetAttr <Health|MaxHealth|MoveSpeed|Damage|FireRate|PickupRadius|XPGain|ReloadSpeed> <Value>"));
			return;
		}
		SetAttributeOn(PC, Args[0], FCString::Atof(*Args[1]));
	}
	else if (Command == TEXT("RunAddCash"))
	{
		// Prompt 77: run cash (the bank is gs.Profile.AddCash). Not counted as cash earned in run stats.
		AGSPlayerState* PS = PC->GetPlayerState<AGSPlayerState>();
		const int32 Value = Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 0;
		if (!PS || !PC->GetWorld()->GetAuthGameMode<AGSGameMode>())
		{
			UE_LOG(LogBanditBaller, Warning, TEXT("gs.Run.AddCash: only in a run."));
		}
		else if (Value <= 0)
		{
			UE_LOG(LogBanditBaller, Warning, TEXT("Usage: gs.Run.AddCash <N> (N > 0)"));
		}
		else if (PS->AddRunCash(Value, TEXT("Debug")))
		{
			UE_LOG(LogBanditBaller, Log, TEXT("gs.Run.AddCash: +%d -> run cash %d"), Value, PS->GetRunCash());
		}
	}
	else if (Command == TEXT("XPAdd") || Command == TEXT("XPSetLevel"))
	{
		AGSGameMode* GameMode = PC->GetWorld()->GetAuthGameMode<AGSGameMode>();
		AGSPlayerState* PS = PC->GetPlayerState<AGSPlayerState>();
		if (!GameMode || !PS)
		{
			UE_LOG(LogBanditBaller, Warning, TEXT("gs.XP.*: no AGSGameMode / player state on the server."));
			return;
		}
		const int32 Value = Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 0;
		if (Command == TEXT("XPAdd"))
		{
			if (Value <= 0)
			{
				UE_LOG(LogBanditBaller, Warning, TEXT("Usage: gs.XP.Add <N> (N > 0, raw XP, XPGain not applied)"));
				return;
			}
			GameMode->AwardXP(PS, static_cast<float>(Value), /*bApplyXPGain*/ false);
		}
		else
		{
			if (Value < 1)
			{
				UE_LOG(LogBanditBaller, Warning, TEXT("Usage: gs.XP.SetLevel <N> (N >= 1; levels are endless)"));
				return;
			}
			GameMode->SetPlayerLevelForDebug(PS, Value);
		}
	}
	else if (Command == TEXT("HealthOrbSpawn"))
	{
		AGSGameMode* GameMode = PC->GetWorld()->GetAuthGameMode<AGSGameMode>();
		const int32 Count = Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 1;
		if (!GameMode || Count < 1)
		{
			UE_LOG(LogBanditBaller, Warning, TEXT("Usage: gs.HealthOrb.Spawn [Count=1] (in a run; drops health orbs around the player)"));
			return;
		}
		const int32 Dropped = GameMode->SpawnHealthOrbsForDebug(PC, Count);
		UE_LOG(LogBanditBaller, Log, TEXT("gs.HealthOrb.Spawn: %d health orb(s) dropped around the player."), Dropped);
	}
	else if (Command == TEXT("MolotovPatches"))
	{
		const AGSCharacter* Character = Cast<AGSCharacter>(PC->GetPawn());
		UGSMolotovComponent* Molotov = Character ? Character->GetMolotov() : nullptr;
		const int32 Count = Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 4;
		if (!Molotov || !Molotov->GetSettings() || Count < 1)
		{
			UE_LOG(LogBanditBaller, Warning, TEXT("Usage: gs.Molotov.Patches [Count=4] (in a run; lights fire patches 4 m around the player at the current Molotov power)"));
			return;
		}
		const int32 Lit = Molotov->SpawnPatchesForDebug(Count);
		UE_LOG(LogBanditBaller, Log, TEXT("gs.Molotov.Patches: %d patch(es) lit around the player (radius %.0f cm, %.2f per burn)."), Lit,
			Molotov->GetPatchRadius(), Molotov->GetBurnDamage());
	}
	else if (Command == TEXT("UpgradeGrant"))
	{
		if (Args.Num() < 1)
		{
			UE_LOG(LogBanditBaller, Warning, TEXT("Usage: gs.Upgrade.Grant <UpgradeName> [Count=1] [Rarity=Common]. Upgrades: %s"), *FString::Join(GetUpgradeDataNames(), TEXT(", ")));
			return;
		}
		// [Count] and [Rarity] are both optional: "Damage 3 Epic", "Damage Epic", "Damage 3".
		int32 Count = 1;
		EGSUpgradeRarity Rarity = EGSUpgradeRarity::Common;
		for (int32 Index = 1; Index < Args.Num(); ++Index)
		{
			if (Args[Index].IsNumeric())
			{
				Count = FCString::Atoi(*Args[Index]);
			}
			else if (!UGSUpgradeData::ParseRarity(Args[Index], Rarity))
			{
				UE_LOG(LogBanditBaller, Warning, TEXT("gs.Upgrade.Grant: '%s' is no rarity (Common, Rare, Epic, Legendary)."), *Args[Index]);
				return;
			}
		}
		GrantUpgradeTo(PC, Args[0], Count, Rarity);
	}
	else if (Command == TEXT("UpgradeList"))
	{
		ListUpgrades(PC);
	}
	else if (Command == TEXT("ItemGrant"))
	{
		EGSUpgradeRarity Rarity = EGSUpgradeRarity::Common;
		if (Args.Num() < 1 || (Args.Num() > 1 && !UGSUpgradeData::ParseRarity(Args[1], Rarity)))
		{
			UE_LOG(LogBanditBaller, Warning, TEXT("Usage: gs.Item.Grant <ItemName> [Rarity=Common] (Common, Rare, Epic, Legendary; a Legendary-only item defaults to Legendary). gs.Item.List lists the items."));
			return;
		}
		if (Args.Num() == 1)
		{
			// No rarity given: an item that comes only as Legendary (Second Wind) is granted as one.
			const AGSGameMode* GameMode = PC ? PC->GetWorld()->GetAuthGameMode<AGSGameMode>() : nullptr;
			const UGSUpgradeData* Item = GameMode && GameMode->GetItemPool() ? GameMode->GetItemPool()->FindItem(Args[0]) : nullptr;
			Rarity = Item && Item->bLegendaryOnly ? EGSUpgradeRarity::Legendary : Rarity;
		}
		GrantItemTo(PC, Args[0], Rarity);
	}
	else if (Command == TEXT("ItemList"))
	{
		ListItems(PC);
	}
	else if (Command == TEXT("SlotsShow"))
	{
		ShowSlotMachines(PC, Args.Num() > 0 ? FCString::Atoi(*Args[0]) : -1);
	}
	else if (Command == TEXT("SlotsSpin"))
	{
		if (Args.Num() < 1)
		{
			UE_LOG(LogBanditBaller, Warning, TEXT("Usage: gs.Slots.Spin <low|mid|high> [Count=1]"));
			return;
		}
		SpinNearestSlotMachine(PC, Args[0], Args.Num() > 1 ? FMath::Max(FCString::Atoi(*Args[1]), 1) : 1);
	}
	else if (Command == TEXT("BlackjackShow"))
	{
		ShowBlackjackTables(PC, Args.Num() > 0 ? FCString::Atoi(*Args[0]) : -1);
	}
	else if (Command == TEXT("BlackjackDeck"))
	{
		SetBlackjackDeck(FString::Join(Args, TEXT(" ")));
	}
	else if (Command == TEXT("BookieShow"))
	{
		ShowBookies(PC, Args.Num() > 0 ? FCString::Atoi(*Args[0]) : -1);
	}
	else if (Command == TEXT("BookieTake"))
	{
		TakeNearestBookieBet(PC, Args.Num() > 0 ? Args[0] : FString(TEXT("easy")));
	}
	else if (Command == TEXT("BookieFinish"))
	{
		FinishBookieBet(PC, Args.Num() == 0 || !Args[0].Equals(TEXT("lose"), ESearchCase::IgnoreCase));
	}
	else if (Command == TEXT("PokerShow"))
	{
		ShowPoker(PC, Args.Num() > 0 ? FCString::Atoi(*Args[0]) : -1);
	}
	else if (Command == TEXT("PokerGive"))
	{
		GivePokerCard(PC, Args.Num() > 0 ? Args[0] : FString());
	}
	else if (Command == TEXT("PokerHandIn"))
	{
		HandInPokerNow(PC);
	}
	else if (Command == TEXT("RouletteShow"))
	{
		ShowRoulette(PC);
	}
	else if (Command == TEXT("RouletteSpin"))
	{
		SpinRoulette(PC, Args.Num() > 0 && Args[0].IsNumeric() ? FCString::Atoi(*Args[0]) : INDEX_NONE);
	}
	else if (Command == TEXT("UpgradeOffer") || Command == TEXT("UpgradeChoose") || Command == TEXT("UpgradeReroll") || Command == TEXT("UpgradeBanish"))
	{
		AGSGameMode* GameMode = PC->GetWorld()->GetAuthGameMode<AGSGameMode>();
		AGSPlayerState* PS = PC->GetPlayerState<AGSPlayerState>();
		if (!GameMode || !PS)
		{
			UE_LOG(LogBanditBaller, Warning, TEXT("gs.Upgrade.*: no AGSGameMode / player state on the server."));
			return;
		}
		if (Command == TEXT("UpgradeOffer"))
		{
			GameMode->QueueUpgradeOfferForDebug(PS);
		}
		else if (Command == TEXT("UpgradeChoose"))
		{
			if (Args.Num() < 1 || !Args[0].IsNumeric())
			{
				UE_LOG(LogBanditBaller, Warning, TEXT("Usage: gs.Upgrade.Choose <0-2>"));
				return;
			}
			GameMode->ChooseUpgrade(PS, FCString::Atoi(*Args[0]));
		}
		else if (Command == TEXT("UpgradeBanish"))
		{
			if (Args.Num() < 1 || !Args[0].IsNumeric())
			{
				UE_LOG(LogBanditBaller, Warning, TEXT("Usage: gs.Upgrade.Banish <card index 0-2>"));
				return;
			}
			GameMode->BanishUpgradeCard(PS, FCString::Atoi(*Args[0]));
		}
		else
		{
			GameMode->RerollUpgradeOffer(PS);
		}
		PrintUpgradeOffer(PC);
	}
	else if (Command == TEXT("MarketTeleport"))
	{
		// gs.Market.Teleport: leave the run for the hub map.
		AGSGameMode* GameMode = PC->GetWorld()->GetAuthGameMode<AGSGameMode>();
		if (!GameMode)
		{
			UE_LOG(LogBanditBaller, Warning, TEXT("gs.Market.Teleport: not in a run (already in the hub?)."));
			return;
		}
		GameMode->OpenHubMap();
	}
	else if (Command == TEXT("MarketReturn"))
	{
		// gs.Market.Return: start a run from the hub, as the Start Run portal does.
		AGSHubGameMode* Hub = PC->GetWorld()->GetAuthGameMode<AGSHubGameMode>();
		if (!Hub)
		{
			UE_LOG(LogBanditBaller, Warning, TEXT("gs.Market.Return: not in the hub (already in a run?)."));
			return;
		}
		Hub->StartRun(PC);
	}
	else if (Command == TEXT("RunSeed"))
	{
		// In the hub: choose the next run's seed (the portal passes it on).
		if (AGSHubGameMode* Hub = PC->GetWorld()->GetAuthGameMode<AGSHubGameMode>())
		{
			if (Args.Num() < 1)
			{
				UE_LOG(LogBanditBaller, Log, TEXT("gs.Run.Seed: the next run uses %s. Usage: gs.Run.Seed <N> (0 = random)."),
					Hub->GetNextRunSeed() > 0 ? *FString::Printf(TEXT("seed %d"), Hub->GetNextRunSeed()) : TEXT("a random seed"));
				return;
			}
			Hub->SetNextRunSeed(FCString::Atoi(*Args[0]));
			return;
		}
		AGSGameMode* GameMode = PC->GetWorld()->GetAuthGameMode<AGSGameMode>();
		if (!GameMode)
		{
			UE_LOG(LogBanditBaller, Warning, TEXT("gs.Run.Seed: no AGSGameMode on the server."));
			return;
		}
		if (Args.Num() < 1)
		{
			UE_LOG(LogBanditBaller, Log, TEXT("gs.Run.Seed: current run seed is %d. Usage: gs.Run.Seed <N> restarts the run with seed N."), GameMode->GetRunSeed());
			return;
		}
		GameMode->RestartRunWithSeed(FCString::Atoi(*Args[0]));
	}
	else if (Command == TEXT("RoundSkip") || Command == TEXT("RoundSet") || Command == TEXT("RoundPause"))
	{
		AGSGameMode* GameMode = PC->GetWorld()->GetAuthGameMode<AGSGameMode>();
		if (!GameMode)
		{
			UE_LOG(LogBanditBaller, Warning, TEXT("gs.Round.*: no AGSGameMode on the server."));
			return;
		}
		if (Command == TEXT("RoundSkip"))
		{
			GameMode->AdvancePhase();
		}
		else if (Command == TEXT("RoundPause"))
		{
			GameMode->SetRoundTimerPaused(Args.Num() > 0 ? Args[0].ToBool() : !GameMode->IsRoundTimerPaused());
		}
		else if (Args.Num() < 1 || FCString::Atoi(*Args[0]) < 1)
		{
			UE_LOG(LogBanditBaller, Warning, TEXT("Usage: gs.Round.Set <N> (N >= 1)"));
		}
		else
		{
			GameMode->SetRound(FCString::Atoi(*Args[0]));
		}
	}
	else if (Command.StartsWith(TEXT("Crowd")))
	{
		// Prompt 61f crowd test (UGSCrowdSubsystem; single-player only, TODO(co-op)).
		UGSCrowdSubsystem* Crowd = UGSCrowdSubsystem::Get(PC);
		if (!Crowd)
		{
			UE_LOG(LogBanditBaller, Warning, TEXT("gs.Crowd: no crowd subsystem in this world."));
		}
		else if (Command == TEXT("CrowdHold"))
		{
			if (Args.Num() < 1)
			{
				UE_LOG(LogBanditBaller, Warning, TEXT("Usage: gs.Crowd.Hold <Count> [Round=1] (0 turns it off)"));
			}
			else
			{
				Crowd->SetHold(PC, FCString::Atoi(*Args[0]), Args.Num() > 1 ? FCString::Atoi(*Args[1]) : 1);
			}
		}
		else if (Command == TEXT("CrowdTest"))
		{
			if (Args.Num() < 1)
			{
				UE_LOG(LogBanditBaller, Warning, TEXT("Usage: gs.Crowd.Test <Count> (0 removes them all)"));
			}
			else
			{
				Crowd->SpawnCrowd(PC, FCString::Atoi(*Args[0]));
			}
		}
		else if (Command == TEXT("CrowdStats"))
		{
			Crowd->StartStatsWindow(Args.Num() > 0 ? FCString::Atof(*Args[0]) : 0.f);
		}
		else if (Command == TEXT("CrowdRunCircle"))
		{
			Crowd->StartRunCircle(PC, Args.Num() > 0 ? FCString::Atof(*Args[0]) : 20.f, (Args.Num() > 1 ? FCString::Atof(*Args[1]) : 15.f) * 100.f);
		}
		else if (Command == TEXT("CrowdRunRoute"))
		{
			// Prompt 67b measuring aid: <Seconds> then X Y pairs in metres (world), run in turn and looped.
			TArray<FVector2D> Points;
			for (int32 i = 1; i + 1 < Args.Num(); i += 2)
			{
				Points.Add(FVector2D(FCString::Atof(*Args[i]), FCString::Atof(*Args[i + 1])) * 100.f);
			}
			if (Args.Num() < 1 || Points.Num() < 2)
			{
				UE_LOG(LogBanditBaller, Warning, TEXT("Usage: gs.Crowd.RunRoute <Seconds> X1 Y1 X2 Y2 ... (metres; 0 seconds stops)"));
			}
			Crowd->StartRunRoute(PC, Points, Args.Num() > 0 ? FCString::Atof(*Args[0]) : 0.f);
		}
		else if (Command == TEXT("CrowdLook"))
		{
			Crowd->LookAtCrowd(PC, Args.Num() > 0 ? FCString::Atof(*Args[0]) : -35.f);
		}
	}
	else
	{
		UE_LOG(LogBanditBaller, Warning, TEXT("Unknown debug command '%s'"), *Command);
	}
#endif
}

// ---------------------------------------------------------------------------
// World-context versions
// ---------------------------------------------------------------------------

TArray<AGSEnemyCharacter*> UGSDebugLibrary::SpawnEnemies(const UObject* WorldContextObject, const FString& EnemyType, int32 Count)
{
	UGSEnemyData* Data = FindEnemyData(EnemyType);
	if (!Data)
	{
		UE_LOG(LogBanditBaller, Warning, TEXT("SpawnEnemies: unknown enemy '%s'. Types: %s"), *EnemyType, *FString::Join(GetEnemyDataNames(), TEXT(", ")));
		return {};
	}
	return SpawnEnemiesAround(GetFirstPlayer(WorldContextObject), Data, Count);
}

int32 UGSDebugLibrary::KillAll(const UObject* WorldContextObject)
{
	return KillAllEnemies(GetFirstPlayer(WorldContextObject));
}

bool UGSDebugLibrary::SetGod(const UObject* WorldContextObject, bool bEnabled)
{
	return SetGodMode(GetFirstPlayer(WorldContextObject), bEnabled);
}

bool UGSDebugLibrary::GiveWeapon(const UObject* WorldContextObject, const FString& WeaponName)
{
	return GiveWeaponTo(GetFirstPlayer(WorldContextObject), FindWeaponData(WeaponName));
}

bool UGSDebugLibrary::SetPlayerAttribute(const UObject* WorldContextObject, const FString& AttributeName, float Value)
{
	return SetAttributeOn(GetFirstPlayer(WorldContextObject), AttributeName, Value);
}

TMap<FString, float> UGSDebugLibrary::GetPlayerAttributes(const UObject* WorldContextObject)
{
	return GetAttributesOf(GetFirstPlayer(WorldContextObject));
}

TArray<FGSEnemyDebugInfo> UGSDebugLibrary::ListEnemiesAlive(const UObject* WorldContextObject)
{
	TArray<FGSEnemyDebugInfo> Result;
	const AGSPlayerController* PC = GetFirstPlayer(WorldContextObject);
	UWorld* World = PC ? PC->GetWorld() : FindGameWorld(nullptr);
	if (!World)
	{
		return Result;
	}
	const APawn* Player = PC ? PC->GetPawn() : nullptr;

	for (TActorIterator<AGSEnemyCharacter> It(World); It; ++It)
	{
		const AGSEnemyCharacter* Enemy = *It;
		if (!GSDebug::IsAlive(*Enemy))
		{
			continue;
		}

		FGSEnemyDebugInfo& Info = Result.AddDefaulted_GetRef();
		Info.Name = Enemy->GetActorNameOrLabel();
		Info.EnemyType = GetNameSafe(Enemy->GetEnemyData());
		Info.Location = Enemy->GetActorLocation();
		Info.DistanceToPlayer = Player ? FVector::Dist(Player->GetActorLocation(), Info.Location) : -1.f;
		if (const UAbilitySystemComponent* ASC = Enemy->GetAbilitySystemComponent())
		{
			Info.Health = ASC->GetNumericAttribute(UGSAttributeSet::GetHealthAttribute());
			Info.MaxHealth = ASC->GetNumericAttribute(UGSAttributeSet::GetMaxHealthAttribute());
			Info.bAttacking = ASC->HasMatchingGameplayTag(GSGameplayTags::State_Attacking);
		}
	}
	Result.Sort([](const FGSEnemyDebugInfo& A, const FGSEnemyDebugInfo& B) { return A.DistanceToPlayer < B.DistanceToPlayer; });
	return Result;
}
