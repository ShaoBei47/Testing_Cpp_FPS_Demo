#include "ZombieRoundManager.h"

#include "AWeaponBase.h"
#include "PlayerEconomyComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/TargetPoint.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "MyCharacter.h"
#include "NavigationSystem.h"
#include "ZombieCharacter.h"

DEFINE_LOG_CATEGORY_STATIC(LogZombieRounds, Log, All);

namespace
{
	constexpr float StartupTimeout = 15.0f;
	constexpr float BlockedSpawnTimeout = 15.0f;
	constexpr float SpawnRetryInterval = 1.0f;
	constexpr int32 MaxUnexpectedRemovals = 3;
	constexpr float CorpseLifetime = 12.0f;
}

void AZombieRoundManager::BeginPlay()
{
	Super::BeginPlay();
	if (!HasAuthority())
	{
		return;
	}
	if (!HasValidConfiguration())
	{
		StopWithError(TEXT("Invalid round settings, zombie class or spawn points"));
		return;
	}
	PlayerWaitStartedAt = GetWorld()->GetTimeSeconds();
	ScheduleUpdate(0.0f);
}

void AZombieRoundManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(UpdateTimer);
	if (AMyCharacter* Character = Player.Get())
	{
		Character->OnPlayerDeath.RemoveAll(this);
	}
	for (const TWeakObjectPtr<AZombieCharacter>& Entry : LiveZombies)
	{
		if (AZombieCharacter* Zombie = Entry.Get())
		{
			Zombie->OnZombieDeath.RemoveAll(this);
			Zombie->OnDestroyed.RemoveDynamic(this, &AZombieRoundManager::HandleZombieDestroyed);
		}
	}
	LiveZombies.Reset();
	Super::EndPlay(EndPlayReason);
}

bool AZombieRoundManager::HasValidConfiguration() const
{
	if (!ZombieClass || ZombieClass->HasAnyClassFlags(CLASS_Abstract) || SpawnPoints.IsEmpty() || Rounds.IsEmpty()
		|| !FMath::IsFinite(FirstPreparationTime) || FirstPreparationTime < 0.0f
		|| !FMath::IsFinite(BetweenRoundsPreparationTime) || BetweenRoundsPreparationTime < 0.0f)
	{
		return false;
	}
	for (const ATargetPoint* Point : SpawnPoints)
	{
		if (!IsValid(Point))
		{
			return false;
		}
	}
	for (const FZombieRoundConfig& Round : Rounds)
	{
		if (Round.ZombieCount < 1 || Round.MaxAlive < 1 || Round.MaxAlive > Round.ZombieCount
			|| !FMath::IsFinite(Round.SpawnInterval) || Round.SpawnInterval < 0.05f
			|| !FMath::IsFinite(Round.ZombieHealth) || Round.ZombieHealth < 1.0f || Round.MinimumAmmo < 0)
		{
			return false;
		}
	}
	return true;
}

