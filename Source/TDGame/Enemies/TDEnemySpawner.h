#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TDEnemySpawner.generated.h"

class ATDEnemyCharacter;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FTDOnWaveCleared, int32, WaveIndex);

/**
 * Wave spawner for enemy groups. Spawns enemies on navigation-reachable points around the actor.
 * Can be triggered manually (StartWave) or run automatic waves (StartAutoWaves / bAutoStartOnBeginPlay).
 */
UCLASS()
class TDGAME_API ATDEnemySpawner : public AActor
{
	GENERATED_BODY()

public:
	ATDEnemySpawner();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Starts one wave with the given number of enemies (resets the current wave counters). */
	UFUNCTION(BlueprintCallable, Category="TD|Spawner")
	void StartWave(int32 EnemiesToSpawn);

	/** Starts automatic waves using EnemiesPerWave / TotalWaves / WaveCooldown. */
	UFUNCTION(BlueprintCallable, Category="TD|Spawner")
	void StartAutoWaves();

	UFUNCTION(BlueprintCallable, Category="TD|Spawner")
	void StopSpawning();

	UFUNCTION(BlueprintPure, Category="TD|Spawner")
	int32 GetAliveCount() const { return AliveInWave; }

	UFUNCTION(BlueprintPure, Category="TD|Spawner")
	bool IsWaveActive() const { return bWaveActive; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner")
	TSubclassOf<ATDEnemyCharacter> EnemyClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner", meta=(ClampMin=1))
	int32 EnemiesPerWave = 5;

	/** 0 = infinite waves in auto mode. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner", meta=(ClampMin=0))
	int32 TotalWaves = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner", meta=(ClampMin=0))
	float SpawnInterval = 0.6f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner", meta=(ClampMin=0))
	float InitialDelay = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner", meta=(ClampMin=0))
	float WaveCooldown = 12.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner", meta=(ClampMin=0, Units="cm"))
	float SpawnRadius = 140.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner")
	bool bAutoStartOnBeginPlay = false;

	UPROPERTY(BlueprintAssignable, Category="Spawner|Events")
	FTDOnWaveCleared OnWaveCleared;

protected:
	UFUNCTION()
	void SpawnNextEnemy();

	UFUNCTION()
	void HandleEnemyDied(ATDEnemyCharacter* Enemy);

	void StartNextAutoWave();
	void CheckWaveCleared();

	FTimerHandle SpawnTimer;
	FTimerHandle WaveTimer;

	int32 PendingSpawns = 0;
	int32 AliveInWave = 0;
	int32 WavesStarted = 0;
	int32 WavesFinished = 0;
	bool bWaveActive = false;
	bool bAutoWaveMode = false;
};
