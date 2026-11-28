# FRANK-SNES Olimex RP2350PC — Firmware v1.08-olimex

Firmware HW-validat pentru placa **Olimex RP2350PC (Rev.A1)**: HDMI funcțional
(rework PIO cu lane-uri neregulate + fix R/G per-board), PSRAM 8 MB pe GP8,
card SD pe spi1, gamepad/tastatură USB HID cu **wizard de calibrare**, sunet
**ES8311 pe jack** (I2S) și consola UART GP0.

## Fișier

`frank-snes-olimex.uf2` = `frank-snes.uf2` din `build-snes-2`
(BOARD_VARIANT=OLIMEX, CPU 504 MHz, PSRAM 166 MHz, USB HID, consolă UART GP0)

SHA-256:
`533fbf5780b8892f0dfa316a6729af6bca990be63043398c90dc1664e35b439e`

## Config placă (Rev.A1, RP2350B QFN-80)

- HDMI: PIO **`out pins, 8`** pe pins 12..19, **fără side-set** — clock-ul
  e încapsulat în fluxul de date (biții 2/3). Lane-uri **D0=12/13,
  CK=14/15 (în mijloc!), D2=16/17, D1=18/19** (fereastra serializatorului =
  bit0→pin12 ... bit7→pin19); `invert_diffpairs=0` (altfel culorile ies
  complementare — roșu → cyan)
- HDMI culori: **fix R/G per-board** — pe RP2350PC, ordinea câmpurilor TMDS
  roșu/verde e inversată față de M1/M2: extracție încrucișată (bG=dataR,
  bR=dataG), astfel încât datele RED ajung pe lane-ul D2 (biții 4/5) și
  GREEN pe lane-ul D1 (biții 6/7); simbol-2 re-pack cu mască de inversare
  pentru DC balance (mirror-ul măștii XOR 64-bit upstream)
- PSRAM: 8 MB APS6404L pe QMI **CS1 = GPIO8** (fixat — siliciul e RP2350B, dar
  PSRAM-ul NU e pe GP47; fix înainte de auto-detectarea pachetului)
- SD: **spi1** — CS=9, SCK=10, MOSI=11, MISO=24 (GPIO22 = LDO codec, nu DAT3!)
- NES/SNES pad: **off** (header inexistent; GPIO9 = CS-ul SD, GPIO0/1 =
  UEXT1 UART) — răspuns de stubs, ca pe C2
- Gamepad/tastatură: **USB HID** (TinyUSB host, controller nativ RP2350) —
  singura cale de input; **wizard gamepad**: calibrare A/B pentru pad-uri
  necunoscute, profil salvat pe SD în `/snes/gamepads/VID_PID.txt`
- Audio: **ES8311 pe jack** — I2S **32040 Hz** (BCLK = 32 × fs =
  1.025.280 Hz), codec init bare-metal pe I2C (addr 0x18, SDA=GP32,
  SCL=GP33, LDO enable=GP22), **REG02=0x18** (pre-div 1, multiplicator
  8x = 256 × fs), **LRCK swapat**: GP29=LRCK sub GP30=BCK → varianta PIO
  `audio_i2s_lrck_low` (side-set bit0=LRCK, bit1=BCK)
- Consolă debug: **UART GP0 @ 115200** (GP0/GP1 = UEXT1), activată explicit
  pentru BOARD_OLIMEX (`stdio_init_all` în main.c); PS/2 never initialized

## Flash

BOOT1 + RESET → **RPI-RP2** → copiază `frank-snes-olimex.uf2`. Placa
repornește: HDMI → selectorul de ROM-uri FRANK-SNES.

## Necesar pe cardul SD (FAT32)

- Folderul `snes/` cu ROM-urile SNES (`*.smc` / `*.sfc` / `*.fig`) descărcate
  separat de utilizator — **datele de joc NU sunt incluse în acest repo /
  release** (© Nintendo și publisheri; metadata.zip-ul upstream — descrieri
  și cover-art de jocuri comerciale — a fost de asemenea exclus). Minim
  homebrew legal: **Super Boss Gaiden** etc.
- (opțional) Folderul `snes/gamepads/` — wizard-ul de calibrare salvează aici
  profilurile A/B ale pad-urilor necunoscute (`VID_PID.txt`)

## Controale

- **F12** — meniul Settings
- **F11** — înapoi la selector
- **Select+Start+A** — Settings (din gamepad)
- **Select+Start** — comută file browser ↔ carousel
- **TAB** — carousel ↔ browser (în selector)
- În browser: **A** = open, **B** = back
- În joc: butoanele SNES standard (A/B/X/Y, L/R, D-pad, Select/Start)

## Build (comanda exactă)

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

Rezultat: `build-snes-2/frank-snes.uf2`. Valide pe placă: **504/166**.
`BOARD_VARIANT=OLIMEX` forțează `PICO_BOARD=olimex_rp2350pc`,
`USB_HID_ENABLED=ON` și excluderea driverelor nespad/ps2/ps2kbd. Alternativ:
`./build.sh OLIMEX`.

## Credits

- Cod sursă & portare: [rh1tech/frank-snes](https://github.com/rh1tech/frank-snes)
  (Mikhail Matveev) & DnCraptor; suport Olimex RP2350PC: HDMI rework
  (lane-uri neregulate + fix R/G), PSRAM GP8, SD spi1, USB HID + wizard
  gamepad, ES8311 jack audio
- **Snes9x** — echipa Snes9x (baza emulatorului; licență proprie, vezi
  sursele din `src/snes9x/`)
- FatFs — ChaN (BSD); FatFs filesystem driver folosit pentru cardul SD
