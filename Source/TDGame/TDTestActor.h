// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TDTestActor.generated.h"

class UStaticMeshComponent;

UCLASS()
class TDGAME_API ATDTestActor : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ATDTestActor();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Test")
	int32 TestCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Test")
	FString TestName = TEXT("HELLO");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Test")
	TArray<int32> TestNumbers;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Test")
	TMap<FString, int32>TestScores;

	UFUNCTION(BlueprintCallable, Category = "Test")
	void PrintTestInfo();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason)override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Test")
	TObjectPtr<UStaticMeshComponent> MeshComp;

	float SecondTimer = 0.f;
};
