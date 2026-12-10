// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "AOnMUEGameState.generated.h"


UENUM(BlueprintType)
enum class EMatchPhase : uint8
{
	WaitingToStart,
	InProgress,
	PostMatch
};
/**
 * 
 */
UCLASS()
class ONMUE_API AAOnMUEGameState : public AGameStateBase
{
	GENERATED_BODY()
	
	virtual void BeginPlay() override;
	
public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>&  OutLifetimeProps) const override;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Match")
	EMatchPhase CurrentMatchPhase = EMatchPhase::WaitingToStart;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Match")
	int32 RemainingMatchSeconds = 180;

	UFUNCTION(BlueprintCallable, Category = "Scoreboard")
	TArray<AAOnMUEPlayerState*> GetSortedPlayerStates() const;

};
