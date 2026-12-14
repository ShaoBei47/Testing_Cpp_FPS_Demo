#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interactable.h"
#include "AmmoSupplyPoint.generated.h"

UCLASS()
class TESTING_CPP_FPS_DEMO_API AAmmoSupplyPoint : public AActor, public IInteractable
{
	GENERATED_BODY()

public:
	AAmmoSupplyPoint();
	virtual FText GetInteractionPrompt(const AMyCharacter& Interactor) const override;
	virtual bool TryInteract(AMyCharacter& Interactor) override;

	UPROPERTY(EditAnywhere, Category = "Supply", meta = (ClampMin = "1"))
	int32 Price = 120;

	UPROPERTY(EditAnywhere, Category = "Supply", meta = (ClampMin = "1"))
	int32 RoundsPerPack = 30;

private:
	int32 GetAmmoQuote(const AMyCharacter& Interactor, FText& Prompt) const;
};
