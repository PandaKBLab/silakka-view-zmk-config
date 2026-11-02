# Silakka View ZMK 配置

基于 Silakka54 配列的 54 键无线分体键盘。左右 nice!nano v2，左右各一块 Color View，左右各 27 颗 SK6812MINI-E；左五向开关，右带按压 EC11。配置以实际 PCB 网络为准。

## 默认操作

右手是中央端，USB 接右手；左手作为蓝牙从端。左右电源开关均为向上开启。

- 基础层 QWERTY，独立 Ctrl/Shift/Alt/GUI，不对字母设置长按修饰键。
- 左拇指从外向内：GUI、Alt、空格；右拇指从内向外：Enter、Fn、Ctrl。
- 五向开关：上/下/左/右/Enter；旋钮顺时针音量增大，逆时针减小，按下静音。
- Fn + G 切换游戏层；游戏层 Fn 位置直接返回基础层，避免卡在高优先级层。
- 字符符号按 US QWERTY 主机布局设计；中文输入法由主机切换。

| 层 | 进入方法 | 主要用途 | 旋钮 |
|---|---|---|---|
| 0 QWERTY | 默认 | 输入、数字行、独立修饰键 | 音量 |
| 1 Function | 按住 Fn | F1–F12、Delete、剪切复制粘贴、截图 | 翻页 |
| 2 Symbols | 按住 Fn + Q | 成对括号、编程符号、常用标点 | 左右光标 |
| 3 Navigation | 按住 Fn + W | IJKL 方向区、词跳转、行首尾、文档首尾、撤销重做 | 翻页 |
| 4 Numpad | 按住 Fn + E | 右手数字小键盘、运算符、Enter，右侧 Enter 拇指变为 0 | 左右光标 |
| 5 Media and RGB | 按住 Fn + R | 音量、播放、切歌、屏幕亮度；左 A–G 位置控制 RGB | 音量 |
| 6 Bluetooth and setup | 按住 Fn + T | 1–5 选蓝牙设备；6 USB、7 BLE；Q 解锁 Studio；Backspace 清除当前设备配对；最右上第二行进入引导程序、第三行重启 | 音量 |
| 7 Gaming | Fn + G 切换 | WASD 原位、左拇指 Ctrl、禁止误触 GUI，Fn 直接退出 | 音量 |

媒体层左手 Ctrl/A/S/D/F/G 位置依次为 RGB 开关、亮度减、亮度加、下一灯效、色相减、色相加。
核心版对应六个按键为空操作。8 层均有实际用途，可在 Studio 中进一步修改。

## GitHub Actions 编译与刷写

打开 [Actions](https://github.com/PandaKBLab/silakka-view-zmk-config/actions)，运行 **Build Silakka View**，下载 `silakka-view-firmware`。整个编译在 GitHub 执行。

- 正常使用：`silakka-view-left-full.uf2` 和 `silakka-view-right-full.uf2`，包含双侧 LCD、RGB。
- 核心排障：`left-core` / `right-core`，仅键盘、五向与旋钮。
- `settings-reset` 仅在需要清除配对/Studio 保存配置时使用；清除后重新刷正常版本，左右重新配对。

双击对应主控 Reset 进入 UF2 磁盘，刷对应侧文件。首次配对先开两侧，再从主机连接 **Silakka View**。蓝牙配对已占用时，Fn+T 进入设置后按 Backspace 清除当前设备配对。

## ZMK Studio

右手 core/full 均支持 USB 和 BLE Studio。USB 连接右手，打开 [ZMK Studio](https://zmk.studio)，按住 Fn+T 后按 Q 解锁，再连接和保存配置。显示完整 54 键、五向 5 个触点和旋钮按压，共 60 个位置；旋转是独立 sensor binding。

已有 Studio 保存配置优先于编译时默认键位。需要恢复新默认键位时，先在 Studio 恢复，或使用 settings-reset 后重新刷写。

## 硬件与电源

详细 GPIO、矩阵和触点表见 [硬件对应表](docs/hardware.md)。只用主控两侧焊盘，不使用已删除的背面焊盘；左右板不通过有线连接。

Color View 使用本仓库的 DH06 RGB3 128×128 SPI 驱动，双侧显示 ZMK 内置状态页；左侧显示从端本机状态，不声明远端层状态同步。保持周期性 VCOM 翻转，关闭深睡，待机保留屏幕。屏幕方向默认 0°，实物倒置时可将 sv_colorview.overlay 的 mount-rotation 改为 180。

RGB 以 3.3 V 直接供电，默认 5% 亮度、上限 15%，空闲 30 秒熄灯，电池状态可用。RGB 开关不切断与 LCD 共用的主控 3V3，避免影响屏幕及 VCOM 维护。亮度上限不是硬件限流，最终续航与供电能力以实板测量为准。

EC11E15244G1 按 15 脉冲 / 30 定位点配置，60 个正交边沿每圈，30 次动作每圈。首板检查方向和每格动作；不同编码器批次可调整 a/b 或 steps。

## 来源与验证边界

ZMK、Zephyr、nanopb 固定到已验证来源版本，升级需重新编译。Color View 驱动来自 [PandaKBLab/sofle-mod-zmk-config](https://github.com/PandaKBLab/sofle-mod-zmk-config)，保留 MIT 许可；屏幕硬件资料见 [color-view](https://github.com/PandaKBLab/color-view)。

每次正常构建检查 60 个矩阵映射、60 个 Studio 位置、8 层各 60 个按键、5×7 单侧矩阵与 27 个 LED。编译通过后仍需实板验证五向方向、旋钮方向/定位、RGB 时序和双屏显示。本仓库不承诺以编译代替实板验证。
