#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FireInterface.h"
#include "TimerManager.h"
#include "AWeaponBase.generated.h"

class USkeletalMeshComponent;
class UStaticMeshComponent;

UCLASS()
class TESTING_CPP_FPS_DEMO_API AWeaponBase : public AActor, public IFireInterface
{
	GENERATED_BODY()
	
public:	
	AWeaponBase();

protected:
	virtual void BeginPlay() override;

	UFUNCTION(BlueprintPure, Category = "Weapon")
	FVector GetAimSocketLocation(AActor* WeaponActor);

	//枪
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly,Category = "Gun")
	TObjectPtr<USkeletalMeshComponent> Gun;

	//弹匣
	UPROPERTY(EditDefaultsOnly, BlueprintReadonly, Category = "Gun|Parts")
	TObjectPtr<UStaticMeshComponent> Magazine;

	//枪托
	UPROPERTY(EditDefaultsOnly, BlueprintReadonly, Category = "Gun|Parts")
	TObjectPtr<UStaticMeshComponent> Stock;

	//护木
	UPROPERTY(EditDefaultsOnly, BlueprintReadonly, Category = "Gun|Parts")
	TObjectPtr<UStaticMeshComponent> Barrel;

	//瞄准镜
	UPROPERTY(EditDefaultsOnly, BlueprintReadonly, Category = "Gun|Parts")
	TObjectPtr<UStaticMeshComponent> Scope;

	//照门
	UPROPERTY(EditDefaultsOnly, BlueprintReadonly, Category = "Gun|Parts")
	TObjectPtr<UStaticMeshComponent> Sight;

	//子弹数量
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ammo")
	int MagSize = 30;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ammo")
	int TotalAmmo = 210;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ammo")
	int CurrentAmmo = MagSize;

	//射速
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FireRate")
	float FireRate = 0.1f;

	//开火timer
	FTimerHandle FireTimerHandle;

public:	
	virtual void Tick(float DeltaTime) override;

	//开火
	virtual void StartWeaponFire() override;
	virtual void StopWeaponFire() override;

	//一次开火
	void FireOneShot();

	//播放武器开火特效
	UFUNCTION(Category = "Weapon|Effects")
	void PlayFireEffects();

	//播放武蒙太奇动画
	UFUNCTION(BlueprintImplementableEvent, Category = "Weapon|Effects")
	void PlayFireMontage();

	//播放音效
	UFUNCTION(BlueprintImplementableEvent, Category = "Weapon|Effects")
	void PlayFireSound();

	//生成Nigara特效
	UFUNCTION(BlueprintImplementableEvent, Category = "Weapon|Effects")
	void PlayMuzzleFlash();

	//生成弹壳
	UFUNCTION(BlueprintImplementableEvent, Category = "Weapon|Effects")
	void SpawnCasing();
};
