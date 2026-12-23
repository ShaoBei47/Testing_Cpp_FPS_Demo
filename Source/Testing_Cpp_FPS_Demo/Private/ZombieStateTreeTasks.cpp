#include "ZombieStateTreeTasks.h"

#include "GameFramework/CharacterMovementComponent.h"
#include "MyCharacter.h"
#include "StateTree.h"
#include "StateTreeExecutionContext.h"
#include "ZombieAIController.h"
#include "ZombieCharacter.h"
#include "ZombieEntryWindow.h"

namespace
{
	AZombieAIController* GetZombieController(FStateTreeExecutionContext& Context)
	{
		return Context.GetContextDataByName(TEXT("AIController")).GetMutablePtr<AZombieAIController>();
	}
}

bool FZombieWindowHasBoardsCondition::TestCondition(FStateTreeExecutionContext& Context) const
{
	const AZombieAIController* Controller = GetZombieController(Context);
	const AZombieEntryWindow* Window = Controller ? Controller->GetSelectedWindow() : nullptr;
	return Window && Window->HasBoards();
}

EStateTreeRunStatus FZombieBreakBoardsTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	return Tick(Context, 0.0f);
}

EStateTreeRunStatus FZombieBreakBoardsTask::Tick(FStateTreeExecutionContext& Context, float DeltaTime) const
{
	const AZombieAIController* Controller = GetZombieController(Context);
	AZombieEntryWindow* Window = Controller ? Controller->GetSelectedWindow() : nullptr;
	AZombieCharacter* Zombie = Controller ? Controller->GetZombie() : nullptr;
	if (!Window || !Zombie || !Window->IsClaimedBy(Zombie) || !Zombie->BreakWindowBoard(*Window))
	{
		return EStateTreeRunStatus::Failed;
	}
	return Window->HasBoards() || Zombie->IsWindowBoardStrikeActive() ? EStateTreeRunStatus::Running : EStateTreeRunStatus::Succeeded;
}

void FZombieBreakBoardsTask::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	if (const AZombieAIController* Controller = GetZombieController(Context))
	{
		if (AZombieCharacter* Zombie = Controller->GetZombie())
		{
			Zombie->CancelWindowBoardStrike();
		}
	}
}

EStateTreeRunStatus FZombieFindWindowTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	AZombieAIController* Controller = GetZombieController(Context);
#if !UE_BUILD_SHIPPING
	// ST_Zombie 默认从选窗开始。室内压测僵尸出生时已入室，直接复用翻窗后的分支。
	const AZombieCharacter* Zombie = Controller ? Controller->GetZombie() : nullptr;
	if (Zombie && Zombie->bEnteredPlayableArea)
	{
		const int32 Index = Context.GetStateTree()->GetStates().IndexOfByPredicate(
			[](const FCompactStateTreeState& State) { return State.Name == TEXT("Inside"); });
		if (ensureMsgf(Index != INDEX_NONE, TEXT("Missing Inside state in ST_Zombie")))
		{
			Context.RequestTransition(FStateTreeStateHandle(Index));
			return EStateTreeRunStatus::Running;
		}
	}
#endif
	return Controller && Controller->SelectWindow() ? EStateTreeRunStatus::Succeeded : EStateTreeRunStatus::Failed;
}

EStateTreeRunStatus FZombieApproachWindowTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	AZombieAIController* Controller = GetZombieController(Context);
	const AZombieEntryWindow* Window = Controller ? Controller->GetSelectedWindow() : nullptr;
	if (!Window)
	{
		return EStateTreeRunStatus::Failed;
	}
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	Data.AIController = Controller;
	Data.Destination = Window->GetApproachPoint();
	Data.AcceptableRadius = Window->HasBoards() ? 3.0f : 15.0f;
	Data.bReachTestIncludesAgentRadius = false;
	Data.bReachTestIncludesGoalRadius = false;
	Data.bTrackMovingGoal = false;
	Data.bAllowPartialPath = false;
	return FStateTreeMoveToTask::EnterState(Context, Transition);
}

