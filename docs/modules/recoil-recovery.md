# 后坐力回正

`AMyCharacter` 在停火后平滑收回剩余的垂直后坐力，保留水平朝向。玩家已将视角压到基准或更低时，松手后维持停火俯仰。 [声明](../../Source/Testing_Cpp_FPS_Demo/Public/MyCharacter.h) · [实现](../../Source/Testing_Cpp_FPS_Demo/Private/MyCharacter.cpp)

## 函数与变量

| 入口 | 用途 |
| --- | --- |
| `GetRecoilViewRotation()` | 将控制器朝向与后坐力偏移合成，应用相机俯仰限制。记录基准、停火结算、相机和手臂更新使用同一可见角度。 |
| `SettleRecoilRecovery()` | 停火后只结算一次，计算可回收的俯仰量，并把可见 Yaw 写入控制器。 |
| `UpdateRecoilRecovery(DeltaTime)` | 由角色 `Tick()` 在写入相机和手臂朝向前调用。处理待结算或逐帧回正。 |

| 变量 | 用途 |
| --- | --- |
| `RecoilStartPitch` | 本轮最低的开火基准俯仰。`ShotStartPitch` 是本次开火起点的临时值，`GetValue()` 读取已存基准。 |
| `RecoilOffset` | 控制器朝向之外的偏移，`X` 为 Pitch，`Y` 为 Yaw。结算后 `X` 只保留可回收量，`Y` 已并入控制器并清零。 |
| `RecoilState` | 当前阶段，决定 `Tick()` 执行结算还是衰减。 |
| `RecoilRecoverySpeed` / `RecoilRecoveryTolerance` | 平滑回正的速度与归零阈值。速度可在角色蓝图默认值调整，阈值为 `0.01°`。 |

## 状态与时序

1. `Idle`。基准为空。本轮第一发后坐力生效前，`ApplyRecoil()` 记录可见俯仰，进入 `Accumulating`。
2. `Accumulating`。同一段连发只累加偏移。`StopFire()` 将状态切到 `PendingSettlement`。空弹按下再松开时，既有回正照常继续。
3. `PendingSettlement`。等松手同一帧的鼠标转动应用到控制器后，由 `Tick()` 结算一次，再进入 `Recovering` 或直接回到 `Idle`。
4. `Recovering`。每帧将 `RecoilOffset.X` 乘以 `exp(-RecoilRecoverySpeed × DeltaTime)`。回正期间可以自由转动视角。若再次开火，保留剩余偏移，基准取旧基准与本次第一发前的可见俯仰中较低的值，然后进入 `Accumulating`。

结算时无需回正或回正达到阈值时，俯仰偏移归零，状态转回 `Idle`，`RecoilStartPitch.Reset()` 清空基准。清空后下次从新的可见俯仰开始记录。

## 停火结算

从限制后的可见俯仰分别减去基准俯仰与控制器俯仰，各取非负值，最后取两者中较小的量。这样自动回正既受基准限制，也只移除实际可见的抬升，保留鼠标主动抬高的部分。

结算将控制器俯仰写为「停火俯仰 − 回正量」，将 `RecoilOffset.X` 设为回正量，并将可见 Yaw 写入控制器再清零 `RecoilOffset.Y`。结算前后的画面朝向相同，后续帧只衰减垂直偏移。基准用于确定停火时的回正量，鼠标输入可以自由越过基准。

| 开火基准 | 停火时控制器俯仰 | 停火时可见俯仰 | 无后续鼠标输入时 |
| --- | --- | --- | --- |
| `10°` | `5°` | `10°` | 保持 `10°`。 |
| `10°` | `4°` | `9°` | 保持 `9°`。 |
| `10°` | `8°` | `13°` | 回收 `3°`，停在 `10°`。 |
| `10°` | `15°` | `18°` | 回收 `3°`，停在玩家主动抬到的 `15°`。 |

## 回归检查

- 对照上表检查停火与回正结果，同时确认停火瞬间朝向连续，水平朝向在回正期间保持。
- 检查同帧松手压枪、取消输入、空弹按下松开及接近俯仰上限时的表现。
- 在回正途中分别从高于和低于基准的角度重新开火。回正完成后转向另一处，确认新的第一发重新记录基准。
