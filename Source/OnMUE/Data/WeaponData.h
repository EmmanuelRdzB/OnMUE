// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayEffect.h"
#include "WeaponData.generated.h"

/**
 * 
 */

class UGameplayEffect;
class UGameplayAbility;
class USkeletalMeshComponent;

UENUM(BlueprintType)
enum class EWeaponType : uint8
{
	Hitscan UMETA(DisplayName = "Hitscan (Rifle)"),
	Projectile UMETA(DisplayName = "Projectile (Rocketlauncher)"),
};

UCLASS()
class ONMUE_API UWeaponData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Settings")
	FName WeaponName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Settings")
	EWeaponType WeaponType;

	//Skeletal mesh 
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mesh")
	TObjectPtr<USkeletalMesh> SkeletalMesh;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Statistics")
	float BaseDamage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Statistics")
	float FireRate;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Statistics")
	int32 MaxClipAmmo = 30;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Statistics")
	int32 MaxReservedAmmo = 90;

	//Gameplay effects, abilities and tags
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|GAS")
	TArray<TSubclassOf<UGameplayAbility>> WeaponAbilities;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Effects")
	TSubclassOf<UGameplayEffect> DamageEffect;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|GAS")
	FGameplayTag WeaponTypeTag;

};
