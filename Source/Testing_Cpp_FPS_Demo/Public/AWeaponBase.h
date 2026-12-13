#pragma once

#include "CoreMinimal.h"
#include "Engine/HitResult.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"
#include "AWeaponBase.generated.h"

class USkeletalMeshComponent;
class UStaticMeshComponent;
class UTexture2D;

//声明一个动态多播委托，用于通知武器弹药数量变化
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FWeaponAmmoChanged);

//武器状态枚举
UENUM(BlueprintType)
enum class EWeaponState : uint8
{
	Idle  UMETA(DisplayName = "idle"),
	Fire  UMETA (DisplayName = "fire"),
	Reload  UMETA(DisplayName = "reload")
};

UCLASS()
class TESTING_CPP_FPS_DEMO_API AWeaponBase : public AActor
{
	GENERATED_BODY()
	
public:	
	AWeaponBase();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|UI")
	TObjectPtr<UTexture2D> WeaponIconTexture;

protected:
	virtual void BeginPlay() override;

	UFUNCTION(BlueprintPure, Category = "Weapon")
	FVector GetAimSocketLocation(AActor* WeaponActor);

	//播放武蒙太奇动画
	UFUNCTION(BlueprintImplementableEvent, Category = "Weapon|Effects")
	void PlayFireMontage();

	UFUNCTION(BlueprintImplementableEvent, Category = "Weapon|Reload")
	void PlayReloadMontage();

	//更新换弹后子弹数量
	UFUNCTION(BlueprintCallable, Category = "Weapon|Reload")
	void ApplyReload();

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

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ammo", meta = (ClampMin = "0"))
	int32 MaxReserveAmmo = 300;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ammo")
	int CurrentAmmo = MagSize;

	//射速
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FireRate")
	float FireRate = 0.1f;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon|Damage", meta = (ClampMin = "0.0"))
	float ShotDamage = 20.0f;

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

	//返回当前弹药数量
	int GetCurrentAmmo() const { return CurrentAmmo; };

	int32 GetSupplyAmount(int32 PackSize) const;
	// 由经济组件在扣款后统一通知 HUD。
	bool AddReserveAmmo(int32 Amount);

	//开火
	void StartWeaponFire();
	void StopWeaponFire();

	//换弹
	void WeaponReload();

	//一次开火
	void FireOneShot();

	//返回武器状态，供其他类访问
	EWeaponState GetCurrentWeaponState() const { return CurrentState; }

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

	UPROPERTY(BlueprintAssignable, Category = "Weapon|Ammo")
	FWeaponAmmoChanged OnAmmoChanged;
};
