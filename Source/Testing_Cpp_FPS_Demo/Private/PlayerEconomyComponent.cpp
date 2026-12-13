#include "PlayerEconomyComponent.h"

#include "AmmoSupplyPoint.h"
#include "AWeaponBase.h"
#include "BalanceWidget.h"
#include "GameFramework/PlayerController.h"
#include "MyCharacter.h"
#include "ZombieEntryWindow.h"
#include "ZombieRoundManager.h"

void UPlayerEconomyComponent::InitializeMatch(AZombieRoundManager& Manager)
{
	AMyCharacter* Player = CastChecked<AMyCharacter>(GetOwner());
	if (bInitialized || Player->IsDead())
	{
		return;
	}
	RoundManager = &Manager;
	bInitialized = true;
	Balance = InitialBalance;
	Player->OnPlayerDeath.AddUObject(this, &UPlayerEconomyComponent::RemoveHUD);

	CreateHUD(Cast<APlayerController>(Player->GetController()));
	OnBalanceChanged.Broadcast(Balance);
}

void UPlayerEconomyComponent::CreateHUD(APlayerController* PC)
{
	if (!PC || !PC->IsLocalPlayerController())
	{
		return;
	}
	BalanceHUD = CreateWidget<UBalanceWidget>(PC);
	if (BalanceHUD)
	{
		OnBalanceChanged.AddUObject(BalanceHUD.Get(), &UBalanceWidget::SetBalance);
		BalanceHUD->AddToPlayerScreen();
		BalanceHUD->SetPositionInViewport(FVector2D(32, 100), false);
	}
}

int32 UPlayerEconomyComponent::GetAmmoQuote(const AAmmoSupplyPoint& Point, FText& Prompt) const
{
	const AMyCharacter* Player = CastChecked<AMyCharacter>(GetOwner());
	if (!bInitialized || Player->IsDead() || Point.Price <= 0 || Point.RoundsPerPack <= 0)
	{
		return 0;
	}

	const AWeaponBase* Weapon = Player->GetCurrentWeapon();
	if (!IsValid(Weapon))
	{
		Prompt = NSLOCTEXT("Economy", "NoWeapon", "无有效武器");
		return 0;
	}
	const int32 Amount = Weapon->GetSupplyAmount(Point.RoundsPerPack);
	if (Amount <= 0)
	{
		Prompt = NSLOCTEXT("Economy", "Full", "备弹已满");
		return 0;
	}
	const bool bAffordable = Balance >= Point.Price;
	Prompt = FText::Format(bAffordable
		? NSLOCTEXT("Economy", "Buy", "补充 {0} 发 · $ {1}")
		: NSLOCTEXT("Economy", "Insufficient", "补充 {0} 发 · $ {1}（余额不足）"),
		Amount, Point.Price);
	return bAffordable ? Amount : 0;
}

void UPlayerEconomyComponent::TryBuyAmmo(const AAmmoSupplyPoint& Point)
{
	FText Prompt;
	const int32 Amount = GetAmmoQuote(Point, Prompt);
	if (Amount <= 0)
	{
		return;
	}
	AWeaponBase* Weapon = CastChecked<AMyCharacter>(GetOwner())->GetCurrentWeapon();
	if (!Weapon->AddReserveAmmo(Amount))
	{
		return;
	}

	Balance -= Point.Price;
	Weapon->OnAmmoChanged.Broadcast();
	OnBalanceChanged.Broadcast(Balance);
}

bool UPlayerEconomyComponent::GetRepairQuote(const AZombieEntryWindow& Window, FText& Prompt) const
{
	if (!bInitialized || CastChecked<AMyCharacter>(GetOwner())->IsDead() || BoardRepairPrice <= 0)
	{
		return false;
	}
	if (!Window.CanRepairBoard(RoundManager.Get(), Prompt))
	{
		return false;
	}
	const bool bAffordable = Balance >= BoardRepairPrice;
	Prompt = FText::Format(bAffordable
		? NSLOCTEXT("Economy", "Repair", "修复 1 块木板 · $ {0}")
		: NSLOCTEXT("Economy", "RepairInsufficient", "修复 1 块木板 · $ {0}（余额不足）"),
		BoardRepairPrice);
	return bAffordable;
}

void UPlayerEconomyComponent::TryInteract(AActor& Target)
{
	if (const AAmmoSupplyPoint* Point = Cast<AAmmoSupplyPoint>(&Target))
	{
		TryBuyAmmo(*Point);
	}
	else if (AZombieEntryWindow* Window = Cast<AZombieEntryWindow>(&Target))
	{
		FText Prompt;
		if (GetRepairQuote(*Window, Prompt) && Window->TryRepairBoard(RoundManager.Get()))
		{
			Balance -= BoardRepairPrice;
			OnBalanceChanged.Broadcast(Balance);
		}
	}
}

void UPlayerEconomyComponent::UpdatePrompt(const AActor* Target)
{
	if (!BalanceHUD)
	{
		return;
	}
	FText Prompt;
	if (const AAmmoSupplyPoint* Point = Cast<AAmmoSupplyPoint>(Target))
	{
		GetAmmoQuote(*Point, Prompt);
	}
	else if (const AZombieEntryWindow* Window = Cast<AZombieEntryWindow>(Target))
	{
		GetRepairQuote(*Window, Prompt);
	}
	BalanceHUD->SetPrompt(Prompt);
}

void UPlayerEconomyComponent::RewardKill()
{
	const AMyCharacter* Player = Cast<AMyCharacter>(GetOwner());
	if (!bInitialized || !IsValid(Player) || Player->IsDead())
	{
		return;
	}
	Balance += KillReward;
	OnBalanceChanged.Broadcast(Balance);
}

void UPlayerEconomyComponent::RemoveHUD()
{
	if (BalanceHUD)
	{
		OnBalanceChanged.RemoveAll(BalanceHUD.Get());
		BalanceHUD->RemoveFromParent();
		BalanceHUD = nullptr;
	}
}

void UPlayerEconomyComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (bInitialized)
	{
		CastChecked<AMyCharacter>(GetOwner())->OnPlayerDeath.RemoveAll(this);
		RemoveHUD();
		bInitialized = false;
	}
	Super::EndPlay(EndPlayReason);
}
