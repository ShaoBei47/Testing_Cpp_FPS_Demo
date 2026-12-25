# COD 僵尸模式复刻 Demo

**Unreal Engine 5.8 · C++ · Blueprint · 单人第一人称射击**

个人开发的《使命召唤》（Call of Duty）僵尸模式玩法复刻。守住维修站的 5 扇窗，抵御 **10 波共 85 只僵尸**。击杀僵尸和修窗都能赚取金币。余额跨波保留，可用于购弹和提升生命上限。

**[下载 Windows 64 位体验包（638 MiB）](https://github.com/ShaoBei47/Testing_Cpp_FPS_Demo/releases/latest/download/COD-Zombies-Demo-Win64.zip)**　·　[版本说明](https://github.com/ShaoBei47/Testing_Cpp_FPS_Demo/releases/latest)　·　[操作指南](#操作指南)　·　[项目看点](#项目看点)　·　[源码导航](#技术架构)

完整解压 ZIP，双击顶层的 `Testing_Cpp_FPS_Demo.exe` 即可游玩，无需安装 UE5。

![维修站内的第一人称射击场景](docs/portfolio/service-depot.png)

*Win64 Development 打包版实机截图，摄于多僵尸压力测试。*

## 项目看点

- **[性能优化](#实测结果)**　在打包版中同帧生成 100 只室外僵尸，生成后第 2～17 秒的平均帧率从 **52.93 提升至 74.67 FPS（+41.1%）**。通过 Unreal Insights 定位开销，关闭僵尸网格的光追可见性，降低远处僵尸的动画更新频率，并将同时投射动态阴影的僵尸限制在 16 只以内。
- **[僵尸 AI](docs/guides/zombie-ai-interview.md)**　用 StateTree 驱动选窗、拆板、翻越和室内追击。AI 按 NavMesh 可达路径长度选窗，多只僵尸可合力拆板。窗口独立预留 3 个落点，允许 3 只僵尸同时翻越，动作中断或角色死亡时释放对应落点。
- **[后坐力回正](docs/modules/recoil-recovery.md)**　将鼠标输入与武器后坐力偏移分开记录。停火时计入松键当帧的鼠标输入，只平滑收回玩家尚未压掉的垂直后坐力。玩家已将准星压到开火基准或更低时，视角保持在停火位置，水平方向也不回拉。
- **[经济组件与交互对象](docs/adr/0002-interaction-ownership.md)**　玩家交互组件通过 `IInteractable` 把请求交给目标。购弹和生命上限升级通过 `TryPurchase` 在交付成功后扣款。修窗由交互组件计时，窗口复核翻越状态并恢复木板，经济组件在修复成功后发奖。

## 操作指南

| 按键 | 操作 |
| --- | --- |
| W / A / S / D · 鼠标移动 | 移动 · 转动视角 |
| 鼠标左键 · 右键 | 按住连射 · 切换瞄准 |
| 左 Shift · R | 切换奔跑 · 换弹 |
| 点按 E | 对准附近的补给点购弹，或在生命升级点提升生命上限 |
| 按住 E | 对准缺板的窗口连续修窗，每 2.5 秒修好一块，获得 20 金币 |

准备、刷怪和清场期间都能修窗。看到「按住 E 修窗」后按住 E，左上角会显示当前木板的修复进度。僵尸拆板时仍能修。如果有僵尸开始翻越这扇窗，修复就会中断。松开 E、移开准星或走远也会清空当前进度，需重新按住 E。

> 以上操作适用于当前源码。`v1.0.0` 仅在准备期允许修窗，点按 E 每块花费 120 金币。下载体验包时请留意[版本说明](https://github.com/ShaoBei47/Testing_Cpp_FPS_Demo/releases/latest)。

若启动时提示缺少 Visual C++ 运行库，可运行包内的 `Engine/Extras/Redist/en-us/vc_redist.x64.exe`。

## 核心功能

| 系统 | 实现内容 |
| --- | --- |
| 第一人称战斗 | 射线开火、定时连发、瞄准与奔跑、弹匣及备弹、可平滑回正的后坐力、命中反馈与弹药 HUD。 |
| 僵尸入侵 AI | 根据 NavMesh 完整路径选窗，支持多只僵尸共同拆板、同时翻窗、分散落地及室内追击。 |
| 受击与死亡 | C++ 统一生命值和点伤害结算，支持骨骼命中、2 倍爆头伤害、接入 WWG 肢解组件、断腿爬行及布娃娃死亡。 |
| 回合生存 | 5 个室外刷怪点轮转，10 波共 85 只，准备期、刷怪、清场、胜负和重生。管理在场上限与尸体回收。 |
| 局内经济 | 击杀和修窗奖励、跨波余额、付费购弹、生命上限升级，以及长按进度和交互提示。 |

## 技术架构

C++ 负责玩法状态、碰撞与伤害结算、回合调度及组件事务。Blueprint、Animation Blueprint、Montage 和 UMG 负责武器、角色动画与界面表现。AnimNotify 将动画关键时点回传到 C++ 结算逻辑。

```mermaid
flowchart TD
    Input["Enhanced Input"] --> Player["AMyCharacter"]
    Player --> Weapon["AWeaponBase"]
    Player --> Interaction["UPlayerInteractionComponent"]
    Player --> Economy["UPlayerEconomyComponent"]
    Interaction --> Targets["IInteractable 交互目标"]
    Targets -->|购买 TryPurchase| Economy
    Targets -->|长按修窗| Window["AZombieEntryWindow"]
    Window -->|RewardBoardRepair| Economy
    Weapon -->|点伤害| Zombie["AZombieCharacter"]
    Round["AZombieRoundManager"] -->|分波生成| Zombie
    Zombie -->|死亡通知| Round
    Round -->|击杀奖励| Economy
    AI["AZombieAIController"] -->|启动| Tree["ST_Zombie 与 C++ Tasks"]
    Tree -->|行为驱动| Zombie
    Tree -->|窗口检查| Window
    Zombie -->|投影管理| Shadow["UZombieShadowSubsystem"]
```

| 模块 | 职责与源码 |
| --- | --- |
| 输入、武器 | [AMyCharacter](Source/Testing_Cpp_FPS_Demo/Private/MyCharacter.cpp)、[AWeaponBase](Source/Testing_Cpp_FPS_Demo/Private/AWeaponBase.cpp) |
| AI 与窗口 | [AZombieAIController](Source/Testing_Cpp_FPS_Demo/Private/ZombieAIController.cpp)、[StateTree Tasks](Source/Testing_Cpp_FPS_Demo/Private/ZombieStateTreeTasks.cpp)、[AZombieEntryWindow](Source/Testing_Cpp_FPS_Demo/Private/ZombieEntryWindow.cpp) |
| 动作与伤害 | [AZombieCharacter](Source/Testing_Cpp_FPS_Demo/Private/ZombieCharacter.cpp) |
| 回合、经济与交互 | [AZombieRoundManager](Source/Testing_Cpp_FPS_Demo/Private/ZombieRoundManager.cpp)、[UPlayerEconomyComponent](Source/Testing_Cpp_FPS_Demo/Private/PlayerEconomyComponent.cpp)、[UPlayerInteractionComponent](Source/Testing_Cpp_FPS_Demo/Private/PlayerInteractionComponent.cpp)、[IInteractable](Source/Testing_Cpp_FPS_Demo/Public/Interactable.h) |
| 性能与压测 | [UZombieShadowSubsystem](Source/Testing_Cpp_FPS_Demo/Private/ZombieShadowSubsystem.cpp)、[ZombieStressTest](Source/Testing_Cpp_FPS_Demo/Private/ZombieStressTest.cpp) |

[完整架构说明](docs/architecture.md)

## 关键技术实现

### 僵尸 StateTree 与多角色翻窗

StateTree 由 14 个状态、23 条显式转移和 11 个 C++ Task 组成。Controller 遍历候选窗口并比较可达的完整导航路径长度。窗口维护木板状态、使用者集合和落点预留。角色执行动作、胶囊移动及伤害判定。

```mermaid
flowchart LR
    Find["按路径选窗"] --> Approach["接近窗口"] --> Check{"窗口检查"}
    Check -->|有木板| Break["逐板拆除"] --> Check
    Check -->|无板且有落点| Vault["翻窗"] --> Chase["室内追击"]
    Chase -->|满足距离与遮挡条件| Melee["近战"]
    Melee -->|目标离开攻击范围| Chase
    Check -->|落点占满| Wait["等待空位"] --> Check
    Vault -->|翻越失败| Retry["释放占用并重选"] --> Find
    Approach -->|接近失败| Retry
```

- **多角色入侵**  同窗僵尸共享窗口并在接近和翻越期间互相忽略移动碰撞。每次有效挥击由 AnimNotify 触发一次木板结算，中心及两侧落点独立预留，最多支持 3 只同时翻越。
- **动画与物理同步**  根据翻窗蒙太奇根骨水平进度驱动胶囊扫掠，起跳前和落地前检查导航与碰撞空间。动作受阻、中断或死亡时释放预留并恢复对应移动状态。
- **专项验证**  单窗 8 只僵尸测试全部入室。另一组 8 只测试记录到最多 5 只同时挥击、3 只同时翻越，翻越途中击杀 1 只后，存活的 7 只全部入室。

[AI 实现与回归细节](docs/guides/zombie-ai-interview.md)

### 后坐力回正

角色分别记录控制器朝向和武器偏移，松开开火键后等当帧鼠标输入生效，再计算需要回收的俯仰角。假设开火前瞄准 10°，射击抬升 5°，玩家同时向下压枪 2°，停火时看向 13°。此时只需回收 3°。如果玩家已压到 9°，就保持在 9°。水平朝向在停火时写回控制器。

[状态转换与边界用例](docs/modules/recoil-recovery.md)

### 经济组件与交互对象

[修窗](docs/modules/player-economy.md#长按修窗与奖励)时，交互组件持续检查距离、视线和目标。窗口根据僵尸的实际翻越状态判断能否继续修复。选窗、靠近或拆板都不会锁窗。零余额也能开始修窗。

```mermaid
sequenceDiagram
    participant I as 玩家交互组件
    participant W as 窗口
    participant E as 经济组件
    I->>W: GetHoldDuration / CanHoldInteraction
    loop 按住 E 且始终对准同一扇可修窗口
        I->>W: 每帧检查 CanHoldInteraction
        opt 累计满 2.5 秒
            I->>W: TryInteract
            W->>W: 复核条件并恢复最近拆除的木板
            opt 修复成功
                W->>E: RewardBoardRepair
                E->>E: 增加 20 金币并广播余额变化
            end
        end
    end
```

[弹药补给点](Source/Testing_Cpp_FPS_Demo/Private/AmmoSupplyPoint.cpp)和[生命升级点](Source/Testing_Cpp_FPS_Demo/Private/HealthUpgradePoint.cpp)共用 `TryPurchase`，分别负责补充备弹和升级生命上限。新增付费对象只需实现交互接口并提供交付操作，经济组件无需按商品类型增加分支。

## 性能分析与优化

### 100 只僵尸压力测试

实现了 Development 专用压测命令，支持室内追击、室外同帧或分帧生成、存活与入室计数以及清除测试对象。使用 Unreal Insights 分析 GameThread 和 GPU 时间线，定位骨骼网格光追几何更新、动画求值与动态阴影等开销。

![优化前的室内 100 只僵尸压力诊断](docs/portfolio/stress-100-before.png)

优化前 PIE 诊断截图。100 只僵尸在室内时出现光追几何预算警告（请求 693.403 MiB，预算 400 MiB）。以下 FPS 对比来自独立的打包版室外压测录制。

### 优化策略

| 优化项 | 处理方式 |
| --- | --- |
| 骨骼网格光追 | 通过临时关闭骨骼网格光追定位 GPU 开销，随后关闭僵尸身体、头部和四肢的光追可见性。 |
| 动画更新频率 | 对距玩家超过 6 m、满血且处于普通状态的僵尸启用 URO，蒙太奇、拆板、翻窗、近战、受击及死亡恢复原有更新策略。 |
| 动态阴影距离滞回 | 距玩家超过 12 m 时关闭动态投影，回到 10 m 内恢复，10～12 m 保持上次距离状态。 |
| 动态投影预算 | `UZombieShadowSubsystem` 以世界为单位每 0.2 s 分配投影名额，上限 16 只，优先存活且靠近玩家的僵尸，对已有投影者设置 1 m 优先余量。 |

### 实测结果

**入室高峰前，平均帧率由 52.93 FPS 提升至 74.67 FPS，提升 41.1%。**

测试环境为 UE 5.8、Win64 Development 打包版、1280×720，维修站室外同帧新增 100 只僵尸，玩家正常移动和射击。以生成时刻为零点，取第 2～17 秒的游戏帧计时，平均 FPS = 1000 / 平均帧耗时（ms）。

| 手测录制 | 平均 FPS | P95 帧耗时（ms） |
| --- | ---: | ---: |
| 2026-12-19 优化前 A（StressTest1） | 52.89 | 22.96 |
| 2026-12-19 优化前 B（StressTest2） | 52.96 | 22.80 |
| 2026-12-22 最终优化版（Test07） | **74.67** | 17.16 |

提升幅度使用两次优化前手测平均 FPS 的算术平均值 52.93，与 Test07 的 74.67 比较。跨版本真人手测的视角、击杀数量和入室进度存在差异，结果反映该测试条件下的综合优化表现。

进入密集入室阶段后，另有 Test06 和 Test07 的同区间对照，重点验证 16 只动态投影上限。

| 指标（生成后 35～51 秒） | Test06 | Test07 | 变化 |
| --- | ---: | ---: | ---: |
| 平均 FPS | 49.20 | 60.53 | +23.0% |
| GPU ShadowDepths（ms） | 7.04 | 2.53 | −64.1% |
| P95 帧耗时（ms） | 24.13 | 20.07 | −16.8% |
| 超过 16.67 ms 的帧占比 | 91.36% | 40.76% | −50.60 个百分点 |

[性能优化日志](docs/performance-log.md) / [100 只僵尸初始压测](docs/guides/zombie-stress-100.md) / [固定视角专项对照](docs/guides/zombie-fixed-view.md)

## 验证范围

- **长按修窗**  Win64 Development Editor 和 Game 构建通过。维修站有渲染 PIE 验证了零余额连修三块共获 60 金币、边拆边修、翻窗打断与重按、多只僵尸同时翻越时禁修，以及提示和进度显示。新规则下的十波收支待复测。
- **回合集成（付费修窗时期）**  经济系统阶段通过两次有渲染 PIE 自动化通关，每局 10 波、85 次有效击杀，同时校验购弹、修窗、余额及通关状态。第 10 波在场峰值为 8 只。 [十波回归记录](docs/guides/economy-balance.md)
- **动态阴影优化回归**  Win64 Development Editor、Game 编译以及维修站打包通过，专项 PIE 检查覆盖近远投影切换、20 只近距僵尸共用 16 个投影名额、翻窗中断恢复、近战扣血、爆头及断肢爬行。

- **试玩版**  Win64 Shipping 包已通过解压和离屏启动检查。上面的帧率数据来自 Development 版的专项压测。

## 从源码运行

1. 安装 Unreal Engine 5.8、Visual Studio 的「使用 C++ 的游戏开发」工作负载和 Git LFS。克隆仓库后，在项目根目录运行 `git lfs pull`。
2. 右键 [Testing_Cpp_FPS_Demo.uproject](Testing_Cpp_FPS_Demo.uproject) 生成 Visual Studio 项目文件。用 `Development Editor | Win64` 配置编译项目。
3. 打开工程，进入默认地图 [L_ServiceDepot_Whitebox](Content/Maps/ServiceDepot/L_ServiceDepot_Whitebox.umap)，点击「运行」。对准补给点，点按 **E** 购弹，或对准缺板窗口按住 **E** 修窗。

[回合配置与压测命令](docs/modules/zombie-rounds.md)
