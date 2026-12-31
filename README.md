# Silakka Mod / Silakka View ZMK configuration

**English** · [简体中文](docs/languages/README.zh-CN.md) · [日本語](docs/languages/README.ja.md) · [Deutsch](docs/languages/README.de.md) · [Français](docs/languages/README.fr.md) · [Español](docs/languages/README.es.md) · [Português (Brasil)](docs/languages/README.pt-BR.md) · [한국어](docs/languages/README.ko.md) · [Italiano](docs/languages/README.it.md) · [Русский](docs/languages/README.ru.md) · [Polski](docs/languages/README.pl.md)

`main` targets **silakka mod R2 (2026-11-07)**. The [original PCB revision](https://github.com/PandaKBLab/silakka-view-zmk-config/tree/b93f7ae96456fd82776aaaebb949a65947f6a399) remains in the history of this branch.

[Default keymap and quick start](#default-keymap) · [Studio editing](#editing-with-studio) · [Download firmware](#download-firmware)

## Hardware and roles

- 54 MX keys: 27 per half. Left five-way switch; right EC11 with push switch.
- nice!nano v2-compatible controllers. Pads 30–33 are unused.
- Right half is the Bluetooth/USB central; left half is the wireless peripheral.
- Left matrix: 5 rows × 7 columns, 32 contacts. Right: 5 × 6, 28 contacts.
- Eight default layers and ZMK Studio over the right USB port. Studio editing is unlocked by default.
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

Hold the **Space + Enter thumb keys together**, then press Left or Right on the left five-way switch to cycle backwards or forwards through the [six paired Color View themes](https://pandakblab.github.io/color-view/): Panda, Orbit, Analog, Eyes, Quest and Meter. After at least 100 ms without typing, press both keys within 60 ms. Release either key to exit. The combo sends neither Space nor Enter, and captured directions do not send arrow keys. Individually, the normal Space, Enter, direction and encoder functions are unchanged. The selected theme is stored on the right and sent to the left when connected. The combo uses the physical thumb keys and arrows and is disabled on the Numpad layer.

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

Flash both halves from the same build. The two 128 × 128 displays default to the paired Panda layout from [Color View Studio](https://pandakblab.github.io/color-view/). The five animated artworks play a six-second loop at 10 frames per second while active; Meter renders a live scale. Each controller stores its own artwork.

- The left header shows the split link and its local battery. The bottom bar shows the active layer number and name. With no link it falls back to the default base layer.
- The right header shows the connected computer output (USB or Bluetooth profile) and the right battery. The bottom bar shows live typing speed in WPM from ZMK, including input from the left.
- A plug means local USB power is present. The board does not report charging current or charger state.

## Default keymap

The factory keymap starts in QWERTY and has eight assigned layers. The diagrams show all 54 switches, the five contacts of the left five-way switch and the right encoder push switch.

### Quick start

| To do this | Press these keys |
| --- | --- |
| Use F1–F12 | Hold the right middle thumb key (Fn) and tap the corresponding top-row position. |
| Enter symbols | Hold Fn and left Q, then tap the symbol position. |
| Move the cursor | Hold Fn and left W. On the right, use I/J/K/L for Up/Left/Down/Right. |
| Use the number pad | Hold Fn and left E, then use the right-hand keypad. |
| Select a Bluetooth profile | Hold Fn and left T, then tap left 1–5. |
| Prefer USB or Bluetooth output | Hold Fn and left T, then tap right 6 for USB or right 7 for Bluetooth. |
| Toggle RGB on an RGB build | Hold Fn and left R, then tap the leftmost home-row key (the QWERTY LCtrl position). |
| Enter or leave Gaming | Hold Fn and tap left G to enter. Tap the right middle thumb key to leave. |

[0 · QWERTY](#layer-0) · [1 · Function](#layer-1) · [2 · Symbols](#layer-2) · [3 · Navigation](#layer-3) · [4 · Numpad](#layer-4) · [5 · Media and RGB](#layer-5) · [6 · Bluetooth and setup](#layer-6) · [7 · Gaming](#layer-7)

Tap the labeled key unless the diagram says `Hold Lx`. Cyan outlines mark layer controls, purple marks RGB bindings and `—` marks an unassigned position. The five-way directions, center press and right encoder push are shown at their physical positions. The arrows below each diagram give the encoder's clockwise and counterclockwise actions.

<a name="layer-0"></a>

### 0 · QWERTY

Active at power-up. The number row and independent modifiers follow the diagram.

![Silakka Mod R2 layer 0 · QWERTY](docs/keymap/layer-0.svg)

<a name="layer-1"></a>

### 1 · Function

Hold the middle of the three right thumb keys (Fn). The function row and editing shortcuts are on this layer.

![Silakka Mod R2 layer 1 · Function](docs/keymap/layer-1.svg)

<a name="layer-2"></a>

### 2 · Symbols

Hold Fn and the left **Q** position. Symbol labels assume a US QWERTY host layout.

![Silakka Mod R2 layer 2 · Symbols](docs/keymap/layer-2.svg)

<a name="layer-3"></a>

### 3 · Navigation

Hold Fn and the left **W** position. On the right, physical **I/J/K/L** send Up/Left/Down/Right.

![Silakka Mod R2 layer 3 · Navigation](docs/keymap/layer-3.svg)

<a name="layer-4"></a>

### 4 · Numpad

Hold Fn and the left **E** position. The right thumb Enter position becomes keypad 0.

![Silakka Mod R2 layer 4 · Numpad](docs/keymap/layer-4.svg)

<a name="layer-5"></a>

### 5 · Media and RGB

Hold Fn and the left **R** position. The six purple keys on the left home row control RGB.

![Silakka Mod R2 layer 5 · Media and RGB](docs/keymap/layer-5.svg)

<a name="layer-6"></a>

### 6 · Bluetooth and setup

Hold Fn and the left **T** position. Left **1–5** select a Bluetooth profile. Physical right **6/7** prefer USB/BLE. Backspace clears the current Bluetooth profile.

![Silakka Mod R2 layer 6 · Bluetooth and setup](docs/keymap/layer-6.svg)

<a name="layer-7"></a>

### 7 · Gaming

Hold Fn and tap the left **G** position to enter. Tap the right middle thumb key to return to QWERTY.

![Silakka Mod R2 layer 7 · Gaming](docs/keymap/layer-7.svg)

## Combos

Hold both thumb keys **Space + Enter** and tap **←** or **→** on the left five-way switch to [change the display theme](#display-themes). Fn still selects layers independently.

## Macros

The default keymap has no ZMK macros.

## Other key behaviors

- On QWERTY, the left five-way sends the four arrow keys and Enter. The right encoder adjusts volume and its push switch toggles mute.
- RGB starts on at **18%** with fresh settings. The solid and color-cycle effects have a 4–25% output range. Saved brightness and on/off choices take precedence. Each connected half running an RGB image saves the on/off choice immediately. Change RGB while both halves are connected to update both. Idle blanking is temporary.

## Editing with Studio

Use the right full image and a USB data cable. If Bluetooth output is selected, hold **Fn + T** and tap **6** to select USB. Open one editor at a time, select the keyboard's serial port and save before disconnecting. The right half stores changes for both sides. Editing is unlocked by default, so grant access only to trusted apps.

- [ZMK Studio](https://zmk.studio/) and [DYA Studio Keymap](https://studio.dya.cormoran.works/keymap) share the same 60 positions and eight default layers, including the five-way switch and encoder press.
- Use DYA for up to eight runtime combos, eight macros, sixteen tap dances and separate clockwise and counterclockwise actions per layer. Macro storage is shared. Edit these actions in DYA even if another client shows only a behavior ID.
- The firmware reserves the physical Space + Enter thumb pair for theme selection. Avoid putting those thumb keys into a second combo. Hold both and tap left or right on the five-way switch. The knob keeps its normal layer action.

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

GitHub Actions checks the TPS43 driver, verifies all 600 artwork frames and tests the theme gesture before building the three UF2 files.
