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

## 模块文档

- [后坐力回正](modules/recoil-recovery.md)说明状态切换、停火结算、回正边界和验收用例。

## 验证入口

Windows 下可在仓库根目录使用 UE 安装目录中的 `Build.bat` 构建 Development Editor。将 `$UEInstallDir` 设为本机的 UE 5.8 安装目录。

```powershell
$ProjectFile = (Resolve-Path 'Testing_Cpp_FPS_Demo.uproject').Path
& "$UEInstallDir/Engine/Build/BatchFiles/Build.bat" Development Win64 "-Project=$ProjectFile" -TargetType=Editor
```

构建输出用于定位 UHT、编译和链接错误。在 UE 编辑器内运行 Play In Editor（PIE），核对蓝图配置和实际输入行为。
