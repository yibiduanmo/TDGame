// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "TDVitalsComponent.generated.h"

class UCharacterMovementComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FTDVitalValueChanged, float, CurrentValue, float, MaxValue);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FTDTemperatureChanged, float, NewTemperature);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FTDVitalDeath);

/**
 *  Basic survival vitals for a character: health, hunger, thirst and body temperature.
 *  Vitals decay / drift over time and feed back into health and movement speed.
 *  All values are clamped and exposed through Blueprint callable API and dynamic delegates
 *  so that gameplay systems and UI can both react to changes.
 */
UCLASS(ClassGroup=(TDGame), meta=(BlueprintSpawnableComponent))
class TDGAME_API UTDVitalsComponent : public UActorComponent
{
	GENERATED_BODY()

public:

	UTDVitalsComponent();

	// ---- Delegates ----

	/** Broadcast whenever health changes (damage, healing, regeneration) */
	UPROPERTY(BlueprintAssignable, Category="Vitals|Events")
	FTDVitalValueChanged OnHealthChanged;

	/** Broadcast whenever hunger changes */
	UPROPERTY(BlueprintAssignable, Category="Vitals|Events")
	FTDVitalValueChanged OnHungerChanged;

	/** Broadcast whenever thirst changes */
	UPROPERTY(BlueprintAssignable, Category="Vitals|Events")
	FTDVitalValueChanged OnThirstChanged;

	/** Broadcast whenever body temperature changes */
	UPROPERTY(BlueprintAssignable, Category="Vitals|Events")
	FTDTemperatureChanged OnTemperatureChanged;

	/** Broadcast once when the character dies */
	UPROPERTY(BlueprintAssignable, Category="Vitals|Events")
	FTDVitalDeath OnDeath;

	// ---- Health ----

	UFUNCTION(BlueprintPure, Category="Vitals|Health")
	float GetHealth() const { return CurrentHealth; }

	UFUNCTION(BlueprintPure, Category="Vitals|Health")
	float GetMaxHealth() const { return MaxHealth; }

	UFUNCTION(BlueprintPure, Category="Vitals|Health")
	float GetHealthPercent() const { return MaxHealth > 0.f ? CurrentHealth / MaxHealth : 0.f; }

	UFUNCTION(BlueprintPure, Category="Vitals|Health")
	bool IsDead() const { return bDead; }

	/** Applies damage and returns the amount actually removed. */
	UFUNCTION(BlueprintCallable, Category="Vitals|Health")
	float ApplyDamage(float Amount);

	/** Restores health (up to MaxHealth). Does nothing while dead. Returns amount healed. */
	UFUNCTION(BlueprintCallable, Category="Vitals|Health")
	float Heal(float Amount);

	/** Restores the character to life with the given health percentage. */
	UFUNCTION(BlueprintCallable, Category="Vitals|Health")
	void Revive(float HealthPercent = 1.f);

	// ---- Hunger ----

	UFUNCTION(BlueprintPure, Category="Vitals|Hunger")
	float GetHunger() const { return CurrentHunger; }

	UFUNCTION(BlueprintPure, Category="Vitals|Hunger")
	float GetMaxHunger() const { return MaxHunger; }

	UFUNCTION(BlueprintPure, Category="Vitals|Hunger")
	float GetHungerPercent() const { return MaxHunger > 0.f ? CurrentHunger / MaxHunger : 0.f; }

	/** Adds (or removes, with a negative value) hunger points. Returns new value. */
	UFUNCTION(BlueprintCallable, Category="Vitals|Hunger")
	float AddHunger(float Delta);

	UFUNCTION(BlueprintPure, Category="Vitals|Hunger")
	bool IsHungry() const { return !bDead && CurrentHunger < LowHungerThreshold; }

	UFUNCTION(BlueprintPure, Category="Vitals|Hunger")
	bool IsStarving() const { return !bDead && CurrentHunger <= 0.f; }

	// ---- Thirst ----

	UFUNCTION(BlueprintPure, Category="Vitals|Thirst")
	float GetThirst() const { return CurrentThirst; }

