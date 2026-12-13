# 玩家泛血 UI

`UI_BloodUI` 是蓝图 `UserWidget`。`AMyCharacter` 为本地玩家创建和移除泛血控件，角色蓝图在 `OnPlayerHit` 中使用只读的 `BloodUI` 引用，调用 `ShowBlood(HealDelay)`。旧原生父类的重定向仍保留。[控件蓝图](../../Content/UI/UI_BloodUI.uasset) · [现行接线](player-hit-feedback-blueprints.md#泛血接线)

`ShowBlood` 先停止 `BloodFade`，将 `Blood` 的不透明度设置为 `0.4`，清除 `HealHandler` 后重新安排单次淡出计时。等待时间从最后一次触发 `OnPlayerHit` 的非致死扣血计算。淡出和首次回血共用角色的 `HealDelay`（默认 `5 s`）。控件负责画面，角色负责计时回血和更新生命值。[玩家血量与受伤反馈](../architecture.md#玩家受伤反馈)

当前图直接向计时器传递 `HealDelay`，没有非正值立即淡出的分支，事件图也没有连接 `Destruct` 清理。正常参数下用户报告泛血正常，维修站 PIE 核对了受击即时不透明度。完整等待、淡出和提前移除路径留待专项验收。[交接与验证范围](../handoff.md#实际验证与边界)
