#pragma once

#include "Blueprint/UserWidget.h"
#include "BalanceWidget.generated.h"

UCLASS()
class UBalanceWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetBalance(int64 Balance);

protected:
	virtual void NativeOnInitialized() override;
};
