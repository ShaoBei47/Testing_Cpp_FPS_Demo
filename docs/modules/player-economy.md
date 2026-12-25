# 维修站单局经济系统设计

设计范围为单人维修站。收入包括击杀和修窗奖励，支出包括购弹和血量上限升级。原付费修窗的测试数据见[十回合经济验收](../guides/economy-balance.md)。

## 局内规则

文中的 E 为默认交互键。通过[暂停菜单](pause-menu.md)改键后，购弹、血量升级、长按修窗和 HUD 提示同步使用新键。

- 玩家击杀本局回合系统登记的僵尸时获得一次奖励。场景伤害导致的死亡仍可推进回合。非致死命中、存活对象被移除和尸体清理均无奖励。
- **本局余额**跨回合保留。玩家死亡时停止交易和发奖，点击重生重载关卡后恢复初始余额。开局弹药沿用武器的初始配置。开波不再免费补弹。
- **修窗**在准备、刷怪和清场期间均可进行。瞄准缺板的窗按住 E，每 2.5 秒恢复一块并获得 20 金币。修满即停，木板状态跨回合保留。
- **购弹**在固定补给点交互。玩家存活且可操作时，各回合阶段均可购买。每次为当前武器购买固定数量的一份备弹，交付量为整份数量与剩余备弹容量的较小值。交付量大于零时按整份收费，备弹已满时拒绝交易。弹匣由原有换弹流程补充。
- **血量上限升级**在独立的 HEALTH 站按 E 购买，每次花费 100 并增加最多 10 HP，封顶 150 HP。成功时重新启动呼吸回血，当前 HP 随后按原有节奏恢复。余额不足或已达上限时拒绝交易。升级跨波保留，重载关卡后恢复角色的初始上限。
- 弹药耗尽且余额买不起一份备弹可以导致本局失败。开局弹量、初始余额、击杀奖励和价格在维修站一并调试。

例如一份 30 发、售价 120，备弹距上限还差 8 发时，提示「补充 8 发 · 120」，成功购买后增加 8 发并扣 120。示例仅用于说明结算规则。

## 模块与接口

| 模块 | 接入与职责 |
| --- | --- |
| [UPlayerEconomyComponent](../../Source/Testing_Cpp_FPS_Demo/Private/PlayerEconomyComponent.cpp) | 管理本局余额和通用交易。可在 `BP_MyCharacter` 的 Economy 组件默认值调整 Initial Balance（100）和 Kill Reward（35）。击杀奖励原生默认 50。回合管理器等玩家和初始武器就绪后调用 `InitializeMatch()`。组件提供蓝图只读 `Balance` 和原生 `OnBalanceChanged`。 |
| [AAmmoSupplyPoint](../../Source/Testing_Cpp_FPS_Demo/Private/AmmoSupplyPoint.cpp) | 关卡内的实体购弹点，配置每份价格与发数，负责购弹报价并调用当前武器交付。 |
| [AHealthUpgradePoint](../../Source/Testing_Cpp_FPS_Demo/Private/HealthUpgradePoint.cpp) | 关卡内的 HEALTH 站。大纲中 `Encounter / Health Upgrade` 的 `Price` 为 100。站点负责升级报价，角色提高上限并重置呼吸回血。 |
| [UPlayerInteractionComponent](../../Source/Testing_Cpp_FPS_Demo/Private/PlayerInteractionComponent.cpp) | 角色绑定 [IA_Interact](../../Content/Input/IA_Interact.uasset) 并转发。组件按第一人称视线检测近距离可见的目标，通过 [IInteractable](../../Source/Testing_Cpp_FPS_Demo/Public/Interactable.h) 读取提示并发起交互。按键时重新检测，普通交互无需回合管理器。 |
| HUD（原生 UMG） | 经济组件在本局初始化时创建 [UBalanceWidget](../../Source/Testing_Cpp_FPS_Demo/Private/BalanceWidget.cpp)，并订阅余额变更。玩家交互组件管理独立的 [UInteractionPromptWidget](../../Source/Testing_Cpp_FPS_Demo/Private/InteractionPromptWidget.cpp)。两个控件分别在死亡和 `EndPlay` 时清理。 |
| `AZombieEntryWindow` | 判断同窗翻越状态和原板是否可恢复，修复后通知经济组件发奖。 |
| `AWeaponBase`（扩展） | 持有备弹上限，按当前备弹计算可交付量。武器负责增加备弹，提交后通过 `OnAmmoChanged` 刷新 UI。开局备弹和上限一起配置，上限至少覆盖开局备弹。 |
| `AZombieCharacter` 与 `AZombieRoundManager`（扩展） | 僵尸记录致死伤害来源，回合管理器复用现有死亡去重为击杀归属正确的玩家发奖。回合配置只管理僵尸与刷新参数。 |

### 击杀结算

1. `AWeaponBase` 已把射手控制器传给点伤害。`AZombieCharacter` 在首次判定致死时将致死控制器当时持有的 Pawn 保存为弱引用，再调用可能触发蓝图的伤害和死亡回调。这样即使死亡表现中销毁僵尸，销毁分支仍可读取同一归属。
2. 回合管理器继续用 `LiveZombies.Remove()` 判定这次死亡是否已结算。只在刷怪或清场阶段，且致死来源属于当前玩家时发出奖励。正式死亡通知和已死亡对象的销毁回调经过同一个入口。经济组件在加余额前复核玩家存活。
3. 回合计数仍按僵尸是否实际死亡处理。奖励只在致死归属和回合状态均满足时写入余额。

