#include "PlayerEconomyComponent.h"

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

	APlayerController* PC = Cast<APlayerController>(Player->GetController());
	if (PC && PC->IsLocalPlayerController())
	{
		BalanceHUD = CreateWidget<UBalanceWidget>(PC);
		if (BalanceHUD)
		{
			OnBalanceChanged.AddUObject(BalanceHUD.Get(), &UBalanceWidget::SetBalance);
			BalanceHUD->AddToPlayerScreen();
			BalanceHUD->SetPositionInViewport(FVector2D(32, 32), false);
		}
	}
	OnBalanceChanged.Broadcast(Balance);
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
