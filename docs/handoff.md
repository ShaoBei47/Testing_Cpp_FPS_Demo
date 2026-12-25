# 开发交接

更新于 2026-12-25。新会话先读 [AGENTS.md](../AGENTS.md)，再按任务查 [交互架构 ADR](adr/0002-interaction-ownership.md)、[架构](architecture.md) 和 [玩家经济](modules/player-economy.md)。

## 当前阶段

2026-12-25 根据实听反馈，僵尸脚步 Walk_Concrete_Grit 与拆板 Hit_Hall 改用自定义衰减曲线，近处增益降至 0.8，30 米处比 5 米处低约 7 dB。保留空间定位、脚步 0.78 倍音高和 8 声上限，玩家声音不变。维修站有声 PIE 重新加载曲线，在 5、15、30、60、105 米处均记录到两种声音，随后 10 只室外僵尸拆除 15 块板。日志关闭后离屏进程仍返回 0xC0000005，见 Saved/Logs/MixPIE.log。待实听远近区分和枪战中的音量平衡，尚未重新打包。

已接入 RAR 玩家脚步、降调的空间僵尸脚步和玩家受击闷哼，详见[项目架构](architecture.md#脚步和玩家受击音效)。Editor 与 Game 均编译通过。维修站有声 PIE 播放列表验证移动、停步、零伤害、连续受击及 24 只室内僵尸，脚步并发峰值 8，人声峰值 1。详见 `Saved/Logs/FootPIE6.log` 与 `Saved/FootCheck.py`。该轮功能检查通过，离屏编辑器日志关闭后返回 `0xC0000005`，原因未确认。待人工试听音量、方向与跑步节奏。下文现有开发包早于音效改动，尚未重新打包。

维修站已接入[局内暂停菜单](modules/pause-menu.md)。角色存活时按 Esc 暂停，首页可继续、改键、调画面或确认退出。暂停会停火并取消当前板的修复进度。改键后 HUD 同步更新，设置保存在本机。嵌入编辑器的 PIE 不改宿主窗口，请在独立游戏中测试分辨率和显示模式。

光照默认使用中档 Lumen Lite 与 SSR 中。低档关闭全局光照，保留 SSR 低。高档采用 Lumen 高与 SSR 高，极高档采用 Lumen 极高与 Lumen 反射极高。菜单已移除 SSGI，读取旧版 SSGI 时转为 Lite，保留已选的 Lumen 或关闭设置。硬件光追默认关闭，切换预设保留偏好，低档暂停生效。详见[暂停菜单](modules/pause-menu.md)。

Win64 Development Editor 和 Game 编译通过。隔离副本的有渲染 PIE 两次通过四档、手动调整、取消、硬件光追切档与重开保存检查。GPU 记录确认中档辐照度场、高档屏幕探针与 SSR 3、极高档 Lumen 反射、硬件光追与命中点光照。首次在日志关闭后进程返回 `0xC0000005`，同套复测正常退出，见 `Saved/LiteQA/Preset1.log` 和 `Preset2.log`。主项目独立游戏用全新设置、旧 SSGI 和现有极高光追配置副本启动均正常退出，见同目录的 `Fresh.log`、`Legacy.log`、`Existing.log`。

已重新打包 Win64 Development，入口为 `Saved/ServiceDepot-Demo/Windows/Testing_Cpp_FPS_Demo.exe`。使用 `-AdditionalCookerOptions=-SkipZenStore` 绕过 Zen 组包连接问题。启动成品后确认维修站、中档 Lumen Lite、SSR 和默认关闭硬件光追，离屏采集 180 帧后正常退出。见 `Saved/Logs/PackageLiteFinal.log` 和 `Saved/LiteQA/Package/Boot.log`。打包版战斗帧率待复测。

Win64 Development Editor、Game 已编译通过。临时测试命令已从源码和最终编辑器模块移除。有渲染 PIE 验证暂停、松键不误射、重新开火、R/E 互换、修窗中断与重按、鼠标侧键、恢复默认、死亡重生及退出确认，见 `Saved/Logs/MenuPIE7.log`。独立游戏验证显示参数 15 秒超时回退、手动还原、确认保存、硬件光追开关、重启读取和死亡界面隔离，见 `Saved/Logs/MenuSolo1.log` 至 `MenuSolo4.log`。真实窗口切换至 1920×1080，另外两种全屏模式只做了离屏检查。待人工验收全屏切换及画质观感。

最终重编译后，维修站暂停和重开检查通过，进程正常退出，见 `Saved/Logs/MenuReleaseTest.log`。此前离屏 UE 命令行会话偶发在日志关闭后返回 `0xC0000005`，未打开菜单的对照测试也出现过，原因未定位，见 `Saved/Logs/MenuCleanRepeat.log` 和 `MenuBaseline.log`。两次真实窗口游戏进程正常退出。PIE 死亡界面获得焦点后 Esc 仍可能结束试玩，独立游戏不会解除死亡暂停。

## 上一阶段

维修站已改为[长按 E 修窗](modules/player-economy.md#长按修窗与奖励)。各阶段每块需 2.5 秒，奖励 20 金币。仅同窗正在翻越时禁修，松开、失去目标或翻越打断后必须重按。单只僵尸连续拆板间隔约 1.15 秒，见 `Saved/Logs/BoardTiming.log`。

Win64 Development Editor 和 Game 构建通过。维修站离屏渲染 PIE 覆盖零余额连修三块、满板停止、刷怪中边拆边修、清场重修、同窗两只翻越时击杀一只仍禁修、松键、转向、距离、死亡、击杀收入、购弹和血量升级。见 `Saved/Logs/BoardRepairChecks.log`。另用有渲染 PIE 确认可修时只提示「按住 E 修窗」，长按时追加百分比，见 `Saved/Logs/RepairHudCheck.log`。脚本漏发松键和加载错误已修正，受影响用例复测通过。

**人工验收通过。** 2026-12-24，用户复测长按修窗和左上角进度提示，确认没有问题。本次修窗改动已验收。

旧包尚未更新。新规则下的完整十回合收支尚无逐波记录，后续评估经济平衡时单独记录。

## 此前阶段

丧尸蓝图类默认值的 `Zombie → Dynamic Shadows → Max Shadow Casting Zombies` 默认 16。关闭距离、恢复距离和检查间隔仍为 1200 cm、1000 cm 和 0.2 s。按世界统一分配名额，活体优先，同组按距离选择，已有投影者享有 1 米余量。测试参数未保存到资产。

按用户决定，不做丧尸骨骼网格 LOD 优化。Win64 Development Editor、Game 编译及维修站打包通过。维修站离屏 PIE 验证 20 只近距丧尸共用 16 个名额、距离切换、死亡和销毁补位。临时设为 0 后，8 只同窗拆板、翻窗中断重试、全部入室和近战扣血通过。白盒验证动作中受伤、翻窗死亡、爆头、右臂、左右腿肢解及爬行通过，见 `Saved/Logs/CapSuite.log`。唯一开发包入口为 `Saved/ServiceDepot-Demo/Windows/Testing_Cpp_FPS_Demo.exe`。固定视角结果见[性能优化日志](performance-log.md)。下一步按 Test06 路线复测移动射击和阴影切换观感，完整十回合待验收。

有渲染 PIE 通过距离和双向边界检查、近处死亡布娃娃、8 只共同拆板和翻窗中断恢复、近战扣血。首个距离脚本在回合初始化前刷怪失败，等待管理器就绪后单独复测通过。见 `Saved/Logs/ShadowSuite.log`、`ShadowRange.log`、`ShadowVisual.log`。未跑完整十回合。

已接入远处满血僵尸的 URO，规则见[架构](architecture.md)，对照数据见[性能优化日志](performance-log.md)。Win64 Development Editor、Game 编译通过。原编辑器占用模块时先用隔离工程做离屏渲染 PIE，修正翻窗重试首帧的降频状态后，8 只同窗拆板、翻窗中断恢复、全部入室、近战扣血、降频中受伤、爆头和右臂肢解通过。原会话关闭后已重新链接主项目，并在白盒有渲染 PIE 验证拆板和翻窗受伤后继续、翻窗死亡布娃娃、双腿分别肢解后爬行。日志在 `Saved/UROCheck/Saved/Logs/UROSuite.log` 和 `Saved/Logs/UROWhitebox.log`。尚未人工验收远距离动作流畅度、快速瞄准时的骨骼命中或完整十回合。

此前 URO 开发包复用了旧包的已烘焙资产。ZombieStress、ZombieURO 和 ShadowCheck/Base 的旧测试包已清理，旧包日志和 URO 测试记录已归档至 `Saved/Profiling/History/`。该轮压测临时关闭骨骼网格光追，未修改项目默认画质。

同窗入侵已改为共同拆板、同时翻越和分散落地。Development Editor 编译通过。Service Depot 无渲染 PIE 仅保留 Entry Loading，8 只室外压测僵尸全部入室，含一次强制中断恢复。第二组 8 只集中到窗，最多 5 只同时挥击、3 只同时翻越，满位时击杀 1 只后下一帧补位，存活的 7 只全部入室。未做动画观感验收和完整十回合回归。

单人维修站经济系统 Issue 01–04 均已完成。用户确认 Issue 04 人工验收已完成，6 项验收关闭。逐波收支与命中率来自离屏 PIE，真人逐波数据未随确认提供。[本地 PRD](../.scratch/player-economy/PRD.md) · [Issue 04](../.scratch/player-economy/issues/04-economy-balance.md) · [验收记录](guides/economy-balance.md#人工验收)

- `BP_MyCharacter` 的 Economy 组件配置初始余额 100、击杀奖励 35，每次成功修窗由经济组件奖励 20。此前 Issue 04 的价格和击杀奖励调整见提交 `f4eec35`。
- 开局 20 HP、弹匣／备弹 30/210、备弹上限 300。出生后转身看 AMMO，按 E 买一份 30 发，售价 120。有剩余容量即按整份收费，实际交付不超过上限。开波不补弹。余额跨波保留，重载重置。
- 本地 PRD 已同步长按修窗规则。Issue 03、04 保留原付费修窗时期的验收记录。保留已有未提交改动，资产走 Git LFS，`Saved/` 为本机证据。

## 代码与资产入口

| 改动 | 接续入口 |
| --- | --- |
| 余额与击杀归属（`d51fe75`、`3a8f079`） | [PlayerEconomyComponent.cpp](../Source/Testing_Cpp_FPS_Demo/Private/PlayerEconomyComponent.cpp) 的 `InitializeMatch()`、`RewardKill()` 和 `RemoveHUD()` 负责初始化、收入与死亡清理。[ZombieCharacter.cpp](../Source/Testing_Cpp_FPS_Demo/Private/ZombieCharacter.cpp) 的 `TakeDamage()` 在回调前保存致死 Pawn。[ZombieRoundManager.cpp](../Source/Testing_Cpp_FPS_Demo/Private/ZombieRoundManager.cpp) 的 `HandleZombieDeath()`、`HandleZombieDestroyed()` 汇合死亡记账并去重。 |
| 交互与 HUD | [玩家交互组件](../Source/Testing_Cpp_FPS_Demo/Private/PlayerInteractionComponent.cpp) 在每帧和按 E 时检测距离和遮挡，调用 `IInteractable`。普通目标可以在旧地图响应 E。提示由玩家交互组件管理，余额由经济组件管理。 |
| 购买与修窗 | [补给点](../Source/Testing_Cpp_FPS_Demo/Private/AmmoSupplyPoint.cpp)、[血量站](../Source/Testing_Cpp_FPS_Demo/Private/HealthUpgradePoint.cpp) 和 [窗口](../Source/Testing_Cpp_FPS_Demo/Private/ZombieEntryWindow.cpp) 各自校验交互。购买走 `TryPurchase()`，窗口恢复最近拆除的原板后调用 `RewardBoardRepair()`。武器负责备弹，角色负责血量上限和回血。 |
| 正式配置与重生 | [BP_MyCharacter](../Content/BluePrint/Player/BP_MyCharacter.uasset) 的 Economy 组件配置初始余额和击杀奖励。[维修站](../Content/Maps/ServiceDepot/L_ServiceDepot_Whitebox.umap) 的 `Encounter / Ammo Supply` 保存份量和价格，`Encounter / Health Upgrade` 保存升级价格。[UI_DeathUI](../Content/UI/UI_DeathUI.uasset) 的 `RebirthButton.OnClicked` 重载当前地图。 |

## 实际验证与边界

下表记录交互重构和付费修窗时期的验证。长按修窗的验证范围见[当前阶段](#当前阶段)。

| 范围 | 已验证和限制 |
| --- | --- |
| 交互组件重构 | Win64 Development Editor 隔离构建通过，源码与工作树一致。隔离编辑器用有渲染 PIE 验证了三种交易、交付失败不扣款、遮挡和距离、死亡清理和通过重生按钮事件重载。旧图的临时 C++ 目标可在没有回合经济时按 E，旧图的拆板和翻窗通过。截图对比确认余额和提示保留在左上角原有两行，拆分后各控件使用自己的背景。记录见 `Saved/Logs/InteractionBuild.txt`、`InteractionProbeBuild.txt`、`InteractionPIEFinal.log`（最后一次运行），对比截图为 `Saved/HealthUpgradeOffer.png` 和 `Saved/InteractionHealthLayout.png`。此轮未重跑完整十波，也未重启前台编辑器。 |
| Issue 01–03 | Win64 Development Editor 构建通过，短回合有渲染 PIE 覆盖归属与去重、异常移除补位、跨波余额、购弹上限和扣款、准备期边界、空窗修复、重新拆板与翻窗。Issue 01–03 均有用户鼠标单击重生记录，使用当时配置。构建及用例见 `Saved/Logs/EconFullBuild.txt`、`EconReviewBuild.txt`、`AmmoFinalBuild.txt`、`RepairReviewBuild.txt` 及 `EconClick.log`、`AmmoFinal.log`、`RepairReview.log`。 |
| Issue 04 构建与保存 | 原目录构建遇到 Live Coding 和 DLL 占用，保留前台会话。在 `Saved/B04` 对相同源码、配置与项目文件全编通过，源码哈希一致。后台重启后核对蓝图磁盘配置，用原项目常规 DLL 跑有渲染 PIE。见 `Saved/Logs/Bal04IsoBuild.txt`。启动已有 13 条自动化 `Condition failed` 和 8000 端口绑定错误。前者原因待定位，后者的验证改用本地 UE Python。 |
| Issue 04 正式十波 | 旧价格基线在第 8 波换弹期间遭近战致死，仍有 71 发，未发现余额错误或换弹失效。新配置两局均以自动瞄准及游戏内按键完成 85 杀、修 10 板、买 10 份，余额 675，进入 `Won`，全程未断弹。两局命中率分别 96.8% 和 97.3%。逐波账目与动作记录见[验收指南](guides/economy-balance.md)，原始日志为 `Saved/Logs/Bal04.log` 和 `Bal04Final.log`。 |
| 清尸与失败回归 | 末杀后弹匣从 5/92 变为 30/67，短局对照确认由脚本在清场末帧按 R 触发原有插入通知。清尸前后总弹量 97、余额 675 和 `Won` 保持。独立用例验证异常移除和无归属死亡无收入，耗尽 240 发后第 4 波仍为 100、0/0，近战致死后暂停、停止交易并清理 HUD。后台广播按钮事件成功重载，恢复首波、资源、五窗和输入。旧图射击、换弹、拆板及翻窗通过。见 `Bal04Final.log` 的 `WON_CLEAN`、`ZERO_PASS` 和 `OLD_PASS`。 |

## 下一步

后续若单独处理死亡边界，当前角色仍由控制器持有，死亡时禁用移动和角色输入，世界暂停冻结常规定时器。是否需要显式取消连发或换弹、解除 Possess，以及受击抖动、拆板或翻窗中死亡的专项行为待确认。未纳入本轮经济验收的刷点阻塞和连续异常移除见[回合模块](modules/zombie-rounds.md)。

## 性能调查补充（2026-12-18）

- **GPU 遮挡查询极端等待：偶发性能问题，P3（延后观察）**。ShortTest 曾出现 211.95 ms 的 GPU 查询等待；LongTest、RestartTest 及新增两份打包版本复现追踪均未再次出现达到 70 ms 的等待。新增测试共 4,247 次查询等待，最长 21.87 ms。窗口自动化故障限制了连续射击和更多重开覆盖，保持未稳定复现状态。暂缓调整 Lumen、VSM 和遮挡查询模式，待战斗中再次复现时继续定位。记录见 `Saved/perf1218_repro/极端遮挡查询等待复现记录.md`。
- **重开地图加载：已复现的一次性卡顿**。RestartTest 两次重开单帧分别为 144.59、160.75 ms，新增 Repro02 为 174.68 ms；重开后未再出现原来的 GPU 查询极端等待。重开加载优先级低于正常战斗卡顿。记录见 `Saved/perf1218_restart/重开测试分析.md`。

## 维修站僵尸压测（2026-12-19）

- [控制台用法](modules/zombie-rounds.md#维修站压测)已接入 PIE 和 Development。首次有效生成暂停后续回合调度、开启无敌。清除只处理压测对象和队列，重开恢复正常回合。没有改动地图、蓝图或原十回合配置。
- Win64 Development Editor、Development Game、Shipping Game 编译通过。Shipping 可执行文件中未检出五条命令名。复用已烘焙资源生成独立 Development 包，该旧包已清理，当前测试使用 ServiceDepot-Demo。包内验证室内 20 只追击、室外分帧 10 只选窗、HUD 和清除归零，见 `Saved/Logs/StressPackHUD.log` 与 `Saved/StressPackHUD.png`。
- 有渲染 PIE 验证了参数拒绝、免伤开关、室内距离及移动、队列速率与取消、击杀不奖励、两次 50 只累加、室外同帧 200 只、面板开关。另一次验证了翻窗入室、重开恢复、清除保留原回合僵尸、杀死原回合僵尸后不再补刷。见 `Saved/Logs/StressFinal.log` 和 `Saved/Logs/StressResume.log`。
- 室内 100 只时 PIE 出现光追几何内存预算警告（请求 693.403 MiB，预算 400 MiB），见 `Saved/Stress100.png`。未修改渲染参数。各档持续帧时间和主要瓶颈仍需在同一画质、视角下采样，记录后更新本页。
