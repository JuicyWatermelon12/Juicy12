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

/**
 * Per-player run state. Owns the player's AbilitySystemComponent + attributes (so they survive pawn changes),
 * progression (XP / level), level-up upgrades and the kill combo.
 * Cash is not stored here: the permanent balance lives in UGSProfileSubsystem (saved, kept across runs).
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

private:
	FGSAbilitySetGrantedHandles StartupAbilitySetHandles;
	bool bStartupAbilitySetGranted = false;
	int32 CrowdKillsTowardLeech = 0;

	/** Prompt 74: Sticky Fingers' fractional dollars not paid yet (run state). */
	float KillCashCarry = 0.f;
};
