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
	// 默认在按下时交互。长按目标须持续满足条件，每满一次时长执行一次。
	virtual float GetHoldDuration() const { return 0.f; }
	virtual bool CanHoldInteraction(const AMyCharacter& Interactor) const { return true; }
	virtual bool TryInteract(AMyCharacter& Interactor) = 0;
};
