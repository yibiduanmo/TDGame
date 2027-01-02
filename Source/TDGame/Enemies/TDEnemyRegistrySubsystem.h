#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "TDEnemyRegistrySubsystem.generated.h"

class ATDEnemyCharacter;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FTDOnEnemyDied, ATDEnemyCharacter*, Enemy);

/**
 * Lightweight per-world registry of living enemies.
 * Used by spawners, wave logic, towers and future data/quest systems to query enemies.
 */
UCLASS()
class TDGAME_API UTDEnemyRegistrySubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category="TD|Enemies")
	FTDOnEnemyDied OnEnemyDied;

	void RegisterEnemy(ATDEnemyCharacter* Enemy);
	void NotifyEnemyDied(ATDEnemyCharacter* Enemy);

	UFUNCTION(BlueprintPure, Category="TD|Enemies")
	int32 GetAliveEnemyCount() const;

	/** Returns the closest living enemy within MaxRange (<= 0 means unlimited range). */
	UFUNCTION(BlueprintCallable, Category="TD|Enemies")
	ATDEnemyCharacter* FindNearestEnemy(const FVector& Location, float MaxRange = 0.f) const;

	/** C++ access for systems that need to iterate living enemies. */
	const TArray<TObjectPtr<ATDEnemyCharacter>>& GetAliveEnemies() const { return AliveEnemies; }

private:
	UPROPERTY()
	TArray<TObjectPtr<ATDEnemyCharacter>> AliveEnemies;
};
