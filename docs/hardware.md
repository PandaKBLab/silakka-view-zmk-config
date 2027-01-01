# silakka mod R2 wiring

This document applies to Silakka Mod R2 on `main`. The power and reset pads below were checked against the saved `silakka_mod_panel` PCB.

## Controller GPIOs

| PCB pad | nRF GPIO | Left | Right |
| --- | --- | --- | --- |
| 2 | P0.06 | RGB DIN | RGB DIN |
| 3 | P0.08 | TPS SCL | TPS SCL |
| 6 | P0.17 | LCD MOSI | LCD MOSI |
| 7 | P0.20 | LCD SCK | LCD SCK |
| 8 | P0.22 | TPS SDA | TPS SDA |
| 9 | P0.24 | ROW0 | ROW0 |
| 10 | P1.00 | ROW1 | ROW1 |
| 11 | P0.11 | ROW2 | ROW2 |
| 12 | P1.04 | ROW3 | ROW3 |
| 13 | P1.06 | ROW4 | ROW4 |
| 19 | P0.31 | TPS RDY | TPS RDY |
| 20 | P0.29 | COL6 | Encoder A |
| 21 | P0.02 | COL0 | COL0 |
| 22 | P1.15 | COL1 | COL1 |
| 23 | P1.13 | COL2 | COL2 |
| 24 | P1.11 | COL3 | COL3 |
| 25 | P0.10 | COL4 | COL4 |
| 26 | P0.09 | COL5 | COL5 |
| 27 | P1.01 | LCD CS | LCD CS |
| 28 | P1.02 | RGB PMOS gate | RGB PMOS gate |
| 29 | P1.07 | NC | Encoder B |

Left uses 20 of 21 available GPIOs. Right uses all 21.

## Controller power and reset

| PCB pad | Controller signal | U61 (left) | U62 (right) |
| --- | --- | --- | --- |
| 4, 5, 16 | GND | `L_GND` | `R_GND` |
| 15 | RAW / B+ | `L_BAT_SW` | `R_BAT_SW` |
| 17 | RST | `L_RESET` | `R_RESET` |
| 18 | VCC (regulated 3.3 V output) | `L_3V3_AUX` | `R_3V3_AUX` |
| 1, 14, 30–33 | Unused on the keyboard PCB | Omitted | Omitted |

Each battery positive goes through its local power switch to RAW pad 15. Battery negative goes to that half's GND. The reset button pulls pad 17 to GND. Pad 18 supplies the Color View and TPS43 sockets and the input to the RGB high-side switch.

## Matrix and encoder

Matrix diodes conduct from column through switch/anode to row/cathode (`col2row`). Encoder C and shell tabs are GND; its D/E push contact is in ROW4/COL0 through D60. Left five-way common pad 4 is COL6.

The shared transform reserves 7 columns per half. Right local columns 0–5 appear as global columns 7–12; global column 13 is unused. Right encoder push is RC(4,7), not the old RC(0,13). NFC pins P0.09/P0.10 are configured as GPIO; UART is disabled.

## Color View FPC2 / FPC4

| FPC pin | Signal | Controller |
| --- | --- | --- |
| 1 | CS, active high | P1.01 |
| 2 | GND | GND |
| 3 | VCC | 3V3_AUX |
| 4 | SCK | P0.20 |
| 5 | MOSI | P0.17 |

SPI2, mode 0, 500 kHz. No MISO. This is the display's FPC J2 order, not its J1 header order. [Module wiring](https://github.com/PandaKBLab/color-view/blob/main/docs/hardware.md).

## TPS43 FPC1 / FPC3

