#include "PauseMenu.h"

#include "Brushes/SlateColorBrush.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/PlayerController.h"
#include "InputMappingContext.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	const FLinearColor Gold(1.f, .59f, .12f);
	const FLinearColor Ink(.012f, .021f, .029f, .98f);
	const FLinearColor Muted(.56f, .65f, .69f);
	const TCHAR* Section = TEXT("FPS.PlayerSettings");

	struct FBinding
	{
		const FKey& Default;
		const TCHAR* Name;
		const TCHAR* Label;
	};

	const FBinding Bindings[] = {
		{EKeys::W, TEXT("Forward"), TEXT("前进")}, {EKeys::S, TEXT("Back"), TEXT("后退")},
		{EKeys::A, TEXT("Left"), TEXT("向左移动")}, {EKeys::D, TEXT("Right"), TEXT("向右移动")},
		{EKeys::LeftShift, TEXT("Run"), TEXT("奔跑")}, {EKeys::RightMouseButton, TEXT("Aim"), TEXT("瞄准")},
		{EKeys::LeftMouseButton, TEXT("Fire"), TEXT("开火")}, {EKeys::R, TEXT("Reload"), TEXT("换弹")},
		{EKeys::E, TEXT("Interact"), TEXT("交互 / 长按修窗")}
	};

	bool CanBind(FKey Key)
	{
		return Key.IsValid() && Key.IsBindableToActions() && !Key.IsGamepadKey() && !Key.IsTouch() && !Key.IsAnalog()
			&& Key != EKeys::Escape && Key != EKeys::Tilde && Key != EKeys::F11;
	}

	void SetKeys(const UInputMappingContext& Defaults, UInputMappingContext& Active, const TArray<FKey>& Keys)
	{
		// 同一移动动作有四个方向。按原始按键定位，保留各自的轴交换与取反修饰器。
		const auto& Maps = Defaults.GetMappings();
		for (int32 Index = 0; Index < Maps.Num(); ++Index)
		{
			int32 Slot = MakeArrayView(Bindings).IndexOfByPredicate([&](const FBinding& B) { return B.Default == Maps[Index].Key; });
			if (Slot != INDEX_NONE) Active.GetMapping(Index).Key = Keys[Slot];
		}
	}

	TSharedRef<STextBlock> Label(const FString& Text, float Size = 18, FLinearColor Color = FLinearColor::White)
	{
		return SNew(STextBlock).Text(FText::FromString(Text)).ColorAndOpacity(Color)
			.Font(FCoreStyle::GetDefaultFontStyle("Bold", Size));
	}

	TSharedRef<SBorder> Panel(FLinearColor Color, FMargin Padding, TSharedRef<SWidget> Content)
	{
		return SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
			.BorderBackgroundColor(Color).Padding(Padding)[Content];
	}

	TSharedRef<SButton> Button(FString Text, TFunction<void()> Click, bool Primary = false)
	{
		static const FButtonStyle Normal = FButtonStyle()
			.SetNormal(FSlateColorBrush(FLinearColor(.052f, .078f, .095f)))
			.SetHovered(FSlateColorBrush(FLinearColor(.13f, .19f, .22f)))
			.SetPressed(FSlateColorBrush(FLinearColor(.09f, .13f, .16f)));
		static const FButtonStyle Highlight = FButtonStyle()
			.SetNormal(FSlateColorBrush(Gold))
			.SetHovered(FSlateColorBrush(FLinearColor(1.f, .76f, .32f)))
			.SetPressed(FSlateColorBrush(FLinearColor(.8f, .4f, .08f)));
		return SNew(SButton).ButtonStyle(Primary ? &Highlight : &Normal).IsFocusable(false)
			.ContentPadding(FMargin(15, 7)).HAlign(HAlign_Center).VAlign(VAlign_Center)
			.OnClicked_Lambda([Click] { Click(); return FReply::Handled(); })
			[Label(Text, 18, Primary ? Ink : FLinearColor::White)];
	}
}

