#pragma once

#include "CoreMinimal.h"

struct FMenuLighting
{
	// 与 UE 的动态全局光照和反射方式控制台变量取值一致。
	enum EMethod : int32 { Off = 0, Lumen = 1, SSR = 2 };
	int32 GI = Lumen;
	int32 Reflection = SSR;
	int32 GIQuality = 1;
	int32 ReflectionQuality = 1;
	bool HardwareRT = false;
	bool HitLighting = false;

	bool operator==(const FMenuLighting&) const = default;
	static bool SupportsLumen();
	static bool SupportsHardwareRT();
	bool CanUseHitLighting() const;
	FMenuLighting WithPreset(int32 Level) const;
	int32 PresetLevel() const;
	void Normalize();
	static FMenuLighting Load();
	void Save() const;
	void ApplyMethods() const;
};
