# 换弹系统设计

## 已确认的决定

弹匣插入时补弹，由动画通知触发。动画通知由用户制作和接线。

## 接入位置

| 层 | 职责 |
| --- | --- |
| `FPSInput` 和 `AMyCharacter` | 新增 `IA_Reload`，在 `SetupPlayerInputComponent()` 绑定 `Started`。角色检查操作许可，并把请求交给 `CurrentWeapon`。开火继续经 `CurrentFireTarget` 分派。 |
| `AWeaponBase` | 保存弹匣容量、当前弹量、备弹和换弹状态。负责接受换弹、停止连发、在通知到达时补弹，并在换弹结束时解除开火限制。 |
| `BP_VIRTUS` 与动画蓝图 | 配置并播放手臂和枪体的换弹蒙太奇。建议由手臂蒙太奇提供本轮的插入通知和结束信号，枪体蒙太奇用于同步表现。 |

当前武器蓝图默认 `MagSize = 30`、`CurrentAmmo = 30`、`TotalAmmo = 210`。首版建议将 `TotalAmmo` 定义为备弹量，弹量按武器实例保存。`Magazine` 组件负责弹匣网格表现。 [角色输入与武器生成](../../Source/Testing_Cpp_FPS_Demo/Private/MyCharacter.cpp) · [武器字段](../../Source/Testing_Cpp_FPS_Demo/Public/AWeaponBase.h) · [BP_VIRTUS](../../Content/Weapon/VIRTUS/BP_VIRTUS.uasset)

UE MCP 已确认 `ArmMesh` 使用 `ABP_MyCharacter`，`Gun` 使用 `ABP_VIRTUS`，两边的动画图都有 `DefaultSlot`。现有空仓换弹蒙太奇成对，资产长度均为约 `2.88 s`。普通换弹也有成对的动画序列。实际播放同步和插入帧在接线后通过 PIE 核对。 [手臂蒙太奇](../../Content/XL_FPSPack/Weapons/MCX-VIRTUS/Animation/Player/Player_MCX-VIRTUS_Reload_Empty_Montage.uasset) · [枪体蒙太奇](../../Content/XL_FPSPack/Weapons/MCX-VIRTUS/Animation/Weapon/Weapon_MCX-VIRTUS_Reload_Empty_Montage.uasset)

## 建议的状态与事件

| 当前状态 | 事件 | 结果 |
| --- | --- | --- |
| 常态 | 接受换弹请求 | 弹匣未满且有备弹时，锁定开火，停止连发，进入等待插入并开始播放换弹。 |
| 等待插入 | 本轮插入通知 | 转移 `min(MagSize - CurrentAmmo, TotalAmmo)` 发，从备弹扣除，加入当前弹匣。进入已补弹状态，继续禁止开火。 |
| 等待插入 | 播放失败、结束或中断 | 解除开火限制，弹量维持请求前的值。正常结束却缺少通知时，检查动画接线。 |
| 已补弹 | 结束或中断 | 解除开火限制，保留已经转移的弹药。 |

三个入口可分别为 `TryStartReload()`、`ApplyReloadAmmo()` 和 `FinishReload()`。动画通知调用武器的 `ApplyReloadAmmo()`，蒙太奇结束或中断调用 `FinishReload()`。重复按换弹键、重复通知以及已经结束的换弹留下的通知都应忽略。通知和结束回调应与同一轮手臂蒙太奇播放关联。

首版建议手动换弹。持续按住开火键跨过换弹结束时，下次按下再开火。

## 开火衔接

当前工作树的 `FireOneShot()` 每发会扣弹，但连发定时器直接调用它，只有 `StartWeaponFire()` 检查了弹量。下一阶段在 `FireOneShot()` 入口统一检查换弹状态和弹量，通过时才扣一发并继续现有开火表现、后坐力、射线和命中表现。打完最后一发应停止连发，首发就是最后一发时也不能启动循环定时器。 [开火代码](../../Source/Testing_Cpp_FPS_Demo/Private/AWeaponBase.cpp#L57)

换弹开始和弹匣打空都属于实际停火。武器停止连发后，应让角色复用松手时的状态结算，清理 `bIsFiring` 并在需要时转入 `PendingSettlement`。角色处理开火请求时，还要保证空弹或换弹期间被拒绝的开火请求不会把 `bIsFiring` 留在 `true`。满弹或无备弹导致换弹请求被拒绝时，沿原来的开火流程继续。 [角色停火](../../Source/Testing_Cpp_FPS_Demo/Private/MyCharacter.cpp#L241) · [后坐力回正](../modules/recoil-recovery.md)

## 实现验收

- 弹匣有 `27` 发、备弹 `2` 发时，插入通知前为 `27 / 2`，通知后为 `29 / 0`。重复通知不增加弹量，蒙太奇结束后才恢复开火。
- 插入前打断保留原弹量。插入后打断保留补弹结果。蒙太奇无法启动或缺少插入通知时能解除开火限制。
- 最后一发照常触发开火和命中表现。弹匣打空后连发停止、弹量保持为零、角色开始回正。只剩一发时也满足以上条件。
- 满弹或无备弹时拒绝换弹。连发中换弹成功时，插入前、插入后至动作结束两个阶段都不能开火。验证持续按住开火键和重新按下的行为。
