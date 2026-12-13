#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "ZombieCharacter.generated.h"

class AZombieCharacter;
class AZombieEntryWindow;
class UAnimMontage;
class UAnimSequenceBase;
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
	UStateTree* GetZombieStateTree() const { return ZombieStateTree; }
	APawn* GetKiller() const { return Killer.Get(); }
	bool IsDead() const { return bIsDead; }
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

	UFUNCTION(BlueprintImplementableEvent, Category = "Zombie|Damage")
	void OnZombieDied();

	UFUNCTION(BlueprintImplementableEvent, Category = "Zombie|Damage")
	void OnZombieHit(float AppliedDamage, const FHitResult& Hit, bool bAllowHitMontage);

	UFUNCTION(BlueprintImplementableEvent, Category = "Zombie|Animation")
	void PlayMeleeAnimation();

private:
	void Die();
	TOptional<FVector> FindVaultLanding(const AZombieEntryWindow& Window) const;
	bool IsVaultLandingClear(const FVector& Center, const AActor* IgnoredActor = nullptr) const;
	void OnBoardStrikeMontageEnded(UAnimMontage* Montage, bool bInterrupted);
	void OnVaultMontageEnded(UAnimMontage* Montage, bool bInterrupted);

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
