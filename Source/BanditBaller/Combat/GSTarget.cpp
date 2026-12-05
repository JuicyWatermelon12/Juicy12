// BanditBaller

#include "GSTarget.h"

#include "AbilitySystemComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameplayEffect.h"
#include "GSCrowdSubsystem.h"
#include "GSEnemyCharacter.h"
#include "GSGameplayTags.h"
#include "GSHealthComponent.h"

FGSTarget FGSTarget::FromEnemy(const AGSEnemyCharacter* InEnemy)
{
	FGSTarget T;
	T.Enemy = const_cast<AGSEnemyCharacter*>(InEnemy);
	return T;
}

bool FGSTarget::IsSet() const
{
	return CrowdId != INDEX_NONE || Enemy.IsValid();
}

AGSEnemyCharacter* FGSTarget::GetEnemy() const
{
	return Enemy.Get();
}

UGSCrowdSubsystem* GSTargets::GetCrowd(const UWorld* World)
{
	return World ? World->GetSubsystem<UGSCrowdSubsystem>() : nullptr;
}

namespace
{
	bool IsLivingEnemy(const AGSEnemyCharacter* Enemy)
	{
		const UGSHealthComponent* Health = Enemy ? Enemy->GetHealthComponent() : nullptr;
		return Health && !Health->IsDead();
	}
}

bool GSTargets::IsAlive(const UWorld* World, const FGSTarget& Target)
{
	if (Target.IsCrowd())
	{
		const UGSCrowdSubsystem* Crowd = GetCrowd(World);
		return Crowd && Crowd->IsCopAlive(Target.CrowdId);
	}
	return IsLivingEnemy(Target.GetEnemy());
}

bool GSTargets::GetCenter(const UWorld* World, const FGSTarget& Target, FVector& OutCenter)
{
	if (Target.IsCrowd())
	{
		const UGSCrowdSubsystem* Crowd = GetCrowd(World);
		return Crowd && Crowd->GetCopCenter(Target.CrowdId, OutCenter);
	}
	if (const AGSEnemyCharacter* Enemy = Target.GetEnemy())
	{
		OutCenter = Enemy->GetActorLocation();
		return true;
	}
	return false;
}

FVector GSTargets::GetVelocity(const UWorld* World, const FGSTarget& Target)
{
	if (Target.IsCrowd())
	{
		const UGSCrowdSubsystem* Crowd = GetCrowd(World);
		return Crowd ? Crowd->GetCopVelocity(Target.CrowdId) : FVector::ZeroVector;
	}
	const AGSEnemyCharacter* Enemy = Target.GetEnemy();
	return Enemy ? Enemy->GetVelocity() : FVector::ZeroVector;
}

FString GSTargets::Describe(const FGSTarget& Target)
{
	if (Target.IsCrowd())
	{
		return FString::Printf(TEXT("light cop %d"), Target.CrowdId);
	}
	return GetNameSafe(Target.GetEnemy());
}

void GSTargets::GatherNearest(UWorld* World, const FVector& From, float Range, TArray<TPair<float, FGSTarget>>& Out)
{
	if (!World)
	{
		return;
	}
	const float RangeSq = FMath::Square(Range);
	for (TActorIterator<AGSEnemyCharacter> It(World); It; ++It)
	{
		const float DistanceSq = FVector::DistSquared(It->GetActorLocation(), From);
		if (DistanceSq <= RangeSq && IsLivingEnemy(*It))
		{
			Out.Emplace(DistanceSq, FGSTarget::FromEnemy(*It));
		}
	}
	if (UGSCrowdSubsystem* Crowd = GetCrowd(World))
	{
		TArray<TPair<float, int32>> Cops;
		Crowd->GatherInRange(From, Range, Cops);
		Out.Reserve(Out.Num() + Cops.Num());
		for (const TPair<float, int32>& Cop : Cops)
		{
			Out.Emplace(Cop.Key, FGSTarget::FromCrowd(Cop.Value));
		}
	}
	Out.Sort([](const TPair<float, FGSTarget>& A, const TPair<float, FGSTarget>& B) { return A.Key < B.Key; });
}

bool GSTargets::IsFlying(const FGSTarget& Target)
{
	const AGSEnemyCharacter* Enemy = Target.IsCrowd() ? nullptr : Target.GetEnemy();
	return Enemy && Enemy->IsFlying();
}

void GSTargets::RemoveFlying(TArray<TPair<float, FGSTarget>>& Candidates)
{
	Candidates.RemoveAll([](const TPair<float, FGSTarget>& Candidate) { return IsFlying(Candidate.Value); });
}

void GSTargets::GatherInSphere(UWorld* World, const FVector& Center, float Radius, TArray<FGSTarget>& Out)
{
	if (!World)
	{
		return;
	}
	const float RadiusSq = FMath::Square(Radius);
	for (TActorIterator<AGSEnemyCharacter> It(World); It; ++It)
	{
		if (FVector::DistSquared(It->GetActorLocation(), Center) <= RadiusSq && IsLivingEnemy(*It))
		{
			Out.Add(FGSTarget::FromEnemy(*It));
		}
	}
	if (UGSCrowdSubsystem* Crowd = GetCrowd(World))
	{
		TArray<int32> Ids;
		Crowd->GatherInSphere(Center, Radius, Ids);
		for (int32 Id : Ids)
		{
			Out.Add(FGSTarget::FromCrowd(Id));
		}
	}
}