// 同窗落点暂满时留在窗外，避免把繁忙的窗口排除。
EStateTreeRunStatus FZombieCheckWindowTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	return Tick(Context, 0.0f);
}

EStateTreeRunStatus FZombieCheckWindowTask::Tick(FStateTreeExecutionContext& Context, float DeltaTime) const
{
	AZombieAIController* Controller = GetZombieController(Context);
	AZombieEntryWindow* Window = Controller ? Controller->GetSelectedWindow() : nullptr;
	AZombieCharacter* Zombie = Controller ? Controller->GetZombie() : nullptr;
	if (!Window || !Window->IsClaimedBy(Zombie))
	{
		return EStateTreeRunStatus::Failed;
	}
	return Window->HasBoards() || Zombie->CanLandInside(*Window) ? EStateTreeRunStatus::Succeeded : EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FZombieRetryWindowTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	if (AZombieAIController* Controller = GetZombieController(Context))
	{
		Controller->RejectSelectedWindow();
	}
	return EStateTreeRunStatus::Succeeded;
}

EStateTreeRunStatus FZombieWaitWindowTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	Context.GetInstanceData(*this).Elapsed = 0.0f;
	return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FZombieWaitWindowTask::Tick(FStateTreeExecutionContext& Context, float DeltaTime) const
{
	float& Elapsed = Context.GetInstanceData(*this).Elapsed;
	Elapsed += DeltaTime;
	if (Elapsed < 1.0f)
	{
		return EStateTreeRunStatus::Running;
	}
	if (AZombieAIController* Controller = GetZombieController(Context))
	{
		Controller->ResetWindowSearch();
	}
	return EStateTreeRunStatus::Succeeded;
}

EStateTreeRunStatus FZombieVaultWindowTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	AZombieAIController* Controller = GetZombieController(Context);
	AZombieCharacter* Zombie = Controller ? Controller->GetZombie() : nullptr;
	const AZombieEntryWindow* Window = Controller ? Controller->GetSelectedWindow() : nullptr;
	return Zombie && Window && Zombie->BeginWindowVault(*Window) ? EStateTreeRunStatus::Running : EStateTreeRunStatus::Failed;
}

EStateTreeRunStatus FZombieVaultWindowTask::Tick(FStateTreeExecutionContext& Context, float DeltaTime) const
{
	const AZombieAIController* Controller = GetZombieController(Context);
	AZombieCharacter* Zombie = Controller ? Controller->GetZombie() : nullptr;
	if (!Zombie || !Controller->GetSelectedWindow())
	{
		return EStateTreeRunStatus::Failed;
	}
	switch (Zombie->UpdateWindowVault(DeltaTime))
	{
	case EZombieVaultResult::Landed:
		return EStateTreeRunStatus::Succeeded;
	case EZombieVaultResult::Failed:
		return EStateTreeRunStatus::Failed;
	default:
		return EStateTreeRunStatus::Running;
	}
}

void FZombieVaultWindowTask::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	if (AZombieAIController* Controller = GetZombieController(Context))
	{
		if (AZombieCharacter* Zombie = Controller->GetZombie())
		{
			Zombie->CancelWindowVault();
		}
		Controller->ReleaseWindow();
	}
}

bool FZombieTargetCondition::TestCondition(FStateTreeExecutionContext& Context) const
{
	const AZombieAIController* Controller = GetZombieController(Context);
	if (!Controller)
	{
		return false;
	}
	const AMyCharacter* Target = Controller->GetPursuitTarget();
	const AZombieCharacter* Zombie = Controller->GetZombie();
	switch (Test)
	{
	case EZombieTargetTest::Visible:
		return Target != nullptr;
	case EZombieTargetTest::Lost:
		return Target == nullptr;
	case EZombieTargetTest::SearchExpired:
		return !Target && !Controller->ShouldContinueSearch();
	case EZombieTargetTest::CanMelee:
		return Target && Zombie && Zombie->CanMelee(*Target);
	case EZombieTargetTest::NeedsChase:
		return Target && Zombie && !Zombie->CanMelee(*Target);
	}
	return false;
}

