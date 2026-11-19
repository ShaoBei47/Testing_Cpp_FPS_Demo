#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "MyCharacter.generated.h"

class AWeaponBase;
class USpringArmComponent;
class USkeletalMeshComponent;
class UCameraComponent;
class UInputAction;
class UInputMappingContext;
struct FInputActionValue;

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
	AMyCharacter();

protected:
	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	void UpdatePlayerState();
	void UpdateMoveSpeed();
	void UpdateCameraFOV(float DeltaTime);
	void SpawnWeapon();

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

	//当前开火武器
	//目前没有使用的地方，未来若添加非继承WeaponBase的武器如场景机关等，在切换时设置该变量，调用它的StartWeaponFire接口
	UPROPERTY()
	TObjectPtr<AActor> CurrentFireTarget;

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

	// 移动回调
	void Move(const FInputActionValue& Value);
	void MoveCompleted(const FInputActionValue& Value);

	// 视角回调
	void Look(const FInputActionValue& Value);

	//瞄准回调
	void ToggleAim(const FInputActionValue& Value);

	//奔跑回调
	void ToggleRun(const FInputActionValue& Value);

	//开火回调
	void StartFire(const FInputActionValue& Value);
	void StopFire(const FInputActionValue& Value);

	//更新灵敏度
	float UpdateMouseSensitivity(ECharacterState State);

public:	
	virtual void Tick(float DeltaTime) override;

};
