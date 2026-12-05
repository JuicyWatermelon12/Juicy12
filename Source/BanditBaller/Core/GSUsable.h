// BanditBaller

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "UObject/Interface.h"
#include "GSUsable.generated.h"

class AGSPlayerController;

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UGSUsable : public UInterface
{
	GENERATED_BODY()
};

/**
 * Prompt 85: something the player uses with the Use input (E, gamepad D-pad up): the slot machines, the blackjack tables,
 * later the other gambling games. An actor that implements it registers with UGSUseSubsystem (BeginPlay / EndPlay); the Use
 * input uses the nearest one in reach (AGSPlayerController::TryUse) and the casino widgets show their prompt only while
 * theirs is that nearest one.
 */
class BANDITBALLER_API IGSUsable
{
	GENERATED_BODY()

public:
	/** True if Pawn stands where it can use this. */
	virtual bool IsInUseRange(const APawn* Pawn) const = 0;

	/** Use it (open its screen). False if refused. */
	virtual bool UseBy(AGSPlayerController* Controller) = 0;
};

/** Prompt 85: the world's usable things (IGSUsable), and the one a pawn would use now. */
UCLASS()
class BANDITBALLER_API UGSUseSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UGSUseSubsystem* Get(const UObject* WorldContext);

	void Register(AActor* Usable);
	void Unregister(AActor* Usable);

	/** The usable actor nearest Pawn (flat distance) among those it is in range of; null if none. */
	AActor* FindUsable(const APawn* Pawn) const;

	/** Shortcut: UGSUseSubsystem::Get(Pawn)->FindUsable(Pawn), null-safe. */
	static AActor* FindUsableFor(const APawn* Pawn);

private:
	TArray<TWeakObjectPtr<AActor>> Usables;
};
