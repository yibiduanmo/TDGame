// Copyright Epic Games, Inc. All Rights Reserved.

#include "Misc/AutomationTest.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "GameFramework/Character.h"
#include "Tests/TDVitalsTestSupport.h"
#include "UObject/StrongObjectPtr.h"
#include "Vitals/TDVitalsComponent.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr float HUDFloatTolerance = 1.e-3f;

	bool HUDColorNear(const FLinearColor& Actual, const FLinearColor& Expected)
	{
		return Actual.Equals(Expected, HUDFloatTolerance);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDVitalHUDBindAndRefreshTest, "TDGame.VitalsHUD.BindAndRefresh", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTDVitalHUDBindAndRefreshTest::RunTest(const FString& Parameters)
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

	TStrongObjectPtr<UTDVitalsTestHUDWidget> HUD(NewObject<UTDVitalsTestHUDWidget>());
	HUD->CreateTestWidgets();
	HUD->BindToVitals(Vitals);

	TestTrue(TEXT("HUD remembers bound component"), HUD->GetBoundVitals() == Vitals);
	TestTrue(TEXT("HUD binds health delegate"), Vitals->OnHealthChanged.IsBound());
	TestTrue(TEXT("HUD binds hunger delegate"), Vitals->OnHungerChanged.IsBound());
	TestTrue(TEXT("HUD binds thirst delegate"), Vitals->OnThirstChanged.IsBound());
	TestTrue(TEXT("HUD binds temperature delegate"), Vitals->OnTemperatureChanged.IsBound());
	TestEqual(TEXT("Health bar starts full"), HUD->GetHealthBarForTest()->GetPercent(), 1.f, HUDFloatTolerance);
	TestEqual(TEXT("Health text starts at max"), HUD->GetHealthValueTextForTest()->GetText().ToString(), FString(TEXT("100 / 100")));
	TestTrue(TEXT("Health bar starts with normal color"), HUDColorNear(HUD->GetHealthBarForTest()->GetFillColorAndOpacity(), HUD->GetHealthColorForTest()));
	TestEqual(TEXT("Hunger bar starts full"), HUD->GetHungerBarForTest()->GetPercent(), 1.f, HUDFloatTolerance);
	TestEqual(TEXT("Hunger text starts at max"), HUD->GetHungerValueTextForTest()->GetText().ToString(), FString(TEXT("100 / 100")));
	TestEqual(TEXT("Thirst bar starts full"), HUD->GetThirstBarForTest()->GetPercent(), 1.f, HUDFloatTolerance);
	TestEqual(TEXT("Thirst text starts at max"), HUD->GetThirstValueTextForTest()->GetText().ToString(), FString(TEXT("100 / 100")));
	TestEqual(TEXT("Temperature text shows normal body temperature"), HUD->GetTemperatureValueTextForTest()->GetText().ToString(), FString(TEXT("37.0°C")));

	Vitals->ApplyDamage(80.f);
	TestEqual(TEXT("Health bar updates through delegate"), HUD->GetHealthBarForTest()->GetPercent(), 0.2f, HUDFloatTolerance);
	TestEqual(TEXT("Health text updates through delegate"), HUD->GetHealthValueTextForTest()->GetText().ToString(), FString(TEXT("20 / 100")));
	TestTrue(TEXT("Low health bar uses critical color"), HUDColorNear(HUD->GetHealthBarForTest()->GetFillColorAndOpacity(), HUD->GetCriticalColorForTest()));

	Vitals->Heal(5.f);
	TestEqual(TEXT("Health bar updates after heal"), HUD->GetHealthBarForTest()->GetPercent(), 0.25f, HUDFloatTolerance);
	TestTrue(TEXT("Health bar returns to normal color above 25 percent"), HUDColorNear(HUD->GetHealthBarForTest()->GetFillColorAndOpacity(), HUD->GetHealthColorForTest()));

	Vitals->AddHunger(-85.f);
	TestEqual(TEXT("Hunger bar updates through delegate"), HUD->GetHungerBarForTest()->GetPercent(), 0.15f, HUDFloatTolerance);
	TestEqual(TEXT("Hunger text updates through delegate"), HUD->GetHungerValueTextForTest()->GetText().ToString(), FString(TEXT("15 / 100")));
	TestTrue(TEXT("Low hunger bar uses critical color"), HUDColorNear(HUD->GetHungerBarForTest()->GetFillColorAndOpacity(), HUD->GetCriticalColorForTest()));

	Vitals->AddThirst(-85.f);
	TestEqual(TEXT("Thirst bar updates through delegate"), HUD->GetThirstBarForTest()->GetPercent(), 0.15f, HUDFloatTolerance);
	TestEqual(TEXT("Thirst text updates through delegate"), HUD->GetThirstValueTextForTest()->GetText().ToString(), FString(TEXT("15 / 100")));
	TestTrue(TEXT("Low thirst bar uses critical color"), HUDColorNear(HUD->GetThirstBarForTest()->GetFillColorAndOpacity(), HUD->GetCriticalColorForTest()));

	Vitals->AddBodyTemperature(-5.f);
	TestEqual(TEXT("Cold temperature text updates"), HUD->GetTemperatureValueTextForTest()->GetText().ToString(), FString(TEXT("32.0°C")));
	TestTrue(TEXT("Cold temperature text uses cold color"), HUDColorNear(HUD->GetTemperatureValueTextForTest()->GetColorAndOpacity().GetSpecifiedColor(), HUD->GetTemperatureColdColorForTest()));

	Vitals->AddBodyTemperature(10.f);
	TestEqual(TEXT("Hot temperature text updates"), HUD->GetTemperatureValueTextForTest()->GetText().ToString(), FString(TEXT("42.0°C")));
	TestTrue(TEXT("Hot temperature text uses hot color"), HUDColorNear(HUD->GetTemperatureValueTextForTest()->GetColorAndOpacity().GetSpecifiedColor(), HUD->GetTemperatureHotColorForTest()));

	Vitals->ResetVitals();
	TestEqual(TEXT("Reset updates health text"), HUD->GetHealthValueTextForTest()->GetText().ToString(), FString(TEXT("100 / 100")));
	TestEqual(TEXT("Reset updates hunger text"), HUD->GetHungerValueTextForTest()->GetText().ToString(), FString(TEXT("100 / 100")));
	TestEqual(TEXT("Reset updates thirst text"), HUD->GetThirstValueTextForTest()->GetText().ToString(), FString(TEXT("100 / 100")));
	TestEqual(TEXT("Reset updates temperature text"), HUD->GetTemperatureValueTextForTest()->GetText().ToString(), FString(TEXT("37.0°C")));

	Vitals->ApplyDamage(1000.f);
	TestEqual(TEXT("Death empties health bar"), HUD->GetHealthBarForTest()->GetPercent(), 0.f, HUDFloatTolerance);
	TestEqual(TEXT("Death updates health text"), HUD->GetHealthValueTextForTest()->GetText().ToString(), FString(TEXT("0 / 100")));
	TestFalse(TEXT("Dead health bar does not use normal color"), HUDColorNear(HUD->GetHealthBarForTest()->GetFillColorAndOpacity(), HUD->GetHealthColorForTest()));
	TestFalse(TEXT("Dead health bar does not use critical color"), HUDColorNear(HUD->GetHealthBarForTest()->GetFillColorAndOpacity(), HUD->GetCriticalColorForTest()));

	HUD->BindToVitals(nullptr);
	TestTrue(TEXT("Binding null clears bound component"), HUD->GetBoundVitals() == nullptr);
	TestFalse(TEXT("Unbinding removes health delegate"), Vitals->OnHealthChanged.IsBound());
	TestFalse(TEXT("Unbinding removes hunger delegate"), Vitals->OnHungerChanged.IsBound());
	TestFalse(TEXT("Unbinding removes thirst delegate"), Vitals->OnThirstChanged.IsBound());
	TestFalse(TEXT("Unbinding removes temperature delegate"), Vitals->OnTemperatureChanged.IsBound());
	TestEqual(TEXT("Unbound health bar is empty"), HUD->GetHealthBarForTest()->GetPercent(), 0.f, HUDFloatTolerance);
	TestEqual(TEXT("Unbound health text shows zero"), HUD->GetHealthValueTextForTest()->GetText().ToString(), FString(TEXT("0 / 0")));
	TestEqual(TEXT("Unbound temperature text shows placeholder"), HUD->GetTemperatureValueTextForTest()->GetText().ToString(), FString(TEXT("--")));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDVitalHUDRebindTest, "TDGame.VitalsHUD.RebindAndUnbind", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTDVitalHUDRebindTest::RunTest(const FString& Parameters)
{
	TDGameTests::FScopedTestWorld TestWorld;
	if (!TestTrue(TEXT("Create test world"), TestWorld.Create()))
	{
		return false;
	}

	ACharacter* CharacterA = TDGameTests::SpawnCharacter(TestWorld);
	ACharacter* CharacterB = TDGameTests::SpawnCharacter(TestWorld);
	if (!TestNotNull(TEXT("Spawn first character"), CharacterA) || !TestNotNull(TEXT("Spawn second character"), CharacterB))
	{
		return false;
	}

	UTDVitalsComponent* VitalsA = TDGameTests::CreateVitals(CharacterA);
	UTDVitalsComponent* VitalsB = TDGameTests::CreateVitals(CharacterB);
	if (!TestNotNull(TEXT("Create first vitals component"), VitalsA) || !TestNotNull(TEXT("Create second vitals component"), VitalsB))
	{
		return false;
	}

	TStrongObjectPtr<UTDVitalsTestHUDWidget> HUD(NewObject<UTDVitalsTestHUDWidget>());
	HUD->CreateTestWidgets();
	HUD->BindToVitals(VitalsA);
	HUD->BindToVitals(VitalsB);

	TestTrue(TEXT("Rebinding stores new component"), HUD->GetBoundVitals() == VitalsB);
	TestFalse(TEXT("Old component is unbound"), VitalsA->OnHealthChanged.IsBound());
	TestTrue(TEXT("New component is bound"), VitalsB->OnHealthChanged.IsBound());

	VitalsA->ApplyDamage(50.f);
	TestEqual(TEXT("Old component no longer refreshes HUD"), HUD->GetHealthValueTextForTest()->GetText().ToString(), FString(TEXT("100 / 100")));

	VitalsB->ApplyDamage(25.f);
	TestEqual(TEXT("New component refreshes HUD"), HUD->GetHealthValueTextForTest()->GetText().ToString(), FString(TEXT("75 / 100")));

	HUD->BindToVitals(nullptr);
	TestTrue(TEXT("Unbinding clears bound component"), HUD->GetBoundVitals() == nullptr);

	VitalsB->ApplyDamage(25.f);
	TestEqual(TEXT("Unbound HUD ignores further component changes"), HUD->GetHealthValueTextForTest()->GetText().ToString(), FString(TEXT("0 / 0")));

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
