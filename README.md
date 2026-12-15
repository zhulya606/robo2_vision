# robo2-vision — RoboMaster 视觉考核（仿真）

RoboMaster 算法组考核的**视觉方向**部分。平台：`bevy_robomaster_simulator`（Daedalus，Bevy+Rust 仿真器），全程仿真、纯软件闭环，通过 ROS2 话题与自瞄程序交互。

## 环境

- Ubuntu 24.04.5 LTS + ROS 2 Jazzy（`ros-jazzy-desktop` 已装）
- 仿真器预编译包：`daedalus-v0.1.0-ubuntu24.04-jazzy-x86_64`（GitHub Releases v0.1.0，作者 Actor&Thinker）
- 硬件：Intel RPL-P 核显 + Vulkan（Mesa 25.2.8）

## 启动

```sh
# 终端1：启动仿真器
cd ~/robomaster/daedalus-v0.1.0-ubuntu24.04-jazzy-x86_64
./run.sh

# 终端2：让自写程序认识 rm_interfaces（每个新终端都要执行）
source /opt/ros/jazzy/setup.bash
source ~/robomaster/daedalus-v0.1.0-ubuntu24.04-jazzy-x86_64/install/setup.bash
```

## 配置（config.toml 只改这两处，其余保持默认）

- `[scene] spawn_opponents = true`（否则没有蓝方靶车）
- `[livox_ros] enabled = false`（点云与视觉考核无关，省算力）

## 阶段进度

| 阶段 | 内容 | 状态 |
|------|------|------|
| 0 | 跑通仿真器 + 确认图像/内参/姿态数据流 + git | ✅ `visual-stage0` |
| 1 | 最小收发（读图/内参/FPS、读云台 yaw/pitch、控云台） | 待做 |
| 2 | 装甲板检测 + 相机坐标系定位（4 工况） | 待做 |
| 3 | 自瞄闭环 + 弹道补偿 + 开火门控 + 防抖/丢锁 | 待做 |
| 4 | 动态靶（选做） | 待做 |

## 关键接口速查

| 项 | 话题 | 说明 |
|----|------|------|
| 图像 | `/image_raw` | rgb8，1440×1080，~40Hz |
| 内参 | `/camera_info` | `k[0]=fx≈1303.7`，无畸变；**从话题读，勿硬编码** |
| 云台读 | `/gimbal_pose` | 读 yaw/pitch（回读仰角 = −euler_pitch） |
| 云台控 | `/rm_gimbal/cmd` | `GimbalCmd`，增量语义（详见踩坑） |
| 坐标 | `/tf` | `odom→base_link→gimbal_link→camera_link→camera_optical_frame` |

踩坑见 [docs/troubleshooting.md](docs/troubleshooting.md)。
