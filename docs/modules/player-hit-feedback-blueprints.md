# 玩家受击表现：蓝图迁移步骤

更新时间 `2026-12-09`。泛血和受击抖动均已接好并保存。C++ 管理通用 UserWidget 的生命周期，蓝图负责受击表现。下文记录现行接线和验收入口。

## C++ 与迁移前参数

`AMyCharacter::TakeDamage()` 继续结算实际伤害及死亡，只有实际扣血大于 `0` 才调用 `OnPlayerHit(ActualDamage)`。这是 `BlueprintImplementableEvent`，在 `BP_MyCharacter` 实现 **Event On Player Hit**；零伤害及死亡后拒绝的追加伤害不调用，致死的有效伤害仍调用。不要用 `Event AnyDamage` 替代此入口，它不是本次结算完成后的同一时机。

已删除 `BloodUI.h/.cpp`、原生泛血类及其绑定/计时，移除角色中的原生泛血表现调用、抖动配置/实例/播放函数。角色只保留通用 `BloodUIClass : UUserWidget`、蓝图只读实例 `BloodUI` 以及 BeginPlay/EndPlay 生命周期。UMG 供角色私有实现中的武器与泛血 UI 创建使用，依赖放在 Private。`DefaultEngine.ini` 的 ClassRedirect 将旧原生 `BloodUI` 映射至引擎 `UserWidget`，供未迁移资产继续打开；资产重设并保存、确认没有旧引用前保留该重定向。

下表记录资产位置和迁移前的参数。抖动的时长与混合参数现存于角色蓝图。

| 项目 | 当前值 |
| --- | --- |
| 玩家蓝图 | `/Game/BluePrint/Player/BP_MyCharacter` |
| 泛血控件 | `/Game/UI/UI_BloodUI` |
| 泛血等待时间 | 现由角色的 `HealDelay` 提供 |
| 抖动类 | `/Game/BluePrint/Effects/BP_PlayerHitCameraShake` |
| 整体强度 | `5` |
| 时长 / 淡入 / 淡出 | `0.35 / 0.05 / 0.15 s` |
| 播放空间 / 自定义旋转 | `CameraLocal` / `(0,0,0)` |
| Rotation 总振幅 / 总频率乘数 | `1 / 1` |
| Pitch、Yaw、Roll | 各自 Amplitude `1`、Frequency `1`，不要在本次迁移顺便改成示例频率 |

## 一、恢复纯蓝图泛血控件

1. 重新打开项目，打开 `UI_BloodUI`。在 Class Settings 确认父类为 **UserWidget**；重定向应使旧资产可加载，如仍显示其他父类，使用 File → Reparent Blueprint 选择 UserWidget。保留 Designer 的 `Blood`（Image，Is Variable 勾选）和 Animations 中的 `BloodFade`。
2. 旧的父类 `Event BloodFadeAnim` 已没有对应原生事件：断开并删除这个事件节点，保留它后面的 Play Animation。新增同名 **Custom Event `BloodFadeAnim`**，接回 Play Animation。若原图已经是自定义事件，可直接保留。
3. 若旧 `Get BloodFade` 或 `Get Blood` 提示父类属性不存在，删除这两个旧 Getter，从 Animations / Designer 面板重新拖出实际动画与控件引用接回；不需要重做图片或动画。删除指向旧 C++ 受击表现函数的失效调用。保存前完成这些修复。
4. `ShowBlood` 接收角色传入的浮点 `HealDelay`。控件保存单次恢复计时器的句柄，用于再次受击时清除上一轮。
5. `Event Construct`：对 `Blood` 调用 **Set Render Opacity = 0**；对 Self 的 Visibility 选择 **Not Hit-Testable (Self & All Children)**，保证不挡鼠标。保留已有 Construct 内容，追加到现有执行链，不重复创建 Construct 事件。
6. 新增 Custom Event **ShowBlood**，按下方执行链连接。

```text
ShowBlood
  → Stop Animation（Target=Self，In Animation=BloodFade）
  → Blood.Set Render Opacity(0.4)
  → Clear and Invalidate Timer by Handle（RecoverTimerHandle）
  → Branch(HealDelay > 0)
      True  → Set Timer by Event（Time=HealDelay，Looping=false）
                Event → Create Event，选择 BloodFadeAnim（无参数）
                Return Value → Set RecoverTimerHandle
      False → 调用 BloodFadeAnim
```

