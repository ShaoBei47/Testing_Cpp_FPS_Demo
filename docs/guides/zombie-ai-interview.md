# 僵尸 AI 模拟面试

## 1. 面试官：先用一分钟讲清楚僵尸 AI 怎么运转

> 项目用 UE 的 StateTree 做决策。室外僵尸先按 NavMesh 上的完整路径选窗，走到窗前再申请窗口使用权。有木板就逐块拆，拆完重新检查窗口，确认能落地才翻。翻窗成功后，角色恢复行走，状态树先进入室内 `Idle`，随后根据玩家距离和遮挡切换到追击或近战。StateTree 管状态和切换，C++ Controller 管感知、目标和候选窗口，角色执行动作和伤害判定，窗口自己维护木板和唯一使用者。

| 面试官追问 | 负责的模块 |
| --- | --- |
| AI 从哪里启动？ | `BP_ZombieEnemy` 类默认值绑定 `ST_Zombie`。`AZombieAIController::OnPossess()` 把资产传给 `UStateTreeAIComponent` 并启动逻辑。 [敌人蓝图](../../Content/Zombie/AI/BP_ZombieEnemy.uasset) · [Controller](../../Source/Testing_Cpp_FPS_Demo/Private/ZombieAIController.cpp) |
| 谁决定下一步做什么？ | `ST_Zombie` 定义状态层级和转移，`ZombieStateTreeTasks.cpp` 实现任务及转移条件。 [状态树](../../Content/Zombie/AI/ST_Zombie.uasset) · [任务和条件](../../Source/Testing_Cpp_FPS_Demo/Private/ZombieStateTreeTasks.cpp) |
| 谁拥有数据？ | 选中窗口、排除列表和感知记录归每只僵尸的 Controller，是否已入室归角色，窗口使用者和木板数量归窗口 Actor。 [Controller 声明](../../Source/Testing_Cpp_FPS_Demo/Public/ZombieAIController.h) · [角色声明](../../Source/Testing_Cpp_FPS_Demo/Public/ZombieCharacter.h) · [窗口声明](../../Source/Testing_Cpp_FPS_Demo/Public/ZombieEntryWindow.h) |

## 2. 面试官：把项目里的树完整画出来

下面是从 UE 编辑器读取的 `ST_Zombie`，共 14 个状态、23 条显式转移。方括号里的名字是各叶子状态绑定的 C++ 任务。根和两个分组状态没有任务或转移，资产没有全局任务、全局评估器或状态进入条件。 [ST_Zombie](../../Content/Zombie/AI/ST_Zombie.uasset)

```text
Root
├─ Outside
│  ├─ Find Window           [FZombieFindWindowTask]
│  ├─ Approach Window       [FZombieApproachWindowTask]
│  ├─ Check Window          [FZombieCheckWindowTask]
│  ├─ Break Window Boards   [FZombieBreakBoardsTask]
│  ├─ Vault Window          [FZombieVaultWindowTask]
│  ├─ Reject Window         [FZombieRetryWindowTask]
│  └─ Wait for Window       [FZombieWaitWindowTask]
└─ Inside
   ├─ Idle                 [FZombieIdleTask]
   ├─ Chase Player         [FZombieMoveToPlayerTask]
   ├─ Search Last Seen     [FZombieSearchTask]
   └─ Melee                [FZombieMeleeTask]
```