void AZombieRoundManager::UpdateRound()
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (RoundState == EZombieRoundState::WaitingForPlayer)
	{
		AMyCharacter* Character = Cast<AMyCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
		if (IsValid(Character) && IsValid(Character->GetCurrentWeapon()))
		{
			Player = Character;
			Character->OnPlayerDeath.AddUObject(this, &AZombieRoundManager::HandlePlayerDeath);
			if (Character->IsDead())
			{
				HandlePlayerDeath();
				return;
			}
			Character->GetEconomy()->InitializeMatch();
			StartNextRound();
		}
		else if (Now - PlayerWaitStartedAt >= StartupTimeout)
		{
			StopWithError(TEXT("Local player or starting weapon unavailable"));
		}
		else
		{
			ScheduleUpdate(0.25f);
		}
		return;
	}

	if (RoundState != EZombieRoundState::Preparing && RoundState != EZombieRoundState::Spawning
		&& RoundState != EZombieRoundState::Clearing)
	{
		return;
	}
	if (!Player.IsValid() || Player->IsDead())
	{
		HandlePlayerDeath();
		return;
	}

	const FZombieRoundConfig& Round = Rounds[RoundNumber - 1];
	if (RoundState == EZombieRoundState::Preparing)
	{
		AWeaponBase* Weapon = Player->GetCurrentWeapon();
		if (!IsValid(Weapon))
		{
			StopWithError(TEXT("Round started without an equipped weapon"));
			return;
		}
		SetRoundState(EZombieRoundState::Spawning);
		Weapon->EnsureAmmoAtLeast(Round.MinimumAmmo);
		if (RoundState == EZombieRoundState::Lost)
		{
			return;
		}
	}

	if (PendingCount == 0)
	{
		if (!LiveZombies.IsEmpty())
		{
			SetRoundState(EZombieRoundState::Clearing);
		}
		else if (RoundNumber < Rounds.Num())
		{
			StartNextRound();
		}
		else
		{
			SetRoundState(EZombieRoundState::Won);
		}
		return;
	}

	SetRoundState(EZombieRoundState::Spawning);
	if (LiveZombies.Num() >= Round.MaxAlive)
	{
		return; // 死亡或意外移除会重新唤醒刷新。
	}
	if (Now < NextSpawnAt)
	{
		ScheduleUpdate(NextSpawnAt - Now);
		return;
	}
	if (TrySpawnZombie(Round.ZombieHealth))
	{
		SpawnBlockedSince.Reset();
		NextSpawnAt = Now + Round.SpawnInterval;
		if (RoundState == EZombieRoundState::Spawning)
		{
			ScheduleUpdate(PendingCount == 0 ? 0.0f : Round.SpawnInterval);
		}
		return;
	}

	if (!SpawnBlockedSince.IsSet())
	{
		SpawnBlockedSince = Now;
		UE_LOG(LogZombieRounds, Warning, TEXT("Round %d: no usable spawn point; %d candidates checked"),
			RoundNumber, SpawnPoints.Num());
	}
	if (Now - SpawnBlockedSince.GetValue() >= BlockedSpawnTimeout)
	{
		StopWithError(TEXT("All spawn points remained blocked or off navigation"));
		return;
	}
	ScheduleUpdate(SpawnRetryInterval);
}

void AZombieRoundManager::StartNextRound()
{
	++RoundNumber;
	PendingCount = Rounds[RoundNumber - 1].ZombieCount;
	KillCount = 0;
	UnexpectedRemovals = 0;
	SpawnBlockedSince.Reset();
	NextSpawnAt = 0.0;
	SetRoundState(EZombieRoundState::Preparing);
	ScheduleUpdate(RoundNumber == 1 ? FirstPreparationTime : BetweenRoundsPreparationTime);
}

bool AZombieRoundManager::TrySpawnZombie(float Health)
{
	UNavigationSystemV1* Navigation = UNavigationSystemV1::GetCurrent(GetWorld());
	if (!Navigation)
	{
		return false;
	}
	const AZombieCharacter* DefaultZombie = ZombieClass->GetDefaultObject<AZombieCharacter>();
	const UCapsuleComponent* Capsule = DefaultZombie->GetCapsuleComponent();
	const float HalfHeight = Capsule->GetScaledCapsuleHalfHeight();
	const float Radius = Capsule->GetScaledCapsuleRadius();
	for (int32 Offset = 0; Offset < SpawnPoints.Num(); ++Offset)
	{
		const int32 Index = (NextSpawnPoint + Offset) % SpawnPoints.Num();
		const ATargetPoint* Point = SpawnPoints[Index];
		if (!IsValid(Point))
		{
			continue;
		}
		const FTransform Transform = Point->GetActorTransform();
		const FVector Feet = Transform.GetLocation() - FVector(0, 0, HalfHeight);
		FNavLocation NavLocation;
		if (!Navigation->ProjectPointToNavigation(Feet, NavLocation, FVector(Radius, Radius, HalfHeight),
			&DefaultZombie->GetNavAgentPropertiesRef()))
		{
			continue;
		}
		AZombieCharacter* Zombie = GetWorld()->SpawnActorDeferred<AZombieCharacter>(ZombieClass, Transform,
			nullptr, nullptr, ESpawnActorCollisionHandlingMethod::DontSpawnIfColliding);
		if (!Zombie)
		{
			continue;
		}

		// 在 BeginPlay 和蓝图事件前登记，出生期间的死亡或销毁也走同一套记账。
		Zombie->SetSpawnHealth(Health);
		Zombie->OnZombieDeath.AddUObject(this, &AZombieRoundManager::HandleZombieDeath);
		Zombie->OnDestroyed.AddDynamic(this, &AZombieRoundManager::HandleZombieDestroyed);
		LiveZombies.Add(Zombie);
		--PendingCount;
		NextSpawnPoint = (Index + 1) % SpawnPoints.Num();
		Zombie->FinishSpawning(Transform);
		UE_LOG(LogZombieRounds, Display, TEXT("Round %d spawn at %s: pending=%d alive=%d kills=%d"),
			RoundNumber, *Point->GetActorNameOrLabel(), PendingCount, LiveZombies.Num(), KillCount);
		return true;
	}
	return false;
}

