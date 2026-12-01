# 换弹系统设计

## 已确认的决定

弹匣插入时由动画通知触发补弹。`TotalAmmo` 表示备弹量，弹匣余弹 `CurrentAmmo` 单独计数。弹量按武器实例保存。

## 当前实现

| 层 | 职责 |
| --- | --- |
| `IA_Reload` 和 `AMyCharacter` | `FPSInput` 将 R 映射到 `IA_Reload`。`SetupPlayerInputComponent()` 在 `Started` 绑定 `Reload()`，由角色调用 `CurrentWeapon->WeaponReload()`。 |
| `AWeaponBase` | 角色持有的武器为 `Idle`、弹匣未满且有备弹时，`WeaponReload()` 将状态设为 `Reload`，依次调用手臂和枪体的 `PlayReloadMontage()`。蓝图可调用的 `ApplyReload()` 转移 `min(MagSize - CurrentAmmo, TotalAmmo)` 发。 |
| `BP_MyCharacter` 和 `BP_WeaponBase` | 手臂和枪体分别播放各自的空仓换弹蒙太奇。枪体同时播放换弹音效，其 `OnCompleted` 和 `OnInterrupted` 都将武器状态设回 `Idle`。 |
| `AN_ReloadAmmo` | 挂在枪体空仓换弹蒙太奇上。`Received_Notify` 取 `MeshComp` 的所属 Actor，转为 `AWeaponBase` 后调用 `ApplyReload()`。 |

`BP_VIRTUS` 默认 `MagSize = 30`、`CurrentAmmo = 30`、`TotalAmmo = 210`。`Magazine` 组件负责弹匣网格表现。 [角色输入与武器生成](../../Source/Testing_Cpp_FPS_Demo/Private/MyCharacter.cpp) · [武器实现](../../Source/Testing_Cpp_FPS_Demo/Private/AWeaponBase.cpp) · [BP_VIRTUS](../../Content/Weapon/VIRTUS/BP_VIRTUS.uasset)

`ArmMesh` 使用 `ABP_MyCharacter`，`Gun` 使用 `ABP_VIRTUS`，两边的动画图都有 `DefaultSlot`。各自的 `Play Montage` 节点接本侧骨骼网格组件。当前固定使用成对的空仓换弹蒙太奇，弹匣仍有余弹时也走这套表现。 [手臂蒙太奇](../../Content/XL_FPSPack/Weapons/MCX-VIRTUS/Animation/Player/Player_MCX-VIRTUS_Reload_Empty_Montage.uasset) · [枪体蒙太奇](../../Content/XL_FPSPack/Weapons/MCX-VIRTUS/Animation/Weapon/Weapon_MCX-VIRTUS_Reload_Empty_Montage.uasset) · [AN_ReloadAmmo](../../Content/AnimNotify/AN_ReloadAmmo.uasset)

## 完整换弹流程的目标

| 当前状态 | 事件 | 结果 |
| --- | --- | --- |
| 常态 | 接受换弹请求 | 弹匣未满且有备弹时，锁定开火，停止连发，进入等待插入并开始播放换弹。 |
| 等待插入 | 本轮插入通知 | 转移 `min(MagSize - CurrentAmmo, TotalAmmo)` 发，从备弹扣除，加入当前弹匣。进入已补弹状态，继续禁止开火。 |
| 等待插入 | 播放失败、结束或中断 | 解除开火限制，弹量维持请求前的值。正常结束却缺少通知时，检查动画接线。 |
| 已补弹 | 结束或中断 | 解除开火限制，保留已经转移的弹药。 |

每轮只接受一次有效的插入通知，补弹通知与结束回调应关联同一轮换弹。补弹时保持开火锁，直到换弹结束或中断。

首版建议手动换弹。持续按住开火键跨过换弹结束时，下次按下再开火。

## 开火衔接

角色在 `StartFire()` 通过 `CanFire()` 检查 `Idle`、弹量和连发定时器，再设置 `bIsFiring` 并启动武器。定时器直接调用 `FireOneShot()`，因此每发入口也需要检查换弹状态。目标是在接受换弹及最后一发结束时停火，首发打空时也避免启动循环定时器。 [开火代码](../../Source/Testing_Cpp_FPS_Demo/Private/AWeaponBase.cpp#L66)

换弹开始和弹匣打空都属于实际停火。武器停止连发后，应让角色复用松手时的状态结算，清理 `bIsFiring` 并在需要时转入 `PendingSettlement`。满弹或无备弹导致换弹请求被拒绝时，沿原来的开火流程继续。 [角色停火](../../Source/Testing_Cpp_FPS_Demo/Private/MyCharacter.cpp#L239) · [后坐力回正](../modules/recoil-recovery.md) · [换弹后续事项](../handoff.md#换弹后续事项)

## 实现验收

- 弹匣有 `27` 发、备弹 `2` 发时，插入通知前为 `27 / 2`，通知后为 `29 / 0`。重复通知不增加弹量，蒙太奇结束后才恢复开火。
- 插入前打断保留原弹量。插入后打断保留补弹结果。蒙太奇无法启动或缺少插入通知时能解除开火限制。
- 最后一发照常触发开火和命中表现。弹匣打空后连发停止、弹量保持为零、角色开始回正。只剩一发时也满足以上条件。
- 满弹或无备弹时拒绝换弹。连发中换弹成功时，插入前、插入后至动作结束两个阶段都不能开火。验证持续按住开火键和重新按下的行为。
