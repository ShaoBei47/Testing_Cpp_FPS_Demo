# 开发交接

更新时间 `2026-12-09`，整理时 HEAD 为 `ed84012`。先读 [AGENTS.md](../AGENTS.md)，再按任务查 [架构](architecture.md#僵尸-statetree) 和 [UE Python 与 WWG 接入](guides/ue-python-wwg.md)。接续时核对当前工作树并保留已有改动，资产提交使用 Git LFS。

## 本次目标与完成状态

### 僵尸回合刷新（已接入维修站）

维修站关卡已保存一个 `Zombie Round Manager`、五个室外 `Zombie Spawn` 点和十回合正式配置，移除该图原来的五只预置僵尸。运行时生成 `BP_ZombieEnemy`，由现有 Controller 和 StateTree 接管。`AZombieRoundManager` 通过角色死亡事件记账，玩家死亡立即停刷。回合开始时按配置为 `BP_VIRTUS` 补足备弹差额。 [僵尸回合与刷怪](modules/zombie-rounds.md) · [管理器源码](../Source/Testing_Cpp_FPS_Demo/Private/ZombieRoundManager.cpp)

Win64 Development Editor 构建通过，见 `Saved/Logs/ZombieRoundsBuild.log`。保存关卡后在独立编辑器中重新打开，核对五个刷怪点、五扇窗及十回合配置。随后用有渲染 PIE 运行两个短回合，测试值只在内存中覆盖，结束后核对磁盘地图哈希与测试前一致。见 `Saved/ZombieRoundsPIE.py` 和 `Saved/Logs/ZombieRoundsRenderedPIE.log` 的 `ZOMBIE_ROUNDS_PIE_PASS`。

- 第一轮总计 4 只，上限 2 只。达到上限时待刷 2 只，保持在场 2 只，随后击杀逐一补位；待刷为零仍要等在场清空才进入下一轮准备。五个点均在两轮内成功生成，五只运行时 AI 均选到窗。Loading 和 Parts 窗均拆完三块板并开始翻窗，Loading 僵尸完成落地。
- 第二轮总计 3 只。出现首只时待刷 2 只，脚本对玩家派发致死伤害，状态立即进入 `Lost`。再击杀在场僵尸后继续观察 `2.75 s`，超过两个测试刷新间隔，待刷数始终为 2。核对了首轮 `80 HP`、第二轮 `95 HP` 的临时生成值及第二轮备弹从 `210` 补到 `220`，弹匣保持 30。
- 待验收正式十回合节奏、最后回合胜利、高回合争窗、刷点阻塞重试和异常销毁补位。两轮 PIE 使用脚本派发伤害，武器命中和 HUD 画面由各自专项验证覆盖。

### 维修站白盒

[L_ServiceDepot_Whitebox](../Content/Maps/ServiceDepot/L_ServiceDepot_Whitebox.umap) 是独立可玩关卡。在内容浏览器打开后按 Play，从主维修车间出生。仓储侧经过零件仓和工具间，设备侧经过值班室和机电间，两侧经后勤走廊返回车间。当前版本由回合管理器从室外刷新僵尸。

早期预置僵尸版本的有渲染 PIE 中，五窗木板均依次从三块降至零，五只僵尸均播放 V3 并落入室内，玩家随后受到一次近战伤害。玩家逐窗助跑起跳均被空窗挡在室内。重新打开磁盘关卡后，在 PIE 副本移除僵尸，实际驱动玩家走完两条回路和机电间捷径。日志为 `Saved/Logs/DepotPlay.log`，出生视角截图为 `Saved/DepotServiceBay.png`。

维修站室内追击已改为翻窗落地后锁定玩家。单只机电间僵尸在 `-NullRHI` PIE 中通过三项检查：落地前从未看见玩家，仍绕墙追到并命中；追击中失去视野超过两秒、玩家再次换位，仍绕行至新位置并命中；双方中心相距约 95 cm 且隔墙时，持续 1.6 秒未造成伤害。见 `Saved/DepotPursuitPIE.py` 和 `Saved/Logs/DepotPursuitPIE.log`。主编辑器占用常规 DLL，本次通过 Development Editor 带编号模块构建，在新编辑器进程中验证。

### 僵尸系统

本阶段完成僵尸受击和死亡框架、WWG 头部及四肢肢解、断腿爬行、爆头倍率与致死断头，并将拆板通知迁移到蓝图、保留 C++ 拆板结算。

- 单只室外僵尸按完整可达路径选窗，逐块拆板，播放 V3 翻窗，落地后沿导航网格持续追击玩家，靠近且无遮挡时近战。旧白盒另有一只室内测试僵尸，既有单只入侵用例在 PIE 副本中隔离了该实例。
- 默认生命 `100`、枪械基础伤害 `20`，命中 `head` 骨骼按 `2.0` 倍结算。非致死爆头保头，本次爆头致死才进入头部肢解。头与四肢接入 WWG，断任一侧腿切换爬行。
- 用户已创建 `AN_ZombieBoardImpact`、替换拆板蒙太奇通知，并反馈已设为 `Branching Point`、自行完成 PIE 验证。旧 `AnimNotify_ZombieBoardImpact.h/.cpp` 已删除。此迁移记录为用户手动验证，具体中断与恢复用例范围尚未单独确认。
- 当前 `Config/DefaultEngine.ini` 的 `GameDefaultMap` 与 `EditorStartupMap` 均指向 `L_ServiceDepot_Whitebox`，GameMode 为 `BP_FPSGameMode`。

## 关键修改与恢复入口

### 玩家受击表现（蓝图已完成）

`AMyCharacter` 完成实际扣血后调用 `OnPlayerHit(ActualDamage)`，并在 BeginPlay/EndPlay 管理本地泛血控件。`BP_MyCharacter` 检查本地控制后用 Sequence 分出两条执行线。泛血分支检查控件引用并传入角色的 `HealDelay`，从最后一次受击重置恢复计时。抖动分支通过 `TryPlayHitShake` 启动，有效实例锁住 `bHitShakePlaying`，`TL_HitShake` 读取自身播放位置控制强度，`FinishHitShake` 停止实例、清引用和解锁。结束后需等下一击才再启动。

`BP_PlayerHitCameraShake` 的 Perlin 阶段由蓝图统一控制，根模式的 Duration、Blend In、Blend Out 均设为 `0`。角色默认值为强度 `5`、时长 `0.35 s`、淡入 `0.05 s`、淡出 `0.15 s`，播放空间 `CameraLocal`。原 C++ 泛血类已在上一阶段移除，`DefaultEngine.ini` 中保留旧类到 `UserWidget` 的兼容重定向。

12 月 9 日将剩余接线补齐，编译 `BP_MyCharacter` 并保存该角色及抖动资产。维修站有渲染 PIE 以脚本派发伤害，验证零伤害无反馈、首击同时开始抖动且泛血为 `0.4`、约 `0.11 s` 和 `0.26 s` 重复受击继续扣血但实例、进度与当前强度没有重置。自然结束后清空引用且无补播，下一击重新启动，期间最终相机角度有可测变化。随后在抖动活跃期间退出 PIE。结果在 `Saved/VerifyHitShakePIE.json` 及 `Saved/Logs/Testing_Cpp_FPS_Demo.log` 的 `HIT_SHAKE_PIE_RESULT`。本轮没有人工评定强度手感，也没有专项验证抖动中开火回正或泛血淡出的完整等待时间。接线见 [玩家受击表现蓝图](modules/player-hit-feedback-blueprints.md)。

### 已有僵尸功能入口

| 文件、类或资产 | 作用及接续入口 |
| --- | --- |
| [ZombieCharacter.h](../Source/Testing_Cpp_FPS_Demo/Public/ZombieCharacter.h) · [ZombieCharacter.cpp](../Source/Testing_Cpp_FPS_Demo/Private/ZombieCharacter.cpp) | `AZombieCharacter::TakeDamage()` 结算倍率、扣血和死亡，`Die()` 停止 AI、释放窗口并清理动作，`OnZombieHit`、`OnZombieDied` 接蓝图表现。`CommitWindowBoardStrike(Animation)` 已开放 `BlueprintCallable`，校验当前蒙太奇和本次结算机会。 |
| [AWeaponBase.cpp](../Source/Testing_Cpp_FPS_Demo/Private/AWeaponBase.cpp) · [AWeaponBase.h](../Source/Testing_Cpp_FPS_Demo/Public/AWeaponBase.h) | `AWeaponBase::FireTracing()` 使用真实射线结果派发 `ApplyPointDamage`，保留命中组件、骨名和方向。`ShotDamage` 为枪械基础伤害。 |
| [BP_ZombieEnemy](../Content/Zombie/AI/BP_ZombieEnemy.uasset) | `OnZombieHit` 接 `ApplyDismemberment`，有效骨名与致死头部门禁通过后调用 WWG。配置模块化网格、局部阈值、受击和死亡表现。头部局部伤害下限 `5`，用于低血量致死断头。 |
| [ABP_ZombieEnemy](../Content/Zombie/AI/ABP_ZombieEnemy.uasset) · [BS_ZombieCrawl](../Content/WWG_ZombieLite/Animations/BS_ZombieCrawl.uasset) | `IsCrawling` 由角色移动组件的蹲伏状态驱动，通过 `GroundSpeed` 混合爬行动画，动作继续经过 `DefaultSlot`。 |
| [AN_ZombieBoardImpact](../Content/BluePrint/AnimNotify/AN_ZombieBoardImpact.uasset) · [AM_ZombiePack_BoardStrike](../Content/Zombie/Animation/Pack/AM_ZombiePack_BoardStrike.uasset) | 父类 `AnimNotify`。`Received Notify` 从 `Mesh Comp` 获取 Owner，转换为 `ZombieCharacter`，调用 C++ 结算并传入 `Animation`。通知位于蒙太奇 `0.50 s`，播放倍率 `1.75×`。 |
| [AC_dismemberment](../Content/WWG_ZombieLite/Blueprints/AC_dismemberment.uasset) | WWG 的 `Fn_OwnerDamaged` 接收局部伤害、完整命中结果和组件数组，管理部位阈值、替换网格及断约束。接入规则见架构和指南。 |
| [ZombieAIController.cpp](../Source/Testing_Cpp_FPS_Demo/Private/ZombieAIController.cpp) · [ZombieStateTreeTasks.cpp](../Source/Testing_Cpp_FPS_Demo/Private/ZombieStateTreeTasks.cpp) · [ST_Zombie](../Content/Zombie/AI/ST_Zombie.uasset) | 窗口选择、导航、感知与 StateTree 任务。拆板及翻窗退出任务负责清理，室内追击与近战入口集中于此。 |
| [ZombieEntryWindow.cpp](../Source/Testing_Cpp_FPS_Demo/Private/ZombieEntryWindow.cpp) · [白盒地图](../Content/Maps/ZombieTest/L_ZombieTest_Whitebox.umap) · [V3 蒙太奇](../Content/Zombie/Animation/AM_Zombie_WindowVault_V3.uasset) | 窗口占用、木板碰撞与显示、落点和翻越。手动验证可从出生处经 `SERVICE` 门到南侧木板窗。 |

## 技术决策与约束

- C++ 负责血量、伤害、AI、碰撞、窗口占用及玩法校验，动画资产、动画通知和表现配置由蓝图管理。新增 C++ 注释使用中文，蓝图按执行流程排布，保持连线可读。用户本轮自行操作蓝图，后续操作权限以新任务要求为准。
- 伤害与 WWG 局部肢解规则、主网格数组顺序、低血量断头适配及爬行职责见 [僵尸受击与死亡](architecture.md#僵尸受击与死亡)。维护头部局部阈值时同步检查蓝图中的下限 `5`。
- 拆板结算接收来源 `Animation`，每次挥击最多消耗一次结算机会。蓝图通知直接放在拆板蒙太奇中，使用 `Branching Point`。近战当前仍在起手时结算伤害。
- 构建及验证按 [AGENTS.md 的验证策略](../AGENTS.md#验证策略) 选择范围。常规 DLL 更新前关闭编辑器；脚本接口错误先局部修正再复测。`Saved/` 下证据和脚本为本机忽略文件，接续时先确认存在。

## 实际验证与边界

代理的 PIE 地图为 `L_ZombieTest_Whitebox`，UE `5.8.2`。下表日志位于 `Saved/Logs/`，不同日期结果覆盖各自版本。

| 范围 | 执行者、结果与证据 |
| --- | --- |
| 构建与通知迁移 | 代理执行 `ZombieHeadshotBuild.log`、`ZombieBoardBlueprintEntryLinkedBuild.log` 和 `ZombieBoardNotifyCleanupBuild.log` 对应的 Development Editor 构建，均成功。清理后新通知蓝图编译及图节点检查通过，蒙太奇可加载并引用新类。`ZombieBoardNotifyCleanupVerifiedAssets.log` 当时读到 `Queued`，专项断言因此失败；随后用户反馈已改为 `Branching Point` 并完成 PIE。最终配置和 PIE 记为用户手动验证。 |
| 爆头规则，有渲染 PIE | 代理执行 `ZombieHeadshotPIE_2.log` 最后一轮，`ZOMBIE_HEADSHOT_PASS True`。真实武器 `FireTracing()` 爆头使 `100 → 60` 且保头；用同一命中结果派发基础伤害 `20`、`10` 后依次 `60 → 20 → 0`，仅致死时换头网格并断约束。剩余 `1` 生命时基础伤害 `0.5` 的爆头也能致死断头，死亡后追加伤害返回 `0`。躯干命中扣 `20`、随后普通伤害致死保头，右臂命中扣 `20` 并断臂。 |
| WWG 五部位与爬行，有渲染 PIE | 代理执行 `ZombieDismembermentFinalPIE.log`，`final-verified green=True`。头、双臂和双腿均验证对应网格切换、物理约束断开及重复命中。双腿分别触发爬行，采样速度约 `102 cm/s`，骨盆降低约 `72 cm`。这是 11 月 30 日的普通伤害及非致死断头版本，现行头部规则以上一行为准。 |
| 单只入侵、室内战斗与死亡，有渲染 PIE | 同一份 `ZombieDismembermentFinalPIE.log` 记录 `ZOMBIE_BOARD_STRIKE_PIE_PASS`，木板 `3 → 2 → 1 → 0` 后 V3 落地；`ZOMBIE_PIE_PHASE3_PASS` 覆盖绕障、近战冷却、再次追击与丢失后待机；`ZOMBIE_DEATH_PIE_PASS` 覆盖 V3 中死亡、AI 脱离和布娃娃。这些代理记录早于蓝图通知迁移。 |
| 更早的专项回归 | `ZombieBoardReachInterruptPIE.log` 验证拆板命中前中断保留木板、重挥成功；`ZombieDamageContinuePIE.log` 验证拆板与翻窗中非致死受击继续动作；`ZombieDamageCorePIE.log` 验证打空、遮挡及拆板起手死亡后释放窗口。`ZombieCloseWindowInterruptRetry.log`、`ZombieAIWindowChoicePIE.log` 和 `ZombieBoardReachPlayerAtWindowPIE.log` 分别覆盖翻窗中断恢复、最短可达路径选窗及玩家占住落点。早期专项采用 `-NullRHI`，覆盖状态断言。 |

爆头与五部位用例固定测试相机，并在瞄准期间使用 `0.25` 时间缩放，截图前恢复 `1.0`。`Saved/ZombieDismemberment/headshot.json`、`headshot-*.png` 和 `final-verified.json` 保留结果及画面，代理已查看保头、断头和爬行截图。入侵用例在 PIE 副本中移除额外室内僵尸，保存地图保留该实例。

本机脚本入口为 `Saved/ZombieHeadshotPIE.py`、`ZombieDismembermentPIE.py`、`ZombieBoardStrikePIE.py`、`ZombieDamagePIE.py`、`ZombieCloseWindowPIE.py`。旧五部位脚本仍包含非致死断头预期，旧伤害脚本可能自动退出编辑器，复用前需按现行规则调整受影响用例。

## 排查结论与后续工作

已定位的原因可用于排查复发问题。

- 初期 WWG 接入只覆盖单侧手臂，且仅传从属肢体网格会出现 `Invalid Bodies`。数组索引 `0` 改为提供物理体的主网格后解决，现已覆盖五部位。
- 低血量致死头部伤害被剩余生命截断后，可能低于 WWG 头部阈值。蓝图仅对允许肢解的头部命中提高局部输入下限，整体实际扣血仍由 C++ 结算。
- 早期翻窗后滑步定位到混合空间采样和网格插值；重建采样并关闭对应插值后摆幅恢复。玩家贴窗卡住定位到默认落点被胶囊占用，现可选择侧边落点。
- 脚本曾取到额外室内僵尸，或在组件属性修改导致重建后持有旧引用。测试按 `Zombie_Whitebox` 标签选取并重新获取实例引用。接口与编辑器排错经验见指南。

当前接续目标为僵尸回合刷新。其他后续工作见下列入口。

1. **近战命中时序。** `TryMeleeAttack()` 目前起手扣血，后续可设计为挥击命中通知结算。若实施，覆盖命中前中断、离开范围、遮挡和一次挥击只结算一次。
2. **玩法与动作适配。** 修板、多个存活僵尸争窗，以及断腿后的拆板、翻窗和近战动作适配待实现或专项验证。争窗纳入回合刷新验收。侧边落点当前针对本地玩家 0，入口为窗口占用、选窗与 `FindVaultLanding()`。
3. **验证边界。** 多人和打包待验证。此前加载 `Sk_Zombie_Skeleton` 有缺少 `/Engine/EngineMeshes/Humanoid` 的警告，打包前核实依赖。蓝图通知迁移后的中断与恢复专项范围待用户反馈或后续相关任务覆盖。
4. **前阶段武器事项。** 武器 UI 的 `30 / 210 → 29 / 210 → 30 / 209` 完整链路、缺纹理、无武器和切枪等仍待当前版本专项验收。换弹的连发停止、重复或过期通知校验待接入，详见 [武器 UI 架构](architecture.md#武器-ui) 和 [换弹设计与验收](adr/0001-reload-ammo-timing.md)。此前开火直连与后坐力回正证据在 `FireDispatchPIE.log`、`FireDispatchFocusedPIE.log`，其适用范围为当时版本。

本次回合刷新验证见本页首节。既有系统的验证保留各自版本和证据记录。
