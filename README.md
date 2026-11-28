# Silakka Mod / Silakka View ZMK configuration

`main` targets **silakka mod R2 (2026-11-07)**. The original Silakka View PCB firmware is preserved unchanged on [`old`](https://github.com/PandaKBLab/silakka-view-zmk-config/tree/old).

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

Open [Actions](https://github.com/PandaKBLab/silakka-view-zmk-config/actions), select a successful **Build Silakka View** run on `main`, and download its firmware archive.

Pick one image for **each** half according to the modules actually installed:

| Suffix | Enabled hardware |
| --- | --- |
| `core` | Matrix, five-way or encoder. Right also has USB Studio and the left TPS receiver. |
| `rgb` | Core + independently switched RGB. Use `right-rgb` for an RGB-enabled left half when the right has neither optional module. |
| `display-rgb` | Core + Color View + independently switched RGB. |
| `tps-rgb` | Core + TPS43 + independently switched RGB. |
| `full` | Core + Color View + TPS43 + independently switched RGB on the same half. |

| Installed modules | Left image suffix | Right image suffix |
| --- | --- | --- |
| Color View on both, no TPS43 | `left-display-rgb` | `right-display-rgb` |
| Color View on both, TPS43 on right | `left-display-rgb` | `right-full` |
| Color View on both, TPS43 on left | `left-full` | `right-display-rgb` |
| Color View and TPS43 on both | `left-full` | `right-full` |
| Left Color View, right TPS43 | `left-display-rgb` | `right-tps-rgb` |
| Left TPS43, right Color View | `left-tps-rgb` | `right-display-rgb` |
| TPS43 on both, no displays | `left-tps-rgb` | `right-tps-rgb` |
| Left Color View, right with neither module | `left-display-rgb` | `right-rgb` |
| Left TPS43, right with neither module | `left-tps-rgb` | `right-rgb` |
| Left with both modules, right with neither | `left-full` | `right-rgb` |
| Neither module on either half, RGB needed | `left-rgb` if fitted, otherwise `left-core` | `right-rgb` |
| Neither module on either half, no RGB | `left-core` | `right-core` |

File names start with `silakka-mod-` and end in `.uf2`. You can use `right-rgb` with the right LEDs unpopulated. It enables ZMK's split RGB commands for the left strip and also drives the right strip when fitted. All right images with `rgb` or `full` enable those commands. Select the image for each side independently using the table.

For routine updates, flash the two selected images. Flash `silakka-mod-settings-reset.uf2` to both controllers first when migrating from the original PCB/firmware or when clearing pairing and Studio state. Resetting settings erases saved keymaps and Bluetooth bonds.

The left TPS sends input through ZMK input-split channel 0; the right TPS is handled locally. The right central includes the receiver even in the non-TPS variants, so the combinations above do not require matching feature suffixes.

## Full firmware and optional hardware

For a pair with displays and RGB, use `silakka-mod-left-full.uf2` and `silakka-mod-right-full.uf2`. Either half can leave its TPS43 connector empty. The touchpad workqueue probes the module in the background during keyboard, Bluetooth and display startup. After the bounded probe, an absent module is idle until the next boot. Connect or disconnect the module with power removed.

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

## Color View key preview

The two 180° Color View screens use the [Sofle Mod RGB3 theme](https://github.com/PandaKBLab/sofle-mod-zmk-config/tree/461ce032c9c7eb1d5f4268fb8093005567d55d77/src/ui). The header follows the local status convention of [Helix View](https://github.com/PandaKBLab/Helix-view-zmk-config/tree/d4b8175624762980d8be9681b02add284e927a5d/src). The left shows its link to the right and its local battery. The right shows the selected host connection (USB, the active Bluetooth profile or off) and its local battery. The left shows the cat animation and five-way controls. The right shows the bee animation and encoder controls. The left cat reacts to presses from either half. Right-hand presses are sent as a counter on the display link, so short taps still trigger a stroke. Modifiers and lock indicators appear above the key grid.

Each half draws its own 27 keys using the physical layout shared with Studio. Pressed keys and controls are yellow and release returns them to white. The labels reflect the active layer, including transparent fall-through and Studio changes. The right sends live left-hand labels over the split link. When the link is unavailable, the left can still show its base layout and respond to its local keys. Update both halves to enable right-hand cat activity.

## Default keymap

Eight layers are retained: QWERTY, Function, Symbols, Navigation, Numpad, Media/RGB, Bluetooth/Setup and Gaming.

- Right middle thumb key holds Function.
- Function + left Q/W/E/R/T selects Symbols/Navigation/Numpad/Media/Setup.
- Function + left G toggles Gaming; the corresponding thumb key returns to QWERTY.
- Five-way defaults to arrows and Enter; encoder defaults to volume and mute.
- Media/RGB layer: left home-row six keys toggle RGB, dim, brighten, change effect, decrease hue and increase hue.
- Fresh settings default to RGB on at 25% output brightness. The solid and color-cycle effects use a 4–25% output range so older low settings remain visible. Existing saved brightness levels and on/off choices are preserved. Hold the right middle thumb key (Fn) and left R together, then press the leftmost home-row key (Ctrl on QWERTY) to toggle RGB.
- The RGB on/off choice is written immediately on each connected half that runs an RGB image. On boot, each half loads its saved choice before powering its LEDs. Idle blanking is temporary and does not change the saved choice. Change RGB while both halves are connected to update both.
- Studio does not require an unlock key.

## Pins, power and validation

See [hardware and wiring](docs/hardware.md).

TPS43 FPC pinout is checked against the supplied DigiKey/Azoteq **v1.06, page 7**. NRST is NC; the pinned driver supports an omitted reset GPIO. Check module-side I2C pull-ups before assembly; if absent, add suitable pull-ups. Match cable pin numbers and contact orientation at both ends.

The build checks matrix dimensions, contact counts, keymap layers and important pin assignments. Passing CI validates compilation and those contracts; physical key direction, touch orientation, I2C pull-ups, supply load and powered-off current still require testing on the assembled keyboard.

Color View retains the existing dedicated driver/serial-VCOM maintenance. Deep sleep stays disabled while the screen is powered. RGB off does not stop display maintenance.

## Dependencies

ZMK and Zephyr remain pinned to the previously building revisions. The [vendored TPS43 driver](drivers/tps43/README.md) uses the Sofle Mod gesture tuning and includes the cold-boot RDY interrupt fix.

GitHub Actions builds all ten left/right images plus settings-reset. Firmware sources and build outputs are kept on GitHub.
