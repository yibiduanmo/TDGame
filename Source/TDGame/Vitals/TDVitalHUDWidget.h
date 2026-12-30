// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TDVitalHUDWidget.generated.h"

class UBorder;
class UProgressBar;
class UTextBlock;
class UTDVitalsComponent;

/**
 *  Base class for the survival HUD (health, hunger, thirst, body temperature).
 *
 *  Visual layout and styling live in the Widget Blueprint "WBP_VitalHUD" (Content/UI),
 *  which inherits from this class and can be edited visually in the UMG designer.
 *  Widgets in the Blueprint must use the names below so they bind automatically via
 *  BindWidget (or BindWidgetOptional for the decorative condition widgets).
 *
 *  This class handles game logic: binding to UTDVitalsComponent and refreshing the
 *  bound widgets (values, colors, condition badge, critical pulse) from its delegates.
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

	// ---- Optional decorative widgets from WBP_VitalHUD (tinted dynamically with the condition color) ----

	/** Rounded pill background behind the condition text */
	UPROPERTY(BlueprintReadOnly, Category="Vitals|UI", meta=(BindWidgetOptional))
	TObjectPtr<UBorder> ConditionPill;

	/** Small status dot inside the condition pill */
	UPROPERTY(BlueprintReadOnly, Category="Vitals|UI", meta=(BindWidgetOptional))
	TObjectPtr<UBorder> ConditionDot;

	/** Accent bar next to the title */
	UPROPERTY(BlueprintReadOnly, Category="Vitals|UI", meta=(BindWidgetOptional))
	TObjectPtr<UBorder> ConditionAccent;

	// ---- Design-time colors used for dynamic state feedback ----

	/** Progress bar fill color for health at normal levels */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Vitals|Colors")
	FLinearColor HealthColor = FLinearColor(0.86f, 0.09f, 0.17f, 1.f);

	/** Progress bar fill color for health / hunger / thirst when critically low */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Vitals|Colors")
	FLinearColor CriticalColor = FLinearColor(0.90f, 0.13f, 0.08f, 1.f);

	/** Progress bar fill color for hunger at normal levels */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Vitals|Colors")
	FLinearColor HungerColor = FLinearColor(0.92f, 0.38f, 0.04f, 1.f);

	/** Progress bar fill color for thirst at normal levels */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Vitals|Colors")
	FLinearColor ThirstColor = FLinearColor(0.10f, 0.44f, 0.90f, 1.f);

	/** Temperature bar color when freezing */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Vitals|Colors")
	FLinearColor TemperatureColdColor = FLinearColor(0.18f, 0.42f, 0.95f, 1.f);

	/** Temperature bar color at normal body temperature */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Vitals|Colors")
	FLinearColor TemperatureNormalColor = FLinearColor(0.10f, 0.68f, 0.50f, 1.f);

	/** Temperature bar color when overheating */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Vitals|Colors")
	FLinearColor TemperatureHotColor = FLinearColor(0.92f, 0.18f, 0.06f, 1.f);

	/** Condition color when everything is normal (text, status dot, accent bar and pill tint) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Vitals|Colors")
	FLinearColor ConditionNormalColor = FLinearColor(0.36f, 0.86f, 0.54f, 1.f);

	/** Condition color for non-critical warnings */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Vitals|Colors")
	FLinearColor ConditionWarningColor = FLinearColor(0.98f, 0.68f, 0.26f, 1.f);

	/** Condition color for critical states */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Vitals|Colors")
	FLinearColor ConditionCriticalColor = FLinearColor(0.95f, 0.34f, 0.26f, 1.f);

	/** Condition color when no vitals component is bound */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Vitals|Colors")
	FLinearColor ConditionUnknownColor = FLinearColor(0.58f, 0.64f, 0.74f, 1.f);

private:

	void RefreshHealth();
	void RefreshHunger();
	void RefreshThirst();
	void RefreshTemperature();
	void RefreshCondition();

	/** Applies the given condition color to the condition text and optional decorative widgets */
	void ApplyConditionVisuals(const FLinearColor& Color);

	/** Weak pointer to the bound component */
	TWeakObjectPtr<UTDVitalsComponent> BoundVitals;

	/** Drives the critical-state pulse animation of the status dot */
	float ConditionPulseTime = 0.f;

	/** True while the current condition is critical or dead */
	bool bPulseCondition = false;
};
