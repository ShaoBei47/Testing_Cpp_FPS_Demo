#include "ZombieEntryWindow.h"

#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Kismet/GameplayStatics.h"
#include "MyCharacter.h"
#include "PlayerEconomyComponent.h"
#include "ZombieCharacter.h"
#include "ZombieRoundManager.h"

namespace
{
	constexpr int32 BoardRepairPrice = 120;
}

AZombieEntryWindow::AZombieEntryWindow()
{
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("WindowOrigin")));

	// 覆盖维修站三块板及板间空隙，拆空后仍能选中窗口。
	UBoxComponent* Target = CreateDefaultSubobject<UBoxComponent>("InteractionTarget");
	Target->SetupAttachment(GetRootComponent());
	Target->SetRelativeLocation(FVector(0, 0, 146));
	Target->InitBoxExtent(FVector(10, 175, 80));
	Target->SetGenerateOverlapEvents(false);
	Target->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Target->SetCollisionResponseToAllChannels(ECR_Ignore);
	Target->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
	Target->SetCanEverAffectNavigation(false);
}

void AZombieEntryWindow::BeginPlay()
{
	Super::BeginPlay();
	BoardActors.RemoveAll([](const AStaticMeshActor* Board) { return !IsValid(Board); });
	RemainingBoards = BoardActors.Num();
	RoundManager = Cast<AZombieRoundManager>(UGameplayStatics::GetActorOfClass(this, AZombieRoundManager::StaticClass()));
}

bool AZombieEntryWindow::CanRepairBoard(FText& Prompt) const
{
	const AZombieRoundManager* Manager = RoundManager.Get();
	if (!Manager || !Manager->IsPreparing())
	{
		Prompt = NSLOCTEXT("Economy", "PreparingOnly", "仅准备期可修窗");
		return false;
	}
	if (RemainingBoards == BoardActors.Num())
	{
		Prompt = NSLOCTEXT("Economy", "BoardsFull", "木板已满");
		return false;
	}
	const AStaticMeshActor* Board = BoardActors[RemainingBoards];
	const UStaticMeshComponent* Mesh = IsValid(Board) ? Board->GetStaticMeshComponent() : nullptr;
	// 拆板只关闭 Actor 碰撞，检查组件原有配置时忽略这个开关。
	if (User.IsValid() || !IsValid(Mesh) || !Board->IsHidden() || Board->GetActorEnableCollision()
		|| !Mesh->GetStaticMesh() || !Mesh->GetVisibleFlag() || Mesh->bHiddenInGame
		|| Mesh->BodyInstance.GetCollisionEnabled(false) == ECollisionEnabled::NoCollision)
	{
		Prompt = NSLOCTEXT("Economy", "CannotRepair", "木板无法修复");
		return false;
	}
	return true;
}

FText AZombieEntryWindow::GetInteractionPrompt(const AMyCharacter& Interactor) const
{
	FText Prompt;
	GetRepairQuote(Interactor, Prompt);
	return Prompt;
}

bool AZombieEntryWindow::GetRepairQuote(const AMyCharacter& Interactor, FText& Prompt) const
{
	const UPlayerEconomyComponent& Economy = *Interactor.GetEconomy();
	if (!Economy.IsMatchInitialized() || Interactor.IsDead() || !CanRepairBoard(Prompt))
	{
		return false;
	}

	const bool bAffordable = Economy.CanAfford(BoardRepairPrice);
	Prompt = FText::Format(bAffordable
		? NSLOCTEXT("Economy", "Repair", "修复 1 块木板 · $ {0}")
		: NSLOCTEXT("Economy", "RepairInsufficient", "修复 1 块木板 · $ {0}（余额不足）"),
		BoardRepairPrice);
	return bAffordable;
}

bool AZombieEntryWindow::TryInteract(AMyCharacter& Interactor)
{
	FText Prompt;
	return GetRepairQuote(Interactor, Prompt)
		&& Interactor.GetEconomy()->TryPurchase(BoardRepairPrice, [this] { return TryRepairBoard(); });
}

bool AZombieEntryWindow::TryRepairBoard()
{
	FText Prompt;
	if (!CanRepairBoard(Prompt))
	{
		return false;
	}

	// 拆板时先递减计数，当前下标就是最近拆除的板。
	AStaticMeshActor* Board = BoardActors[RemainingBoards];
	Board->SetActorHiddenInGame(false);
	Board->SetActorEnableCollision(true);
	++RemainingBoards;
	return true;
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
