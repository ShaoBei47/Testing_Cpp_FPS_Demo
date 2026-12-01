# 开发交接

更新时间 `2026-12-01`。提交基线 `93155ec`。当前阶段增加 `2.0` 倍爆头伤害，并将头部肢解限制为本次爆头致死时触发，已在 `L_ZombieTest_Whitebox` 有渲染 PIE 验证。当前工作树含未提交的僵尸源码、地图和动画资产，以及前阶段的武器、UI 改动。接续时保留现有改动，提交 `.uasset` 和 `.umap` 时核对 Git LFS。

## 当前状态

室外的 `Zombie_Whitebox` 按完整路径长度选窗，走到 `Zombie_Window_Main`，逐块挥击拆板，播放 V3 翻越，再在室内发现玩家、绕障追击、停步近战、重新追击或丢失目标后待机。白盒另有一只室内测试僵尸。外侧围挡隔开室内导航，室内低障碍用于绕行验收。玩家占住默认落点时，僵尸可改从窗内侧边落地。 [白盒地图](../Content/Maps/ZombieTest/L_ZombieTest_Whitebox.umap) · [稳定架构](architecture.md#僵尸-statetree)

待机、行走、跑步、近战、拆板和受击采用 `ZombieAnimationPack` 的重定向动作，翻窗沿用 V3。拆板使用 `Attack_D` 的独立副本，以 `1.75×` 播放，时间轴 `0.50 s` 的通知拆一块板，最后一挥结束才翻窗。近战用另一份蒙太奇，以 `2.25×` 播放约 `0.89 s`，目前在攻击开始时结算伤害。 [拆板动画](../Content/Zombie/Animation/Pack/AS_ZombiePack_BoardStrike.uasset) · [拆板蒙太奇](../Content/Zombie/Animation/Pack/AM_ZombiePack_BoardStrike.uasset) · [近战蒙太奇](../Content/Zombie/Animation/Pack/AM_ZombiePack_Melee.uasset)

僵尸默认 `100` 生命，枪械默认每发 `20` 点伤害。C++ 点伤害命中 `head` 骨骼时按 `2.0` 倍结算，默认一发爆头扣 `40`。`BP_ZombieEnemy` 用 `Sk_Body` 驱动头和四肢，`ApplyDismemberment` 对 `head` 命中检查结算后的 `bIsDead`，存活时保留头部，致死时调用 WWG。蓝图将致死头部命中传入 WWG 的局部伤害下限设为头部阈值 `5`，保证剩余生命不足 `5` 时也能断头，实际扣血和返回伤害仍按 C++ 结算。断任一侧腿后，动画蓝图切到 `BS_ZombieCrawl`，地面速度上限为 `120 cm/s`。 [敌人蓝图](../Content/Zombie/AI/BP_ZombieEnemy.uasset) · [受击蒙太奇](../Content/Zombie/Animation/Pack/AM_ZombiePack_HitReact.uasset) · [WWG 肢解组件](../Content/WWG_ZombieLite/Blueprints/AC_dismemberment.uasset)

## 关键代码与资产入口

| 文件与类 | 接续时先看 |
| --- | --- |
| [ZombieAIController.cpp](../Source/Testing_Cpp_FPS_Demo/Private/ZombieAIController.cpp) · [ZombieAIController.h](../Source/Testing_Cpp_FPS_Demo/Public/ZombieAIController.h) | `AZombieAIController::OnPossess()` 启动树，`SelectWindow()` 比较完整路径，`RejectSelectedWindow()` 释放使用权并记录失败候选，`OnTargetPerceptionUpdated()` 保存可见玩家和最后可见位置。 |
| [ST_Zombie](../Content/Zombie/AI/ST_Zombie.uasset) · [ZombieStateTreeTasks.cpp](../Source/Testing_Cpp_FPS_Demo/Private/ZombieStateTreeTasks.cpp) · [任务声明](../Source/Testing_Cpp_FPS_Demo/Private/ZombieStateTreeTasks.h) | StateTree 资产定义分支和转移。`FZombieApproachWindowTask` 与 `FZombieCheckWindowTask` 负责到位和占窗，`FZombieBreakBoardsTask` 与 `FZombieVaultWindowTask` 执行动作，`FZombieTargetCondition` 与追击、近战、搜索任务负责室内切换。 |
| [ZombieEntryWindow.cpp](../Source/Testing_Cpp_FPS_Demo/Private/ZombieEntryWindow.cpp) · [ZombieEntryWindow.h](../Source/Testing_Cpp_FPS_Demo/Public/ZombieEntryWindow.h) | `AZombieEntryWindow::GetApproachPoint()` 按有板或空窗返回不同站位，`TryClaim()` 和 `Release()` 管理独占，`TryRemoveBoard()` 递减板数并关闭对应木板的显示和碰撞。站位和板引用可在窗口实例上配置。 |
| [ZombieCharacter.cpp](../Source/Testing_Cpp_FPS_Demo/Private/ZombieCharacter.cpp) · [ZombieCharacter.h](../Source/Testing_Cpp_FPS_Demo/Public/ZombieCharacter.h) · [AnimNotify_ZombieBoardImpact.cpp](../Source/Testing_Cpp_FPS_Demo/Private/AnimNotify_ZombieBoardImpact.cpp) | `BreakWindowBoard()` 播放蒙太奇，`UAnimNotify_ZombieBoardImpact::Notify()` 调用 `CommitWindowBoardStrike()`，结束和退出任务时清理挥击状态。`FindVaultLanding()`、`BeginWindowVault()`、`UpdateWindowVault()`、`CancelWindowVault()` 负责选落点、扫掠和中断恢复。`SetChasing()` 切换速度，`CanMelee()` 和 `TryMeleeAttack()` 管理攻击门禁与结算。 |
| [BP_ZombieEnemy](../Content/Zombie/AI/BP_ZombieEnemy.uasset) · [ABP_ZombieEnemy](../Content/Zombie/AI/ABP_ZombieEnemy.uasset) · [混合空间](../Content/Zombie/Animation/Pack/BS_ZombiePackLocomotion.uasset) | 调整动画表现从蓝图类默认值、`GroundSpeed` 和混合空间入手。调整翻窗姿势从 [V3 蒙太奇](../Content/Zombie/Animation/AM_Zombie_WindowVault_V3.uasset) 入手。 |
| [AWeaponBase.cpp](../Source/Testing_Cpp_FPS_Demo/Private/AWeaponBase.cpp#L90) · [ZombieCharacter.cpp](../Source/Testing_Cpp_FPS_Demo/Private/ZombieCharacter.cpp#L250) | `FireTracing()` 将射线结果作为点伤害派发。`TakeDamage()` 处理整体血量和死亡，`OnZombieHit` 与 `OnZombieDied` 由敌人蓝图接表现。 |
| [uproject](../Testing_Cpp_FPS_Demo.uproject) · [Build.cs](../Source/Testing_Cpp_FPS_Demo/Testing_Cpp_FPS_Demo.Build.cs) · [DefaultEngine.ini](../Config/DefaultEngine.ini) | StateTree 和 GameplayStateTree 插件已启用，模块依赖包含导航与 StateTree。当前默认启动图为 WWG 的 `MP_Gameplay`，本项目回归需显式打开白盒图。 |

## 已验证与排查结论

本阶段用 UE 5.8.2 的有渲染 PIE 验证。以下日志均位于 Git 忽略的 `Saved/Logs/`。`2026-11-30` 及更早记录覆盖各自版本，当时头部采用普通伤害和非致死肢解规则；早期专项结果采用 `-NullRHI`。

| 范围 | 已验证结果与线索 |
| --- | --- |
| 2026-12-01 爆头倍率与致死断头 | `ZombieHeadshotBuild.log` 记录 Development Editor 构建成功。`ZombieHeadshotPIE_2.log` 最后一轮 `ZOMBIE_HEADSHOT_PASS True` 覆盖四项。实际武器 `FireTracing()` 命中 `head` 后生命 `100 → 60`，头网格和物理约束保持完整；使用同一命中结果继续派发基础伤害 `20`、`10`，生命依次 `60 → 20 → 0`，仅最后一次切为 `Sk_HeadDamaged` 并断开头部约束。另测普通伤害将生命减为 `1`，基础伤害 `0.5` 的爆头结算 `1` 并断头，死亡后追加点伤害返回 `0`。躯干实枪扣 `20`，随后普通伤害致死仍保留头部。右臂实枪命中 `lowerarm_r` 扣 `20` 并断臂，头部保持完整。测试相机固定到胶囊，瞄准期间使用 `0.25` 时间缩放，截图前恢复 `1.0`。脚本为 `Saved/ZombieHeadshotPIE.py`，结果与截图在 `Saved/ZombieDismemberment/headshot*`，已核对存活保头与低血量致死断头画面。本轮覆盖受影响的伤害与肢解链路，入侵、爬行和近战沿用下方前阶段结果。 |
| 受击构建和蓝图 | `ZombieHitBuild.log` 记录 Win64 Development Editor 编译和 DLL 链接成功。`ZombieHitAuthor.log` 和 `ZombieArmPhysicsAuthor.log` 记录受击蒙太奇与敌人蓝图配置、编译和保存。 |
| 枪械受击与拆板时死亡 | `ZombieDamageCorePIE.log` 记录实枪命中躯干 `spine_04`，生命 `100 → 80` 并播放受击蒙太奇。打空和打到挡墙时均保持 `80`。拆板起手时注入致死伤害，AI 脱离、胶囊关闭、网格进入布娃娃，三块板仍在。补生的僵尸成功占窗并拆板。`ZombieDamageHeadPIE.log` 复测头部 `head` 命中，单发扣 `20` 并播放受击蒙太奇。 |
| WWG 五部位肢解与爬行 | `ZombieDismembermentFinalPIE.log` 的 `final-fixed` 首次用枪械输入完成五项。`final-verified` 固定测试相机，直接调用实际武器的 `FireTracing()` 复核五项，均验证断开物理约束并切换对应网格。每次命中将生命从 `100` 扣到 `80`，重放 `1` 点伤害后为 `79`。双腿用例各测得约 `102 cm/s` 爬行，骨盆在采样时降低约 `72 cm`。截图和 `final-verified.json` 在 `Saved/ZombieDismemberment/`。 |
| 当前入侵、拆板与死亡回归 | 同一份 `ZombieDismembermentFinalPIE.log` 记录三次挥击将木板从 `3 → 2 → 1 → 0` 并完成 V3 落地。室内绕障、近战冷却、再次追击和丢失后回待机通过。测试只在 PIE 副本中移除额外室内僵尸以隔离单只入侵者。V3 中致死也通过，停止控制器并切为布娃娃。 |
| V3 翻窗时死亡 | `ZombieDamageVaultPIE.log` 在 V3 蒙太奇期间注入致死伤害，AI 脱离，胶囊关闭，网格进入布娃娃，室内标记未被置位。 |
| 动作中的非致死受击 | `ZombieDamageContinuePIE.log` 在拆板和 V3 翻窗期间各注入 `10` 点伤害。两个蒙太奇继续，三块板全部移除，僵尸仍成功落地，剩余生命 `80`。 |
| 入侵和室内战斗回归 | `ZombieDamageCombatRegressionPIE.log` 使用当前模块化网格，从选窗和拆板跑到 V3 落地、绕障、近战、再次追击与丢失目标后待机。记录三次近战蒙太奇及三次 `10` 点伤害。 |
| 拆板阶段构建和蓝图 | `ZombieBoardStrikeReachBuild.log` 记录 UHT、C++ 编译及常规 DLL 链接成功。`ZombieBoardAssetReach.log` 记录当时的拆板蒙太奇和 `BP_ZombieEnemy` 编译保存。 |
| 空窗、选窗和翻窗恢复 | 早期 `ZombieAIPhase1PIE.log` 验证空窗播放 V3 并落地。`ZombieAIWindowChoicePIE.log` 用三个候选验证跳过直线近但不可达的窗，选择最短完整路径。`ZombieCloseWindowInterruptRetry.log` 验证主动打断 V3 后回到外侧、恢复网格高度和行走，再次翻窗成功。 |
| 最新拆板 | `ZombieBoardReachPIE.log` 验证三次挥击各移除一块板。第一挥起手时有三块板，每次命中通知后，可见和启用碰撞的板数同步从 `3 → 2 → 1 → 0`，收招后播放 V3 并落地。`ZombieBoardReachInterruptPIE.log` 验证命中前打断保留木板，随后重挥成功。早期站位在导航边界外，无法找到完整路径。现用可达站位和保留前探的拆板动画。 |
| 最新室内战斗 | `ZombieBoardReachCombatPIE.log` 验证翻窗后实际双脚交替摆动、追击达到 `350 cm/s`、绕障、`120 cm` 范围内停步命中、`1 s` 冷却、拉开后再追、丢失目标后待机。记录三次近战蒙太奇和三次 `10` 点伤害。 |
| 翻窗后的滑步 | `ZombieStrideBefore.log` 显示落地后 V3 已退出且动画蓝图读到正常追击速度，但跑步姿势摆幅不足。单独采样重定向跑步片段有完整腿部动作。关闭网格插值并重建混合空间采样后，`ZombieStrideFixed.log` 从磁盘读回资产，验证跑步摆幅由约 `10 cm` 恢复到约 `211 cm`。 |
| 玩家贴窗 | `ZombieCloseWindowBefore.log` 把卡住定位为默认落点被玩家胶囊占用。`ZombieBoardReachPlayerAtWindowPIE.log` 在最新拆板版本复验，玩家留在原位，僵尸完成拆板、从侧边落地并触发近战。 |

手动复现可在白盒 PIE 从出生处经 `SERVICE` 门到地堡南侧木板窗。五部位与姿势验证脚本为 `Saved/ZombieDismembermentPIE.py`，其余可复用 `Saved/ZombieDamagePIE.py`、`Saved/ZombieBoardStrikePIE.py`、`Saved/ZombieStridePIE.py` 和 `Saved/ZombieCloseWindowPIE.py`。

后续按 [AGENTS.md 的验证策略](../AGENTS.md#验证策略) 选择范围，大部分逻辑优先使用编译、静态检查、单元或自动化测试。PIE 聚焦必须观察的运行时集成，高风险核心玩法和跨系统改动需明确地图、初始条件、操作与预期结果。UE Python 接口排错、WWG 数组顺序与会话复用经验见 [UE Python 与 WWG 接入](guides/ue-python-wwg.md)。必要的 PIE 尽量合并到已有会话，已有通过结果仅在相关变化或失败时复测。

## 未完成与后续入口

1. **近战命中时序待设计和实现。** 如继续打磨单只僵尸，建议先确认是否将对玩家的伤害移到挥击命中通知。入口为 `TryMeleeAttack()` 和 `AM_ZombiePack_Melee`。验收应覆盖命中前中断、目标离开范围或被遮挡、单次挥击只结算一次。当前实现仍在启动蒙太奇时扣血。
2. **玩法扩展待实现或专项验收。** 波次生成、玩家修板、多个存活僵尸争用窗口，以及断腿后的拆板、翻窗和近战动作适配待接入或验证。侧边落点当前针对本地玩家 0。扩展窗口时从 `AZombieEntryWindow` 的占用与木板状态、`AZombieAIController` 的选窗和 `FindVaultLanding()` 入手。
3. **验证边界。** 当前拆板命中是资产时间通知，木板从 `BoardActors` 的末项向前逐块移除。多人和打包待验证。加载 `Sk_Zombie_Skeleton` 仍记录缺少 `/Engine/EngineMeshes/Humanoid` 的警告，现有 PIE 可以完成，打包前需核实依赖。

## 此前阶段保留事项

- 武器 UI 已接入 `UI_WeaponUI` 和 `OnAmmoChanged`，前阶段 PIE 确认默认枪图标可见。当前保存版本仍待完整验收弹量链 `30 / 210 → 29 / 210 → 30 / 209`，包括插入前保持原弹量、连发刷新、缺纹理和无武器。切枪、丢弃与空引用门禁待接入。 [武器 UI 架构](architecture.md#武器-ui)
- 此前开火直连和后坐力回正已通过当时的 PIE，证据在 `FireDispatchPIE.log` 与 `FireDispatchFocusedPIE.log`。武器与 UI 的当前版本专项回归仍待执行。

### 换弹后续事项

- 换弹接受后和最后一发打空时仍需联动停止连发并结算回正。`ApplyReload()` 的换弹轮次及重复或过期通知校验待接入。继续时按 ADR 验证 `27 / 2 → 29 / 0`、单侧蒙太奇中断、无备弹或满弹、换弹中禁火与恢复。 [换弹设计与验收](adr/0001-reload-ammo-timing.md)
