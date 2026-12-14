# 开发交接

更新于 2026-12-14。当前工作树包含交互组件重构及此前的 HEALTH 站实现。新会话先读 [AGENTS.md](../AGENTS.md)，再按任务查 [交互架构 ADR](adr/0002-interaction-ownership.md)、[架构](architecture.md) 和 [玩家经济](modules/player-economy.md)。

## 当前阶段

单人维修站经济系统 Issue 01–04 均已完成。用户确认 Issue 04 人工验收已完成，6 项验收关闭。逐波收支与命中率来自离屏 PIE，真人逐波数据未随确认提供。[本地 PRD](../.scratch/player-economy/PRD.md) · [Issue 04](../.scratch/player-economy/issues/04-economy-balance.md) · [验收记录](guides/economy-balance.md#人工验收)

- `BP_MyCharacter` 的 Economy 组件配置初始余额 100、击杀奖励 35，单板价格由窗口代码统一提供 120。此前 Issue 04 的价格和击杀奖励调整见提交 `f4eec35`。
- 开局 20 HP、弹匣／备弹 30/210、备弹上限 300。出生后转身看 AMMO，按 E 买一份 30 发，售价 120。有剩余容量即按整份收费，实际交付不超过上限。开波不补弹。准备期到窗口按 E 恢复一块原板，余额跨波保留，重载重置。
- 本地 PRD 与 Issue 01 记录当前尚未纳入 Git。接续时复用当前工作区。保留已有未提交改动，资产走 Git LFS，`Saved/` 为本机证据。

## 代码与资产入口

| 改动 | 接续入口 |
| --- | --- |
| 余额与击杀归属（`d51fe75`、`3a8f079`） | [PlayerEconomyComponent.cpp](../Source/Testing_Cpp_FPS_Demo/Private/PlayerEconomyComponent.cpp) 的 `InitializeMatch()`、`RewardKill()` 和 `RemoveHUD()` 负责初始化、收入与死亡清理。[ZombieCharacter.cpp](../Source/Testing_Cpp_FPS_Demo/Private/ZombieCharacter.cpp) 的 `TakeDamage()` 在回调前保存致死 Pawn。[ZombieRoundManager.cpp](../Source/Testing_Cpp_FPS_Demo/Private/ZombieRoundManager.cpp) 的 `HandleZombieDeath()`、`HandleZombieDestroyed()` 汇合死亡记账并去重。 |
| 交互与 HUD | [玩家交互组件](../Source/Testing_Cpp_FPS_Demo/Private/PlayerInteractionComponent.cpp) 在每帧和按 E 时检测距离和遮挡，调用 `IInteractable`。普通目标可以在旧地图响应 E。提示由玩家交互组件管理，余额由经济组件管理。 |
| 三种付费交互 | [补给点](../Source/Testing_Cpp_FPS_Demo/Private/AmmoSupplyPoint.cpp)、[血量站](../Source/Testing_Cpp_FPS_Demo/Private/HealthUpgradePoint.cpp) 和 [窗口](../Source/Testing_Cpp_FPS_Demo/Private/ZombieEntryWindow.cpp) 各自报价并执行交互，经济组件提供 `TryPurchase()`。窗口弱引用回合管理器并读取实时准备期，实际恢复最近拆除的木板。武器负责备弹，角色负责血量上限和回血。 |
| 正式配置与重生 | [BP_MyCharacter](../Content/BluePrint/Player/BP_MyCharacter.uasset) 的 Economy 组件配置初始余额和击杀奖励。[维修站](../Content/Maps/ServiceDepot/L_ServiceDepot_Whitebox.umap) 的 `Encounter / Ammo Supply` 保存份量和价格，`Encounter / Health Upgrade` 保存升级价格。[UI_DeathUI](../Content/UI/UI_DeathUI.uasset) 的 `RebirthButton.OnClicked` 重载当前地图。 |

## 实际验证与边界

下表汇总交互重构及此前经济系统的验证。

| 范围 | 已验证和限制 |
| --- | --- |
| 交互组件重构 | Win64 Development Editor 隔离构建通过，源码与工作树一致。隔离编辑器用有渲染 PIE 验证了三种交易、交付失败不扣款、遮挡和距离、死亡清理和通过重生按钮事件重载。旧图的临时 C++ 目标可在没有回合经济时按 E，旧图的拆板和翻窗通过。截图对比确认余额和提示保留在左上角原有两行，拆分后各控件使用自己的背景。记录见 `Saved/Logs/InteractionBuild.txt`、`InteractionProbeBuild.txt`、`InteractionPIEFinal.log`（最后一次运行），对比截图为 `Saved/HealthUpgradeOffer.png` 和 `Saved/InteractionHealthLayout.png`。此轮未重跑完整十波，也未重启前台编辑器。 |
| Issue 01–03 | Win64 Development Editor 构建通过，短回合有渲染 PIE 覆盖归属与去重、异常移除补位、跨波余额、购弹上限和扣款、准备期边界、空窗修复、重新拆板与翻窗。Issue 01–03 均有用户鼠标单击重生记录，使用当时配置。构建及用例见 `Saved/Logs/EconFullBuild.txt`、`EconReviewBuild.txt`、`AmmoFinalBuild.txt`、`RepairReviewBuild.txt` 及 `EconClick.log`、`AmmoFinal.log`、`RepairReview.log`。 |
| Issue 04 构建与保存 | 原目录构建遇到 Live Coding 和 DLL 占用，保留前台会话。在 `Saved/B04` 对相同源码、配置与项目文件全编通过，源码哈希一致。后台重启后核对蓝图磁盘配置，用原项目常规 DLL 跑有渲染 PIE。见 `Saved/Logs/Bal04IsoBuild.txt`。启动已有 13 条自动化 `Condition failed` 和 8000 端口绑定错误。前者原因待定位，后者的验证改用本地 UE Python。 |
| Issue 04 正式十波 | 旧价格基线在第 8 波换弹期间遭近战致死，仍有 71 发，未发现余额错误或换弹失效。新配置两局均以自动瞄准及游戏内按键完成 85 杀、修 10 板、买 10 份，余额 675，进入 `Won`，全程未断弹。两局命中率分别 96.8% 和 97.3%。逐波账目与动作记录见[验收指南](guides/economy-balance.md)，原始日志为 `Saved/Logs/Bal04.log` 和 `Bal04Final.log`。 |
| 清尸与失败回归 | 末杀后弹匣从 5/92 变为 30/67，短局对照确认由脚本在清场末帧按 R 触发原有插入通知。清尸前后总弹量 97、余额 675 和 `Won` 保持。独立用例验证异常移除和无归属死亡无收入，耗尽 240 发后第 4 波仍为 100、0/0，近战致死后暂停、停止交易并清理 HUD。后台广播按钮事件成功重载，恢复首波、资源、五窗和输入。旧图射击、换弹、拆板及翻窗通过。见 `Bal04Final.log` 的 `WON_CLEAN`、`ZERO_PASS` 和 `OLD_PASS`。 |

## 下一步

后续若单独处理死亡边界，当前角色仍由控制器持有，死亡时禁用移动和角色输入，世界暂停冻结常规定时器。是否需要显式取消连发或换弹、解除 Possess，以及受击抖动、拆板或翻窗中死亡的专项行为待确认。未纳入本轮经济验收的同窗争用、刷点阻塞和连续异常移除见[回合模块](modules/zombie-rounds.md)。