	UFUNCTION(BlueprintPure, Category="Vitals|Thirst")
	float GetMaxThirst() const { return MaxThirst; }

	UFUNCTION(BlueprintPure, Category="Vitals|Thirst")
	float GetThirstPercent() const { return MaxThirst > 0.f ? CurrentThirst / MaxThirst : 0.f; }

	/** Adds (or removes, with a negative value) thirst points. Returns new value. */
	UFUNCTION(BlueprintCallable, Category="Vitals|Thirst")
	float AddThirst(float Delta);

	UFUNCTION(BlueprintPure, Category="Vitals|Thirst")
	bool IsThirsty() const { return !bDead && CurrentThirst < LowThirstThreshold; }

	UFUNCTION(BlueprintPure, Category="Vitals|Thirst")
	bool IsDehydrated() const { return !bDead && CurrentThirst <= 0.f; }

	// ---- Body temperature ----

	UFUNCTION(BlueprintPure, Category="Vitals|Temperature")
	float GetTemperature() const { return BodyTemperature; }

	UFUNCTION(BlueprintPure, Category="Vitals|Temperature")
	float GetMinTemperature() const { return MinBodyTemperature; }

	UFUNCTION(BlueprintPure, Category="Vitals|Temperature")
	float GetMaxTemperature() const { return MaxBodyTemperature; }

	/** Body temperature mapped to 0-1 for display purposes. */
	UFUNCTION(BlueprintPure, Category="Vitals|Temperature")
	float GetTemperaturePercent() const;

	/** Directly adjusts body temperature (e.g. from a campfire or cold snap). Returns new value. */
	UFUNCTION(BlueprintCallable, Category="Vitals|Temperature")
	float AddBodyTemperature(float Delta);

	/** Sets the ambient temperature the character is exposed to. */
	UFUNCTION(BlueprintCallable, Category="Vitals|Temperature")
	void SetAmbientTemperature(float NewAmbientTemperature);

	UFUNCTION(BlueprintPure, Category="Vitals|Temperature")
	float GetAmbientTemperature() const { return AmbientTemperature; }

	UFUNCTION(BlueprintPure, Category="Vitals|Temperature")
	bool IsHypothermic() const { return !bDead && BodyTemperature < HypothermiaThreshold; }

	UFUNCTION(BlueprintPure, Category="Vitals|Temperature")
	bool IsOverheated() const { return !bDead && BodyTemperature > HyperthermiaThreshold; }

	// ---- Combined helpers ----

	/** True when hunger or thirst is low enough to slow the character down. */
	UFUNCTION(BlueprintPure, Category="Vitals")
	bool IsWeak() const;

	/** Resets every vital to its maximum / normal value and clears the dead state. */
	UFUNCTION(BlueprintCallable, Category="Vitals")
	void ResetVitals();

	// ---- Tuning values ----

	/** Maximum health */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Vitals|Health", meta=(ClampMin=1))
	float MaxHealth = 100.f;

	/** Health regenerated per second while well fed, hydrated and at a normal temperature */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Vitals|Health", meta=(ClampMin=0))
	float HealthRegenRate = 0.75f;

	/** Maximum hunger */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Vitals|Hunger", meta=(ClampMin=1))
	float MaxHunger = 100.f;

	/** Hunger lost per second while idle */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Vitals|Hunger", meta=(ClampMin=0))
	float HungerDecayRate = 0.4f;

	/** Extra decay multiplier while exerting (moving fast) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Vitals|Hunger", meta=(ClampMin=1))
	float ExertionDecayMultiplier = 1.75f;

	/** Hunger value below which the character counts as hungry */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Vitals|Hunger", meta=(ClampMin=0))
	float LowHungerThreshold = 20.f;

	/** Health lost per second while starving */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Vitals|Hunger", meta=(ClampMin=0))
	float StarvationDamageRate = 1.2f;

	/** Maximum thirst */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Vitals|Thirst", meta=(ClampMin=1))
	float MaxThirst = 100.f;

	/** Thirst lost per second while idle */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Vitals|Thirst", meta=(ClampMin=0))
	float ThirstDecayRate = 0.6f;