void SPauseMenu::LoadSettings(UInputMappingContext& Active)
{
	const auto Lighting = FMenuLighting::Load();
	auto& Quality = UGameUserSettings::GetGameUserSettings()->ScalabilityQuality;
	Quality.GlobalIlluminationQuality = Lighting.GIQuality;
	Quality.ReflectionQuality = Lighting.ReflectionQuality;
	Scalability::SetQualityLevels(Quality);
	Lighting.ApplyMethods();

	TArray<FKey> Keys;
	for (const FBinding& Binding : Bindings)
	{
		FString Name;
		FKey Key = GConfig->GetString(Section, Binding.Name, Name, GGameUserSettingsIni) ? FKey(FName(*Name)) : Binding.Default;
		if (!CanBind(Key) || Keys.Contains(Key)) return;
		Keys.Add(Key);
	}
	SetKeys(Active, Active, Keys);
}

void SPauseMenu::Construct(const FArguments& Args, APlayerController* Owner, UInputMappingContext* Defaults, UInputMappingContext* Active)
{
	Player = Owner;
	Original = Defaults;
	Mappings = Active;
	Resume = Args._OnResume;
	ChildSlot
	[
		Panel(FLinearColor(.003f, .008f, .012f, .68f), 0,
			SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
			[
				SNew(SBox).WidthOverride(1280).HeightOverride(720)
				[
					SNew(SOverlay)
					+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)[SAssignNew(Body, SBox)]
					+ SOverlay::Slot()[SAssignNew(Modal, SBox).Visibility(EVisibility::Collapsed)]
				]
			])
	];
	Show(EPage::Home);
}

