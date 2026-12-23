#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"
#include "ZombieRoundManager.generated.h"

class AMyCharacter;
class ATargetPoint;
class AZombieCharacter;

USTRUCT(BlueprintType)
struct FZombieRoundConfig
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Round", meta = (DisplayName = "本回合僵尸总数", ClampMin = "1"))
	int32 ZombieCount = 1;

	UPROPERTY(EditAnywhere, Category = "Round", meta = (DisplayName = "在场上限", ClampMin = "1",
		ToolTip = "本回合同时存活的僵尸上限，不能超过本回合僵尸总数。"))
	int32 MaxAlive = 1;

	UPROPERTY(EditAnywhere, Category = "Round", meta = (DisplayName = "刷新间隔（秒）", ClampMin = "0.05"))
	float SpawnInterval = 1.0f;

	UPROPERTY(EditAnywhere, Category = "Round", meta = (ClampMin = "1.0"))
	float ZombieHealth = 100.0f;
};

UENUM(BlueprintType)
enum class EZombieRoundState : uint8
{
	WaitingForPlayer,
	Preparing,
	Spawning,
	Clearing,
	Won,
	Lost,
	Error
};

UCLASS()
class TESTING_CPP_FPS_DEMO_API AZombieRoundManager : public AActor
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Rounds")
	int32 GetAliveCount() const { return LiveZombies.Num(); }

	bool IsPreparing() const { return RoundState == EZombieRoundState::Preparing; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
#if !UE_BUILD_SHIPPING
	friend struct FZombieStressTest;
	TSharedPtr<struct FZombieStressTest> StressTest;
#endif

	bool HasValidConfiguration() const;
	// 推进回合状态并调度下一次刷新。
	void UpdateRound();
	void StartNextRound();
	// 轮转查找可用点并生成一只僵尸。
	bool TrySpawnZombie(float Health);
	void ScheduleUpdate(float Delay);
	void SetRoundState(EZombieRoundState NewState);
	void StopWithError(const TCHAR* Reason);

	// 玩家死亡时停止回合调度。
	void HandlePlayerDeath();
	// 记录击杀并释放在场名额。
	void HandleZombieDeath(AZombieCharacter& Zombie);
	// 返还意外销毁的存活僵尸名额。
	UFUNCTION()
	void HandleZombieDestroyed(AActor* Actor);

	UPROPERTY(EditInstanceOnly, Category = "Rounds")
	TSubclassOf<AZombieCharacter> ZombieClass;

	UPROPERTY(EditInstanceOnly, Category = "Rounds")
	TArray<TObjectPtr<ATargetPoint>> SpawnPoints;

	UPROPERTY(EditInstanceOnly, Category = "Rounds", meta = (DisplayName = "回合配置",
		ToolTip = "数组长度决定总回合数，按条目顺序开始回合。",
		TitleProperty = "{ZombieCount} 只 / 上限 {MaxAlive} / {SpawnInterval} 秒"))
	TArray<FZombieRoundConfig> Rounds;

	UPROPERTY(EditInstanceOnly, Category = "Rounds", meta = (ClampMin = "0.0"))
	float FirstPreparationTime = 8.0f;

	UPROPERTY(EditInstanceOnly, Category = "Rounds", meta = (ClampMin = "0.0"))
	float BetweenRoundsPreparationTime = 10.0f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Rounds", meta = (AllowPrivateAccess = "true"))
	EZombieRoundState RoundState = EZombieRoundState::WaitingForPlayer;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Rounds", meta = (AllowPrivateAccess = "true"))
	int32 RoundNumber = 0;

	// 本回合剩余的待刷新数量。
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Rounds", meta = (AllowPrivateAccess = "true"))
	int32 PendingCount = 0;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Rounds", meta = (AllowPrivateAccess = "true"))
	int32 KillCount = 0;

	// 本回合已登记的存活僵尸。
	TSet<TWeakObjectPtr<AZombieCharacter>> LiveZombies;
	TWeakObjectPtr<AMyCharacter> Player;
	// 准备、刷新和重试共用的计时器。
	FTimerHandle UpdateTimer;
	int32 NextSpawnPoint = 0;
	int32 UnexpectedRemovals = 0;
	double PlayerWaitStartedAt = 0.0;
	double NextSpawnAt = 0.0;
	// 连续找不到可用刷怪点的起始时间。
	TOptional<double> SpawnBlockedSince;
};
