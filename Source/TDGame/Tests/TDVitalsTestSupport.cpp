// Copyright Epic Games, Inc. All Rights Reserved.

#include "Tests/TDVitalsTestSupport.h"

#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/WorldSettings.h"
#include "Vitals/TDVitalsComponent.h"

namespace TDGameTests
{
	bool FScopedTestWorld::Create()
	{
		if (World)
		{
			return true;
		}

		if (!GEngine)
		{
			return false;
		}

		World = UWorld::CreateWorld(EWorldType::Game, false);
		if (!World)
		{
			return false;
		}

		World->SetShouldTick(false);
		World->AddToRoot();

		GameInstance = NewObject<UGameInstance>(GEngine);
		FWorldContext& WorldContext = GEngine->CreateNewWorldContext(EWorldType::Game);
		WorldContext.OwningGameInstance = GameInstance;
		World->SetGameInstance(GameInstance);
		WorldContext.SetCurrentWorld(World);
		GameInstance->Init();

		FURL URL;
		if (AWorldSettings* WorldSettings = World->GetWorldSettings())
		{
			WorldSettings->DefaultGameMode = AGameModeBase::StaticClass();
		}
		World->SetGameMode(URL);
		World->InitializeActorsForPlay(URL);
		World->BeginPlay();

		return true;
	}

	void FScopedTestWorld::Destroy()
	{
		if (!World)
		{
			return;
		}

		if (World->HasBegunPlay())
		{
			World->BeginTearingDown();
			World->EndPlay(EEndPlayReason::Quit);
		}

		World->RemoveFromRoot();
		if (World->GetGameInstance())
		{
			World->GetGameInstance()->Shutdown();
		}

		if (GEngine)
		{
			GEngine->DestroyWorldContext(World);
		}
		World->DestroyWorld(false);

		World = nullptr;
		GameInstance = nullptr;
	}

	FScopedTestWorld::~FScopedTestWorld()
	{
		Destroy();
	}

	ACharacter* SpawnCharacter(FScopedTestWorld& TestWorld)
	{
		if (!TestWorld.World)
		{
			return nullptr;
		}

		ACharacter* Character = TestWorld.World->SpawnActor<ACharacter>(FVector::ZeroVector, FRotator::ZeroRotator);
		if (Character && Character->GetCharacterMovement())
		{
			Character->GetCharacterMovement()->MaxWalkSpeed = 500.f;
		}
		return Character;
	}

	UTDVitalsComponent* CreateVitals(ACharacter* Character)
	{
		return CreateVitals(Character, [](UTDVitalsComponent*) {});
	}

	UTDVitalsComponent* CreateVitals(ACharacter* Character, TFunction<void(UTDVitalsComponent*)> Configure)
	{
		if (!Character)
		{
			return nullptr;
		}

		UTDVitalsComponent* Vitals = NewObject<UTDVitalsComponent>(Character, TEXT("TestVitals"));
		if (!Vitals)
		{
			return nullptr;
		}

		if (Configure)
		{
			Configure(Vitals);
		}

		Character->AddInstanceComponent(Vitals);
		Vitals->RegisterComponent();
		return Vitals;
	}

	void TickVitals(UTDVitalsComponent* Vitals, float DeltaTime)
	{
		if (Vitals)
		{
			// TickComponent is protected on UTDVitalsComponent; dispatch through the base interface.
			UActorComponent* Component = Vitals;
			Component->TickComponent(DeltaTime, LEVELTICK_All, nullptr);
		}
	}
}

void UTDVitalsTestListener::ClearCounters()
{
	HealthChangedCount = 0;
	LastHealth = 0.f;
	LastMaxHealth = 0.f;
	HungerChangedCount = 0;
	LastHunger = 0.f;
	LastMaxHunger = 0.f;
	ThirstChangedCount = 0;
	LastThirst = 0.f;
	LastMaxThirst = 0.f;
	TemperatureChangedCount = 0;
	LastTemperature = 0.f;
	DeathCount = 0;
}

void UTDVitalsTestListener::HandleHealthChanged(float CurrentValue, float MaxValue)
{
	++HealthChangedCount;
	LastHealth = CurrentValue;
	LastMaxHealth = MaxValue;
}

void UTDVitalsTestListener::HandleHungerChanged(float CurrentValue, float MaxValue)
{
	++HungerChangedCount;
	LastHunger = CurrentValue;
	LastMaxHunger = MaxValue;
}

void UTDVitalsTestListener::HandleThirstChanged(float CurrentValue, float MaxValue)
{
	++ThirstChangedCount;
	LastThirst = CurrentValue;
	LastMaxThirst = MaxValue;
}

void UTDVitalsTestListener::HandleTemperatureChanged(float NewTemperature)
{
	++TemperatureChangedCount;
	LastTemperature = NewTemperature;
}

void UTDVitalsTestListener::HandleDeath()
{
	++DeathCount;
}

void UTDVitalsTestHUDWidget::CreateTestWidgets()
{
	HealthBar = NewObject<UProgressBar>(this, TEXT("TestHealthBar"));
	HealthValueText = NewObject<UTextBlock>(this, TEXT("TestHealthValueText"));
	HungerBar = NewObject<UProgressBar>(this, TEXT("TestHungerBar"));
	HungerValueText = NewObject<UTextBlock>(this, TEXT("TestHungerValueText"));
	ThirstBar = NewObject<UProgressBar>(this, TEXT("TestThirstBar"));
	ThirstValueText = NewObject<UTextBlock>(this, TEXT("TestThirstValueText"));
	TemperatureGauge = NewObject<UCanvasPanel>(this, TEXT("TestTemperatureGauge"));
	TemperatureColdZone = NewObject<UBorder>(this, TEXT("TestTemperatureColdZone"));
	TemperatureComfortZone = NewObject<UBorder>(this, TEXT("TestTemperatureComfortZone"));
	TemperatureHotZone = NewObject<UBorder>(this, TEXT("TestTemperatureHotZone"));
	TemperatureMarker = NewObject<UBorder>(this, TEXT("TestTemperatureMarker"));
	TemperatureValueText = NewObject<UTextBlock>(this, TEXT("TestTemperatureValueText"));
}