void SPauseMenu::Show(EPage Next)
{
	Page = Next;
	Status.Reset();
	const bool Home = Page == EPage::Home;
	const bool Controls = Page == EPage::Controls;
	const FString Title = Home ? TEXT("游戏暂停") : Controls ? TEXT("操作设置") : TEXT("画面设置");
	auto Content = SNew(SVerticalBox);
	Content->AddSlot().AutoHeight()[Label(TEXT("SERVICE DEPOT     /     维修站"), 14, Gold)];
	Content->AddSlot().AutoHeight().Padding(0, 6, 0, 20)[Label(Title, 32)];
	Body->SetWidthOverride(Home ? 440 : 840);
	Body->SetHeightOverride(Home ? 480 : 668);
	Body->SetContent(Panel(Gold, FMargin(0, 4, 0, 0), Panel(Ink, FMargin(34, 26), Content)));
	Rows.Reset();
	if (Home)
	{
		Content->AddSlot().FillHeight(1).Padding(0, 4)[Button(TEXT("继续游戏"), [this] { Back(); }, true)];
		Content->AddSlot().FillHeight(1).Padding(0, 4)[Button(TEXT("操作设置"), [this] { Show(EPage::Controls); })];
		Content->AddSlot().FillHeight(1).Padding(0, 4)[Button(TEXT("画面设置"), [this] { Show(EPage::Graphics); })];
		Content->AddSlot().FillHeight(1).Padding(0, 4)[Button(TEXT("退出游戏"), [this] {
			Prompt(EDialog::Quit, TEXT("本局进度将丢失，确定退出游戏？"), TEXT("退出游戏"));
		})];
		Content->AddSlot().AutoHeight().Padding(0, 18, 0, 0)[Label(TEXT("ESC    返回游戏"), 14, Muted)];
		return;
	}

	auto StatusText = Label(TEXT(""), 15, Muted);
	StatusText->SetText(TAttribute<FText>::CreateLambda([this] {
		if (!Status.IsEmpty()) return FText::FromString(Status);
		if (Dirty()) return FText::FromString(TEXT("有未应用的更改"));
		return FText::FromString(Page == EPage::Controls ? TEXT("点击键位后按下新键，Esc 取消录入") : TEXT("滚动查看更多选项，切换显示模式后有 15 秒确认时间"));
	}));
	Content->AddSlot().AutoHeight().Padding(0, 0, 0, 10)[StatusText];
	Content->AddSlot().FillHeight(1)[SAssignNew(Rows, SScrollBox)];
	auto Footer = SNew(SHorizontalBox);
	Content->AddSlot().AutoHeight().Padding(0, 16, 0, 0)[Footer];
	Footer->AddSlot().AutoWidth()[Button(TEXT("返回   Esc"), [this] { Back(); })];
	Footer->AddSlot().FillWidth(1)[SNullWidget::NullWidget];
	if (Controls)
	{
		Keys.Reset();
		SavedKeys.Reset();
		for (const auto& Binding : Bindings)
		{
			const int32 Index = Original->GetMappings().IndexOfByPredicate([&](const auto& M) { return M.Key == Binding.Default; });
			if (Index == INDEX_NONE)
			{
				Status = TEXT("未找到默认键位，请检查输入映射");
				return;
			}
			int32 Slot = Keys.Add(Mappings->GetMapping(Index).Key);
			auto KeyButton = Button(TEXT(""), [this, Slot] {
				Editing = Slot;
				Prompt(EDialog::Capture, FString::Printf(TEXT("为「%s」按下新键"), Bindings[Slot].Label));
			});
			auto Text = Label(TEXT(""), 17, Gold);
			Text->SetText(TAttribute<FText>::CreateLambda([this, Slot] { return Keys[Slot].GetDisplayName(); }));
			KeyButton->SetContent(Text);
			AddRow(Binding.Label, KeyButton);
		}
		SavedKeys = Keys;
		Footer->AddSlot().AutoWidth().Padding(0, 0, 12, 0)[Button(TEXT("恢复默认键位"), [this] {
			for (int32 i = 0; i < UE_ARRAY_COUNT(Bindings); ++i) Keys[i] = Bindings[i].Default;
			Status.Reset();
		})];
	}
	else
	{
		ReadGraphics();
		BuildGraphics();
	}
	Footer->AddSlot().AutoWidth()[Button(TEXT("    应用    "), [this] { Apply(); }, true)];
}

void SPauseMenu::AddRow(const FString& Name, TSharedRef<SWidget> Control)
{
	Rows->AddSlot().Padding(0, 0, 6, 3)
	[
		Panel(FLinearColor(.024f, .039f, .05f), FMargin(18, 2, 4, 2),
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().VAlign(VAlign_Center)[Label(Name, 17)]
			+ SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(316).HeightOverride(37)[Control]])
	];
}

bool SPauseMenu::Dirty() const
{
	if (Page == EPage::Graphics) return Draft != SavedGraphics;
	return Page == EPage::Controls && Keys != SavedKeys;
}

void SPauseMenu::Prompt(EDialog Next, FString Message, FString Accept)
{
	Dialog = Next;
	auto Box = SNew(SVerticalBox);
	Box->AddSlot().AutoHeight()[Label(Message, 21)];
	auto Hint = Label(TEXT("Esc  取消"), 16, Muted);
	if (Next == EDialog::Display)
	{
		Hint->SetText(TAttribute<FText>::CreateLambda([this] {
			return FText::FromString(FString::Printf(TEXT("%d 秒后自动还原    /    Esc  立即还原"),
				FMath::Max(0, FMath::CeilToInt(Deadline - FPlatformTime::Seconds()))));
		}));
	}
	else if (Next == EDialog::Capture)
	{
		Hint->SetText(FText::FromString(TEXT("键盘或鼠标按键    /    Esc  取消")));
	}
	Box->AddSlot().AutoHeight().Padding(0, 14, 0, 0)[Hint];
	if (!Accept.IsEmpty())
	{
		Box->AddSlot().AutoHeight().Padding(0, 28, 0, 0)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().Padding(0, 0, 8, 0)[Button(Next == EDialog::Display ? TEXT("还原") : TEXT("取消"), [this] { Dismiss(); }, true)]
			+ SHorizontalBox::Slot()[Button(Accept, [this] { Confirm(); })]
		];
	}
	Modal->SetContent(Panel(FLinearColor(0, 0, 0, .78f), 0,
		SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Center)
		[SNew(SBox).MinDesiredWidth(500)[Panel(Ink, 36, Box)]]));
	Modal->SetVisibility(EVisibility::Visible);
}

