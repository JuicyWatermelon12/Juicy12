// BanditBaller

#include "GSBookieBetComponent.h"
#include "AbilitySystemComponent.h"
#include "BanditBaller.h"
#include "GSAttributeSet.h"
#include "GSBookie.h"
#include "GSGameState.h"
#include "GSItemComponent.h"
#include "GSPlayerState.h"
#include "GSRunStats.h"

UGSBookieBetComponent::UGSBookieBetComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
	PrimaryComponentTick.bTickEvenWhenPaused = false; // the bet's timer stops whenever the game is paused
}

AGSPlayerState* UGSBookieBetComponent::GetPlayerState() const
{
	return Cast<AGSPlayerState>(GetOwner());
}

bool UGSBookieBetComponent::StartBet(AGSBookie* InBookie, const FGSBookieOffer& InOffer, int32 InStake, const FGSBookieChallengeDef& Def, float Target,
	float InTimeLimit, float InNoItemCashMultiplier)
{
	if (bRunning || !Def.ChallengeClass || !InOffer.IsValid())
	{
		return false;
	}
	Challenge = NewObject<UGSBookieChallenge>(this, Def.ChallengeClass);
	Challenge->Begin(Def, InOffer.Tier, Target);
	Bookie = InBookie;
	Offer = InOffer;
	Stake = InStake;
	TimeLimit = FMath::Max(InTimeLimit, 0.1f);
	TimeLeft = TimeLimit;
	NoItemCashMultiplier = InNoItemCashMultiplier;
	bRunning = true;
	UE_LOG(LogBanditBaller, Log, TEXT("[bookie] %s: bet on %s (%s, target %.1f, %.0f s) for $%d to win %s %s."), *GetNameSafe(GetOwner()),
		*Def.DisplayName.ToString(), InOffer.Tier == 0 ? TEXT("easy") : InOffer.Tier == 1 ? TEXT("medium") : TEXT("hard"), Target, TimeLimit, Stake,
		*UGSUpgradeData::GetRarityName(Offer.Rarity), *GetNameSafe(Offer.Item));
	return true;
}

void UGSBookieBetComponent::EndBet(bool bWon, const FString& Reason)
{
	if (!bRunning)
	{
		return;
	}
	bRunning = false;
	++BetsEnded;
	AGSPlayerState* PS = GetPlayerState();
	LastResult = FGSBookieBetResult();
	LastResult.bWon = bWon;
	LastResult.Offer = Offer;
	LastResult.Stake = Stake;
	LastResult.Reason = Reason;
	if (bWon && PS)
	{
		UGSItemComponent* Items = PS->GetItemComponent();
		LastResult.ItemValue = Items && Offer.Item ? Items->GrantItem(Offer.Item, Offer.Rarity, TEXT("Bookie")) : 0.f;
		if (LastResult.ItemValue <= 0.f)
		{
			// The item reached its limit since the offer: run cash instead.
			LastResult.CashWon = FMath::RoundToInt(static_cast<float>(Stake) * NoItemCashMultiplier);
			PS->AddRunCash(LastResult.CashWon, TEXT("Bookie"));
		}
	}
	if (const UWorld* World = GetWorld())
	{
		const AGSGameState* GS = World->GetGameState<AGSGameState>();
		if (UGSRunStats* Stats = GS ? GS->GetRunStats() : nullptr)
		{
			Stats->RecordBookieResult(bWon);
		}
	}
	UE_LOG(LogBanditBaller, Log, TEXT("[bookie] %s: bet on %s %s (%s; %.1f of %.1f, %.1f s left)%s; run cash $%d"), *GetNameSafe(GetOwner()),
		Challenge ? *Challenge->GetDef().DisplayName.ToString() : TEXT("?"), bWon ? TEXT("WON") : TEXT("LOST"), *Reason,
		Challenge ? Challenge->GetProgress() : 0.f, Challenge ? Challenge->GetTarget() : 0.f, TimeLeft,
		bWon ? *FString::Printf(TEXT(": %s %s (%s)"), *UGSUpgradeData::GetRarityName(Offer.Rarity), *GetNameSafe(Offer.Item),
			LastResult.CashWon > 0 ? *FString::Printf(TEXT("$%d instead"), LastResult.CashWon) : (Offer.Item ? *Offer.Item->FormatValue(LastResult.ItemValue) : TEXT("")))
			: *FString::Printf(TEXT(": the $%d stake is gone"), Stake),
		PS ? PS->GetRunCash() : 0);
	OnBetEnded.Broadcast(LastResult);
	if (AGSBookie* Rolling = Bookie.Get())
	{
		Rolling->RollOffers(PS); // that bookie offers three new bets
	}
	Bookie.Reset();
}

void UGSBookieBetComponent::DropBet()
{
	if (bRunning)
	{
		UE_LOG(LogBanditBaller, Log, TEXT("[bookie] %s: the running bet is dropped (a new run)."), *GetNameSafe(GetOwner()));
	}
	bRunning = false;
	Challenge = nullptr;
	Bookie.Reset();
	TimeLeft = 0.f;
	BetsEnded = 0;
	LastResult = FGSBookieBetResult();
}

void UGSBookieBetComponent::CheckChallenge()
{
	if (!bRunning || !Challenge)
	{
		return;
	}
	if (Challenge->IsFailed())
	{
		EndBet(false, Challenge->GetFailReason());
	}
	else if (Challenge->IsMet())
	{
		EndBet(true, TEXT("met"));
	}
}

void UGSBookieBetComponent::NotifyKill(const FGSKillInfo& Kill)
{
	if (bRunning && Challenge)
	{
		Challenge->OnKill(Kill);
		CheckChallenge();
	}
}

void UGSBookieBetComponent::NotifyDamageTaken(float Amount)
{
	if (bRunning && Challenge)
	{
		Challenge->OnDamageTaken(Amount);
		CheckChallenge();
	}
}

void UGSBookieBetComponent::NotifyGunFired()
{
	if (bRunning && Challenge)
	{
		Challenge->OnGunFired();
		CheckChallenge();
	}
}

void UGSBookieBetComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!bRunning || !Challenge || DeltaTime <= 0.f)
	{
		return;
	}
	const float Step = FMath::Min(DeltaTime, TimeLeft);
	TimeLeft = FMath::Max(TimeLeft - DeltaTime, 0.f);
	const AGSPlayerState* PS = GetPlayerState();
	const UAbilitySystemComponent* ASC = PS ? PS->GetAbilitySystemComponent() : nullptr;
	const float RunningSpeed = ASC ? ASC->GetNumericAttribute(UGSAttributeSet::GetMoveSpeedAttribute()) : 0.f;
	Challenge->OnTick(Step, PS ? PS->GetPawn() : nullptr, RunningSpeed);
	CheckChallenge();
	if (bRunning && TimeLeft <= 0.f)
	{
		const bool bWon = Challenge->WinsWhenTimeRunsOut() && !Challenge->IsFailed();
		EndBet(bWon, bWon ? TEXT("survived the time") : TEXT("time ran out"));
	}
}
