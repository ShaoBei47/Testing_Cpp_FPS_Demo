#pragma once

#include "Blueprint/UserWidget.h"
#include "BalanceWidget.generated.h"

class UTextBlock;

UCLASS()
class UBalanceWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetBalance(int64 Balance);
	void SetPrompt(const FText& Text);

protected:
	virtual void NativeOnInitialized() override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Label;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Prompt;
};
