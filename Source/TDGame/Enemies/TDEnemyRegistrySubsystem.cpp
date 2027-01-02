#include "Enemies/TDEnemyRegistrySubsystem.h"
#include "Enemies/TDEnemyCharacter.h"

void UTDEnemyRegistrySubsystem::RegisterEnemy(ATDEnemyCharacter* Enemy)
{
	if (Enemy && !AliveEnemies.Contains(Enemy))
	{
		AliveEnemies.Add(Enemy);
	}
}

void UTDEnemyRegistrySubsystem::NotifyEnemyDied(ATDEnemyCharacter* Enemy)
{
	if (!Enemy)
	{
		return;
	}
	AliveEnemies.Remove(Enemy);
	OnEnemyDied.Broadcast(Enemy);
}

int32 UTDEnemyRegistrySubsystem::GetAliveEnemyCount() const
{
	return AliveEnemies.Num();
}

ATDEnemyCharacter* UTDEnemyRegistrySubsystem::FindNearestEnemy(const FVector& Location, float MaxRange) const
{
	ATDEnemyCharacter* Best = nullptr;
	float BestDistSq = MaxRange > 0.f ? FMath::Square(MaxRange) : TNumericLimits<float>::Max();
	for (ATDEnemyCharacter* Enemy : AliveEnemies)
	{
		if (!IsValid(Enemy) || Enemy->IsDead())
		{
			continue;
		}
		const float DistSq = FVector::DistSquared(Location, Enemy->GetActorLocation());
		if (DistSq <= BestDistSq)
		{
			BestDistSq = DistSq;
			Best = Enemy;
		}
	}
	return Best;
}
