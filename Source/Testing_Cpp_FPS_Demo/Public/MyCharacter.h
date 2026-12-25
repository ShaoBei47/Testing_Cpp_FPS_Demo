#pragma once

#include "TimerManager.h"
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#if WITH_EDITOR
#include "Engine/GameViewportDelegates.h"
#endif
#include "MyCharacter.generated.h"

class AWeaponBase;
class SPauseMenu;
class USoundWave;
class USoundConcurrency;
class UPlayerEconomyComponent;
class UPlayerInteractionComponent;
class USpringArmComponent;
class USkeletalMeshComponent;
class UCameraComponent;
class UInputAction;
class UInputMappingContext;
class UUserWidget;
struct FInputActionValue;

DECLARE_MULTICAST_DELEGATE(FPlayerDeath);

//玩家状态枚举
UENUM(BlueprintType)
enum class ECharacterState : uint8
{
	Idle  UMETA(DisplayName = "idle"),
	Walk  UMETA(DisplayName = "walk"),
	Run   UMETA(DisplayName = "run"),
	Aim   UMETA(DisplayName = "aim")
};

UCLASS()
class TESTING_CPP_FPS_DEMO_API AMyCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	// 创建角色的手臂、相机，并初始化移动组件。
	AMyCharacter();

	// 每帧处理回正，更新视角、角色状态、速度和视场角。
	virtual void Tick(float DeltaTime) override;

	//后坐力应用
	// 第一发更新开火基准，每发都会累加俯仰和水平偏移。
	void ApplyRecoil(float PitchRecoil, float YawRecoil);
	AWeaponBase* GetCurrentWeapon() const { return CurrentWeapon; }
	UPlayerEconomyComponent* GetEconomy() const { return Economy; }
	FKey GetInteractionKey() const;
	const UCameraComponent* GetFirstPersonCamera() const { return Camera; }
	float GetMaxHealthUpgradeAmount() const;

	//武器射击时获取射击方向的接口
	void GetShotView(FVector& OutLocation, FVector& OutDirection);
	bool IsDead() const { return bIsDead; }

	// 实际扣血后通知蓝图，泛血、镜头抖动和音效由蓝图处理。
	UFUNCTION(BlueprintImplementableEvent, Category = "Health|Feedback")
	void OnPlayerHit(float ActualDamage);

	//播放换弹动画
	UFUNCTION(BlueprintImplementableEvent, Category = "Weapon|Reload")
	void PlayReloadMontage();

	//播放死亡动画
	UFUNCTION(BlueprintImplementableEvent, Category = "Health|Feedback")
	void PlayDeathEffect();

	//受伤
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, class AController* EventInstigator, AActor* DamageCauser) override;
	bool TryUpgradeMaxHealth();

	// 玩家生命首次归零时广播。
	FPlayerDeath OnPlayerDeath;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// 绑定移动、视角、瞄准、奔跑和开火输入。
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	// 视角回调
	// 将鼠标输入按当前灵敏度交给控制器。
	void Look(const FInputActionValue& Value);

	// 移动回调
	// 按控制器的水平朝向换算移动方向。
	void Move(const FInputActionValue& Value);

	// 松开移动输入时清掉移动轴值并退出奔跑。
	void MoveCompleted(const FInputActionValue& Value);

	void OpenPauseMenu();
	void ClosePauseMenu();
	void RemovePauseMenu();
#if WITH_EDITOR
	FOnGameViewportInputKey EditorShortcuts;