void SPauseMenu::CancelPreview()
{
	if (Dialog != EDialog::Display) return;
	UGameUserSettings* Settings = UGameUserSettings::GetGameUserSettings();
	Settings->RevertVideoMode();
	Settings->ScalabilityQuality = SavedGraphics.Quality;
	Settings->ApplyResolutionSettings(false);
	Draft.Mode = SavedGraphics.Mode;
	Draft.Size = SavedGraphics.Size;
	Status = TEXT("已还原显示模式和分辨率");
}

void SPauseMenu::Dismiss()
{
	CancelPreview();
	Dialog = EDialog::None;
	Modal->SetVisibility(EVisibility::Collapsed);
}

void SPauseMenu::Confirm()
{
	const EDialog Action = Dialog;
	Dialog = EDialog::None;
	Modal->SetVisibility(EVisibility::Collapsed);
	switch (Action)
	{
	case EDialog::Swap:
		Keys.Swap(Editing, Conflict);
		break;
	case EDialog::Discard:
		Show(EPage::Home);
		break;
	case EDialog::Display:
		UGameUserSettings::GetGameUserSettings()->ConfirmVideoMode();
		SaveGraphics();
		break;
	case EDialog::Quit:
		UKismetSystemLibrary::QuitGame(Player.Get(), Player.Get(), EQuitPreference::Quit, false);
		break;
	default:
		break;
	}
}

void SPauseMenu::Back()
{
	if (Dialog != EDialog::None) Dismiss();
	else if (Page == EPage::Home) Resume.ExecuteIfBound();
	else if (Dirty()) Prompt(EDialog::Discard, TEXT("放弃本页尚未应用的更改？"), TEXT("放弃更改"));
	else Show(EPage::Home);
}

void SPauseMenu::Capture(FKey Key)
{
	Dismiss();
	Status.Reset();
	if (!CanBind(Key))
	{
		Status = TEXT("该键不可绑定，请选择其他按键");
		return;
	}
	Conflict = Keys.IndexOfByKey(Key);
	if (Conflict == Editing) return;
	if (Conflict == INDEX_NONE) Keys[Editing] = Key;
	else Prompt(EDialog::Swap, FString::Printf(TEXT("「%s」已使用此键，与「%s」交换？"),
		Bindings[Conflict].Label, Bindings[Editing].Label), TEXT("交换键位"));
}

FReply SPauseMenu::OnKeyDown(const FGeometry&, const FKeyEvent& Event)
{
	if (!Event.IsRepeat())
	{
		if (Event.GetKey() == EKeys::Escape) Back();
		else if (Dialog == EDialog::Capture) Capture(Event.GetKey());
		else if (Dialog != EDialog::None && Event.GetKey() == EKeys::Enter) Dismiss();
	}
	return FReply::Handled();
}

FReply SPauseMenu::OnPreviewMouseButtonDown(const FGeometry&, const FPointerEvent& Event)
{
	if (Dialog != EDialog::Capture) return FReply::Unhandled();
	Capture(Event.GetEffectingButton());
	return FReply::Handled();
}

FReply SPauseMenu::OnMouseButtonDown(const FGeometry&, const FPointerEvent&)
{
	return FReply::Handled().SetUserFocus(AsShared());
}

