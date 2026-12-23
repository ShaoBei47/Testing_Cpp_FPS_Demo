#include "ZombieAIController.h"

#include "AISystem.h"
#include "Components/StateTreeAIComponent.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "MyCharacter.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISenseConfig_Sight.h"
#include "ZombieCharacter.h"
#include "ZombieEntryWindow.h"

AZombieAIController::AZombieAIController()
{
	ZombieBrain = CreateDefaultSubobject<UStateTreeAIComponent>(TEXT("ZombieStateTree"));
	ZombieBrain->SetStartLogicAutomatically(false);
	BrainComponent = ZombieBrain;

	SightPerception = CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("ZombiePerception"));
	UAISenseConfig_Sight* Sight = CreateDefaultSubobject<UAISenseConfig_Sight>(TEXT("ZombieSight"));
	Sight->SightRadius = 1400.0f;
	Sight->LoseSightRadius = 1550.0f;
	Sight->PeripheralVisionAngleDegrees = 100.0f;
	Sight->DetectionByAffiliation.bDetectNeutrals = true;
	SightPerception->ConfigureSense(*Sight);
	SightPerception->SetDominantSense(Sight->GetSenseImplementation());
	SetPerceptionComponent(*SightPerception);
	bSetControlRotationFromPawnOrientation = true;
}

void AZombieAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	SightPerception->OnTargetPerceptionUpdated.AddUniqueDynamic(this, &AZombieAIController::OnTargetPerceptionUpdated);
	if (const AZombieCharacter* Zombie = GetZombie(); Zombie && Zombie->GetZombieStateTree())
	{
		ZombieBrain->SetStateTree(Zombie->GetZombieStateTree());
		ZombieBrain->StartLogic();
	}
}

void AZombieAIController::OnUnPossess()
{
	ZombieBrain->StopLogic(TEXT("Zombie unpossessed"));
	SightPerception->OnTargetPerceptionUpdated.RemoveDynamic(this, &AZombieAIController::OnTargetPerceptionUpdated);
	ReleaseWindow();
	TargetPlayer.Reset();
	bTargetVisible = false;
	Super::OnUnPossess();
}

void AZombieAIController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ZombieBrain->StopLogic(TEXT("Zombie controller ended play"));
	ReleaseWindow();
	Super::EndPlay(EndPlayReason);
}

AZombieCharacter* AZombieAIController::GetZombie() const
{
	return Cast<AZombieCharacter>(GetPawn());
}

// 入室后持续追踪玩家，入室前使用视野内的目标。
AMyCharacter* AZombieAIController::GetPursuitTarget() const
{
	if (const AZombieCharacter* Zombie = GetZombie(); Zombie && Zombie->bEnteredPlayableArea)
	{
		return Cast<AMyCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	}
	AMyCharacter* Player = TargetPlayer.Get();
	return bTargetVisible && Player && Player->IsPlayerControlled() ? Player : nullptr;
}

bool AZombieAIController::ShouldContinueSearch() const
{
	return TargetPlayer.IsValid() && GetWorld()->GetTimeSeconds() < SearchUntil;
}

void AZombieAIController::ClearLostTarget()
{
	if (!GetPursuitTarget() && !ShouldContinueSearch())
	{
		TargetPlayer.Reset();
		bTargetVisible = false;
	}
}

void AZombieAIController::OnTargetPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus)
{
	AMyCharacter* Player = Cast<AMyCharacter>(Actor);
	if (!Player || !Player->IsPlayerControlled())
	{
		return;
	}
	if (Stimulus.WasSuccessfullySensed())
	{
		TargetPlayer = Player;
		bTargetVisible = true;
		LastSeenLocation = Player->GetActorLocation();
	}
	else if (TargetPlayer.Get() == Player && bTargetVisible)
	{
		bTargetVisible = false;
		if (const FActorPerceptionInfo* Info = SightPerception->GetActorInfo(*Player))
		{
			const FVector LastSensed = Info->GetStimulusLocation(Stimulus.Type);
			if (FAISystem::IsValidLocation(LastSensed))
			{
				LastSeenLocation = LastSensed;
			}
		}
		SearchUntil = GetWorld()->GetTimeSeconds() + 2.0f;
	}
}

// 从未排除的窗口中选择完整导航路径最短的一扇。
bool AZombieAIController::SelectWindow()
{
	AZombieCharacter* Zombie = GetZombie();
	if (!Zombie)
	{
		return false;
	}
	ReleaseWindow();
	SelectedWindow.Reset();
	double ShortestDistance = TNumericLimits<double>::Max();
	for (TActorIterator<AZombieEntryWindow> It(GetWorld()); It; ++It)
	{
		AZombieEntryWindow* Window = *It;
		if (RejectedWindows.Contains(Window))
		{
			continue;
		}
		const UNavigationPath* Path = UNavigationSystemV1::FindPathToLocationSynchronously(this,
			Zombie->GetNavAgentLocation(), Window->GetApproachPoint(), this);
		if (Path && Path->IsValid() && !Path->IsPartial() && Path->GetPathLength() < ShortestDistance)
		{
			ShortestDistance = Path->GetPathLength();
			SelectedWindow = Window;
		}
	}
	if (SelectedWindow.IsValid())
	{
		SelectedWindow->Join(Zombie);
		UE_LOG(LogTemp, Display, TEXT("Zombie selected window: %s (path %.1f cm)"), *SelectedWindow->GetActorNameOrLabel(), ShortestDistance);
	}
	return SelectedWindow.IsValid();
}

void AZombieAIController::RejectSelectedWindow()
{
	if (SelectedWindow.IsValid())
	{
		RejectedWindows.Add(SelectedWindow);
	}
	ReleaseWindow();
	SelectedWindow.Reset();
}

void AZombieAIController::ResetWindowSearch()
{
	RejectedWindows.Reset();
}

void AZombieAIController::ReleaseWindow()
{
	if (AZombieEntryWindow* Window = GetSelectedWindow())
	{
		Window->Release(GetZombie());
	}
}