每次受击先清旧句柄、再建立单次计时器，因此从最后一次受击重新等待；不要用普通 Delay，也不要开启 Looping。

7. `BloodFadeAnim`：从 `0` 开始正向播放 `BloodFade` 一次，倍率 `1`、Restore State 关闭；轨道仅修改 `Blood.RenderOpacity`，从 `0.4` 到 `0`，末帧保持 `0`。淡出中再次受击会被 ShowBlood 停止，并重新显示 `0.4`。
8. `Event Destruct`：Clear and Invalidate `RecoverTimerHandle`，再 Stop Animation(BloodFade)，保留现有清理内容。编译并保存 `UI_BloodUI`。

## 二、C++ 创建 UI，玩家蓝图通知表现

用户确认由 C++ BeginPlay 管理创建，泛血行为保持纯蓝图。角色提供 `BloodUIClass : UserWidget Class Reference` 和继承的、只读的 `BloodUI : UserWidget Object Reference`，不需要恢复原生 UBloodUI 父类。

1. 在 `BP_MyCharacter` 类默认值的 `Health | UI` 中将 `BloodUIClass` 设为 `UI_BloodUI`，编译保存。C++ BeginPlay 仅为本地 PlayerController 创建一次并 Add to Player Screen，EndPlay 移除并清空引用。
2. 删除此前按旧步骤添加的泛血 Create Widget / Add to Player Screen 接线；不再添加这一套 BP BeginPlay 创建逻辑。若已经创建 `BloodUIRef` 变量，先替换其全部使用位置后删除，直接读取继承的 `BloodUI`。
3. 添加父类提供的 **Event On Player Hit**（Actual Damage 参数由 C++ 提供，不要另建同名自定义事件）。`Is Locally Controlled` 为真时执行 Sequence：Then 0 → Get BloodUI → Is Valid → Cast to UI_BloodUI → ShowBlood（传入角色的 `HealDelay`）；Then 1 调用下一节的 TryPlayHitShake。Cast 是因为 C++ 只保存通用 UserWidget 类型。
4. C++ 先调用 Super::BeginPlay，再创建 UI；BP BeginPlay 可能早于创建，因此不要在 BP BeginPlay 缓存或使用 BloodUI。在实际 OnPlayerHit 时读取继承引用即可。此事件中不再扣血、不播放 AnyDamage 的另一套表现，抖动被跳过不能影响泛血更新。

## 三、用纯蓝图控制抖动生命周期

本机 UE 5.8 的 CameraShakeBase `IsFinished()`、`IsActive()` 没有 UFUNCTION，不能直接当蓝图节点使用。为了完整移出 C++，改用一条蓝图 Timeline 统一控制生命周期和强度包络；结尾明确停止实例后才解锁，不使用另一个猜测资产结束时间的 Delay。

### 资产准备与变量

在 `BP_PlayerHitCameraShake` 保留原有 Perlin Pattern 和各轴振幅、频率、乘数，**只将根 Pattern 的 Duration、Blend In Time、Blend Out Time 都设为 `0`**，编译保存。Duration `0` 在引擎中代表无限；这里由玩家蓝图 Timeline 负责有限播放和淡入淡出，避免两套时间控制相互覆盖。迁移后不要再使用其他事件单独启动此专用抖动类。

在 `BP_MyCharacter` 的类默认值调整抖动类、强度、时长和淡入淡出。`Start Camera Shake` 节点使用 `CameraLocal`，自定义空间旋转为 `(0,0,0)`。

| 变量 | 类型 | 默认值 |
| --- | --- | --- |
| `HitCameraShakeClass` | CameraShakeBase Class Reference | BP_PlayerHitCameraShake |
| `HitCameraShakeScale` | Float | `5` |
| `HitShakeDuration` | Float | `0.35` 秒，需大于零；非正值不启动 |
| `HitShakeBlendInTime` | Float | `0.05` 秒 |
| `HitShakeBlendOutTime` | Float | `0.15` 秒 |
| `bHitShakePlaying` | Boolean | false，仅运行时状态，不对实例开放编辑 |
| `ActiveHitCameraShake` | CameraShakeBase Object Reference | None，仅运行时状态 |
| `HitCameraShakeManager` | PlayerCameraManager Object Reference | None，仅运行时状态 |

### Timeline 与启动门禁

