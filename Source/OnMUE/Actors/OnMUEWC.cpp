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

	
	/*AActor* OwnerActor = GetOwner();
	
	//1. Initial Validation: Authority and Data Asset
	//This logic must be executed in server
	if (!OwnerActor || !OwnerActor->HasAuthority() || !WeaponDefinition) return;

	//2. Determinate the origin and direction of the weapon using IAimSouce

	FVector Origin;
	FVector Direction;
	if (IAimSource* AimInterface = Cast<IAimSource>(GetOwner()))
	{
		Origin = AimInterface->GetAimOrigin();
		Direction = AimInterface->GetAimDirection();
	}
	else
	{
		//Security fallback if the owner has no Interface.
		FRotator ViewRotation;
		OwnerActor->GetActorEyesViewPoint(Origin, ViewRotation);
		Direction = ViewRotation.Vector();
	}
	//Calculate the end of the trace
	FVector EndLocation = Origin + (Direction * 1000);

	//3. Line trace execution

	FHitResult HitResult;
	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(OwnerActor); //Ignore ourself

	bool bHit = GetWorld()->LineTraceSingleByChannel(HitResult, Origin, EndLocation, ECC_Visibility, QueryParams);

	DrawDebugLine( GetWorld(), Origin, EndLocation, bHit ? FColor::Green : FColor::Red, false, 2.0f, 0 , 1.5f);

	if (bHit)
	{
		DrawDebugBox(GetWorld(), HitResult.ImpactPoint, FVector(4.f,4.f,4.f), FColor :: Yellow, false, 2.0f, 0 , 1.5f);
	}

	if (bHit && HitResult.GetActor())
	{
		AActor* TargetActor = HitResult.GetActor();

		//Get both ASC
		UAbilitySystemComponent* SourceASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(OwnerActor);
		UAbilitySystemComponent* TargetASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(TargetActor);

		if (!SourceASC )
		{
			GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Red, TEXT("ERROR: SourceASC es NULL (Revisa la compilación de la Interfaz del atacante)"));
		}
		if (!TargetASC )
		{
			FString ObjectiveName = TargetActor ? TargetActor->GetName() : TEXT("Nada");
			GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Red, (TEXT("ERROR: TargetASC es NULL. Le disparaste a: %s"), *ObjectiveName));
		}
		if (WeaponDefinition && !WeaponDefinition->DamageEffect)
		{
			GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Orange, TEXT("ERROR: DamageEffectClass es NULL. Falta asignar el GE en el Data Asset."));
		}


		//Validate both ASC and if the weapon data has a valid effect
		if (SourceASC && TargetASC && WeaponDefinition->DamageEffect)
		{
			//Create the context effect
			FGameplayEffectContextHandle EffectContext = SourceASC->MakeEffectContext();
			EffectContext.AddSourceObject(this);

			//KEY POINT. send HitResult to the context
			//This allows ExecCalc for headshots.

			EffectContext.AddHitResult(HitResult);

			//Create the SpecHadle

			FGameplayEffectSpecHandle SpecHandle = SourceASC->MakeOutgoingSpec(WeaponDefinition->DamageEffect, 1.0f, EffectContext);

			if (SpecHandle.IsValid())
			{
				SpecHandle.Data->SetSetByCallerMagnitude(FGameplayTag::RequestGameplayTag(FName("Data.Damage")), WeaponDefinition->BaseDamage);

				//Apply the effect to the objective
				SourceASC->ApplyGameplayEffectSpecToTarget(*SpecHandle.Data.Get(), TargetASC);
			}
		}
	}*/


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

