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
| `core` | Matrix, five-way / encoder; right USB Studio; left-pointer receiver on right |
| `display-rgb` | Core + Color View + independently switched RGB |
| `tps-rgb` | Core + TPS43 + independently switched RGB |
| `full` | Core + Color View + TPS43 + independently switched RGB **on that same half** |

Examples:
- Display on both halves, TPS on right: `left-display-rgb` + `right-full`.
- Display and TPS on left, display on right: `left-full` + `right-display-rgb`.
- Display and TPS on both halves: `left-full` + `right-full`.

Names start with `silakka-mod-`. Flash `settings-reset` to both controllers when migrating from the old PCB/firmware or when clearing pairing/Studio state, then flash the selected left/right images. Resetting settings erases saved keymaps and Bluetooth bonds.

The left TPS sends input through ZMK input-split channel 0; the right TPS is handled locally. The right central includes the receiver even in the non-TPS variants, so the combinations above do not require matching feature suffixes.

## Default keymap

Eight layers are retained: QWERTY, Function, Symbols, Navigation, Numpad, Media/RGB, Bluetooth/Setup and Gaming.

- Right middle thumb key holds Function.
- Function + left Q/W/E/R/T selects Symbols/Navigation/Numpad/Media/Setup.
- Function + left G toggles Gaming; the corresponding thumb key returns to QWERTY.
- Five-way defaults to arrows and Enter; encoder defaults to volume and mute.
- Media/RGB layer: left home-row six keys toggle RGB, dim, brighten, change effect, decrease hue and increase hue.
- RGB starts off after settings reset, with a 15% maximum brightness. Saved RGB settings may override the initial state.
- Studio does not require an unlock key.

## Pins, power and validation

See [hardware and wiring](docs/hardware.md).

TPS43 FPC pinout is checked against the supplied DigiKey/Azoteq **v1.06, page 7**. NRST is NC; the pinned driver supports an omitted reset GPIO. Check module-side I2C pull-ups before assembly; if absent, add suitable pull-ups. Match cable pin numbers and contact orientation at both ends.

The build checks matrix dimensions, contact counts, keymap layers and important pin assignments. Passing CI validates compilation and those contracts; physical key direction, touch orientation, I2C pull-ups, supply load and powered-off current still require testing on the assembled keyboard.

Color View retains the existing dedicated driver/serial-VCOM maintenance. Deep sleep stays disabled while the screen is powered. RGB off does not stop display maintenance.

## Dependencies

ZMK and Zephyr remain pinned to the previously building revisions. TPS support uses [geeksville/zmk_driver_azoteq](https://github.com/geeksville/zmk_driver_azoteq) at `66d510249d139569a4060c35bd78c6a2159f83ed`, with optional reset GPIO, RDY interrupts, taps, drag and two-finger scrolling.

GitHub Actions builds all eight left/right feature combinations plus settings-reset. Firmware sources and build outputs are kept on GitHub.
