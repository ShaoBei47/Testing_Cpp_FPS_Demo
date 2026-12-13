# 开发交接

更新于 `2026-12-12`。基线为提交 `0a7993e` 加当前未提交工作树。先读 [AGENTS.md](../AGENTS.md)，再按任务查 [架构](architecture.md) 和相关模块。保留已有改动，资产走 Git LFS。`UI_HealthUI.uasset` 与 `UI_DeathUI.uasset` 当前尚未跟踪。`Saved/` 下的日志、脚本和截图是本机验证证据。

## 本次目标与完成状态

补齐单人维修站的玩家死亡流程。当前已接通致死结算、回合失败、HUD 清理、禁止角色输入与移动、世界暂停、倒地镜头和死亡菜单。本次功能修改集中在 `BP_MyCharacter.PlayDeathEffect`，补接血量 UI 清理和世界暂停。源码中的死亡与呼吸回血，以及死亡菜单蓝图，均为接手时已有的工作树改动。

## 关键入口

| 文件或资产 | 当前职责 |
| --- | --- |
| [MyCharacter.cpp](../Source/Testing_Cpp_FPS_Demo/Private/MyCharacter.cpp) · [MyCharacter.h](../Source/Testing_Cpp_FPS_Demo/Public/MyCharacter.h) | `AMyCharacter::TakeDamage()` 在首次致死时归零、标记死亡、广播 `OnPlayerDeath`，调用 `Die()` 并返回。非致死扣血才触发 `OnPlayerHit` 和重设回血计时器。 `Die()` 清理泛血、武器 UI 和回血计时器，禁用移动与角色输入，调用蓝图事件 `PlayDeathEffect()`。 `Heal()` 回满停表，`EndPlay()` 清理计时器。 |
| [BP_MyCharacter](../Content/BluePrint/Player/BP_MyCharacter.uasset) | `BeginPlay` 从 `InitializeHealthUI()` 挂载血量控件。 `PlayDeathEffect` 调用 `RemoveHealthUI()`，将 `DeadCameraFall` 设为暂停时可 Tick，开启玩家控制器的暂停完整 Tick，再调用 `Set Game Paused(true)`。之后进入原有 `DoOnce`，启动相机淡出、显示死亡菜单并切换 UI 输入，启动倒地时间轴。 `EndPlay` 也会调用 `RemoveHealthUI()`。 |
| [UI_HealthUI](../Content/UI/UI_HealthUI.uasset) · [UI_DeathUI](../Content/UI/UI_DeathUI.uasset) | `Get_HealthText_Text` 从 `HealthSource.CurrentHealth` 读取生命值。 `ShowDeathMenu` 播放 `DeathAnim`，`RebirthButton.OnClicked` 通过 `Open Level (by Name)` 重载当前关卡。 |
| [ZombieRoundManager.cpp](../Source/Testing_Cpp_FPS_Demo/Private/ZombieRoundManager.cpp) | `AZombieRoundManager::HandlePlayerDeath()` 将活动回合切到 `Lost` 并清除调度计时器。世界暂停负责冻结在场僵尸。 |

## 技术决策与待确认差异

