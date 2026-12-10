// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "OnMUESessionSubsystem.generated.h"

/**
 * 
 */

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSessionOperationComplete, bool, bWasSuccessful);

UCLASS()
class ONMUE_API UOnMUESessionSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	UFUNCTION(BlueprintCallable, Category = "OnMUE|Sessions")
	void CreateGameSession(int32 NumPublicConnections = 4, FString MatchType = TEXT("OnMUE_FreeForAll"));

	UFUNCTION(BlueprintCallable, Category = "OnMUE|Sessions")
	void DestroyGameSession();

	UPROPERTY(BlueprintAssignable, Category = "OnMUE|Sessions")
	FOnSessionOperationComplete OnCreateSessionCompleteEvent;

	UPROPERTY(BlueprintAssignable, Category = "OnMUE|Sessions")
	FOnSessionOperationComplete OnDestroySessionCompleteEvent;

private:

	IOnlineSessionPtr SessionInterface;
	FDelegateHandle CreateSessionCompleteHandle;
	FDelegateHandle DestroySessionCompleteHandle;
 
	bool bCreateSessionOnDestroy = false;
	int32 LastNumPublicConnections = 4;
	FString LastMatchType;
 
	void OnCreateSessionComplete(FName SessionName, bool bWasSuccessful);
	void OnDestroySessionComplete(FName SessionName, bool bWasSuccessful);


	
};