void SPauseMenu::Tick(const FGeometry& Geometry, double Time, float DeltaTime)
{
	SCompoundWidget::Tick(Geometry, Time, DeltaTime);
	if (Dialog == EDialog::Display && FPlatformTime::Seconds() >= Deadline) Dismiss();
}

void SPauseMenu::Apply()
{
	if (!Dirty()) return;
	if (Page == EPage::Controls)
	{
		SetKeys(*Original, *Mappings, Keys);
		SavedKeys = Keys;
		for (int32 i = 0; i < Keys.Num(); ++i)
		{
			GConfig->SetString(Section, Bindings[i].Name, *Keys[i].ToString(), GGameUserSettingsIni);
		}
		GConfig->Flush(false, GGameUserSettingsIni);
		Status = TEXT("键位已应用并保存");
	}
	else if (Draft.Mode != SavedGraphics.Mode || Draft.Size != SavedGraphics.Size)
	{
		// 仅试用显示设置，用户确认前不写入磁盘。暂停期间倒计时使用真实时间。
		UGameUserSettings* Settings = UGameUserSettings::GetGameUserSettings();
		Settings->ConfirmVideoMode();
		Settings->SetFullscreenMode(Draft.Mode);
		Settings->SetScreenResolution(Draft.Size);
		Settings->ApplyResolutionSettings(false);
		Deadline = FPlatformTime::Seconds() + 15.0;
		Prompt(EDialog::Display, TEXT("保留新的显示设置？"), TEXT("保留并应用"));
	}
	else SaveGraphics();
}

void SPauseMenu::ReadGraphics()
{
	auto* Settings = UGameUserSettings::GetGameUserSettings();
	Draft.Mode = Settings->GetFullscreenMode();
	Draft.Size = Settings->GetScreenResolution();
	Draft.Quality = Settings->ScalabilityQuality;
	Draft.VSync = Settings->IsVSyncEnabled();
	Draft.Limit = Settings->GetFrameRateLimit();
	Draft.Lighting = FMenuLighting::Load();
	SavedGraphics = Draft;
}

void SPauseMenu::SaveGraphics()
{
	auto* Settings = UGameUserSettings::GetGameUserSettings();
	Draft.Quality.GlobalIlluminationQuality = Draft.Lighting.GIQuality;
	Draft.Quality.ReflectionQuality = Draft.Lighting.ReflectionQuality;
	Settings->ScalabilityQuality = Draft.Quality;
	if (Draft.Quality.ResolutionQuality > 0) Settings->SetResolutionScaleValueEx(Draft.Quality.ResolutionQuality);
	Settings->SetVSyncEnabled(Draft.VSync);
	Settings->SetFrameRateLimit(Draft.Limit);
	Settings->ApplyNonResolutionSettings();
	Draft.Lighting.ApplyMethods();
	Draft.Lighting.Save();
	Settings->SaveSettings();
	ReadGraphics();
	Status = TEXT("画面设置已应用并保存");
}

void SPauseMenu::Choice(const FString& Name, TFunction<FString()> Value, TFunction<void(int32)> Change, TAttribute<bool> Enabled)
{
	auto Text = Label(TEXT(""), 17, Gold);
	Text->SetText(TAttribute<FText>::CreateLambda([Value] { return FText::FromString(Value()); }));
	auto Selector = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth()[Button(TEXT("<"), [this, Change] { Status.Reset(); Change(-1); })]
		+ SHorizontalBox::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)[Text]
		+ SHorizontalBox::Slot().AutoWidth()[Button(TEXT(">"), [this, Change] { Status.Reset(); Change(1); })];
	Selector->SetEnabled(Enabled);
	AddRow(Name, Selector);
}

