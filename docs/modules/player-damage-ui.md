# 玩家泛血 UI

更新时间 `2026-12-09`。泛血表现迁至纯蓝图，原生 `UBloodUI` 类、`BloodUI.h/.cpp` 及原生计时器已删除；用户已完成蓝图接线。完整节点步骤见 [玩家受击表现：蓝图迁移步骤](player-hit-feedback-blueprints.md#一恢复纯蓝图泛血控件)。

- C++ `TakeDamage()` 完成实际扣血后触发 `OnPlayerHit(ActualDamage)`，玩家蓝图仅为本地角色响应，通知 `UI_BloodUI.ShowBlood`。
- `UI_BloodUI` 继承引擎 `UserWidget`，使用原有 `Blood` Image 和 `BloodFade` 动画。旧原生父类通过 ClassRedirect 映射至 UserWidget，保证资产可打开；旧继承事件和属性 Getter 由用户替换为控件自身的自定义事件与实际动画引用。
- 显示、停止旧淡出、`Blood.RenderOpacity=0.4`、单次恢复计时器均在控件蓝图实现。每次受击先清除旧句柄再计时，从最后一次受击开始等待。非正等待时间直接调用淡出，Destruct 清理计时器及动画。
- `BP_MyCharacter` 通过 `ShowBlood` 输入传入角色的 `HealDelay`，作为泛血等待时间。
- 角色 C++ BeginPlay 使用通用 `UUserWidget` 为本地玩家创建一次 UI，EndPlay 移除；蓝图在 OnPlayerHit 中读取继承的 `BloodUI`，Cast 到 UI_BloodUI 后调用 ShowBlood。泛血响应与抖动响应分别执行，抖动被门禁忽略时泛血仍刷新。

旧版 C++ 构建与验证属于迁移前版本，不能代表新蓝图已接好。C++ 清理和兼容加载验证已完成；用户已确认泛血正常。有渲染 PIE 另核对单次有效扣血后 `Blood=0.4`；等待和淡出的完整时序未在本轮单独测量。实际验证范围见 [交接](../handoff.md)。
