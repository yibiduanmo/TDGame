// Copyright Epic Games, Inc. All Rights Reserved.

#include "Vitals/TDVitalHUDWidget.h"
#include "Vitals/TDVitalsComponent.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

namespace
{
	const FLinearColor NormalValueTextColor(0.95f, 0.97f, 1.f, 0.96f);

	constexpr float TemperatureTrackHeight = 8.f;
	constexpr float TemperatureMarkerWidth = 4.f;
	constexpr float TemperatureMarkerHeight = 14.f;
}

void UTDVitalHUDWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	// Fallback binding: if the controller did not bind us, find the component on the possessed pawn.
	if (!BoundVitals.IsValid())
	{
		if (APlayerController* OwningController = GetOwningPlayer())
		{
			if (APawn* Pawn = OwningController->GetPawn())
			{
				if (UTDVitalsComponent* Found = Pawn->FindComponentByClass<UTDVitalsComponent>())
				{
					BindToVitals(Found);
				}
			}
		}
	}

	// Keep the temperature marker aligned after the first layout pass or a resolution change.
	UpdateTemperatureGaugeLayout();
}

void UTDVitalHUDWidget::BindToVitals(UTDVitalsComponent* InVitals)
{
	UTDVitalsComponent* OldVitals = BoundVitals.Get();
	if (OldVitals == InVitals)
	{
		return;
	}

	if (OldVitals)
	{
		OldVitals->OnHealthChanged.RemoveDynamic(this, &UTDVitalHUDWidget::HandleHealthChanged);
		OldVitals->OnHungerChanged.RemoveDynamic(this, &UTDVitalHUDWidget::HandleHungerChanged);
		OldVitals->OnThirstChanged.RemoveDynamic(this, &UTDVitalHUDWidget::HandleThirstChanged);
		OldVitals->OnTemperatureChanged.RemoveDynamic(this, &UTDVitalHUDWidget::HandleTemperatureChanged);
	}

	BoundVitals = InVitals;

	if (InVitals)
	{
		InVitals->OnHealthChanged.AddDynamic(this, &UTDVitalHUDWidget::HandleHealthChanged);
		InVitals->OnHungerChanged.AddDynamic(this, &UTDVitalHUDWidget::HandleHungerChanged);
		InVitals->OnThirstChanged.AddDynamic(this, &UTDVitalHUDWidget::HandleThirstChanged);
		InVitals->OnTemperatureChanged.AddDynamic(this, &UTDVitalHUDWidget::HandleTemperatureChanged);
	}

	RefreshAll();
}

void UTDVitalHUDWidget::HandleHealthChanged(float CurrentValue, float MaxValue)
{
	RefreshHealth();
}

void UTDVitalHUDWidget::HandleHungerChanged(float CurrentValue, float MaxValue)
{
	RefreshHunger();
}

void UTDVitalHUDWidget::HandleThirstChanged(float CurrentValue, float MaxValue)
{
	RefreshThirst();
}

void UTDVitalHUDWidget::HandleTemperatureChanged(float NewTemperature)
{
	RefreshTemperature();
}

void UTDVitalHUDWidget::RefreshAll()
{
	RefreshHealth();
	RefreshHunger();
	RefreshThirst();
	RefreshTemperature();
}

void UTDVitalHUDWidget::RefreshHealth()
{
	const UTDVitalsComponent* Vitals = BoundVitals.Get();

	float Current = 0.f;
	float Max = 0.f;
	if (Vitals)
	{
		Current = Vitals->GetHealth();
		Max = Vitals->GetMaxHealth();
	}

	if (HealthBar)
	{
		const float Percent = Max > 0.f ? Current / Max : 0.f;
		HealthBar->SetPercent(Percent);

		const FLinearColor BarColor = Vitals && Vitals->IsDead()
			? FLinearColor(0.25f, 0.27f, 0.32f, 1.f)
			: (Percent < 0.25f ? CriticalColor : HealthColor);
		HealthBar->SetFillColorAndOpacity(BarColor);
	}

	if (HealthValueText)
	{
		HealthValueText->SetText(FText::FromString(FString::Printf(TEXT("%d / %d"), FMath::RoundToInt(Current), FMath::RoundToInt(Max))));
	}
}

void UTDVitalHUDWidget::RefreshHunger()
{
	const UTDVitalsComponent* Vitals = BoundVitals.Get();

	float Current = 0.f;
	float Max = 0.f;
	float Percent = 0.f;
	if (Vitals)
	{
		Current = Vitals->GetHunger();
		Max = Vitals->GetMaxHunger();
		Percent = Vitals->GetHungerPercent();
	}

	if (HungerBar)
	{
		HungerBar->SetPercent(Percent);
		HungerBar->SetFillColorAndOpacity(Percent < 0.2f ? CriticalColor : HungerColor);
	}

	if (HungerValueText)
	{
		HungerValueText->SetText(FText::FromString(FString::Printf(TEXT("%d / %d"), FMath::RoundToInt(Current), FMath::RoundToInt(Max))));
	}
}

