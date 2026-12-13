#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PlayerEconomyComponent.generated.h"

class AAmmoSupplyPoint;
class UBalanceWidget;

DECLARE_MULTICAST_DELEGATE_OneParam(FBalanceChanged, int64);

UCLASS()
class TESTING_CPP_FPS_DEMO_API UPlayerEconomyComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	void InitializeMatch();
	void RewardKill();
	bool IsMatchInitialized() const { return bInitialized; }
	void UpdatePrompt(const AAmmoSupplyPoint* Point);
	void TryBuyAmmo(const AAmmoSupplyPoint& Point);
	FBalanceChanged OnBalanceChanged;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void CreateHUD(APlayerController* PC);
	int32 GetAmmoQuote(const AAmmoSupplyPoint& Point, FText& Prompt) const;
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
};
