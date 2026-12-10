// Fill out your copyright notice in the Description page of Project Settings.


#include "Online/AOnMUEGameState.h"
#include "Online\AOnMUEPlayerState.h"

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

TArray<AAOnMUEPlayerState*> AAOnMUEGameState::GetSortedPlayerStates() const
{
	TArray<AAOnMUEPlayerState*> SortedPlayers;

	for (APlayerState* PS : PlayerArray)
	{
		if (AAOnMUEPlayerState* OnlinePS = Cast<AAOnMUEPlayerState>(PS))
		{
			SortedPlayers.Add(OnlinePS);
		}
	}

	// Ordenar de mayor a menor Score (y desempatar por Kills)
	SortedPlayers.Sort([](const AAOnMUEPlayerState& A, const AAOnMUEPlayerState& B)
	{
		if (A.GetScore() != B.GetScore())
		{
			return A.GetScore() > B.GetScore();
		}
		return A.GetKills() > B.GetKills();
	});

	return SortedPlayers;

}

