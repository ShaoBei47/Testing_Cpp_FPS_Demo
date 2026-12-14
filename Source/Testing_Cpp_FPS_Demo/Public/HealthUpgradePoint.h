#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interactable.h"
#include "HealthUpgradePoint.generated.h"

UCLASS()
class TESTING_CPP_FPS_DEMO_API AHealthUpgradePoint : public AActor, public IInteractable
{
	GENERATED_BODY()

public:
	AHealthUpgradePoint();
	virtual FText GetInteractionPrompt(const AMyCharacter& Interactor) const override;
	virtual bool TryInteract(AMyCharacter& Interactor) override;

	UPROPERTY(EditAnywhere, Category = "Health Upgrade", meta = (ClampMin = "1"))
	int32 Price = 100;

private:
	bool GetHealthUpgradeQuote(const AMyCharacter& Interactor, FText& Prompt) const;
};
