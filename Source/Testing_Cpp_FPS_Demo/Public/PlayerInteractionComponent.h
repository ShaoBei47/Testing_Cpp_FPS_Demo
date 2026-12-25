#pragma once

#include "Components/ActorComponent.h"
#include "PlayerInteractionComponent.generated.h"

class AMyCharacter;
class UInteractionPromptWidget;

UCLASS()
class TESTING_CPP_FPS_DEMO_API UPlayerInteractionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPlayerInteractionComponent();
	void Interact();
	void StopInteraction();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	AActor* FindTarget(const AMyCharacter& Player) const;
	void RemovePrompt();
	void UpdatePrompt(const AMyCharacter& Player, const AActor* Target);

	TWeakObjectPtr<AActor> HeldTarget;
	double HoldStartedAt = 0.0;

	UPROPERTY(Transient)
	TObjectPtr<UInteractionPromptWidget> PromptHUD;
};
