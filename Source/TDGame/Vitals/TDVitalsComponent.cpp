// Copyright Epic Games, Inc. All Rights Reserved.

#include "Vitals/TDVitalsComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "TDGame.h"

UTDVitalsComponent::UTDVitalsComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
}

void UTDVitalsComponent::BeginPlay()
{
	Super::BeginPlay();

	CurrentHealth = MaxHealth;
	CurrentHunger = MaxHunger;
	CurrentThirst = MaxThirst;
	BodyTemperature = NormalBodyTemperature;
	bDead = false;

	MovementComponent = nullptr;
	BaseWalkSpeed = 0.f;
	bWeakPenaltyApplied = false;

	if (const ACharacter* OwnerCharacter = Cast<ACharacter>(GetOwner()))
	{
		MovementComponent = OwnerCharacter->GetCharacterMovement();
		if (MovementComponent)
		{
			BaseWalkSpeed = MovementComponent->MaxWalkSpeed;
		}
	}
}

void UTDVitalsComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (DeltaTime <= 0.f || bDead)
	{
		return;
	}

	Update(DeltaTime);
}

void UTDVitalsComponent::Update(float DeltaTime)
{
	const AActor* Owner = GetOwner();

	const float Speed = Owner ? Owner->GetVelocity().Size2D() : 0.f;
	const bool bExerting = Speed > ExertionSpeedThreshold;

	// Hunger and thirst steadily decay; exertion speeds it up.
	const float ExertionMultiplier = bExerting ? ExertionDecayMultiplier : 1.f;
	SetHungerInternal(CurrentHunger - HungerDecayRate * ExertionMultiplier * DeltaTime);
	SetThirstInternal(CurrentThirst - ThirstDecayRate * ExertionMultiplier * DeltaTime);
	UpdateTemperature(DeltaTime, bExerting);

	// Starvation and dehydration drain health.
	float DamagePerSecond = 0.f;
	if (CurrentHunger <= 0.f)
	{
		DamagePerSecond += StarvationDamageRate;
	}
	if (CurrentThirst <= 0.f)
	{
		DamagePerSecond += DehydrationDamageRate;
	}

	// Extreme body temperature drains health, scaling with how far past the threshold it is.
	if (BodyTemperature < HypothermiaThreshold)
	{
		const float Severity = FMath::Clamp((HypothermiaThreshold - BodyTemperature) / FMath::Max(HypothermiaThreshold - MinBodyTemperature, KINDA_SMALL_NUMBER), 0.f, 1.f);
		DamagePerSecond += HypothermiaDamageRate * Severity;
	}
	else if (BodyTemperature > HyperthermiaThreshold)
	{
		const float Severity = FMath::Clamp((BodyTemperature - HyperthermiaThreshold) / FMath::Max(MaxBodyTemperature - HyperthermiaThreshold, KINDA_SMALL_NUMBER), 0.f, 1.f);
		DamagePerSecond += HyperthermiaDamageRate * Severity;
	}

	if (DamagePerSecond > 0.f)
	{
		SetHealthInternal(CurrentHealth - DamagePerSecond * DeltaTime);
	}
	// Regenerate while in good shape.
	else if (CurrentHealth < MaxHealth
		&& CurrentHunger > LowHungerThreshold
		&& CurrentThirst > LowThirstThreshold
		&& BodyTemperature >= HypothermiaThreshold
		&& BodyTemperature <= HyperthermiaThreshold)
	{
		SetHealthInternal(CurrentHealth + HealthRegenRate * DeltaTime);
	}

	UpdateMovementSpeed();
}

void UTDVitalsComponent::UpdateTemperature(float DeltaTime, bool bExerting)
{
	// Effective target temperature depends on the ambient temperature and exertion.
	const float TargetTemperature = NormalBodyTemperature
		+ (AmbientTemperature - ComfortAmbientTemperature) * AmbientTemperatureSensitivity
		+ (bExerting ? ExertionHeatBonus : 0.f);

	const float Destination = FMath::Clamp(TargetTemperature, MinBodyTemperature, MaxBodyTemperature);
	SetTemperatureInternal(FMath::FInterpConstantTo(BodyTemperature, Destination, DeltaTime, TemperatureDriftRate));
}

void UTDVitalsComponent::UpdateMovementSpeed()
{
	if (!MovementComponent || BaseWalkSpeed <= 0.f)
	{
		return;
	}

	const bool bShouldApplyPenalty = IsWeak();
	if (bShouldApplyPenalty == bWeakPenaltyApplied)
	{
		return;
	}

	bWeakPenaltyApplied = bShouldApplyPenalty;
	MovementComponent->MaxWalkSpeed = BaseWalkSpeed * (bShouldApplyPenalty ? WeakSpeedMultiplier : 1.f);
}

