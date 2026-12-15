# CYD-JK-BMS-Display-BLE

A wireless display for a [JK BMS](https://www.jkbms.com/) or JK active balancer, built on the
[Cheap Yellow Display](https://github.com/witnessmenow/ESP32-Cheap-Yellow-Display) (ESP32-2432S028R) or the
[Freenove FNK0104](https://github.com/Freenove/Freenove_ESP32_S3_Display) (2.8" ESP32-S3 display).
It connects over Bluetooth LE and shows what the JK phone app shows, without the phone.

Written in C++ on **ESP-IDF** with a pure **LVGL 9** UI. No Arduino, TFT_eSPI or touchscreen libraries:
the ILI9341 runs through ESP-IDF's `esp_lcd`, the touch controller (XPT2046 or FT6336) is read directly, and
Bluetooth uses ESP-IDF's NimBLE.

## Boards

| | Cheap Yellow Display | Freenove FNK0104 |
|---|---|---|
| Chip | ESP32, 4 MB flash | ESP32-S3, 16 MB flash, 8 MB PSRAM |
| Display | 2.8" ILI9341, 320 x 240 | 2.8" ILI9341, 320 x 240 |
| Touch | XPT2046, resistive | FT6336, capacitive |
| USB | CH340 serial chip; some boards need **BOOT** held to upload | The S3's own USB: uploads need no buttons |
| Build env | `cyd` | `fnk0104` |

Both run the same firmware with the same screens; the board is picked at build time.

Originally based on [peff74/Arduino-jk-bms](https://github.com/peff74/Arduino-jk-bms).

| Overview | Device |
|---|---|
| ![Overview](doc/screenshots/overview.png) | ![Device](doc/screenshots/device.png) |
| **Cells** | **Wire resistance** |
| ![Cells](doc/screenshots/cells.png) | ![Wire resistance](doc/screenshots/resistance.png) |
| **Settings** | **Editing a setting** |
| ![Settings](doc/screenshots/settings.png) | ![Editing a setting](doc/screenshots/editor.png) |
| **Device picker** | |
| ![Device picker](doc/screenshots/picker.png) | |

*A JK_B2A16S balancer, 16 cells. Captured with the `shot` console command.*

## Features

- **Pick the device on screen.** On first boot the display scans and lists the JK devices nearby with their
  signal strength. Tap one to save and connect; it reconnects on every boot. No MAC addresses in the code.
- **Swipe between pages** (dots at the bottom show where you are):
  - **Overview**
    - BMS: state-of-charge ring, Charging / Discharging / Idle, Ah left, voltage, current, power
    - Balancer: balance current ring (against the max balance current), Balancing / Waiting / Off,
      trigger delta, pack voltage, cell delta, average cell voltage
  - **Device**: model, hardware / software version, protocol, the balancing settings, uptime
    (plus temperatures, cycles and switches on a BMS), and a **Change** button to pick another device.
    Tap the Balancing card to open **Settings**: rename the device, switch balancing on or off, and
    change start voltage, trigger delta, max balance current, cell count and power off voltage.
    Each change is read back from the device, so you see whether it took it.
  - **Cells**: lowest / highest cell, delta and average on top, a tile per cell below with a level bar.
    The lowest cell is blue, the highest red. The grid sizes itself to the cell count (up to 32).
  - **Wire resistance**: the balance lead resistance of each cell in milliohms, highest in red.
- **Status bar** with the device name and a connection dot (green: data, amber: connecting).
  Hold it to open the device picker.
- **JK BMS and JK active balancers.** The frame layout is detected automatically:
  - `JK02_32S`: newer BMS (hardware >= 11), e.g. JK-B1A8S10P, JK-PB series
  - `JK02_24S`: older BMS (hardware < 11) and JK02 balancers
  - `JK04`: older balancers, e.g. JK-B1A16S (hw 8.x). Cell voltages, wire resistances, balance current
    and state, and the balancing settings are decoded (verified against the JK app).
- **Serial console** (115200 baud) for debugging without touching the screen.

A JK device takes one connection at a time and doesn't advertise while the JK app is connected to it,
so close the app first.

## Installing

Ready-made firmware for both boards is on the [Releases](https://github.com/Giddy-Up224/CYD-JK-BMS-Display-BLE/releases)
page: one `.bin` per board, written at offset `0x0` with esptool or the
[browser flasher](https://espressif.github.io/esptool-js/). Each release lists the steps.

To build it yourself, see below.

## Building

Install [PlatformIO](https://platformio.org/) (the VS Code extension or the CLI), then:

```bash
# Cheap Yellow Display
pio run -e cyd -t upload --upload-port COM42   # your port here
# Freenove FNK0104
pio run -e fnk0104 -t upload --upload-port COM43  # your port here

pio device monitor -b 115200 -p COM42
```

The first build downloads ESP-IDF, LVGL and the ILI9341 driver (ESP-IDF component manager), so it takes
a few minutes.

On the FNK0104 the console is on the same USB-C port as the upload. The CYD's console is on its CH340
serial chip.

Some CYDs don't enter the bootloader on their own. If the upload fails with *Wrong boot mode*, hold
**BOOT**, start the upload again, and release **BOOT** once the upload has started.

**ESP-IDF version:** the project is pinned to `espressif32@6.9.0` (ESP-IDF 5.3.1) for both boards. With
ESP-IDF 5.5.3 every BLE connection on the ESP32 dropped with a supervision timeout about 4 seconds after
connecting. Re-test a live connection before moving to a newer platform. After changing it, delete
`managed_components/` and the `sdkconfig.<env>` files.

ESP-IDF settings for both boards are in `sdkconfig.defaults`, the chip-specific ones in
`sdkconfig.defaults.esp32` (CYD) and `sdkconfig.defaults.esp32s3` (FNK0104). The component versions are
locked per chip in `dependencies.lock.esp32` and `dependencies.lock.esp32s3`.

**Releases** are built by GitHub Actions (`.github/workflows/release.yml`), which also builds both boards
on every push and pull request. To publish one, set `PROJECT_VER` in `CMakeLists.txt`, commit, then
`git tag -a v1.1.0 -m "Short title"` and `git push origin v1.1.0`. The tag must match `PROJECT_VER`.

Other build environments:

- `cyd_nodisplay`: Bluetooth and console only, display and backlight off (for radio debugging)

### Screen orientation, other panels

Each board's pins and display settings are in `src/board/board.h`. Set `LCD_MIRROR_X` and `LCD_MIRROR_Y`
both to `true` to turn the picture by 180 degrees (then flip the touch to match: `TOUCH_RAW_*` limits on
the CYD, `TOUCH_INVERT_*` on the FNK0104). Some newer CYDs have an ST7789 panel that needs
`LCD_INVERT true`. If touches land mirrored on a CYD, swap the matching pair of `TOUCH_RAW_*` limits.

## Serial console

Commands run when the line ends: set your serial monitor to send CR, LF or both.

| Command | |
|---|---|
| `status` | Device, link state, protocol, every cell, settings |
| `scan` | Open the device picker and scan |
| `found` | JK devices seen by the scan |
| `select <n>` / `select <mac>` | Save and connect to a device (index from `found`, or its MAC) |
| `cancel` | Leave the picker |
| `forget` | Forget the saved device |
| `dump` | Raw device info, settings and cell info frames in hex (for decoding new devices) |
| `set` / `set <key> <value>` | List the writable settings with their values, or write one (read back after) |
| `rename <name>` | Rename the device (1-13 characters) |
| `wreg <reg> <len> <value>` | Write a raw register (hex); a value with a `.` is sent as a float |
| `page <n>` | Show page 0-3 (Overview, Device, Cells, Wire resistance) |
| `settings` | Open the Settings screen |
| `tap <x> <y> [ms]` / `swipe <x1> <y1> <x2> <y2> [ms]` | Press or drag on the screen |
| `shot [name]` | Print the screen over serial; `tools/shots.py <log> <dir>` turns it into a PNG |

## Code layout

| Path | |
|---|---|
| `src/board/board.h` | Each board's pins, display and touch settings |
| `src/display/` | ILI9341 over `esp_lcd`, XPT2046 and FT6336 touch, LVGL task and lock |
| `src/jk/jk_proto.*` | JK frame assembly, checksum, layout detection and decoding (no BLE code) |
| `src/ble/jk_ble.*` | NimBLE central: scan, connect, FFE0/FFE1 discovery, reconnect |
| `src/bms/bms_data.*` | Latest decoded state, shared between the BLE and UI tasks |
| `src/ui/` | Pages, device picker, status bar |
| `src/console/` | Serial commands |
| `src/prefs/` | Saved device in NVS |

JK devices are recognised in the scan by their manufacturer data (it ends with the device's own MAC
address), a name starting with `JK`, or the `FFE0` service.

## Ideas

- Screen dimming with the onboard light sensor, screen timeout
- Voltage based SOC as a cross-check of the BMS's own
- Changing settings from the display

## Help

If you have any questions or simply want to share how you've used this repo, please head over to
[Discussions](https://github.com/Giddy-Up224/CYD-JK-BMS-Display-BLE/discussions/1) where you can introduce
yourself and post your project in the
[show and tell](https://github.com/Giddy-Up224/CYD-JK-BMS-Display-BLE/discussions/categories/show-and-tell)
channel.

## Credits

Thanks to [@peff74](https://github.com/peff74/), FINALLY a solution that actually has the backend working
out of the box!
