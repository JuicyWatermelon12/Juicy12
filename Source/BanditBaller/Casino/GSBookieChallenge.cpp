// BanditBaller

#include "GSBookieChallenge.h"
#include "GameFramework/Pawn.h"
#include "GSGameMode.h"

float UGSBookieChallenge::ComputeTarget(const FGSBookieChallengeDef& InDef, const FGSBookieChallengeNumbers& Numbers, const FGSBookieContext& Context) const
{
	return FMath::Max(FMath::CeilToFloat(Numbers.Amount), 1.f);
}

void UGSBookieChallenge::Begin(const FGSBookieChallengeDef& InDef, int32 InTier, float InTarget)
{
	Def = InDef;
	Tier = InTier;
	Target = InTarget;
	Progress = 0.f;
	bFailed = false;
	FailReason.Reset();
}

void UGSBookieChallenge::Fail(const FString& Reason)
{
	if (!bFailed)
	{
		bFailed = true;
		FailReason = Reason;
	}
}

FText UGSBookieChallenge::Describe(const FGSBookieChallengeDef& InDef, const FGSBookieChallengeNumbers& Numbers, float InTarget)
{
	FFormatNamedArguments Args;
	Args.Add(TEXT("Target"), FText::AsNumber(FMath::RoundToInt(InTarget)));
	Args.Add(TEXT("Time"), FText::AsNumber(FMath::RoundToInt(Numbers.TimeLimit)));
	FNumberFormattingOptions OneDecimal;
	OneDecimal.MaximumFractionalDigits = 1;
	Args.Add(TEXT("Param"), FText::AsNumber(InDef.Param, &OneDecimal));
	return FText::Format(InDef.Description, Args);
}

// --- Body count ---

float UGSBookieChallenge_BodyCount::ComputeTarget(const FGSBookieChallengeDef& InDef, const FGSBookieChallengeNumbers& Numbers, const FGSBookieContext& Context) const
{
	const float Share = FMath::CeilToFloat(Numbers.Amount * static_cast<float>(FMath::Max(Context.RoundCrowdCount, 0)));
	return FMath::Max(Share, static_cast<float>(FMath::Max(Numbers.MinCount, 1)));
}

void UGSBookieChallenge_BodyCount::OnKill(const FGSKillInfo& Kill)
{
	if (Kill.bEnemy)
	{
		Progress += 1.f;
	}
}

// --- Untouchable ---

float UGSBookieChallenge_Untouchable::ComputeTarget(const FGSBookieChallengeDef& InDef, const FGSBookieChallengeNumbers& Numbers, const FGSBookieContext& Context) const
{
	return Numbers.TimeLimit; // the whole time
}

void UGSBookieChallenge_Untouchable::OnDamageTaken(float Amount)
{
	if (Amount > 0.f)
	{
		Fail(FString::Printf(TEXT("took %.0f damage"), Amount));
	}
}

void UGSBookieChallenge_Untouchable::OnTick(float DeltaSeconds, const APawn* Pawn, float RunningSpeed)
{
	Progress = FMath::Min(Progress + DeltaSeconds, Target); // time survived (shown)
}

// --- Headhunter ---

void UGSBookieChallenge_Headhunter::OnKill(const FGSKillInfo& Kill)
{
	if (Kill.bEnemy && !Kill.bCrowd)
	{
		Progress += 1.f;
	}
}

// --- Speed ---

void UGSBookieChallenge_Speed::OnTick(float DeltaSeconds, const APawn* Pawn, float RunningSpeed)
{
	if (Pawn && RunningSpeed > 0.f && Pawn->GetVelocity().Size2D() >= Def.Param * RunningSpeed)
	{
		Progress += DeltaSeconds;
	}
}

// --- Hands off ---

void UGSBookieChallenge_HandsOff::OnGunFired()
{
	Fail(TEXT("fired the gun"));
}
