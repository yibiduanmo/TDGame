#include "Enemies/TDEnemyCharacter.h"
#include "Enemies/TDEnemyDataAsset.h"
#include "Enemies/TDEnemyAIController.h"
#include "Enemies/TDEnemyRegistrySubsystem.h"
#include "Animation/AnimMontage.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/DamageEvents.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "TDGame.h"
#include "Vitals/TDVitalsComponent.h"

ATDEnemyCharacter::ATDEnemyCharacter()
{
	AIControllerClass = ATDEnemyAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	GetCapsuleComponent()->InitCapsuleSize(50.f, 65.f);

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	// The skeletal mesh pivot is at the feet; capsule origin is at its center.
	GetMesh()->SetRelativeLocation(FVector(0.f, 0.f, -65.f));
	GetMesh()->SetRelativeRotation(FRotator::ZeroRotator);

	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->bOrientRotationToMovement = true;
	Move->bCanWalkOffLedges = true;
	Move->RotationRate = FRotator(0.f, 720.f, 0.f);
	Move->MaxWalkSpeed = 400.f;
	Move->MaxAcceleration = 2400.f;
	Move->BrakingDecelerationWalking = 1800.f;
	// Crowd separation for packs of enemies.
	Move->bUseRVOAvoidance = true;
	Move->AvoidanceConsiderationRadius = 140.f;
	Move->AvoidanceWeight = 0.5f;
	Move->bRequestedMoveUseAcceleration = true;
}

void ATDEnemyCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (EnemyData)
	{
		MaxHealth = FMath::Max(1.f, EnemyData->MaxHealth);
		CurrentHealth = MaxHealth;
		if (UCharacterMovementComponent* Move = GetCharacterMovement())
		{
			Move->MaxWalkSpeed = EnemyData->MoveSpeed;
		}
	}
	else
	{
		MaxHealth = 30.f;
		CurrentHealth = MaxHealth;
		UE_LOG(LogTDGame, Warning, TEXT("%s has no EnemyData assigned."), *GetName());
	}

	if (UAnimInstance* Anim = GetMesh()->GetAnimInstance())
	{
		Anim->OnMontageEnded.AddDynamic(this, &ATDEnemyCharacter::HandleMontageEnded);
		Anim->OnPlayMontageNotifyBegin.AddDynamic(this, &ATDEnemyCharacter::HandleMontageNotifyBegin);
	}

	if (UTDEnemyRegistrySubsystem* Registry = GetWorld()->GetSubsystem<UTDEnemyRegistrySubsystem>())
	{
		Registry->RegisterEnemy(this);
	}

	AIState = ETDEnemyAIState::Idle;
	UE_LOG(LogTDGame, Log, TEXT("Enemy %s BeginPlay Data=%s Controller=%s Location=%s"),
		*GetName(), *GetNameSafe(EnemyData), *GetNameSafe(GetController()), *GetActorLocation().ToCompactString());

	if (EnemyData && EnemyData->bUseSpawnHowl && EnemyData->HowlSpawnMontage)
	{
		PlaySpawnHowl();
	}
}

void ATDEnemyCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
}

bool ATDEnemyCharacter::IsActionLocked() const
{
	return AIState == ETDEnemyAIState::Attacking
		|| AIState == ETDEnemyAIState::HitReact
		|| AIState == ETDEnemyAIState::Spawning;
}

void ATDEnemyCharacter::SetAIState(ETDEnemyAIState NewState)
{
	AIState = NewState;
}

bool ATDEnemyCharacter::PlaySpawnHowl()
{
	if (!EnemyData || !EnemyData->HowlSpawnMontage || IsDead())
	{
		return false;
	}

	GetCharacterMovement()->StopMovementImmediately();
	const float Length = PlayAnimMontage(EnemyData->HowlSpawnMontage, 1.f);
	if (Length > 0.f)
	{
		ActiveMontage = EnemyData->HowlSpawnMontage;
		AIState = ETDEnemyAIState::Spawning;
		return true;
	}
	return false;
}