1. 玩家事件图使用长度为 `1.0` 的 Timeline **TL_HitShake**，关闭 Loop / AutoPlay。Update 通过 **Get Playback Position** 读取 `0` 到 `1` 的播放进度，现有两条草稿轨道没有接线。
2. 新增 Custom Event **TryPlayHitShake**。先 Branch `bHitShakePlaying`：True 直接结束本次请求；False 才继续。检查抖动类不为空、`HitCameraShakeScale > 0`、`HitShakeDuration > 0`，否则不启动。
3. Get Controller → Cast to PlayerController → 取该 Controller 的 Player Camera Manager，保存为 `HitCameraShakeManager`。调用其 **Start Camera Shake**，Class 和 Scale 接对应蓝图变量，Play Space 使用 `CameraLocal`；Return Value 保存为 `ActiveHitCameraShake`。不用 Get Player Controller 0，沿用当前角色自己的 Controller。
4. 只有返回实例有效时继续：对实例 **Set Shake Scale = 0**（这个属性在引擎中是 BlueprintReadWrite）→ Set `bHitShakePlaying=true` → 对 TL_HitShake **Set Play Rate = 1 / HitShakeDuration** → **Play from Start**。返回空值不锁门禁。Start 和 Set Scale 在同一执行链、同一帧完成。

### Timeline Update：控制淡入淡出

Update 先确认实例有效，再计算两段强度。`Progress` 来自 Timeline 的播放位置。

```text
T = Progress × HitShakeDuration
FadeIn  = HitShakeBlendInTime  > 0 ? Clamp(T / HitShakeBlendInTime, 0, 1) : 1
FadeOut = HitShakeBlendOutTime > 0 ? Clamp((HitShakeDuration - T) / HitShakeBlendOutTime, 0, 1) : 1
Alpha   = Min(FadeIn, FadeOut)
ActiveHitCameraShake.ShakeScale = HitCameraShakeScale × Alpha
```

实际接线用 `Map Range Clamped` 把经过或剩余秒数映射到 `0～1`，并用 `Select Float` 在非正混合时长时选 `1`。Update 只写抖动实例的 `ShakeScale`。

### Timeline Finished 与退出清理

- **Finished**：若 Manager 与实例有效，先 **Stop Camera Shake**（该 Manager、该实例，Immediately=true）→ 清空 ActiveHitCameraShake、HitCameraShakeManager → 最后 `bHitShakePlaying=false`。淡出已由 Timeline 完成，不能再非立即停止并提前解锁。无效实例路径也清引用并解锁。
- 如果 Update 遇到无效实例：Stop TL_HitShake，清空引用并解锁；不要让状态永久卡在 true。
- `Event EndPlay`：Stop TL_HitShake → 停止本角色保存的实例（Immediately=true）→ 清空引用及门禁。UI 的 Remove from Parent 由 C++ EndPlay 完成，蓝图不再重复移除。保留现有 EndPlay 内容，不调用 Stop All Camera Shakes。控件 Destruct 会清理泛血计时器。
- 连续受击只会经过启动门禁，绝不调用 Timeline Play from Start 或修改上一轮进度；不保存“待播”标志。上一轮 Finished 后不主动调用 TryPlayHitShake，必须等下一次 OnPlayerHit。

## 四、验收

`BP_MyCharacter` 和 `BP_PlayerHitCameraShake` 已保存。维修站有渲染 PIE 的已执行检查见 [交接](../handoff.md)。

| 用例 | 预期 |
| --- | --- |
| 初始进入 | 无泛血、不抖动，C++ 只为本地玩家创建一次 UI。 |
| 单次受击 | 扣血后 Blood=0.4，等待当前 HealDelay 后淡出；同时播放一轮平滑抖动。 |
| 等待及淡出中再次受击 | 每次泛血都恢复 0.4，并从最后一次受击重新计时。 |
| 抖动中及淡出中再次受击 | 正常扣血和刷新泛血，抖动不重启、不叠加、不延长，结束后不补播。 |
| 抖动结束后再次受击 | 启动下一轮；可暂将 HitShakeDuration 设为 2.5 秒覆盖约 1 秒的僵尸攻击间隔。 |
| 零伤害、死亡后追加伤害 | 不产生新的 OnPlayerHit；致死的有效命中仍有反馈。 |
| 转头、瞄准、开火与回正 | 射击继续使用现有方向，抖动结束无残留偏移。 |
| EndPlay、重进关卡 | UI/计时器/Timeline/抖动均清理，无重复实例。 |

已执行的 PIE 用例及验证边界见 [交接](../handoff.md)。