void UTDVitalsComponent::SetHealthInternal(float NewHealth)
{
	const float Clamped = FMath::Clamp(NewHealth, 0.f, MaxHealth);
	if (FMath::IsNearlyEqual(Clamped, CurrentHealth, 0.0001f))
	{
		return;
	}

	const bool bWasDead = bDead;
	CurrentHealth = Clamped;

	// Update the dead state before broadcasting so listeners (such as the HUD)
	// observe the final state when handling OnHealthChanged.
	const bool bJustDied = !bWasDead && CurrentHealth <= 0.f;
	if (bJustDied)
	{
		bDead = true;
		UE_LOG(LogTDGame, Log, TEXT("%s died."), *GetNameSafe(GetOwner()));

		if (MovementComponent)
		{
			MovementComponent->StopMovementImmediately();
			MovementComponent->DisableMovement();
		}
	}

	OnHealthChanged.Broadcast(CurrentHealth, MaxHealth);

	if (bJustDied)
	{
		OnDeath.Broadcast();
	}
}

void UTDVitalsComponent::SetHungerInternal(float NewHunger)
{
	const float Clamped = FMath::Clamp(NewHunger, 0.f, MaxHunger);
	if (FMath::IsNearlyEqual(Clamped, CurrentHunger, 0.0001f))
	{
		return;
	}

	CurrentHunger = Clamped;
	OnHungerChanged.Broadcast(CurrentHunger, MaxHunger);
}

void UTDVitalsComponent::SetThirstInternal(float NewThirst)
{
	const float Clamped = FMath::Clamp(NewThirst, 0.f, MaxThirst);
	if (FMath::IsNearlyEqual(Clamped, CurrentThirst, 0.0001f))
	{
		return;
	}

	CurrentThirst = Clamped;
	OnThirstChanged.Broadcast(CurrentThirst, MaxThirst);
}

void UTDVitalsComponent::SetTemperatureInternal(float NewTemperature)
{
	const float Clamped = FMath::Clamp(NewTemperature, MinBodyTemperature, MaxBodyTemperature);
	if (FMath::IsNearlyEqual(Clamped, BodyTemperature, 0.0001f))
	{
		return;
	}

	BodyTemperature = Clamped;
	OnTemperatureChanged.Broadcast(BodyTemperature);
}

float UTDVitalsComponent::ApplyDamage(float Amount)
{
	if (Amount <= 0.f || bDead)
	{
		return 0.f;
	}

	const float OldHealth = CurrentHealth;
	SetHealthInternal(CurrentHealth - Amount);
	return OldHealth - CurrentHealth;
}

float UTDVitalsComponent::Heal(float Amount)
{
	if (Amount <= 0.f || bDead)
	{
		return 0.f;
	}

	const float OldHealth = CurrentHealth;
	SetHealthInternal(CurrentHealth + Amount);
	return CurrentHealth - OldHealth;
}

void UTDVitalsComponent::Revive(float HealthPercent)
{
	bDead = false;
	CurrentHealth = 0.f;
	SetHealthInternal(MaxHealth * FMath::Clamp(HealthPercent, 0.f, 1.f));

	if (MovementComponent)
	{
		MovementComponent->SetMovementMode(MOVE_Walking);
		bWeakPenaltyApplied = false;
		UpdateMovementSpeed();
	}
}

float UTDVitalsComponent::AddHunger(float Delta)
{
	SetHungerInternal(CurrentHunger + Delta);
	return CurrentHunger;
}

float UTDVitalsComponent::AddThirst(float Delta)
{
	SetThirstInternal(CurrentThirst + Delta);
	return CurrentThirst;
}

float UTDVitalsComponent::GetTemperaturePercent() const
{
	return FMath::Clamp((BodyTemperature - MinBodyTemperature) / FMath::Max(MaxBodyTemperature - MinBodyTemperature, KINDA_SMALL_NUMBER), 0.f, 1.f);
}

float UTDVitalsComponent::AddBodyTemperature(float Delta)
{
	SetTemperatureInternal(BodyTemperature + Delta);
	return BodyTemperature;
}

void UTDVitalsComponent::SetAmbientTemperature(float NewAmbientTemperature)
{
	AmbientTemperature = NewAmbientTemperature;
}

bool UTDVitalsComponent::IsWeak() const
{
	if (bDead)
	{
		return false;
	}

	return CurrentHunger < LowHungerThreshold
		|| CurrentThirst < LowThirstThreshold
		|| BodyTemperature < HypothermiaThreshold
		|| BodyTemperature > HyperthermiaThreshold;
}

void UTDVitalsComponent::ResetVitals()
{
	Revive(1.f);
	SetHungerInternal(MaxHunger);
	SetThirstInternal(MaxThirst);
	SetTemperatureInternal(NormalBodyTemperature);
	UpdateMovementSpeed();
}
