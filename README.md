# robo2-vision — RoboMaster 视觉考核（仿真）

RoboMaster 算法组考核的**视觉方向**部分。平台：`bevy_robomaster_simulator`（Daedalus，Bevy+Rust 仿真器），全程仿真、纯软件闭环，通过 ROS2 话题与自瞄程序交互。

## 环境

- Ubuntu 24.04.5 LTS + ROS 2 Jazzy（`ros-jazzy-desktop` 已装）
- 仿真器预编译包：`daedalus-v0.1.0-ubuntu24.04-jazzy-x86_64`（GitHub Releases v0.1.0，作者 Actor&Thinker）
- 硬件：Intel RPL-P 核显 + Vulkan（Mesa 25.2.8）
- 编译工具：`colcon`、`ros-jazzy-cv-bridge`、`ros-jazzy-tf2-geometry-msgs`、`libopencv-dev`

## 启动仿真器

```sh
cd ~/robomaster/daedalus-v0.1.0-ubuntu24.04-jazzy-x86_64
./run.sh
```

## 配置（config.toml 只改这两处，其余保持默认）

- `[scene] spawn_opponents = true`（否则没有蓝方靶车）
- `[livox_ros] enabled = false`（点云与视觉考核无关，省算力）

## 阶段进度

| 阶段 | 内容 | 状态 |
|------|------|------|
| 0 | 跑通仿真器 + 确认图像/内参/姿态数据流 + git | ✅ `visual-stage0` |
| 1 | 最小收发（读图/内参/FPS、读云台 yaw/pitch、控云台+释放） | ✅ `visual-stage1` |
| 2 | 装甲板检测 + 相机坐标系定位（4 工况） | 待做 |
| 3 | 自瞄闭环 + 弹道补偿 + 开火门控 + 防抖/丢锁 | 待做 |
| 4 | 动态靶（选做） | 待做 |

## 阶段 1 复现（最小收发验证）

源码在 `src/cpp03_vision/`，一个 rclcpp 节点 `stage1_comm`，同时做三件事：订阅图像/内参/云台角、发布云台指令。

### 编译

```sh
# rm_interfaces 来自仿真器，编译前必须先 source 仿真器环境
source /opt/ros/jazzy/setup.bash
source ~/robomaster/daedalus-v0.1.0-ubuntu24.04-jazzy-x86_64/install/setup.bash

cd ~/robo2_vision_ws
colcon build --symlink-install --packages-select cpp03_vision
```

（可选）为 VSCode 智能提示生成编译数据库，消除「找不到头文件」红线：

```sh
colcon build --symlink-install --packages-select cpp03_vision --cmake-args -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
```

### 运行

```sh
# 终端1：启动仿真器（见上）

# 终端2：三个 source 缺一不可
source /opt/ros/jazzy/setup.bash
source ~/robomaster/daedalus-v0.1.0-ubuntu24.04-jazzy-x86_64/install/setup.bash
source ~/robo2_vision_ws/install/setup.bash
ros2 run cpp03_vision stage1_comm
```

### 预期行为

1. 弹出 `image_raw` 窗口显示第一人称画面（初始朝天，一片灰属正常，非 bug）；
2. 终端打印**一次**相机内参（`fx≈1303.7 fy≈1303.7 cx=720 cy=540`），每 2 秒一行实测 FPS（约 35，受仿真器发布速率限制，非程序瓶颈）；
3. 终端每秒打印云台 `yaw / euler_pitch / 仰角`（开机 `euler_pitch≈-25°`、仰角=`-euler_pitch≈25°`）；
4. 启动 2 秒后云台分 6 步（每 100ms 转 5°）平滑左转 30°，随后发 `distance=-1.0` 释放并停住。

## 关键接口速查

| 项 | 话题 | 说明 |
|----|------|------|
| 图像 | `/image_raw` | rgb8，1440×1080，~40Hz |
| 内参 | `/camera_info` | `k[0]=fx≈1303.7`，无畸变；**从话题读，勿硬编码** |
| 云台读 | `/gimbal_pose` | 读 yaw/pitch（回读仰角 = −euler_pitch） |
| 云台控 | `/rm_gimbal/cmd` | `GimbalCmd`，增量语义（yaw_diff 正=左，pitch_diff 正=抬头，distance=-1 释放） |
| 坐标 | `/tf` | `odom→base_link→gimbal_link→camera_link→camera_optical_frame` |

踩坑见 [docs/troubleshooting.md](docs/troubleshooting.md)。
