#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "TDEnemyDataAsset.generated.h"

class UAnimMontage;

/**
 * Data-driven definition for one enemy type (stats, combat tuning and animation montages).
 * Low Armor Hound is the first asset using this, future enemies (shield, boss, ...) can reuse it.
 */
UCLASS(BlueprintType)
class TDGAME_API UTDEnemyDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Identity")
	FText DisplayName;

	// ---- Stats ----

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Stats", meta=(ClampMin=1))
	float MaxHealth = 30.f;

	/** Flat armor value used in Damage * (1 - Armor / (Armor + 100)). 0 = no armor. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Stats", meta=(ClampMin=0))
	float Armor = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Stats", meta=(ClampMin=0, Units="cm/s"))
	float MoveSpeed = 400.f;

	// ---- Combat ----

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat", meta=(ClampMin=0))
	float AttackDamage = 8.f;

	/** AI starts a bite attack when the target is within this horizontal distance. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat", meta=(ClampMin=0, Units="cm"))
	float AttackRange = 165.f;

	/** Extra tolerance used when validating the hit at the attack notify window. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat", meta=(ClampMin=0, Units="cm"))
	float AttackHitTolerance = 55.f;

	/** Delay after an attack montage finishes before the next attack is allowed. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat", meta=(ClampMin=0))
	float AttackCooldown = 1.1f;

	/** Minimum time between two hit reactions. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat", meta=(ClampMin=0))
	float HitReactCooldown = 2.5f;

	// ---- Pounce (gap closer) ----

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|Pounce", meta=(ClampMin=0, ClampMax=1))
	float PounceChance = 0.35f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|Pounce", meta=(ClampMin=0, Units="cm"))
	float PounceMinRange = 220.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|Pounce", meta=(ClampMin=0, Units="cm"))
	float PounceMaxRange = 420.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|Pounce", meta=(ClampMin=0, Units="cm/s"))
	float PounceSpeed = 900.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|Pounce", meta=(ClampMin=0, Units="cm"))
	float PounceUpwardSpeed = 220.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|Pounce", meta=(ClampMin=0.1))
	float PounceDamageMultiplier = 1.4f;

	// ---- AI ----

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="AI", meta=(ClampMin=0, Units="cm"))
	float TargetSearchRange = 6000.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="AI", meta=(ClampMin=0.05))
	float ThinkInterval = 0.1f;

	// ---- Death ----

	/** How long the corpse remains after the Death montage ends. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Death", meta=(ClampMin=0))
	float CorpseLifetime = 3.f;

	// ---- Animation ----

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Animation")
	TObjectPtr<UAnimMontage> AttackBiteMontage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Animation")
	TObjectPtr<UAnimMontage> AttackPounceMontage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Animation")
	TObjectPtr<UAnimMontage> HitReactMontage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Animation")
	TObjectPtr<UAnimMontage> DeathMontage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Animation")
	TObjectPtr<UAnimMontage> HowlSpawnMontage;

	/** Play Howl_Spawn when the enemy enters the level (wave intro / first aggro). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Animation")
	bool bUseSpawnHowl = true;
};