namespace
{
	const TCHAR* QualityNames[] = {TEXT("低"), TEXT("中"), TEXT("高"), TEXT("极高"), TEXT("影视级")};
	struct FQualityOption
	{
		const TCHAR* Name;
		int32 Scalability::FQualityLevels::* Field;
	};
	const FQualityOption QualityOptions[] = {
		{TEXT("阴影"), &Scalability::FQualityLevels::ShadowQuality},
		{TEXT("抗锯齿"), &Scalability::FQualityLevels::AntiAliasingQuality},
		{TEXT("纹理"), &Scalability::FQualityLevels::TextureQuality},
		{TEXT("特效"), &Scalability::FQualityLevels::EffectsQuality},
		{TEXT("后处理"), &Scalability::FQualityLevels::PostProcessQuality},
		{TEXT("视距"), &Scalability::FQualityLevels::ViewDistanceQuality},
		{TEXT("着色质量"), &Scalability::FQualityLevels::ShadingQuality}
	};

	int32 Preset(const Scalability::FQualityLevels& Quality, const FMenuLighting& Lighting)
	{
		for (auto Option : QualityOptions)
		{
			if (Quality.*Option.Field != Quality.ShadowQuality) return INDEX_NONE;
		}
		if (Quality.ShadowQuality > 3 || Lighting != Lighting.WithPreset(Quality.ShadowQuality)) return INDEX_NONE;
		return Quality.ShadowQuality;
	}

	int32 NextPreset(int32 Level, int32 Direction, int32 Count = 4)
	{
		if (Level == INDEX_NONE) return Direction > 0 ? 0 : Count - 1;
		return (Level + Direction + Count) % Count;
	}

	template<typename T>
	T NextValue(const TArray<T>& List, T Current, int32 Direction)
	{
		const int32 Index = List.IndexOfByKey(Current);
		if (Index == INDEX_NONE) return Direction > 0 ? List[0] : List.Last();
		return List[(Index + Direction + List.Num()) % List.Num()];
	}
}