float ATDEnemyCharacter::StartAttack(AActor* Target, bool bPounce)
{
	if (!IsValid(Target) || IsDead() || IsActionLocked() || !EnemyData)
	{
		return 0.f;
	}

	UAnimMontage* Montage = bPounce ? EnemyData->AttackPounceMontage.Get() : EnemyData->AttackBiteMontage.Get();
	if (!Montage)
	{
		return 0.f;
	}

	FaceTarget(Target);
	GetCharacterMovement()->StopMovementImmediately();

	CurrentAttackTarget = Target;
	bCurrentAttackIsPounce = bPounce;
	bDidAttackHit = false;
	AIState = ETDEnemyAIState::Attacking;

	const float Length = PlayAnimMontage(Montage, 1.f);
	if (Length <= 0.f)
	{
		CurrentAttackTarget = nullptr;
		bCurrentAttackIsPounce = false;
		AIState = ETDEnemyAIState::Idle;
		return 0.f;
	}

	ActiveMontage = Montage;
	return Length;
}

void ATDEnemyCharacter::FaceTarget(const AActor* Target)
{
	if (!IsValid(Target))
	{
		return;
	}

	FVector ToTarget = Target->GetActorLocation() - GetActorLocation();
	ToTarget.Z = 0.f;
	if (!ToTarget.IsNearlyZero())
	{
		SetActorRotation(FRotator(0.f, ToTarget.Rotation().Yaw, 0.f));
	}
}

void ATDEnemyCharacter::StopAction()
{
	if (bIsPouncing)
	{
		StopPounce();
	}

	ActiveMontage = nullptr;
	CurrentAttackTarget = nullptr;
	bCurrentAttackIsPounce = false;
	bDidAttackHit = false;

	if (UAnimInstance* Anim = GetMesh()->GetAnimInstance())
	{
		if (Anim->IsAnyMontagePlaying())
		{
			Anim->StopAllMontages(0.1f);
		}
	}

	if (!IsDead())
	{
		AIState = ETDEnemyAIState::Idle;
	}
}

void ATDEnemyCharacter::HandleMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	if (IsDead() || Montage != ActiveMontage)
	{
		return;
	}

	if (bIsPouncing)
	{
		StopPounce();
	}

	ActiveMontage = nullptr;
	CurrentAttackTarget = nullptr;
	bCurrentAttackIsPounce = false;
	bDidAttackHit = false;

	if (AIState == ETDEnemyAIState::Attacking
		|| AIState == ETDEnemyAIState::HitReact
		|| AIState == ETDEnemyAIState::Spawning)
	{
		AIState = ETDEnemyAIState::Idle;
	}
}

void ATDEnemyCharacter::HandleMontageNotifyBegin(FName NotifyName, const FBranchingPointNotifyPayload& BranchingPointPayload)
{
	if (AIState != ETDEnemyAIState::Attacking)
	{
		return;
	}

	if (NotifyName == FName(TEXT("PounceLaunch")))
	{
		StartPounce();
	}
	else if (NotifyName == FName(TEXT("AttackHitWindow")))
	{
		PerformAttackHit();
		StopPounce();
	}
}

void ATDEnemyCharacter::StartPounce()
{
	if (!EnemyData || IsDead())
	{
		return;
	}

	FVector Direction = GetActorForwardVector();
	if (AActor* Target = CurrentAttackTarget.Get())
	{
		FVector ToTarget = Target->GetActorLocation() - GetActorLocation();
		ToTarget.Z = 0.f;
		if (!ToTarget.IsNearlyZero())
		{
			Direction = ToTarget.GetSafeNormal();
		}
	}

	bIsPouncing = true;
	const FVector LaunchVelocity = Direction * EnemyData->PounceSpeed + FVector(0.f, 0.f, EnemyData->PounceUpwardSpeed);
	LaunchCharacter(LaunchVelocity, true, true);
}

void ATDEnemyCharacter::StopPounce()
{
	if (!bIsPouncing)
	{
		return;
	}

	bIsPouncing = false;
	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		FVector Velocity = Move->Velocity;
		Velocity.X = 0.f;
		Velocity.Y = 0.f;
		if (Velocity.Z < 0.f)
		{
			Velocity.Z = 0.f;
		}
		Move->Velocity = Velocity;
	}
}

