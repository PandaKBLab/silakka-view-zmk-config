# PCB 与固件对应

以下由当前 silakka view PCB 位号及焊盘网络提取。MCU 为 U3（左）/ U33（右）。

| 功能 | MCU 侧焊盘 | nRF GPIO |
|---|---|---|
| ROW0 | 9 | P0.24 |
| ROW1 | 10 | P1.00 |
| ROW2 | 11 | P0.11 |
| ROW3 | 12 | P1.04 |
| ROW4 | 13 | P1.06 |
| COL0 | 21 | P0.02 |
| COL1 | 22 | P1.15 |
| COL2 | 23 | P1.13 |
| COL3 | 24 | P1.11 |
| COL4 | 25 | P0.10 |
| COL5 | 26 | P0.09 |
| COL6 | 20 | P0.29 |
| RGB DATA，经 330Ω | 2 | P0.06 |
| LCD MOSI | 6 | P0.17 |
| LCD SCK | 7 | P0.20 |
| LCD CS，高有效 | 8 | P0.22 |
| 右编码器 A | 3 | P0.08 |
| 右编码器 B | 19 | P0.31 |

矩阵 COL2ROW。KEY1–24 / KEY28–51 为 4×6；KEY25–27 / KEY52–54 在 ROW4 的 COL3–5。右手以物理顺序反转列，固件右侧 col-offset=7。未使用主控背面 27–33 焊盘。P0.09/P0.10 已设置 NFC 改 GPIO。

## 五向 SW2

公共端 pin4 → L_COL6。F1 是中心，F5 是右，不能按 F1…F5 顺序猜方向。

| 动作 | 焊盘 | 私有网 | 二极管 | 行 |
|---|---|---|---|---|
| 上 | 1 | L_NAV_F3 | D30 | ROW2 |
| 下 | 3 | L_NAV_F4 | D31 | ROW3 |
| 左 | 2 | L_NAV_F2 | D29 | ROW1 |
| 右 | 5 | L_NAV_F5 | D32 | ROW4 |
| 中心 | 6 | L_NAV_F1 | D28 | ROW0 |

## 右 EC11 ENC1

A→R_ENC_A；B→R_ENC_B；C→R_GND；D→R_COL6；E→R_ENC_PRESS→D60→R_ROW0。两处固定脚为 GND。

## Color View

U2（左）/U32（右）：1 MOSI，2 SCK，3 3V3，4 GND，5 CS；SPI Mode 0，500 kHz，CS 高有效，无 MISO。

## RGB

SK6812MINI-E：1 VCC，2 DOUT，3 GND，4 DIN，每侧 27 颗。
左侧链对应按键次序：6→5→4→3→2→1→7→8→9→10→11→12→18→17→16→15→14→13→19→20→21→22→23→24→27→26→25；右侧对应加 27。
SPI3 仅使用 MOSI P0.06，8 MHz，8 位符号 0x78/0x60，reset 100 µs。首板需验证实际 SK6812MINI-E 批次时序。

## Studio 位置顺序

0: KEY1 (row 0, col 0)  
1: KEY2 (row 0, col 1)  
2: KEY3 (row 0, col 2)  
3: KEY4 (row 0, col 3)  
4: KEY5 (row 0, col 4)  
5: KEY6 (row 0, col 5)  
6: KEY33 (row 0, col 12)  
7: KEY32 (row 0, col 11)  
8: KEY31 (row 0, col 10)  
9: KEY30 (row 0, col 9)  
10: KEY29 (row 0, col 8)  
11: KEY28 (row 0, col 7)  
12: KEY7 (row 1, col 0)  
13: KEY8 (row 1, col 1)  
14: KEY9 (row 1, col 2)  
15: KEY10 (row 1, col 3)  
16: KEY11 (row 1, col 4)  
17: KEY12 (row 1, col 5)  
18: KEY39 (row 1, col 12)  
19: KEY38 (row 1, col 11)  
20: KEY37 (row 1, col 10)  
21: KEY36 (row 1, col 9)  
22: KEY35 (row 1, col 8)  
23: KEY34 (row 1, col 7)  
24: KEY13 (row 2, col 0)  
25: KEY14 (row 2, col 1)  
26: KEY15 (row 2, col 2)  
27: KEY16 (row 2, col 3)  
28: KEY17 (row 2, col 4)  
29: KEY18 (row 2, col 5)  
30: KEY45 (row 2, col 12)  
31: KEY44 (row 2, col 11)  
32: KEY43 (row 2, col 10)  
33: KEY42 (row 2, col 9)  
34: KEY41 (row 2, col 8)  
35: KEY40 (row 2, col 7)  
36: KEY19 (row 3, col 0)  
37: KEY20 (row 3, col 1)  
38: KEY21 (row 3, col 2)  
39: KEY22 (row 3, col 3)  
40: KEY23 (row 3, col 4)  
41: KEY24 (row 3, col 5)  
42: KEY51 (row 3, col 12)  
43: KEY50 (row 3, col 11)  
44: KEY49 (row 3, col 10)  
45: KEY48 (row 3, col 9)  
46: KEY47 (row 3, col 8)  
47: KEY46 (row 3, col 7)  
48: KEY25 (row 4, col 3)  
49: KEY26 (row 4, col 4)  
50: KEY27 (row 4, col 5)  
51: KEY54 (row 4, col 12)  
52: KEY53 (row 4, col 11)  
53: KEY52 (row 4, col 10)
54: 五向上；55: 下；56: 左；57: 右；58: 中心；59: 旋钮按压。
