// Fill out your copyright notice in the Description page of Project Settings.


#include "../Data/WeaponData.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "kismet/GameplayStatics.h"

#include "DrawDebugHelpers.h"

#include "OnMUEWC.h"

#include "../Data/IAimSource.h"
#include "Net/UnrealNetwork.h"


// Sets default values for this component's properties
UOnMUEWC::UOnMUEWC()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;

	// ...
}


void UOnMUEWC::TryStartFire()
{
		if (UAbilitySystemComponent* ASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(GetOwner()))
		{
			FGameplayTag ShootTag = FGameplayTag::RequestGameplayTag("Ability.Action.Shoot");

			//The client ask if to activate ability with the corresponding tag.
			ASC->TryActivateAbilitiesByTag(FGameplayTagContainer(ShootTag));
		}
}



UWeaponData* UOnMUEWC::GetWeaponData()
{
	return WeaponDefinition;
	
}

TSubclassOf<UGameplayEffect> UOnMUEWC::GetDamageEffectClass() const
{

	return WeaponDefinition ? WeaponDefinition->DamageEffect : nullptr;
	
}

void UOnMUEWC::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	//Public
	DOREPLIFETIME(UOnMUEWC, CurrentWeaponIndex);

	//Privado
	DOREPLIFETIME_CONDITION(UOnMUEWC, CurrentAmmo, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UOnMUEWC, ReservedAmmo, COND_OwnerOnly);

}

void UOnMUEWC::EquipWeaponByIndex(int32 NewIndex)
{
	if (!LoadoutWeapons.IsValidIndex(NewIndex) || NewIndex == CurrentWeaponIndex) return;
	if (GetOwner() && GetOwner()->HasAuthority())
	{
		Server_EquipWeapon_Implementation(NewIndex);
	}
	else
	{
		Server_EquipWeapon(NewIndex);
	}
}

void UOnMUEWC::Server_EquipWeapon_Implementation(int32 NewIndex)
{
	if (!LoadoutWeapons.IsValidIndex(NewIndex)) return;
	UAbilitySystemComponent* ASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(GetOwner());
	if (ASC->HasMatchingGameplayTag(FGameplayTag::RequestGameplayTag(FName("State.Status.Dead"))))
	{
		return;
	}

	// 1.- Cancel all abilities in course
	FGameplayTagContainer CalcelTags;
	CalcelTags.AddTag(FGameplayTag::RequestGameplayTag(FName("Ability.Action.Reload")));
	//CalcelTags.AddTag(FGameplayTag::RequestGameplayTag(FName("State.Jumping")));
	ASC->CancelAbilities(&CalcelTags);
	ASC->RemoveLooseGameplayTag(FGameplayTag::RequestGameplayTag(FName("State.Weapon.Reloading")));

	// 2.- Update type tags from previus weapon.
	if (WeaponDefinition && WeaponDefinition->WeaponTypeTag.IsValid())
	{
		ASC -> RemoveLooseGameplayTag(WeaponDefinition->WeaponTypeTag);
	}

	CurrentWeaponIndex = NewIndex;
	WeaponDefinition = LoadoutWeapons[CurrentWeaponIndex];

	if (WeaponDefinition)
	{
		CurrentAmmo = WeaponDefinition->MaxClipAmmo;
		ReservedAmmo = WeaponDefinition->MaxClipAmmo;

		if (WeaponDefinition->WeaponTypeTag.IsValid())
		{
			ASC->AddLooseGameplayTag(WeaponDefinition->WeaponTypeTag);
		}

		//3.- Remove last abilities and grant the new ones
		GrantWeaponAbilities(ASC, WeaponDefinition);
	}

	//Execute Visual Update
	OnRep_CurrentWeaponIndex();
}

void UOnMUEWC::clearGrantedWeaponAbilities()
{
	if (GetOwner() || GetOwner()->HasAuthority())return;

	if (UAbilitySystemComponent* ASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(GetOwner()))
	{
		for (const FGameplayAbilitySpecHandle& Handle : GrantedAbilityHandles)
		{
			ASC -> ClearAbility(Handle); 
		}
	}
	GrantedAbilityHandles.Empty();
}

// Called when the game starts
void UOnMUEWC::BeginPlay()
{
	Super::BeginPlay();

	// ...
	
}

void UOnMUEWC::OnRep_CurrentWeaponIndex()
{
	if (LoadoutWeapons.IsValidIndex(CurrentWeaponIndex))
	{
		WeaponDefinition = LoadoutWeapons[CurrentWeaponIndex];
	}
}

void UOnMUEWC::OnRep_AmmoChanged()
{
	//Delegate shoot towards the HUD
}

void UOnMUEWC::GrantWeaponAbilities(UAbilitySystemComponent* ASC, UWeaponData* NewWeapon)
{
	if (!GetOwner()->HasAuthority() || !ASC || !NewWeapon) return;
	clearGrantedWeaponAbilities();

	for (TSubclassOf<UGameplayAbility> AbilityClass : NewWeapon->WeaponAbilities)
	{
		if (AbilityClass)
		{
			FGameplayAbilitySpec Spec(AbilityClass, 1, INDEX_NONE, this);
			GrantedAbilityHandles.Add(ASC->GiveAbility(Spec));
		}
	}
}

// Called every frame
void UOnMUEWC::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// ...
}

