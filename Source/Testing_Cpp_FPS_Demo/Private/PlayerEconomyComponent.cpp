#include "PlayerEconomyComponent.h"

#include "AmmoSupplyPoint.h"
#include "AWeaponBase.h"
#include "BalanceWidget.h"
#include "GameFramework/PlayerController.h"
#include "MyCharacter.h"

void UPlayerEconomyComponent::InitializeMatch()
{
	AMyCharacter* Player = CastChecked<AMyCharacter>(GetOwner());
	if (bInitialized || Player->IsDead())
	{
		return;
	}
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
		BalanceHUD->SetPositionInViewport(FVector2D(32, 32), false);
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
		Prompt = NSLOCTEXT("Economy", "NoWeapon", "[E] 无有效武器");
		return 0;
	}
	const int32 Amount = Weapon->GetSupplyAmount(Point.RoundsPerPack);
	if (Amount <= 0)
	{
		Prompt = NSLOCTEXT("Economy", "Full", "[E] 备弹已满");
		return 0;
	}
	const bool bAffordable = Balance >= Point.Price;
	Prompt = FText::Format(bAffordable
		? NSLOCTEXT("Economy", "Buy", "[E] 补充 {0} 发 · $ {1}")
		: NSLOCTEXT("Economy", "Insufficient", "[E] 补充 {0} 发 · $ {1}（余额不足）"),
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

void UPlayerEconomyComponent::UpdatePrompt(const AAmmoSupplyPoint* Point)
{
	if (!BalanceHUD)
	{
		return;
	}
	FText Prompt;
	if (Point)
	{
		GetAmmoQuote(*Point, Prompt);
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
