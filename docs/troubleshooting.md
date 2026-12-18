# 踩坑记录（视觉考核）

> RoboMaster 算法组视觉考核 · 阶段 0/1（环境部署 + 最小收发）
> 平台：bevy_robomaster_simulator（Daedalus）+ ROS2 Jazzy

---

## ⭐ 我的踩坑经验（人话版，先看这里）

1. 打开「灰屏」不是 bug：此刻是第一人称视角、枪管朝向天空，详情见配套文档 3.3。按 `F3` 切视角，再按 `F5` 让 `auto-aim=OFF`，按「下」方向键即可把第一人称视角往下压、看到场地。

2. 引入头文件报错：先检查 `package.xml` 和 `CMakeLists.txt` 两个文件；还是有问题就是 `includePath` 的问题，建议直接让 AI 帮你配置（因为你自己也未必知道文件路径）。

3. 要注意刷新环境。

4. 云台会「疯狂乱转」——暂且怀疑是仿真器 PID 的问题，感觉像超调。

---

按「现象 → 根因 → 解决」记录，随阶段推进持续补充。

---

## 1. 窗口「灰屏」——其实是相机朝上拍天空（不是 bug）

- **现象**：启动后窗口变灰，看起来像卡死/渲染坏了。
- **根因**：第一人称相机初始枪管上仰 25°，拍到的「天空」是空的（RMUL 地图无天空盒），
  一片纯灰 `#2b2c2f` 是正常初始画面（官方 user-guide 3.3 明确「属正常，不是 bug」）。
- **解决**：把云台往下压即可看到场地：
  - 程序发 `/rm_gimbal/cmd`，`pitch_diff` 用**负值**（正=抬头），`distance` 用**正数**；
  - 或按 `F5` 关自瞄后用方向键 `↓` 手动压云台；
  - 或按 `F3` 切第三人称/自由视角看全局。

## 2. `distance = -1.0` 会让云台停在原地（关键坑）

- **现象**：发 `pitch_diff=-40, distance=-1.0`，云台不动，图像还是灰。
- **根因**：`GimbalCmd` 里 `distance = -1.0` 是「放弃目标 / 释放跟踪」，云台停在原地，
  **不应用** yaw_diff / pitch_diff。
- **解决**：要转动云台，`distance` 必须发**正数**（如 3.0）。

## 3. 按键没反应——窗口没拿到键盘焦点

- **现象**：从终端 `./run.sh` 启动后，按 WASD / F3 都没反应。
- **根因**：键盘输入还在终端里，游戏窗口没焦点。
- **解决**：用鼠标点一下游戏窗口再按键。

## 4. Fn 键 + F3 的坑

- **现象**：按 `Fn+F3` 没反应。
- **根因**：看笔记本 FnLock 状态——F1~F12 默认是媒体键时 `Fn+F3` 才是真 F3；
  开了 FnLock 后 `F3` 直接就是 F3，`Fn+F3` 反而变成媒体键。
- **解决**：先确认 `WASD` 能移动车（不涉及 Fn）；F3 单独按 / `Fn+F3` 二选一试。

## 5. 诊断技巧：抓仿真器画面

- 截窗口：`xwininfo -root -tree` 找窗口 ID，`xwd -id <id> -silent -out a.xwd` 截图。
- 本机 Pillow **无 XWD 插件**，需手写 parser（读 header + 跳过 colormap）转 PNG。
- 更直接：用 Python 订阅 `/image_raw` 存一帧 PNG，直接看采集渲染是否正常（推荐）。

## 6. 环境注意

- `/image_raw` 一帧约 4.7MB，**不要** `ros2 topic echo /image_raw`（刷爆终端）。
- 看图像用 `rqt_image_view`（需 `sudo apt install ros-jazzy-rqt-image-view`）。
- 跨机/WiFi 订阅若卡，config.toml 设 `publish_compressed = true` 并重启。

---

## 阶段 1（最小收发）踩坑

### 7. 源码 include 了头文件，但编译报「No such file or directory」

- **现象**：`#include "tf2_geometry_msgs/..."`、`#include "rm_interfaces/msg/gimbal_cmd.hpp"` 等报找不到。
- **根因**：ROS2 C++ 每用一个包要**三处声明**：源码 `#include`、`package.xml` 的 `<depend>`、`CMakeLists.txt` 的 `find_package` + `ament_target_dependencies`。漏了后两处，编译器不知道头文件在哪。
- **解决**：三处都加上。

### 8. `ament_target_dependencies() ... was not found before`

- **根因**：`ament_target_dependencies` 里写的每个包名，前面**必须**有对应的 `find_package(包名 REQUIRED)`，一一配对。
- **解决**：补齐 `find_package`。

### 9. `rm_interfaces` 找不到 / 类型不认识

- **根因**：`rm_interfaces` 是仿真器 `install/` 里的消息包，**不是 apt 装的**。
- **解决**：编译和运行前都要先 `source <仿真器目录>/install/setup.bash`。

### 10. VSCode 红色波浪线「找不到头文件」（编译却成功）

- **根因**：IntelliSense 的 `c_cpp_properties.json` `includePath` 缺路径；手写路径永远追不上新增的包。
- **解决（根治）**：`colcon build --cmake-args -DCMAKE_EXPORT_COMPILE_COMMANDS=ON` 生成 `compile_commands.json`，在 `c_cpp_properties.json` 加 `"compileCommands"` 指向它。

### 11. 实测 FPS 只有 30 几，误以为程序慢

- **根因**：仿真器实际发布 ~38Hz（`/camera_info` 与图像同拍，小消息测得准）。`/image_raw` 用 `ros2 topic hz` 直测会因 4.7MB 大消息反序列化慢而失真（显示 ~27）。
- **解决**：用 `/camera_info` 同拍频率作为发布频率的准确判据；程序 FPS 贴近它就是正常，别拿 60 当基准。

### 12. 四元数转欧拉角 + `euler_pitch` 反号

- **解决**：`tf2::fromMsg` + `tf2::Matrix3x3(q).getRPY(roll, pitch, yaw)`（返回弧度）。
- **关键**：`euler_pitch` 与物理仰角**反号**，仰角 = −euler_pitch。开机 `euler_pitch≈-25°`，即枪管上仰 25°。

### 13. 单次大阶跃 → 云台疯狂乱转

- **现象**：发一次 `yaw_diff=30`，云台来回乱转停不下来。
- **根因**：云台 PID 默认 `kp=50`，对单次 30° 大步长严重过冲、来回震荡（yaw 无机械限位）。
- **解决**：拆小增量（如每 100ms 发 5°×6 次）；彻底平滑靠阶段3 的闭环（高频发「目标−当前」小差值）。

### 14. 两个 timer 共用一个成员变量 → 句柄覆盖

- **现象**：释放指令发不出去，云台重复转。
- **根因**：`timer_ = create_wall_timer(...)` 写了两次，第二个覆盖第一个；第一个的 `timer_->cancel()` 实际取消的是第二个。
- **解决**：每个 timer 一个独立成员变量。

### 15. 声明了 timer 但没赋值就 `->cancel()` → 段错误

- **现象**：节点运行后崩溃（segfault）。
- **根因**：`TimerBase::SharedPtr timer2;` 声明但从未赋值（空指针），`timer2->cancel()` 解引用空指针。
- **解决**：`cancel()` 指向真正创建的 timer，删掉多余声明。
