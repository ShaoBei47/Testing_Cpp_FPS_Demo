#pragma once

#include "CoreMinimal.h"
#include "Conditions/StateTreeAIConditionBase.h"
#include "Tasks/StateTreeAITask.h"
#include "Tasks/StateTreeMoveToTask.h"
#include "ZombieStateTreeTasks.generated.h"

USTRUCT()
struct FZombieStatelessTaskData
{
	GENERATED_BODY()
};

USTRUCT(meta = (DisplayName = "Window Has Boards", Category = "Zombie"))
struct FZombieWindowHasBoardsCondition : public FStateTreeAIConditionBase
{
	GENERATED_BODY()

	virtual const UStruct* GetInstanceDataType() const override { return FZombieStatelessTaskData::StaticStruct(); }
	virtual bool TestCondition(FStateTreeExecutionContext& Context) const override;
};

// 逐块拆板，最后一次挥击结束后完成。
USTRUCT(meta = (DisplayName = "Break Window Boards", Category = "Zombie"))
struct FZombieBreakBoardsTask : public FStateTreeAIActionTaskBase
{
	GENERATED_BODY()

	virtual const UStruct* GetInstanceDataType() const override { return FZombieStatelessTaskData::StaticStruct(); }
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
};

USTRUCT(meta = (DisplayName = "Find Window", Category = "Zombie"))
struct FZombieFindWindowTask : public FStateTreeAITaskBase
{
	GENERATED_BODY()

	virtual const UStruct* GetInstanceDataType() const override { return FZombieStatelessTaskData::StaticStruct(); }
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
};

USTRUCT(meta = (DisplayName = "Approach Window", Category = "Zombie"))
struct FZombieApproachWindowTask : public FStateTreeMoveToTask
{
	GENERATED_BODY()

	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
};

USTRUCT(meta = (DisplayName = "Check Window", Category = "Zombie"))
struct FZombieCheckWindowTask : public FStateTreeAITaskBase
{
	GENERATED_BODY()

	virtual const UStruct* GetInstanceDataType() const override { return FZombieStatelessTaskData::StaticStruct(); }
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, float DeltaTime) const override;
};

USTRUCT(meta = (DisplayName = "Retry Window Search", Category = "Zombie"))
struct FZombieRetryWindowTask : public FStateTreeAITaskBase
{
	GENERATED_BODY()

	virtual const UStruct* GetInstanceDataType() const override { return FZombieStatelessTaskData::StaticStruct(); }
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
};

USTRUCT()
struct FZombieWaitWindowData
{
	GENERATED_BODY()

	float Elapsed = 0.0f;
};

// 等待后清空排除记录，允许重新选窗。
USTRUCT(meta = (DisplayName = "Wait for Window", Category = "Zombie"))
struct FZombieWaitWindowTask : public FStateTreeAITaskBase
{
	GENERATED_BODY()

	using FInstanceDataType = FZombieWaitWindowData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, float DeltaTime) const override;
};

// 推进翻窗动作，退出任务时释放窗口。
USTRUCT(meta = (DisplayName = "Vault Window", Category = "Zombie"))
struct FZombieVaultWindowTask : public FStateTreeAIActionTaskBase
{
	GENERATED_BODY()

	virtual const UStruct* GetInstanceDataType() const override { return FZombieStatelessTaskData::StaticStruct(); }
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
};

UENUM()
enum class EZombieTargetTest : uint8
{
	Visible UMETA(DisplayName = "Has Pursuit Target"),
	Lost UMETA(DisplayName = "No Pursuit Target"),
	SearchExpired,
	CanMelee,
	NeedsChase
};

USTRUCT(meta = (DisplayName = "Zombie Target Check", Category = "Zombie"))
struct FZombieTargetCondition : public FStateTreeAIConditionBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Condition")
	EZombieTargetTest Test = EZombieTargetTest::Visible;

	virtual const UStruct* GetInstanceDataType() const override { return FZombieStatelessTaskData::StaticStruct(); }
	virtual bool TestCondition(FStateTreeExecutionContext& Context) const override;
};

USTRUCT(meta = (DisplayName = "Zombie Move to Player", Category = "Zombie"))
struct FZombieMoveToPlayerTask : public FStateTreeMoveToTask
{
	GENERATED_BODY()

	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
};

USTRUCT(meta = (DisplayName = "Zombie Search Last Seen", Category = "Zombie"))
struct FZombieSearchTask : public FStateTreeAIActionTaskBase
{
	GENERATED_BODY()

	virtual const UStruct* GetInstanceDataType() const override { return FZombieStatelessTaskData::StaticStruct(); }
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
};

USTRUCT(meta = (DisplayName = "Zombie Idle", Category = "Zombie"))
struct FZombieIdleTask : public FStateTreeAITaskBase
{
	GENERATED_BODY()

	using FInstanceDataType = FZombieWaitWindowData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, float DeltaTime) const override;
};

USTRUCT(meta = (DisplayName = "Zombie Melee", Category = "Zombie"))
struct FZombieMeleeTask : public FStateTreeAIActionTaskBase
{
	GENERATED_BODY()

	virtual const UStruct* GetInstanceDataType() const override { return FZombieStatelessTaskData::StaticStruct(); }
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
};