	/** Thirst value below which the character counts as thirsty */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Vitals|Thirst", meta=(ClampMin=0))
	float LowThirstThreshold = 20.f;

	/** Health lost per second while dehydrated */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Vitals|Thirst", meta=(ClampMin=0))
	float DehydrationDamageRate = 1.8f;

	/** Body temperature considered ideal at the comfort ambient temperature */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Vitals|Temperature", meta=(ClampMin=0, Units="C"))
	float NormalBodyTemperature = 37.f;

	/** Lowest possible body temperature */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Vitals|Temperature", meta=(ClampMin=0, Units="C"))
	float MinBodyTemperature = 30.f;

	/** Highest possible body temperature */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Vitals|Temperature", meta=(ClampMin=0, Units="C"))
	float MaxBodyTemperature = 42.f;

	/** Body temperature below which the character is hypothermic */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Vitals|Temperature", meta=(ClampMin=0, Units="C"))
	float HypothermiaThreshold = 35.f;

	/** Body temperature above which the character is overheating */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Vitals|Temperature", meta=(ClampMin=0, Units="C"))
	float HyperthermiaThreshold = 39.f;

	/** Ambient temperature that requires no thermoregulation */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Vitals|Temperature", meta=(Units="C"))
	float ComfortAmbientTemperature = 22.f;

	/** How strongly ambient temperature pulls the body away from normal (degrees per ambient degree) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Vitals|Temperature", meta=(ClampMin=0))
	float AmbientTemperatureSensitivity = 0.35f;

	/** Body temperature change per second while drifting toward the target */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Vitals|Temperature", meta=(ClampMin=0))
	float TemperatureDriftRate = 0.06f;

	/** Extra target temperature while exerting */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Vitals|Temperature", meta=(Units="C"))
	float ExertionHeatBonus = 0.8f;

	/** Health lost per second at full hypothermia severity */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Vitals|Temperature", meta=(ClampMin=0))
	float HypothermiaDamageRate = 4.f;

	/** Health lost per second at full hyperthermia severity */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Vitals|Temperature", meta=(ClampMin=0))
	float HyperthermiaDamageRate = 4.f;

	/** Speed at which the character counts as exerting (cm/s) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Vitals|Temperature", meta=(ClampMin=0, Units="cm/s"))
	float ExertionSpeedThreshold = 250.f;

	/** Move speed multiplier applied while weak (hungry / thirsty / too cold / too hot) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Vitals", meta=(ClampMin=0.1, ClampMax=1))
	float WeakSpeedMultiplier = 0.75f;

protected:

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:

	void Update(float DeltaTime);
	void UpdateTemperature(float DeltaTime, bool bExerting);
	void UpdateMovementSpeed();

	void SetHealthInternal(float NewHealth);
	void SetHungerInternal(float NewHunger);
	void SetThirstInternal(float NewThirst);
	void SetTemperatureInternal(float NewTemperature);

	/** Current health */
	UPROPERTY(VisibleInstanceOnly, Category="Vitals|State")
	float CurrentHealth = 100.f;

	/** Current hunger */
	UPROPERTY(VisibleInstanceOnly, Category="Vitals|State")
	float CurrentHunger = 100.f;

	/** Current thirst */
	UPROPERTY(VisibleInstanceOnly, Category="Vitals|State")
	float CurrentThirst = 100.f;

	/** Current body temperature in Celsius */
	UPROPERTY(VisibleInstanceOnly, Category="Vitals|Temperature", meta=(Units="C"))
	float BodyTemperature = 37.f;

	/** Ambient temperature the character is exposed to */
	UPROPERTY(EditAnywhere, Category="Vitals|Temperature", meta=(Units="C"))
	float AmbientTemperature = 22.f;

	bool bDead = false;

	/** Cached base walk speed of the owner's movement component */
	float BaseWalkSpeed = 0.f;

	/** Whether the weak speed penalty is currently applied */
	bool bWeakPenaltyApplied = false;

	UPROPERTY()
	TObjectPtr<UCharacterMovementComponent> MovementComponent;
};
