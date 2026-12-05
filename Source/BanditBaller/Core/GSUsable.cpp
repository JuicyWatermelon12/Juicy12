// BanditBaller

#include "GSUsable.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"

UGSUseSubsystem* UGSUseSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UGSUseSubsystem>() : nullptr;
}

void UGSUseSubsystem::Register(AActor* Usable)
{
	if (Usable && Cast<IGSUsable>(Usable))
	{
		Usables.AddUnique(Usable);
	}
}

void UGSUseSubsystem::Unregister(AActor* Usable)
{
	Usables.RemoveAll([Usable](const TWeakObjectPtr<AActor>& Entry) { return !Entry.IsValid() || Entry.Get() == Usable; });
}

AActor* UGSUseSubsystem::FindUsable(const APawn* Pawn) const
{
	if (!Pawn)
	{
		return nullptr;
	}
	AActor* Best = nullptr;
	float BestDistance = TNumericLimits<float>::Max();
	for (const TWeakObjectPtr<AActor>& Entry : Usables)
	{
		AActor* Actor = Entry.Get();
		const IGSUsable* Usable = Cast<IGSUsable>(Actor);
		if (!IsValid(Actor) || !Usable || !Usable->IsInUseRange(Pawn))
		{
			continue;
		}
		const float Distance = FVector::Dist2D(Pawn->GetActorLocation(), Actor->GetActorLocation());
		if (Distance < BestDistance)
		{
			BestDistance = Distance;
			Best = Actor;
		}
	}
	return Best;
}

AActor* UGSUseSubsystem::FindUsableFor(const APawn* Pawn)
{
	const UGSUseSubsystem* Subsystem = Get(Pawn);
	return Subsystem ? Subsystem->FindUsable(Pawn) : nullptr;
}
