// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"

//Ability System Component (GAS)
#include "AbilitySystemInterface.h"
#include "AbilitySystemComponent.h"

#include "AOnMUEPlayerState.generated.h"


DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnPlayerStatsUpdatedSignature);
/**
 * 
 */
UCLASS()
class ONMUE_API AAOnMUEPlayerState : public APlayerState, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	AAOnMUEPlayerState();

	//Implementamos la interface
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	void AddKill(int32 ScoreAmount = 100);
	void AddDeath();

	UFUNCTION(BlueprintPure, Category = "Stats")
	int32 GetKills()const { return Kills; }

	UFUNCTION(BlueprintPure, Category = "Stats")
	int32 GetDeaths()const { return Deaths; }

	UPROPERTY(BlueprintAssignable, Category = "Stats")
	FOnPlayerStatsUpdatedSignature OnStatsUpdated;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GAS | Components")
	TObjectPtr<UAbilitySystemComponent> AbilitySystemComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GAS | Attributes")
	TObjectPtr<class UUOnlineAttributeSet> AttributeSet;

	UPROPERTY(ReplicatedUsing = OnRep_Stats)
	int32 Kills = 0;

	UPROPERTY(ReplicatedUsing = OnRep_Stats)
	int32 Deaths = 0;

	UFUNCTION()
	void OnRep_Stats();

};