void SPauseMenu::BuildGraphics()
{
	const bool Standalone = !GIsEditor;
	const FIntPoint Desktop = UGameUserSettings::GetGameUserSettings()->GetDesktopResolution();
	Choice(TEXT("显示模式"), [this] {
		if (Draft.Mode == EWindowMode::Windowed) return TEXT("窗口化");
		if (Draft.Mode == EWindowMode::WindowedFullscreen) return TEXT("全屏窗口化");
		return TEXT("全屏");
	}, [this, Desktop](int32 D) {
		Draft.Mode = EWindowMode::Type((int32(Draft.Mode) + D + 3) % 3);
		if (Draft.Mode == SavedGraphics.Mode) Draft.Size = SavedGraphics.Size;
		else if (Draft.Mode != EWindowMode::Windowed) Draft.Size = Desktop;
		else
		{
			TArray<FIntPoint> Sizes;
			UKismetSystemLibrary::GetConvenientWindowedResolutions(Sizes);
			if (!Sizes.IsEmpty()) Draft.Size = Sizes[0];
		}
	}, Standalone);
	Choice(Standalone ? TEXT("分辨率") : TEXT("分辨率（独立运行时可调）"), [this, Desktop] {
		const bool Borderless = Draft.Mode == EWindowMode::WindowedFullscreen;
		const FIntPoint Size = Borderless ? Desktop : Draft.Size;
		return FString::Printf(TEXT("%d × %d%s"), Size.X, Size.Y, Borderless ? TEXT("  桌面") : TEXT(""));
	}, [this, Desktop](int32 D) {
		TArray<FIntPoint> Sizes;
		if (Draft.Mode == EWindowMode::Windowed)
		{
			for (FIntPoint Size : { FIntPoint(1280, 720), FIntPoint(1366, 768), FIntPoint(1600, 900),
				FIntPoint(1920, 1080), FIntPoint(1920, 1200), FIntPoint(2560, 1440), FIntPoint(3440, 1440) })
			{
				if (Size.X < Desktop.X && Size.Y < Desktop.Y) Sizes.Add(Size);
			}
			if (Sizes.Num() < 2) UKismetSystemLibrary::GetConvenientWindowedResolutions(Sizes);
		}
		else UKismetSystemLibrary::GetSupportedFullscreenResolutions(Sizes);
		if (Sizes.IsEmpty()) return;
		Sizes.AddUnique(Draft.Size);
		if (Draft.Mode == SavedGraphics.Mode) Sizes.AddUnique(SavedGraphics.Size);
		Sizes.Sort([](FIntPoint A, FIntPoint B) { return A.X == B.X ? A.Y < B.Y : A.X < B.X; });
		Draft.Size = NextValue(Sizes, Draft.Size, D);
	}, TAttribute<bool>::CreateLambda([this, Standalone] { return Standalone && Draft.Mode != EWindowMode::WindowedFullscreen; }));
	Choice(TEXT("渲染比例"), [this] {
		float Scale = Draft.Quality.ResolutionQuality;
		return Scale > 0 ? FString::Printf(TEXT("%.0f%%"), Scale) : FString(TEXT("引擎默认"));
	}, [this](int32 D) {
		static const TArray<float> Scales = {0, 50, 60, 67, 75, 80, 90, 100};
		Draft.Quality.ResolutionQuality = NextValue(Scales, Draft.Quality.ResolutionQuality, D);
	});
	Choice(TEXT("垂直同步"), [this] { return Draft.VSync ? TEXT("开") : TEXT("关"); },
		[this](int32) { Draft.VSync = !Draft.VSync; });
	Choice(TEXT("帧率上限"), [this] {
		return Draft.Limit > 0 ? FString::Printf(TEXT("%.0f FPS"), Draft.Limit) : FString(TEXT("不限"));
	}, [this](int32 D) {
		static const TArray<float> Limits = {0, 30, 60, 90, 120, 144, 165, 240};
		Draft.Limit = NextValue(Limits, Draft.Limit, D);
	});
	Choice(TEXT("整体画质预设"), [this] {
		const int32 Level = Preset(Draft.Quality, Draft.Lighting);
		return Level < 0 ? TEXT("自定义") : QualityNames[Level];
	}, [this](int32 D) {
		const int32 Level = NextPreset(Preset(Draft.Quality, Draft.Lighting), D);
		for (auto Option : QualityOptions) Draft.Quality.*Option.Field = Level;
		Draft.Lighting = Draft.Lighting.WithPreset(Level);
	});
	BuildLighting();
	Rows->AddSlot().Padding(0, 10, 0, 6)[Label(TEXT("其他画质"), 15, Gold)];
	for (auto Option : QualityOptions)
	{
		Choice(Option.Name, [this, Option] { return QualityNames[Draft.Quality.*Option.Field]; },
			[this, Option](int32 D) {
				int32& Level = Draft.Quality.*Option.Field;
				Level = (Level + D + 4) % 4;
			});
	}
}