void GSTargets::GatherInCylinder(UWorld* World, const FVector& Center, float Radius, float MaxHeightDifference, TArray<FGSTarget>& Out)
{
	if (!World)
	{
		return;
	}
	const float RadiusSq = FMath::Square(Radius);
	for (TActorIterator<AGSEnemyCharacter> It(World); It; ++It)
	{
		const FVector Location = It->GetActorLocation();
		if (FVector::DistSquared2D(Location, Center) <= RadiusSq && FMath::Abs(Location.Z - Center.Z) <= MaxHeightDifference && IsLivingEnemy(*It))
		{
			Out.Add(FGSTarget::FromEnemy(*It));
		}
	}
	if (UGSCrowdSubsystem* Crowd = GetCrowd(World))
	{
		TArray<int32> Ids;
		Crowd->GatherInCylinder(Center, Radius, MaxHeightDifference, Ids);
		for (int32 Id : Ids)
		{
			Out.Add(FGSTarget::FromCrowd(Id));
		}
	}
}

bool GSTargets::HasClearLine(const UWorld* World, const FVector& From, const FGSTarget& Target, const AActor* IgnoreA, const AActor* IgnoreB)
{
	FVector To;
	if (!World || !GetCenter(World, Target, To))
	{
		return false;
	}
	// World geometry blocks the line; other enemies and the player don't (pawns aren't queried; light cops have no collision).
	FCollisionObjectQueryParams Objects;
	Objects.AddObjectTypesToQuery(ECC_WorldStatic);
	Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(GSTargetLine), false);
	Params.AddIgnoredActor(IgnoreA);
	Params.AddIgnoredActor(IgnoreB);
	Params.AddIgnoredActor(Target.GetEnemy());
	FHitResult Hit;
	return !World->LineTraceSingleByObjectType(Hit, From, To, Objects, Params);
}

void GSTargets::DamageTarget(UWorld* World, const FGSTarget& Target, const FGSTargetHit& Hit)
{
	if (!Hit.SourceASC || Hit.Amount <= 0.f)
	{
		return;
	}
	if (Target.IsCrowd())
	{
		if (UGSCrowdSubsystem* Crowd = GetCrowd(World))
		{
			FGSCrowdHit CrowdHit;
			CrowdHit.SourceASC = Hit.SourceASC;
			CrowdHit.Amount = Hit.Amount;
			CrowdHit.CritLevel = Hit.CritLevel;
			CrowdHit.SourceTag = Hit.SourceTag;
			if (Hit.HitResult)
			{
				CrowdHit.Location = FVector(Hit.HitResult->ImpactPoint);
			}
			Crowd->DamageCop(Target.CrowdId, CrowdHit);
		}
		return;
	}
	AGSEnemyCharacter* Enemy = Target.GetEnemy();
	UAbilitySystemComponent* TargetASC = Enemy ? Enemy->GetAbilitySystemComponent() : nullptr;
	if (!TargetASC || !Hit.DamageEffect)
	{
		return;
	}
	FGameplayEffectSpecHandle Spec = Hit.SourceASC->MakeOutgoingSpec(Hit.DamageEffect, 1.f, Hit.SourceASC->MakeEffectContext());
	if (!Spec.IsValid())
	{
		return;
	}
	Spec.Data->SetSetByCallerMagnitude(GSGameplayTags::Data_Damage, Hit.Amount);
	if (Hit.CritLevel > 0)
	{
		Spec.Data->SetSetByCallerMagnitude(GSGameplayTags::Data_Critical, Hit.CritLevel);
	}
	if (Hit.SourceTag.IsValid())
	{
		Spec.Data->AddDynamicAssetTag(Hit.SourceTag);
	}
	if (Hit.HitResult)
	{
		Spec.Data->GetContext().AddHitResult(*Hit.HitResult);
	}
	Hit.SourceASC->ApplyGameplayEffectSpecToTarget(*Spec.Data, TargetASC);
}

GSTargets::FAreaHitScope::FAreaHitScope(const UWorld* World, const FVector& Center)
	: Crowd(GetCrowd(World))
{
	if (UGSCrowdSubsystem* C = Crowd.Get())
	{
		C->BeginAreaHit(Center);
	}
}

GSTargets::FAreaHitScope::~FAreaHitScope()
{
	if (UGSCrowdSubsystem* C = Crowd.Get())
	{
		C->EndAreaHit();
	}
}

TArray<FGSTarget> GSTargets::PickForExtras(const UWorld* World, const TArray<FGSTarget>& Ordered, int32 Count, float Spread)
{
	TArray<FGSTarget> Picked;
	TArray<FVector> Centers;
	for (int32 Index = 0; Index < Ordered.Num() && Picked.Num() < Count; ++Index)
	{
		FVector Center = FVector::ZeroVector;
		GetCenter(World, Ordered[Index], Center);
		const bool bTooClose = Spread > 0.f && Centers.ContainsByPredicate([&Center, Spread](const FVector& C) { return FVector::Dist(C, Center) <= Spread; });
		if (Picked.Num() == 0 || (!bTooClose && !Picked.Contains(Ordered[Index])))
		{
			Picked.Add(Ordered[Index]);
			Centers.Add(Center);
		}
	}
	while (Ordered.Num() > 0 && Picked.Num() < Count)
	{
		Picked.Add(Ordered[0]); // only one target (or group) to go at: the extras go at it too
	}
	return Picked;
}
