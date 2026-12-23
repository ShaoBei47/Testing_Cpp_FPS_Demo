#include "ZombieRoundManager.h"

#if !UE_BUILD_SHIPPING

#include "Algo/AllOf.h"
#include "CanvasItem.h"
#include "Components/CapsuleComponent.h"
#include "Debug/DebugDrawService.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/TargetPoint.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "MyCharacter.h"
#include "NavigationSystem.h"
#include "ZombieCharacter.h"

namespace
{
	constexpr TCHAR SpawnUsage[] = TEXT("Zombie.Spawn <count> [Outside|Inside] [perFrame]");

	bool ParseCount(const FString& Text, int32& Value)
	{
		if (Text.IsEmpty() || Text.Len() > 9 || !Algo::AllOf(Text, [](TCHAR C) { return FChar::IsDigit(C); }))
		{
			return false;
		}
		Value = FCString::Atoi(*Text);
		return Value > 0;
	}
}

// 只在首次有效的生成命令后创建，生命周期跟随当前地图的回合管理器。
struct FZombieStressTest : TSharedFromThis<FZombieStressTest>
{
	struct FBatch
	{
		int32 Requested = 0;
		bool bInside = false;
		int32 PerFrame = 0;
		int32 Spawned = 0;

		bool Parse(const TArray<FString>& Args)
		{
			if (Args.IsEmpty() || Args.Num() > 3 || !ParseCount(Args[0], Requested))
			{
				return false;
			}
			if (Args.Num() >= 2)
			{
				bInside = Args[1].Equals(TEXT("Inside"), ESearchCase::IgnoreCase);
				if (!bInside && !Args[1].Equals(TEXT("Outside"), ESearchCase::IgnoreCase))
				{
					return false;
				}
			}
			return Args.Num() < 3 || ParseCount(Args[2], PerFrame);
		}
	};

	AZombieRoundManager& Manager;
	TArray<TWeakObjectPtr<AZombieCharacter>> Zombies;
	TArray<FBatch> Queue;
	int32 NextPoint = 0;
	FTimerHandle BatchTimer;
	FDelegateHandle DrawHandle;
	bool bShowHUD = true;

	explicit FZombieStressTest(AZombieRoundManager& InManager) : Manager(InManager) {}

	~FZombieStressTest()
	{
		UDebugDrawService::Unregister(DrawHandle);
	}

	static void Execute(const TArray<FString>& Args, UWorld* World, FOutputDevice& Out, FName Command)
	{
		AZombieRoundManager* Rounds = nullptr;
		if (World && World->IsGameWorld())
		{
			Rounds = Cast<AZombieRoundManager>(UGameplayStatics::GetActorOfClass(World, AZombieRoundManager::StaticClass()));
		}
		AMyCharacter* Player = Rounds ? Rounds->Player.Get() : nullptr;
		if (!Player || Player->IsDead() || !Rounds->HasAuthority())
		{
			Out.Log(TEXT("Start a Service Depot game and wait for a live player."));
			return;
		}

		TSharedPtr<FZombieStressTest>& Test = Rounds->StressTest;
		if (Command == TEXT("Spawn"))
		{
			FBatch Batch;
			if (!Batch.Parse(Args))
			{
				Out.Log(SpawnUsage);
				return;
			}
			if (!Test)
			{
				Test = MakeShared<FZombieStressTest>(*Rounds);
				Rounds->GetWorldTimerManager().ClearTimer(Rounds->UpdateTimer);
				Player->SetCanBeDamaged(false);
				Test->DrawHandle = UDebugDrawService::Register(TEXT("Game"),
					FDebugDrawDelegate::CreateSP(Test.ToSharedRef(), &FZombieStressTest::Draw));
			}
			Test->Zombies.RemoveAllSwap([](const auto& Entry) { return !Entry.IsValid(); });
			if (Batch.PerFrame == 0)
			{
				Test->SpawnBatch(Batch, Out);
			}
			else
			{
				Test->Queue.Add(Batch);
				if (Test->Queue.Num() == 1)
				{
					Test->ScheduleBatch();
				}
			}
		}
		else if (Command == TEXT("God"))
		{
			Player->SetCanBeDamaged(!Player->CanBeDamaged());
			Out.Logf(TEXT("Zombie.God %s"), Player->CanBeDamaged() ? TEXT("OFF") : TEXT("ON"));
		}
		else if (!Test)
		{
			Out.Logf(TEXT("No stress test active. Round alive: %d"), Rounds->GetAliveCount());
		}
		else if (Command == TEXT("Clear"))
		{
			Rounds->GetWorldTimerManager().ClearTimer(Test->BatchTimer);
			Test->Queue.Reset();
			for (const auto& Entry : Test->Zombies)
			{
				if (AZombieCharacter* Zombie = Entry.Get())
				{
					Zombie->Destroy();
				}
			}
			Test->Zombies.Reset();
			Out.Log(TEXT("Stress zombies cleared. Restart the map to resume rounds."));
		}
		else if (Command == TEXT("HUD"))
		{
			Test->bShowHUD = !Test->bShowHUD;
		}
		else
		{
			Out.Log(Test->GetStats());
		}
	}

