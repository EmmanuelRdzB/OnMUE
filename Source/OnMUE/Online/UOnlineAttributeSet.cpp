// Fill out your copyright notice in the Description page of Project Settings.


#include "Online/UOnlineAttributeSet.h"

#include "AOnMUEPlayerState.h"
#include "GameplayEffectExtension.h"
#include "OnMUECharacter.h"
#include "Net/UnrealNetwork.h"
#include "Transform/TransformableHandleUtils.h"


UUOnlineAttributeSet::UUOnlineAttributeSet()
{
	InitHealth(200.0f);

	InitMaxHealth(200.0f);

	InitStamina(100.0f);

	InitArmor(50.0f);

}

void UUOnlineAttributeSet::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION_NOTIFY(UUOnlineAttributeSet, Health, COND_None, REPNOTIFY_Always);

	DOREPLIFETIME_CONDITION_NOTIFY(UUOnlineAttributeSet, MaxHealth, COND_None, REPNOTIFY_Always);

	DOREPLIFETIME_CONDITION_NOTIFY(UUOnlineAttributeSet, Stamina, COND_None, REPNOTIFY_Always);

	DOREPLIFETIME_CONDITION_NOTIFY(UUOnlineAttributeSet, Armor, COND_None, REPNOTIFY_Always);

}

void UUOnlineAttributeSet::OnRep_Health(const FGameplayAttributeData& OldHealth)
{

	GAMEPLAYATTRIBUTE_REPNOTIFY(UUOnlineAttributeSet, Health, OldHealth)
	
}

void UUOnlineAttributeSet::OnRep_MaxHealth(const FGameplayAttributeData& OldMaxHealth)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UUOnlineAttributeSet, MaxHealth, OldMaxHealth)
}

void UUOnlineAttributeSet::OnRep_Stamina(const FGameplayAttributeData& OldStamina)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UUOnlineAttributeSet, Stamina, OldStamina)
}

void UUOnlineAttributeSet::OnRep_Armor(const FGameplayAttributeData& OldArmor)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UUOnlineAttributeSet, Stamina, OldArmor)
}

void UUOnlineAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);

	if (Attribute == GetHealthAttribute())
	{
		NewValue = FMath::Clamp<float>(NewValue, 0.0f, GetMaxHealth());
	}
}

void UUOnlineAttributeSet::PostGameplayEffectExecute(const struct FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);

	if (Data.EvaluatedData.Attribute == GetHealthAttribute())
	{
		SetHealth(FMath::Clamp(GetHealth(), 0.0f, GetMaxHealth()));

		if (GetHealth() <= 0.0f)
		{
			AActor* TargetActor = Data.Target.AbilityActorInfo.IsValid() ? Data.Target.AbilityActorInfo->AvatarActor.Get() : nullptr;
			AOnMUECharacter* Victim = Cast<AOnMUECharacter>(TargetActor);
			
					 if (Victim && !Victim->IsDead())
					 {
					 	AAOnMUEPlayerState* KillerPS = nullptr;
					 	//Get the ASC from the killer directly from the EffectContext
					 	if (UAbilitySystemComponent* SourceASC = Data.EffectSpec.GetContext().GetOriginalInstigatorAbilitySystemComponent())
					 	{
					 		KillerPS = Cast<AAOnMUEPlayerState>(SourceASC->GetOwnerActor());
					 	}


					 	// Check if the instigator is Pawn/Character
					 	if (!KillerPS)
					 	{
					 		if (APawn* KillerPawn = Cast<APawn>(Data.EffectSpec.GetContext().GetInstigator()))
					 		{
					 			KillerPS = KillerPawn->GetPlayerState<AAOnMUEPlayerState>();
					 		}
					 	}


					 	if (AAOnMUEPlayerState* VictimPS = Victim->GetPlayerState<AAOnMUEPlayerState>())
					 	{
					 		VictimPS->AddDeath();


					 		if (KillerPS && KillerPS != VictimPS)
					 		{
					 			KillerPS->AddKill(100);
					 		}
					 	}
					 	Victim->HandleDeath();
					 }
		}
	}
}





