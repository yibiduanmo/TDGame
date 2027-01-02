#include "Enemies/TDEnemyAIController.h"
#include "AITypes.h"
#include "Navigation/PathFollowingComponent.h"
#include "Enemies/TDEnemyCharacter.h"
#include "Enemies/TDEnemyDataAsset.h"
#include "Kismet/GameplayStatics.h"
#include "NavigationSystem.h"
#include "TDGame.h"
#include "Vitals/TDVitalsComponent.h"

ATDEnemyAIController::ATDEnemyAIController()
{
	PrimaryActorTick.bCanEverTick = true;
	// Must tick every frame: movement input is consumed by CharacterMovement per frame.
	PrimaryActorTick.TickInterval = 0.f;
}

void ATDEnemyAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	ControlledEnemy = Cast<ATDEnemyCharacter>(InPawn);
	CurrentTarget = nullptr;
	NextRepathTime = 0.f;
	NextNavRetryTime = 0.f;
	LastMoveIssueTime = -1.f;
	bDirectSteering = false;

	NextAttackTime = GetWorld() ? GetWorld()->GetTimeSeconds() + 0.35f : 0.f;

	if (UWorld* World = GetWorld())
	{
		UNavigationSystemV1* NavSys = UNavigationSystemV1::GetCurrent(World);
		const ANavigationData* NavData = NavSys ? NavSys->GetDefaultNavDataInstance(FNavigationSystem::DontCreate) : nullptr;
		UE_LOG(LogTDGame, Log, TEXT("AIController %s possessed %s NavSys=%s NavData=%s Building=%d Bounds=%d"),
			*GetName(), *GetNameSafe(InPawn), *GetNameSafe(NavSys), *GetNameSafe(NavData),
			NavSys ? (NavSys->IsNavigationBuildInProgress() ? 1 : 0) : -1,
			NavSys ? NavSys->GetNavigationBounds().Num() : -1);
	}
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
	NextNavRetryTime = 0.f;
	LastMoveIssueTime = -1.f;
	bDirectSteering = false;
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

	AActor* PreviousTarget = CurrentTarget;
	if (!IsValid(CurrentTarget) || !IsTargetAlive(CurrentTarget))
	{
		CurrentTarget = FindBestTarget();
	}

	const float CurrentDist = CurrentTarget
		? FVector::Dist2D(ControlledEnemy->GetActorLocation(), CurrentTarget->GetActorLocation())
		: TNumericLimits<float>::Max();

	if (CurrentTarget && CurrentDist > Data->TargetSearchRange * 1.25f)
	{
		CurrentTarget = FindBestTarget();
	}

	if (CurrentTarget != PreviousTarget)
	{
		NextRepathTime = 0.f;
		NextNavRetryTime = 0.f;
		LastMoveIssueTime = -1.f;
		bDirectSteering = false;
		UE_LOG(LogTDGame, Log, TEXT("%s acquired target %s (dist %.0f)"), *ControlledEnemy->GetName(),
			*GetNameSafe(CurrentTarget), IsValid(CurrentTarget)
				? FVector::Dist2D(ControlledEnemy->GetActorLocation(), CurrentTarget->GetActorLocation())
				: -1.f);
	}

	if (!CurrentTarget)
	{
		StopMovement();
		bDirectSteering = false;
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
		bDirectSteering = false;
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
			bDirectSteering = false;
			return;
		}
	}

	if (ControlledEnemy->GetAIState() != ETDEnemyAIState::Chasing)
	{
		ControlledEnemy->SetAIState(ETDEnemyAIState::Chasing);
	}

	// Keep the navmesh stop distance well inside AttackRange (bStopOnOverlap also adds the goal radius).
	const float AcceptanceRadius = FMath::Max(20.f, Data->AttackRange * 0.5f);

	if (!bDirectSteering)
	{
		if (Now >= NextRepathTime)
		{
			const EPathFollowingRequestResult::Type MoveResult = MoveToActor(CurrentTarget, AcceptanceRadius, true, true, true, nullptr, true);
			NextRepathTime = Now + 0.35f;
			LastMoveIssueTime = Now;
			UE_LOG(LogTDGame, Verbose, TEXT("%s MoveToActor result=%d dist=%.0f status=%d"), *ControlledEnemy->GetName(), (int32)MoveResult, Distance, (int32)GetMoveStatus());
			if (MoveResult == EPathFollowingRequestResult::Failed)
			{
				bDirectSteering = true;
				NextNavRetryTime = Now + 1.f;
				UE_LOG(LogTDGame, Log, TEXT("%s nav path not ready, using direct steering fallback."), *ControlledEnemy->GetName());
			}
		}
		else if (LastMoveIssueTime >= 0.f && Now - LastMoveIssueTime > 0.2f && GetMoveStatus() != EPathFollowingStatus::Moving)
		{
			// NavMesh path ended (e.g. partial path to a disconnected ledge) but target is still out of range.
			bDirectSteering = true;
			NextNavRetryTime = Now + 1.f;
			UE_LOG(LogTDGame, Log, TEXT("%s nav path stalled, using direct steering fallback. dist=%.0f status=%d age=%.2f"),
				*ControlledEnemy->GetName(), Distance, (int32)GetMoveStatus(), Now - LastMoveIssueTime);
		}
	}

	if (bDirectSteering)
	{
		FVector ToTarget = CurrentTarget->GetActorLocation() - ControlledEnemy->GetActorLocation();
		ToTarget.Z = 0.f;
		if (!ToTarget.IsNearlyZero())
		{
			ControlledEnemy->AddMovementInput(ToTarget.GetSafeNormal(), 1.f);
		}

		// Periodically try the NavMesh again (it may still be generating at level start).
		if (Now >= NextNavRetryTime)
		{
			if (UNavigationSystemV1* NavSys = UNavigationSystemV1::GetCurrent(GetWorld()))
			{
				if (ANavigationData* NavData = NavSys->GetDefaultNavDataInstance(FNavigationSystem::DontCreate))
				{
					const FPathFindingQuery Query(ControlledEnemy, *NavData, ControlledEnemy->GetNavAgentLocation(), CurrentTarget->GetActorLocation());
					const FPathFindingResult PathResult = NavSys->FindPathSync(Query);
					const bool bPartial = PathResult.Path.IsValid() && PathResult.Path->IsPartial();
					const float PathLen = PathResult.Path.IsValid() ? PathResult.Path->GetLength() : -1.f;
					UE_LOG(LogTDGame, Verbose, TEXT("%s FindPathSync result=%d partial=%d len=%.0f bounds=%d building=%d"),
						*ControlledEnemy->GetName(), (int32)PathResult.Result,
						bPartial ? 1 : 0, PathLen,
						NavSys->GetNavigationBounds().Num(), NavSys->IsNavigationBuildInProgress() ? 1 : 0);
				}
			}
			const EPathFollowingRequestResult::Type RetryResult = MoveToActor(CurrentTarget, AcceptanceRadius, true, true, true, nullptr, true);
			LastMoveIssueTime = Now;
			UE_LOG(LogTDGame, Verbose, TEXT("%s nav retry result=%d dist=%.0f"), *ControlledEnemy->GetName(), (int32)RetryResult, Distance);
			if (RetryResult == EPathFollowingRequestResult::RequestSuccessful
				|| RetryResult == EPathFollowingRequestResult::AlreadyAtGoal)
			{
				bDirectSteering = false;
				NextRepathTime = Now + 0.35f;
				UE_LOG(LogTDGame, Log, TEXT("%s nav path available again, resuming NavMesh movement."), *ControlledEnemy->GetName());
			}
			else
			{
				NextNavRetryTime = Now + 1.f;
			}
		}
	}
}
