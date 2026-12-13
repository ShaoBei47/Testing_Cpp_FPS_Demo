#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AmmoSupplyPoint.generated.h"

UCLASS()
class TESTING_CPP_FPS_DEMO_API AAmmoSupplyPoint : public AActor
{
	GENERATED_BODY()

public:
	AAmmoSupplyPoint();

	UPROPERTY(EditAnywhere, Category = "Supply", meta = (ClampMin = "1"))
	int32 Price = 120;

	UPROPERTY(EditAnywhere, Category = "Supply", meta = (ClampMin = "1"))
	int32 RoundsPerPack = 30;
};
