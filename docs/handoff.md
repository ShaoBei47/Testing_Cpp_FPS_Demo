# 开发交接

更新时间 `2026-11-23`。当前阶段为第一人称开火，已实现视角回正，射线检测处于声明阶段。角色、武器的 C++ 和相关蓝图已有本地未提交改动。

## 进度与决策

- 后坐力回正已使用 `ERecoilState` 管理四个阶段，保留视角偏移。仅记录第一发基准的简化方案已讨论，当前实现继续按可见后坐力结算，以保留玩家主动抬高的角度。细节见[后坐力回正](modules/recoil-recovery.md)。
- 开火和停火已统一用 `CurrentFireTarget`。日后实现目标切换时，按[架构中的开火分派约定](architecture.md#职责与入口)处理旧目标。
- `FireTracing()` 已声明，实现和调用待补充。 [AWeaponBase.h](../Source/Testing_Cpp_FPS_Demo/Public/AWeaponBase.h)

## 已验证

以下是 `2026-11-20` 的本机记录，日志在 Git 忽略的 `Saved/Logs/`。

| 验证范围 | 结果 | 日志 |
| --- | --- | --- |
| 四状态枚举版，Win64 Development Editor | 编译和链接成功 | `recoil_state_enum_build.log` |
| 枚举重构前的运行验证 | 无压枪、部分压枪、压到基准及以下、主动抬高、回正中再次开火、俯仰上限等各用例通过 | `recoil_pitch_limit_smoke.log` 中各用例记录 |
| 枚举重构前的松手同帧输入 | 单独复测通过 | `recoil_release_input_smoke.log` |

## 待完成

- [ ] 确认 `FireTracing()` 的接入方式，完成实现和验证。
- [ ] 在当前工作树重新编译并做 PIE 回归，优先验证松手同帧压枪、回正中再次开火和停火后水平朝向保持。上述构建早于当前 `MyCharacter.cpp` 和 `AWeaponBase.h` 的最新写入。
