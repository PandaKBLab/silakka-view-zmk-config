# Silakka Mod / Silakka View ZMK configuration

**English** · [简体中文](docs/languages/README.zh-CN.md) · [日本語](docs/languages/README.ja.md) · [Deutsch](docs/languages/README.de.md) · [Français](docs/languages/README.fr.md) · [Español](docs/languages/README.es.md) · [Português (Brasil)](docs/languages/README.pt-BR.md) · [한국어](docs/languages/README.ko.md) · [Italiano](docs/languages/README.it.md) · [Русский](docs/languages/README.ru.md) · [Polski](docs/languages/README.pl.md)

`main` targets **silakka mod R2 (2026-11-07)**. The [original PCB revision](https://github.com/PandaKBLab/silakka-view-zmk-config/tree/b93f7ae96456fd82776aaaebb949a65947f6a399) remains in the history of this branch.

[Default keymap and quick start](#default-keymap) · [Factory matrix test](#factory-matrix-test) · [Studio editing](#editing-with-studio) · [Download firmware](#download-firmware)

## Hardware and roles

- 54 MX keys: 27 per half. Left five-way switch; right EC11 with push switch.
- nice!nano v2-compatible controllers. Pads 30–33 are unused.
- Right half is the Bluetooth/USB central; left half is the wireless peripheral.
- Left matrix: 5 rows × 7 columns, 32 contacts. Right: 5 × 6, 28 contacts.
- Eight layers (four reserved) and ZMK Studio over the right USB port. Studio editing is unlocked by default.
- Optional Color View, TPS43-201A-S and 27 RGB LEDs on **each** half.
- Display SPI2, touchpad I2C0 and RGB SPI3 are independent: display and TPS43 can operate on the same half simultaneously.
- RGB has its own AO3401A supply switch at P1.02. RGB off holds DIN low and disconnects LED power while AUX remains on.
- No trackball support.

## Download firmware

Open the [Build Silakka View workflow](https://github.com/PandaKBLab/silakka-view-zmk-config/actions/workflows/build.yml?query=branch%3Amain+is%3Asuccess), select a successful `main` run, and download `silakka-view-firmware`.

Double-tap Reset on each controller to open its UF2 drive, then copy its own image to the drive. Connect the computer to the right half over USB or pair with **Silakka View** over Bluetooth.

Use the two full images from **one** build for all R2 module combinations.

| File | Use |
| --- | --- |
| `silakka-mod-left-full.uf2` | Left peripheral with five-way switch |
| `silakka-mod-right-full.uf2` | Right central with encoder, USB, Bluetooth, DYA and ZMK Studio |
| `silakka-mod-settings-reset.uf2` | Optional erase of saved settings and bonds on either controller |

For a routine update, flash each side's full image and restart both halves. Pair only the right half with the computer. If a reset is needed, let the reset image run on each controller before installing its corresponding full image.

On the nice!nano UF2 0.6.0 bootloader with S140 6.1.1, an oversized image can leave the drive mounted indefinitely. The application starts at `0x26000` and all UF2 blocks must end by `0xAD000`. Both full images enforce this 540 KiB limit at link time. CI checks every block of all three files. If an older transfer stalled, re-enter the bootloader and copy the latest full image for that side.

### Display themes

Hold the **Space + Enter thumb keys together**, then press Left or Right on the left five-way switch to cycle backwards or forwards through the [seven paired Color View themes](https://pandakblab.github.io/color-view/). The forward order is **Neon Rally**, Panda, Orbit, Analog, Eyes, Quest and Meter. After at least 100 ms without typing, press both keys within 60 ms. Release either key to exit. The combo sends neither Space nor Enter, and captured directions do not send arrow keys. Tap either thumb key alone for Space or Enter. Hold one alone for its layer. The selected theme is stored on the right and sent to the left when connected. This gesture uses the same physical switches on all eight layers.

## Full firmware and optional hardware

Install or remove accessories with power disconnected. Both sides run the same optional-device logic.

- TPS43 is probed in the background on each boot. An empty socket stops probing after a bounded timeout. The left touchpad sends input to the right over the split link.
- Color View works when fitted. Its five-pin SPI connector has no return data or presence signal. The keyboard starts with the socket empty and still sends frame and VCOM updates.
- When the left display shows OFF, first check that **both** UF2 drives ejected after copying and that you used the matching pair. Restart both halves together, away from other split keyboards.

### TPS43 controls

| Input | Action |
| --- | --- |
| Slide one finger | Move the pointer. |
| Tap one finger and lift | Left-click. |
| Hold one finger still for about 550 ms, then move | Drag. Lift to release. |
| Tap two fingers and lift | Right-click. |
| Slide two fingers | Scroll. The axis locks for that gesture and slow movement carries over between reports. |

The right mount reverses raw X based on the installed-board test. Y and axis order are unchanged. The left keeps its original orientation.

Firmware without TPS43 support omits the driver and its startup probe. Firmware without Color View support also avoids SPI display traffic.

## Color View paired themes

Flash both halves from the same build. The two 128 × 128 displays start on **Neon Rally** from [Color View Studio](https://pandakblab.github.io/color-view/) on first install or when upgrading from a six-theme build. Subsequent theme changes are saved. No settings reset is needed. The six animations loop every six seconds at 10 frames per second while active. Meter renders a live scale. Each controller stores its own artwork.

- The left header shows the split link and its local battery. The bottom bar shows the active layer number and name. With no link it falls back to the default base layer.
- The right header shows the active output, the selected Bluetooth profile and the right battery. The bottom bar shows live typing speed in WPM from ZMK, including input from the left.
- A plug means local USB power is present. The board does not report charging current or charger state.

## Default keymap

The thumb keys from left to right are **GUI · Left Alt · Space** and **Enter · Adjust · Delete**. Tap Space or Enter to type, or hold one for 200 ms to switch layers. Hold the right middle thumb key (KEY53, `MO 3`) to go directly to Adjust. Release it to return. Left Shift sits beside A, left Ctrl beside Z. Symbols follow US QWERTY.

| Layer | How to reach it | Main functions | Encoder clockwise / counterclockwise · press |
| --- | --- | --- | --- |
| [0 · QWERTY](#layer-0) | Default | Numbers, letters, five-way arrows and Enter | Volume up / down · mute |
| [1 · Lower](#layer-1) | Hold Space | Symbols, brackets, undo, cut, copy and paste | Right / left · mute |
| [2 · Raise](#layer-2) | Hold Enter | F1–F12 across the top, I/J/K/L for ↑/←/↓/→, navigation and editing | Page up / down · play or pause |
| [3 · Adjust](#layer-3) | Hold Adjust | Bluetooth, output, media, RGB and maintenance | Volume up / down · mute |
| [4](#layer-4) · [5](#layer-5) · [6](#layer-6) · [7](#layer-7) | Reserved for Studio | Transparent keys. Assign a layer switch to use one. | Volume up / down · inherited press |

### USB priority and layers

Connect the **right half** to a computer with a USB data cable. Once the host recognizes the USB keyboard, keystrokes go to USB even if you previously chose Bluetooth. Unplugging the cable returns output to the selected Bluetooth profile as soon as it is connected. A power-only connection leaves Bluetooth available.

The output does not change the active layer. Hold **Space** for Lower (1), **Enter** for Raise (2) or the **right middle thumb** for Adjust (3). Release to return. The left screen shows the active layer.

### Selecting a Bluetooth host

Hold **Adjust** until the left screen shows **3 Adjust**. Tap **1–5** on the number row. The five Studio bindings `BT SEL 0` through `BT SEL 4` correspond to **BT1** through **BT5**. The right screen shows the selected slot even when the output reads USB or OFF. Cyan means available for pairing, yellow means paired but disconnected, green means connected.

- **Adjust + 2** selects BT2. If the screen reads **USB** and **BT2**, keystrokes still go to USB. **Adjust + 7** temporarily prefers Bluetooth. **Adjust + 6** restores wired priority. USB priority also returns on reboot or the next USB keyboard connection.
- Use **Adjust + Backspace** only to erase the pairing of the selected slot. Ordinary switching keeps all pairings.
- If an older Studio map still has a different thumb binding, assign **Momentary Layer 3** to KEY53 and save. Back up edits before using Restore Stock Settings.

On Adjust, the left Shift position toggles RGB, A/S adjust brightness and D/H cycle effects forward/backward. The backslash position enters the bootloader and the apostrophe position reboots the controller.

Fresh settings start with **Swirl at 18%**. Saved effects, brightness, power state and Studio edits survive ordinary updates. To change the effect on both halves, cycle it with both connected. Idle blanking is temporary.

## Factory matrix test

1. Install matching full images and connect both halves. Pause for at least 100 ms with all keys up. Press **Esc + Space + Enter + Backspace** together within 160 ms. Use the two thumb keys for Space and Enter. Release all four to start at zero. The shortcut follows the physical switches, even after remapping.
2. Check one switch at a time against the PCB numbers. **LEFT** counts 27 keys plus up, down, left, right and center on the five-way switch. **RIGHT** counts 27 keys, the encoder push and one detent in each direction (CW and CCW). The left panel confirms inputs received by the right controller. Retest that side if the split link drops.
3. A white outline means untested. Yellow means held, cyan marks a brief activation and green means previously seen. Check that only the intended indicator responds. A held switch stays yellow. **LEFT 32/32** and **RIGHT 30/30** each show **DONE** once all contacts on that side have been released. Repeating a key never increases its count.
4. Repeat the four-key chord and release to exit and restore the theme. Re-enter for a fresh pass. If a damaged switch prevents exit, restart the right controller.

During the test, key, five-way and encoder events stay off the host. The touchpad is independent. The test verifies contact and release. Inspect unexpected extra indicators and check for intermittent or bouncing switches separately. If the test cannot start, verify the four entry switches individually in normal mode first.

## Combos

Hold **Space + Enter** and tap **←** or **→** on the left five-way switch to [change the display theme](#display-themes). Keep the four test positions free of conflicting Studio combos.

## Macros

The default keymap has no ZMK macros.

## Layer diagrams

**▽** passes through to the next active layer below. **—** disables a position. The arrows below the keys show clockwise and counterclockwise encoder actions.

<a name="layer-0"></a>

### 0 · QWERTY

![QWERTY](docs/keymap/layer-0.svg)

<a name="layer-1"></a>

### 1 · Lower

![Lower](docs/keymap/layer-1.svg)

<a name="layer-2"></a>

### 2 · Raise

![Raise](docs/keymap/layer-2.svg)

<a name="layer-3"></a>

### 3 · Adjust

![Adjust](docs/keymap/layer-3.svg)

<a name="layer-4"></a>

### 4 · Reserved 4

![Reserved 4](docs/keymap/layer-4.svg)

<a name="layer-5"></a>

### 5 · Reserved 5

![Reserved 5](docs/keymap/layer-5.svg)

<a name="layer-6"></a>

### 6 · Reserved 6

![Reserved 6](docs/keymap/layer-6.svg)

<a name="layer-7"></a>

### 7 · Reserved 7

![Reserved 7](docs/keymap/layer-7.svg)

## Editing with Studio

Use the right full image and a USB data cable. If you temporarily selected Bluetooth, hold **Adjust** and tap **6** to return to USB. Open one editor at a time, select the keyboard's serial port and save before disconnecting. The right half stores changes for both sides. Editing is unlocked by default, so grant access only to trusted apps.

- [ZMK Studio](https://zmk.studio/) and [DYA Studio Keymap](https://studio.dya.cormoran.works/keymap) share the same 60 positions and eight default layers, including the five-way switch and encoder press.
- Use DYA for up to eight runtime combos, eight macros, sixteen tap dances and separate clockwise and counterclockwise actions per layer. Macro storage is shared. Edit these actions in DYA even if another client shows only a behavior ID.
- The theme and factory shortcuts use physical switch positions. Avoid assigning conflicting DYA combos to those positions.

The firmware uses a pinned cormoran ZMK revision with custom Studio RPC support. The right half hosts both editors.

A routine firmware update preserves saved bindings. To restore the compiled defaults, use **Restore Stock Settings** in ZMK Studio. Use the settings-reset UF2 only when you also intend to clear Bluetooth bonds and other saved settings.

## Standby and deep sleep

- After **30 seconds** without input on either connected half, both animations stop. The displays keep their static image, RGB switches off temporarily, and Bluetooth stays connected.
- After **3 hours** without input, the right half enters deep sleep on battery power. Each half clears its screen if installed and cuts peripheral power before sleeping. After the split link drops, the left half allows about five seconds for reconnection and sleeps once its own inactivity timer has also expired.
- Press a key on the right half first. If the left half is also asleep, press a key on that half too, then wait for Bluetooth to reconnect. The right half stays awake on USB power, and the left half stays awake while connected to it.

## Pins, power and validation

See [hardware and wiring](docs/hardware.md).

TPS43 FPC pinout is checked against the supplied DigiKey/Azoteq **v1.06, page 7**. NRST is NC; the pinned driver supports an omitted reset GPIO. Check module-side I2C pull-ups before assembly; if absent, add suitable pull-ups. Match cable pin numbers and contact orientation at both ends.

The build checks matrix dimensions, contact counts, keymap layers and important pin assignments. Passing CI validates compilation and those contracts; physical key direction, touch orientation, I2C pull-ups, supply load and powered-off current still require testing on the assembled keyboard.

## Dependencies

ZMK and Zephyr remain pinned to the previously building revisions. The [vendored TPS43 driver](drivers/tps43/README.md) uses the Sofle Mod gesture tuning and includes the cold-boot RDY interrupt fix.

GitHub Actions checks the TPS43 driver, verifies all 720 artwork frames and tests the theme gesture, factory counters and both matrix displays before building the three UF2 files.
