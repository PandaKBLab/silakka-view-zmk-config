# Silakka Mod / Silakka View ZMK 固件

[English](../../README.md) · **简体中文** · [日本語](README.ja.md) · [Deutsch](README.de.md) · [Français](README.fr.md) · [Español](README.es.md) · [Português (Brasil)](README.pt-BR.md) · [한국어](README.ko.md) · [Italiano](README.it.md) · [Русский](README.ru.md) · [Polski](README.pl.md)

`main` 适用于 Silakka Mod R2（2026-11-07）。键盘有 54 个 MX 键，左侧五向开关，右侧带按压 EC11，使用 nice!nano v2 兼容主控。右手是 USB／蓝牙主手，左手通过蓝牙连接右手。

[默认键位](#default-keymap) · [出厂矩阵检测](#factory-test) · [下载与刷写](#download-firmware) · [Studio 改键](#studio)

<a name="download-firmware"></a>

## 下载与刷写

打开 Actions 中 `main` 的成功构建，下载 `silakka-view-firmware`。分别双击左右主控的 Reset，把对应 UF2 复制到出现的磁盘。两侧全功能版本如下，触控板可留空。 [Actions 构建](https://github.com/PandaKBLab/silakka-view-zmk-config/actions/workflows/build.yml?query=branch%3Amain+is%3Asuccess)

- 左手 — `silakka-mod-left-full.uf2`
- 右手 — `silakka-mod-right-full.uf2`

不论哪一侧装了屏幕或触控板，都使用同一次构建的左右 full。请断电后插拔模块。

- TPS43 在上电时自动探测，未接入会在有限次重试后停止，键盘可正常启动。
- Color View 的 5 针接口仅支持写入。插屏即显示，空座也可启动，仍会发送画面和 VCOM 信号。固件无法直接获知屏幕是否在位。
- 使用 nice!nano UF2 0.6.0 和 S140 6.1.1 的主控最多能从 `0x26000` 写入 540 KiB 应用数据。旧版文件复制后若 UF2 盘一直不弹出，请重新进入引导模式并复制本次构建中对应侧的 full。

常规更新保留已保存的键位与配对。只有需要清除配对和设置时才刷 `silakka-mod-settings-reset.uf2`，再刷两侧的正常固件。

<a name="studio"></a>

## Studio 改键

使用右手 full 固件，用 USB 数据线连接右手。如果当前优先蓝牙，按住 **Adjust** 再点按 **6** 切回 USB。一次只打开一个编辑器，选中键盘串口，保存后再断开。左右键位都保存在右手。固件默认免解锁，请只向可信应用授权。

- [ZMK Studio](https://zmk.studio/) 和 [DYA Studio 键位编辑器](https://studio.dya.cormoran.works/keymap) 共用 8 层默认键位和 60 个位置，包含左手五向和右手旋钮按压。
- DYA 还可配置最多 8 组组合键、8 个宏、16 个多击动作，以及每层旋钮顺时针和逆时针的功能。宏共用存储空间。其他编辑器可能只显示动作编号，编辑这些扩展动作请用 DYA。
- 空格和回车所在的两个拇指键用于切换主题。按住两键，再拨左手五向的左或右。请避免在 DYA 给这两个位置重复分配组合键。旋钮仍按当前层的设置工作。

固件固定使用支持扩展 RPC 的 cormoran ZMK 版本，只有右手启用 DYA 扩展。常规更新不用清空设置。若要恢复固件默认键位，可在 ZMK Studio 使用 **Restore Stock Settings**。刷 settings-reset 会清除配对和已保存的设置。

<a name="default-keymap"></a>

## 默认键位

左右拇指键从左到右依次是 **GUI、左 Alt、空格** 和 **回车、Adjust、左 Alt**。空格和回车轻点正常输入，单独按住约 200 毫秒切层。右手中间的拇指键（KEY53，`MO 3`）按住直接进入设置层，松开返回。左 Shift 在 A 左边，左 Ctrl 在 Z 左边。符号按美式 QWERTY 标注。

| 层 | 进入方式 | 主要用途 | 旋钮顺时针／逆时针 · 按下 |
| --- | --- | --- | --- |
| [0 · QWERTY](#layer-0) | 默认 | 数字行、字母，五向为方向键和回车 | 音量加／减 · 静音 |
| [1 · Lower](#layer-1) | 按住空格 | 符号、括号、撤销、剪切、复制和粘贴 | 光标右／左 · 静音 |
| [2 · Raise](#layer-2) | 按住回车 | 顶排 F1–F12，I/J/K/L 对应 ↑/←/↓/→，导航与编辑 | 上／下翻页 · 播放或暂停 |
| [3 · Adjust](#layer-3) | 按住右手中间拇指键 Adjust | 蓝牙、连接方式、媒体、灯效和维护 | 音量加／减 · 静音 |
| [4](#layer-4) · [5](#layer-5) · [6](#layer-6) · [7](#layer-7) | 预留 | 按键默认透明，可在 Studio 中分配切层键和新功能 | 音量加／减 · 按下沿用下层 |

### 切换蓝牙档位

按住右手中间拇指键 **Adjust**，左屏显示 **3 Adjust** 时点按左手数字 **1–5**，再松开。DYA / ZMK Studio 的 `BT SEL 0–4` 对应屏幕的 **BT1–BT5**。即使当前输出为 USB 或 OFF，右屏也会显示所选档位。青色表示空档可配对，黄色表示已配对、未连接，绿色表示已连接。

- **Adjust + 2** 选择 BT2。若右屏同时显示 **USB** 和 **BT2**，说明已选中第二档，按键仍发往 USB。按 **Adjust + 7** 优先蓝牙，按 **Adjust + 6** 优先 USB。
- **Adjust + 退格** 会清除当前档位的配对。正常切换无需清除配对。
- 刷机保留 Studio 已保存的键位。如果仍是旧配列，可在基础层把 KEY53 改为 `MO 3` 后保存。需要恢复整套默认键位时，先备份自定义键位，再用 Restore Stock Settings。

按住 Adjust 时，左 Shift 所在位置开关 RGB，A/S 降低或提高亮度，D/H 切换下一个或上一个灯效。反斜杠键进入刷机模式，单引号键重启主控。

首次使用默认开启 **Swirl，亮度 18%**。普通刷机保留已保存的灯效、亮度、开关和自定义键位。若仍显示旧灯效，等左右连接后按住 Adjust，点按 D 循环到 Swirl。

<a name="factory-test"></a>

## 出厂矩阵检测

1. 两侧使用同一次构建的 full，等左右连上。松开所有键，停打至少 100 毫秒，在 160 毫秒内同时按下 **Esc + 空格 + 回车 + 退格**，四键全部松开后从零开始。空格和回车用两侧靠内的拇指键。入口按物理位置识别，改键后仍然有效。
2. 对照 PCB 编号逐个按下再松开。左屏检查 27 颗轴和五向开关的上、下、左、右、中按。右屏检查 27 颗轴、旋钮按压、顺时针和逆时针各转一格。左屏显示右手主控实际收到的左侧输入。中途断连会清空左侧进度，重连后需重测左侧。
3. **白框**表示未测，**黄色**表示正按住，**青色**表示刚触发，**绿色**表示已测。每次只操作一个位置，核对是否误亮相邻键或松开后仍为黄色。重复操作同一位置不会增加计数。每侧全部触发并松开，分别显示 **LEFT 32/32 DONE** 和 **RIGHT 30/30 DONE**。
4. 再按一次同样的四键并全部松开，恢复原主题。重新进入即可清零复测。如果故障键导致无法退出，可重启右手主控。若无法进入，先在普通模式下确认四个入口键都能触发。

检测期间按键、五向和旋钮不向电脑发送输入，触控板保持原有功能。计数只表示触发过，出厂时还需检查误触、连击和接触不良。

## 分层键位图

**▽** 表示沿用下方生效层的按键，**—** 表示禁用。图下方的 ↻／↺ 表示旋钮顺时针／逆时针动作。

<a name="layer-0"></a>

### 0 · QWERTY

![QWERTY](../keymap/layer-0.svg)

<a name="layer-1"></a>

### 1 · Lower

![Lower](../keymap/layer-1.svg)

<a name="layer-2"></a>

### 2 · Raise

![Raise](../keymap/layer-2.svg)

<a name="layer-3"></a>

### 3 · Adjust

![Adjust](../keymap/layer-3.svg)

<a name="layer-4"></a>

### 4 · 预留层 4

![Reserved 4](../keymap/layer-4.svg)

<a name="layer-5"></a>

### 5 · 预留层 5

![Reserved 5](../keymap/layer-5.svg)

<a name="layer-6"></a>

### 6 · 预留层 6

![Reserved 6](../keymap/layer-6.svg)

<a name="layer-7"></a>

### 7 · 预留层 7

![Reserved 7](../keymap/layer-7.svg)

<a name="combos"></a>

## 组合键

同时按住左拇指的 **空格** 和右拇指的 **回车**，再拨左手五向开关。**←** 切换到上一套，**→** 切换到下一套。保持两个拇指键按下可以连续切换，松开任意一个就退出。旋钮功能不变。

停打至少 100 毫秒后，在 60 毫秒内按下两个拇指键，避免正常打字时误触。所有层都可用。识别成功时，电脑不会收到空格、回车或左右方向键。

[Color View 六套双屏主题](https://pandakblab.github.io/color-view/)按双熊打字、星际漫游、黑胶磁带、机械之眼、像素冒险、极简仪表的顺序循环。右手会保存选择，左手连接后自动同步。

<a name="macros"></a>

## 宏

默认未配置 ZMK 宏。

## 其他按键与外设

QWERTY 层左手五向为方向键和 Enter，右手旋钮调音量，按下静音。左屏显示分体连接和左侧电量，右屏显示电脑连接和右侧电量。默认主题的两只熊猫同步播放，每 6 秒循环一次。左屏底部显示当前层编号和名称，右屏底部显示实时打字速度（WPM）。请用同一次构建的固件更新两侧。插头图标表示检测到 USB 供电，无法据此判断是否正在充电。TPS43 支持轻点、长按拖拽和双指滚动。

若右手 USB 输入正常而左手仍显示 OFF，请先确认两侧刷入各自的 full 后 UF2 盘都已自动弹出，再关闭附近其他分体键盘，两侧同时重启。

[硬件与接线](../hardware.md) · [MIT](../../LICENSE)

## 待机与深度休眠

- 左右已连接时，任一侧有操作都会重新计时。**30 秒**无操作后，两侧停止动画，已安装的屏幕保留静态画面，RGB 暂时关闭，蓝牙保持连接。
- 右手使用电池时，**3 小时**无操作后进入深度休眠。每侧在进入深睡前会先清屏（如有屏幕），再切断外设电源。左手在分体连接断开后会留出约 5 秒用于重连，自己的空闲计时也达到阈值才会进入深睡。
- 回来先按右手的按键。若左手也已深睡，再按左手的按键，等待蓝牙重连。右手由 USB 供电时，右手和仍与它连接的左手会保持唤醒。
