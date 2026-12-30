# Silakka Mod / Silakka View ZMK 固件

[English](../../README.md) · **简体中文** · [日本語](README.ja.md) · [Deutsch](README.de.md) · [Français](README.fr.md) · [Español](README.es.md) · [Português (Brasil)](README.pt-BR.md) · [한국어](README.ko.md) · [Italiano](README.it.md) · [Русский](README.ru.md) · [Polski](README.pl.md)

`main` 适用于 Silakka Mod R2（2026-11-07）。键盘有 54 个 MX 键，左侧五向开关，右侧带按压 EC11，使用 nice!nano v2 兼容主控。右手是 USB／蓝牙主手，左手通过蓝牙连接右手。原版 PCB 使用 [`old`](https://github.com/PandaKBLab/silakka-view-zmk-config/tree/old) 分支。

[默认键位](#default-keymap) · [下载与刷写](#download-firmware) · [Studio 改键](#studio)

<a name="download-firmware"></a>

## 下载与刷写

打开 Actions 中 `main` 的成功构建，下载 `silakka-view-firmware`。分别双击左右主控的 Reset，把对应 UF2 复制到出现的磁盘。两侧全功能版本如下，触控板可留空。 [Actions 构建](https://github.com/PandaKBLab/silakka-view-zmk-config/actions/workflows/build.yml?query=branch%3Amain+is%3Asuccess)

- 左手 — `silakka-mod-left-full.uf2`
- 右手 — `silakka-mod-right-full.uf2`

| 版本 | 想做什么 |
| --- | --- |
| `core` | 按键、五向和旋钮 |
| `rgb` | 加 RGB |
| `display-rgb` | 加 Color View 和 RGB |
| `tps-rgb` | 加 TPS43 和 RGB |
| `full` | 加 Color View、TPS43 和 RGB |

常规更新保留已保存的键位与配对。只有需要清除配对和设置时才刷 `silakka-mod-settings-reset.uf2`，再刷两侧的正常固件。

<a name="studio"></a>

## Studio 改键

使用普通版右手固件，用 USB 数据线连接右手。如果当前优先蓝牙，按住 **Fn + T** 再点按 **6** 切回 USB。一次只打开一个编辑器，选中键盘串口，保存后再断开。左右键位都保存在右手。固件默认免解锁，请只向可信应用授权。

- [ZMK Studio](https://zmk.studio/) 和 [DYA Studio 键位编辑器](https://studio.dya.cormoran.works/keymap) 共用 8 层默认键位和 60 个位置，包含左手五向和右手旋钮按压。
- DYA 还可配置最多 8 组组合键、8 个宏、16 个多击动作，以及每层旋钮顺时针和逆时针的功能。宏共用存储空间。其他编辑器可能只显示动作编号，编辑这些扩展动作请用 DYA。
- 空格和回车所在的两个拇指键用于切换主题。按住两键，再拨左手五向的左或右。请避免在 DYA 给这两个位置重复分配组合键。旋钮仍按当前层的设置工作。

固件固定使用支持扩展 RPC 的 cormoran ZMK 版本，只有普通版右手启用 DYA 扩展。常规更新不用清空设置。若要恢复固件默认键位，可在 ZMK Studio 使用 **Restore Stock Settings**。刷 settings-reset 会清除配对和已保存的设置。

<a name="default-keymap"></a>

## 默认键位

基础配列为 QWERTY，8 层全部已有用途。下图含 54 个轴、五向开关的 5 个触点和旋钮按压。

### 快速上手

| 想做什么 | 怎么按 |
| --- | --- |
| 使用功能键 | 按住右手中间拇指键 Fn，点按上排对应位置。 |
| 输入符号 | 按住 Fn 和左手 Q，再按对应符号。 |
| 移动光标 | 按住 Fn 和左手 W，用右手 I/J/K/L 上／左／下／右移动。 |
| 使用数字小键盘 | 按住 Fn 和左手 E，使用右手数字区。 |
| 切换蓝牙档位 | 按住 Fn 和左手 T，点按左手 1–5。 |
| 优先使用 USB 或蓝牙 | 按住 Fn 和左手 T，点按右手 6 选 USB，7 选蓝牙。 |
| 开关 RGB | 按住 Fn 和左手 R，点按左手主行最外侧的 LCtrl 位置。 |
| 进入或退出游戏层 | 按住 Fn 并点按左手 G 进入，再点按右手中间拇指键退出。 |

[0 · 基础（QWERTY）](#layer-0) · [1 · 功能](#layer-1) · [2 · 符号](#layer-2) · [3 · 导航](#layer-3) · [4 · 数字小键盘](#layer-4) · [5 · 媒体与 RGB](#layer-5) · [6 · 蓝牙与设置](#layer-6) · [7 · 游戏](#layer-7) · [组合键](#combos) · [宏](#macros)

`Hold Lx` 表示按住进入该层。青色边框标记切层，紫色标记 RGB，`—` 为空键。图下方的 ↻／↺ 表示旋钮顺时针／逆时针动作。

<a name="layer-0"></a>

### 0 · 基础（QWERTY）

默认启用，独立修饰键。

![基础（QWERTY） · 0](../keymap/layer-0.svg)

<a name="layer-1"></a>

### 1 · 功能

按住右手中间拇指键 Fn。

![功能 · 1](../keymap/layer-1.svg)

<a name="layer-2"></a>

### 2 · 符号

按住 Fn + 左手 Q。符号按主机的美式 QWERTY 布局标注。

![符号 · 2](../keymap/layer-2.svg)

<a name="layer-3"></a>

### 3 · 导航

按住 Fn + 左手 W。

![导航 · 3](../keymap/layer-3.svg)

<a name="layer-4"></a>

### 4 · 数字小键盘

按住 Fn + 左手 E。右手 Enter 拇指位置变为小键盘 0。

![数字小键盘 · 4](../keymap/layer-4.svg)

<a name="layer-5"></a>

### 5 · 媒体与 RGB

按住 Fn + 左手 R。`core` 的 6 个紫色位置为空键。

![媒体与 RGB · 5](../keymap/layer-5.svg)

<a name="layer-6"></a>

### 6 · 蓝牙与设置

按住 Fn + 左手 T。Backspace 清除当前蓝牙档位配对。

![蓝牙与设置 · 6](../keymap/layer-6.svg)

<a name="layer-7"></a>

### 7 · 游戏

按住 Fn 并点按左手 G 进入。点按右手中间拇指键退出。

![游戏 · 7](../keymap/layer-7.svg)

<a name="combos"></a>

## 组合键

同时按住左拇指的 **空格** 和右拇指的 **回车**，再拨左手五向开关。**←** 切换到上一套，**→** 切换到下一套。保持两个拇指键按下可以连续切换，松开任意一个就退出。旋钮功能不变。

停打至少 100 毫秒后，在 60 毫秒内按下两个拇指键，避免正常打字时误触。数字小键盘层不启用此组合。识别成功时，电脑不会收到空格、回车或左右方向键。

[Color View 六套双屏主题](https://pandakblab.github.io/color-view/)按双熊打字、星际漫游、黑胶磁带、机械之眼、像素冒险、极简仪表的顺序循环。右手会保存选择，左手连接后自动同步。

<a name="macros"></a>

## 宏

默认未配置 ZMK 宏。

## 其他按键与外设

QWERTY 层左手五向为方向键和 Enter，右手旋钮调音量，按下静音。RGB 在全新设置下默认开启，亮度 18%，已保存的开关和亮度优先。左屏显示分体连接和左侧电量，右屏显示电脑连接和右侧电量。默认主题的两只熊猫同步播放，每 6 秒循环一次。左屏底部显示当前层编号和名称，右屏底部显示实时打字速度（WPM）。请用同一次构建的固件更新两侧。插头图标表示检测到 USB 供电，无法据此判断是否正在充电。TPS43 支持轻点、长按拖拽和双指滚动。

若右手 USB 输入正常、左屏一直显示 OFF，可先关掉附近其他分体键盘，让两侧同时重启。仍无法连接可用同一次构建的左右 `display-rgb-debug` 固件查看 USB 串口日志。调试版右手不提供 Studio，测试后请刷回普通固件。

[硬件与接线](../hardware.md) · [MIT](../../LICENSE)

## 待机与深度休眠

- 左右已连接时，任一侧有操作都会重新计时。**30 秒**无操作后，两侧停止动画，已安装的屏幕保留静态画面，RGB 暂时关闭，蓝牙保持连接。
- 右手使用电池时，**3 小时**无操作后进入深度休眠。每侧在进入深睡前会先清屏（如有屏幕），再切断外设电源。左手在分体连接断开后会留出约 5 秒用于重连，自己的空闲计时也达到阈值才会进入深睡。
- 回来先按右手的按键。若左手也已深睡，再按左手的按键，等待蓝牙重连。右手由 USB 供电时，右手和仍与它连接的左手会保持唤醒。
