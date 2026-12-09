#include "ZombieEntryWindow.h"

#include "Components/SceneComponent.h"
#include "Engine/StaticMeshActor.h"
#include "ZombieCharacter.h"

AZombieEntryWindow::AZombieEntryWindow()
{
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("WindowOrigin")));
}

void AZombieEntryWindow::BeginPlay()
{
	Super::BeginPlay();
	BoardActors.RemoveAll([](const AStaticMeshActor* Board) { return !IsValid(Board); });
	RemainingBoards = BoardActors.Num();
}

FVector AZombieEntryWindow::GetApproachPoint() const
{
	return GetActorTransform().TransformPosition(HasBoards() ? OutsideBoardStrike : OutsideApproach);
}

FVector AZombieEntryWindow::GetVaultStart() const
{
	return GetActorTransform().TransformPosition(OutsideVaultStart);
}

FVector AZombieEntryWindow::GetInsideLanding() const
{
	return GetActorTransform().TransformPosition(InsideLanding);
}

bool AZombieEntryWindow::TryClaim(AZombieCharacter* Zombie)
{
	if (User.IsValid() && !IsClaimedBy(Zombie))
	{
		return false;
	}
	User = Zombie;
	return true;
}

bool AZombieEntryWindow::IsClaimedBy(const AZombieCharacter* Zombie) const
{
	return User.Get() == Zombie;
}

void AZombieEntryWindow::Release(const AZombieCharacter* Zombie)
{
	if (IsClaimedBy(Zombie))
	{
		User.Reset();
	}
}

// 校验窗口使用权，移除一块板并关闭其碰撞。
bool AZombieEntryWindow::TryRemoveBoard(const AZombieCharacter* Zombie)
{
	if (!IsClaimedBy(Zombie) || !HasBoards())
	{
		return false;
	}
	if (AStaticMeshActor* Board = BoardActors[--RemainingBoards]; IsValid(Board))
	{
		Board->SetActorHiddenInGame(true);
		Board->SetActorEnableCollision(false);
	}
	UE_LOG(LogTemp, Display, TEXT("Zombie window board removed: %s, remaining=%d"), *GetActorNameOrLabel(), RemainingBoards);
	return true;
}
