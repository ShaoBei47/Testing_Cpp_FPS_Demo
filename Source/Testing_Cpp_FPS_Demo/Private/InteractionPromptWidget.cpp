#include "InteractionPromptWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"

void UInteractionPromptWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	UVerticalBox* Panel = WidgetTree->ConstructWidget<UVerticalBox>();
	WidgetTree->RootWidget = Panel;

	// 占用和余额相同的一行文字高度，保留原有提示位置和 DPI 缩放。
	UTextBlock* BalanceSpace = WidgetTree->ConstructWidget<UTextBlock>();
	BalanceSpace->SetText(FText::AsNumber(0));
	BalanceSpace->SetVisibility(ESlateVisibility::Hidden);
	Panel->AddChildToVerticalBox(BalanceSpace)->SetPadding(FMargin(0, 5, 0, 0));

	UBorder* Background = WidgetTree->ConstructWidget<UBorder>();
	Background->SetBrushColor(FLinearColor(0.01f, 0.02f, 0.03f, 0.75f));
	Background->SetPadding(FMargin(10, 0, 10, 5));
	Panel->AddChildToVerticalBox(Background);
	Prompt = WidgetTree->ConstructWidget<UTextBlock>();
	Prompt->SetShadowOffset(FVector2D(1.5f, 1.5f));
	Prompt->SetShadowColorAndOpacity(FLinearColor::Black);
	Prompt->SetColorAndOpacity(FLinearColor(1.f, 0.8f, 0.25f));
	Background->SetContent(Prompt);
	SetVisibility(ESlateVisibility::Collapsed);
}

void UInteractionPromptWidget::SetPrompt(const FText& Text, bool bHold, FKey Key)
{
	const FText Message = Text.IsEmpty() ? FText::GetEmpty()
		: FText::Format(bHold
			? NSLOCTEXT("Interaction", "HoldBinding", "按住 {0} {1}")
			: NSLOCTEXT("Interaction", "PressBinding", "[{0}] {1}"), Key.GetDisplayName(), Text);
	if (!Prompt->GetText().EqualTo(Message))
	{
		Prompt->SetText(Message);
		SetVisibility(Text.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
}
