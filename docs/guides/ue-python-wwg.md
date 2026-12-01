# UE Python 与 WWG 接入经验

本文记录 `2026-11-30` 僵尸受击阶段的接口排错和接入约定，核对环境为 UE `5.8.2`。引擎或插件升级后先用最小探针确认接口。稳定职责见 [僵尸受击与死亡](../architecture.md#僵尸受击与死亡)，本轮验证范围见 [交接](../handoff.md#已验证与排查结论)。

## 先确认接口，再选择验证范围

1. 按 [验证策略](../../AGENTS.md#验证策略) 判断改动风险和所需环境。需要编辑器时连接当前项目已有会话，确认当前地图、PIE 状态与资产路径，通过 UE5 MCP 批量查询所需资产、属性和节点。
2. 对首次使用或不确定的 Python 接口，集中检查 `hasattr()`、目标方法的 `__doc__`、必要的 `dir()` 结果，以及当前引擎对应的 C++ 声明。C++ 或蓝图里有接口时，继续核实 Python 是否导出、返回类型及参数顺序。
3. 在选定环境执行最小探针，确认所需的返回值、属性或引脚。编辑器内的数据查询和资产检查可直接完成，真实运行时命中需要游戏世界。只输出任务需要的信息，避免枚举所有节点后逐项打印。
4. 接口确认通过后执行受影响的检查或最小功能用例。资产修改后检查编译、引用与保存结果，运行时表现按需做白盒 PIE 冒烟，高风险玩法和跨系统集成按明确验收路径运行 PIE。脚本接口异常先局部修复和复测。
5. 日志同时记录用例名称、输入条件、关键状态和通过标记。用例在断言前退出时即为失败，编辑器正常退出或进程返回成功码仍需核对日志中的断言与通过标记。

## 本轮 UE Python 接口问题

| 问题或错误假设 | 本轮确认的用法 |
| --- | --- |
| `hit.get_editor_property("bone_name")` 报属性不存在，`unreal.GameplayStatics.break_hit_result` 也未导出 | 使用 `hit.to_tuple()`。下表记录当前版本的返回顺序。 |
| 将元组索引 `12` 当成被射中的骨名，得到 `None` | 命中目标骨名是索引 `11`，索引 `12` 对应参与碰撞的自身骨名。蓝图 `BreakHitResult` 的对应输出是 `HitBoneName`。 |
| 对 `Vector` 调用 `.normalized()` 报不存在 | 本轮用 `direction / direction.length()`，调用前确认向量非零。 |
| 直接使用 `world.get_time_seconds()` | 本轮脚本使用 `unreal.GameplayStatics.get_time_seconds(world)`。 |
| 向 `line_trace_single()` 的结果按布尔值或额外结果包装解包 | 当前 Python 签名返回 `HitResult` 或 `None`，先判断空值再读取结果。 |
| 对运行时枪械实例修改 `PitchRecoil` 被拒绝 | 该属性为 `EditDefaultsOnly`。本轮固定准星用例在 PIE 前临时修改蓝图 CDO，随后生成测试实例。复用会话时保存原值并在清理时恢复，测试配置只在内存中生效。 |
| 用 C++ 的延迟生成函数名直接调用 Python | 本轮探针确认 `GameplayStatics.begin_deferred_actor_spawn_from_class` 未导出，`World` 也未发现生成接口。补生用例通过测试控制台 `EnableCheats`、`Summon` 完成。后续先查询当前可用的生成工具。 |
| 直接读取 `EdGraph.nodes` | 属性受保护。本轮通过 `BlueprintGraphEditor` 查询节点与引脚，见下方入口。 |
| 用显示名称 `Boolean` 请求基础引脚类型 | `BlueprintEditorLibrary.get_basic_type_by_name("bool")` 使用内部类型名，错误名称会警告并回退到 `int`。 |
| 蓝图组件模板与 PIE 实例混用 | 先确认操作对象。`SubobjectDataBlueprintFunctionLibrary.get_object()` 在本轮给出弃用提示，后续按上下文核对 `get_associated_object()` 或 `get_object_for_blueprint()`。 |

### HitResult 返回顺序

本轮已运行的脚本使用以下零基索引。索引顺序对应当前引擎 `GameplayStatics.cpp` 中 `BreakHitResult()` 的输出顺序。接口变化时先打印一次真实结果并核对长度和字段意义。

| 索引 | 意义 |
| --- | --- |
| `0` | Blocking Hit |
| `9` | 命中 Actor |
| `10` | 命中组件 |
| `11` | 命中目标骨名，C++ `Hit.BoneName`，蓝图 `HitBoneName` |
| `12` | 自身骨名，C++ `Hit.MyBoneName`，蓝图 `BoneName` |
| `16`、`17` | 射线起点、终点 |

```python
values = hit.to_tuple()
hit_actor = values[9]
hit_bone = str(values[11])
```

### 蓝图接线入口

- `unreal.BlueprintGraphEditor.get_graph_editor_by_name(blueprint, "EventGraph")` 获取图编辑器，`list_all_nodes()` 查询节点。
- `list_available_nodes(context_pins)` 查询可创建节点。用目标类型的上下文引脚缩小范围，必要时提供声明类以消除同名节点歧义。
- `add_call_function_node()` 可通过已确认的函数路径创建调用节点，`add_get_member_variable_node()` 获取变量节点。
- 用 `node.list_all_pins()` 检查实际引脚名和方向，再用 `try_create_connection()` 接线并检查返回值。蓝图显示名称与内部名称可能不同。
- 完成后编译蓝图，检查 `list_nodes_with_errors()`，再保存指定资产。当前引擎的 `BlueprintEditorLibrary` 源码与 `EditorToolset/Content/Python/editor_toolset/toolsets/blueprint.py` 可用于核对实现。

## 复用编辑器会话

- 将需要编辑器的接口探针、资产查询和必要的 PIE 用例安排在同一项目会话中。每个用例结束 PIE 后等待游戏世界退出，再启动下一用例，重新获取运行时 Actor 和组件引用。纯数据和工具逻辑优先通过编译、静态检查或独立测试验证。
- 每个用例清理注册的 tick 回调、开火输入、计时状态和临时 CDO 配置。结束 PIE 后保留编辑器，方便继续探针或下一用例。
- 本机保留的 `Saved/ZombieDamagePIE.py` 仍是一次进程一个用例的入口，`finish()` 会结束 PIE 并调用 `quit_editor()`。复用会话前先调整这段退出逻辑和清理流程，再组织多用例执行。
- 需要加载新编译的常规 C++ DLL 时，按架构文档关闭编辑器、构建并重开。核验从磁盘加载的保存结果时可安排一次独立读取。将这些重启与纯脚本排错区分记录。
- 出错后先定位第一条 Python 异常或蓝图运行时错误。接口调用失败时回到探针，业务断言失败时检查输入、命中和状态，重复启动完整流程之前先确认失败原因已修复。

## WWG 右臂接入的早期验证

本节记录单侧右臂时验证到的接口和约束。现行头部、四肢及断腿爬行的接线见 [僵尸受击与死亡](../architecture.md#僵尸受击与死亡)，实际结果见 [交接](../handoff.md#已验证与排查结论)。

### 网格和数据

- `BP_ZombieEnemy` 的主网格为 `Sk_Body`，头部与四肢组件通过 `SetLeaderPoseComponent` 共享主网格姿势。主网格使用 `PA_Zombie`，提供射线命中和断肢物理模拟。
- `AC_dismemberment.Fn_OwnerDamaged` 接收 `Damage`、完整 `Hit` 和 `DismemberableComponents`。它按命中骨名匹配部位，再按组件标签找到需要替换的网格。右臂标签需覆盖对应骨名，本轮实际命中 `lowerarm_r`。
- 右臂试接入时传入数组 `[CharacterMesh0, RArm]`。WWG 在函数内部直接使用数组索引 `0` 执行约束断开、局部物理模拟和冲量，主网格必须放首位。
- 最初只传 `[RArm]` 时，网格已经切换成 `Sk_RArmDamage`，但该从属组件禁用碰撞，局部物理操作触发 `Invalid Bodies` 警告。修正数组首项为主网格后，警告消失，`mesh.is_simulating_physics(hit_bone)` 通过。
- WWG 的身体部位状态取自组件 `DismembermentStruct`，右臂配置沿用示例对应记录。后续扩展其它部位时重新核对记录、标签、替换资产和物理约束。

### 验证与职责

- 整体生命由 C++ `TakeDamage()` 结算，右臂局部状态和表现由蓝图与 WWG 组件处理。`OnZombieHit` 中先按右臂骨名筛选，再调用组件。肢解成功后通过 `RightArmDismembered` 防止同一实例重复触发。
- 验证至少覆盖整体扣血、`Sk_RArm → Sk_RArmDamage`、命中骨物理模拟、重复命中时部件状态保持，以及出现过的物理警告是否消失。单凭网格名称切换不足以确认断肢物理完成。
- 实枪验证前先稳定相机和朝向，再确认实际枪械射线命中的 Actor、骨名及消耗弹数。独立骨骼射线加 `ApplyPointDamage` 可检查接收端逻辑，实枪用例再覆盖输入与武器派发链路。
- 本轮 `armfire` 用例临时关闭后坐力以固定准星，日志已记录此条件。`-NullRHI` 覆盖命中和运行时骨骼、物理状态，渲染观感仍需带画面验收。

## 本机复查线索

以下脚本和日志位于 Git 忽略的 `Saved/`，接续时先确认本机文件存在。

| 入口 | 内容 |
| --- | --- |
| `Saved/ZombieDamagePIE.py` | 本轮可运行用例，含元组读取、射线、输入、死亡和右臂检查 |
| `Saved/Logs/ZombieHitAuthoringProbe.log`、`ZombieArmProbe.log` | API 探针、组件标签和接口签名 |
| `Saved/Logs/ZombieArmPhysicsAuthor.log` | 修正组件数组的保存记录 |
| `Saved/Logs/ZombieDamageArmFirePIE.log`、`ZombieDamageArmPIE.log` | 网格切换、命中骨物理模拟与重复命中结果 |
| `Saved/Logs/ZombieDamageCorePIE-backup-*.log`、`ZombieDamageArmPIE-backup-*.log` | 接口错误与早期物理警告，文件名区分各次运行 |
