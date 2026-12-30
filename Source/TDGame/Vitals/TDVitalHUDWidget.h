// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TDVitalHUDWidget.generated.h"

class UBorder;
class UCanvasPanel;
class UProgressBar;
class UTextBlock;
class UTDVitalsComponent;

/**
 *  Base class for the survival HUD (health, hunger, thirst, body temperature).
 *
 *  Visual layout and styling live in the Widget Blueprint "WBP_VitalHUD" (Content/UI),
 *  which inherits from this class and can be edited visually in the UMG designer.
 *  Widgets in the Blueprint must use the names below so they bind automatically via
 *  BindWidget. Health is the primary, largest bar; hunger, thirst and temperature are
 *  compact secondary rows without a shared background panel.
 *
 *  Body temperature is displayed as a centered gauge instead of a "fuller is better"
 *  bar: cold (blue), comfortable (green) and hot (red) zones with a marker showing the
 *  current temperature. Normal body temperature sits in the middle of the gauge.
 *
 *  This class handles game logic: binding to UTDVitalsComponent and refreshing the
 *  bound widgets (values, colors, temperature marker) from its delegates.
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

	/** Canvas that hosts the temperature gauge track, colored zones and marker */
	UPROPERTY(BlueprintReadOnly, Category="Vitals|UI", meta=(BindWidget))
	TObjectPtr<UCanvasPanel> TemperatureGauge;

	UPROPERTY(BlueprintReadOnly, Category="Vitals|UI", meta=(BindWidget))
	TObjectPtr<UBorder> TemperatureColdZone;

	UPROPERTY(BlueprintReadOnly, Category="Vitals|UI", meta=(BindWidget))
	TObjectPtr<UBorder> TemperatureComfortZone;

	UPROPERTY(BlueprintReadOnly, Category="Vitals|UI", meta=(BindWidget))
	TObjectPtr<UBorder> TemperatureHotZone;

	/** Movable marker showing the current temperature on the gauge */
	UPROPERTY(BlueprintReadOnly, Category="Vitals|UI", meta=(BindWidget))
	TObjectPtr<UBorder> TemperatureMarker;

	UPROPERTY(BlueprintReadOnly, Category="Vitals|UI", meta=(BindWidget))
	TObjectPtr<UTextBlock> TemperatureValueText;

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

	/** Temperature gauge color when freezing */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Vitals|Colors")
	FLinearColor TemperatureColdColor = FLinearColor(0.18f, 0.42f, 0.95f, 1.f);

	/** Temperature gauge color at normal body temperature */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Vitals|Colors")
	FLinearColor TemperatureNormalColor = FLinearColor(0.10f, 0.68f, 0.50f, 1.f);

	/** Temperature gauge color when overheating */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Vitals|Colors")
	FLinearColor TemperatureHotColor = FLinearColor(0.92f, 0.18f, 0.06f, 1.f);

private:

	void RefreshHealth();
	void RefreshHunger();
	void RefreshThirst();
	void RefreshTemperature();

	/** Recomputes the temperature zone widths and marker position from the gauge geometry */
	void UpdateTemperatureGaugeLayout();

	/** Weak pointer to the bound component */
	TWeakObjectPtr<UTDVitalsComponent> BoundVitals;

	/** Body temperature mapped to 0-1, used to place the gauge marker */
	float TemperaturePercent = 0.5f;
};
