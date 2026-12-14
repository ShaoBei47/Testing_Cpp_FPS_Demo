# 维修站单局经济系统设计

设计范围为单人维修站。系统以击杀奖励为收入，以修窗、购弹和购买血量上限为支出。购弹与修窗的十回合配置和实测边界见[十回合经济验收](../guides/economy-balance.md)。

## 局内规则

- 玩家击杀本局回合系统登记的僵尸时获得一次奖励。场景伤害导致的死亡仍可推进回合。非致死命中、存活对象被移除和尸体清理均无奖励。
- **本局余额**跨回合保留。玩家死亡时停止交易和发奖，点击重生重载关卡后恢复初始余额。开局弹药沿用武器的初始配置。开波不再免费补弹。
- **修窗**在窗口附近交互，仅在准备期开放。一次成功交易恢复一块已拆除的木板。木板完整时拒绝交易，已修好的木板随窗口状态延续到后续回合。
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
| `AZombieEntryWindow` | 启动时弱引用本地图的回合管理器。窗口使用统一单板价 120，读取实时准备期状态，校验和恢复原木板。 |
| `AWeaponBase`（扩展） | 持有备弹上限，按当前备弹计算可交付量。武器负责增加备弹，提交后通过 `OnAmmoChanged` 刷新 UI。开局备弹和上限一起配置，上限至少覆盖开局备弹。 |
| `AZombieCharacter` 与 `AZombieRoundManager`（扩展） | 僵尸记录致死伤害来源，回合管理器复用现有死亡去重为击杀归属正确的玩家发奖。回合配置只管理僵尸与刷新参数。 |

### 击杀结算

1. `AWeaponBase` 已把射手控制器传给点伤害。`AZombieCharacter` 在首次判定致死时将致死控制器当时持有的 Pawn 保存为弱引用，再调用可能触发蓝图的伤害和死亡回调。这样即使死亡表现中销毁僵尸，销毁分支仍可读取同一归属。
2. 回合管理器继续用 `LiveZombies.Remove()` 判定这次死亡是否已结算。只在刷怪或清场阶段，且致死来源属于当前玩家时发出奖励。正式死亡通知和已死亡对象的销毁回调经过同一个入口。经济组件在加余额前复核玩家存活。
3. 回合计数仍按僵尸是否实际死亡处理。奖励只在致死归属和回合状态均满足时写入余额。

现有入口见 [武器点伤害](../../Source/Testing_Cpp_FPS_Demo/Private/AWeaponBase.cpp)、[僵尸伤害和死亡](../../Source/Testing_Cpp_FPS_Demo/Private/ZombieCharacter.cpp) 和 [回合死亡记账](../../Source/Testing_Cpp_FPS_Demo/Private/ZombieRoundManager.cpp)。

### 补给点配置与验收

- 从维修站出生点转身，面向隔墙上的 AMMO。大纲中选 `Encounter / Ammo Supply`，在 Supply 调整 `Price`（120）和 `Rounds Per Pack`（30）。单板与一份备弹同价。首杀后余额为 135，可买一份。
- [BP_VIRTUS](../../Content/BluePrint/Weapon/VIRTUS/BP_VIRTUS.uasset) 默认弹匣 30、备弹 210、`Max Reserve Ammo` 300。武器开局把有效上限提高到至少能容纳初始备弹。只有原有[插入通知](../adr/0001-reload-ammo-timing.md)把备弹转入弹匣。
- [FPSInput](../../Content/Input/FPSInput.uasset) 将 E 映射到 `IA_Interact`，仅绑定 `Started`。按键标签写在 `UInteractionPromptWidget::SetPrompt()`。交互组件沿第一人称相机前方查找 250 cm 内的交互体，按下时重新查询。`Interact` 通道使用 `ECC_GameTraceChannel1`，命中后检查到命中点的 Visibility 遮挡。
- `GetAmmoQuote()` 同时用于预览和提交。验证范围见[交接](../handoff.md)。

### 血量上限升级站

- 出生后转身，HEALTH 在 AMMO 左侧，靠近并瞄准 HEALTH 按 E。HUD 显示本次可增加的血量上限和价格，余额不足或上限已满时显示拒绝原因。
- `GetHealthUpgradeQuote()` 同时用于预览和提交。`TryUpgradeMaxHealth()` 将上限加到最多 150 HP，调用与受伤相同的 `StartHealTimer()`。成功购买保留当前 HP，重新等待默认 5 秒后开始回血。

### 准备期修窗

- 单板价格由 `ZombieEntryWindow.cpp` 的 `BoardRepairPrice` 统一提供。每扇窗的独立 Interact 查询盒覆盖三块板和板间空隙，拆空后仍能选中。查询盒忽略移动和 Visibility，不参与导航。
- 窗口的 `GetRepairQuote()` 检查经济初始化、存活、窗口状态和余额。按下 E 时组件重新追踪，窗口重新报价，并在 `TryRepairBoard()` 中再次确认准备期、无人占用和可恢复板位。拆板时只关闭 Actor 碰撞，修复前还需确认木板网格存在、组件允许显示且自身碰撞配置可用。
- 拆板先递减 `RemainingBoards`，修板按该下标恢复隐藏且已关闭碰撞的原板，再递增计数。窗口成功后经济组件扣款并广播余额，交互组件刷新提示。重载从地图重新初始化木板。

### 消费结算

1. 交互组件在按键时复核距离和遮挡。付费目标重用各自的报价规则，检查是否可以尝试交易。
2. `TryPurchase(Price, Deliver)` 检查余额并同步调用目标的交付操作。窗口复核准备期和可恢复木板，武器复核备弹容量，角色复核可提高的血量上限。交付失败时余额保持原值。
3. 交付成功后经济组件扣款，两边状态提交后再更新余额和武器 HUD。预览报价只读取状态。

现有入口见 [角色输入与 HUD 生命周期](../../Source/Testing_Cpp_FPS_Demo/Private/MyCharacter.cpp)、[窗口拆板](../../Source/Testing_Cpp_FPS_Demo/Private/ZombieEntryWindow.cpp) 和 [玩家死亡与暂停](../architecture.md#玩家死亡与暂停)。

## 实施顺序与验收

| 步骤 | 验收 |
| --- | --- |
| 1. 接入余额、击杀奖励和回合改动 | Development Editor 构建通过。核对普通击杀只发一次、场景击杀只计回合、销毁分支去重和跨回合保留。 |
| 2. 交互、购弹与修窗已接入 | 在维修站用有渲染 PIE 跑两个短回合。拆掉多块板后，准备期每次交互只恢复一块，恢复后下一波僵尸仍能拆板和翻窗。战斗中修窗、满窗、余额不足时资源与余额均保持原值。准备期和刷怪中都可购弹，接近上限按整份收费，满备弹拒绝交易。检查视线遮挡、提示显示和武器 HUD 刷新。 |
| 3. 验证失败与重开 | 覆盖零弹且买不起、玩家死亡后交易关闭、实际点击重生。新局应恢复初始余额、开局弹药和地图木板，正常创建 HUD。 |
| 4. 复验十回合收支 | 记录每波结束的弹量与余额、修窗和购弹次数、首次断弹时点。按实际命中率检查开局是否能赚到首份购弹费用，以及后半局是否仍有修窗和购弹的取舍。[基线与调整后逐波账目](../guides/economy-balance.md)包含实测命中率与不同命中率下的预算。 |
