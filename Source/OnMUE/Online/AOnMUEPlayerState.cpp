// Fill out your copyright notice in the Description page of Project Settings.


#include "Online/AOnMUEPlayerState.h"
#include "Net/UnrealNetwork.h"
#include "UOnlineAttributeSet.h"

AAOnMUEPlayerState::AAOnMUEPlayerState()
{
	//Replicar el player state
	bReplicates = true;
	SetNetUpdateFrequency(100.0f);

	//Create Subobject Ability system component
	AbilitySystemComponent = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	//Create Subobject Attribute Set
	AttributeSet = CreateDefaultSubobject<UUOnlineAttributeSet>(TEXT("OnlineAttributeSet"));

	//replicated Settings ASC

	AbilitySystemComponent->SetIsReplicated(true);

	//Get a replicated mode for human Players

	AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Mixed);
}

UAbilitySystemComponent* AAOnMUEPlayerState::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

void AAOnMUEPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AAOnMUEPlayerState, Kills);
	DOREPLIFETIME(AAOnMUEPlayerState, Deaths);

}

void AAOnMUEPlayerState::AddKill(int32 ScoreAmount)
{
	if (!HasAuthority())return;
	Kills ++;
	SetScore(GetScore() + ScoreAmount);
	OnRep_Stats();
}

void AAOnMUEPlayerState::AddDeath()
{
	if (!HasAuthority())return;
	Deaths++;
	OnRep_Stats();

}

void AAOnMUEPlayerState::OnRep_Stats()
{
	OnStatsUpdated.Broadcast();
}