**启动路径**是 `Root → Outside → Find Window`。分组状态按子状态顺序尝试选择，室外任务之间的执行顺序由下表的显式转移推动。`Outside` 和 `Inside` 在资产中都没有基于 `bEnteredPlayableArea` 的进入条件。跨分组发生在 `Vault Window` 成功后直接转入 `Inside / Idle`。 [Epic StateTree 概览](https://dev.epicgames.com/documentation/en-us/unreal-engine/overview-of-state-tree-in-unreal-engine)

### 室外转移

同一状态有多条转移时，表内按资产中的配置顺序列出。**成功**和**失败**分别指 `OnStateSucceeded` 和 `OnStateFailed`。

| 当前状态 | 触发条件与去向 |
| --- | --- |
| `Find Window` | 成功 → `Approach Window`。失败 → `Wait for Window`。 |
| `Approach Window` | 成功 → `Check Window`。失败 → `Reject Window`。 |
| `Check Window` | 成功且有板 → `Break Window Boards`。成功的兜底 → `Vault Window`。失败 → `Reject Window`。 |
| `Break Window Boards` | 成功 → `Check Window`。失败 → `Reject Window`。 |
| `Vault Window` | 成功 → `Idle`。失败 → `Reject Window`。 |
| `Reject Window` | 成功 → `Find Window`。任务将当前候选加入这只僵尸的排除列表并尝试释放窗口。 |
| `Wait for Window` | 成功 → `Find Window`。等待满 1 秒时清空排除列表并返回成功。 |

### 室内转移

**逐帧**指 `OnTick`，**完成**指 `OnStateCompleted`，覆盖任务成功和失败。`CanMelee`、`NeedsChase` 等是实际配置使用的条件值。

| 当前状态 | 触发条件与去向 |
| --- | --- |
| `Idle` | 成功且 `CanMelee` → `Melee`。成功的兜底 → `Chase Player`。任务至少等 0.25 秒，并且有追击目标才返回成功。 |
| `Chase Player` | 逐帧 `Lost` → `Search Last Seen`。逐帧 `CanMelee` → `Melee`。成功且 `CanMelee` → `Melee`。完成的兜底 → `Idle`。 |
| `Search Last Seen` | 逐帧 `Visible` → `Chase Player`。逐帧 `SearchExpired` → `Idle`。 |
| `Melee` | 逐帧 `Lost` → `Search Last Seen`。逐帧 `NeedsChase` → `Chase Player`。 |

**追问：图上的 `Visible` 就是看见了吗？** 当前源码中，`Visible` 表示 `GetPursuitTarget()` 有返回值，`Lost` 表示返回空。入室后的目标由玩家索引 `0` 决定，所以目标还有效时，玩家绕到墙后也会继续被追踪。`Search Last Seen` 仍在图里，但只有目标为空时才会从追击或近战转过去。搜索任务仅在感知目标引用仍有效、且两秒搜索窗口未过期时才向最后位置移动。 [目标逻辑](../../Source/Testing_Cpp_FPS_Demo/Private/ZombieAIController.cpp) · [条件和搜索任务](../../Source/Testing_Cpp_FPS_Demo/Private/ZombieStateTreeTasks.cpp)

## 3. 面试官：僵尸怎么知道该翻哪扇窗？

> 每扇可用的窗都由一个 `AZombieEntryWindow` 描述。`SelectWindow()` 枚举当前世界的窗口，跳过这只僵尸本轮已经排除的候选。它从僵尸当前的导航位置到每扇窗的接近点做一次同步寻路，丢掉无效路径和只能走到一半的路径，然后按真实路径长度选最短的，保存为 `SelectedWindow`。所以直线距离更近的窗，隔墙或绕路过远时未必会被选中。 [选窗实现](../../Source/Testing_Cpp_FPS_Demo/Private/ZombieAIController.cpp)

**追问：接近点就是窗中心吗？** 窗口提供几个局部坐标并转成世界坐标。有板时选窗和移动共用 `OutsideBoardStrike`，空窗用 `OutsideApproach`。接近任务相应使用 `3 cm` 或 `15 cm` 的到达容差。实际翻窗再用独立的 `OutsideVaultStart` 和 `InsideLanding`。把站位和翻窗起止点分别配置，可以让导航目标适配攻击动作和窗口朝向。 [窗口坐标](../../Source/Testing_Cpp_FPS_Demo/Private/ZombieEntryWindow.cpp) · [接近任务](../../Source/Testing_Cpp_FPS_Demo/Private/ZombieStateTreeTasks.cpp)

**追问：走不动、窗口被抢或落点被挡怎么办？** 选窗只是挑一个值得尝试的候选。接近失败、到达后拿不到使用权、拆板失败或翻窗失败，都会进入 `Reject Window`。它将窗口加入本轮排除列表，再从剩余候选重选。当前没有完整路径可用时，才等 1 秒、清列表并再试。因此一扇窗暂时失败后，条件改善时仍有机会被选中。 [选窗与释放](../../Source/Testing_Cpp_FPS_Demo/Private/ZombieAIController.cpp) · [检查、排除和等待任务](../../Source/Testing_Cpp_FPS_Demo/Private/ZombieStateTreeTasks.cpp)

## 4. 面试官：拆板和翻窗的成功分别怎么判断？

> 拆板任务启动挥击蒙太奇。动画的 `AN_ZombieBoardImpact` 通知在命中时调用 `CommitWindowBoardStrike(Animation)`，角色校验通知来自配置的蒙太奇，且这次挥击还有一次待结算机会。窗口再校验调用者持有使用权，才扣一块板，并隐藏该板、关闭碰撞。板数为零且最后一挥播放结束，任务才成功，然后回到 `Check Window` 再检查落点。 [拆板通知](../../Content/BluePrint/AnimNotify/AN_ZombieBoardImpact.uasset) · [角色结算](../../Source/Testing_Cpp_FPS_Demo/Private/ZombieCharacter.cpp) · [窗口结算](../../Source/Testing_Cpp_FPS_Demo/Private/ZombieEntryWindow.cpp)

**追问：只播翻窗动画能算跨过去了吗？** `BeginWindowVault()` 要求已取得使用权、木板已清空、落点能通过导航与胶囊空间检查，并且能对齐翻窗起点、播放角色配置的翻窗蒙太奇。动画给出姿势和水平运动进度，C++ 带碰撞扫掠推进胶囊，并在落地前再检查一次。默认落点仅被玩家 0 阻挡时会尝试两侧的可用落点。动画中断、胶囊受阻或最终落点被占用都会让翻窗任务失败，活动中的翻窗会执行退回窗外、恢复行走和释放窗口的清理。 [翻窗实现](../../Source/Testing_Cpp_FPS_Demo/Private/ZombieCharacter.cpp)

## 5. 面试官：落地后如何重新决策？玩家躲到墙后呢？

> `UpdateWindowVault()` 真正落地后设置 `bEnteredPlayableArea` 并恢复行走，返回 `Landed`。翻窗任务把它转成 `Succeeded`，退出时释放窗口，状态树按成功连线进入室内 `Idle`。`Idle` 至少等 0.25 秒并拿到目标才完成，随后优先检查 `CanMelee`，通过就近战，否则开始追击。追击和近战期间还会逐帧检查切换条件，所以玩家退开或被墙挡住时会恢复追击。 [落地、目标与任务](../../Source/Testing_Cpp_FPS_Demo/Private/ZombieCharacter.cpp) · [转移任务](../../Source/Testing_Cpp_FPS_Demo/Private/ZombieStateTreeTasks.cpp)

**追问：始终知道玩家在哪，会不会隔墙打人？** 追击和近战有各自的判断。入室后 `GetPursuitTarget()` 直接读取玩家索引 `0` 的 Pawn，移动任务跟踪这个移动目标并沿 NavMesh 寻路。`CanMelee()` 还要求僵尸活着、已入室、角色中心距在 `120 cm` 内，且 `Visibility` 线段没有遮挡。`TryMeleeAttack()` 起手时复核条件与冷却，默认冷却 `1 s`，伤害 `10`，当前伤害在起手时结算。这个原型以单人玩法为目标，多人会需要独立的目标选择规则。 [追击目标](../../Source/Testing_Cpp_FPS_Demo/Private/ZombieAIController.cpp) · [追击任务](../../Source/Testing_Cpp_FPS_Demo/Private/ZombieStateTreeTasks.cpp) · [近战实现](../../Source/Testing_Cpp_FPS_Demo/Private/ZombieCharacter.cpp)

## 6. 面试官：两个僵尸同时挤到一扇窗，谁能翻？

> 两只僵尸都可能选中同一扇窗，因为 `SelectWindow()` 按路径选候选，到了 `Check Window` 才会调用 `TryClaim()`。窗口有一个弱引用 `User`。已有其他有效使用者时，申请失败。原使用者重新申请允许成功，所以同一只僵尸拆完板回到 `Check Window` 时可以继续翻。没抢到的那只进入 `Reject Window`，尝试其他窗口，候选用尽就等 1 秒再搜。释放也要验证调用者是使用者，所以抢输的一方清理自己的候选时无法释放赢家的使用权。 [申请与释放](../../Source/Testing_Cpp_FPS_Demo/Private/ZombieEntryWindow.cpp) · [检查与重试](../../Source/Testing_Cpp_FPS_Demo/Private/ZombieStateTreeTasks.cpp)

**追问：使用者中途死了怎么办？** 翻窗任务的 `ExitState()` 会取消仍在进行的动作并释放窗口。角色死亡时停止移动并脱离 Controller，Controller 在 `OnUnPossess()` 时停止 StateTree 并释放窗口，`EndPlay()` 也有释放路径。木板数存在窗口上，已经移除的木板会保留拆除结果。 [死亡与清理](../../Source/Testing_Cpp_FPS_Demo/Private/ZombieCharacter.cpp) · [Controller 清理](../../Source/Testing_Cpp_FPS_Demo/Private/ZombieAIController.cpp)

**追问：互斥能解决扎堆、公平性和吞吐量吗？** 当前互斥保证同一扇窗一次只有一个有效使用者。多个僵尸仍可能先走向同一个接近点，等待和重试也没有 FIFO 顺序。已有五只僵尸从五扇窗入侵的记录，同一扇窗的多只存活僵尸争用仍待专项验证。若设计目标是减少扎堆，可以让选窗时参考占用状态和预计等待时间，再在真正进窗前复核。若设计目标是唯一入口的公平通行，可以给窗口配置队列和等待站位，并覆盖死亡、离队和落点阻塞后的交接。 [当前验证范围](../handoff.md#排查结论与后续工作)

## 7. 面试官：Selector 和 Sequence 应该怎么分层？

| 节点 | 子节点从左到右执行 | 用本项目举例 |
| --- | --- | --- |
| `Selector` | 一个子节点成功就成功，失败才尝试下一个，全部失败才失败。 | 室内有多个可选行为，可以按近战、追击、搜索、待机的优先级尝试。 |
| `Sequence` | 一个子节点失败就失败，成功才继续，全部成功才成功。 | 入侵有明确前置步骤，选窗、走到窗边、申请使用权都成功后才能继续。 |

子任务还在运行时，父复合节点会等待其结果，直到任务完成或被中断。UE 行为树可用 Decorator 控制分支进入，也可用 `Observer Aborts` 在被观察条件变化时中断分支。StateTree 的 `TrySelectChildrenInOrder` 负责按顺序选择可进入的子状态。当前项目的选窗、走过去和申请窗口使用权，是靠各自状态的成功或失败转移串起来的。 [Epic 行为树复合节点](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-behavior-tree-node-reference-composites) · [Epic 行为树概览](https://dev.epicgames.com/documentation/en-us/unreal-engine/behavior-tree-in-unreal-engine---overview) · [Epic StateTree 状态选择](https://dev.epicgames.com/documentation/en-us/unreal-engine/statetree-selectors-overview)

**追问：为什么这个项目选 StateTree？** 因为入侵是有明确阶段的流程。拆板或翻窗可能持续多帧，每一步都有成功和失败出口，跨窗还要做退出清理。用显式转移，打开资产就能沿着连线找出「拆完板回哪」「翻窗失败退到哪」「什么时候进入室内」。如果核心需求变成在多个可随时打断的行为之间按优先级抢占，行为树的 Selector 和 Decorator 也很合适。 [Epic StateTree 概览](https://dev.epicgames.com/documentation/en-us/unreal-engine/overview-of-state-tree-in-unreal-engine) · [Epic 行为树装饰器](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-behavior-tree-node-reference-decorators)

**追问：如果面试官要求你用 Behavior Tree 重新画一版？** 可以画下面这棵设计草图。项目里的实际节点和转移以上面的 `ST_Zombie` 为准。

```text
Root
└─ Selector
   ├─ 室内 Selector [HasEntered]
   │  ├─ Sequence [有目标且 CanMelee] → 停止移动 → 按冷却攻击
   │  ├─ Sequence [有目标]           → Move To(TargetActor)
   │  ├─ Sequence [有搜索记录]       → Move To(LastSeenLocation) → 等待重获目标或超时
   │  └─ Wait
   └─ 室外 Selector [尚未入室]
      ├─ 入侵 Sequence
      │  ├─ 选窗并写入 SelectedWindow
      │  ├─ Move To(WindowApproach)
      │  ├─ 抵达后检查并申请使用权
      │  ├─ Selector
      │  │  ├─ 若已是空窗则成功
      │  │  └─ 逐块拆板并等待最后一挥结束
      │  ├─ 重新检查落点
      │  └─ 翻窗并确认落地 → 更新 HasEntered、释放窗口
      └─ 恢复任务 → 排除失败候选，有候选则重选，耗尽则等待后清空排除项
```

**追问：追着追着达到近战距离，靠 Selector 左侧优先就够了吗？** 左侧优先决定下一次选择时先试哪个分支。想让正在运行的 `Move To` 及时让出控制，可以让高优先级近战分支观察可攻击条件，并设置对低优先级分支的中断。近战条件失效时也要能退出当前分支。`CanMelee` 既受距离也受遮挡影响，行为树需要有人更新被观察值。入侵分支也需要在失败和中断路径上清理窗口使用权，单靠 Sequence 尾部的释放节点覆盖不了提前退出。 [Epic 行为树装饰器](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-behavior-tree-node-reference-decorators)

**追问：这版行为树会用哪些黑板键？当前项目为何没用？** 草图可以用 `TargetActor`、`LastSeenLocation`、`SelectedWindow`、`WindowApproach` 和 `HasEntered` 让不同节点共享数据。实际项目里，Controller 已经持有窗口和感知记录，角色持有 `bEnteredPlayableArea`，StateTree 的追击任务把目标直接传给移动任务的 `Data.TargetActor`。引入黑板还要维护这些值的写入和失效时机，现有流程可以直接读各自的数据所有者。 [Controller 声明](../../Source/Testing_Cpp_FPS_Demo/Public/ZombieAIController.h) · [移动任务](../../Source/Testing_Cpp_FPS_Demo/Private/ZombieStateTreeTasks.cpp)

## 8. 面试官：你如何证明它按预期工作？

| 用例 | 已有验证与面试时可引用的结果 |
| --- | --- |
| 路径最短和不可达窗 | 选窗专项摆了三个候选，包含一个不可达的干扰窗。PIE 记录表明选中的是实际可达路径最短的窗口。 [选窗日志](../../Saved/Logs/ZombieAIWindowChoicePIE.log) |
| 窗口附近的中断恢复 | 既有专项记录了翻窗被中断、重新尝试、侧边落地和落地后近战。 [翻窗中断日志](../../Saved/Logs/ZombieCloseWindowInterruptRetry.log) |
| 五窗入侵 | 维修站有渲染 PIE 记录五扇窗分别完成 `3 → 2 → 1 → 0`，五只僵尸分别落地，随后出现有效近战伤害。 [维修站日志](../../Saved/Logs/DepotPlay.log) |
| 当前落地后追击规则 | 维修站单只僵尸在 `-NullRHI` PIE 中验证了三项结果。落地前未见玩家也能绕墙命中，丢失视野超过两秒仍能跟到玩家新位置，以及相距约 `95 cm` 但隔墙时无伤害。 [追击日志](../../Saved/Logs/DepotPursuitPIE.log) |
| 同窗争抢 | 源码可以核对单使用者互斥和释放规则。建议的专项用例是两只僵尸只可到达同一扇窗，观察先到者独占、另一只无法拆板或翻窗，再分别验证先到者成功落地或死亡后，另一只能够接管。项目交接记录仍将同窗多僵尸列为待专项验证。 [交接记录](../handoff.md#排查结论与后续工作) |

本稿通过当前编辑器资产和工作树源码核对结构，运行结果引用已有 PIE 记录。`Saved/Logs` 是本机生成目录，其他检出中可从 [开发交接](../handoff.md#实际验证与边界) 查到各轮记录的范围。

**加分追问：如果同屏僵尸变多，哪里会先贵？** 当前每轮选窗会遍历 `W` 个窗口并同步寻路，多只僵尸同时重选时，查询会集中到同一时段。可以先统计每帧查询次数和耗时，再按可达区域或占用情况缩小候选，错开重试时机。若要保证选中完整路径最短的窗，直线距离适合作为排序或下界，直接只查最近的几扇窗会改变选窗结果。 [当前选窗实现](../../Source/Testing_Cpp_FPS_Demo/Private/ZombieAIController.cpp)