EStateTreeRunStatus FZombieMoveToPlayerTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	AZombieAIController* Controller = GetZombieController(Context);
	AZombieCharacter* Zombie = Controller ? Controller->GetZombie() : nullptr;
	AMyCharacter* Target = Controller ? Controller->GetPursuitTarget() : nullptr;
	if (!Zombie || !Target)
	{
		return EStateTreeRunStatus::Failed;
	}
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	Data.AIController = Controller;
	Data.TargetActor = Target;
	Data.bTrackMovingGoal = true;
	Data.bAllowPartialPath = false;
	Data.bReachTestIncludesAgentRadius = false;
	Data.bReachTestIncludesGoalRadius = false;
	Data.AcceptableRadius = 90.0f;
	Zombie->SetChasing(true);
	UE_LOG(LogTemp, Display, TEXT("Zombie chase player: %s"), *GetNameSafe(Data.TargetActor));
	return FStateTreeMoveToTask::EnterState(Context, Transition);
}

void FZombieMoveToPlayerTask::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FStateTreeMoveToTask::ExitState(Context, Transition);
	if (const AZombieAIController* Controller = GetZombieController(Context))
	{
		if (AZombieCharacter* Zombie = Controller->GetZombie())
		{
			Zombie->SetChasing(false);
		}
	}
}

EStateTreeRunStatus FZombieSearchTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	if (AZombieAIController* Controller = GetZombieController(Context); Controller && Controller->ShouldContinueSearch())
	{
		const FVector Location = Controller->GetLastSeenLocation();
		Controller->MoveToLocation(Location, 35.0f, false, true, true, false, nullptr, false);
		UE_LOG(LogTemp, Display, TEXT("Zombie search last seen: %s"), *Location.ToString());
	}
	// Arriving keeps the search active until the tree sees the player or the grace period expires.
	return EStateTreeRunStatus::Running;
}

void FZombieSearchTask::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	if (AZombieAIController* Controller = GetZombieController(Context))
	{
		Controller->StopMovement();
	}
}

EStateTreeRunStatus FZombieIdleTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	if (AZombieAIController* Controller = GetZombieController(Context))
	{
		Controller->ClearLostTarget();
	}
	Context.GetInstanceData(*this).Elapsed = 0.0f;
	UE_LOG(LogTemp, Display, TEXT("Zombie indoor idle"));
	return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FZombieIdleTask::Tick(FStateTreeExecutionContext& Context, float DeltaTime) const
{
	AZombieAIController* Controller = GetZombieController(Context);
	float& Elapsed = Context.GetInstanceData(*this).Elapsed;
	Elapsed += DeltaTime;
	return Elapsed >= 0.25f && Controller && Controller->GetPursuitTarget() ? EStateTreeRunStatus::Succeeded : EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FZombieMeleeTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	if (AZombieAIController* Controller = GetZombieController(Context))
	{
		Controller->StopMovement();
		if (AZombieCharacter* Zombie = Controller->GetZombie())
		{
			Zombie->GetCharacterMovement()->StopMovementImmediately();
		}
	}
	return Tick(Context, 0.0f);
}

EStateTreeRunStatus FZombieMeleeTask::Tick(FStateTreeExecutionContext& Context, float DeltaTime) const
{
	AZombieAIController* Controller = GetZombieController(Context);
	AMyCharacter* Target = Controller ? Controller->GetPursuitTarget() : nullptr;
	if (Target)
	{
		if (AZombieCharacter* Zombie = Controller->GetZombie())
		{
			Zombie->TryMeleeAttack(*Target);
		}
	}
	return EStateTreeRunStatus::Running;
}

void FZombieMeleeTask::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	if (const AZombieAIController* Controller = GetZombieController(Context))
	{
		if (AZombieCharacter* Zombie = Controller->GetZombie())
		{
			Zombie->StopMeleeAnimation();
		}
	}
}
