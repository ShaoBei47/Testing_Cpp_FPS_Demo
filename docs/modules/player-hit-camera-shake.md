# 玩家受击镜头抖动

受击抖动经 `OnPlayerHit(ActualDamage)` 进入 `BP_MyCharacter`。播放和淡出期间的伤害、泛血照常处理，抖动请求直接跳过。完全结束后，下一次有效受击才启动新一轮。`PlayerCameraManager` 只修改最终画面，`GetShotView()` 继续以相机组件和控制器朝向加后坐力计算射线。[角色蓝图](../../Content/BluePrint/Player/BP_MyCharacter.uasset) · [现行接线](player-hit-feedback-blueprints.md#抖动接线)

- UE 5.8 的 `CameraShakeBase::IsFinished()` 和 `IsActive()` 未开放为蓝图节点，`Single Instance` 重复启动会重启已有抖动。现行 `TL_HitShake` 统一控制时长和淡入淡出。`FinishHitShake` 停止实例、释放引用并解锁，也供角色退出时使用。
- `BP_PlayerHitCameraShake` 的 Perlin 模式配置各轴振幅和频率。根模式的时长、淡入、淡出设为 `0`，由 Timeline 负责停止。角色默认整体强度为 `5`，时长 `0.35 s`，淡入 `0.05 s`，淡出 `0.15 s`，使用 `CameraLocal`。专用抖动通过此入口启动，时长使用正值。[抖动资产](../../Content/BluePrint/Effects/BP_PlayerHitCameraShake.uasset)
- 此前旋转总振幅乘数为 `0` 时无可见旋转抖动，当前已核对为 `1`。若今后考虑把淡入淡出交还给资产并用计时器拦截，先确认是否接受按配置时长解锁，并明确两处时长如何同步。此方案尚未采用。

已验证项目和最终资产的复验边界见 [交接](../handoff.md#实际验证与边界)。
