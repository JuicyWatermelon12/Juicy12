// BanditBaller

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "GameFramework/PlayerState.h"
#include "GSAbilitySet.h"
#include "GSAbilitySystemComponent.h"
#include "GSPlayerState.generated.h"

class UGSAttributeSet;
class UGSProgressionComponent;
class UGSUpgradeComponent;
class UGSComboComponent;
class UGSShieldComponent;
class UGSSecondWindComponent;
class UGSItemComponent;
class UGSBookieBetComponent;
class UGSPokerHandComponent;

/** Prompt 77: run cash changed (new amount, change). */
DECLARE_MULTICAST_DELEGATE_TwoParams(FGSOnRunCashChanged, int32 /*NewRunCash*/, int32 /*Delta*/);

/**
 * Per-player run state. Owns the player's AbilitySystemComponent + attributes (so they survive pawn changes),
 * progression (XP / level), level-up upgrades, the kill combo and (Prompt 77) the run cash.
 * Banked cash is not stored here: it lives in UGSProfileSubsystem (saved, kept across runs). Run cash is what this run
 * earned; AGSGameMode::BankRunCash adds what is left to the profile once, when the run ends.
 */
UCLASS()
class BANDITBALLER_API AGSPlayerState : public APlayerState, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	AGSPlayerState();

	//~ IAbilitySystemInterface
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	UFUNCTION(BlueprintPure, Category = "Abilities")
	UGSAttributeSet* GetAttributeSet() const { return AttributeSet; }

	/** Grants the startup ability set once per PlayerState (survives respawns). Authority only. Returns true if it granted now. */
	bool GrantStartupAbilitySet(const UGSAbilitySet* AbilitySet);

	/** The ASC as the project subclass (input-tag routing). */
	UGSAbilitySystemComponent* GetGSAbilitySystemComponent() const { return AbilitySystemComponent; }

	/** Level + XP (server-authoritative; UGSProgressionComponent::AddXP). */
	UFUNCTION(BlueprintPure, Category = "Progression")
	UGSProgressionComponent* GetProgressionComponent() const { return Progression; }

	/** Level-up upgrades picked this run (UGSUpgradeComponent::GrantUpgrade). */
	UFUNCTION(BlueprintPure, Category = "Progression")
	UGSUpgradeComponent* GetUpgradeComponent() const { return Upgrades; }

	/** Kill combo: count, cash multiplier and window (UGSComboComponent::RegisterKill from AGSGameMode). */
	UFUNCTION(BlueprintPure, Category = "Combo")
	UGSComboComponent* GetComboComponent() const { return Combo; }

	/** Floating Shields: which are ready, their recharge, TryAbsorbHit (UGSAttributeSet's damage path). */
	UGSShieldComponent* GetShieldComponent() const { return Shields; }

	/** Second Winds: survive a killing blow (UGSAttributeSet's damage path), feedback event for the HUD. */
	UGSSecondWindComponent* GetSecondWindComponent() const { return SecondWind; }

	/** Prompt 78: the items this run (UGSItemComponent::GrantItem). */
	UGSItemComponent* GetItemComponent() const { return Items; }

	/** Prompt 86: the bookie bet (run state; UGSBookieBetComponent). */
	UGSBookieBetComponent* GetBookieBetComponent() const { return BookieBets; }

	/** Prompt 87: the poker hand (run state; UGSPokerHandComponent). */
	UGSPokerHandComponent* GetPokerHandComponent() const { return PokerHand; }

	/** Prompt 87: a slot machine, blackjack table, bookie or poker screen is open (they pause the game; one at a time). */
	bool IsAnyCasinoScreenOpen() const;

	/**
	 * Prompt 61g, Leech on light cops: count one crowd kill; true on every KillsPerHeal-th (the kill that heals once), the
	 * rest carries over. Run state: reset when a run starts.
	 */
	bool CountCrowdKillForLeech(int32 KillsPerHeal)
	{
		CrowdKillsTowardLeech = (CrowdKillsTowardLeech + 1) % FMath::Max(KillsPerHeal, 1);
		return CrowdKillsTowardLeech == 0;
	}
	void ResetCrowdLeech() { CrowdKillsTowardLeech = 0; }
	int32 GetCrowdKillsTowardLeech() const { return CrowdKillsTowardLeech; }

	/**
	 * Prompt 74, Sticky Fingers: add Bonus (fractional dollars) to the carry and take the whole dollars out of it; the
	 * fraction stays for the next kill. Run state: reset when a run starts.
	 */
	int32 TakeKillCashBonus(float Bonus)
	{
		KillCashCarry += FMath::Max(Bonus, 0.f);
		const int32 Whole = FMath::FloorToInt(KillCashCarry + 1.e-4f);
		KillCashCarry = FMath::Max(KillCashCarry - Whole, 0.f);
		return Whole;
	}
	void ResetKillCashCarry() { KillCashCarry = 0.f; }
	float GetKillCashCarry() const { return KillCashCarry; }

	// --- Prompt 77: run cash (run state; TODO(co-op): not replicated) ---

	/** Add to this run's cash (kills, round bonuses, debug). Refused once the run's cash has been banked. */
	bool AddRunCash(int32 Amount, FName Reason = NAME_None);
	/** Spend run cash (slot machines, Prompt 79); refused if it would go below zero. Counted as CashSpent in run stats. */
	bool TrySpendRunCash(int32 Amount, FName Reason = NAME_None);
	int32 GetRunCash() const { return RunCash; }
	/** True once the run's cash has been handed to the bank (AGSGameMode::BankRunCash); a new run clears it. */
	bool IsRunCashBanked() const { return bRunCashBanked; }
	/** What was banked from this run (0 until it is). */
	int32 GetRunCashBanked() const { return RunCashBanked; }
	/** For AGSGameMode::BankRunCash only: the run cash left, once (0 on later calls); run cash is 0 after it. */
	int32 TakeRunCashForBank();
	/** A new run: no run cash, not banked. */
	void ResetRunCash();

	FGSOnRunCashChanged OnRunCashChanged;

	// --- Prompt 79: the slot machine whose screen is open (run state; set only by AGSGameMode::Open/CloseSlotMachine) ---
	class AGSSlotMachine* GetActiveSlotMachine() const;
	void SetActiveSlotMachine(class AGSSlotMachine* Machine);

	// --- Prompt 85: the blackjack table whose screen is open (run state; set only by AGSGameMode::Open/CloseBlackjackTable) ---
	class AGSBlackjackTable* GetActiveBlackjackTable() const;
	void SetActiveBlackjackTable(class AGSBlackjackTable* Table);

	// --- Prompt 86: the bookie whose screen is open (run state; set only by AGSGameMode::Open/CloseBookie) ---
	class AGSBookie* GetActiveBookie() const;
	void SetActiveBookie(class AGSBookie* Bookie);

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Abilities")
	TObjectPtr<UGSAbilitySystemComponent> AbilitySystemComponent;

	UPROPERTY()
	TObjectPtr<UGSAttributeSet> AttributeSet;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Progression")
	TObjectPtr<UGSProgressionComponent> Progression;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Progression")
	TObjectPtr<UGSUpgradeComponent> Upgrades;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combo")
	TObjectPtr<UGSComboComponent> Combo;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Upgrades")
	TObjectPtr<UGSShieldComponent> Shields;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Upgrades")
	TObjectPtr<UGSSecondWindComponent> SecondWind;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Items")
	TObjectPtr<UGSItemComponent> Items;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casino")
	TObjectPtr<UGSBookieBetComponent> BookieBets;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casino")
	TObjectPtr<UGSPokerHandComponent> PokerHand;

private:
	FGSAbilitySetGrantedHandles StartupAbilitySetHandles;
	bool bStartupAbilitySetGranted = false;
	int32 CrowdKillsTowardLeech = 0;

	/** Prompt 74: Sticky Fingers' fractional dollars not paid yet (run state). */
	float KillCashCarry = 0.f;

	/** Prompt 77: this run's cash, whether it has been banked, and how much was. */
	int32 RunCash = 0;
	bool bRunCashBanked = false;
	int32 RunCashBanked = 0;

	TWeakObjectPtr<class AGSSlotMachine> ActiveSlotMachine;
	TWeakObjectPtr<class AGSBlackjackTable> ActiveBlackjackTable;
	TWeakObjectPtr<class AGSBookie> ActiveBookie;
};
