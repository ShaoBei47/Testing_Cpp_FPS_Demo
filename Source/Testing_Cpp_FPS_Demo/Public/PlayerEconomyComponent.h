#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PlayerEconomyComponent.generated.h"

class AAmmoSupplyPoint;
class AZombieEntryWindow;
class AZombieRoundManager;
class UBalanceWidget;

DECLARE_MULTICAST_DELEGATE_OneParam(FBalanceChanged, int64);

UCLASS()
class TESTING_CPP_FPS_DEMO_API UPlayerEconomyComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	void InitializeMatch(AZombieRoundManager& Manager);
	void RewardKill();
	bool IsMatchInitialized() const { return bInitialized; }
	void UpdatePrompt(const AActor* Target);
	void TryInteract(AActor& Target);
	FBalanceChanged OnBalanceChanged;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void CreateHUD(APlayerController* PC);
	int32 GetAmmoQuote(const AAmmoSupplyPoint& Point, FText& Prompt) const;
	bool GetRepairQuote(const AZombieEntryWindow& Window, FText& Prompt) const;
	void RemoveHUD();
	void TryBuyAmmo(const AAmmoSupplyPoint& Point);

	TWeakObjectPtr<AZombieRoundManager> RoundManager;

	UPROPERTY(EditDefaultsOnly, Category = "Economy", meta = (ClampMin = "1"))
	int32 BoardRepairPrice = 50;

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
