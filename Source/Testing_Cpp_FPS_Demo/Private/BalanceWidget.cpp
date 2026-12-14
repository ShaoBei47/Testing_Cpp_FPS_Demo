#include "BalanceWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"

void UBalanceWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	UBorder* Background = WidgetTree->ConstructWidget<UBorder>();
	Background->SetBrushColor(FLinearColor(0.01f, 0.02f, 0.03f, 0.75f));
	Background->SetPadding(FMargin(10, 5));
	WidgetTree->RootWidget = Background;
	Label = WidgetTree->ConstructWidget<UTextBlock>();
	Label->SetShadowOffset(FVector2D(1.5f, 1.5f));
	Label->SetShadowColorAndOpacity(FLinearColor::Black);
	Background->SetContent(Label);
	SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UBalanceWidget::SetBalance(int64 Balance)
{
	Label->SetText(FText::Format(
		NSLOCTEXT("Economy", "Balance", "$ {0}"), FText::AsNumber(Balance)));
}
