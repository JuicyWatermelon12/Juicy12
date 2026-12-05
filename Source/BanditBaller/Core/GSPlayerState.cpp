// BanditBaller

#include "GSPlayerState.h"
#include "GSBlackjackTable.h"
#include "GSBookie.h"
#include "GSBookieBetComponent.h"
#include "GSPokerHandComponent.h"
#include "GSSlotMachine.h"
#include "GSAbilitySystemComponent.h"
#include "GSAttributeSet.h"
#include "BanditBaller.h"
#include "GSComboComponent.h"
#include "GSGameState.h"
#include "GSItemComponent.h"
#include "GSRunStats.h"
#include "GSProgressionComponent.h"
#include "GSSecondWindComponent.h"
#include "GSShieldComponent.h"
#include "GSUpgradeComponent.h"

AGSPlayerState::AGSPlayerState()
{
	AbilitySystemComponent = CreateDefaultSubobject<UGSAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AbilitySystemComponent->SetIsReplicated(true);
	AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Mixed);

	// Subobject of the ASC owner, so the ASC registers it automatically.
	AttributeSet = CreateDefaultSubobject<UGSAttributeSet>(TEXT("AttributeSet"));

	Progression = CreateDefaultSubobject<UGSProgressionComponent>(TEXT("Progression"));
	Upgrades = CreateDefaultSubobject<UGSUpgradeComponent>(TEXT("Upgrades"));
	Combo = CreateDefaultSubobject<UGSComboComponent>(TEXT("Combo"));
	Shields = CreateDefaultSubobject<UGSShieldComponent>(TEXT("Shields"));
	SecondWind = CreateDefaultSubobject<UGSSecondWindComponent>(TEXT("SecondWind"));
	Items = CreateDefaultSubobject<UGSItemComponent>(TEXT("Items"));
	BookieBets = CreateDefaultSubobject<UGSBookieBetComponent>(TEXT("BookieBets")); // Prompt 86
	PokerHand = CreateDefaultSubobject<UGSPokerHandComponent>(TEXT("PokerHand")); // Prompt 87

	// ASC on a PlayerState needs a higher update rate than the PlayerState default.
	SetNetUpdateFrequency(100.f);
}

UAbilitySystemComponent* AGSPlayerState::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

bool AGSPlayerState::GrantStartupAbilitySet(const UGSAbilitySet* AbilitySet)
{
	if (!HasAuthority() || bStartupAbilitySetGranted || !AbilitySet)
	{
		return false;
	}

	AbilitySet->GiveToAbilitySystem(AbilitySystemComponent, &StartupAbilitySetHandles, this);
	bStartupAbilitySetGranted = true;
	return true;
}

// ---------------------------------------------------------------------------
// Prompt 77: run cash
// ---------------------------------------------------------------------------

bool AGSPlayerState::AddRunCash(int32 Amount, FName Reason)
{
	if (Amount <= 0)
	{
		return false;
	}
	if (bRunCashBanked)
	{
		UE_LOG(LogBanditBaller, Warning, TEXT("[cash] %s: $%d (%s) refused: this run's cash is already banked."), *GetName(), Amount, *Reason.ToString());
		return false;
	}
	RunCash += Amount;
	UE_LOG(LogBanditBaller, Verbose, TEXT("[cash] %s: run cash +$%d (%s) -> $%d"), *GetName(), Amount, *Reason.ToString(), RunCash);
	OnRunCashChanged.Broadcast(RunCash, Amount);
	return true;
}

bool AGSPlayerState::TrySpendRunCash(int32 Amount, FName Reason)
{
	if (Amount <= 0 || bRunCashBanked || Amount > RunCash)
	{
		return false;
	}
	RunCash -= Amount;
	if (const AGSGameState* GS = GetWorld() ? GetWorld()->GetGameState<AGSGameState>() : nullptr)
	{
		if (UGSRunStats* Stats = GS->GetRunStats())
		{
			Stats->AddCashSpent(Amount);
		}
	}
	UE_LOG(LogBanditBaller, Log, TEXT("[cash] %s: spent $%d of run cash (%s) -> $%d"), *GetName(), Amount, *Reason.ToString(), RunCash);
	OnRunCashChanged.Broadcast(RunCash, -Amount);
	return true;
}

int32 AGSPlayerState::TakeRunCashForBank()
{
	if (bRunCashBanked)
	{
		return 0;
	}
	bRunCashBanked = true;
	const int32 Amount = RunCash;
	RunCashBanked = Amount;
	RunCash = 0;
	if (Amount != 0)
	{
		OnRunCashChanged.Broadcast(0, -Amount);
	}
	return Amount;
}

void AGSPlayerState::ResetRunCash()
{
	const int32 Old = RunCash;
	RunCash = 0;
	RunCashBanked = 0;
	bRunCashBanked = false;
	if (Old != 0)
	{
		OnRunCashChanged.Broadcast(0, -Old);
	}
}
AGSSlotMachine* AGSPlayerState::GetActiveSlotMachine() const
{
	return ActiveSlotMachine.Get();
}

void AGSPlayerState::SetActiveSlotMachine(AGSSlotMachine* Machine)
{
	ActiveSlotMachine = Machine;
}

AGSBlackjackTable* AGSPlayerState::GetActiveBlackjackTable() const
{
	return ActiveBlackjackTable.Get();
}

void AGSPlayerState::SetActiveBlackjackTable(AGSBlackjackTable* Table)
{
	ActiveBlackjackTable = Table;
}

AGSBookie* AGSPlayerState::GetActiveBookie() const
{
	return ActiveBookie.Get();
}

void AGSPlayerState::SetActiveBookie(AGSBookie* Bookie)
{
	ActiveBookie = Bookie;
}

bool AGSPlayerState::IsAnyCasinoScreenOpen() const
{
	return GetActiveSlotMachine() || GetActiveBlackjackTable() || GetActiveBookie()
		|| (PokerHand && PokerHand->GetOpenScreen() != EGSPokerScreen::None);
}
