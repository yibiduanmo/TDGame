#include "Enemies/TDEnemySpawner.h"
#include "Enemies/TDEnemyCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "NavigationSystem.h"
#include "TDGame.h"
#include "TimerManager.h"

ATDEnemySpawner::ATDEnemySpawner()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ATDEnemySpawner::BeginPlay()
{
	Super::BeginPlay();

	if (bAutoStartOnBeginPlay)
	{
		StartAutoWaves();
	}
}

void ATDEnemySpawner::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(SpawnTimer);
		World->GetTimerManager().ClearTimer(WaveTimer);
	}
	Super::EndPlay(EndPlayReason);
}

void ATDEnemySpawner::StartWave(int32 EnemiesToSpawn)
{
	if (!EnemyClass || EnemiesToSpawn <= 0 || !GetWorld())
	{
		return;
	}

	GetWorld()->GetTimerManager().ClearTimer(SpawnTimer);
	GetWorld()->GetTimerManager().ClearTimer(WaveTimer);

	bWaveActive = true;
	PendingSpawns = EnemiesToSpawn;
	AliveInWave = 0;
	++WavesStarted;

	if (InitialDelay > 0.f)
	{
		GetWorld()->GetTimerManager().SetTimer(SpawnTimer, this, &ATDEnemySpawner::SpawnNextEnemy, InitialDelay, false);
	}
	else
	{
		SpawnNextEnemy();
	}
}

void ATDEnemySpawner::StartAutoWaves()
{
	bAutoWaveMode = true;
	WavesStarted = 0;
	WavesFinished = 0;
	StartWave(FMath::Max(1, EnemiesPerWave));
}

void ATDEnemySpawner::StopSpawning()
{
	bAutoWaveMode = false;
	PendingSpawns = 0;
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(SpawnTimer);
		World->GetTimerManager().ClearTimer(WaveTimer);
	}
}

void ATDEnemySpawner::StartNextAutoWave()
{
	if (bAutoWaveMode)
	{
		StartWave(FMath::Max(1, EnemiesPerWave));
	}
}

void ATDEnemySpawner::SpawnNextEnemy()
{
	UWorld* World = GetWorld();
	if (!World || !EnemyClass)
	{
		return;
	}

	if (PendingSpawns <= 0)
	{
		CheckWaveCleared();
		return;
	}

	FVector SpawnLocation = GetActorLocation();
	FVector RandomNavLocation = SpawnLocation;
	if (SpawnRadius > 0.f
		&& UNavigationSystemV1::K2_GetRandomReachablePointInRadius(World, GetActorLocation(), RandomNavLocation, SpawnRadius))
	{
		SpawnLocation = RandomNavLocation;
	}

	float CapsuleHalfHeight = 65.f;
	if (const ATDEnemyCharacter* DefaultEnemy = EnemyClass->GetDefaultObject<ATDEnemyCharacter>())
	{
		if (const UCapsuleComponent* DefaultCapsule = DefaultEnemy->GetCapsuleComponent())
		{
			CapsuleHalfHeight = DefaultCapsule->GetScaledCapsuleHalfHeight();
		}
	}
	SpawnLocation.Z += CapsuleHalfHeight + 5.f;

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	const FRotator SpawnRotation(0.f, FMath::FRandRange(0.f, 360.f), 0.f);
	ATDEnemyCharacter* Spawned = World->SpawnActor<ATDEnemyCharacter>(EnemyClass, SpawnLocation, SpawnRotation, SpawnParams);
	--PendingSpawns;

	if (Spawned)
	{
		++AliveInWave;
		Spawned->OnEnemyDied.AddDynamic(this, &ATDEnemySpawner::HandleEnemyDied);
	}
	else
	{
		UE_LOG(LogTDGame, Warning, TEXT("EnemySpawner %s failed to spawn enemy."), *GetName());
	}

	if (PendingSpawns > 0)
	{
		World->GetTimerManager().SetTimer(SpawnTimer, this, &ATDEnemySpawner::SpawnNextEnemy, FMath::Max(0.05f, SpawnInterval), false);
	}
	else
	{
		CheckWaveCleared();
	}
}

void ATDEnemySpawner::HandleEnemyDied(ATDEnemyCharacter* Enemy)
{
	AliveInWave = FMath::Max(0, AliveInWave - 1);
	CheckWaveCleared();
}

void ATDEnemySpawner::CheckWaveCleared()
{
	if (!bWaveActive || PendingSpawns > 0 || AliveInWave > 0)
	{
		return;
	}

	bWaveActive = false;
	++WavesFinished;
	OnWaveCleared.Broadcast(WavesFinished);

	if (bAutoWaveMode && GetWorld())
	{
		if (TotalWaves <= 0 || WavesFinished < TotalWaves)
		{
			if (WaveCooldown > 0.f)
			{
				GetWorld()->GetTimerManager().SetTimer(WaveTimer, this, &ATDEnemySpawner::StartNextAutoWave, WaveCooldown, false);
			}
			else
			{
				StartNextAutoWave();
			}
		}
		else
		{
			bAutoWaveMode = false;
		}
	}
}
