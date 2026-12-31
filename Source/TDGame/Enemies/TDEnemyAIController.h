#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "TDEnemyAIController.generated.h"

class ATDEnemyCharacter;

/**
 * Simple nav-driven enemy controller: acquires a target, chases with MoveToActor (NavMesh + RVO),
 * bites in melee range and uses Pounce as a gap closer.
 */
UCLASS()
class TDGAME_API ATDEnemyAIController : public AAIController
{
	GENERATED_BODY()

public:
	ATDEnemyAIController();

	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;
	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION(BlueprintCallable, Category="TD|AI")
	void SetTargetActor(AActor* NewTarget);

	UFUNCTION(BlueprintPure, Category="TD|AI")
	AActor* GetTargetActor() const { return CurrentTarget; }

protected:
	AActor* FindBestTarget() const;
	bool IsTargetAlive(const AActor* Target) const;

	UPROPERTY()
	TObjectPtr<ATDEnemyCharacter> ControlledEnemy;

	UPROPERTY()
	TObjectPtr<AActor> CurrentTarget;

	float NextAttackTime = 0.f;
	float NextRepathTime = 0.f;
	float NextNavRetryTime = 0.f;
	float LastMoveIssueTime = -1.f;
	bool bDirectSteering = false;
};
