#include "BalanceWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/TextBlock.h"

void UBalanceWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>();
	Label->SetShadowOffset(FVector2D(1.5f, 1.5f));
	Label->SetShadowColorAndOpacity(FLinearColor::Black);
	WidgetTree->RootWidget = Label;
	SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UBalanceWidget::SetBalance(int64 Balance)
{
	CastChecked<UTextBlock>(GetRootWidget())->SetText(FText::Format(
		NSLOCTEXT("Economy", "Balance", "$ {0}"), FText::AsNumber(Balance)));
}
