// Fill out your copyright notice in the Description page of Project Settings.


#include "Online/AOnMUEGameState.h"

#include "Net/UnrealNetwork.h"

void AAOnMUEGameState::BeginPlay()
{
	UE_LOG(LogTemp, Warning, TEXT("GAMESTATE"));
}

void AAOnMUEGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AAOnMUEGameState, CurrentMatchPhase);
	DOREPLIFETIME(AAOnMUEGameState, RemainingMatchSeconds);

}

