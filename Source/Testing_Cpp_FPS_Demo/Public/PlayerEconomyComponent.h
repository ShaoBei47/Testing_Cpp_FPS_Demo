#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Templates/Function.h"
#include "PlayerEconomyComponent.generated.h"

class UBalanceWidget;

DECLARE_MULTICAST_DELEGATE_OneParam(FBalanceChanged, int64);

UCLASS()
class TESTING_CPP_FPS_DEMO_API UPlayerEconomyComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	bool CanAfford(int32 Price) const;
	void InitializeMatch();
	static constexpr int32 BoardRepairReward = 20;
	void RewardBoardRepair() { AddReward(BoardRepairReward); }
	void RewardKill() { AddReward(KillReward); }
	bool IsMatchInitialized() const { return bInitialized; }
	// Deliver 只提交资源，余额与资源都写入后再通知 HUD。
	bool TryPurchase(int32 Price, TFunctionRef<bool()> Deliver);
	FBalanceChanged OnBalanceChanged;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void AddReward(int32 Amount);
	void CreateHUD(APlayerController* PC);
	void RemoveHUD();

	UPROPERTY(EditDefaultsOnly, Category = "Economy", meta = (ClampMin = "0"))
	int32 InitialBalance = 100;

	UPROPERTY(EditDefaultsOnly, Category = "Economy", meta = (ClampMin = "0"))
	int32 KillReward = 50;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Economy", meta = (AllowPrivateAccess = "true"))
	int64 Balance = 0;

	UPROPERTY(Transient)
	TObjectPtr<UBalanceWidget> BalanceHUD;

	bool bInitialized = false;
	bool bPurchaseInProgress = false;
};
