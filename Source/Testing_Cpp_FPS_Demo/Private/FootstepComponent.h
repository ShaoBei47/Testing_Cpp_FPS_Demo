#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "FootstepComponent.generated.h"

class USoundAttenuation;
class USoundConcurrency;
class USoundCue;

UCLASS()
class UFootstepComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UFootstepComponent();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void OnMovementUpdated(float DeltaSeconds, FVector OldLocation, FVector OldVelocity);

	UPROPERTY()
	TObjectPtr<USoundCue> Steps;

	UPROPERTY()
	TObjectPtr<USoundCue> ZombieSteps;

	UPROPERTY()
	TObjectPtr<USoundAttenuation> ZombieAttenuation;

	UPROPERTY()
	TObjectPtr<USoundConcurrency> ZombieConcurrency;

	float Distance = 0.f;
};
