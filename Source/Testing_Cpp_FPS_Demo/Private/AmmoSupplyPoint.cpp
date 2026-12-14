#include "AmmoSupplyPoint.h"

#include "AWeaponBase.h"
#include "Components/BoxComponent.h"
#include "Components/TextRenderComponent.h"
#include "MyCharacter.h"
#include "PlayerEconomyComponent.h"

AAmmoSupplyPoint::AAmmoSupplyPoint()
{
	UBoxComponent* Target = CreateDefaultSubobject<UBoxComponent>("InteractionTarget");
	SetRootComponent(Target);
	Target->InitBoxExtent(FVector(3, 64, 36));
	Target->SetGenerateOverlapEvents(false);
	Target->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Target->SetCollisionResponseToAllChannels(ECR_Ignore);
	Target->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
	Target->SetCanEverAffectNavigation(false);

	UTextRenderComponent* Sign = CreateDefaultSubobject<UTextRenderComponent>("Sign");
	Sign->SetupAttachment(Target);
	Sign->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Sign->SetHorizontalAlignment(EHTA_Center);
	Sign->SetVerticalAlignment(EVRTA_TextCenter);
	Sign->SetRelativeLocation(FVector(0, 0, 18));
	Sign->SetWorldSize(32.f);
	Sign->SetTextRenderColor(FColor::Black);
	Sign->SetText(FText::FromString(TEXT("AMMO")));
}

FText AAmmoSupplyPoint::GetInteractionPrompt(const AMyCharacter& Interactor) const
{
	FText Prompt;
	GetAmmoQuote(Interactor, Prompt);
	return Prompt;
}

bool AAmmoSupplyPoint::TryInteract(AMyCharacter& Interactor)
{
	FText Prompt;
	const int32 Amount = GetAmmoQuote(Interactor, Prompt);
	if (Amount <= 0)
	{
		return false;
	}

	AWeaponBase* Weapon = Interactor.GetCurrentWeapon();
	if (!Interactor.GetEconomy()->TryPurchase(Price, [Weapon, Amount] { return Weapon->AddReserveAmmo(Amount); }))
	{
		return false;
	}
	Weapon->OnAmmoChanged.Broadcast();
	return true;
}

int32 AAmmoSupplyPoint::GetAmmoQuote(const AMyCharacter& Interactor, FText& Prompt) const
{
	const UPlayerEconomyComponent& Economy = *Interactor.GetEconomy();
	if (!Economy.IsMatchInitialized() || Interactor.IsDead() || Price <= 0 || RoundsPerPack <= 0)
	{
		return 0;
	}

	const AWeaponBase* Weapon = Interactor.GetCurrentWeapon();
	if (!IsValid(Weapon))
	{
		Prompt = NSLOCTEXT("Economy", "NoWeapon", "无有效武器");
		return 0;
	}
	const int32 Amount = Weapon->GetSupplyAmount(RoundsPerPack);
	if (Amount <= 0)
	{
		Prompt = NSLOCTEXT("Economy", "Full", "备弹已满");
		return 0;
	}
	const bool bAffordable = Economy.CanAfford(Price);
	Prompt = FText::Format(bAffordable
		? NSLOCTEXT("Economy", "Buy", "补充 {0} 发 · $ {1}")
		: NSLOCTEXT("Economy", "Insufficient", "补充 {0} 发 · $ {1}（余额不足）"),
		Amount, Price);
	return bAffordable ? Amount : 0;
}