现有入口见 [武器点伤害](../../Source/Testing_Cpp_FPS_Demo/Private/AWeaponBase.cpp)、[僵尸伤害和死亡](../../Source/Testing_Cpp_FPS_Demo/Private/ZombieCharacter.cpp) 和 [回合死亡记账](../../Source/Testing_Cpp_FPS_Demo/Private/ZombieRoundManager.cpp)。

### 补给点配置与验收

- 从维修站出生点转身，面向隔墙上的 AMMO。大纲中选 `Encounter / Ammo Supply`，在 Supply 调整 `Price`（120）和 `Rounds Per Pack`（30）。开局修好一块即可凑够 120。仅完成首杀时余额为 135。
- [BP_VIRTUS](../../Content/BluePrint/Weapon/VIRTUS/BP_VIRTUS.uasset) 默认弹匣 30、备弹 210、`Max Reserve Ammo` 300。武器开局把有效上限提高到至少能容纳初始备弹。只有原有[插入通知](../adr/0001-reload-ammo-timing.md)把备弹转入弹匣。
- [FPSInput](../../Content/Input/FPSInput.uasset) 默认将 E 映射到 `IA_Interact`，按下时用 `Started` 发起交互，松开或取消时用 `Completed` 和 `Canceled` 结束长按。交互组件通过 `AMyCharacter::GetInteractionKey()` 读取当前按键，交给 `UInteractionPromptWidget::SetPrompt()` 显示。交互组件沿第一人称相机前方查找 250 cm 内的交互体，按下时重新查询。`Interact` 通道使用 `ECC_GameTraceChannel1`，命中后检查到命中点的 Visibility 遮挡。
- `GetAmmoQuote()` 同时用于预览和提交。验证范围见[交接](../handoff.md)。

### 血量上限升级站

- 出生后转身，HEALTH 在 AMMO 左侧，靠近并瞄准 HEALTH 按 E。HUD 显示本次可增加的血量上限和价格，余额不足或上限已满时显示拒绝原因。
- `GetHealthUpgradeQuote()` 同时用于预览和提交。`TryUpgradeMaxHealth()` 将上限加到最多 150 HP，调用与受伤相同的 `StartHealTimer()`。成功购买保留当前 HP，重新等待默认 5 秒后开始回血。

### 长按修窗与奖励

- 交互组件在按下 E 时锁定目标并按游戏时间计时。可修时 HUD 显示「按住 E 修窗」，长按时追加当前板的进度百分比。松开、移开准星、超出距离、被遮挡、打开暂停菜单、死亡或目标失效都会丢弃未完成的进度，必须重新按 E。跨回合阶段不会中断。
- 窗口的独立查询盒覆盖三块板和空隙，拆空后仍可选中。窗口检查玩家存活、经济已初始化、还有缺板且原板可恢复。任一同窗僵尸实际翻越时拒绝开始并打断进行中的修窗。只选窗、靠近、拆板或等待落点都不锁窗。
- 每满 2.5 秒复核条件，按 `RemainingBoards` 下标恢复最近拆掉的原板，开启显示与碰撞并递增计数。只有成功恢复后才调用 `RewardBoardRepair()` 增加 20 并广播余额。零余额可修，板被重新拆掉后修复仍发奖。修满、取消或失败均不额外发奖。
- 单只维修站僵尸连续拆板间隔实测约 1.15 秒。修一块需要 2.5 秒，玩家能延缓入侵，单靠持续修窗无法抵消连续拆板。

### 消费结算

1. 交互组件在按键时复核距离和遮挡。付费目标重用各自的报价规则，检查是否可以尝试交易。
2. `TryPurchase(Price, Deliver)` 检查余额并同步调用目标的交付操作。武器复核备弹容量，角色复核可提高的血量上限。交付失败时余额保持原值。
3. 交付成功后经济组件扣款，两边状态提交后再更新余额和武器 HUD。预览报价只读取状态。

现有入口见 [角色输入与 HUD 生命周期](../../Source/Testing_Cpp_FPS_Demo/Private/MyCharacter.cpp)、[窗口拆板](../../Source/Testing_Cpp_FPS_Demo/Private/ZombieEntryWindow.cpp) 和 [玩家死亡与暂停](../architecture.md#玩家死亡与暂停)。

## 实施顺序与验收

| 步骤 | 验收 |
| --- | --- |
| 1. 接入余额、击杀奖励和回合改动 | Development Editor 构建通过。核对普通击杀只发一次、场景击杀只计回合、销毁分支去重和跨回合保留。 |
| 2. 交互、购弹与修窗已接入 | 在维修站用有渲染 PIE 检查零余额连修三块共加 60、战斗中边拆边修、翻越打断后须重按、失去目标和死亡清零。准备期和刷怪中都可购弹，接近上限按整份收费，满备弹拒绝交易。检查视线遮挡、提示显示和武器 HUD 刷新。 |
| 3. 验证失败与重开 | 覆盖零弹且买不起、玩家死亡后交易关闭、实际点击重生。新局应恢复初始余额、开局弹药和地图木板，正常创建 HUD。 |
| 4. 复验十回合收支 | 记录每波结束的弹量与余额、修窗和购弹次数、首次断弹时点。按实际命中率检查开局是否能赚到首份购弹费用，以及修窗奖励对后半局补给的影响。[基线与调整后逐波账目](../guides/economy-balance.md)包含实测命中率与不同命中率下的预算。 |
