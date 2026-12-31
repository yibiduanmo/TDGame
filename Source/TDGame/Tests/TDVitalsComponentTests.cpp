// Copyright Epic Games, Inc. All Rights Reserved.

#include "Misc/AutomationTest.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Tests/TDVitalsTestSupport.h"
#include "UObject/StrongObjectPtr.h"
#include "Vitals/TDVitalsComponent.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr float FloatTolerance = 1.e-3f;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDVitalsDamageHealAndDeathTest, "TDGame.Vitals.DamageHealAndDeath", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTDVitalsDamageHealAndDeathTest::RunTest(const FString& Parameters)
{
	TDGameTests::FScopedTestWorld TestWorld;
	if (!TestTrue(TEXT("Create test world"), TestWorld.Create()))
	{
		return false;
	}

	ACharacter* Character = TDGameTests::SpawnCharacter(TestWorld);
	if (!TestNotNull(TEXT("Spawn character"), Character))
	{
		return false;
	}

	UTDVitalsComponent* Vitals = TDGameTests::CreateVitals(Character);
	if (!TestNotNull(TEXT("Create vitals component"), Vitals))
	{
		return false;
	}

	TestEqual(TEXT("Initial health equals MaxHealth"), Vitals->GetHealth(), 100.f, FloatTolerance);
	TestEqual(TEXT("Initial health percent is one"), Vitals->GetHealthPercent(), 1.f, FloatTolerance);
	TestFalse(TEXT("Character starts alive"), Vitals->IsDead());

	TestEqual(TEXT("ApplyDamage returns actual damage"), Vitals->ApplyDamage(25.f), 25.f, FloatTolerance);
	TestEqual(TEXT("Health reduced by damage"), Vitals->GetHealth(), 75.f, FloatTolerance);
	TestEqual(TEXT("Health percent reflects damage"), Vitals->GetHealthPercent(), 0.75f, FloatTolerance);

	TestEqual(TEXT("Zero damage is ignored"), Vitals->ApplyDamage(0.f), 0.f, FloatTolerance);
	TestEqual(TEXT("Negative damage is ignored"), Vitals->ApplyDamage(-10.f), 0.f, FloatTolerance);
	TestEqual(TEXT("Ignored damage leaves health unchanged"), Vitals->GetHealth(), 75.f, FloatTolerance);

	TestEqual(TEXT("Heal returns actual healed amount"), Vitals->Heal(10.f), 10.f, FloatTolerance);
	TestEqual(TEXT("Health increased by heal"), Vitals->GetHealth(), 85.f, FloatTolerance);
	TestEqual(TEXT("Heal clamps to MaxHealth and returns only missing health"), Vitals->Heal(1000.f), 15.f, FloatTolerance);
	TestEqual(TEXT("Health clamped at MaxHealth"), Vitals->GetHealth(), 100.f, FloatTolerance);
	TestEqual(TEXT("Heal at full health does nothing"), Vitals->Heal(5.f), 0.f, FloatTolerance);

	TestEqual(TEXT("Overkill damage returns remaining health"), Vitals->ApplyDamage(150.f), 100.f, FloatTolerance);
	TestEqual(TEXT("Health clamped at zero"), Vitals->GetHealth(), 0.f, FloatTolerance);
	TestTrue(TEXT("Lethal damage marks component dead"), Vitals->IsDead());
	TestEqual(TEXT("Dead component health percent is zero"), Vitals->GetHealthPercent(), 0.f, FloatTolerance);
	TestEqual(TEXT("Damage after death is ignored"), Vitals->ApplyDamage(10.f), 0.f, FloatTolerance);
	TestEqual(TEXT("Heal after death is ignored"), Vitals->Heal(10.f), 0.f, FloatTolerance);
	TestTrue(TEXT("Death disables movement"), Character->GetCharacterMovement()->MovementMode == MOVE_None);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDVitalsClampingAndPredicatesTest, "TDGame.Vitals.ClampingAndPredicates", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTDVitalsClampingAndPredicatesTest::RunTest(const FString& Parameters)
{
	TDGameTests::FScopedTestWorld TestWorld;
	if (!TestTrue(TEXT("Create test world"), TestWorld.Create()))
	{
		return false;
	}

	ACharacter* Character = TDGameTests::SpawnCharacter(TestWorld);
	if (!TestNotNull(TEXT("Spawn character"), Character))
	{
		return false;
	}

	UTDVitalsComponent* Vitals = TDGameTests::CreateVitals(Character, [](UTDVitalsComponent* Component)
	{
		Component->MaxHealth = 200.f;
		Component->MaxHunger = 150.f;
		Component->MaxThirst = 120.f;
	});
	if (!TestNotNull(TEXT("Create vitals component"), Vitals))
	{
		return false;
	}

	TestEqual(TEXT("BeginPlay initializes health to configured max"), Vitals->GetHealth(), 200.f, FloatTolerance);
	TestEqual(TEXT("BeginPlay initializes hunger to configured max"), Vitals->GetHunger(), 150.f, FloatTolerance);
	TestEqual(TEXT("BeginPlay initializes thirst to configured max"), Vitals->GetThirst(), 120.f, FloatTolerance);

	TestEqual(TEXT("AddHunger clamps at zero"), Vitals->AddHunger(-1000.f), 0.f, FloatTolerance);
	TestTrue(TEXT("Empty stomach is hungry"), Vitals->IsHungry());
	TestTrue(TEXT("Empty stomach is starving"), Vitals->IsStarving());
	TestTrue(TEXT("Empty stomach makes character weak"), Vitals->IsWeak());

	TestEqual(TEXT("AddHunger clamps at MaxHunger"), Vitals->AddHunger(1000.f), 150.f, FloatTolerance);
	TestFalse(TEXT("Full stomach is not hungry"), Vitals->IsHungry());
	TestFalse(TEXT("Full stomach is not starving"), Vitals->IsStarving());

	TestEqual(TEXT("AddHunger can reach exactly the hungry threshold"), Vitals->AddHunger(-130.f), 20.f, FloatTolerance);
	TestFalse(TEXT("Hunger equal to threshold is not hungry"), Vitals->IsHungry());
	TestEqual(TEXT("Just below the threshold"), Vitals->AddHunger(-1.f), 19.f, FloatTolerance);
	TestTrue(TEXT("Hunger below threshold is hungry"), Vitals->IsHungry());

	TestEqual(TEXT("AddThirst clamps at zero"), Vitals->AddThirst(-1000.f), 0.f, FloatTolerance);
	TestTrue(TEXT("Empty thirst is thirsty"), Vitals->IsThirsty());
	TestTrue(TEXT("Empty thirst is dehydrated"), Vitals->IsDehydrated());
	TestTrue(TEXT("Empty thirst makes character weak"), Vitals->IsWeak());

	TestEqual(TEXT("AddThirst clamps at MaxThirst"), Vitals->AddThirst(1000.f), 120.f, FloatTolerance);
	TestFalse(TEXT("Full thirst is not thirsty"), Vitals->IsThirsty());
	TestFalse(TEXT("Full thirst is not dehydrated"), Vitals->IsDehydrated());

	TestEqual(TEXT("Temperature clamps at MinBodyTemperature"), Vitals->AddBodyTemperature(-100.f), 30.f, FloatTolerance);
	TestEqual(TEXT("Temperature percent at minimum is zero"), Vitals->GetTemperaturePercent(), 0.f, FloatTolerance);
	TestTrue(TEXT("Minimum temperature is hypothermic"), Vitals->IsHypothermic());
	TestTrue(TEXT("Hypothermia makes character weak"), Vitals->IsWeak());

	TestEqual(TEXT("Temperature clamps at MaxBodyTemperature"), Vitals->AddBodyTemperature(100.f), 42.f, FloatTolerance);
	TestEqual(TEXT("Temperature percent at maximum is one"), Vitals->GetTemperaturePercent(), 1.f, FloatTolerance);
	TestTrue(TEXT("Maximum temperature is overheated"), Vitals->IsOverheated());
	TestTrue(TEXT("Hyperthermia makes character weak"), Vitals->IsWeak());

	TestEqual(TEXT("AddBodyTemperature reaches normal temperature"), Vitals->AddBodyTemperature(-5.f), 37.f, FloatTolerance);
	TestEqual(TEXT("Temperature percent maps min..max to 0..1"), Vitals->GetTemperaturePercent(), 7.f / 12.f, FloatTolerance);
	TestFalse(TEXT("Normal temperature is not hypothermic"), Vitals->IsHypothermic());
	TestFalse(TEXT("Normal temperature is not overheated"), Vitals->IsOverheated());

	TestEqual(TEXT("Restore hunger"), Vitals->AddHunger(1000.f), 150.f, FloatTolerance);
	TestEqual(TEXT("Restore thirst"), Vitals->AddThirst(1000.f), 120.f, FloatTolerance);
	Vitals->ApplyDamage(1000.f);
	TestTrue(TEXT("Component is dead"), Vitals->IsDead());
	TestFalse(TEXT("Dead component is not weak"), Vitals->IsWeak());
	TestFalse(TEXT("Dead component is not hungry"), Vitals->IsHungry());
	TestFalse(TEXT("Dead component is not thirsty"), Vitals->IsThirsty());
	TestFalse(TEXT("Dead component is not hypothermic"), Vitals->IsHypothermic());
	TestFalse(TEXT("Dead component is not overheated"), Vitals->IsOverheated());

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDVitalsTimeBasedDecayTest, "TDGame.Vitals.TimeBasedDecayAndExertion", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTDVitalsTimeBasedDecayTest::RunTest(const FString& Parameters)
{
	TDGameTests::FScopedTestWorld TestWorld;
	if (!TestTrue(TEXT("Create test world"), TestWorld.Create()))
	{
		return false;
	}

	ACharacter* Character = TDGameTests::SpawnCharacter(TestWorld);
	if (!TestNotNull(TEXT("Spawn character"), Character))
	{
		return false;
	}

	UTDVitalsComponent* Vitals = TDGameTests::CreateVitals(Character);
	if (!TestNotNull(TEXT("Create vitals component"), Vitals))
	{
		return false;
	}

	Character->GetCharacterMovement()->Velocity = FVector::ZeroVector;
	TDGameTests::TickVitals(Vitals, 1.f);
	TestEqual(TEXT("Idle hunger decays at configured rate"), Vitals->GetHunger(), 99.6f, FloatTolerance);
	TestEqual(TEXT("Idle thirst decays at configured rate"), Vitals->GetThirst(), 99.4f, FloatTolerance);
	TestEqual(TEXT("Body temperature stays at normal in comfort"), Vitals->GetTemperature(), 37.f, FloatTolerance);

	Character->GetCharacterMovement()->Velocity = FVector(300.f, 0.f, 0.f);
	TDGameTests::TickVitals(Vitals, 1.f);
	TestEqual(TEXT("Exerting hunger decay uses exertion multiplier"), Vitals->GetHunger(), 99.6f - 0.4f * 1.75f, FloatTolerance);
	TestEqual(TEXT("Exerting thirst decay uses exertion multiplier"), Vitals->GetThirst(), 99.4f - 0.6f * 1.75f, FloatTolerance);
	TestEqual(TEXT("Exerting body temperature drifts toward warmer target"), Vitals->GetTemperature(), 37.f + 0.06f, FloatTolerance);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDVitalsStarvationTemperatureDamageTest, "TDGame.Vitals.StarvationDehydrationAndTemperatureDamage", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTDVitalsStarvationTemperatureDamageTest::RunTest(const FString& Parameters)
{
	TDGameTests::FScopedTestWorld TestWorld;
	if (!TestTrue(TEXT("Create test world"), TestWorld.Create()))
	{
		return false;
	}

	ACharacter* Character = TDGameTests::SpawnCharacter(TestWorld);
	if (!TestNotNull(TEXT("Spawn character"), Character))
	{
		return false;
	}

	UTDVitalsComponent* Vitals = TDGameTests::CreateVitals(Character, [](UTDVitalsComponent* Component)
	{
		Component->TemperatureDriftRate = 0.f;
	});
	if (!TestNotNull(TEXT("Create vitals component"), Vitals))
	{
		return false;
	}

	Vitals->AddHunger(-1000.f);
	TDGameTests::TickVitals(Vitals, 1.f);
	TestEqual(TEXT("Starvation drains health per second"), Vitals->GetHealth(), 100.f - 1.2f, FloatTolerance);

	Vitals->ResetVitals();
	Vitals->AddThirst(-1000.f);
	TDGameTests::TickVitals(Vitals, 1.f);
	TestEqual(TEXT("Dehydration drains health per second"), Vitals->GetHealth(), 100.f - 1.8f, FloatTolerance);

	Vitals->ResetVitals();
	Vitals->AddHunger(-1000.f);
	Vitals->AddThirst(-1000.f);
	TDGameTests::TickVitals(Vitals, 1.f);
	TestEqual(TEXT("Starvation and dehydration damage stack"), Vitals->GetHealth(), 100.f - 1.2f - 1.8f, FloatTolerance);

	Vitals->ResetVitals();
	Vitals->AddBodyTemperature(-100.f);
	TDGameTests::TickVitals(Vitals, 1.f);
	TestEqual(TEXT("Full hypothermia drains configured health per second"), Vitals->GetHealth(), 100.f - 4.f, FloatTolerance);

	Vitals->ResetVitals();
	Vitals->AddBodyTemperature(-2.5f);
	TDGameTests::TickVitals(Vitals, 1.f);
	TestEqual(TEXT("Partial hypothermia scales damage by severity"), Vitals->GetHealth(), 100.f - 0.4f, FloatTolerance);

	Vitals->ResetVitals();
	Vitals->AddBodyTemperature(100.f);
	TDGameTests::TickVitals(Vitals, 1.f);
	TestEqual(TEXT("Full hyperthermia drains configured health per second"), Vitals->GetHealth(), 100.f - 4.f, FloatTolerance);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDVitalsHealthRegenerationTest, "TDGame.Vitals.HealthRegenerationRules", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTDVitalsHealthRegenerationTest::RunTest(const FString& Parameters)
{
	TDGameTests::FScopedTestWorld TestWorld;
	if (!TestTrue(TEXT("Create test world"), TestWorld.Create()))
	{
		return false;
	}

	ACharacter* Character = TDGameTests::SpawnCharacter(TestWorld);
	if (!TestNotNull(TEXT("Spawn character"), Character))
	{
		return false;
	}

	UTDVitalsComponent* Vitals = TDGameTests::CreateVitals(Character, [](UTDVitalsComponent* Component)
	{
		Component->TemperatureDriftRate = 0.f;
	});
	if (!TestNotNull(TEXT("Create vitals component"), Vitals))
	{
		return false;
	}

	Vitals->ApplyDamage(50.f);
	TDGameTests::TickVitals(Vitals, 2.f);
	TestEqual(TEXT("Health regenerates while fed, hydrated and comfortable"), Vitals->GetHealth(), 51.5f, FloatTolerance);

	Vitals->ResetVitals();
	Vitals->ApplyDamage(50.f);
	Vitals->AddHunger(-85.f);
	TDGameTests::TickVitals(Vitals, 2.f);
	TestEqual(TEXT("Health does not regenerate while hungry"), Vitals->GetHealth(), 50.f, FloatTolerance);

	Vitals->ResetVitals();
	Vitals->ApplyDamage(50.f);
	Vitals->AddThirst(-85.f);
	TDGameTests::TickVitals(Vitals, 2.f);
	TestEqual(TEXT("Health does not regenerate while thirsty"), Vitals->GetHealth(), 50.f, FloatTolerance);

	Vitals->ResetVitals();
	Vitals->ApplyDamage(1.f);
	TDGameTests::TickVitals(Vitals, 2.f);
	TestEqual(TEXT("Regeneration clamps at MaxHealth"), Vitals->GetHealth(), 100.f, FloatTolerance);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDVitalsMovementSpeedPenaltyTest, "TDGame.Vitals.MovementSpeedPenaltyAndRevive", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTDVitalsMovementSpeedPenaltyTest::RunTest(const FString& Parameters)
{
	TDGameTests::FScopedTestWorld TestWorld;
	if (!TestTrue(TEXT("Create test world"), TestWorld.Create()))
	{
		return false;
	}

	ACharacter* Character = TDGameTests::SpawnCharacter(TestWorld);
	if (!TestNotNull(TEXT("Spawn character"), Character))
	{
		return false;
	}

	UCharacterMovementComponent* Movement = Character->GetCharacterMovement();
	if (!TestNotNull(TEXT("Character movement component"), Movement))
	{
		return false;
	}

	const float BaseSpeed = Movement->MaxWalkSpeed;
	TestEqual(TEXT("Test character starts at expected speed"), BaseSpeed, 500.f, FloatTolerance);

	UTDVitalsComponent* Vitals = TDGameTests::CreateVitals(Character);
	if (!TestNotNull(TEXT("Create vitals component"), Vitals))
	{
		return false;
	}

	Vitals->AddHunger(-95.f);
	TDGameTests::TickVitals(Vitals, 1.f);
	TestTrue(TEXT("Low hunger makes character weak"), Vitals->IsWeak());
	TestEqual(TEXT("Weak character receives speed penalty"), Movement->MaxWalkSpeed, BaseSpeed * Vitals->WeakSpeedMultiplier, FloatTolerance);

	Vitals->AddHunger(1000.f);
	TDGameTests::TickVitals(Vitals, 1.f);
	TestFalse(TEXT("Restored hunger clears weakness"), Vitals->IsWeak());
	TestEqual(TEXT("Speed restored when weakness clears"), Movement->MaxWalkSpeed, BaseSpeed, FloatTolerance);

	Vitals->AddBodyTemperature(-100.f);
	TDGameTests::TickVitals(Vitals, 1.f);
	TestTrue(TEXT("Hypothermia makes character weak"), Vitals->IsWeak());
	TestEqual(TEXT("Temperature weakness applies speed penalty"), Movement->MaxWalkSpeed, BaseSpeed * Vitals->WeakSpeedMultiplier, FloatTolerance);

	Vitals->ApplyDamage(1000.f);
	TestTrue(TEXT("Character dies from lethal damage"), Vitals->IsDead());
	TestTrue(TEXT("Death disables movement mode"), Movement->MovementMode == MOVE_None);

	Vitals->Revive(0.5f);
	TestFalse(TEXT("Revive clears dead state"), Vitals->IsDead());
	TestEqual(TEXT("Revive restores requested health percentage"), Vitals->GetHealth(), 50.f, FloatTolerance);
	TestTrue(TEXT("Revive re-enables walking"), Movement->MovementMode == MOVE_Walking);
	TestTrue(TEXT("Revive keeps existing weakness until vitals recover"), Vitals->IsWeak());

	Vitals->ResetVitals();
	TestFalse(TEXT("Reset clears weakness"), Vitals->IsWeak());
	TestEqual(TEXT("Reset restores full health"), Vitals->GetHealth(), 100.f, FloatTolerance);
	TestEqual(TEXT("Reset restores speed"), Movement->MaxWalkSpeed, BaseSpeed, FloatTolerance);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDVitalsResetAndReviveTest, "TDGame.Vitals.ReviveAndReset", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTDVitalsResetAndReviveTest::RunTest(const FString& Parameters)
{
	TDGameTests::FScopedTestWorld TestWorld;
	if (!TestTrue(TEXT("Create test world"), TestWorld.Create()))
	{
		return false;
	}

	ACharacter* Character = TDGameTests::SpawnCharacter(TestWorld);
	if (!TestNotNull(TEXT("Spawn character"), Character))
	{
		return false;
	}

	UTDVitalsComponent* Vitals = TDGameTests::CreateVitals(Character, [](UTDVitalsComponent* Component)
	{
		Component->MaxHealth = 200.f;
	});
	if (!TestNotNull(TEXT("Create vitals component"), Vitals))
	{
		return false;
	}

	Vitals->ApplyDamage(150.f);
	TestEqual(TEXT("Health reflects configured max"), Vitals->GetHealth(), 50.f, FloatTolerance);
	Vitals->ApplyDamage(100.f);
	TestTrue(TEXT("Character dies"), Vitals->IsDead());

	Vitals->Revive(0.25f);
	TestFalse(TEXT("Revive clears death"), Vitals->IsDead());
	TestEqual(TEXT("Revive scales health by configured MaxHealth"), Vitals->GetHealth(), 50.f, FloatTolerance);

	Vitals->Revive(2.f);
	TestEqual(TEXT("Revive clamps HealthPercent to one"), Vitals->GetHealth(), 200.f, FloatTolerance);

	Vitals->AddHunger(-40.f);
	Vitals->AddThirst(-40.f);
	Vitals->AddBodyTemperature(-5.f);
	Vitals->ApplyDamage(100.f);
	Vitals->ResetVitals();

	TestFalse(TEXT("Reset leaves character alive"), Vitals->IsDead());
	TestEqual(TEXT("Reset restores MaxHealth"), Vitals->GetHealth(), 200.f, FloatTolerance);
	TestEqual(TEXT("Reset restores MaxHunger"), Vitals->GetHunger(), 100.f, FloatTolerance);
	TestEqual(TEXT("Reset restores MaxThirst"), Vitals->GetThirst(), 100.f, FloatTolerance);
	TestEqual(TEXT("Reset restores NormalBodyTemperature"), Vitals->GetTemperature(), 37.f, FloatTolerance);
	TestFalse(TEXT("Reset clears weakness"), Vitals->IsWeak());

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDVitalsEventsTest, "TDGame.Vitals.EventsBroadcast", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTDVitalsEventsTest::RunTest(const FString& Parameters)
{
	TDGameTests::FScopedTestWorld TestWorld;
	if (!TestTrue(TEXT("Create test world"), TestWorld.Create()))
	{
		return false;
	}

	ACharacter* Character = TDGameTests::SpawnCharacter(TestWorld);
	if (!TestNotNull(TEXT("Spawn character"), Character))
	{
		return false;
	}

	UTDVitalsComponent* Vitals = TDGameTests::CreateVitals(Character);
	if (!TestNotNull(TEXT("Create vitals component"), Vitals))
	{
		return false;
	}

	TStrongObjectPtr<UTDVitalsTestListener> Listener(NewObject<UTDVitalsTestListener>());
	Vitals->OnHealthChanged.AddDynamic(Listener.Get(), &UTDVitalsTestListener::HandleHealthChanged);
	Vitals->OnHungerChanged.AddDynamic(Listener.Get(), &UTDVitalsTestListener::HandleHungerChanged);
	Vitals->OnThirstChanged.AddDynamic(Listener.Get(), &UTDVitalsTestListener::HandleThirstChanged);
	Vitals->OnTemperatureChanged.AddDynamic(Listener.Get(), &UTDVitalsTestListener::HandleTemperatureChanged);
	Vitals->OnDeath.AddDynamic(Listener.Get(), &UTDVitalsTestListener::HandleDeath);

	Vitals->ApplyDamage(10.f);
	TestEqual(TEXT("Health change broadcasts once"), Listener->HealthChangedCount, 1);
	TestEqual(TEXT("Health broadcast current value"), Listener->LastHealth, 90.f, FloatTolerance);
	TestEqual(TEXT("Health broadcast max value"), Listener->LastMaxHealth, 100.f, FloatTolerance);
	TestEqual(TEXT("No death broadcast yet"), Listener->DeathCount, 0);

	Vitals->ApplyDamage(0.f);
	Vitals->ApplyDamage(-5.f);
	TestEqual(TEXT("Invalid damage does not broadcast"), Listener->HealthChangedCount, 1);

	Vitals->Heal(10.f);
	TestEqual(TEXT("Heal broadcasts health change"), Listener->HealthChangedCount, 2);
	TestEqual(TEXT("Heal broadcast value"), Listener->LastHealth, 100.f, FloatTolerance);

	Vitals->Heal(10.f);
	TestEqual(TEXT("Clamped no-op heal does not broadcast"), Listener->HealthChangedCount, 2);

	Vitals->AddHunger(-10.f);
	TestEqual(TEXT("Hunger change broadcasts"), Listener->HungerChangedCount, 1);
	TestEqual(TEXT("Hunger broadcast value"), Listener->LastHunger, 90.f, FloatTolerance);
	Vitals->AddHunger(-1000.f);
	TestEqual(TEXT("Hunger clamp broadcasts new value"), Listener->HungerChangedCount, 2);
	TestEqual(TEXT("Hunger broadcast clamped value"), Listener->LastHunger, 0.f, FloatTolerance);
	Vitals->AddHunger(-5.f);
	TestEqual(TEXT("No-op hunger change does not broadcast"), Listener->HungerChangedCount, 2);

	Vitals->AddThirst(-10.f);
	TestEqual(TEXT("Thirst change broadcasts"), Listener->ThirstChangedCount, 1);
	TestEqual(TEXT("Thirst broadcast value"), Listener->LastThirst, 90.f, FloatTolerance);
	Vitals->AddThirst(1000.f);
	TestEqual(TEXT("Thirst clamp broadcasts new value"), Listener->ThirstChangedCount, 2);
	TestEqual(TEXT("Thirst broadcast max value"), Listener->LastThirst, 100.f, FloatTolerance);
	Vitals->AddThirst(5.f);
	TestEqual(TEXT("No-op thirst change does not broadcast"), Listener->ThirstChangedCount, 2);

	Vitals->AddBodyTemperature(-2.f);
	TestEqual(TEXT("Temperature change broadcasts"), Listener->TemperatureChangedCount, 1);
	TestEqual(TEXT("Temperature broadcast value"), Listener->LastTemperature, 35.f, FloatTolerance);
	Vitals->AddBodyTemperature(-100.f);
	TestEqual(TEXT("Temperature clamp broadcasts new value"), Listener->TemperatureChangedCount, 2);
	TestEqual(TEXT("Temperature broadcast clamped value"), Listener->LastTemperature, 30.f, FloatTolerance);
	Vitals->AddBodyTemperature(-1.f);
	TestEqual(TEXT("No-op temperature change does not broadcast"), Listener->TemperatureChangedCount, 2);

	Vitals->ApplyDamage(1000.f);
	TestEqual(TEXT("Lethal damage broadcasts health change"), Listener->HealthChangedCount, 3);
	TestEqual(TEXT("Death broadcasts once"), Listener->DeathCount, 1);

	Vitals->ApplyDamage(10.f);
	Vitals->Heal(10.f);
	TestEqual(TEXT("Actions after death do not broadcast health changes"), Listener->HealthChangedCount, 3);
	TestEqual(TEXT("Death does not broadcast twice"), Listener->DeathCount, 1);

	Vitals->Revive(0.5f);
	TestEqual(TEXT("Revive broadcasts health change"), Listener->HealthChangedCount, 4);
	TestEqual(TEXT("Revive broadcast value"), Listener->LastHealth, 50.f, FloatTolerance);

	Vitals->ApplyDamage(1000.f);
	TestEqual(TEXT("Second death broadcasts health change"), Listener->HealthChangedCount, 5);
	TestEqual(TEXT("Second death broadcasts death event"), Listener->DeathCount, 2);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
