// Copyright Epic Games, Inc. All Rights Reserved.


#include "TDGamePlayerController.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "InputMappingContext.h"
#include "Blueprint/UserWidget.h"
#include "GameFramework/Pawn.h"
#include "TDGame.h"
#include "UObject/ConstructorHelpers.h"
#include "Vitals/TDVitalHUDWidget.h"
#include "Vitals/TDVitalsComponent.h"
#include "Widgets/Input/SVirtualJoystick.h"

ATDGamePlayerController::ATDGamePlayerController()
{
	// Default to the UMG Widget Blueprint so the HUD can be edited visually in the designer.
	// The controller's Blueprint (BP_ThirdPersonPlayerController) can override VitalHUDWidgetClass.
	static ConstructorHelpers::FClassFinder<UTDVitalHUDWidget> VitalHUDClassFinder(TEXT("/Game/UI/WBP_VitalHUD"));
	if (VitalHUDClassFinder.Succeeded())
	{
		VitalHUDWidgetClass = VitalHUDClassFinder.Class;
	}
}

void ATDGamePlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (IsLocalPlayerController())
	{
		CreateVitalHUD();
		BindVitalsToPawn(GetPawn());
	}

	// only spawn touch controls on local player controllers
	if (IsLocalPlayerController() && ShouldUseTouchControls())
	{
		// spawn the mobile controls widget
		MobileControlsWidget = CreateWidget<UUserWidget>(this, MobileControlsWidgetClass);

		if (MobileControlsWidget)
		{
			// add the controls to the player screen
			MobileControlsWidget->AddToPlayerScreen(0);

		} else {

			UE_LOG(LogTDGame, Error, TEXT("Could not spawn mobile controls widget."));

		}

	}
}

void ATDGamePlayerController::CreateVitalHUD()
{
	if (VitalHUDWidget || !IsLocalPlayerController())
	{
		return;
	}

	UClass* WidgetClass = VitalHUDWidgetClass
		? VitalHUDWidgetClass.Get()
		: StaticLoadClass(UTDVitalHUDWidget::StaticClass(), nullptr, TEXT("/Game/UI/WBP_VitalHUD.WBP_VitalHUD_C"));

	if (!WidgetClass)
	{
		UE_LOG(LogTDGame, Error, TEXT("Could not find the survival HUD widget class (/Game/UI/WBP_VitalHUD). HUD will not be shown."));
		return;
	}

	VitalHUDWidget = CreateWidget<UTDVitalHUDWidget>(this, WidgetClass);
	if (VitalHUDWidget)
	{
		VitalHUDWidget->AddToViewport(10);
	}
}

void ATDGamePlayerController::BindVitalsToPawn(APawn* InPawn)
{
	if (!VitalHUDWidget)
	{
		return;
	}

	UTDVitalsComponent* Vitals = InPawn ? InPawn->FindComponentByClass<UTDVitalsComponent>() : nullptr;
	VitalHUDWidget->BindToVitals(Vitals);
}

void ATDGamePlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	BindVitalsToPawn(InPawn);
}

void ATDGamePlayerController::AcknowledgePossession(APawn* InPawn)
{
	Super::AcknowledgePossession(InPawn);
	BindVitalsToPawn(InPawn);
}

void ATDGamePlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	// only add IMCs for local player controllers
	if (IsLocalPlayerController())
	{
		// Add Input Mapping Contexts
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
		{
			for (UInputMappingContext* CurrentContext : DefaultMappingContexts)
			{
				Subsystem->AddMappingContext(CurrentContext, 0);
			}

			// only add these IMCs if we're not using mobile touch input
			if (!ShouldUseTouchControls())
			{
				for (UInputMappingContext* CurrentContext : MobileExcludedMappingContexts)
				{
					Subsystem->AddMappingContext(CurrentContext, 0);
				}
			}
		}
	}
}

bool ATDGamePlayerController::ShouldUseTouchControls() const
{
	// are we on a mobile platform? Should we force touch?
	return SVirtualJoystick::ShouldDisplayTouchInterface() || bForceTouchControls;
}

UTDVitalsComponent* ATDGamePlayerController::GetPlayerVitals() const
{
	const APawn* OwnerPawn = GetPawn();
	return OwnerPawn ? OwnerPawn->FindComponentByClass<UTDVitalsComponent>() : nullptr;
}

void ATDGamePlayerController::TdVitals()
{
	if (const UTDVitalsComponent* Vitals = GetPlayerVitals())
	{
		UE_LOG(LogTDGame, Log, TEXT("[Vitals] Health=%.1f/%.1f Hunger=%.1f/%.1f Thirst=%.1f/%.1f Temp=%.2fC Ambient=%.1fC Dead=%d"),
			Vitals->GetHealth(), Vitals->GetMaxHealth(),
			Vitals->GetHunger(), Vitals->GetMaxHunger(),
			Vitals->GetThirst(), Vitals->GetMaxThirst(),
			Vitals->GetTemperature(), Vitals->GetAmbientTemperature(),
			Vitals->IsDead() ? 1 : 0);
	}
	else
	{
		UE_LOG(LogTDGame, Warning, TEXT("[Vitals] No vitals component on the possessed pawn."));
	}
}

void ATDGamePlayerController::TdEat()
{
	if (UTDVitalsComponent* Vitals = GetPlayerVitals())
	{
		const float NewHunger = Vitals->AddHunger(30.f);
		UE_LOG(LogTDGame, Log, TEXT("[Vitals] Ate food. Hunger=%.1f"), NewHunger);
	}
}

void ATDGamePlayerController::TdDrink()
{
	if (UTDVitalsComponent* Vitals = GetPlayerVitals())
	{
		const float NewThirst = Vitals->AddThirst(30.f);
		UE_LOG(LogTDGame, Log, TEXT("[Vitals] Drank water. Thirst=%.1f"), NewThirst);
	}
}

void ATDGamePlayerController::TdDamage(float Amount)
{
	if (UTDVitalsComponent* Vitals = GetPlayerVitals())
	{
		const float Dealt = Vitals->ApplyDamage(Amount);
		UE_LOG(LogTDGame, Log, TEXT("[Vitals] Took %.1f damage. Health=%.1f"), Dealt, Vitals->GetHealth());
	}
}

void ATDGamePlayerController::TdHeal(float Amount)
{
	if (UTDVitalsComponent* Vitals = GetPlayerVitals())
	{
		const float Healed = Vitals->Heal(Amount);
		UE_LOG(LogTDGame, Log, TEXT("[Vitals] Healed %.1f. Health=%.1f"), Healed, Vitals->GetHealth());
	}
}

void ATDGamePlayerController::TdTemp(float Delta)
{
	if (UTDVitalsComponent* Vitals = GetPlayerVitals())
	{
		const float NewTemp = Vitals->AddBodyTemperature(Delta);
		UE_LOG(LogTDGame, Log, TEXT("[Vitals] Body temperature adjusted by %.2f. Temp=%.2fC"), Delta, NewTemp);
	}
}

void ATDGamePlayerController::TdAmbient(float Temperature)
{
	if (UTDVitalsComponent* Vitals = GetPlayerVitals())
	{
		Vitals->SetAmbientTemperature(Temperature);
		UE_LOG(LogTDGame, Log, TEXT("[Vitals] Ambient temperature set to %.1fC"), Temperature);
	}
}

void ATDGamePlayerController::TdResetVitals()
{
	if (UTDVitalsComponent* Vitals = GetPlayerVitals())
	{
		Vitals->ResetVitals();
		UE_LOG(LogTDGame, Log, TEXT("[TDVitals] Vitals reset."));
	}
}