void SPauseMenu::BuildLighting()
{
	using Light = FMenuLighting;
	Rows->AddSlot().Padding(0, 12, 0, 6)[Label(TEXT("光照与反射"), 15, Gold)];
	Choice(TEXT("光照预设"), [this] {
		const int32 Level = Draft.Lighting.PresetLevel();
		return Level < 0 ? TEXT("自定义") : QualityNames[Level];
	}, [this](int32 D) {
		const int32 Next = NextPreset(Draft.Lighting.PresetLevel(), D, Light::SupportsLumen() ? 4 : 3);
		Draft.Lighting = Draft.Lighting.WithPreset(Next);
	});
	Choice(TEXT("动态全局光照"), [this] {
		if (Draft.Lighting.GI == Light::Off) return TEXT("关闭");
		return Draft.Lighting.GIQuality == 1 ? TEXT("Lumen Lite") : TEXT("Lumen");
	}, [this](int32) {
		auto& L = Draft.Lighting;
		L.GI = L.GI == Light::Off ? Light::Lumen : Light::Off;
		if (L.GI == Light::Off && L.Reflection == Light::Lumen) Status = TEXT("全局光照已关闭，反射已切换为 SSR");
		L.Normalize();
	}, Light::SupportsLumen());
	Choice(TEXT("全局光照质量"), [this] {
		return Draft.Lighting.GI == Light::Off ? TEXT("已关闭") : QualityNames[Draft.Lighting.GIQuality];
	}, [this](int32 D) {
		auto& L = Draft.Lighting;
		static const TArray<int32> Levels = {1, 2, 3};
		L.GIQuality = NextValue(Levels, L.GIQuality, D);
		L.Normalize();
	}, TAttribute<bool>::CreateLambda([this] { return Draft.Lighting.GI != Light::Off; }));
	Choice(TEXT("动态反射"), [this] {
		if (Draft.Lighting.Reflection == Light::Off) return TEXT("关闭");
		return Draft.Lighting.Reflection == Light::Lumen ? TEXT("Lumen") : TEXT("屏幕空间 SSR");
	}, [this](int32 D) {
		auto& L = Draft.Lighting;
		TArray<int32> Methods = {Light::Off, Light::SSR};
		if (L.GI == Light::Lumen) Methods.Add(Light::Lumen);
		L.Reflection = NextValue(Methods, L.Reflection, D);
		L.Normalize();
	});
	Choice(TEXT("反射质量"), [this] {
		return Draft.Lighting.Reflection == Light::Off ? TEXT("已关闭") : QualityNames[Draft.Lighting.ReflectionQuality];
	}, [this](int32 D) {
		auto& L = Draft.Lighting;
		static const TArray<int32> LumenLevels = {2, 3};
		static const TArray<int32> ScreenLevels = {0, 1, 2};
		L.ReflectionQuality = NextValue(L.Reflection == Light::Lumen ? LumenLevels : ScreenLevels, L.ReflectionQuality, D);
	}, TAttribute<bool>::CreateLambda([this] { return Draft.Lighting.Reflection != Light::Off; }));
	Choice(TEXT("Lumen 硬件光线追踪"), [this] {
		if (!Light::SupportsHardwareRT()) return TEXT("设备不支持");
		if (Draft.Lighting.GI != Light::Lumen) return TEXT("需 Lumen 全局光照");
		return Draft.Lighting.HardwareRT ? TEXT("开") : TEXT("关（软件追踪）");
	}, [this](int32) {
		Draft.Lighting.HardwareRT = !Draft.Lighting.HardwareRT;
		Draft.Lighting.Normalize();
	}, TAttribute<bool>::CreateLambda([this] { return Light::SupportsHardwareRT() && Draft.Lighting.GI == Light::Lumen; }));
	Choice(TEXT("反射光照模式"), [this] {
		const auto& L = Draft.Lighting;
		if (L.GI == Light::Off || !L.HardwareRT) return TEXT("需硬件光追");
		if (L.Reflection != Light::Lumen) return TEXT("需 Lumen 反射");
		if (L.GIQuality != 3) return TEXT("表面缓存（需极高 GI）");
		if (!L.CanUseHitLighting()) return TEXT("仅支持表面缓存");
		return L.HitLighting ? TEXT("命中点光照") : TEXT("表面缓存");
	}, [this](int32) {
		Draft.Lighting.HitLighting = !Draft.Lighting.HitLighting;
		if (Draft.Lighting.HitLighting) Status = TEXT("命中点光照会重新计算反射处的光照，显卡开销较高");
	}, TAttribute<bool>::CreateLambda([this] { return Draft.Lighting.CanUseHitLighting(); }));
	Rows->AddSlot().Padding(0, 2, 0, 5)[Label(Light::SupportsLumen()
		? TEXT("中档全局光照使用 Lumen Lite。切换预设会保留硬件光追偏好。")
		: TEXT("当前渲染环境不支持 Lumen，已关闭全局光照，仍可使用 SSR。"), 13, Muted)];
}
