#include "BloodUI.h"
#include "Components/Image.h"
#include "Engine/World.h"

void UBloodUI::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(ESlateVisibility::HitTestInvisible);
	Blood->SetRenderOpacity(0.0f);
}

void UBloodUI::NativeDestruct()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RecoverTimer);
	}
	StopAnimation(BloodFade);
	Super::NativeDestruct();
}

void UBloodUI::ShowBlood()
{
	StopAnimation(BloodFade);
	Blood->SetRenderOpacity(0.4f);

	FTimerManager& TimerManager = GetWorld()->GetTimerManager();
	TimerManager.ClearTimer(RecoverTimer);
	if (ToRecoverTime > 0.0f)
	{
		// 复用同一个句柄，让连续受击始终从最后一次开始计时。
		TimerManager.SetTimer(RecoverTimer, this, &UBloodUI::BloodFadeAnim, ToRecoverTime, false);
	}
	else
	{
		BloodFadeAnim();
	}
}
