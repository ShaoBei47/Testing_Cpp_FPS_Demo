#include "HealthUpgradePoint.h"

#include "Components/BoxComponent.h"
#include "Components/TextRenderComponent.h"
#include "MyCharacter.h"
#include "PlayerEconomyComponent.h"

AHealthUpgradePoint::AHealthUpgradePoint()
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
	Sign->SetText(FText::FromString(TEXT("HEALTH")));
}

FText AHealthUpgradePoint::GetInteractionPrompt(const AMyCharacter& Interactor) const
{
	FText Prompt;
	GetHealthUpgradeQuote(Interactor, Prompt);
	return Prompt;
}

bool AHealthUpgradePoint::TryInteract(AMyCharacter& Interactor)
{
	FText Prompt;
	return GetHealthUpgradeQuote(Interactor, Prompt)
		&& Interactor.GetEconomy()->TryPurchase(Price, [&Interactor] { return Interactor.TryUpgradeMaxHealth(); });
}

bool AHealthUpgradePoint::GetHealthUpgradeQuote(const AMyCharacter& Interactor, FText& Prompt) const
{
	const UPlayerEconomyComponent& Economy = *Interactor.GetEconomy();
	if (!Economy.IsMatchInitialized() || Interactor.IsDead() || Price <= 0)
	{
		return false;
	}

	const float Amount = Interactor.GetMaxHealthUpgradeAmount();
	if (Amount <= 0.f)
	{
		Prompt = NSLOCTEXT("Economy", "HealthUpgradeFull", "血量上限已满");
		return false;
	}
	const bool bAffordable = Economy.CanAfford(Price);
	Prompt = FText::Format(bAffordable
		? NSLOCTEXT("Economy", "HealthUpgrade", "血量上限 +{0} · $ {1}")
		: NSLOCTEXT("Economy", "HealthUpgradeInsufficient", "血量上限 +{0} · $ {1}（余额不足）"),
		Amount, Price);
	return bAffordable;
}
