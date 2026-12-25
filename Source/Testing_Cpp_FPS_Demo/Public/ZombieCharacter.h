#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "ZombieCharacter.generated.h"

class AZombieCharacter;
class AZombieEntryWindow;
class UAnimMontage;
class UAnimSequenceBase;
class USkinnedMeshComponent;
class UStateTree;
struct FDamageEvent;

DECLARE_MULTICAST_DELEGATE_OneParam(FZombieDeath, AZombieCharacter&);

enum class EZombieVaultResult : uint8
{
	Running,
	Landed,
	Failed
};

UCLASS()
class TESTING_CPP_FPS_DEMO_API AZombieCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AZombieCharacter();

	bool BeginWindowVault(const AZombieEntryWindow& Window);
	bool BreakWindowBoard(AZombieEntryWindow& Window);
	void CancelWindowBoardStrike();
	void CancelWindowVault();
	bool CanLandInside(const AZombieEntryWindow& Window) const;
	bool CanMelee(const APawn& Target) const;
	// 由拆板动画通知调用，校验来源蒙太奇并结算本次挥击。
	UFUNCTION(BlueprintCallable, Category = "Zombie|Vault")
	void CommitWindowBoardStrike(const UAnimSequenceBase* Animation);
	APawn* GetKiller() const { return Killer.Get(); }
	UStateTree* GetZombieStateTree() const { return ZombieStateTree; }
	bool IsDead() const { return bIsDead; }
	bool IsVaulting() const { return bVaulting; }
	bool IsVaultLandingReserved(const FVector& Center, double Radius) const;
	bool IsWindowBoardStrikeActive() const { return BoardStrikeWindow.IsValid(); }
	void SetChasing(bool bChasing);
	// 在生成完成前设置本回合生命上限。
	void SetSpawnHealth(float Health);
	UFUNCTION(BlueprintImplementableEvent, Category = "Zombie|Animation")
	void StopMeleeAnimation();
	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;
	void TryMeleeAttack(APawn& Target);
	EZombieVaultResult UpdateWindowVault(float DeltaTime);
	// 死亡蓝图事件调用后广播，供回合记账。
	FZombieDeath OnZombieDeath;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Zombie")
	bool bEnteredPlayableArea = false;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION(BlueprintImplementableEvent, Category = "Zombie|Damage")
	void OnZombieDied();

	UFUNCTION(BlueprintImplementableEvent, Category = "Zombie|Damage")
	void OnZombieHit(float AppliedDamage, const FHitResult& Hit, bool bAllowHitMontage);

	UFUNCTION(BlueprintImplementableEvent, Category = "Zombie|Animation")
	void PlayMeleeAnimation();

private:
	friend class UZombieShadowSubsystem;

	void Die();
	TOptional<FVector> FindVaultLanding(const AZombieEntryWindow& Window) const;
	bool IsVaultLandingClear(const FVector& Center) const;
	void OnBoardStrikeMontageEnded(UAnimMontage* Montage, bool bInterrupted);
	void OnVaultMontageEnded(UAnimMontage* Montage, bool bInterrupted);
	void SetDynamicShadowsEnabled(bool bEnabled);
	void UpdateAnimationRate(USkinnedMeshComponent* MeshComponent, float DeltaTime, bool bNeedsValidRootMotion);
	bool UpdateShadowRange(const APawn* Player);

	UPROPERTY(EditDefaultsOnly, Category = "Zombie|Vault")
	TObjectPtr<UAnimMontage> BoardStrikeMontage;

	UPROPERTY(EditDefaultsOnly, Category = "Zombie|Vault")
	TObjectPtr<UAnimMontage> WindowVaultMontage;

	UPROPERTY(EditDefaultsOnly, Category = "Zombie|AI")
	TObjectPtr<UStateTree> ZombieStateTree;

	UPROPERTY(EditDefaultsOnly, Category = "Zombie|Damage", meta = (ClampMin = "1.0"))
	float MaxHealth = 100.0f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Zombie|Damage", meta = (AllowPrivateAccess = "true"))
	float CurrentHealth = 0.0f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Zombie|Damage", meta = (AllowPrivateAccess = "true"))
	bool bIsDead = false;

	TWeakObjectPtr<APawn> Killer;

	UPROPERTY(EditDefaultsOnly, Category = "Zombie|Movement", meta = (ClampMin = "0.0"))
	float ChaseSpeed = 350.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Zombie|Melee", meta = (ClampMin = "0.0"))
	float MeleeRange = 120.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Zombie|Melee", meta = (ClampMin = "0.05"))
	float MeleeCooldown = 1.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Zombie|Melee", meta = (ClampMin = "0.0"))
	float MeleeDamage = 10.0f;

	/** 超过此距离时关闭身体部件的动态投影。 */
	UPROPERTY(EditDefaultsOnly, Category = "Zombie|Dynamic Shadows", meta = (ClampMin = "0.0", Units = "cm"))
	float ShadowDisableDistance = 1200.0f;

	/** 回到此距离以内时恢复投影。建议小于关闭距离，运行时最多取关闭距离。 */
	UPROPERTY(EditDefaultsOnly, Category = "Zombie|Dynamic Shadows", meta = (ClampMin = "0.0", Units = "cm"))
	float ShadowRestoreDistance = 1000.0f;

	/** 同一世界共享的投影数量上限。0 关闭全部丧尸投影。与检查间隔均由首只注册的丧尸提供。 */
	UPROPERTY(EditDefaultsOnly, Category = "Zombie|Dynamic Shadows", meta = (ClampMin = "0"))
	int32 MaxShadowCastingZombies = 16;

	/** 同一世界统一检查玩家与丧尸之间距离的时间间隔。 */
	UPROPERTY(EditDefaultsOnly, Category = "Zombie|Dynamic Shadows", meta = (ClampMin = "0.01", Units = "s"))
	float ShadowCheckInterval = 0.2f;

	TArray<TWeakObjectPtr<USkeletalMeshComponent>> ShadowMeshes;
	bool bInShadowRange = true;
	bool bShadowsEnabled = true;
	FVector VaultStart = FVector::ZeroVector;
	FVector VaultLanding = FVector::ZeroVector;
	FVector VaultLandingOffset = FVector::ZeroVector;
	FVector VaultMeshOffset = FVector::ZeroVector;
	float VaultDuration = 0.0f;
	float VaultElapsed = 0.0f;
	float VaultLift = 0.0f;
	double VaultRootDistance = 0.0;
	TWeakObjectPtr<AZombieEntryWindow> BoardStrikeWindow;
	bool bBoardStrikeImpactPending = false;
	float NextMeleeAt = 0.0f;
	TOptional<float> WalkSpeedBeforeChase;
	bool bVaulting = false;
	bool bVaultInterrupted = false;
};
