# 玩家受击镜头抖动

状态：`2026-12-02` C++ 已实现，Win64 Development Editor 构建通过。蓝图资产由用户创建和配置，有渲染 PIE 尚待执行。泛血 UI 由用户反馈已完成；抖动沿用玩家实际扣血入口，与泛血分别触发。

## 触发与连续受击规则

- `AMyCharacter::TakeDamage()` 完成扣血后，仅在实际伤害大于 `0` 时尝试播放受击抖动。本地玩家通过自己的 `PlayerCameraManager` 播放。
- 当前受击抖动仍在播放或淡出时，新伤害正常扣血、刷新泛血等待时间，但跳过本次抖动请求。既不叠加强度，也不重启、延长或排队。
- 上一次抖动完全结束后，只有下一次有效受击才启动新抖动；结束本身不会补播期间忽略的请求。
- 使用 `StartCameraShake()` 返回的实例判断 `IsFinished()`，不另设与资产时长重复的冷却计时器。不得只检查指针是否为空，也不得仅依赖 `bSingleInstance`：UE 当前实现会在重复启动单实例时重启已有抖动。
- `bSingleInstance` 可在该专用资产中开启作为附加保护；实际跳过规则仍由 C++ 控制。该受击类只通过这一入口播放。

示例：假设一轮从 `t=0` 播放到 `t=0.4`，`t=0.1` 和 `t=0.3` 的受击只扣血及刷新泛血；`t=0.4` 结束不补播，`t=0.6` 再受击才启动下一轮。同帧实际执行时以引擎报告的结束状态为准。

## 职责与参数

| 位置 | 职责 |
| --- | --- |
| `AMyCharacter` | 保存可编辑的抖动类、整体强度与播放空间，通过 `TryPlayHitCameraShake()`，持有当前受击抖动实例引用。只负责触发门禁和结束清理。 |
| `PlayerCameraManager` | 通过标准相机抖动通道修改最终相机视图，管理实例播放和结束。 |
| `BP_PlayerHitCameraShake` | 使用 `CameraShakeBase` 蓝图，根 Pattern 选择 `PerlinNoiseCameraShakePattern`，统一编辑具体表现。不新增手写抖动曲线算法或通用受击管理器。 |

表现参数全部通过编辑器调整，不在 C++ 中写死振幅、频率和时长。

| 编辑位置 | 可调内容 |
| --- | --- |
| 角色蓝图 `Camera | HitReaction` 类默认值 | `HitCameraShakeClass`、`HitCameraShakeScale`、`HitCameraShakePlaySpace`，选择自定义空间时使用的 `HitCameraShakeUserPlaySpaceRot`。 |
| 抖动蓝图根 Pattern 的 Timing | `Duration`、`BlendInTime`、`BlendOutTime`。 |
| 根 Pattern 的 Rotation | Pitch、Yaw、Roll 各自的 Amplitude 与 Frequency，以及旋转总振幅、总频率乘数。 |
| 根 Pattern 的 Location | X、Y、Z 各自的 Amplitude 与 Frequency，以及位置总振幅、总频率乘数。 |
| 根 Pattern 的 FOV | FOV 的 Amplitude 与 Frequency。 |

建议首轮使用相机局部空间、整体强度 `1`，位置与 FOV 振幅先设 `0`，以旋转为主调试。具体旋转参数和时长由用户在编辑器试调，本轮不确定最终视觉数值。

抖动必须配置为有限时长：本机 `USimpleCameraShakePattern` 的 `Duration <= 0` 表示无限播放，不能把它当作禁用；否则连续受击门禁将一直阻止下一轮。禁用可通过不配置类或将整体强度设为 `0`。C++ 使用类默认对象的 `GetShakeInfo()` 检查固定正时长且数值有限；不满足时跳过播放并记录警告，不增加第二份持续时间控制。

当前本机 `EngineCameras` 插件默认启用，包含 Perlin Pattern。本轮 C++ 只引用 Engine 模块的 `UCameraShakeBase`，未为蓝图 Pattern 增加 C++ 模块依赖；具体资产创建时再核对项目实际插件状态。

