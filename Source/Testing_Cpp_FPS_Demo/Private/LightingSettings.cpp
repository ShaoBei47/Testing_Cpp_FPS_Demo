#include "LightingSettings.h"

#include "RenderResource.h"
#include "RenderUtils.h"
#include "RHI.h"

namespace
{
	const TCHAR* LightingSection = TEXT("FPS.PlayerSettings");

	void SetRendererOption(const TCHAR* Name, int32 Value)
	{
		// 项目默认值优先于普通 GameSetting。保留控制台和命令行的调试覆盖。
		if (IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(Name))
		{
			Variable->Set(Value, ECVF_SetByGameOverride);
		}
	}
}

bool FMenuLighting::SupportsLumen()
{
	return DoesPlatformSupportLumenGI(GMaxRHIShaderPlatform);
}

bool FMenuLighting::SupportsHardwareRT()
{
	return SupportsLumen() && GetRayTracingMode() == ERayTracingMode::Dynamic
		&& (GRHISupportsInlineRayTracing || (GRHISupportsRayTracingShaders && GRHISupportsRayTracingDispatchIndirect));
}

bool FMenuLighting::CanUseHitLighting() const
{
	// UE 5.8 仅在极高 GI 档启用 HitLighting.Allowed。
	return HardwareRT && GIQuality == 3 && Reflection == Lumen
		&& GRHISupportsRayTracingShaders && GRHISupportsRayTracingDispatchIndirect;
}

FMenuLighting FMenuLighting::WithPreset(int32 Level) const
{
	// 预设只改变全局光照与反射。关闭全局光照时保留玩家的硬件光追偏好。
	FMenuLighting Result = *this;
	Result.GI = Level == 0 ? Off : Lumen;
	Result.GIQuality = Level;
	Result.Reflection = Level == 3 ? Lumen : SSR;
	Result.ReflectionQuality = Level;
	Result.Normalize();
	return Result;
}

int32 FMenuLighting::PresetLevel() const
{
	for (int32 Level = 0; Level <= 3; ++Level)
	{
		if (*this == WithPreset(Level)) return Level;
	}
	return INDEX_NONE;
}

void FMenuLighting::Normalize()
{
	// 旧版屏幕空间全局光照及未知方式迁移到中档 Lumen Lite。
	if (GI != Off && GI != Lumen)
	{
		GI = Lumen;
		GIQuality = 1;
	}
	if (!SupportsLumen()) GI = Off;
	GIQuality = GI == Off ? 0 : FMath::Clamp(GIQuality, 1, 3);
	if (Reflection < Off || Reflection > SSR || (Reflection == Lumen && GI == Off)) Reflection = SSR;
	if (Reflection == Off) ReflectionQuality = 0;
	else if (Reflection == Lumen) ReflectionQuality = FMath::Clamp(ReflectionQuality, 2, 3);
	else ReflectionQuality = FMath::Clamp(ReflectionQuality, 0, 2);
	HardwareRT = HardwareRT && SupportsHardwareRT();
	HitLighting = HitLighting && CanUseHitLighting();
}

FMenuLighting FMenuLighting::Load()
{
	FMenuLighting Result;
	GConfig->GetInt(LightingSection, TEXT("GIMethod"), Result.GI, GGameUserSettingsIni);
	GConfig->GetInt(LightingSection, TEXT("ReflectionMethod"), Result.Reflection, GGameUserSettingsIni);
	GConfig->GetInt(LightingSection, TEXT("GIQuality"), Result.GIQuality, GGameUserSettingsIni);
	GConfig->GetInt(LightingSection, TEXT("ReflectionQuality"), Result.ReflectionQuality, GGameUserSettingsIni);
	GConfig->GetBool(LightingSection, TEXT("RayTracing"), Result.HardwareRT, GGameUserSettingsIni);
	GConfig->GetBool(LightingSection, TEXT("ReflectionHitLighting"), Result.HitLighting, GGameUserSettingsIni);
	Result.Normalize();
	return Result;
}

void FMenuLighting::Save() const
{
	GConfig->SetInt(LightingSection, TEXT("GIMethod"), GI, GGameUserSettingsIni);
	GConfig->SetInt(LightingSection, TEXT("ReflectionMethod"), Reflection, GGameUserSettingsIni);
	GConfig->SetInt(LightingSection, TEXT("GIQuality"), GIQuality, GGameUserSettingsIni);
	GConfig->SetInt(LightingSection, TEXT("ReflectionQuality"), ReflectionQuality, GGameUserSettingsIni);
	GConfig->SetBool(LightingSection, TEXT("RayTracing"), HardwareRT, GGameUserSettingsIni);
	GConfig->SetBool(LightingSection, TEXT("ReflectionHitLighting"), HitLighting, GGameUserSettingsIni);
}

void FMenuLighting::ApplyMethods() const
{
	SetRendererOption(TEXT("r.DynamicGlobalIlluminationMethod"), GI);
	SetRendererOption(TEXT("r.ReflectionMethod"), Reflection);
	if (SupportsHardwareRT())
	{
		SetRendererOption(TEXT("r.RayTracing.Enable"), HardwareRT && GI == Lumen);
		SetRendererOption(TEXT("r.Lumen.HardwareRayTracing.LightingMode"), HitLighting ? 2 : 0);
	}
}
