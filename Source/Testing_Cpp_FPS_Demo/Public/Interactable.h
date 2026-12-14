#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Interactable.generated.h"

class AMyCharacter;

UINTERFACE(meta = (CannotImplementInterfaceInBlueprint))
class TESTING_CPP_FPS_DEMO_API UInteractable : public UInterface
{
	GENERATED_BODY()
};

class TESTING_CPP_FPS_DEMO_API IInteractable
{
	GENERATED_BODY()

public:
	virtual FText GetInteractionPrompt(const AMyCharacter& Interactor) const = 0;
	virtual bool TryInteract(AMyCharacter& Interactor) = 0;
};
