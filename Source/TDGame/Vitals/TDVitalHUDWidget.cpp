// Copyright Epic Games, Inc. All Rights Reserved.

#include "Vitals/TDVitalHUDWidget.h"
#include "Vitals/TDVitalsComponent.h"
#include "Components/Border.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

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

	// Subtle pulse on the status dot while the character is in a critical state.
	if (ConditionDot && bPulseCondition)
	{
		ConditionPulseTime += InDeltaTime;
		const float Pulse = 0.5f + 0.5f * FMath::Sin(ConditionPulseTime * 5.2f);
		ConditionDot->SetRenderOpacity(0.55f + 0.45f * Pulse);
	}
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

	RefreshCondition();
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

	RefreshCondition();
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

	RefreshCondition();
}

void UTDVitalHUDWidget::RefreshTemperature()
{
	const UTDVitalsComponent* Vitals = BoundVitals.Get();

	float Temperature = 0.f;
	float Percent = 0.f;
	FLinearColor BarColor = TemperatureNormalColor;
	if (Vitals)
	{
		Temperature = Vitals->GetTemperature();
		Percent = Vitals->GetTemperaturePercent();

		// Blend from cold blue to normal teal to hot red/orange.
		const float Normal = Vitals->NormalBodyTemperature;
		if (Temperature < Normal)
		{
			const float Alpha = FMath::Clamp((Temperature - Vitals->GetMinTemperature()) / FMath::Max(Normal - Vitals->GetMinTemperature(), KINDA_SMALL_NUMBER), 0.f, 1.f);
			BarColor = FMath::Lerp(TemperatureColdColor, TemperatureNormalColor, Alpha);
		}
		else
		{
			const float Alpha = FMath::Clamp((Temperature - Normal) / FMath::Max(Vitals->GetMaxTemperature() - Normal, KINDA_SMALL_NUMBER), 0.f, 1.f);
			BarColor = FMath::Lerp(TemperatureNormalColor, TemperatureHotColor, Alpha);
		}
	}

	if (TemperatureBar)
	{
		TemperatureBar->SetPercent(Percent);
		TemperatureBar->SetFillColorAndOpacity(BarColor);
	}

	if (TemperatureValueText)
	{
		TemperatureValueText->SetText(FText::FromString(Vitals ? FString::Printf(TEXT("%.1f°C"), Temperature) : TEXT("--")));
	}

	RefreshCondition();
}

void UTDVitalHUDWidget::ApplyConditionVisuals(const FLinearColor& Color)
{
	if (ConditionText)
	{
		ConditionText->SetColorAndOpacity(FSlateColor(Color));
	}
	if (ConditionPill)
	{
		ConditionPill->SetBrushColor(FLinearColor(Color.R, Color.G, Color.B, 0.16f));
	}
	if (ConditionDot)
	{
		ConditionDot->SetBrushColor(Color);
	}
	if (ConditionAccent)
	{
		ConditionAccent->SetBrushColor(Color);
	}
}

void UTDVitalHUDWidget::RefreshCondition()
{
	if (!ConditionText)
	{
		return;
	}

	const UTDVitalsComponent* Vitals = BoundVitals.Get();
	if (!Vitals)
	{
		bPulseCondition = false;
		if (ConditionDot)
		{
			ConditionDot->SetRenderOpacity(1.f);
		}
		ConditionText->SetText(FText::FromString(TEXT("状态：--")));
		ApplyConditionVisuals(ConditionUnknownColor);
		return;
	}

	if (Vitals->IsDead())
	{
		bPulseCondition = false;
		if (ConditionDot)
		{
			ConditionDot->SetRenderOpacity(1.f);
		}
		ConditionText->SetText(FText::FromString(TEXT("状态：已死亡")));
		ApplyConditionVisuals(ConditionCriticalColor);
		return;
	}

	TArray<FString> Conditions;
	bool bCritical = false;

	if (Vitals->IsStarving())
	{
		Conditions.Add(TEXT("极度饥饿"));
		bCritical = true;
	}
	else if (Vitals->IsHungry())
	{
		Conditions.Add(TEXT("饥饿"));
	}

	if (Vitals->IsDehydrated())
	{
		Conditions.Add(TEXT("严重脱水"));
		bCritical = true;
	}
	else if (Vitals->IsThirsty())
	{
		Conditions.Add(TEXT("口渴"));
	}

	if (Vitals->IsHypothermic())
	{
		Conditions.Add(TEXT("失温"));
		bCritical = true;
	}
	else if (Vitals->IsOverheated())
	{
		Conditions.Add(TEXT("中暑"));
		bCritical = true;
	}

	if (Vitals->GetHealthPercent() < 0.3f)
	{
		Conditions.Add(TEXT("重伤"));
		bCritical = true;
	}

	bPulseCondition = bCritical;
	if (!bCritical && ConditionDot)
	{
		ConditionDot->SetRenderOpacity(1.f);
	}

	if (Conditions.Num() == 0)
	{
		ConditionText->SetText(FText::FromString(TEXT("状态：正常")));
		ApplyConditionVisuals(ConditionNormalColor);
	}
	else
	{
		ConditionText->SetText(FText::FromString(FString::Printf(TEXT("状态：%s"), *FString::Join(Conditions, TEXT(" / ")))));
		ApplyConditionVisuals(bCritical ? ConditionCriticalColor : ConditionWarningColor);
	}
}