	void ScheduleBatch()
	{
		BatchTimer = Manager.GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateSP(AsShared(), &FZombieStressTest::TickBatch));
	}

	void TickBatch()
	{
		if (!Manager.Player.IsValid() || Manager.Player->IsDead())
		{
			Queue.Reset();
			return;
		}
		if (SpawnBatch(Queue[0], *GLog))
		{
			Queue.RemoveAt(0);
		}
		if (!Queue.IsEmpty())
		{
			ScheduleBatch();
		}
	}

	// 返回本批是否结束。找不到空位时报告实际数量，避免反复搜索。
	bool SpawnBatch(FBatch& Batch, FOutputDevice& Out)
	{
		UNavigationSystemV1* Nav = UNavigationSystemV1::GetCurrent(Manager.GetWorld());
		const int32 Remaining = Batch.Requested - Batch.Spawned;
		const int32 Count = Batch.PerFrame ? FMath::Min(Batch.PerFrame, Remaining) : Remaining;
		int32 Added = 0;
		while (Added < Count && Nav && TrySpawn(*Nav, Batch.bInside))
		{
			++Added;
		}
		Batch.Spawned += Added;
		if (Added == Count && Batch.Spawned < Batch.Requested)
		{
			return false;
		}
		const FString Result = FString::Printf(TEXT("Zombie.Spawn %s: %d/%d%s"),
			Batch.bInside ? TEXT("Inside") : TEXT("Outside"), Batch.Spawned, Batch.Requested,
			Batch.Spawned < Batch.Requested ? TEXT(" (no free reachable position found)") : TEXT(""));
		Out.Log(Result);
		GEngine->AddOnScreenDebugMessage(-1, 4.f, FColor::Yellow, Result);
		return true;
	}

	bool TrySpawn(UNavigationSystemV1& Nav, bool bInside)
	{
		UWorld* World = Manager.GetWorld();
		const UCapsuleComponent* Capsule = Manager.ZombieClass->GetDefaultObject<AZombieCharacter>()->GetCapsuleComponent();
		const FVector PlayerLocation = Manager.Player->GetActorLocation();
		for (int32 Attempt = 0; Attempt < 32; ++Attempt)
		{
			FVector Origin = PlayerLocation;
			if (!bInside)
			{
				const ATargetPoint* Point = Manager.SpawnPoints[NextPoint];
				NextPoint = (NextPoint + 1) % Manager.SpawnPoints.Num();
				if (!IsValid(Point))
				{
					continue;
				}
				Origin = Point->GetActorLocation();
			}

			// 室内外导航不连通，按各自起点采样可达位置。
			FNavLocation Feet;
			if (!Nav.GetRandomReachablePointInRadius(Origin, bInside ? 2400.f : 1000.f, Feet)
				|| (bInside && FVector::DistSquared2D(Feet.Location, PlayerLocation) < FMath::Square(300.0)))
			{
				continue;
			}
			const FVector Center = Feet.Location + FVector(0, 0, Capsule->GetScaledCapsuleHalfHeight() + 2.f);
			if (World->OverlapBlockingTestByProfile(Center, FQuat::Identity, Capsule->GetCollisionProfileName(),
				Capsule->GetCollisionShape()))
			{
				continue;
			}
			const FTransform Transform(FRotator(0, (PlayerLocation - Center).Rotation().Yaw, 0), Center);
			AZombieCharacter* Zombie = World->SpawnActorDeferred<AZombieCharacter>(Manager.ZombieClass, Transform,
				nullptr, nullptr, ESpawnActorCollisionHandlingMethod::DontSpawnIfColliding);
			if (!Zombie)
			{
				continue;
			}
			Zombie->bEnteredPlayableArea = bInside;
			Zombie->OnZombieDeath.AddLambda([](AZombieCharacter& Dead) { Dead.SetLifeSpan(12.f); });
			Zombie->FinishSpawning(Transform);
			Zombies.Add(Zombie);
			return true;
		}
		return false;
	}

	FString GetStats() const
	{
		int32 Alive = 0;
		int32 Inside = 0;
		for (const auto& Entry : Zombies)
		{
			const AZombieCharacter* Zombie = Entry.Get();
			if (Zombie && !Zombie->IsDead())
			{
				++Alive;
				Inside += Zombie->bEnteredPlayableArea ? 1 : 0;
			}
		}
		int64 Pending = 0;
		for (const FBatch& Batch : Queue)
		{
			Pending += Batch.Requested - Batch.Spawned;
		}
		return FString::Printf(TEXT("Zombie Stress Test\nAlive: %d    Outside: %d    Inside: %d\nPending: %lld    Round alive: %d\nInvincible: %s"),
			Alive, Alive - Inside, Inside, Pending, Manager.GetAliveCount(),
			Manager.Player.IsValid() && !Manager.Player->CanBeDamaged() ? TEXT("ON") : TEXT("OFF"));
	}

	void Draw(UCanvas* Canvas, APlayerController* PC)
	{
		if (bShowHUD && PC && PC->GetWorld() == Manager.GetWorld())
		{
			const FVector2D Position(24, Canvas->SizeY * 0.34f);
			FCanvasTileItem Panel(Position, FVector2D(260, 82), FLinearColor(0.01f, 0.02f, 0.03f, 0.78f));
			Panel.BlendMode = SE_BLEND_Translucent;
			Canvas->DrawItem(Panel);
			Canvas->K2_DrawText(GEngine->GetMediumFont(), GetStats(), Position + FVector2D(10, 9));
		}
	}
};

namespace
{
	FConsoleCommandWithWorldArgsAndOutputDeviceDelegate StressCommand(FName Name)
	{
		return FConsoleCommandWithWorldArgsAndOutputDeviceDelegate::CreateStatic(&FZombieStressTest::Execute, Name);
	}

	FAutoConsoleCommand ZombieSpawnCommand(TEXT("Zombie.Spawn"), SpawnUsage, StressCommand(TEXT("Spawn")));
	FAutoConsoleCommand ZombieClearCommand(TEXT("Zombie.Clear"), TEXT("Remove stress zombies and cancel queued spawns."), StressCommand(TEXT("Clear")));
	FAutoConsoleCommand ZombieCountCommand(TEXT("Zombie.Count"), TEXT("Print stress and round counts."), StressCommand(TEXT("Count")));
	FAutoConsoleCommand ZombieGodCommand(TEXT("Zombie.God"), TEXT("Toggle player invincibility."), StressCommand(TEXT("God")));
	FAutoConsoleCommand ZombieHUDCommand(TEXT("Zombie.HUD"), TEXT("Toggle stress counters."), StressCommand(TEXT("HUD")));
}
#endif