void ATDEnemyCharacter::PerformAttackHit()
{
	if (bDidAttackHit || IsDead() || !EnemyData)
	{
		return;
	}

	bDidAttackHit = true;
	AActor* Target = CurrentAttackTarget.Get();
	if (!IsValid(Target))
	{
		return;
	}

	FVector ToTarget = Target->GetActorLocation() - GetActorLocation();
	ToTarget.Z = 0.f;
	const float Distance = ToTarget.Size();
	if (Distance > EnemyData->AttackRange + EnemyData->AttackHitTolerance)
	{
		return;
	}

	const float Damage = EnemyData->AttackDamage * (bCurrentAttackIsPounce ? EnemyData->PounceDamageMultiplier : 1.f);
	ApplyDamageToTarget(Target, Damage);
}

void ATDEnemyCharacter::ApplyDamageToTarget(AActor* Target, float Damage)
{
	if (!IsValid(Target) || Damage <= 0.f)
	{
		return;
	}

	if (Target->Implements<UTDEnemyAttackTarget>())
	{
		ITDEnemyAttackTarget::Execute_ApplyEnemyDamage(Target, Damage, this);
	}
	else if (UTDVitalsComponent* Vitals = Target->FindComponentByClass<UTDVitalsComponent>())
	{
		Vitals->ApplyDamage(Damage);
	}
	else
	{
		UGameplayStatics::ApplyDamage(Target, Damage, GetController(), this, nullptr);
	}
}

float ATDEnemyCharacter::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (DamageAmount <= 0.f || IsDead() || !EnemyData)
	{
		return 0.f;
	}

	const float Armor = FMath::Max(0.f, EnemyData->Armor);
	const float Reduction = Armor > 0.f ? FMath::Clamp(Armor / (Armor + 100.f), 0.f, 0.9f) : 0.f;
	const float FinalDamage = DamageAmount * (1.f - Reduction);
	const float AppliedDamage = FMath::Min(FinalDamage, CurrentHealth);
	if (AppliedDamage <= 0.f)
	{
		return 0.f;
	}

	CurrentHealth -= AppliedDamage;
	OnHealthChanged.Broadcast(CurrentHealth, MaxHealth);

	if (CurrentHealth <= 0.f)
	{
		Die(DamageCauser);
		return AppliedDamage;
	}

	const float Now = GetWorld()->GetTimeSeconds();
	if (EnemyData->HitReactMontage && Now - LastHitReactTime >= EnemyData->HitReactCooldown)
	{
		if (AIState == ETDEnemyAIState::Attacking || AIState == ETDEnemyAIState::Spawning)
		{
			StopAction();
		}

		LastHitReactTime = Now;
		GetCharacterMovement()->StopMovementImmediately();
		const float Length = PlayAnimMontage(EnemyData->HitReactMontage, 1.f);
		if (Length > 0.f)
		{
			ActiveMontage = EnemyData->HitReactMontage;
			AIState = ETDEnemyAIState::HitReact;
		}
	}

	return AppliedDamage;
}

void ATDEnemyCharacter::Die(AActor* DamageCauser)
{
	if (IsDead())
	{
		return;
	}

	CurrentHealth = 0.f;
	OnHealthChanged.Broadcast(CurrentHealth, MaxHealth);
	AIState = ETDEnemyAIState::Dead;

	if (bIsPouncing)
	{
		bIsPouncing = false;
	}

	if (AController* EnemyController = GetController())
	{
		EnemyController->StopMovement();
	}
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	if (UAnimInstance* Anim = GetMesh()->GetAnimInstance())
	{
		Anim->StopAllMontages(0.05f);
	}

	float DeathLength = 0.f;
	if (EnemyData && EnemyData->DeathMontage)
	{
		DeathLength = PlayAnimMontage(EnemyData->DeathMontage, 1.f);
		ActiveMontage = EnemyData->DeathMontage;
	}
	else
	{
		ActiveMontage = nullptr;
	}

	if (UTDEnemyRegistrySubsystem* Registry = GetWorld()->GetSubsystem<UTDEnemyRegistrySubsystem>())
	{
		Registry->NotifyEnemyDied(this);
	}
	OnEnemyDied.Broadcast(this);

	const float LifeSpan = (DeathLength > 0.f ? DeathLength : 1.2f) + (EnemyData ? EnemyData->CorpseLifetime : 3.f);
	SetLifeSpan(FMath::Max(0.5f, LifeSpan));
}
