# 开发交接

更新于 `2026-12-14`。本轮基线为 `3ce49d4`。先读 [AGENTS.md](../AGENTS.md)，再按任务查 [架构](architecture.md) 和相关模块。保留已有改动，资产走 Git LFS。`Saved/` 下的日志、脚本和截图是本机验证证据。

## 本次目标与完成状态

Issue 04「十回合经济平衡与整局验收」只修改了 `BP_MyCharacter` 的 Economy 默认值。击杀奖励 50 → 35，单板 50 → 120。原生默认、关卡、武器、刷新与 AI 未改。见[逐波记录与待确认事项](guides/economy-balance.md)。

Issue 01–03 已通过，历史记录使用当时的价格。出生后转身看隔墙的 AMMO，按 E 购买备弹。准备期到窗口按 E 恢复一块。开局余额 100，120 买 30 发，开局 30/210，备弹上限 300。开波不补弹。配置与源码入口见[玩家经济](modules/player-economy.md)。

- 维修站保存一个 Ammo Supply，移除旧回合弹量下限。角色使用 FPSInput 的 IA_Interact，按下时复查距离和遮挡。经济组件在备弹与余额提交后刷新两份 HUD。原有换弹通知不变。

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
| 12 月 14 日 Issue 04 构建和配置 | 原目录构建受 Live Coding 与 DLL 占用阻止，保留前台会话。复制相同 Source、Config 与项目文件到 Saved/B04，Win64 Development Editor 全编通过，源码哈希一致。见 `Saved/Logs/Bal04IsoBuild.txt`。蓝图编译保存后重启离屏进程核对磁盘，原项目常规 DLL 跑 PIE。两次后台启动各有既有 13 条自动化 Condition failed，另有 8000 端口绑定错误，验证脚本用本地 UE Python。 |
| 12 月 14 日 Issue 04 十波 | `Saved/Logs/Bal04.log` 基线在第 8 波近战死亡，未断弹。`Saved/Logs/Bal04Final.log` 调整后 85 杀，修 10 板、买 10 份，余 675 和 7/93，末杀 +35 后 Won。第二局 85 杀，清尸后仍为 675、30/67 与 Won。复测与截图见[验收记录](guides/economy-balance.md)。 |
| 12 月 14 日 Issue 04 独立回归 | 活体异常移除、补位和无归属死亡未发钱，240 发耗尽后第 4 波仍为 100 和 0/0。近战死亡暂停、停交易并清 HUD。按钮事件重载恢复五窗、初始资源与输入，旧图射击换弹、拆板翻窗通过。见同日志 ZERO_PASS、OLD_PASS。本次实体单击未测。 |
| 12 月 14 日 Issue 03 用户手测 | 用户确认死亡后用鼠标左键单击「重新开始」，原缺板窗口恢复三块木板，显示「木板已满」，余额恢复为 100。 |
| 12 月 14 日 Issue 03 审查后复测 | 组件自身禁用碰撞仍可成交的问题已修复。为加载常规 DLL 重启后台编辑器。`Saved/Logs/RepairReviewBuild.txt` 构建成功，`RepairReview.log` 中禁用碰撞或隐藏组件均保留 250 和 0 板，恢复后可成交。越距、遮挡、购弹、死亡、按钮事件重载、五窗满板、阶段切换、重拆翻窗、旧图和恰够一次通过。脚本见 `Saved/RepairFull.py` 和 `Saved/RepairExact.py`。 |
| 12 月 14 日 Issue 03 构建与离屏有渲染 PIE | `Saved/Logs/RepairPIEBuild.txt` 成功。`RepairPIE.log` 记录五窗满板、空窗长按只修一块、逐块恢复碰撞与显示、恰够归零、余额不足、越距、背向、遮挡、异常板和死亡拒绝，以及 E 购弹。第一波 Loading 拆空，第二轮准备期 250 → 200，进入 Spawning 时仍有旧报价，按 E 未成交。后续僵尸拆掉修好的板并翻窗入室。第二轮限定刷点和边界用例延长准备期等调整仅在 PIE 世界。 |
| 12 月 14 日 Issue 03 重生和旧图 | 后台广播 RebirthButton.OnClicked，重载后五窗各三块可见且有碰撞，余额 100、30/210、单份 HUD。旧图无经济 HUD，已观察拆三板和 V3 翻窗落地。启动沿用此前 13 条自动化报错。探针确认 RemainingBoards 只读，实际用例均由僵尸拆板。 |
| 12 月 14 日 Issue 02 用户手测 | 死亡后用鼠标左键单击「重新开始」，回到第一轮，余额恢复为 100，弹量恢复为 30/210，转身看向 AMMO 时出现交互提示。 |
| 12 月 13 日 Issue 02 | `Saved/Logs/AmmoFinalBuild.txt` 构建成功。离屏有渲染 PIE 见 `Saved/Logs/AmmoFinal.log`。游戏内按键注入验证三阶段购弹、长按一次、越距、遮挡、背向、无武器、满备弹、差 1 拒绝、恰够成交与换弹时点。截图 `Saved/AmmoQuote.png` 和 `Saved/AmmoFull.png` 对照 120 → 0、30/292 → 30/300。 |
| 12 月 13 日 Issue 02 零弹与重生 | 临时延长准备期，耗尽 240 发，以场景伤害清场，下一波仍为 0/0。死亡停交易、HUD 移除。后台广播 RebirthButton.OnClicked 恢复 100 和 30/210，未使用实体鼠标。旧图 E 无交易，开火和 R 换弹后为 30/209。全套用例见 `FULL_PASS`。为加载常规 DLL 并复核磁盘地图重启了后台编辑器。 |
| 12 月 13 日 Issue 02 审查 | 集中按键标签，调整补给牌对比度和经济 HUD 位置。`Saved/Logs/AmmoReviewBuild.txt` 复编通过，审查后全套离屏有渲染 PIE 通过，见 `Saved/Logs/AmmoReview.log` 的 `FULL_PASS`。启动时有 13 条 `LogAutomationTest: Error: Condition failed`，早于项目脚本，Issue 01 的 `EconFinal.log` 同样有 13 条，原因未定位。 |
| 12 月 13 日 Issue 01 构建和有渲染 PIE | Win64 Development Editor 成功，见 `Saved/Logs/EconFullBuild.txt`。维修站临时两轮分别 3、1 只，通过 UE Python 调用伤害入口。开局、非致死、异常移除补位均为 100，玩家击杀 150，重复伤害、清尸和场景致死仍为 150。首轮末杀在死亡禁用移动时提前销毁，销毁回调与后续死亡广播均为 3 击杀、200。第二轮从 200 到 250，第三轮玩家死亡后再杀仍为 250，余额 HUD 为 0。见 `EconClick.log` 的 `ECON_TEST`。旧图进入且无余额 HUD 见 `EconPIE.log` 的 `ECON_OLD_PASS`。 |
| 12 月 13 日重生复测 | 首次脚本重载后引用旧世界报错，关闭时保存的短回合地图已备份至 `Saved/EconShortRoundsBackup.umap`，原图已按基线哈希恢复。改用新世界并核对正式十回合配置，`EconFinal.log` 两次 `LoadMap` 后均为第一轮、100、单份余额 HUD、20 HP，退出后 HUD 为 0。首次点击后按 Enter 激活，第二次输入来源未记录。 |
| 12 月 13 日审查后 | 调整新增访问函数排序，提取 `CreateHUD()`，保持先绑定再广播的顺序。Development Editor 复编成功，见 `Saved/Logs/EconReviewBuild.txt`。上述 PIE 记录来自提取前，审查后未重新启动编辑器。 |
| 12 月 13 日用户手测 | 仅用鼠标左键单击「重新开始」即可重载维修站，余额恢复为 100，左上角只显示一份余额 HUD。Issue 01 第 5 项通过。 |
| 12 月 12 日蓝图编译与保存 | `BP_MyCharacter` 经 UE MCP 编译通过并保存。交接时磁盘资产哈希与保存后记录一致。本次暂停改动没有进行 C++ 构建。 |
| 12 月 12 日维修站有渲染 PIE | 复用已打开的编辑器。实际僵尸近战使玩家归零，回合进入 `Lost`，待刷 1 只，场上 2 只。MCP 读取到 `HealthUI=None`、死亡控件已创建、重生按钮可见且启用。两只僵尸的位置分别经重复采样保持不变，死亡相机旋转已有更新。结束并重新进入 PIE 后，角色以当前配置满血 20 HP 开局，创建新血量控件，死亡菜单为空，并重新进入准备和刷怪。对应日志为 `Saved/Logs/Testing_Cpp_FPS_Demo-backup-2026.12.12-10.41.55.log`，筛选 `EZombieRoundState::Lost` 和后续 `Preparing`、`Spawning`。 |
| 独立验证进程 | `Saved/Logs/DeathPause.log` 记录 Zen/DDC 权限错误，脚本未进入 PIE。启动时影响了原 Zen 服务，之后已核对重启的编辑器日志显示 `ZenLocal` 状态为 OK。 |
| 既有回血和受击验证 | 12 月 10 日曾在旧配置验证 `HP 100 → 60 → 85 → 100` 与受击时血量可读。见 `Saved/VerifyHealthUIPIE.json`，旧用例的死亡显示 `HP 0` 已被死亡移除控件取代。同日 UBT 尝试因用户配置路径权限失败，回血运行证据来自既有 DLL 的 PIE。12 月 9 日受击抖动避免重启、叠加、补播的验证见 `Saved/VerifyHitShakePIE.json`，适用于当时蓝图。 |

