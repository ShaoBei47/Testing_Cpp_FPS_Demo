# Testing_Cpp_FPS_Demo

一个小型 UE5 C++ 第一人称射击 demo，用来验证角色状态、输入与相机表现。

## Language

**Aim（瞄准）**：
玩家主动进入的持续状态，与 Idle / Walk / Run 并列；进入后移动速度降低、相机视场角收窄。
_Avoid_: 开镜、ADS（ADS 指抬枪对齐瞄准具，是另一个概念）

**Default FOV**：
非瞄准状态下相机使用的视场角。
_Avoid_: 常态 FOV、Base FOV

**Aim FOV**：
瞄准状态下相机使用的视场角。
_Avoid_: 开镜 FOV、Zoom FOV

**开火基准俯仰**：
同一轮开火与回正中，各次开火在第一发后坐力作用前的视角俯仰角里，最低的那个。
_Avoid_: 准星屏幕位置、鼠标位置
