#include "BalanceWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"

void UBalanceWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	UBorder* Background = WidgetTree->ConstructWidget<UBorder>();
	Background->SetBrushColor(FLinearColor(0.01f, 0.02f, 0.03f, 0.75f));
	Background->SetPadding(FMargin(10, 5));
	WidgetTree->RootWidget = Background;
	UVerticalBox* Panel = WidgetTree->ConstructWidget<UVerticalBox>();
	Background->SetContent(Panel);
	Label = WidgetTree->ConstructWidget<UTextBlock>();
	Prompt = WidgetTree->ConstructWidget<UTextBlock>();
	for (UTextBlock* Row : {Label.Get(), Prompt.Get()})
	{
		Row->SetShadowOffset(FVector2D(1.5f, 1.5f));
		Row->SetShadowColorAndOpacity(FLinearColor::Black);
		Panel->AddChildToVerticalBox(Row);
	}
	Prompt->SetVisibility(ESlateVisibility::Collapsed);
	Prompt->SetColorAndOpacity(FLinearColor(1.f, 0.8f, 0.25f));
	SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UBalanceWidget::SetBalance(int64 Balance)
{
	Label->SetText(FText::Format(
		NSLOCTEXT("Economy", "Balance", "$ {0}"), FText::AsNumber(Balance)));
}

void UBalanceWidget::SetPrompt(const FText& Text)
{
	const FText Message = Text.IsEmpty() ? FText::GetEmpty()
		: FText::Format(NSLOCTEXT("Economy", "Interact", "[E] {0}"), Text);
	if (!Prompt->GetText().EqualTo(Message))
	{
		Prompt->SetText(Message);
		Prompt->SetVisibility(Text.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
}
