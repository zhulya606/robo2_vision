# 踩坑记录（视觉考核）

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
