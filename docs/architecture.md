# 项目架构

`Testing_Cpp_FPS_Demo` 是 UE 5.8 第一人称射击原型。项目声明一个运行时 C++ 模块，通过 Enhanced Input 绑定玩家操作，通过角色和武器蓝图播放开火与换弹表现。 [项目描述](../Testing_Cpp_FPS_Demo.uproject) · [模块依赖](../Source/Testing_Cpp_FPS_Demo/Testing_Cpp_FPS_Demo.Build.cs)

## 职责与入口

| 系统 | 职责 | 入口 |
| --- | --- | --- |
| 游戏启动 | 游戏默认地图和编辑器启动地图均为维修站白盒关卡。默认 GameMode 由项目配置指定。 | [DefaultEngine.ini](../Config/DefaultEngine.ini) · [L_ServiceDepot_Whitebox](../Content/Maps/ServiceDepot/L_ServiceDepot_Whitebox.umap) · [BP_FPSGameMode](../Content/BP_FPSGameMode.uasset) |
| 维修站白盒 | 玩家出生在主维修车间。六个室内空间组成两条回路，机电间另有直通车间的捷径。回合管理器在五个室外点轮转生成僵尸，复用现有选窗、拆板和翻窗流程。 | [L_ServiceDepot_Whitebox](../Content/Maps/ServiceDepot/L_ServiceDepot_Whitebox.umap) · [僵尸回合](modules/zombie-rounds.md) |
| 僵尸回合 | 关卡管理器控制准备期、刷怪间隔、在场上限和清场推进。玩家死亡立即取消回合调度。 | [ZombieRoundManager.cpp](../Source/Testing_Cpp_FPS_Demo/Private/ZombieRoundManager.cpp) |
| 维修站僵尸压测 | 非 Shipping 构建用控制台单独生成室外入侵或室内追击的僵尸。首次生成暂停本局回合调度，重载地图恢复。 | [压测命令](modules/zombie-rounds.md#维修站压测) · [ZombieStressTest.cpp](../Source/Testing_Cpp_FPS_Demo/Private/ZombieStressTest.cpp) |
| 玩家交互 | 角色将交互动作（默认 E）转发给玩家交互组件。组件检测目标和遮挡，通过统一 C++ 接口更新提示、发起交互，并为长按目标计时。关卡目标实现自己的交互规则。 | [交互架构](adr/0002-interaction-ownership.md) · [PlayerInteractionComponent.cpp](../Source/Testing_Cpp_FPS_Demo/Private/PlayerInteractionComponent.cpp) |
| 本局余额与交易 | 维修站回合管理器初始化玩家经济组件。登记僵尸的首次死亡按致死归属发奖，每修好一块木板另奖 20，余额跨回合保留。付费目标通过通用交易入口交付资源，成功后由经济组件扣款。开波保留弹量，死亡移除余额控件，重载重新初始化。 | [玩家经济](modules/player-economy.md) · [PlayerEconomyComponent.cpp](../Source/Testing_Cpp_FPS_Demo/Private/PlayerEconomyComponent.cpp) |
| 僵尸 AI | `ST_Zombie` 编排窗外入侵和室内近战。Controller 负责目标感知与导航数据，敌人角色执行动作，窗口管理木板和使用权。 | [僵尸 StateTree](#僵尸-statetree) |
| 角色与输入 | `AMyCharacter` 注册 `FPSInput` 的玩家运行时副本、生成初始武器并挂到手臂上。每帧更新相机和手臂朝向、角色状态、移动速度及 FOV。 | `BeginPlay()`、`SetupPlayerInputComponent()`、`Tick()`，[MyCharacter.cpp](../Source/Testing_Cpp_FPS_Demo/Private/MyCharacter.cpp) · [BP_MyCharacter](../Content/BluePrint/Player/BP_MyCharacter.uasset) · [FPSInput](../Content/Input/FPSInput.uasset) |
| 开火输入 | 项目中的可开火武器都继承 `AWeaponBase`。角色按下开火时检查角色状态和 `CurrentWeapon->CanFire()`，通过后直接调用 `StartWeaponFire()`。松开或取消时调用 `StopWeaponFire()`。 | `SpawnWeapon()`、`StartFire()`、`StopFire()`，[MyCharacter.cpp](../Source/Testing_Cpp_FPS_Demo/Private/MyCharacter.cpp) · [AWeaponBase.cpp](../Source/Testing_Cpp_FPS_Demo/Private/AWeaponBase.cpp) |
| 武器与表现 | `AWeaponBase` 管理连发定时器，首发立即执行。`FireOneShot()` 派发蒙太奇、音效、枪口特效和弹壳的蓝图事件，并把每发后坐力交给武器持有者。 | `StartWeaponFire()`、`StopWeaponFire()`、`FireOneShot()`，[AWeaponBase.cpp](../Source/Testing_Cpp_FPS_Demo/Private/AWeaponBase.cpp) · [蓝图事件声明](../Source/Testing_Cpp_FPS_Demo/Public/AWeaponBase.h) · [BP_WeaponBase](../Content/BluePrint/Weapon/WeaponBase/BP_WeaponBase.uasset) |
| 换弹 | 角色把换弹请求交给当前武器。`AWeaponBase` 检查弹量和武器状态，维护弹匣与备弹。蓝图播放换弹蒙太奇，枪体蒙太奇的插入通知调用武器补弹，枪体播放结束或中断时恢复 `Idle`。 | `Reload()`、`WeaponReload()`、`ApplyReload()`，[换弹设计与接线](adr/0001-reload-ammo-timing.md) |
| 武器 UI | 本地角色管理 Widget 生命周期，武器在弹量更新后发出委托，UMG 控件展示已绑定武器的弹量和图标。 | [武器 UI](#武器-ui) |
| 玩家血量 UI | 角色蓝图为本地玩家创建和移除血量控件，UMG 直接显示角色已结算的生命值。 | [玩家血量 UI](#玩家血量-ui) |
| 后坐力回正 | 角色保存视角偏移和开火基准，停火后在角色 `Tick()` 中结算并平滑回正俯仰。 | `ApplyRecoil()`、`SettleRecoilRecovery()`、`UpdateRecoilRecovery()`，[MyCharacter.cpp](../Source/Testing_Cpp_FPS_Demo/Private/MyCharacter.cpp) |
| 僵尸翻窗动作与预览 | 维修站的回合管理器生成 BP_DepotZombie，使用 4.8 秒翻窗蒙太奇。内外地面齐平，窗台高 70 cm，右脚先踩到室内地面再抬左脚。父蓝图仍使用 V3。 | [维修站敌人](../Content/Maps/ServiceDepot/BP_DepotZombie.uasset) · [维修站蒙太奇](../Content/Zombie/Animation/AM_Depot_SillExit.uasset) · [等高预览关卡](../Content/Zombie/Preview/L_Zombie_SillExit.umap) · [V3 蒙太奇](../Content/Zombie/Animation/AM_Zombie_WindowVault_V3.uasset) · [V3 预览关卡](../Content/Zombie/Preview/L_ZombieWindowVault_V3.umap) · [初版预览关卡](../Content/Zombie/Preview/L_ZombieWindowVault_Preview.umap) |

## 僵尸 StateTree

- `AZombieAIController::OnPossess()` 启动 `ST_Zombie`。窗外分支依次选窗、接近、检查窗口，按木板数量进入拆板或翻窗。选窗和接近共用 `AZombieEntryWindow::GetApproachPoint()`，带板时返回 `OutsideBoardStrike`，空窗时返回 `OutsideApproach`。Controller 比较完整导航路径的长度。当前候选都失败时等待一秒再试。 [Controller](../Source/Testing_Cpp_FPS_Demo/Private/ZombieAIController.cpp) · [StateTree](../Content/Zombie/AI/ST_Zombie.uasset) · [任务与条件](../Source/Testing_Cpp_FPS_Demo/Private/ZombieStateTreeTasks.cpp)
- 窗口记录共享该窗的使用者、木板引用及其碰撞和可见性。选窗时加入，同窗僵尸在移动时互相忽略，离窗时恢复碰撞。独立查询盒支持空窗交互。各阶段均可[长按修窗](modules/player-economy.md#长按修窗与奖励)。同窗有人翻越时中断，靠近和拆板不影响修窗资格。每满 2.5 秒恢复最近拆除的木板并发奖，不改变僵尸的使用权。`FZombieBreakBoardsTask` 驱动角色逐次播放拆板蒙太奇。`CommitWindowBoardStrike(Animation)` 为蓝图可调用的 C++ 结算入口，角色校验当前蒙太奇并消耗本次挥击的结算机会，窗口复核使用权后移除一块板。`AN_ZombieBoardImpact` 蓝图通知传入来源 `Animation` 调用该入口，蒙太奇通知使用 `Branching Point`。最后一挥播放完且板数归零，任务才成功。拆板副本保留前探姿势，胶囊由角色移动控制。 [窗口](../Source/Testing_Cpp_FPS_Demo/Private/ZombieEntryWindow.cpp) · [角色声明](../Source/Testing_Cpp_FPS_Demo/Public/ZombieCharacter.h) · [拆板蓝图通知](../Content/BluePrint/AnimNotify/AN_ZombieBoardImpact.uasset) · [拆板蒙太奇](../Content/Zombie/Animation/Pack/AM_ZombiePack_BoardStrike.uasset)
- `AZombieCharacter` 校验落点的导航和胶囊空间，再采样当前翻窗蒙太奇的根骨水平进度，沿带抬升的扫掠轨迹移动胶囊。按中心、两侧的顺序寻找可用落点，跳过同窗正在翻越者预留的位置。满位时留在 `Check Window` 等待，侧向落地时在翻越后段横移。胶囊的翻越扫掠临时忽略该玩家，保留场景碰撞，落地前再次检查占用。成功落地后置位 `bEnteredPlayableArea` 并恢复行走，中断时退回窗外、恢复网格偏移并释放窗口。 [角色源码](../Source/Testing_Cpp_FPS_Demo/Private/ZombieCharacter.cpp)
- 翻窗落地置位 `bEnteredPlayableArea` 后，`GetPursuitTarget()` 直接取本地玩家 0 当前控制的角色。室内 StateTree 沿 NavMesh 跟踪移动目标，玩家绕过墙角后仍持续追击。进入近战前由 `CanMelee()` 检查距离和遮挡，出手时 `TryMeleeAttack()` 再校验并应用冷却。白盒默认攻击中心距 `120 cm`，冷却 `1 s`，伤害 `10`。 [追击目标](../Source/Testing_Cpp_FPS_Demo/Private/ZombieAIController.cpp) · [状态树任务](../Source/Testing_Cpp_FPS_Demo/Private/ZombieStateTreeTasks.cpp) · [近战入口](../Source/Testing_Cpp_FPS_Demo/Private/ZombieCharacter.cpp)
- `BP_ZombieEnemy` 的类默认值配置 StateTree、动画蓝图和拆板、翻窗、近战蒙太奇。近战播放与停止事件在敌人蓝图实现。`ABP_ZombieEnemy` 更新平面速度 `GroundSpeed`，通过 `BS_ZombiePackLocomotion` 在 `0`、`200`、`350 cm/s` 的待机、走路和跑步样本间直接插值。动画包动作从 Manny 重定向到现有 `Sk_Zombie_Skeleton`。动画蓝图使用 `Ignore Root Motion`，C++ 维护导航、胶囊轨迹、窗口使用权和伤害规则。 [敌人蓝图](../Content/Zombie/AI/BP_ZombieEnemy.uasset) · [动画蓝图](../Content/Zombie/AI/ABP_ZombieEnemy.uasset) · [混合空间](../Content/Zombie/Animation/Pack/BS_ZombiePackLocomotion.uasset)

- [AZombieCharacter::UpdateAnimationRate](../Source/Testing_Cpp_FPS_Demo/Private/ZombieCharacter.cpp) 在主网格的 `OnTickPose` 中决定是否允许 UE 动画更新频率优化（URO）。仅距玩家超过 6 米、满血、没有蒙太奇、未拆板或翻窗且不需要有效根运动的僵尸允许降频。实际跳帧由引擎根据近期渲染状态和屏幕占比决定。拆板、翻窗和近战启动时立即关闭 URO，首次受伤时在蓝图处理命中前关闭，受伤后维持原有更新方式。AI、移动更新和网格可见性策略不变。参见[性能优化日志](performance-log.md)。

- [UZombieShadowSubsystem](../Source/Testing_Cpp_FPS_Demo/Private/ZombieShadowSubsystem.cpp) 在同一世界统一分配投影名额。丧尸蓝图类默认值 `Zombie → Dynamic Shadows` 的 `Max Shadow Casting Zombies` 默认 16，设为 0 关闭全部丧尸动态投影。首只注册的丧尸提供上限和 `Shadow Check Interval`（默认 0.2 s，最小 0.01 s），最后一只退出时停止计时。活体优先于尸体，同组按距玩家的三维距离从近到远选取，已有投影者有 100 cm 优势。无玩家时仅取消距离筛选，仍遵守上限。
- [AZombieCharacter](../Source/Testing_Cpp_FPS_Demo/Private/ZombieCharacter.cpp) 只管理生成时已投射动态阴影的骨骼网格。每只超过 `Shadow Disable Distance`（默认 1200 cm）时失去资格，回到 `Shadow Restore Distance`（默认 1000 cm，最多取关闭距离）以内时恢复资格。中间区间保留距离状态，与是否获得名额独立。仅切换时修改 `CastShadow`，不改变光追可见性、灯光、网格 LOD 和动作逻辑。

### 僵尸受击与死亡

- `AZombieCharacter::TakeDamage()` 统一结算整体血量。点伤害命中 `head` 时将基础伤害乘以 `2.0`，再按剩余生命结算实际扣血。整体生命与 `bIsDead` 在 `OnZombieHit` 前更新，完整命中结果随事件传给蓝图，普通伤害也能扣血。致死命中的回调顺序为 `OnZombieHit`、`OnZombieDied`，供蓝图先完成局部肢解，再切换整体死亡表现。致死时退出 StateTree、停止移动、释放窗口，并完成拆板或翻窗清理，再由 `OnZombieDied` 切换主网格到布娃娃。非致死受击在站姿且动作蒙太奇空闲时播放受击蒙太奇。 [角色源码](../Source/Testing_Cpp_FPS_Demo/Private/ZombieCharacter.cpp) · [受击蒙太奇](../Content/Zombie/Animation/Pack/AM_ZombiePack_HitReact.uasset)
- `BP_ZombieEnemy::ApplyDismemberment` 将带有效骨名的命中交给 WWG 的 `AC_dismemberment`。命中 `head` 时，只有本次结算后的 `bIsDead` 为真才进入 WWG，非致死爆头保留头部。致死头部命中传给 WWG 的局部伤害至少为头部阈值 `5`，以覆盖低血量致死；该值与头部局部阈值一起维护，整体扣血仍取 C++ 的实际伤害。组件数组以 `Sk_Body` 主网格开头，后接头部和双侧手臂、腿部网格。主网格的 `PA_Zombie` 提供骨骼命中和断肢物理。WWG 按部件数据结算独立阈值、替换网格并断开对应约束。 [敌人蓝图](../Content/Zombie/AI/BP_ZombieEnemy.uasset) · [WWG 肢解组件](../Content/WWG_ZombieLite/Blueprints/AC_dismemberment.uasset)
- 腿部组件通过 `CrawlOnDismemberment` 标签触发 `Crouch`。爬行沿用当前胶囊尺寸和导航，移动速度上限为 `120 cm/s`。`ABP_ZombieEnemy` 用 `IsCrawling` 在原有站姿混合空间与 WWG 的 `BS_ZombieCrawl` 之间切换，动作蒙太奇仍经 `DefaultSlot` 播放。 [动画蓝图](../Content/Zombie/AI/ABP_ZombieEnemy.uasset) · [爬行混合空间](../Content/WWG_ZombieLite/Animations/BS_ZombieCrawl.uasset)

## 武器 UI

- `AMyCharacter::BeginPlay()` 先生成并挂接初始武器，再为已有的本地 `PlayerController` 从 `WeaponUIClass` 创建 `UUserWidget` 并调用 `AddToPlayerScreen()`。角色持有 Widget 实例，`EndPlay()` 调用 `RemoveFromParent()`。`BP_MyCharacter` 将类配置为 `UI_WeaponUI`。 [角色实现](../Source/Testing_Cpp_FPS_Demo/Private/MyCharacter.cpp) · [角色蓝图](../Content/BluePrint/Player/BP_MyCharacter.uasset) · [UMG 依赖](../Source/Testing_Cpp_FPS_Demo/Testing_Cpp_FPS_Demo.Build.cs)
- `AWeaponBase` 按实例保存弹匣余弹 `CurrentAmmo` 与备弹 `TotalAmmo`。`FireOneShot()` 扣弹后广播 `OnAmmoChanged`，`ApplyReload()` 在插入通知到达、两项弹量写完后广播。`WeaponIconTexture` 在武器蓝图的类默认值中配置。弹药补给点在备弹和余额提交后广播同一弹量事件。 [武器实现](../Source/Testing_Cpp_FPS_Demo/Private/AWeaponBase.cpp) · [BP_VIRTUS](../Content/BluePrint/Weapon/VIRTUS/BP_VIRTUS.uasset)
- `UI_WeaponUI::Construct` 从拥有者 Pawn 的 `CurrentWeapon` 取初始引用。`SetWeapon()` 解除旧武器的订阅，将 `RefreshAmmo` 绑定到新武器的 `OnAmmoChanged`，并立即刷新显示。武器无效时折叠控件，武器有效但缺少纹理时只折叠图标。将来接入切枪与丢弃时，装备入口应先停止旧枪连发，再更新 `CurrentWeapon`，把新武器或空引用交给 `SetWeapon()`。 [Widget 蓝图](../Content/UI/UI_WeaponUI.uasset)

## 玩家血量 UI

- `BP_MyCharacter` 的 `BeginPlay` 调用 `InitializeHealthUI()`。本地角色用自己的 `PlayerController` 创建 `UI_HealthUI`，将自身传入 `HealthSource`，再调用 `Add to Player Screen`。`EndPlay` 在 `FinishHitShake()` 之后调用 `RemoveHealthUI()`，移除控件并清空引用。[角色蓝图](../Content/BluePrint/Player/BP_MyCharacter.uasset)
- `UI_HealthUI` 在左下角显示 `HP` 和当前生命值。`HealthText` 的 UMG 文本绑定直接读取 `HealthSource.CurrentHealth`，覆盖初始满血、扣血和呼吸回血。角色引用失效时文本为空。[血量控件](../Content/UI/UI_HealthUI.uasset) · [血量来源](../Source/Testing_Cpp_FPS_Demo/Private/MyCharacter.cpp)

## 玩家死亡与暂停

- 存活时按 Esc 打开[暂停菜单](modules/pause-menu.md)。角色停止连射和修窗、移除玩法映射并把输入交给 [SPauseMenu](../Source/Testing_Cpp_FPS_Demo/Private/PauseMenu.cpp)。继续时重新注册映射并忽略仍按下的按键。关卡结束时移除菜单，未确认的显示模式自动回退。
- [FMenuLighting](../Source/Testing_Cpp_FPS_Demo/Private/LightingSettings.cpp) 负责动态全局光照、反射、硬件光追的预设、设备限制、应用与本机保存。菜单在本地玩家初始化和确认设置时应用选择。[DefaultGameUserSettings.ini](../Config/DefaultGameUserSettings.ini) 默认启用中档 Lumen Lite 和 SSR。硬件光追偏好独立于预设。[DefaultScalability.ini](../Config/DefaultScalability.ini) 调整 SSR 低档和高档，第一人称相机允许 SSR 高档。

- 单人维修站中，`OnPlayerDeath` 通知回合管理器进入 `Lost` 并取消调度。经济组件移除余额控件，玩家交互组件移除提示控件。经济组件在发奖和交易时检查玩家存活状态。`AMyCharacter::Die()` 移除泛血与武器 UI，清除回血计时器，禁用移动与角色输入，随后调用角色蓝图的 `PlayDeathEffect`。蓝图复用 `RemoveHealthUI()` 移除血量控件并清空引用，再调用 `Set Game Paused(true)` 暂停世界。[角色实现](../Source/Testing_Cpp_FPS_Demo/Private/MyCharacter.cpp) · [回合管理器](../Source/Testing_Cpp_FPS_Demo/Private/ZombieRoundManager.cpp) · [经济组件](../Source/Testing_Cpp_FPS_Demo/Private/PlayerEconomyComponent.cpp)
- 暂停前允许 `DeadCameraFall` 在暂停时更新，并开启本地控制器的 `Should Perform Full Tick When Paused`，供倒地镜头与相机淡出使用。死亡菜单接收 UI 输入，重生按钮重载当前关卡。[角色蓝图](../Content/BluePrint/Player/BP_MyCharacter.uasset) · [死亡菜单](../Content/UI/UI_DeathUI.uasset)

## 脚步和玩家受击音效

- [UFootstepComponent](../Source/Testing_Cpp_FPS_Demo/Private/FootstepComponent.cpp) 订阅角色移动更新，按地面水平位移累计步距，行走与奔跑随速度调整节奏。停步、空中翻窗及停用移动时不触发新脚步。玩家使用 RAR 的 [25 条脚步和随机 Sound Cue](../Content/InfimaGames/ArtCore/Audio/Footsteps/) 在本地 2D 播放。僵尸在足部位置播放 [Walk_Concrete_Grit](../Content/XL_FPSPack/Common/Sound/Physical_Materials/Foot_Sounds/concrete_gritty/Walk_Concrete_Grit.uasset) 空间音效，音高为原始的 0.78 倍。
- 僵尸脚步音量倍率为 1.1，[拆板通知](../Content/BluePrint/AnimNotify/AN_ZombieBoardImpact.uasset) 播放 Hit_Hall，音量倍率为 1.65。两者共用 [ATT_ZombieFootsteps](../Content/Audio/ATT_ZombieFootsteps.uasset) 的空间定位和自定义距离曲线。曲线增益在 1.5 米内为 0.8，15 米约 0.49，30 米约 0.32，105 米仍有约 0.11，126.5 米静音。仅脚步共用 8 声限额，优先保留近处脚步。平台并发缩放关闭，避免平台默认值覆盖手动设置。
- 玩家实际扣血时从 RAR 的四条闷哼中随机播放一条，包括致死伤害。受击声并发上限 1，最小重触发间隔 0.3 秒。独立于蓝图的非致死受击事件。

## 玩家受伤反馈

- `AMyCharacter::TakeDamage()` 结算实际扣血。非致死且发生扣血时发出蓝图事件 `OnPlayerHit(ActualDamage)`。致死时先置零血量并标记死亡，再广播 `OnPlayerDeath`、执行 `Die()` 并直接返回实际伤害。致死一击跳过泛血与抖动共用的 `OnPlayerHit`。[角色实现](../Source/Testing_Cpp_FPS_Demo/Private/MyCharacter.cpp)
- 呼吸回血由 `AMyCharacter` 管理。每次非致死的有效扣血或成功购买血量上限都会重设同一个循环定时器 `HealTimerHandle`，等待 `HealDelay`（默认 `5 s`）后第一次运行 `Heal()`，之后每隔 `HealRate`（默认 `0.5 s`）恢复 `HealAmount`（默认 `25 HP`）。生命到达 `MaxHealth` 的当次、角色死亡和 `EndPlay()` 都会清除该计时器。[角色声明](../Source/Testing_Cpp_FPS_Demo/Public/MyCharacter.h) · [角色实现](../Source/Testing_Cpp_FPS_Demo/Private/MyCharacter.cpp)
- `BeginPlay()` 为本地玩家创建 `BloodUIClass` 指定的控件并持有 `BloodUI`，`EndPlay()` 移除。角色蓝图在本地受击事件里分开通知泛血和抖动。`UI_BloodUI` 停止旧淡出、设置 `Blood=0.4`，再以角色的 `HealDelay` 单独安排淡出。[受击表现蓝图](modules/player-hit-feedback-blueprints.md) · [泛血控件](../Content/UI/UI_BloodUI.uasset)
- `BP_PlayerHitCameraShake` 的 Perlin 模式提供晃动波形。角色蓝图的 `TL_HitShake` 控制时长和强度，`FinishHitShake` 停止实例后解锁。播放期间的有效受击仍刷新泛血，抖动请求直接跳过，结束后的下一次受击才重新播放。相机管理器把偏移施加于最终画面，`GetShotView()` 仍使用相机组件位置、控制器朝向和后坐力计算射线。[抖动资产](../Content/BluePrint/Effects/BP_PlayerHitCameraShake.uasset) · [抖动规则](modules/player-hit-camera-shake.md)

## 射线命中与表现

- `AMyCharacter::SpawnWeapon()` 将角色设为武器的 `Owner`。`GetShotView()` 统一提供第一人称相机的世界位置和射线方向。有控制器时，方向由控制器朝向与后坐力偏移合成，并应用可用的相机俯仰限制。无控制器时使用相机的前向向量。 [MyCharacter.cpp](../Source/Testing_Cpp_FPS_Demo/Private/MyCharacter.cpp) · [MyCharacter.h](../Source/Testing_Cpp_FPS_Demo/Public/MyCharacter.h)
- 首发和连发经同一个 `AWeaponBase::FireOneShot()`。有弹时依次播放开火表现、生成弹壳、施加本发后坐力、执行 `FireTracing()`、调用 `PlayImpactEffects(HitResult)`，最后扣除一发。`FireTracing()` 用相机视线对 `ECC_Visibility` 做单条射线检测，忽略射手和当前武器并返回物理材质。命中后用同一份 `HitResult` 派发一次 `ApplyPointDamage`，保留命中组件、骨名和入射方向。默认枪械伤害为 `20`。 [AWeaponBase.cpp](../Source/Testing_Cpp_FPS_Demo/Private/AWeaponBase.cpp) · [AWeaponBase.h](../Source/Testing_Cpp_FPS_Demo/Public/AWeaponBase.h)
- `PlayImpactEffects(const FHitResult& Hit)` 是由蓝图实现的事件。`BP_WeaponBase` 先检查 `Blocking Hit`，再按 `Phys Mat` 对应的 `EPhysicalSurface` 选择 Niagara、命中音效和贴花。当前蓝图从 `Break Hit Result` 读取 `Location` 和 `Normal`，用于生成位置和贴花朝向。`BP_VIRTUS` 继承此事件实现。表面类型在项目配置的 `PhysicsSettings` 中定义。 [BP_WeaponBase](../Content/BluePrint/Weapon/WeaponBase/BP_WeaponBase.uasset) · [BP_VIRTUS](../Content/BluePrint/Weapon/VIRTUS/BP_VIRTUS.uasset) · [DefaultEngine.ini](../Config/DefaultEngine.ini)
- 默认分支使用混凝土贴花实例。贴花材质的父材质需使用 `Deferred Decal` 域，目标组件需允许 `Receives Decals`。排查已生成但不可见的贴花时，检查投射位置、法线方向、组件缩放和 `Fade Screen Size`。 [BP_BulletDecal](../Content/Decals/BP_BulletDecal.uasset) · [MI_VFX_BulletDecal_Concrete](../Content/Decals/Materials/MI_VFX_BulletDecal_Concrete.uasset)

## 模块文档

- [玩家经济](modules/player-economy.md)说明角色蓝图、补给点与武器的配置归属。[十回合经济验收](guides/economy-balance.md)记录正式地图的逐波收支与验证边界。
- [后坐力回正](modules/recoil-recovery.md)说明状态切换、停火结算、回正边界和验收用例。
- [换弹设计与接线](adr/0001-reload-ammo-timing.md)记录弹量语义、蒙太奇与通知职责、开火衔接规则及验收用例。

## 验证入口

改动按 [验证策略](agents/verification.md) 选择检查范围。大部分逻辑由编译、静态检查、单元或自动化测试覆盖。UI、物理、资源加载和动画蓝图的运行时变化可做局部 PIE 冒烟，高风险核心玩法和跨系统集成必须明确验收路径并执行 PIE。

Windows 下可在仓库根目录使用 UE 安装目录中的 `Build.bat` 构建 Development Editor。将 `$UEInstallDir` 设为本机的 UE 5.8 安装目录。

```powershell
$ProjectFile = (Resolve-Path 'Testing_Cpp_FPS_Demo.uproject').Path
& "$UEInstallDir/Engine/Build/BatchFiles/Build.bat" Development Win64 "-Project=$ProjectFile" -TargetType=Editor
```

构建输出用于定位 UHT、编译和链接错误。需要加载新编译的常规项目 DLL 时，先关闭编辑器、构建并重开，再执行选定的编辑器检查或 PIE 用例。Live Coding 补丁只作为当前编辑器会话的验证依据。
