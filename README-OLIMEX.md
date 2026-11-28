# FRANK-SNES pentru Olimex RP2350PC (Rev.A1) / FRANK-SNES for Olimex RP2350PC (Rev.A1)

Port al **frank-snes** (emulator Nintendo SNES/Super Famicom pe RP2350, bazat pe
**Snes9x**) pe placa **Olimex RP2350PC** — HW-validat: HDMI funcțional (rework
PIO, lane-uri neregulate + fix R/G per-board), PSRAM 8 MB pe GP8, card SD pe
spi1, gamepad/tastatură USB HID cu **wizard de calibrare**, sunet **ES8311 pe
jack** (I2S), cu test hardware de utilizator.

A port of **frank-snes** (Nintendo SNES/Super Famicom emulator on RP2350,
based on **Snes9x**) to the **Olimex RP2350PC** board — hardware-validated:
working HDMI (PIO rework, irregular lanes + per-board R/G swap fix), 8 MB
PSRAM on GP8, SD card on spi1, USB HID gamepad/keyboard with a **calibration
wizard**, and **ES8311 jack audio** (I2S), with user hardware testing.

Upstream: [github.com/rh1tech/frank-snes](https://github.com/rh1tech/frank-snes) ·
Official: **[frank.rh1.tech](https://frank.rh1.tech/)**

---

## Configurare hardware / Hardware configuration

| Subsistem | Detalii |
|---|---|
| MCU | **RP2350B (QFN-80)**, flash 16 MB, **CPU 504 MHz / PSRAM 166 MHz** |
| HDMI | PIO rework: **`out pins, 8`** pe fereastra continuă 12..19, **fără side-set** — ordine neregulată de lane-uri: **D0=12/13, CK=14/15 (în câmp, biții 2/3), D2=16/17, D1=18/19**, `invert_diffpairs=0` |
| HDMI culori | **Fix R/G per-board**: extracție încrucișată a câmpurilor TMDS roșu/verde (datele RED pe lane-ul D2, GREEN pe lane-ul D1) + re-pack simbol-2 pentru DC balance — altfel canalele R/G ies inversate pe RP2350PC |
| PSRAM | 8 MB **APS6404L pe QMI CS1 = GPIO8** — placă fixată; NOTĂ: siliciul e RP2350B, dar PSRAM-ul NU e pe GP47 (auto-detect package greșit aici, fix înainte de detectare) |
| SD | **spi1**: CS=9, SCK=10, MOSI=11, MISO=24 (netlist Rev.A1; wiring-ul upstream PC CLK=6/CMD=7/D0=4/D3=22 era greșit — GPIO22 = LDO codec) |
| NES/SNES pad | **dezactivat** (header inexistent pe placă; GPIO9 = CS-ul SD, GPIO0/1 = UEXT1 UART) |
| Gamepad/tastatură | **USB HID** — TinyUSB host pe USB-ul nativ al plăcii; PS/2 off (GPIO0/1 = UEXT1 UART). **Wizard gamepad**: calibrare A/B pentru pad-uri necunoscute, profiluri salvate pe SD în `/snes/gamepads/VID_PID.txt` |
| Audio | **ES8311 pe jack** — I2S **32040 Hz**, codec init I2C (addr 0x18, SDA=GP32, SCL=GP33, LDO=GP22), REG02=0x18, **LRCK swapat** (GP29=LRCK sub GP30=BCK → variantă PIO `audio_i2s_lrck_low`) |
| Consolă UART | **GP0 @ 115200** — stdio UART activat explicit pentru BOARD_OLIMEX (GP0/GP1 = UEXT1) |

## Wizard gamepad / gamepad wizard

**Română:** Pad-urile USB necunoscute (care nu se află în tabelele de mapări
compilate) pot fi calibrate interactiv: firmware-ul te întreabă pe rând „apasă
butonul X" (A, B, X, Y, L, R, Select, Start, D-pad) și învață codurile HID ale
pad-ului tău. Profilul A/B se salvează pe cardul SD în
`/snes/gamepads/VID_PID.txt` și se reîncarcă automat la următoarea pornire.

**English:** Unknown USB pads (not covered by the compiled-in mapping tables)
can be calibrated interactively: the firmware asks you in turn "press button
X" (A, B, X, Y, L, R, Select, Start, D-pad) and learns your pad's HID codes.
The A/B profile is saved to the SD card under `/snes/gamepads/VID_PID.txt`
and reloaded automatically on the next boot.

## Build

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

Rezultat / Result: `build-snes-2/frank-snes.uf2`.

`BOARD_VARIANT=OLIMEX` forțează automat: `PICO_BOARD=olimex_rp2350pc`
(header propriu în `boards/`, RP2350B = 48 GPIO), `USB_HID_ENABLED=ON`
(USB HID e singura cale de input), excluderea driverelor `nespad`/`ps2`/
`ps2kbd` (stubs) și definirea pin-urilor SD pe spi1. Sau, simplu:
`./build.sh OLIMEX`.

## DATELE DE JOC — NU sunt incluse / GAME DATA — NOT included

**Română:** ROM-urile SNES (`*.smc`, `*.sfc`, `*.fig`, arhivele lor) —
inclusiv pachetul `sdcard/metadata.zip` din upstream, care conține descrieri
și cover-art de jocuri comerciale — **NU sunt incluse în acest repo și NU se
publică**: drepturile aparțin Nintendo și publisherilor. Descarcă legal
utilizate de tine (minim homebrew gratuit: **Super Boss Gaiden** etc.) și
copiază-le pe cardul SD formatat FAT32 în folderul `snes/`.

**English:** SNES ROM images (`*.smc`, `*.sfc`, `*.fig`, their archives) —
including the upstream `sdcard/metadata.zip` bundle of commercial-game
descriptions and cover-art — **NOT included in this repo and NOT published**:
rights belong to Nintendo and the publishers. Download legally usable images
yourself (at minimum free homebrew: **Super Boss Gaiden** etc.) and copy them
to a FAT32-formatted SD card in the `snes/` folder.

## Flash

1. Ține apăsat **BOOT1** + apasă **RESET** → apare unitatea **RPI-RP2**.
2. Copiază `frank-snes-olimex.uf2` (din `build-snes-2/`, sau din Release).
3. Placa repornește: HDMI → selectorul de ROM-uri FRANK-SNES.

## Controale / Controls

- **F12** — meniul Settings
- **F11** — înapoi la selector
- **Select+Start+A** — Settings (din gamepad)
- **Select+Start** — comută file browser ↔ carousel
- **TAB** — carousel ↔ browser (în selector)
- În browser: **A** = open, **B** = back
- În joc: butoanele SNES standard (A/B/X/Y, L/R, D-pad, Select/Start)

## Început rapid / Quick start

1. Flash-uiește firmware-ul (vezi **Flash**).
2. Pe cardul SD (FAT32), folderul `snes/` cu ROM-urile descărcate separat.
3. Alege ROM-ul din carousel sau **TAB** → browser; pornește cu **A**.

## Credits

- **frank-snes / FRANK (Murmulator)** — Mikhail Matveev (rh1tech); driver
  video, build system — DnCraptor (rh1tech/frank-snes)
- **Snes9x** — echipa Snes9x (baza emulatorului; licență proprie, vezi
  sursele din `src/snes9x/`)
- Suport **Olimex RP2350PC**: HDMI rework (lane-uri neregulate + fix R/G),
  PSRAM GP8, SD spi1, USB HID + wizard gamepad, ES8311 jack audio — portarea
  noastră, HW-validată — **N. Muntean, 2026**

## License

GNU General Public License v2 or later. Vezi / See [LICENSE](LICENSE).
