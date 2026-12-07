// Fill out your copyright notice in the Description page of Project Settings.


#include "GA_Melee.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEvent.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "DrawDebugHelpers.h"
#include "AbilitySystemComponent.h"


UGA_Melee::UGA_Melee()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;


	FGameplayTag SprintTag = FGameplayTag::RequestGameplayTag(FName("State.Combat.InCombat"));
	ActivationOwnedTags.AddTag(SprintTag);
}

void UGA_Melee::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	//1. Wait for the impact event (Wait Gameplay Event)

	UAbilityTask_WaitGameplayEvent* WaitEventTask = UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(
		this,
		FGameplayTag::RequestGameplayTag(FName("Event.Montage.MeleeHit")),
		nullptr,
		false,
		false);

	if (WaitEventTask)
	{
		WaitEventTask->EventReceived.AddDynamic(this, &UGA_Melee::OnEventReceived);
		WaitEventTask->ReadyForActivation();
	}

	//2. Task: Play Animation Montage and Wait

	UAbilityTask_PlayMontageAndWait* PlayMontageTask = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(
		this,
		NAME_None,
		MeleeMontage,
		1.0f);

	if (PlayMontageTask)
	{
		PlayMontageTask->OnCompleted.AddDynamic(this, &UGA_Melee::OnMontageCompleted);
		PlayMontageTask->OnInterrupted.AddDynamic(this, &UGA_Melee::OnMontageInterrupted);
		PlayMontageTask->OnBlendOut.AddDynamic(this, &UGA_Melee::OnMontageInterrupted);
		PlayMontageTask->ReadyForActivation();
	}
}

void UGA_Melee::OnMontageCompleted()
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

void UGA_Melee::OnMontageInterrupted()
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);

}

void UGA_Melee::OnEventReceived(FGameplayEventData Payload)
{
	//Aply the Damage effect
	// 1. Validar autoridad: el daño y el ExecCalc solo corren en el servidor
	if (!HasAuthority(&CurrentActivationInfo)) return;

	AActor* AvatarActor = GetAvatarActorFromActorInfo();
	UAbilitySystemComponent* SourceASC = GetAbilitySystemComponentFromActorInfo();
	if (!AvatarActor || !SourceASC || !DamageEffectClass) return;

	// 2. Definir origen y dirección del golpe cuerpo a cuerpo
	FVector StartLocation;
	FRotator ViewRotation;
	AvatarActor->GetActorEyesViewPoint(StartLocation, ViewRotation);
	FVector EndLocation = StartLocation + (ViewRotation.Vector() * MeleeRange);

	// 3. Ejecutar detección física (Sphere Sweep) ignorando al atacante
	FHitResult HitResult;
	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(AvatarActor);

	bool bHit = GetWorld()->SweepSingleByChannel(
		HitResult,
		StartLocation,
		EndLocation,
		FQuat::Identity,
		ECC_Visibility,
		FCollisionShape::MakeSphere(MeleeRadius),
		QueryParams
	);

	// Visualización de depuración en el servidor
	DrawDebugSphere(GetWorld(), bHit ? HitResult.ImpactPoint : EndLocation, MeleeRadius, 12, bHit ? FColor::Green : FColor::Red, false, 1.5f);

	// 4. Aplicar el GameplayEffect con SetByCaller hacia el ExecCalc_Damage
	if (bHit && HitResult.GetActor())
	{
		UAbilitySystemComponent* TargetASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(HitResult.GetActor());
		if (TargetASC)
		{
			FGameplayEffectContextHandle EffectContext = SourceASC->MakeEffectContext();
			EffectContext.AddSourceObject(AvatarActor);
			EffectContext.AddHitResult(HitResult);

			FGameplayEffectSpecHandle SpecHandle = SourceASC->MakeOutgoingSpec(DamageEffectClass, GetAbilityLevel(), EffectContext);
			if (SpecHandle.IsValid())
			{
				SpecHandle.Data->SetSetByCallerMagnitude(
					FGameplayTag::RequestGameplayTag(FName("Data.Damage")),
					MeleeDamage
				);

				SourceASC->ApplyGameplayEffectSpecToTarget(*SpecHandle.Data.Get(), TargetASC);
			}
		}
	}
}