## 与现有相机、射击的关系

- 当前角色 Tick 将控制器角度与 `RecoilOffset` 合成为相机和手臂角度，瞄准与跑步另行更新基础 FOV。受击抖动由 CameraManager 在最终视图上施加，不把它写入控制器角度或后坐力状态，也不在角色 Tick 中重复覆盖相机组件。
- 泛血与受击抖动分别判断。即使泛血 UI 未配置，也能尝试抖动；抖动被门禁跳过时，泛血仍从最后一次受击重新计时。
- **已确认：保留当前射击方向，受击抖动只影响画面。** 用户于 `2026-12-02` 明确选择保留当前射击方向。`GetShotView()` 继续从相机组件取起点，以控制器加后坐力取射线方向，不读取最终 CameraManager 的抖动视图。抖动期间射线与屏幕中心可能存在短暂偏差，本阶段不改动射击链路。
- 默认沿用泛血有效伤害范围，包含致死的那次有效扣血；死亡后被拒绝的追加伤害不触发。当前玩家死亡清理尚未实现，本轮不添加死亡相机或复活流程。
- 角色 EndPlay 时仅停止自身持有的受击抖动并清空引用，使用启动该实例的 CameraManager，不调用停止全部相机抖动。代码使用弱引用保留实例与启动它的 CameraManager，仅在实例仍为 Active 时停止。引擎会按类复用过期实例，因此此专用受击类不要再从其他系统启动，以保持实例归属明确。其他类的抖动不受清理影响。

## 用户蓝图配置步骤

C++ 源码入口：[MyCharacter.h](../../Source/Testing_Cpp_FPS_Demo/Public/MyCharacter.h)、[MyCharacter.cpp](../../Source/Testing_Cpp_FPS_Demo/Private/MyCharacter.cpp)。常规构建已完成，重新打开项目后操作：

1. 在内容浏览器创建“蓝图类”，展开“所有类”，选择 `CameraShakeBase`，命名为 `BP_PlayerHitCameraShake`，可放在 `Content/Player/Camera/`。如果只看到旧式 Matinee 类，不要选择旧类；先确认 `Engine Cameras` 插件已启用。
2. 打开蓝图的“类默认值”，将 `Root Shake Pattern` 设置为 `Perlin Noise Camera Shake Pattern`，展开内联参数。`Single Instance` 可开启作为额外保护；实际防重启规则已由 C++ 实现。
3. 在 Timing 设置严格大于 `0` 的 `Duration`，以及 `Blend In Time` 和 `Blend Out Time`。建议试调起点：时长 `0.35 s`、淡入 `0.05 s`、淡出 `0.15 s`，这组数值仅为预览起点，不是固定玩法参数。
4. 在 Rotation 设置 Pitch/Yaw/Roll 的振幅与频率。可先试 Pitch `Amplitude=1 / Frequency=15`、Yaw `0.4 / 12`、Roll `0.3 / 10`，旋转总振幅与总频率乘数均为 `1`。之后按实际画面自行调整。
5. 在 Location 将 X/Y/Z 振幅设为 `0`，在 FOV 将振幅设为 `0`，先验收旋转反馈；这些通道的振幅、频率与总乘数仍可在编辑器调整。编译并保存抖动蓝图。
6. 打开 `BP_MyCharacter` 的类默认值，在 `Camera | HitReaction` 将 `HitCameraShakeClass` 设为该蓝图、`HitCameraShakeScale=1`、`HitCameraShakePlaySpace=CameraLocal`。仅选择 `UserDefined` 时需要调整 `HitCameraShakeUserPlaySpaceRot`。编译并保存角色蓝图。
7. 不要在角色或抖动蓝图中额外接 `Start Camera Shake`、Delay、计时器或受伤事件。C++ 已负责触发、跳过连续请求和角色退出时清理，蓝图只配置表现。

## 待执行 PIE 验收