- 当前单人结算用世界暂停来冻结常规玩法更新。倒地时间轴和玩家控制器显式允许暂停时更新，为镜头和淡出提供时间。见 [玩家死亡与暂停](architecture.md#玩家死亡与暂停)。
- 源码注释写着断开控制器，实际执行的是 `DisableMovement()` 和 `DisableInput(PC)`，角色仍由当前控制器持有。是否要求真正 `UnPossess` 仍待确认。当前 C++ 也没有显式取消连发计时器或换弹动作，世界暂停冻结其推进，死亡边界尚未专项验证。
- 当前相机挂在 `ArmMesh` 的 `Head` 插槽，继承父组件旋转。`Tick()` 更新手臂朝向，倒地时间轴写相机旋转。此前直接暂停会同时阻断默认时间轴和相机更新，因而为死亡表现配置了暂停 Tick。受击泛血与抖动仍由非致死事件独立驱动，参数和清理边界见 [受击蓝图](modules/player-hit-feedback-blueprints.md)。

## 实际验证与边界

| 范围 | 结果与证据 |
| --- | --- |
| 12 月 12 日蓝图编译与保存 | `BP_MyCharacter` 经 UE MCP 编译通过并保存。交接时磁盘资产哈希与保存后记录一致。本次暂停改动没有进行 C++ 构建。 |
| 12 月 12 日维修站有渲染 PIE | 复用已打开的编辑器。实际僵尸近战使玩家归零，回合进入 `Lost`，待刷 1 只，场上 2 只。MCP 读取到 `HealthUI=None`、死亡控件已创建、重生按钮可见且启用。两只僵尸的位置分别经重复采样保持不变，死亡相机旋转已有更新。结束并重新进入 PIE 后，角色以当前配置满血 20 HP 开局，创建新血量控件，死亡菜单为空，并重新进入准备和刷怪。对应日志为 `Saved/Logs/Testing_Cpp_FPS_Demo-backup-2026.12.12-10.41.55.log`，筛选 `EZombieRoundState::Lost` 和后续 `Preparing`、`Spawning`。 |
| 独立验证进程 | `Saved/Logs/DeathPause.log` 记录 Zen/DDC 权限错误，脚本未进入 PIE。启动时影响了原 Zen 服务，之后已核对重启的编辑器日志显示 `ZenLocal` 状态为 OK。 |
| 既有回血和受击验证 | 12 月 10 日曾在旧配置验证 `HP 100 → 60 → 85 → 100` 与受击时血量可读。见 `Saved/VerifyHealthUIPIE.json`，旧用例的死亡显示 `HP 0` 已被死亡移除控件取代。同日 UBT 尝试因用户配置路径权限失败，回血运行证据来自既有 DLL 的 PIE。12 月 9 日受击抖动避免重启、叠加、补播的验证见 `Saved/VerifyHitShakePIE.json`，适用于当时蓝图。 |

## 排查结论与后续工作

1. 优先在维修站做一次有渲染的画面验收。从开局等待实际僵尸击杀，确认血量 HUD 消失、世界冻结、倒地和 `1.4 s` 淡出完整播放。实际点击重生按钮，确认同一关卡重载、输入恢复、新玩家满血且回合重新计时。已有复测是退出并重进 PIE，点击重生与完整画面仍待验收。
2. 若继续完善死亡边界，确认是否需要解除 Possess。覆盖按住开火或换弹中死亡、受击抖动仍在播放时死亡、已有僵尸在拆板或翻窗时死亡。检查暂停前后的动作结算和重载后的清理。
3. 若继续治疗和受击功能，覆盖等待中再次受击、回血中再次受击、带活动计时器死亡及退出，另测泛血完整淡出与抖动和开火回正并行。已有抖动排查结论和参数见 [镜头抖动模块](modules/player-hit-camera-shake.md)。

### 僵尸回合刷新（已接入维修站）

默认 [维修站](../Content/Maps/ServiceDepot/L_ServiceDepot_Whitebox.umap) 配置五个室外刷点与十回合。此前两个短回合的有渲染 PIE 覆盖刷点、在场上限、补位、清场推进、完整入侵样例和死亡停刷。正式十回合节奏、最终胜利、同窗争用、刷点阻塞和异常销毁仍待专项复验。僵尸近战目前在 `TryMeleeAttack()` 起手结算。[回合模块](modules/zombie-rounds.md)

### 已验证与排查结论

旧白盒爆头倍率与断头见 `Saved/Logs/ZombieHeadshotPIE_2.log`，五部位物理和爬行见 `ZombieDismembermentFinalPIE.log`。拆板迁到 Branching Point 后已有用户 PIE，打断和恢复尚未专项覆盖。维修站绕障、重新定位和隔墙不命中的历史记录见 `DepotPursuitPIE.log`。入口和测试范围见 [僵尸架构](architecture.md#僵尸受击与死亡) 和 [UE Python 与 WWG 指南](guides/ue-python-wwg.md)。

### 换弹后续事项

完整弹量刷新、无武器和切枪边界仍待专项验收。参阅 [换弹设计](adr/0001-reload-ammo-timing.md) 与 [武器 UI](architecture.md#武器-ui)。既有开火回归证据见 `Saved/Logs/FireDispatchPIE.log` 与 `FireDispatchFocusedPIE.log`。
