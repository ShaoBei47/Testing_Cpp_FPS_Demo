# 玩家泛血 UI

状态：`2026-12-02` 用户最新反馈“泛血 UI 实现完成”；代理未另行复测最终资产与画面。此前 C++ 部分已实现并通过 Development Editor 构建。历史接入分工：用户负责 [UI_BloodUI](../../Content/UI/UI_BloodUI.uasset) 的父类、事件与角色类配置，下文待验收项保留为代理未独立确认的范围。

## 目标与现状

- 僵尸攻击造成实际伤害后，将 `Blood` 控件的渲染不透明度设为 `0.4`；等待 `ToRecoverTime` 秒后，调用蓝图事件 `BloodFadeAnim` 播放 `BloodFade`，最终淡出至 `0`。
- `ToRecoverTime` 默认 `1.5` 秒，可在编辑器调整，表示开始淡出前的等待时间，不是动画时长，也不代表生命恢复。
- 当前 `AMyCharacter::TakeDamage()` 已结算实际扣血和死亡状态；僵尸 `TryMeleeAttack()` 通过 `ApplyDamage` 进入此入口。已在实际扣血大于 `0` 后调用泛血控件的 `ShowBlood()`。
- 当前资产为 `UUserWidget` 子类，Canvas 下有 `Blood`（Image）。重新查询确认 `Blood` 的 `bIsVariable=true`，`BloodFadeAnim` 自定义事件已连接 `PlayAnimation`，动画输入来自 `BloodFade`，从 `0 s` 开始、正向播放一次、倍率 `1`、`bRestoreState=false`。此前 `read_graph_dsl` 返回空字符串，不能据此认定事件图为空；本次使用 `find_nodes`、`list_events` 和 `get_node_infos` 交叉确认。具体动画曲线、时长及磁盘保存状态需实施时核对，本轮未修改、编译或保存资产。

## 职责与调用链

保持 `UI_WeaponUI` 与 `UI_BloodUI` 独立，本次不引入 `Main_UI`。

| 所属位置 | 职责 |
| --- | --- |
| `AMyCharacter` | 为本地玩家创建一次泛血 UI，持有实例，实际扣血大于 `0` 后调用显示入口，`EndPlay()` 移除 UI。与现有武器 UI 生命周期保持一致。 |
| `UBloodUI : UUserWidget` | 作为 `UI_BloodUI` 的 C++ 父类，绑定 `Blood`，提供 `ShowBlood()`，负责停止旧淡出、设置不透明度和重置单次恢复定时器。 |
| `UI_BloodUI` 蓝图 | 保留布局、图片和 `BloodFade` 动画；实现父类声明的 `BloodFadeAnim` 蓝图事件，从头播放一次淡出。 |

`ToRecoverTime` 位于 `UBloodUI`，使用 `EditDefaultsOnly`，在 `UI_BloodUI` 类默认值中调整，单位为秒、最小值为 `0`。运行时定时器也由该控件持有，玩家角色无需了解动画名称和等待时长。通过类型明确的 C++ 父类调用蓝图事件，不采用按字符串查找函数的方式。现有 `BloodFadeAnim` 是蓝图自定义事件；实施父类声明时需要处理同名冲突，将已有播放接线保留并迁移到父类事件实现，不能直接假设重设父类即可完成覆盖。

```text
僵尸 ApplyDamage
  → AMyCharacter::TakeDamage 完成扣血
  → ActualDamage > 0 且存在本地泛血 UI
  → UBloodUI::ShowBlood
      → 停止 BloodFade，设置 Blood.RenderOpacity = 0.4
      → 重置恢复定时器，等待 ToRecoverTime
      → BloodFadeAnim（蓝图事件）
      → 从头播放 BloodFade，淡出到 0
```

按玩家实际扣血统一触发，目前覆盖僵尸近战；不在 UI 内判断攻击者类型。该方案会使未来其他有效伤害也触发相同反馈，若后续明确要求仅限僵尸，应在角色通知入口增加来源判定。

## 时序与边界

- 初始 `Blood` 不透明度为 `0`；控件不拦截鼠标命中。仅修改 `Blood`，不修改整个 UI 的透明度。
- 每次有效受伤都重置同一个单次定时器，从最后一次受伤重新等待，不叠加不透明度。普通 `Delay` 不适合表达这里需要的重复受击重置规则。
- 淡出期间再次受伤时，先停止旧动画，再设为 `0.4`，防止旧动画继续覆盖显示值；随后重新等待完整时长。停止动画时避免触发新的恢复调度。
- 定时到期只调用一次 `BloodFadeAnim`。动画将 `Blood` 的渲染不透明度从 `0.4` 变为 `0`，结束后保持 `0`；核对播放节点的结束恢复状态选项，不使旧值重新显现。
- `ToRecoverTime = 0` 时直接开始淡出；不要依赖零间隔定时器回调。负值按 `0` 处理。
- 默认包括致死的那次有效伤害；死亡后拒绝的追加伤害不刷新泛血。此阶段不新增死亡界面或复活逻辑。
- 控件销毁时清理定时器并停止动画，避免移除 UI 后继续回调。每次生成新的玩家角色时使用新的 UI 实例。
- 镜头抖动与音效留待后续接入玩家受伤反馈，不放进泛血控件。