#endif
	TSharedPtr<SPauseMenu> PauseMenu;

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> PlayerMappings;

	// 生成并挂载初始武器。
	void SpawnWeapon();

	//开火回调
	// 检查角色状态，再让当前武器开火。
	void StartFire(const FInputActionValue& Value);

	// 停止当前武器开火。如果产生过后坐力，就等本帧鼠标生效后结算。
	void StopFire(const FInputActionValue& Value);

	//瞄准回调
	// 切换角色的瞄准开关。
	void ToggleAim(const FInputActionValue& Value);

	//奔跑回调
	// 切换角色的奔跑开关。
	void ToggleRun(const FInputActionValue& Value);

	//换弹回调
	void Reload();

	// 在默认和瞄准视场角之间平滑过渡。
	void UpdateCameraFOV(float DeltaTime);

	//更新灵敏度
	// 按角色状态返回对应的鼠标灵敏度。
	float UpdateMouseSensitivity(ECharacterState State);

	// 根据角色状态设置移动速度上限。
	void UpdateMoveSpeed();

	// 根据瞄准、奔跑和移动情况更新角色状态。
	void UpdatePlayerState();

	//回血
	void Heal();

	//死亡
	UFUNCTION(BlueprintCallable, Category = "Death")
	void Die();

	// 第一人称相机
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UCameraComponent> Camera;

	//FOV
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Camera|FOV")
	float DefaultFOV = 105.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Camera|FOV")
	float AimFOV = 90.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Camera|FOV")
	float AimInterpSpeed = 15.0f;

	//输入
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> LookAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> AimAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> RunAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> FireAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> ReloadAction;

	UPROPERTY()
	TObjectPtr<UInputAction> InteractAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Input|Look")
	float MouseSensitivity = 1.0f;

	//手臂
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Arm")
	TObjectPtr<USkeletalMeshComponent> ArmMesh;

	// 武器
	UPROPERTY(EditDefaultsOnly, Category = "Weapon")
	TSubclassOf<AWeaponBase> StartingWeaponClass;

	UPROPERTY(BlueprintReadOnly, Category = "Weapon")
	TObjectPtr<AWeaponBase> CurrentWeapon;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon|UI")
	TSubclassOf<UUserWidget> WeaponUIClass;

	UPROPERTY(EditDefaultsOnly, Category = "Health|UI")
	TSubclassOf<UUserWidget> BloodUIClass;

	// 生命周期由 C++ 管理，蓝图读取实例并处理泛血表现。
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Health|UI")
	TObjectPtr<UUserWidget> BloodUI;

	// 玩家状态变量
	UPROPERTY(BlueprintReadOnly, VisibleAnywhere, Category = "PlayerState")
	ECharacterState CurrentState = ECharacterState::Idle;

	UPROPERTY(BlueprintReadOnly, VisibleAnywhere, Category = "PlayerState")
	float MoveX = 0.f;

	UPROPERTY(BlueprintReadOnly, VisibleAnywhere, Category = "PlayerState")
	float MoveY = 0.f;

	UPROPERTY(EditDefaultsOnly, Category = "PlayerState")
	bool bIsDead = false;

	UPROPERTY(EditDefaultsOnly, Category = "PlayerState")
	bool bIsRunning = false;

	UPROPERTY(EditDefaultsOnly, Category = "PlayerState")
	bool bIsAiming = false;

	UPROPERTY(EditDefaultsOnly, Category = "PlayerState")
	bool bIsFiring = false;

	UPROPERTY(EditDefaultsOnly, Category = "PlayerState")
	bool bPendingFire = false;

	//血量
	UPROPERTY(EditDefaultsOnly, Category = "Health")
	float MaxHealth = 100.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Health")
	float CurrentHealth = MaxHealth;

	//回血延迟
	UPROPERTY(BlueprintReadOnly, Category = "Health")
	float HealDelay = 5.0f;

	//回血速率
	UPROPERTY(BlueprintReadOnly, Category = "Health")
	float HealRate = 0.5f;

	//单次回血量
	UPROPERTY(BlueprintReadOnly, Category = "Health")
	float HealAmount = 25.f;

	//回血timer
	FTimerHandle HealTimerHandle;

private:
	UPROPERTY()
	TArray<TObjectPtr<USoundWave>> Grunts;

	UPROPERTY()
	TObjectPtr<USoundConcurrency> GruntConcurrency;

	UPROPERTY(VisibleAnywhere, Category = "Economy")
	TObjectPtr<UPlayerEconomyComponent> Economy;

	UPROPERTY(VisibleAnywhere, Category = "Interaction")
	TObjectPtr<UPlayerInteractionComponent> Interaction;

	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> WeaponUI;


	// 合成实际可见的视角，供记录基准、停火结算和画面更新共用。
	FRotator GetRecoilViewRotation(const FRotator& ControlRotation) const;


	// 停火后只算一次垂直回正量，同时保留停火时的水平朝向。
	void SettleRecoilRecovery();
	void StartHealTimer();

	// 本帧鼠标输入生效后处理待结算状态，或逐帧衰减垂直偏移。
	void UpdateRecoilRecovery(float DeltaTime);

	// 后坐力流程的四个阶段，每次只能处于其中一个。
	enum class ERecoilState : uint8
	{
		Idle,              // 没有待处理的偏移或基准；下次第一发重新记录。
		Accumulating,      // 这次已经打出第一发；后续各发只叠加偏移。
		PendingSettlement, // 已停火；等本帧鼠标转动生效后再算一次回正量。
		Recovering         // 已算好回正量；每帧减少垂直偏移，完成后清掉基准。
	};

	UPROPERTY(EditDefaultsOnly, Category = "Camera|Recoil", meta = (ClampMin = "0.1"))
	float RecoilRecoverySpeed = 12.0f;

	static constexpr double RecoilRecoveryTolerance = 0.01;
	FVector2D RecoilOffset = FVector2D::ZeroVector;
	TOptional<double> RecoilStartPitch;
	ERecoilState RecoilState = ERecoilState::Idle;
};
