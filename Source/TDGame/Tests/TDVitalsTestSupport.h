// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Vitals/TDVitalHUDWidget.h"
#include "TDVitalsTestSupport.generated.h"

class ACharacter;
class UBorder;
class UCanvasPanel;
class UGameInstance;
class UProgressBar;
class UTextBlock;
class UTDVitalsComponent;
class UWorld;

namespace TDGameTests
{
	/** Minimal game world used to exercise components that rely on BeginPlay. */
	struct FScopedTestWorld
	{
		UWorld* World = nullptr;
		UGameInstance* GameInstance = nullptr;

		bool Create();
		void Destroy();
		~FScopedTestWorld();
	};

	ACharacter* SpawnCharacter(FScopedTestWorld& TestWorld);
	UTDVitalsComponent* CreateVitals(ACharacter* Character);
	UTDVitalsComponent* CreateVitals(ACharacter* Character, TFunction<void(UTDVitalsComponent*)> Configure);
	void TickVitals(UTDVitalsComponent* Vitals, float DeltaTime);
}

/** Records delegate broadcasts from UTDVitalsComponent. */
UCLASS()
class UTDVitalsTestListener : public UObject
{
	GENERATED_BODY()

public:

	int32 HealthChangedCount = 0;
	float LastHealth = 0.f;
	float LastMaxHealth = 0.f;

	int32 HungerChangedCount = 0;
	float LastHunger = 0.f;
	float LastMaxHunger = 0.f;

	int32 ThirstChangedCount = 0;
	float LastThirst = 0.f;
	float LastMaxThirst = 0.f;

	int32 TemperatureChangedCount = 0;
	float LastTemperature = 0.f;

	int32 DeathCount = 0;

	void ClearCounters();

	UFUNCTION()
	void HandleHealthChanged(float CurrentValue, float MaxValue);

	UFUNCTION()
	void HandleHungerChanged(float CurrentValue, float MaxValue);

	UFUNCTION()
	void HandleThirstChanged(float CurrentValue, float MaxValue);

	UFUNCTION()
	void HandleTemperatureChanged(float NewTemperature);

	UFUNCTION()
	void HandleDeath();
};

/** Concrete HUD subclass that exposes widget references for tests. */
UCLASS()
class UTDVitalsTestHUDWidget : public UTDVitalHUDWidget
{
	GENERATED_BODY()

public:

	void CreateTestWidgets();
	void RefreshAllForTest() { RefreshAll(); }

	UProgressBar* GetHealthBarForTest() const { return HealthBar; }
	UProgressBar* GetHungerBarForTest() const { return HungerBar; }
	UProgressBar* GetThirstBarForTest() const { return ThirstBar; }
	UTextBlock* GetHealthValueTextForTest() const { return HealthValueText; }
	UTextBlock* GetHungerValueTextForTest() const { return HungerValueText; }
	UTextBlock* GetThirstValueTextForTest() const { return ThirstValueText; }
	UTextBlock* GetTemperatureValueTextForTest() const { return TemperatureValueText; }

	FLinearColor GetHealthColorForTest() const { return HealthColor; }
	FLinearColor GetCriticalColorForTest() const { return CriticalColor; }
	FLinearColor GetHungerColorForTest() const { return HungerColor; }
	FLinearColor GetThirstColorForTest() const { return ThirstColor; }
	FLinearColor GetTemperatureColdColorForTest() const { return TemperatureColdColor; }
	FLinearColor GetTemperatureHotColorForTest() const { return TemperatureHotColor; }
};
