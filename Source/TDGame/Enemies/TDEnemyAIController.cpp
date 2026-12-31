#include "Enemies/TDEnemyAIController.h"
#include "Navigation/PathFollowingComponent.h"
#include "Enemies/TDEnemyCharacter.h"
#include "Enemies/TDEnemyDataAsset.h"
#include "Kismet/GameplayStatics.h"
#include "Vitals/TDVitalsComponent.h"

ATDEnemyAIController::ATDEnemyAIController()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.1f;
}

void ATDEnemyAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	ControlledEnemy = Cast<ATDEnemyCharacter>(InPawn);
	CurrentTarget = nullptr;
	NextRepathTime = 0.f;

	if (ControlledEnemy)
	{
		if (const UTDEnemyDataAsset* Data = ControlledEnemy->GetEnemyData())
		{
			PrimaryActorTick.TickInterval = FMath::Max(0.05f, Data->ThinkInterval);
		}
	}

	NextAttackTime = GetWorld() ? GetWorld()->GetTimeSeconds() + 0.35f : 0.f;
}

void ATDEnemyAIController::OnUnPossess()
{
	StopMovement();
	ControlledEnemy = nullptr;
	CurrentTarget = nullptr;
	Super::OnUnPossess();
}

void ATDEnemyAIController::SetTargetActor(AActor* NewTarget)
{
	CurrentTarget = IsValid(NewTarget) && NewTarget != ControlledEnemy ? NewTarget : nullptr;
	NextRepathTime = 0.f;
}

bool ATDEnemyAIController::IsTargetAlive(const AActor* Target) const
{
	if (!IsValid(Target))
	{
		return false;
	}
	if (const UTDVitalsComponent* Vitals = Target->FindComponentByClass<UTDVitalsComponent>())
	{
		if (Vitals->IsDead())
		{
			return false;
		}
	}
	if (const ATDEnemyCharacter* AsEnemy = Cast<ATDEnemyCharacter>(Target))
	{
		if (AsEnemy->IsDead())
		{
			return false;
		}
	}
	return true;
}

AActor* ATDEnemyAIController::FindBestTarget() const
{
	if (!ControlledEnemy || !GetWorld())
	{
		return nullptr;
	}

	const UTDEnemyDataAsset* Data = ControlledEnemy->GetEnemyData();
	const float MaxRange = Data ? Data->TargetSearchRange : 6000.f;
	const float MaxRangeSq = MaxRange > 0.f ? FMath::Square(MaxRange) : TNumericLimits<float>::Max();
	const FVector Origin = ControlledEnemy->GetActorLocation();

	// 1. Preferred targets (base / towers) tagged "TDEnemyTarget".
	AActor* Best = nullptr;
	float BestDistSq = MaxRangeSq;
	TArray<AActor*> TaggedTargets;
	UGameplayStatics::GetAllActorsWithTag(this, FName(TEXT("TDEnemyTarget")), TaggedTargets);
	for (AActor* Candidate : TaggedTargets)
	{
		if (!IsValid(Candidate) || Candidate == ControlledEnemy || !IsTargetAlive(Candidate))
		{
			continue;
		}
		const float DistSq = FVector::DistSquared(Origin, Candidate->GetActorLocation());
		if (DistSq <= BestDistSq)
		{
			BestDistSq = DistSq;
			Best = Candidate;
		}
	}
	if (Best)
	{
		return Best;
	}

	// 2. Fallback: player pawn.
	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
	if (IsValid(PlayerPawn) && PlayerPawn != ControlledEnemy && IsTargetAlive(PlayerPawn))
	{
		const float DistSq = FVector::DistSquared(Origin, PlayerPawn->GetActorLocation());
		if (DistSq <= MaxRangeSq)
		{
			return PlayerPawn;
		}
	}

	return nullptr;
}

void ATDEnemyAIController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!ControlledEnemy || ControlledEnemy->IsDead())
	{
		StopMovement();
		return;
	}

	const UTDEnemyDataAsset* Data = ControlledEnemy->GetEnemyData();
	if (!Data || !GetWorld())
	{
		return;
	}

	const float Now = GetWorld()->GetTimeSeconds();

	if (!IsValid(CurrentTarget) || !IsTargetAlive(CurrentTarget))
	{
		CurrentTarget = FindBestTarget();
		NextRepathTime = 0.f;
	}

	const float CurrentDist = CurrentTarget
		? FVector::Dist2D(ControlledEnemy->GetActorLocation(), CurrentTarget->GetActorLocation())
		: TNumericLimits<float>::Max();

	if (CurrentTarget && CurrentDist > Data->TargetSearchRange * 1.25f)
	{
		CurrentTarget = FindBestTarget();
	}

	if (!CurrentTarget)
	{
		StopMovement();
		if (ControlledEnemy->GetAIState() == ETDEnemyAIState::Chasing)
		{
			ControlledEnemy->SetAIState(ETDEnemyAIState::Idle);
		}
		return;
	}

	// Attack / hit reaction / spawn howl montages lock movement.
	// Do not abort path following while pouncing: LaunchCharacter drives the displacement.
	if (ControlledEnemy->IsActionLocked())
	{
		if (!ControlledEnemy->IsPouncing())
		{
			StopMovement();
		}
		return;
	}

	const float Distance = FVector::Dist2D(ControlledEnemy->GetActorLocation(), CurrentTarget->GetActorLocation());

	if (Distance <= Data->AttackRange)
	{
		StopMovement();
		ControlledEnemy->FaceTarget(CurrentTarget);
		if (Now >= NextAttackTime)
		{
			const float Length = ControlledEnemy->StartAttack(CurrentTarget, false);
			if (Length > 0.f)
			{
				NextAttackTime = Now + Length + Data->AttackCooldown;
			}
		}
		return;
	}

	// Pounce gap closer when target is in the mid range band.
	if (Distance >= Data->PounceMinRange && Distance <= Data->PounceMaxRange
		&& Now >= NextAttackTime && FMath::FRand() < Data->PounceChance)
	{
		const float Length = ControlledEnemy->StartAttack(CurrentTarget, true);
		if (Length > 0.f)
		{
			NextAttackTime = Now + Length + Data->AttackCooldown;
			return;
		}
	}

	if (ControlledEnemy->GetAIState() != ETDEnemyAIState::Chasing)
	{
		ControlledEnemy->SetAIState(ETDEnemyAIState::Chasing);
	}

	if (Now >= NextRepathTime)
	{
		const float AcceptanceRadius = FMath::Max(40.f, Data->AttackRange * 0.75f);
		MoveToActor(CurrentTarget, AcceptanceRadius, true, true, true, nullptr, true);
		NextRepathTime = Now + 0.35f;
	}
}