void UTDVitalHUDWidget::RefreshThirst()
{
	const UTDVitalsComponent* Vitals = BoundVitals.Get();

	float Current = 0.f;
	float Max = 0.f;
	float Percent = 0.f;
	if (Vitals)
	{
		Current = Vitals->GetThirst();
		Max = Vitals->GetMaxThirst();
		Percent = Vitals->GetThirstPercent();
	}

	if (ThirstBar)
	{
		ThirstBar->SetPercent(Percent);
		ThirstBar->SetFillColorAndOpacity(Percent < 0.2f ? CriticalColor : ThirstColor);
	}

	if (ThirstValueText)
	{
		ThirstValueText->SetText(FText::FromString(FString::Printf(TEXT("%d / %d"), FMath::RoundToInt(Current), FMath::RoundToInt(Max))));
	}
}

void UTDVitalHUDWidget::RefreshTemperature()
{
	const UTDVitalsComponent* Vitals = BoundVitals.Get();

	float Temperature = 0.f;
	TemperaturePercent = 0.5f;
	FLinearColor ValueColor = NormalValueTextColor;

	if (Vitals)
	{
		Temperature = Vitals->GetTemperature();
		TemperaturePercent = Vitals->GetTemperaturePercent();

		if (Vitals->IsHypothermic())
		{
			ValueColor = TemperatureColdColor;
		}
		else if (Vitals->IsOverheated())
		{
			ValueColor = TemperatureHotColor;
		}
	}

	if (TemperatureColdZone)
	{
		TemperatureColdZone->SetBrushColor(FLinearColor(TemperatureColdColor.R, TemperatureColdColor.G, TemperatureColdColor.B, 0.92f));
	}
	if (TemperatureComfortZone)
	{
		TemperatureComfortZone->SetBrushColor(FLinearColor(TemperatureNormalColor.R, TemperatureNormalColor.G, TemperatureNormalColor.B, 0.92f));
	}
	if (TemperatureHotZone)
	{
		TemperatureHotZone->SetBrushColor(FLinearColor(TemperatureHotColor.R, TemperatureHotColor.G, TemperatureHotColor.B, 0.92f));
	}

	if (TemperatureValueText)
	{
		TemperatureValueText->SetText(FText::FromString(Vitals ? FString::Printf(TEXT("%.1f°C"), Temperature) : TEXT("--")));
		TemperatureValueText->SetColorAndOpacity(FSlateColor(ValueColor));
	}

	UpdateTemperatureGaugeLayout();
}

void UTDVitalHUDWidget::UpdateTemperatureGaugeLayout()
{
	if (!TemperatureGauge)
	{
		return;
	}

	const FVector2D GaugeSize = TemperatureGauge->GetCachedGeometry().GetLocalSize();
	const float GaugeWidth = GaugeSize.X;
	const float GaugeHeight = GaugeSize.Y > KINDA_SMALL_NUMBER ? GaugeSize.Y : 16.f;
	if (GaugeWidth <= 1.f)
	{
		return;
	}

	const UTDVitalsComponent* Vitals = BoundVitals.Get();
	const float MinTemperature = Vitals ? Vitals->GetMinTemperature() : 30.f;
	const float MaxTemperature = Vitals ? Vitals->GetMaxTemperature() : 42.f;
	const float ColdThreshold = Vitals ? Vitals->HypothermiaThreshold : 35.f;
	const float HotThreshold = Vitals ? Vitals->HyperthermiaThreshold : 39.f;
	const float Span = FMath::Max(MaxTemperature - MinTemperature, KINDA_SMALL_NUMBER);

	const float ColdPercent = FMath::Clamp((ColdThreshold - MinTemperature) / Span, 0.f, 1.f);
	const float HotPercent = FMath::Clamp((HotThreshold - MinTemperature) / Span, ColdPercent, 1.f);
	const float TrackY = (GaugeHeight - TemperatureTrackHeight) * 0.5f;

	auto PlaceZone = [GaugeWidth, TrackY](UBorder* Zone, float StartPercent, float EndPercent)
	{
		if (!Zone)
		{
			return;
		}
		if (UCanvasPanelSlot* ZoneSlot = Cast<UCanvasPanelSlot>(Zone->Slot))
		{
			ZoneSlot->SetAutoSize(false);
			ZoneSlot->SetAlignment(FVector2D(0.f, 0.f));
			ZoneSlot->SetPosition(FVector2D(StartPercent * GaugeWidth, TrackY));
			ZoneSlot->SetSize(FVector2D(FMath::Max(0.f, (EndPercent - StartPercent) * GaugeWidth), TemperatureTrackHeight));
		}
	};

	PlaceZone(TemperatureColdZone, 0.f, ColdPercent);
	PlaceZone(TemperatureComfortZone, ColdPercent, HotPercent);
	PlaceZone(TemperatureHotZone, HotPercent, 1.f);

	if (TemperatureMarker)
	{
		if (UCanvasPanelSlot* MarkerSlot = Cast<UCanvasPanelSlot>(TemperatureMarker->Slot))
		{
			const float MarkerHalfWidth = TemperatureMarkerWidth * 0.5f;
			const float ClampedPercent = FMath::Clamp(TemperaturePercent, 0.f, 1.f);
			const float MarkerX = FMath::Clamp(ClampedPercent * GaugeWidth, MarkerHalfWidth, FMath::Max(MarkerHalfWidth, GaugeWidth - MarkerHalfWidth));

			MarkerSlot->SetAutoSize(false);
			MarkerSlot->SetAlignment(FVector2D(0.5f, 0.5f));
			MarkerSlot->SetPosition(FVector2D(MarkerX, GaugeHeight * 0.5f));
			MarkerSlot->SetSize(FVector2D(TemperatureMarkerWidth, TemperatureMarkerHeight));
		}
	}
}
