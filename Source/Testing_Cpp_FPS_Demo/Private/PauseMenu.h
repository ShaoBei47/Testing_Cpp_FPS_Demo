#pragma once

#include "CoreMinimal.h"
#include "LightingSettings.h"
#include "Scalability.h"
#include "Widgets/SCompoundWidget.h"

class UInputMappingContext;
class SScrollBox;
class SBox;

class SPauseMenu : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SPauseMenu) {}
		SLATE_EVENT(FSimpleDelegate, OnResume)
	SLATE_END_ARGS()

	static void LoadSettings(UInputMappingContext& Mappings);
	void Construct(const FArguments& Args, APlayerController* Owner, UInputMappingContext* Defaults, UInputMappingContext* Active);
	void CancelPreview();

private:
	enum class EPage { Home, Controls, Graphics };
	enum class EDialog { None, Capture, Swap, Discard, Display, Quit };

	struct FGraphics
	{
		EWindowMode::Type Mode;
		FIntPoint Size;
		Scalability::FQualityLevels Quality;
		bool VSync;
		float Limit;
		FMenuLighting Lighting;

		bool operator==(const FGraphics&) const = default;
	};

	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
	virtual FReply OnPreviewMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnMouseButtonDown(const FGeometry&, const FPointerEvent&) override;
	virtual void Tick(const FGeometry& Geometry, double Time, float DeltaTime) override;

	void Show(EPage Next);
	void Back();
	void Prompt(EDialog Next, FString Message, FString Accept = TEXT(""));
	void Dismiss();
	void Confirm();
	void Capture(FKey Key);
	void Apply();
	bool Dirty() const;
	void ReadGraphics();
	void SaveGraphics();
	void BuildGraphics();
	void BuildLighting();
	void AddRow(const FString& Label, TSharedRef<SWidget> Control);
	void Choice(const FString& Label, TFunction<FString()> Value, TFunction<void(int32)> Change, TAttribute<bool> Enabled = true);

	TWeakObjectPtr<APlayerController> Player;
	TWeakObjectPtr<UInputMappingContext> Original;
	TWeakObjectPtr<UInputMappingContext> Mappings;
	FSimpleDelegate Resume;
	EPage Page = EPage::Home;
	EDialog Dialog = EDialog::None;
	TSharedPtr<SBox> Body;
	TSharedPtr<SBox> Modal;
	TSharedPtr<SScrollBox> Rows;
	TArray<FKey> Keys;
	TArray<FKey> SavedKeys;
	int32 Editing = INDEX_NONE;
	int32 Conflict = INDEX_NONE;
	FGraphics SavedGraphics{};
	FGraphics Draft{};
	double Deadline = 0;
	FString Status;
};