## 排查结论与后续工作

1. 按[真人记录表](guides/economy-balance.md#待人工确认)核对新价格下的补给压力和死亡后鼠标单击重生。死亡倒地与完整淡出观感仍待专项验收。
2. 若继续完善死亡边界，确认是否需要解除 Possess。覆盖按住开火或换弹中死亡、受击抖动仍在播放时死亡、已有僵尸在拆板或翻窗时死亡。检查暂停前后的动作结算和重载后的清理。
3. 若继续治疗和受击功能，覆盖等待中再次受击、回血中再次受击、带活动计时器死亡及退出，另测泛血完整淡出与抖动和开火回正并行。已有抖动排查结论和参数见 [镜头抖动模块](modules/player-hit-camera-shake.md)。

### 僵尸回合刷新（已接入维修站）

默认 [维修站](../Content/Maps/ServiceDepot/L_ServiceDepot_Whitebox.umap) 配置五个室外刷点与十回合。此前两个短回合的有渲染 PIE 覆盖刷点、在场上限、补位、清场推进、完整入侵样例和死亡停刷。Issue 04 已在正式十波自动操作下进入 Won。真人节奏、同窗争用、刷点阻塞和连续异常移除仍待专项复验。僵尸近战目前在 `TryMeleeAttack()` 起手结算。[回合模块](modules/zombie-rounds.md)

### 已验证与排查结论

旧白盒爆头倍率与断头见 `Saved/Logs/ZombieHeadshotPIE_2.log`，五部位物理和爬行见 `ZombieDismembermentFinalPIE.log`。拆板迁到 Branching Point 后已有用户 PIE，打断和恢复尚未专项覆盖。维修站绕障、重新定位和隔墙不命中的历史记录见 `DepotPursuitPIE.log`。入口和测试范围见 [僵尸架构](architecture.md#僵尸受击与死亡) 和 [UE Python 与 WWG 指南](guides/ue-python-wwg.md)。

### 换弹后续事项

完整弹量刷新、无武器和切枪边界仍待专项验收。参阅 [换弹设计](adr/0001-reload-ammo-timing.md) 与 [武器 UI](architecture.md#武器-ui)。既有开火回归证据见 `Saved/Logs/FireDispatchPIE.log` 与 `FireDispatchFocusedPIE.log`。
