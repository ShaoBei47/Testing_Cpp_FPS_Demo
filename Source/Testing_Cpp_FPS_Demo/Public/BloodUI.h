#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TimerManager.h"
#include "BloodUI.generated.h"

class UImage;
class UWidgetAnimation;

UCLASS(Abstract)
class TESTING_CPP_FPS_DEMO_API UBloodUI : public UUserWidget
{
	GENERATED_BODY()

public:
	// 显示本次受击，并从最后一次受击重新计算淡出等待时间。
	void ShowBlood();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	// 由蓝图从头播放 BloodFade 动画。
	UFUNCTION(BlueprintImplementableEvent, Category = "Damage|UI")
	void BloodFadeAnim();

	UPROPERTY(EditDefaultsOnly, Category = "Damage|UI", meta = (ClampMin = "0.0", Units = "s"))
	float ToRecoverTime = 1.5f;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Blood;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Damage|UI", meta = (BindWidgetAnim))
	TObjectPtr<UWidgetAnimation> BloodFade;

private:
	FTimerHandle RecoverTimer;
};