Checked against [the supplied DigiKey TPS43 PDF](https://mm.digikey.com/Volume0/opasdata/d220001/medias/docus/9037/TPS43.pdf), revision v1.06, Table 2.1, page 7.

| FPC pin | Signal | Controller |
| --- | --- | --- |
| 1 | RDY, active high | P0.31 |
| 2 | NRST | NC |
| 3 | GND | GND |
| 4 | VDDHI | 3V3_AUX |
| 5 | SCL | P0.08 |
| 6 | SDA | P0.22 |

The supplied PDF matches the current PCB, so **no pin reassignment is needed**. The IQS572 NRST has an internal pull-up and the driver supports an omitted reset GPIO. During cold boot the driver prepares the I2C lock and work item before enabling the RDY interrupt. I2C0 runs at 100 kHz, address 0x74. The purchased module must provide appropriate SCL/SDA pull-ups; the keyboard PCB has no fitted I2C pull-ups.

Display SPI2, TPS I2C0 and RGB SPI3 do not share pins or peripheral instances. Both modules may run on either half simultaneously. Use the respective full image on each half, including when either socket is empty. TPS43 uses a bounded I2C probe on a private queue. The display's write-only interface cannot report connection status. Both signals and VCOM continue when the socket is empty.

FPC pin numbers assume a verified pin-1-to-pin-1 connection. Choose the FFC contact orientation for the actual connector mounting; do not infer electrical order from a front/back picture.

## Independent RGB power

On fresh settings both sides use Swirl (effect 3), enabled at 18% brightness. Saved RGB settings override these defaults.

Per half: AO3401A Q1/Q2 (1=G, 2=S, 3=D), 100 kOhm R3/R4 gate-to-source, 10 uF C1/C4 on the switched output.

```
nice!nano VCC pad18 -> 3V3_AUX -> LCD / TPS
                           -> PMOS source
P1.02 ----------------------> PMOS gate
PMOS drain -----------------> 3V3_RGB -> 27 LED VDD pins
P0.06 ----------------------> first LED DIN
```

P1.02 low enables RGB; high disconnects it. The pull-up keeps RGB off through reset. The GPIO hog sets nice!nano v2 internal P0.13 high at boot to enable AUX. Firmware drives it low before deep sleep.

SPI3 emits eight SPI clocks per SK6812MINI-E data bit at 4 MHz. This gives a 2.0 µs symbol period, a 0.25 µs high pulse for zero, a 0.75 µs high pulse for one, and a 100 µs latch interval. Each SPI byte starts and ends low. The encoding matches the [ZMK Uno reference](https://github.com/zmkfirmware/zmk/blob/4dd95d7840eb3d5a3f59bb29fbf1ab054715ef85/app/boards/shields/zmk_uno/zmk_uno.dtsi) and the durations meet the limits in the [SK6812MINI-E timing table](https://cdn-shop.adafruit.com/product-files/4960/4960_SK6812MINI-E_REV02_EN.pdf#page=7).

The chosen LED device is a serialized power-control wrapper around the SPI3 strip:
1. Enable: DIN low, enable Q1/Q2, wait 1 ms, then send the frame.
2. Disable: finish a black frame while powered, keep DIN low, then disable Q1/Q2.
3. Ignore queued colored frames when ZMK's RGB state is off.

`CONFIG_ZMK_RGB_UNDERGLOW_EXT_POWER=n` is intentional: RGB power is managed by the wrapper, not by nice!nano's shared AUX switch. Setting it to y would bypass this separation.

Sending black while keeping VDD present still consumes LED controller current. Disconnecting VDD and preventing DIN back-powering removes that static LED load; MOS leakage and actual off current must be measured on the finished board. Keep the brightness limit appropriate to the actual 3.3 V supply and load.

## Standby and deep sleep

After 30 seconds without input, the display holds a static image. The DH06 still requires serial VCOM while powered. The RGB switch can turn off the LEDs independently of AUX.

After 3 hours without input on battery power, the right half prepares for deep sleep. The left half keeps its link until it disconnects, then allows about five seconds for reconnection and waits for its inactivity timer to expire. Each half clears the DH06, if installed, while it still has power, disables the RGB output, and switches off `3V3_AUX` through P0.13 before entering System OFF. Cutting AUX also turns off any installed TPS43. A local matrix key wakes each sleeping half. Boot restores AUX power and initializes the installed accessories.

Verify both sleep transitions on battery with the two halves connected. Check that input on either half postpones sleep, the screen clears before AUX drops, and the right half stays awake on USB power. Measure both halves’ sleep current and confirm that they reconnect after a local key press.

## Paired display themes and split power checks

The seven paired themes use the Color View Studio artwork and logical 16-pixel status header, 128 × 96 scene and 16-pixel readout. The panel driver compensates for the physical 180° mount once. Refresh the two asset tables with `node scripts/pack_panda.js <export.json>` from the repository root using a matching Panda or Neon Rally export. The script maps the export palette to RGB111, deduplicates runs by row and computes a reference hash for each of the 120 source scenes. The Studio example keyboard and preview inputs do not affect the R2 matrix or keymap.

In normal use the right half sends a nine-byte theme, modifier, activity and phase update every second while active, every ten seconds while idle and at state changes. The left display also receives the layer number and up to 19 bytes of its name when the layer changes or the link returns. The font supports Latin labels. The artwork stays local. Both halves start on Neon Rally by default. The central ignores the old `silakka/theme` value and stores subsequent choices in `silakka/theme_v2` after the gesture settles. It sends the choice again after reconnect. The peripheral accepts the legacy seven-byte clock packet. Optional UI characteristic discovery waits 1.5 seconds after a secured split link, so initial standard key-service discovery takes priority. During the [factory matrix test](../README.md#factory-matrix-test), a 17-byte packet replaces the clock. It contains tag `0xfe`, idle milliseconds and three little-endian 32-bit masks for held, seen and recently triggered left contacts. The right controller polls for changes every 40 ms and refreshes the snapshot every 750 ms. A link loss clears left-side test progress. The regular clock restores the theme on exit. Nominal phase alignment is subject to BLE transport and SPI timing. Idle stops animation work. The powered LCD still receives VCOM transitions every 500 ms and a periodic full refresh.

The split uses the pinned ZMK scan and advertising code. Compile-time checks cover both roles and a single peripheral. Verify both controllers have actually accepted their respective UF2 images before diagnosing pairing.

### Legacy nice!nano bootloader

[UF2 0.6.0](https://github.com/adafruit/Adafruit_nRF52_Bootloader/blob/0.6.0/src/usb/uf2/uf2cfg.h#L19-L21) caps application writes at 0xad000 (exclusive). The [write handler](https://github.com/adafruit/Adafruit_nRF52_Bootloader/blob/0.6.0/src/usb/uf2/ghostfat.c#L414-L425) rejects higher blocks without completing the transfer. The R2 shield keeps the S140 start at 0x26000 and limits code to 0x87000 bytes. Settings stay at the board default. Run `python3 scripts/check_uf2.py <unpacked-directory>` to check all three UF2 images.

With both halves on the same build, check both wake orders and an absent left half. On 3.7 V battery input, compare the pre-idle and post-idle averages, record the 3-hour transition, then wake each half with a local key and time the first usable input on both sides. Separately verify USB power, RGB preference restoration, both batteries, Studio layer renaming, WPM and TPS43 recovery. A USB plug icon only indicates power. There is no dedicated charger-status input in the R2 pin map.
