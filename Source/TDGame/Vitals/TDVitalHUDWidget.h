// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TDVitalHUDWidget.generated.h"

class UProgressBar;
class UTextBlock;
class UTDVitalsComponent;

/**
 *  Base class for the survival HUD (health, hunger, thirst, body temperature).
 *
 *  Visual layout and styling live in the Widget Blueprint "WBP_VitalHUD" (Content/UI),
 *  which inherits from this class. Widgets in the Blueprint must use the names below so
 *  they bind automatically via BindWidget.
 *
 *  This class only handles game logic: binding to UTDVitalsComponent and refreshing the
 *  bound widgets from its delegates. It also works as a plain native class (without any
 *  bound widgets) as a safe fallback if the Widget Blueprint is missing.
 */
UCLASS(Abstract)
class TDGAME_API UTDVitalHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:

	/** Binds the HUD to a vitals component (safe to call repeatedly, including with nullptr). */
	UFUNCTION(BlueprintCallable, Category="Vitals|UI")
	void BindToVitals(UTDVitalsComponent* InVitals);

	UFUNCTION(BlueprintPure, Category="Vitals|UI")
	UTDVitalsComponent* GetBoundVitals() const { return BoundVitals.Get(); }

protected:

	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	/** Refreshes every visual element from the currently bound vitals component. */
	UFUNCTION(BlueprintCallable, Category="Vitals|UI")
	void RefreshAll();

	UFUNCTION()
	void HandleHealthChanged(float CurrentValue, float MaxValue);

	UFUNCTION()
	void HandleHungerChanged(float CurrentValue, float MaxValue);

	UFUNCTION()
	void HandleThirstChanged(float CurrentValue, float MaxValue);

	UFUNCTION()
	void HandleTemperatureChanged(float NewTemperature);

	// ---- Widgets bound from WBP_VitalHUD (names must match exactly) ----

	UPROPERTY(BlueprintReadOnly, Category="Vitals|UI", meta=(BindWidget))
	TObjectPtr<UProgressBar> HealthBar;

	UPROPERTY(BlueprintReadOnly, Category="Vitals|UI", meta=(BindWidget))
	TObjectPtr<UTextBlock> HealthValueText;

	UPROPERTY(BlueprintReadOnly, Category="Vitals|UI", meta=(BindWidget))
	TObjectPtr<UProgressBar> HungerBar;

	UPROPERTY(BlueprintReadOnly, Category="Vitals|UI", meta=(BindWidget))
	TObjectPtr<UTextBlock> HungerValueText;

	UPROPERTY(BlueprintReadOnly, Category="Vitals|UI", meta=(BindWidget))
	TObjectPtr<UProgressBar> ThirstBar;

	UPROPERTY(BlueprintReadOnly, Category="Vitals|UI", meta=(BindWidget))
	TObjectPtr<UTextBlock> ThirstValueText;

	UPROPERTY(BlueprintReadOnly, Category="Vitals|UI", meta=(BindWidget))
	TObjectPtr<UProgressBar> TemperatureBar;

	UPROPERTY(BlueprintReadOnly, Category="Vitals|UI", meta=(BindWidget))
	TObjectPtr<UTextBlock> TemperatureValueText;

	UPROPERTY(BlueprintReadOnly, Category="Vitals|UI", meta=(BindWidget))
	TObjectPtr<UTextBlock> ConditionText;

	// ---- Design-time colors used for dynamic state feedback ----

	/** Progress bar fill color for health at normal levels */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Vitals|Colors")
	FLinearColor HealthColor = FLinearColor(0.86f, 0.18f, 0.18f, 1.f);

	/** Progress bar fill color for health / hunger / thirst when critically low */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Vitals|Colors")
	FLinearColor CriticalColor = FLinearColor(1.f, 0.32f, 0.22f, 1.f);

	/** Progress bar fill color for hunger at normal levels */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Vitals|Colors")
	FLinearColor HungerColor = FLinearColor(0.96f, 0.56f, 0.16f, 1.f);

	/** Progress bar fill color for thirst at normal levels */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Vitals|Colors")
	FLinearColor ThirstColor = FLinearColor(0.22f, 0.58f, 0.96f, 1.f);

	/** Temperature bar color when freezing */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Vitals|Colors")
	FLinearColor TemperatureColdColor = FLinearColor(0.35f, 0.62f, 1.f, 1.f);

	/** Temperature bar color at normal body temperature */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Vitals|Colors")
	FLinearColor TemperatureNormalColor = FLinearColor(0.35f, 0.86f, 0.7f, 1.f);

	/** Temperature bar color when overheating */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Vitals|Colors")
	FLinearColor TemperatureHotColor = FLinearColor(0.96f, 0.32f, 0.2f, 1.f);

	/** Condition text color when everything is normal */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Vitals|Colors")
	FLinearColor ConditionNormalColor = FLinearColor(0.55f, 0.9f, 0.62f, 1.f);

	/** Condition text color for non-critical warnings */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Vitals|Colors")
	FLinearColor ConditionWarningColor = FLinearColor(1.f, 0.78f, 0.3f, 1.f);

	/** Condition text color for critical states */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Vitals|Colors")
	FLinearColor ConditionCriticalColor = FLinearColor(0.95f, 0.22f, 0.18f, 1.f);

private:

	void RefreshHealth();
	void RefreshHunger();
	void RefreshThirst();
	void RefreshTemperature();
	void RefreshCondition();

	/** Weak pointer to the bound component */
	TWeakObjectPtr<UTDVitalsComponent> BoundVitals;
};
