# 开发交接

更新时间 `2026-11-25`。第一人称射线检测和按材质播放命中粒子、音效及弹孔的阶段已完成。下一阶段开发换弹系统。

## 实现与工作树

- 当前 C++ 和配置基线为 `5b9a225`。`AMyCharacter::GetShotView()` 提供射线起点和方向，`AWeaponBase::FireOneShot()` 和 `FireTracing()` 接通单发与连发的检测入口。`AWeaponBase.h` 声明蓝图只读 `HitResult` 和 `PlayImpactEffects(const FHitResult& Hit)`，`DefaultEngine.ini` 定义表面类型。职责、调用顺序和准确路径见[射线命中与表现](architecture.md#射线命中与表现)。
- 命中表现继续放在 `BP_WeaponBase` 的事件图中，直接使用 `Break Hit Result` 的输出。默认与 Dirt 共用一套表现，另有 Wood、Enemy、Metal、Glass 分支。Enemy 当前播放血效和音效。
- 交接时还有三项已保存的未提交资产改动。`BP_WeaponBase` 修正了贴花材质和位置、旋转连线，`BP_BulletDecal` 将 `Fade Screen Size` 从 `0.01` 降到 `0.001`，白盒地图包含用户已保存的关卡编辑。 [BP_WeaponBase](../Content/Weapon/WeaponBase/BP_WeaponBase.uasset) · [BP_BulletDecal](../Content/Decals/BP_BulletDecal.uasset) · [L_ZombieTest_Whitebox](../Content/Maps/ZombieTest/L_ZombieTest_Whitebox.umap)

## 故障结论

- UHT 编译失败来自 `HitResult` 的 `UPROPERTY` 使用了无效的 `ActorCategory`。已改为 `Category = "Hit"`，并显式包含 `Engine/HitResult.h`。
- 命中粒子、音效和贴花同时消失时，开火和后坐力仍触发，`HitResult` 未更新。重启加载的是旧项目 DLL，射线实现此前只在上一轮 Live Coding 补丁里。本轮 Live Coding 重编先恢复了检测，关闭编辑器后完整构建并重启，确认常规 DLL 也能运行整条命中链路。
- 单独的贴花问题涉及材质域、生成连线和屏幕尺寸淡出。默认分支原用 `Surface` 域材质，已改为混凝土贴花实例。另有分支的生成位置、旋转连线曾断开，已恢复。默认墙体确认接收贴花，探针也确认贴花 Actor 已在命中点生成。降低淡出阈值后，粒子散去仍能看到小弹孔。

## 已验证

本机日志位于 Git 忽略的 `Saved/Logs/`。

| 验证范围 | 结果 | 日志 |
| --- | --- | --- |
| 命中属性修正后，Win64 Development Editor | UHT、编译和链接通过 | `weapon_hit_property_build.log` |
| 关闭编辑器后的 Win64 Development Editor 构建 | 正常链接项目 DLL。重启后模块日志确认加载该 DLL | `impact_full_editor_build.log` · `Testing_Cpp_FPS_Demo.log` |
| 重启后白盒关卡 PIE，单发命中默认表面墙体 | `bBlockingHit=True`，返回默认物理材质。Niagara 和贴花生成在命中位置，弹孔可见，音频活动列表出现 `SFX_Vefects_Shots_Squib_Dirt_Cue` | `Testing_Cpp_FPS_Demo.log` 中的 `[ImpactColdStart]` 和音频转储 |

蓝图工具曾报 `ICE SetVariableOnPersistentFrame`，随后在编辑器中编译并保存 `BP_WeaponBase` 成功。该蓝图的默认分支已通过表中的 PIE 复测。

用户确认已验证原交接列出的事项，包括 Dirt、Wood、Enemy、Metal、Glass 的材质分流与命中表现，射空、命中后射空和持续连发，本发后坐力与射线时序及射线设置，以及松手同帧压枪、回正中再次开火和停火后的水平朝向。

后坐力四状态版在 `2026-11-20` 编译与链接通过（`recoil_state_enum_build.log`）。更早的运行记录见 `recoil_pitch_limit_smoke.log` 和 `recoil_release_input_smoke.log`，用例入口见[后坐力回正](modules/recoil-recovery.md#回归检查)。

## 换弹系统

- 从 `AWeaponBase` 的 `MagSize`、`CurrentAmmo` 和 `TotalAmmo` 接续。`StartWeaponFire()` 目前只在启动时检查弹量，首发和连发共用的 `FireOneShot()` 尚未扣弹。 [AWeaponBase.h](../Source/Testing_Cpp_FPS_Demo/Public/AWeaponBase.h) · [AWeaponBase.cpp](../Source/Testing_Cpp_FPS_Demo/Private/AWeaponBase.cpp)
- 先确认 `TotalAmmo` 的含义、补弹生效时机，以及换弹与持续开火如何交互。实现时覆盖满弹仓、无备弹、备弹不足以补满和连发耗尽弹仓的情况。角色输入入口见 `AMyCharacter::SetupPlayerInputComponent()`。 [MyCharacter.cpp](../Source/Testing_Cpp_FPS_Demo/Private/MyCharacter.cpp)
