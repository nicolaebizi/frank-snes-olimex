# FRANK-SNES Olimex RP2350PC — Firmware v1.08-olimex

Hardware-validated firmware for the **Olimex RP2350PC (Rev.A1)** board: working
HDMI (PIO rework with irregular lanes + per-board R/G swap fix), 8 MB PSRAM on
GP8, SD card on spi1, USB HID gamepad/keyboard with a **calibration wizard**,
**ES8311 jack audio** (I2S) and the UART console on GP0.

## File

`frank-snes-olimex.uf2` = `frank-snes.uf2` from `build-snes-2`
(BOARD_VARIANT=OLIMEX, CPU 504 MHz, PSRAM 166 MHz, USB HID, UART console GP0)

SHA-256:
`533fbf5780b8892f0dfa316a6729af6bca990be63043398c90dc1664e35b439e`

## Board configuration (Rev.A1, RP2350B QFN-80)

- HDMI: PIO **`out pins, 8`** on pins 12..19, **no side-set** — the clock is
  embedded in the data stream (bits 2/3). Irregular lanes **D0=12/13,
  CK=14/15 (in the middle!), D2=16/17, D1=18/19** (serializer window =
  bit0→pin12 ... bit7→pin19); `invert_diffpairs=0` (otherwise colors come
  out complemented — red → cyan)
- HDMI colors: **per-board R/G swap fix** — on the RP2350PC the TMDS
  red/green field order is reversed vs M1/M2: crossed extraction
  (bG=dataR, bR=dataG), so RED data lands on the D2 lane (bits 4/5) and
  GREEN on the D1 lane (bits 6/7); symbol-2 re-pack with an inversion mask
  for DC balance (mirroring the upstream 64-bit XOR mask)
- PSRAM: 8 MB APS6404L on QMI **CS1 = GPIO8** (hard-wired — the silicon is
  RP2350B, but the PSRAM is NOT on GP47; fixed before package auto-detect)
- SD: **spi1** — CS=9, SCK=10, MOSI=11, MISO=24 (GPIO22 = codec LDO, not DAT3!)
- NES/SNES pad: **off** (no header on this board; GPIO9 = SD CS, GPIO0/1 =
  UEXT1 UART) — answered by stubs, same as C2
- Gamepad/keyboard: **USB HID** (TinyUSB host, RP2350 native controller) —
  the only input path; **gamepad wizard**: A/B calibration for unknown pads,
  profile saved to SD under `/snes/gamepads/VID_PID.txt`
- Audio: **ES8311 on the jack** — I2S **32040 Hz** (BCLK = 32 × fs =
  1,025,280 Hz), bare-metal codec init over I2C (addr 0x18, SDA=GP32,
  SCL=GP33, LDO enable=GP22), **REG02=0x18** (pre-div 1, 8x multiplier =
  256 × fs), **swapped LRCK**: GP29=LRCK below GP30=BCK → the
  `audio_i2s_lrck_low` PIO variant (side-set bit0=LRCK, bit1=BCK)
- Debug console: **UART GP0 @ 115200** (GP0/GP1 = UEXT1), explicitly enabled
  for BOARD_OLIMEX (`stdio_init_all` in main.c); PS/2 never initialized

## Flash

BOOT1 + RESET → **RPI-RP2** → copy `frank-snes-olimex.uf2`. The board
reboots: HDMI → the FRANK-SNES ROM selector.

## Required on the SD card (FAT32)

- A `snes/` folder with SNES ROM images (`*.smc` / `*.sfc` / `*.fig`)
  downloaded separately by the user — **game data is NOT included in this
  repo / release** (© Nintendo and the publishers; the upstream
  metadata.zip — commercial-game descriptions and cover-art — was excluded
  as well). At minimum, legal free homebrew: **Super Boss Gaiden** etc.
- (optional) A `snes/gamepads/` folder — the calibration wizard saves the
  A/B profiles of unknown pads there (`VID_PID.txt`)

## Controls

- **F12** — Settings menu
- **F11** — back to the selector
- **Select+Start+A** — Settings (from the gamepad)
- **Select+Start** — toggle file browser ↔ carousel
- **TAB** — carousel ↔ browser (in the selector)
- In the browser: **A** = open, **B** = back
- In-game: standard SNES buttons (A/B/X/Y, L/R, D-pad, Select/Start)

## Build (exact command)

```bash
cmake -DPICO_SDK_PATH=/path/to/pico-sdk \
      -DPICO_PLATFORM=rp2350 \
      -DBOARD_VARIANT=OLIMEX \
      -DCPU_SPEED=504 \
      -DPSRAM_SPEED=166 \
      -DUSB_HID_ENABLED=ON \
      -DCMAKE_BUILD_TYPE=Release \
      -G Ninja -B build-snes-2 -S .
cmake --build build-snes-2 --parallel 6
```

Result: `build-snes-2/frank-snes.uf2`. Board-validated: **504/166**.
`BOARD_VARIANT=OLIMEX` forces `PICO_BOARD=olimex_rp2350pc`,
`USB_HID_ENABLED=ON` and the exclusion of the nespad/ps2/ps2kbd drivers.
Alternatively: `./build.sh OLIMEX`.

## Credits

- Source code & port: [rh1tech/frank-snes](https://github.com/rh1tech/frank-snes)
  (Mikhail Matveev) & DnCraptor; Olimex RP2350PC support: HDMI rework
  (irregular lanes + R/G swap fix), PSRAM GP8, SD spi1, USB HID + gamepad
  wizard, ES8311 jack audio
- **Snes9x** — the Snes9x team (emulator basis; its own license, see the
  sources under `src/snes9x/`)
- FatFs — ChaN (BSD); FatFs filesystem driver used for the SD card
