#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "FireInterface.generated.h"

UINTERFACE(MinimalAPI)
class UFireInterface : public UInterface
{
	GENERATED_BODY()
};


class TESTING_CPP_FPS_DEMO_API IFireInterface
{
	GENERATED_BODY()

public:
	virtual void StartWeaponFire() = 0;
	virtual void StopWeaponFire() = 0;
};