## 用户蓝图接入步骤

常规构建已完成，重新打开项目后操作。C++ 入口见 [BloodUI.h](../../Source/Testing_Cpp_FPS_Demo/Public/BloodUI.h)、[BloodUI.cpp](../../Source/Testing_Cpp_FPS_Demo/Private/BloodUI.cpp) 和 [MyCharacter.cpp](../../Source/Testing_Cpp_FPS_Demo/Private/MyCharacter.cpp)。

1. 打开 `UI_BloodUI`，先将已有自定义事件 `BloodFadeAnim` 临时重命名为 `BloodFadeAnim_Old`，保留它后面的 `Play Animation` 和 `BloodFade` 引用节点，避免与新父类同名事件冲突。
2. 在“文件 → 重新设置父类（Reparent Blueprint）”中选择 C++ 类 `BloodUI`（类名不含 `U` 前缀）。保留 Image 名称 `Blood` 和动画名称 `BloodFade`，二者由 C++ 的 `BindWidget` / `BindWidgetAnim` 绑定。`BloodFade` 同时标记为 `BlueprintReadOnly`，允许已有 `Get BloodFade` 节点读取动画引用。
3. 在事件图添加继承自父类的 `Event BloodFadeAnim`（界面可能显示为 `Event Blood Fade Anim`），将执行线接到原来的 `Play Animation`，随后删除临时旧自定义事件。不要再新建同名自定义事件。
4. 保持 `Play Animation` 的动画为 `BloodFade`、开始时间 `0`、播放次数 `1`、正向、速度 `1`、`Restore State` 关闭。确认动画轨道控制的是 `Blood` 的 `Render Opacity`，首帧 `0.4`、末帧 `0`。淡出时长沿用用户制作的动画。
5. 在 `UI_BloodUI` 类默认值的 `Damage | UI` 类别中调整 `ToRecoverTime`（显示名可能为 `To Recover Time`），默认 `1.5 s`。编译并保存。初始隐藏、受击设置 `0.4`、计时与停止旧动画都已由 C++ 负责，蓝图无需添加 Delay 或 Timer。
6. 打开 `BP_MyCharacter`，在类默认值 `Health | UI` 中将 `BloodUIClass`（显示名可能为 `Blood UI Class`）设置为 `UI_BloodUI`，编译并保存。无需在角色蓝图中再次创建或添加泛血控件，也无需重复绑定受伤事件。

## 待执行运行验收

在 `L_ZombieTest_Whitebox` 做有渲染 PIE 小范围验证，记录实际扣血、显示时间与动画表现。暂不重复僵尸肢解及完整入侵回归。

| 用例 | 预期 |
| --- | --- |
| 初始进入及单次僵尸有效攻击 | 初始无泛血；扣血后 `Blood=0.4`，默认等待约 `1.5 s` 后淡出至 `0`。 |
| 等待期间连续受击 | 每次保持 `0.4`，从最后一次有效受击重新等待；旧计时不提前触发淡出。 |
| 淡出期间再次受击 | 立即恢复 `0.4`，旧动画停止，重新等待后完整淡出。 |
| 调整 `ToRecoverTime` | 在类默认值修改后，新实例按修改值等待；`0` 立即开始淡出。 |
| 无效、零伤害及死亡后追加伤害 | 不刷新泛血；致死的有效伤害正常反馈。 |
| 结束 PIE 或移除玩家角色 | 清理计时器及 UI，无残留回调或访问无效对象。 |
| 武器 UI 共存 | 弹量显示及输入正常，泛血不影响武器 UI 的独立显隐。 |

## 本轮实际验证

- 用户保存并关闭编辑器后执行 Win64 Development Editor 常规构建，`Result: Succeeded`。日志：`Saved/Logs/PlayerBloodUIBuild.log`。新控件、角色及生成代码编译和 DLL 链接成功。
- 本轮新增的 `UBloodUI` 公共头依赖 UMG，已将模块中的 UMG 依赖从 Private 移至 Public。
- 核对 UE 5.8 本机 `UUserWidget::StopAnimation` 及 `FTimerManager` 接口；代码使用同一句柄清除并重设单次定时器。
- 未修改蓝图资产。蓝图重设父类、事件迁移、绑定与编译，以及上述 PIE 用例均待用户完成或后续确认，不以 C++ 构建通过替代画面验收。
- 既有玩家血量与死亡实现保持不变；既有工作树中的空白告警不属于本轮新增改动。

`2026-12-02` 接入修正：用户反馈 `Get BloodFade` 提示属性不对蓝图可见。已在 C++ 动画属性上补充 `BlueprintReadOnly`，保留 `Transient` 和 `BindWidgetAnim`；本次 Win64 Development Editor 构建成功（`Saved/Logs/PlayerBloodUIVisibilityBuild.log`），UHT 生成属性含 `BlueprintVisible` 和 `BlueprintReadOnly`；用户重开编辑器后编译 `UI_BloodUI` 的结果待确认。
