// Fill out your copyright notice in the Description page of Project Settings.


#include "TDTestActor.h"
#include "Components/StaticMeshComponent.h"

// Sets default values
ATDTestActor::ATDTestActor()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	MeshComp = CreateDefaultSubobject<UStaticMeshComponent>
		(TEXT("MeshComp"));
	RootComponent = MeshComp;

}

// Called when the game starts or when spawned
void ATDTestActor::BeginPlay()
{
	Super::BeginPlay();

	UE_LOG(LogTemp, Warning, TEXT
	("[BeginPlay]曼波神明降世！Count=%d Name=%s"),TestCount, *TestName);
	PrintTestInfo();
	
}

// Called every frame
void ATDTestActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	SecondTimer += DeltaTime;
	if (SecondTimer >= 1.0f) {
		SecondTimer = 0.f;
		TestNumbers.Add(FMath::RandRange(1, 100));
		TestScores.Add(FString::Printf(TEXT("Day%d"), TestNumbers.Num()), 
			TestNumbers.Last());
		UE_LOG(LogTemp, Warning, TEXT("[Tick]第 %d 秒：TArray 有 %d 个元素，TMap 有 %d 个键值对"),
			TestNumbers.Num(), TestNumbers.Num(), TestScores.Num());
	}
}

void ATDTestActor::EndPlay(const EEndPlayReason::Type EndPlayReason) {
	Super::EndPlay(EndPlayReason);

	UE_LOG(LogTemp, Warning, TEXT("[EndPlay]大运来喽！最终 Count=%d"), 
		TestCount);
}

void ATDTestActor::PrintTestInfo() {
	UE_LOG(LogTemp, Warning, TEXT("[PrintTestInfo] Count=%d，Name=%s"),
		TestCount,*TestName);
	for (int32 i = 0; i < TestNumbers.Num(); ++i) {
		UE_LOG(LogTemp, Warning, TEXT("	TestNumbers[%d]=%d"),i,
			TestNumbers[i]);
	}
	for (const TPair<FString, int32>& Pair : TestScores) {
		UE_LOG(LogTemp, Warning, TEXT("Scores[%s]=%d"),*Pair.Key,
			Pair.Value);
	}
}