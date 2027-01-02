#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Animation/AnimInstance.h"
#include "Enemies/TDEnemyTypes.h"
#include "TDEnemyCharacter.generated.h"

class UTDEnemyDataAsset;
class UAnimMontage;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FTDEnemyHealthChanged, float, CurrentHealth, float, MaxHealth);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FTDEnemyDiedEvent, class ATDEnemyCharacter*, Enemy);

/**
 * Generic data-driven enemy character.
 * Handles stats, attacks via montage notify windows, hit reaction, death and registry hooks.
 * Movement/AI decisions live in ATDEnemyAIController.
 */
UCLASS()
class TDGAME_API ATDEnemyCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ATDEnemyCharacter();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, class AController* EventInstigator, AActor* DamageCauser) override;

	/** Data-driven definition (set on the Blueprint / data asset). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Enemy")
	TObjectPtr<UTDEnemyDataAsset> EnemyData;

	UPROPERTY(BlueprintAssignable, Category="Enemy|Events")
	FTDEnemyHealthChanged OnHealthChanged;

	UPROPERTY(BlueprintAssignable, Category="Enemy|Events")
	FTDEnemyDiedEvent OnEnemyDied;

	const UTDEnemyDataAsset* GetEnemyData() const { return EnemyData; }

	UFUNCTION(BlueprintPure, Category="Enemy")
	float GetCurrentHealth() const { return CurrentHealth; }

	UFUNCTION(BlueprintPure, Category="Enemy")
	float GetMaxHealth() const { return MaxHealth; }

	UFUNCTION(BlueprintPure, Category="Enemy")
	bool IsDead() const { return AIState == ETDEnemyAIState::Dead; }

	/** True while a non-interruptible action montage (attack / hit react / spawn howl) is locking movement. */
	UFUNCTION(BlueprintPure, Category="Enemy")
	bool IsActionLocked() const;

	UFUNCTION(BlueprintPure, Category="Enemy")
	ETDEnemyAIState GetAIState() const { return AIState; }

	UFUNCTION(BlueprintPure, Category="Enemy")
	bool IsPouncing() const { return bIsPouncing; }

	void SetAIState(ETDEnemyAIState NewState);

	/**
	 * Starts the bite or pounce montage and locks movement until it ends.
	 * Returns the montage length, or 0 when the attack could not start.
	 */
	float StartAttack(AActor* Target, bool bPounce);

	/** Rotates the character on yaw to face the target immediately. */
	void FaceTarget(const AActor* Target);

	/** Plays Howl_Spawn when configured. Returns true when the montage started. */
	bool PlaySpawnHowl();

	/** Interrupts the current action montage and returns to Idle. */
	void StopAction();

protected:
	UFUNCTION()
	void HandleMontageEnded(UAnimMontage* Montage, bool bInterrupted);

	UFUNCTION()
	void HandleMontageNotifyBegin(FName NotifyName, const FBranchingPointNotifyPayload& BranchingPointPayload);

	void PerformAttackHit();
	void StartPounce();
	void StopPounce();
	void ApplyDamageToTarget(AActor* Target, float Damage);
	void Die(AActor* DamageCauser);

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Enemy")
	float CurrentHealth = 0.f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Enemy")
	float MaxHealth = 0.f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Enemy")
	ETDEnemyAIState AIState = ETDEnemyAIState::Idle;

	UPROPERTY()
	TObjectPtr<UAnimMontage> ActiveMontage;

	TWeakObjectPtr<AActor> CurrentAttackTarget;
	bool bCurrentAttackIsPounce = false;
	bool bDidAttackHit = false;
	bool bIsPouncing = false;
	float LastHitReactTime = -1000.f;
};
