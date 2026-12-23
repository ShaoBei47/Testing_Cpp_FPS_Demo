#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "ZombieShadowSubsystem.generated.h"

class AZombieCharacter;

/** 每个游戏世界只用一个定时器分配丧尸投影名额。 */
UCLASS()
class UZombieShadowSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	void RegisterZombie(AZombieCharacter& Zombie);
	void UnregisterZombie(AZombieCharacter& Zombie);

private:
	void UpdateShadows();

	UPROPERTY(Transient)
	TArray<TObjectPtr<AZombieCharacter>> Zombies;

	FTimerHandle UpdateTimer;
	int32 Limit = 0;
	int32 ActiveCount = 0;
};
