# 项目架构

`Testing_Cpp_FPS_Demo` 是 UE 5.8 第一人称射击原型。项目声明一个运行时 C++ 模块，通过 Enhanced Input 绑定玩家操作，通过武器蓝图事件接入开火表现。 [项目描述](../Testing_Cpp_FPS_Demo.uproject) · [模块依赖](../Source/Testing_Cpp_FPS_Demo/Testing_Cpp_FPS_Demo.Build.cs)

## 职责与入口

| 系统 | 职责 | 入口 |
| --- | --- | --- |
| 游戏启动 | 游戏默认地图和编辑器启动地图均为僵尸模式白盒测试关卡。默认 GameMode 由项目配置指定。 | [DefaultEngine.ini](../Config/DefaultEngine.ini) · [L_ZombieTest_Whitebox](../Content/Maps/ZombieTest/L_ZombieTest_Whitebox.umap) · [BP_FPSGameMode](../Content/BP_FPSGameMode.uasset) |
| 角色与输入 | `AMyCharacter` 注册输入映射、生成初始武器并挂到手臂上；每帧更新相机和手臂朝向、角色状态、移动速度及 FOV。 | `BeginPlay()`、`SetupPlayerInputComponent()`、`Tick()`，[MyCharacter.cpp](../Source/Testing_Cpp_FPS_Demo/Private/MyCharacter.cpp) · [BP_MyCharacter](../Content/Player/BP_MyCharacter.uasset) · [输入配置](../Config/DefaultInput.ini) |
| 开火分派 | 角色用 `CurrentWeapon` 保存生成的武器。开火按下、松开或取消都通过 `CurrentFireTarget` 调用同一个 C++ `IFireInterface`。 | `SpawnWeapon()`、`StartFire()`、`StopFire()`，[MyCharacter.cpp](../Source/Testing_Cpp_FPS_Demo/Private/MyCharacter.cpp) · [FireInterface.h](../Source/Testing_Cpp_FPS_Demo/Public/FireInterface.h) |
| 武器与表现 | `AWeaponBase` 管理连发定时器，首发立即执行。`FireOneShot()` 派发蒙太奇、音效、枪口特效和弹壳的蓝图事件，并把每发后坐力交给武器持有者。 | `StartWeaponFire()`、`StopWeaponFire()`、`FireOneShot()`，[AWeaponBase.cpp](../Source/Testing_Cpp_FPS_Demo/Private/AWeaponBase.cpp) · [蓝图事件声明](../Source/Testing_Cpp_FPS_Demo/Public/AWeaponBase.h) · [BP_WeaponBase](../Content/Weapon/WeaponBase/BP_WeaponBase.uasset) |
| 后坐力回正 | 角色保存视角偏移和开火基准，停火后在角色 `Tick()` 中结算并平滑回正俯仰。 | `ApplyRecoil()`、`SettleRecoilRecovery()`、`UpdateRecoilRecovery()`，[MyCharacter.cpp](../Source/Testing_Cpp_FPS_Demo/Private/MyCharacter.cpp) |

以后实现武器或开火目标切换时，先停掉旧 `CurrentFireTarget` 再更新引用，防止旧对象的连发定时器继续运行。

## 射线命中与表现

- `AMyCharacter::SpawnWeapon()` 将角色设为武器的 `Owner`。`GetShotView()` 统一提供第一人称相机的世界位置和射线方向。有控制器时，方向由控制器朝向与后坐力偏移合成，并应用可用的相机俯仰限制。无控制器时使用相机的前向向量。 [MyCharacter.cpp](../Source/Testing_Cpp_FPS_Demo/Private/MyCharacter.cpp) · [MyCharacter.h](../Source/Testing_Cpp_FPS_Demo/Public/MyCharacter.h)
- 首发和连发经同一个 `AWeaponBase::FireOneShot()`。当前顺序为播放开火表现、生成弹壳、施加本发后坐力、执行 `FireTracing()`、调用 `PlayImpactEffects(HitResult)`。`FireTracing()` 用相机视线对 `ECC_Visibility` 做单条射线检测，开启 `bReturnPhysicalMaterial`，将结果写入蓝图可读的 `HitResult`。 [AWeaponBase.cpp](../Source/Testing_Cpp_FPS_Demo/Private/AWeaponBase.cpp) · [AWeaponBase.h](../Source/Testing_Cpp_FPS_Demo/Public/AWeaponBase.h)
- `PlayImpactEffects(const FHitResult& Hit)` 是由蓝图实现的事件。`BP_WeaponBase` 先检查 `Blocking Hit`，再按 `Phys Mat` 对应的 `EPhysicalSurface` 选择 Niagara、命中音效和贴花。当前蓝图从 `Break Hit Result` 读取 `Location` 和 `Normal`，用于生成位置和贴花朝向。`BP_VIRTUS` 继承此事件实现。表面类型在项目配置的 `PhysicsSettings` 中定义。 [BP_WeaponBase](../Content/Weapon/WeaponBase/BP_WeaponBase.uasset) · [BP_VIRTUS](../Content/Weapon/VIRTUS/BP_VIRTUS.uasset) · [DefaultEngine.ini](../Config/DefaultEngine.ini)
- 默认分支使用混凝土贴花实例。贴花材质的父材质需使用 `Deferred Decal` 域，目标组件需允许 `Receives Decals`。排查已生成但不可见的贴花时，检查投射位置、法线方向、组件缩放和 `Fade Screen Size`。 [BP_BulletDecal](../Content/Decals/BP_BulletDecal.uasset) · [MI_VFX_BulletDecal_Concrete](../Content/Decals/Materials/MI_VFX_BulletDecal_Concrete.uasset)

## 模块文档

- [后坐力回正](modules/recoil-recovery.md)说明状态切换、停火结算、回正边界和验收用例。

## 验证入口

Windows 下可在仓库根目录使用 UE 安装目录中的 `Build.bat` 构建 Development Editor。将 `$UEInstallDir` 设为本机的 UE 5.8 安装目录。

```powershell
$ProjectFile = (Resolve-Path 'Testing_Cpp_FPS_Demo.uproject').Path
& "$UEInstallDir/Engine/Build/BatchFiles/Build.bat" Development Win64 "-Project=$ProjectFile" -TargetType=Editor
```

构建输出用于定位 UHT、编译和链接错误。验证 C++ 改动能在重启后生效时，先关闭编辑器并构建常规项目 DLL，再重新打开编辑器运行 Play In Editor（PIE）。Live Coding 补丁只作为当前编辑器会话的验证依据。
