#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interactable.h"
#include "ZombieEntryWindow.generated.h"

class AStaticMeshActor;
class AZombieCharacter;

UCLASS()
class TESTING_CPP_FPS_DEMO_API AZombieEntryWindow : public AActor, public IInteractable
{
	GENERATED_BODY()

public:
	AZombieEntryWindow();

	// 根据木板状态返回拆板站位或空窗接近点。
	FVector GetApproachPoint() const;
	FVector GetVaultStart() const;
	FVector GetInsideLanding() const;
	float GetVaultLift() const { return VaultLift; }
	bool HasBoards() const { return RemainingBoards > 0; }
	void Join(AZombieCharacter* Zombie);
	bool IsLandingReserved(const FVector& Center, double Radius) const;
	bool IsClaimedBy(const AZombieCharacter* Zombie) const;
	void Release(AZombieCharacter* Zombie);
	bool TryRemoveBoard(const AZombieCharacter* Zombie);

	virtual FText GetInteractionPrompt(const AMyCharacter& Interactor) const override;
	virtual float GetHoldDuration() const override { return 2.5f; }
	virtual bool CanHoldInteraction(const AMyCharacter& Interactor) const override;
	virtual bool TryInteract(AMyCharacter& Interactor) override;

protected:
	virtual void BeginPlay() override;

private:
	bool CanRepairBoard(const AMyCharacter& Interactor, FText& Prompt) const;

	UPROPERTY(EditInstanceOnly, Category = "Window")
	TArray<TObjectPtr<AStaticMeshActor>> BoardActors;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Window", meta = (AllowPrivateAccess = "true"))
	int32 RemainingBoards = 0;

	UPROPERTY(EditAnywhere, Category = "Window")
	FVector OutsideApproach = FVector(-145.0, 0.0, 0.0);

	UPROPERTY(EditAnywhere, Category = "Window")
	FVector OutsideBoardStrike = FVector(-101.0, 0.0, 0.0);

	UPROPERTY(EditAnywhere, Category = "Window")
	FVector OutsideVaultStart = FVector(-104.0, 0.0, 0.0);

	UPROPERTY(EditAnywhere, Category = "Window")
	FVector InsideLanding = FVector(110.0, 0.0, 0.0);

	UPROPERTY(EditAnywhere, Category = "Window", meta = (ClampMin = "0"))
	float VaultLift = 80.0f;

	// 从选窗到离窗，同窗僵尸互相忽略移动碰撞。
	TArray<TWeakObjectPtr<AZombieCharacter>> Users;
};