void AZombieRoundManager::ScheduleUpdate(float Delay)
{
	GetWorldTimerManager().SetTimer(UpdateTimer, this, &AZombieRoundManager::UpdateRound,
		FMath::Max(Delay, 0.01f), false);
}

void AZombieRoundManager::SetRoundState(EZombieRoundState NewState)
{
	if (RoundState != NewState)
	{
		RoundState = NewState;
		UE_LOG(LogZombieRounds, Display, TEXT("Round %d %s: pending=%d alive=%d kills=%d"), RoundNumber,
			*UEnum::GetValueAsString(RoundState), PendingCount, LiveZombies.Num(), KillCount);
	}
}

void AZombieRoundManager::StopWithError(const TCHAR* Reason)
{
	GetWorldTimerManager().ClearTimer(UpdateTimer);
	SetRoundState(EZombieRoundState::Error);
	UE_LOG(LogZombieRounds, Error, TEXT("Round %d stopped: %s"), RoundNumber, Reason);
}

void AZombieRoundManager::HandlePlayerDeath()
{
	if (RoundState != EZombieRoundState::Won && RoundState != EZombieRoundState::Error)
	{
		GetWorldTimerManager().ClearTimer(UpdateTimer);
		SetRoundState(EZombieRoundState::Lost);
	}
}

void AZombieRoundManager::HandleZombieDeath(AZombieCharacter& Zombie)
{
	if (LiveZombies.Remove(&Zombie) == 0)
	{
		return;
	}
	++KillCount;
	Zombie.OnDestroyed.RemoveDynamic(this, &AZombieRoundManager::HandleZombieDestroyed);
	if (!Zombie.IsActorBeingDestroyed())
	{
		Zombie.SetLifeSpan(CorpseLifetime);
	}
	if (RoundState == EZombieRoundState::Spawning || RoundState == EZombieRoundState::Clearing)
	{
		ScheduleUpdate(0.0f);
		if (Player.IsValid() && Zombie.GetKiller() == Player.Get())
		{
			Player->GetEconomy()->RewardKill();
		}
	}
}

void AZombieRoundManager::HandleZombieDestroyed(AActor* Actor)
{
	AZombieCharacter* Zombie = CastChecked<AZombieCharacter>(Actor);
	if (GetWorld()->bIsTearingDown)
	{
		return;
	}
	if (Zombie->IsDead())
	{
		HandleZombieDeath(*Zombie);
		return;
	}
	if (LiveZombies.Remove(Zombie) == 0)
	{
		return;
	}
	++PendingCount;
	if (RoundState == EZombieRoundState::Spawning || RoundState == EZombieRoundState::Clearing)
	{
		++UnexpectedRemovals;
		UE_LOG(LogZombieRounds, Warning, TEXT("Round %d: live zombie %s removed (%d)"),
			RoundNumber, *GetNameSafe(Zombie), UnexpectedRemovals);
		if (UnexpectedRemovals >= MaxUnexpectedRemovals)
		{
			StopWithError(TEXT("Too many live zombies were destroyed without a death event"));
			return;
		}
		ScheduleUpdate(0.0f);
	}
}
