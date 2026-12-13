# 玩家受击表现蓝图

伤害与死亡由 `AMyCharacter::TakeDamage()` 结算。发生非致死扣血后，`OnPlayerHit(ActualDamage)` 进入 `BP_MyCharacter` 的本地受击事件，由 `Sequence` 分别处理泛血和抖动。致死一击跳过该事件。角色 `BeginPlay()` / `EndPlay()` 管理泛血控件。[角色源码](../../Source/Testing_Cpp_FPS_Demo/Private/MyCharacter.cpp) · [角色蓝图](../../Content/BluePrint/Player/BP_MyCharacter.uasset)

## 泛血接线

现有 `UI_BloodUI` 继承引擎 `UserWidget`。`BP_MyCharacter` 的类默认值 `BloodUIClass` 指向该控件。旧原生父类的 ClassRedirect 仍用于兼容，后续清理前需检查引用。[泛血控件](../../Content/UI/UI_BloodUI.uasset) · [重定向配置](../../Config/DefaultEngine.ini)

`Sequence.Then 0` 检查角色 `BloodUI` 引用，转换为 `UI_BloodUI` 后调用 `ShowBlood(HealDelay)`。泛血淡出和首次回血共用角色的 `HealDelay`（默认 `5 s`），分别由控件和 C++ 角色各自计时。[呼吸回血规则](../architecture.md#玩家受伤反馈)

```text
ShowBlood(HealDelay)
→ Stop Animation(BloodFade)
→ Blood.Set Render Opacity(0.4)
→ Clear and Invalidate Timer by Handle(HealHandler)
→ Set Timer by Event(Time=HealDelay, Looping=false, Event=BloodFadeAnim)
→ Set HealHandler(Return Value)
```

`BloodFadeAnim` 从头正向播放 `BloodFade` 一次，`Restore State` 关闭。当前图直接设置计时器，正值才能安排淡出。此前说明里的非正值立即淡出及 `Destruct` 清理不是现行接线，参见 [泛血边界](player-damage-ui.md) 和 [交接](../handoff.md)。

## 抖动接线

`BP_PlayerHitCameraShake` 提供 Perlin 波形。根模式的 `Duration`、`Blend In Time`、`Blend Out Time` 都为 `0`，由角色蓝图负责有限时长、淡入淡出和停止。引用及强度通过 `BP_MyCharacter` 类默认值调整。[抖动资产](../../Content/BluePrint/Effects/BP_PlayerHitCameraShake.uasset)

| 位置 | 设置 |
| --- | --- |
| `HitCameraShakeClass` / `HitCameraShakeScale` | `BP_PlayerHitCameraShake` / `5` |
| `HitShakeDuration` / `HitShakeBlendInTime` / `HitShakeBlendOutTime` | `0.35` / `0.05` / `0.15` 秒 |
| `Start Camera Shake` | `Play Space = CameraLocal` |
| `TL_HitShake` | 长度 `1.0`，关闭自动播放和循环，使用 `Get Playback Position`。现有草稿曲线轨道未接线。 |

1. `Sequence.Then 1` 调用 `TryPlayHitShake`。`bHitShakePlaying` 为真时跳过。其余情况从 Controller 取得自己的 `Player Camera Manager`，启动并保存返回的 `ActiveHitCameraShake`。
2. 实例有效时先将 `ShakeScale` 设为 `0`，置位门禁。使用 Timeline Component 的 `Set Play Rate` 设置 `1 / HitShakeDuration`，再 `Play from Start`。当前图检查返回实例。调参应使用正的播放时长，启动前的异常参数校验不在现行图中。
3. `Update` 用 `Get Playback Position × HitShakeDuration` 计算经过时间，以总时长减去经过时间得到剩余时间。分别用 `Map Range Clamped` 映射到 `0～1`。混合时长非正时由 `Select Float` 取 `1`。把两个系数的较小值乘 `HitCameraShakeScale`，写到抖动实例的 `ShakeScale`。
4. `Finished`、实例失效和 `Event EndPlay` 都接到 `FinishHitShake`。它先停 Timeline，再对保存的有效实例调用 `Stop Camera Shake`（Immediately），最后清空两个引用并解锁。泛血分支独立工作，抖动只能由下一次有效受击触发。

## 验收

验证路径和已执行结果由 [交接](../handoff.md#实际验证与边界) 统一记录。正常配置、同一轮重复受击和自然结束已有 PIE 证据。最终保存版本、真实近战和开火回正并行仍待核对。执行前确认脚本仍适用于当前地图。