在 `L_ZombieTest_Whitebox` 使用有渲染 PIE，分别观察单次、连续受击和开火/瞄准时的表现。默认僵尸近战间隔约 `1 s`，短于该间隔的抖动不会覆盖“播放中再次受击”分支；专项验证可临时把抖动时长设为 `2.5 s`，观察一轮内两次后续攻击不会重启或加重，完全结束后下一次攻击才开始新一轮，完成后恢复视觉参数。只调整用户自己的抖动蓝图，不改僵尸攻击参数。

| 用例 | 预期 |
| --- | --- |
| 单次有效受击 | 一次抖动，平滑结束，无残留角度或 FOV 偏移。 |
| 抖动中多次受击，包括淡出阶段 | 每次正常扣血、泛血刷新；抖动实例不重启、不加重、不延长，结束后不补播。 |
| 结束后再次有效受击 | 启动新的一轮；同帧多次伤害最多启动一轮。 |
| 调整编辑器参数 | 时长、淡入淡出、振幅、频率、强度及空间按配置生效，无需修改 C++。 |
| 未配置类、整体强度为零、零伤害、死亡后追加伤害 | 不启动抖动，既有伤害与泛血链路按各自条件正常工作。 |
| 同时开火回正、转头、瞄准和跑步 | 受击抖动结束后基础视角和 FOV 连续，后坐力基准不被污染；射击方向仍取控制器加后坐力，不随受击抖动改变。 |
| EndPlay 或退出 PIE | 清理本角色的抖动，不影响其他种类的相机效果，无无效对象访问。 |

## 本轮实际验证

- 用户保存并关闭编辑器后，执行 Win64 Development Editor 常规构建，`Result: Succeeded`，日志 `Saved/Logs/PlayerHitCameraShakeBuild.log`；角色、新属性生成代码及 DLL 链接通过。
- 新增 C++ 表现配置反射与编辑条件已检查。按本轮修改前副本核对 `GetShotView()` 未改动，新增差异只涉及抖动配置、伤害后通知、防重入与生命周期清理。
- 核对引擎 `IsFinished()`、`IsActive()`、`GetShakeInfo()`、单实例重启及过期池按类复用的行为，未增加抖动计时器。
- 当前玩家蓝图和泛血蓝图的文件哈希与修改前一致，本轮未修改或保存蓝图资产。
- 文档链接及本轮新增行空白检查通过。未创建最终抖动蓝图，未执行 PIE；上表是待用户配置后执行的验收范围，不以构建通过代替运行或视觉验收。

## 2026-12-02 配置排查：受击无可见抖动

用户配置后反馈完全没有抖动。MCP 只读查询当前编辑器默认对象确认：

- 当前角色资产已迁至 `/Game/BluePrint/Player/BP_MyCharacter`，`HitCameraShakeClass` 正确指向 `/Game/BluePrint/Effects/BP_PlayerHitCameraShake`，整体强度 `1`、空间 `CameraLocal`。
- 抖动根 Pattern 为 Perlin Noise，Duration `0.35 s`、Blend In `0.05 s`、Blend Out `0.15 s`，均符合当前入口条件。
- `RotationAmplitudeMultiplier=0`，`LocationAmplitudeMultiplier=0`，FOV Amplitude `0`，因此所有输出通道的振幅都为零。各旋转轴当前 Amplitude 和 Frequency 均为 `1`，总旋转乘数为零时这些轴参数不会产生可见效果。

用户修正方法：在抖动蓝图类默认值展开根 Pattern 的 Rotation，将 `Rotation Amplitude Multiplier` 改为 `1`，保持 `Rotation Frequency Multiplier=1`；按需要设置 Pitch/Yaw/Roll 频率，然后编译、保存并重新 PIE。Location 总振幅乘数和 FOV 振幅可以继续保持零，以单独调试旋转反馈。

本轮未修改源码或蓝图资产，未启动 PIE。日志确认最近僵尸近战已对玩家产生多次 `10` 点实际伤害，但该日志本身不证明镜头播放状态；修正配置后的实际可见抖动及连续受击规则仍待确认。该问题已有明确的零输出配置证据，本轮不扩大到 C++ 修改或引入调试框架。
