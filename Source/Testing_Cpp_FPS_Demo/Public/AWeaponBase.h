#pragma once

#include "CoreMinimal.h"
#include "Engine/HitResult.h"
#include "GameFramework/Actor.h"
#include "FireInterface.h"
#include "TimerManager.h"
#include "AWeaponBase.generated.h"

class USkeletalMeshComponent;
class UStaticMeshComponent;

//武器状态枚举
UENUM(BlueprintType)
enum class EWeaponState : uint8
{
	Idle  UMETA(DisplayName = "idle"),
	Fire  UMETA (DisplayName = "fire"),
	Reload  UMETA(DisplayName = "reload")
};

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

	//播放武蒙太奇动画
	UFUNCTION(BlueprintImplementableEvent, Category = "Weapon|Effects")
	void PlayFireMontage();

	UFUNCTION(BlueprintImplementableEvent, Category = "Weapon|Reload")
	void PlayReloadMontage();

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

	//后坐力
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Recoil")
	float PitchRecoil = 1.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Recoil")
	float YawRecoilLeft = -0.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Recoil")
	float YawRecoilRight = 0.5f;

	//武器状态
	UPROPERTY(BlueprintReadWrite, VisibleAnywhere, Category = "WeaponState")
	EWeaponState CurrentState = EWeaponState::Idle;

	UPROPERTY(BlueprintReadOnly, Category = "Hit")
	FHitResult HitResult;

	//开火timer
	FTimerHandle FireTimerHandle;

public:	
	virtual void Tick(float DeltaTime) override;

	//开火
	virtual void StartWeaponFire() override;
	virtual void StopWeaponFire() override;

	//换弹
	void WeaponReload();

	//一次开火
	void FireOneShot();

	//产生后坐力
	UFUNCTION(Category = "Weapon|Recoil")
	void AddRecoil();

	//播放武器开火特效
	UFUNCTION(Category = "Weapon|Effects")
	void PlayFireEffects();

	//生成命中特效
	UFUNCTION(BlueprintImplementableEvent, Category = "Weapon|Effects")
	void PlayImpactEffects(const FHitResult& Hit);

	//播放音效
	UFUNCTION(BlueprintImplementableEvent, Category = "Weapon|Effects")
	void PlayFireSound();

	//生成Nigara特效
	UFUNCTION(BlueprintImplementableEvent, Category = "Weapon|Effects")
	void PlayMuzzleFlash();

	//生成弹壳
	UFUNCTION(BlueprintImplementableEvent, Category = "Weapon|Effects")
	void SpawnCasing();

	//进行射线检测
	UFUNCTION(Category = "Weapon|Tracing")
	void FireTracing();

	//是否能够开火的判断，角色尝试开火时访问
	UFUNCTION(Category = "Weapon|Firing")
	bool CanFire();
};
