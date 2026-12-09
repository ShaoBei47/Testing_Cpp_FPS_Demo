# 玩家受击镜头抖动

更新时间 `2026-12-09`。受击抖动的触发判断、表现配置、生命周期和清理迁入蓝图；角色 C++ 仅在实际扣血后发出 `OnPlayerHit(ActualDamage)`，原生 `TryPlayHitCameraShake`、配置属性和实例引用已删除。完整接线见 [玩家受击表现：蓝图迁移步骤](player-hit-feedback-blueprints.md#三用纯蓝图控制抖动生命周期)。

## 连续受击规则

- 播放与淡出期间，继续扣血和刷新泛血，但忽略新的抖动请求，不重启、不叠加、不延长、不排队。
- 结束后不补播，下一次有效受击才开始新一轮。
- `GetShotView()`、控制器角度和后坐力状态均不变，抖动只影响最终画面。

## 纯蓝图实现约定

本机 UE 5.8 的 CameraShakeBase `IsFinished()` / `IsActive()` 未开放为蓝图节点。为避免保留额外的表现 C++，用 `BP_MyCharacter` 的 Timeline 统一控制真实播放时长和淡入淡出，结尾立即停止保存的实例再解除门禁；不能只用 Is Valid 判定结束，也不能只依赖 Single Instance，后者重复启动会重启已有实例。

现有 `BP_PlayerHitCameraShake` 保留 Perlin 模式及各轴参数，将根模式 Duration / Blend In / Blend Out 设为 `0`；Duration=0 表示由外部控制的无限模式，仅通过本次 Timeline 入口使用。玩家蓝图的可编辑 `HitShakeDuration`（正值）、`HitShakeBlendInTime`、`HitShakeBlendOutTime` 决定一轮完整包络，Update 读取一秒 Timeline 的 `Get Playback Position` 并设置实例可写的 `ShakeScale`，Finished 显式 Stop Camera Shake(Immediately=true)。这样表现时长只有一个有效来源，无需人工同步一个“猜测结束”的 Delay。

迁移前记录：整体强度 `5`，时长 `0.35 s`，淡入 `0.05 s`，淡出 `0.15 s`，CameraLocal，Rotation 总振幅与总频率乘数均为 `1`，Pitch/Yaw/Roll 的振幅与频率各为 `1`。这些实际参数作为新蓝图变量初值，之后由用户在编辑器调整。

BeginPlay 不自动启动抖动；OnPlayerHit 先做本地玩家检查，再独立调用泛血和抖动。EndPlay 停 Timeline 并只停止自身保存的受击实例，不调用 Stop All Camera Shakes。

## 验证范围

维修站有渲染 PIE 使用脚本派发真实伤害入口。单次受击同时触发泛血与抖动，`0.11 s` 和 `0.26 s` 的再次受击均保持同一实例、时间轴位置和当前强度。自然结束后清空引用，下一击启动新一轮，随后在抖动仍活跃时退出 PIE。两份蓝图均已保存。实际手感留待人工验收。抖动与开火回正同时发生的场景未做专项验证。见 [交接](../handoff.md)。

历史：12 月 2 日旧配置曾因 Rotation 总振幅乘数为零而没有可见抖动，用户改为 1 后反馈正常；迁移时保留该乘数与当前整体强度，不重置为引擎默认值。
