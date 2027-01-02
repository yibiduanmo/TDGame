#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "TDEnemyTypes.generated.h"

/** High-level combat state used by the enemy character and AI controller. */
UENUM(BlueprintType)
enum class ETDEnemyAIState : uint8
{
	Idle,
	Chasing,
	Attacking,
	HitReact,
	Spawning,
	Dead
};

/**
 * Implemented by anything an enemy can attack (the player character now, base/towers later).
 * Using an interface keeps the enemy decoupled from specific target classes.
 */
UINTERFACE(MinimalAPI, BlueprintType)
class UTDEnemyAttackTarget : public UInterface
{
	GENERATED_BODY()
};

class TDGAME_API ITDEnemyAttackTarget
{
	GENERATED_BODY()

public:
	/** Apply damage coming from an enemy attack. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="TD|Combat")
	void ApplyEnemyDamage(float Damage, AActor* DamageSource);
};
