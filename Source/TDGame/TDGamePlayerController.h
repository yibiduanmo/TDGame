// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "TDGamePlayerController.generated.h"

class UInputMappingContext;
class UUserWidget;
class UTDVitalHUDWidget;

/**
 *  Basic PlayerController class for a third person game
 *  Manages input mappings and the survival vitals HUD
 */
UCLASS(abstract)
class ATDGamePlayerController : public APlayerController
{
	GENERATED_BODY()
	
protected:

	/** Input Mapping Contexts */
	UPROPERTY(EditAnywhere, Category ="Input|Input Mappings")
	TArray<UInputMappingContext*> DefaultMappingContexts;

	/** Input Mapping Contexts */
	UPROPERTY(EditAnywhere, Category="Input|Input Mappings")
	TArray<UInputMappingContext*> MobileExcludedMappingContexts;

	/** Mobile controls widget to spawn */
	UPROPERTY(EditAnywhere, Category="Input|Touch Controls")
	TSubclassOf<UUserWidget> MobileControlsWidgetClass;

	/** Pointer to the mobile controls widget */
	UPROPERTY()
	TObjectPtr<UUserWidget> MobileControlsWidget;

	/** If true, the player will use UMG touch controls even if not playing on mobile platforms */
	UPROPERTY(EditAnywhere, Config, Category = "Input|Touch Controls")
	bool bForceTouchControls = false;

	/** Class of the survival vitals HUD widget (defaults to the native C++ widget) */
	UPROPERTY(EditAnywhere, Category="UI|Vitals")
	TSubclassOf<UTDVitalHUDWidget> VitalHUDWidgetClass;

	/** Instance of the survival vitals HUD widget */
	UPROPERTY()
	TObjectPtr<UTDVitalHUDWidget> VitalHUDWidget;

	/** Gameplay initialization */
	virtual void BeginPlay() override;

	/** Input mapping context setup */
	virtual void SetupInputComponent() override;

	/** Rebinding the HUD when the pawn changes */
	virtual void OnPossess(APawn* InPawn) override;
	virtual void AcknowledgePossession(APawn* InPawn) override;

	/** Returns true if the player should use UMG touch controls */
	bool ShouldUseTouchControls() const;

	/** Creates the vitals HUD and binds it to the current pawn */
	void CreateVitalHUD();

	/** Binds the vitals HUD to the given pawn's UTDVitalsComponent */
	void BindVitalsToPawn(APawn* Pawn);

	/** Returns the vitals component of the possessed pawn, if any */
	class UTDVitalsComponent* GetPlayerVitals() const;

public:

	/** Constructor */
	ATDGamePlayerController();

	// ---- Debug console commands (usable from the PIE console) ----

	/** Prints all current vital values to the log */
	UFUNCTION(Exec)
	void TdVitals();

	/** Restores 30 hunger (simulates eating) */
	UFUNCTION(Exec)
	void TdEat();

	/** Restores 30 thirst (simulates drinking) */
	UFUNCTION(Exec)
	void TdDrink();

	/** Applies the given amount of damage */
	UFUNCTION(Exec)
	void TdDamage(float Amount = 10.f);

	/** Heals the given amount of health */
	UFUNCTION(Exec)
	void TdHeal(float Amount = 20.f);

	/** Adjusts body temperature by the given amount in Celsius */
	UFUNCTION(Exec)
	void TdTemp(float Delta = -1.f);

	/** Sets the ambient temperature in Celsius */
	UFUNCTION(Exec)
	void TdAmbient(float Temperature = 22.f);

	/** Resets all vitals to normal values */
	UFUNCTION(Exec)
	void TdResetVitals();
};
