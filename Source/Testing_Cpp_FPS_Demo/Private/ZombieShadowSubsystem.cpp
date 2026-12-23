#include "ZombieShadowSubsystem.h"

#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "ZombieCharacter.h"

void UZombieShadowSubsystem::RegisterZombie(AZombieCharacter& Zombie)
{
	if (Zombies.IsEmpty())
	{
		Limit = Zombie.MaxShadowCastingZombies;
		GetWorld()->GetTimerManager().SetTimer(UpdateTimer, this, &UZombieShadowSubsystem::UpdateShadows,
			Zombie.ShadowCheckInterval, true);
	}

	Zombies.Add(&Zombie);
	const bool bInRange = Zombie.UpdateShadowRange(UGameplayStatics::GetPlayerPawn(this, 0));
	Zombie.SetDynamicShadowsEnabled(bInRange && ActiveCount < Limit);
	if (Zombie.bShadowsEnabled)
	{
		++ActiveCount;
	}
}

void UZombieShadowSubsystem::UnregisterZombie(AZombieCharacter& Zombie)
{
	if (Zombies.RemoveSingleSwap(&Zombie) && Zombie.bShadowsEnabled)
	{
		--ActiveCount;
	}
	if (Zombies.IsEmpty())
	{
		GetWorld()->GetTimerManager().ClearTimer(UpdateTimer);
	}
}

void UZombieShadowSubsystem::UpdateShadows()
{
	struct FCandidate
	{
		AZombieCharacter* Zombie;
		double Distance;
	};

	const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	TArray<FCandidate, TInlineAllocator<128>> Candidates;
	for (AZombieCharacter* Zombie : Zombies)
	{
		if (!Zombie->UpdateShadowRange(Player))
		{
			Zombie->SetDynamicShadowsEnabled(false);
			continue;
		}

		// 已有投影的丧尸保留一米优势，减少相邻丧尸反复交换名额。
		const double Distance = Player ? Zombie->GetDistanceTo(Player) : 0.0;
		Candidates.Add({Zombie, Distance - (Zombie->bShadowsEnabled ? 100.0 : 0.0)});
	}

	Candidates.Sort([](const FCandidate& A, const FCandidate& B)
	{
		if (A.Zombie->IsDead() != B.Zombie->IsDead())
		{
			return !A.Zombie->IsDead();
		}
		return A.Distance < B.Distance;
	});

	ActiveCount = FMath::Min(Limit, Candidates.Num());
	// 先释放旧名额，再打开新投影。
	for (int32 Index = Candidates.Num() - 1; Index >= 0; --Index)
	{
		Candidates[Index].Zombie->SetDynamicShadowsEnabled(Index < ActiveCount);
	}
}
