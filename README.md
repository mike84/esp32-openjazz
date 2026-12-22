# OpenJazz for ESP32-S3

Play Jazz Jackrabbit Episode 1 from a microSD card using [OpenJazz](https://github.com/AlisterT/openjazz). This standalone ESP-IDF application boots straight into the first level on Normal. It draws the original 320 × 200 playfield centred on a 320 × 240 landscape display and mixes PSM music and sound effects at 22,050 Hz.

**Bring your own extracted DOS game files.** No game data comes with this project. The port supports single-player gameplay and pause. It skips the desktop menus and does not include multiplayer, persistent saves, a launcher or a touchscreen controller.

The original cabinet version ran on a Freenove ESP32-S3. The standalone profiles below have been cross-compiled with ESP-IDF 5.3.5. They still need a physical playtest. Please include your board model, pin configuration and serial log when reporting an issue.

## Pick a profile

Use a dual-core ESP32-S3 with at least 4 MiB flash, 8 MiB octal PSRAM and a 320 × 240 SPI ILI9341 display. The default setup assumes 80 MHz octal PSRAM. A common module configuration is N16R8.

| Build option | Display and storage | Input | Audio |
| --- | --- | --- | --- |
| `freenove` (default) | FNK0104B 2.8-inch, onboard one-bit SDMMC | External MCP23017 over I²C | Onboard ES8311 |
| `generic` | Separate SPI TFT and SPI microSD buses | Direct active-low GPIO buttons | I²S amp such as MAX98357A |

**Check [main/pins.h](main/pins.h) against your schematic before connecting or flashing.** The generic mapping is an example. Boards with RGB parallel, QSPI or different panel controllers require a matching driver. Changing pin numbers alone cannot adapt those buses.

## Set up the card

1. Use a FAT32 microSD card. Create `roms/jazz` at its root.
2. Copy the **contents** of your extracted game directory there, including all levels, fonts, sprites, scenes, PSM music and SOUNDS.000. The first file should be accessible as `/roms/jazz/LEVEL0.000`. Avoid an extra directory level or an unopened ZIP.
3. After cloning, optionally check the startup files on your PC with `python check_data.py E:/roms/jazz`. Replace the path with the actual folder. This read-only check inspects the sample index and reports missing startup files. It cannot verify every level.
4. Insert the card before powering up. The firmware does not format a card on failure.

## Build and flash

Install Git and [ESP-IDF v5.3.5 for ESP32-S3](https://docs.espressif.com/projects/esp-idf/en/v5.3.5/esp32s3/get-started/index.html). Open an activated ESP-IDF terminal with Python 3.11 available. A short checkout path is helpful on Windows.

```sh
git clone https://github.com/mike84/esp32-openjazz.git
cd esp32-openjazz
python prepare.py
idf.py -DOJ_BOARD=freenove build
```

For direct buttons, SPI storage and an external I²S amplifier, substitute this build command after editing the pins.

```sh
idf.py -DOJ_BOARD=generic build
```

The board selection is cached in the build directory. Pass it explicitly when switching. The target is set to esp32s3 in CMake. Use `idf.py menuconfig` for module-specific flash, PSRAM and console options. The default image uses a 4 MiB flash layout even on a larger module.

**Flash only to a board you intend to dedicate to this app.** This writes a bootloader, partition table and application. It will replace an existing launcher layout and can invalidate stored data. Back up anything important first. Do not flash this over a working multi-game cabinet.

```sh
idf.py -p COM3 flash monitor
```

Replace COM3 with your board's port, for example `/dev/ttyACM0`. Close other serial monitors. On boards without automatic boot control, hold BOOT while tapping RESET, then release BOOT to enter download mode. Use Ctrl+] to exit the monitor. If your USB connection is native USB rather than a UART bridge, select the USB Serial/JTAG console in menuconfig if necessary.

## Wiring

All numbers below are GPIO numbers. Check the actual module for conflicts with PSRAM, flash, strapping pins, serial interfaces and built-in peripherals. Use 3.3 V logic, a common ground, and suitable power for your display and amplifier. Use a display breakout with its own backlight driver if a GPIO cannot drive its backlight directly.

| Signal | Freenove | Generic example |
| --- | --- | --- |
| TFT SCLK, MOSI, CS | 12, 11, 10 | 12, 11, 10 |
| TFT D/C, backlight | 46, 45 | 13, 21 |
| TFT reset | Hardware reset | Hardware reset or assign LCD_RESET |
| microSD CLK, CMD/MOSI, D0/MISO | 38, 40, 39 | 38, 40, 39 |
| microSD CS | Unused | 41 |
| I²C SDA, SCL | 16, 15 | Unused |
| I²S BCLK, WS/LRCLK, data out | 5, 7, 8 | 5, 7, 8 |
| Codec MCLK, amp enable | 4, 1 active low | Unused |

The display uses SPI2 with write-only data. The generic microSD socket uses SPI3. Use a socket with the [required SD pull-ups](https://docs.espressif.com/projects/esp-idf/en/v5.3.5/esp32s3/api-reference/peripherals/sd_pullup_requirements.html). For a silent build set ENABLE_AUDIO to 0 in the selected profile. For direct I²S the amp handles conversion and speaker drive.

### Buttons

Use normally open switches between each input and GND. Internal pull-ups are enabled. For the Freenove profile use an MCP23017 at 0x20, address pins low, RESET high, on the same 3.3 V bus as the ES8311 at 0x18. The expander pin names below refer to its two 8-bit ports.

| Action | MCP23017 | Generic GPIO |
| --- | --- | --- |
| Up / down / left / right | A3 / A1 / A4 / A5 | 1 / 2 / 16 / 17 |
| A · jump, swim, confirm | B0 | 4 |
| B · fire, cancel | A7 | 9 |
| Start · pause / resume | A6 | 18 |
| Volume · cycle off, low, normal, high | A2 | 14 |
| L · next weapon | B1 | 15 |
| R · alternate fire | B2 | Optional |
| Restart game | A0 | Board RESET |

Hold Volume and press A to change weapons or B to send Escape. Tap Volume alone to cycle levels. The short overlay shows the selected level, with red for mute. For unused direct buttons set the corresponding entry in BUTTON_PINS to -1.

## Troubleshooting

| Symptom | First check |
| --- | --- |
| Red screen | Serial log for SD mount failure or missing MCP23017 |
| Amber screen | Extracted game directory, missing files and the OpenJazz error in the log |
| Black screen | PSRAM startup, TFT reset, backlight polarity, SPI pins and power |
| Mirrored or inverted display | Adjust LCD_MADCTL and LCD_INVERT for your panel |
| Corrupt lines | Try LCD_HZ at 20000000 with short SPI wiring |
| No audio | Volume, ENABLE_AUDIO, I²S routing, amp enable and the ES8311 address |

## Source and licensing

[prepare.py](prepare.py) retrieves the pinned [OpenJazz revision](https://github.com/AlisterT/openjazz/tree/a1626f4edd4a7af72c54103021790c56d8ecfced) and prepares a separate engine tree under `.deps/`. Reuse a clean checkout at that revision with `python prepare.py --source /path/to/openjazz`. Make persistent port changes in this repository. The staging script regenerates the adapted files.

[main/board.c](main/board.c) handles display transfer, input, storage and I²S. [main/display.cpp](main/display.cpp) implements indexed surfaces, and [main/sound.cpp](main/sound.cpp) mixes effects and libxmp music on the second core. [main/game.cpp](main/game.cpp) handles the single-player entry point and input bindings.

See [LICENSE](LICENSE) and [NOTICE.md](NOTICE.md) for licensing and upstream credits.
