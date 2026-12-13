#include "AmmoSupplyPoint.h"

#include "Components/BoxComponent.h"
#include "Components/TextRenderComponent.h"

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
	Sign->SetTextRenderColor(FColor(12, 58, 62));
	Sign->SetText(FText::FromString(TEXT("AMMO")));
}
