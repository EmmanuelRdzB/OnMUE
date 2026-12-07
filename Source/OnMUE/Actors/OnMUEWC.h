// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "OnMUEWC.generated.h"

class UWeaponData; 

UCLASS( ClassGroup=(Combat), meta=(BlueprintSpawnableComponent) )
class ONMUE_API UOnMUEWC : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UOnMUEWC();

	void TryStartFire();

	UWeaponData* GetWeaponData();

	TSubclassOf<UGameplayEffect> GetDamageEffectClass() const;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintCallable, Category = "WeaponLoadout")
	void EquipWeaponByIndex(int32 NewIndex);

	UFUNCTION(Server, Reliable)
	void Server_EquipWeapon(int32 NewIndex);

	void clearGrantedWeaponAbilities();

protected:
	// Called when the game starts
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	UWeaponData* WeaponDefinition;

	UPROPERTY(EditDefaultsOnly, Category = "Damage")
	TSubclassOf<UGameplayEffect> DamageEffectClass;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon|Loadout")
	TArray<TObjectPtr<UWeaponData>> LoadoutWeapons;

	UPROPERTY(ReplicatedUsing = OnRep_CurrentWeaponIndex)
	int32 CurrentWeaponIndex = INDEX_NONE;

	UPROPERTY(ReplicatedUsing = OnRep_AmmoChanged)
	int32 CurrentAmmo = 0;

	UPROPERTY(ReplicatedUsing = OnRep_AmmoChanged)
	int32 ReservedAmmo = 0;

	TArray<FGameplayAbilitySpecHandle> GrantedAbilityHandles;
	
	UFUNCTION()
	void OnRep_CurrentWeaponIndex();

	UFUNCTION()
	void OnRep_AmmoChanged();

	void GrantWeaponAbilities(UAbilitySystemComponent* ASC, UWeaponData* NewWeapon);

public:	
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	

	
};
