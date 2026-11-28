/*
 * FRANK SNES - Board pin configuration (M1/M2/C2/OLIMEX variants)
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * https://rh1.tech
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef BOARD_CONFIG_H
#define BOARD_CONFIG_H

#include "hardware/structs/sysinfo.h"
#include "hardware/vreg.h"

/*
 * Board Configuration Variants:
 * 
 * BOARD_M1 - M1 GPIO layout
 * BOARD_M2 - M2 GPIO layout
 * BOARD_C2 - FRANK Core 2, dual RP2350 (master U3 + sound slave U6)
 * BOARD_OLIMEX - Olimex RP2350PC (Rev.A1, RP2350B QFN-80) layout
 *
 * PSRAM pin is auto-detected based on chip package:
 *   RP2350B: GPIO47 (for M1, M2 and C2)
 *   RP2350A: GPIO19 (M1) or GPIO8 (M2); C2's master is always a B
 *   BOARD_OLIMEX is fitted with an RP2350B, but its PSRAM (8MB APS6404L)
 *   is hard-wired to QMI CS1 = GPIO8 (NOT GPIO47) -> fixed branch in
 *   get_psram_pin() below, before the package auto-detection (same fix
 *   as frank-c64-olimex BOARD_PC, proven on this board).
 *
 * M1 GPIO Layout:
 *   HDMI: CLKN=6, CLKP=7, D0N=8, D0P=9, D1N=10, D1P=11, D2N=12, D2P=13
 *   SD:   CLK=2, CMD=3, DAT0=4, DAT3=5
 *   PS/2: CLK=0, DATA=1
 *   I2S:  DATA=26, CLK=27, LRCK=28
 *
 * M2 GPIO Layout:
 *   HDMI: CLKN=12, CLKP=13, D0N=14, D0P=15, D1N=16, D1P=17, D2N=18, D2P=19
 *   SD:   CLK=6, CMD=7, DAT0=4, DAT3=5
 *   PS/2: CLK=2, DATA=3
 *   I2S:  DATA=9, CLK=10, LRCK=11
 *
 * C2 GPIO Layout (master, U3 — RP2350B in QFN-80):
 *   Identical to M2 for HDMI, SD, I2S and PSRAM; the board was laid out
 *   that way on purpose. What differs is everything above GPIO19:
 *   GPIO20..43 are the inter-processor link to the sound slave (see
 *   link/link_pins.h), so there is no NES pad header and no PS/2
 *   header. USB HID is the only input path.
 *   HDMI: CLKN=12, CLKP=13, D0N=14, D0P=15, D1N=16, D1P=17, D2N=18, D2P=19
 *   SD:   CLK=6, CMD=7, DAT0=4, DAT3=5
 *   I2S:  DATA=9, CLK=10, LRCK=11
 *   LINK: A(TX) 20..29, B(RX) 30..39, FS=40, DB_OUT=41, DB_IN=42
 *   LED:  WS2812B on GPIO46          PSRAM CS: GPIO47
 *
 * OLIMEX GPIO Layout (Olimex RP2350PC Rev.A1, proven on 4 ports — same
 * findings as frank-c64-olimex BOARD_PC and frank-prince-olimex):
 *   HDMI: consecutive pairs, NON-sequential lane order:
 *         D0=12/13, CK=14/15 (middle!), D2=16/17, D1=18/19
 *         The PIO video serializer drives all 8 pins (12..19) as one
 *         8-bit window ("out pins, 8", no side-set); the clock pair is
 *         embedded in the serialized data stream at bits 2/3.
 *   SD:   SPI1 - CS=9, SCK=10, MOSI/CMD=11, MISO/DAT0=24 (Rev.A1
 *         netlist; upstream PC wiring CLK=6/CMD=7/D0=4/D3=5 is wrong
 *         here — GPIO9 is the uSD CS, GPIO22 is the codec LDO)
 *   I2S:  DATA=31, LRCK=29, BCK=30 — LRCK sits BELOW BCK, so the PIO
 *         program must be the swapped-side-set variant
 *         (audio_i2s_lrck_low, I2S_LRCK_BELOW_BCK=1). The codec is an
 *         ES8311 on the jack (I2C addr 0x18, SDA=GP32, SCL=GP33, LDO
 *         enable = GP22); PAM8003 only drives the speakers and there
 *         is no PWM backend in frank-snes.
 *   Input: USB HID only (TinyUSB host, wizard gamepad included). NES
 *         pad and PS/2 headers are DISABLED: GPIO0/1 = UEXT1 UART,
 *         GPIO9 = SD CS, GPIO20/5 = SD/other conflicts. The nespad /
 *         ps2 / ps2kbd drivers are left out of the build and answered
 *         by src/c2_input_stubs.c, exactly like C2.
 *   UART: GP0/GP1 = UEXT1 = stdio debug console (stdio_init_all is
 *         called explicitly in main.c).
 *   PSRAM: 8MB APS6404L on QMI CS1 = GPIO8
 *
 * CPU/PSRAM Speed (set via CMake -DCPU_SPEED=xxx -DPSRAM_SPEED=xxx):
 *   252 MHz - no overclock (default for stable operation)
 *   378 MHz - medium overclock
 *   504 MHz - high overclock
 */

// Default to M1 if no config specified
#if !defined(BOARD_M1) && !defined(BOARD_M2) && !defined(BOARD_C2) && \
    !defined(BOARD_OLIMEX)
#define BOARD_M1
#endif

//=============================================================================
// CPU/PSRAM Speed Defaults (can be overridden via CMake)
//=============================================================================
#ifndef CPU_CLOCK_MHZ
#define CPU_CLOCK_MHZ 252
#endif

#ifndef CPU_VOLTAGE
#define CPU_VOLTAGE VREG_VOLTAGE_1_50
#endif

#ifndef PSRAM_MAX_FREQ_MHZ
#define PSRAM_MAX_FREQ_MHZ 133
#endif

//=============================================================================
// PSRAM Pin Auto-Detection
//=============================================================================

// PSRAM pin for RP2350A variants. C2's master is always a QFN-80
// RP2350B, so the A branch is unreachable there — it keeps the M2 value
// only so get_psram_pin() below stays one function for every board.
#ifdef BOARD_M1
#define PSRAM_PIN_RP2350A 19
#else
#define PSRAM_PIN_RP2350A 8
#endif

// PSRAM pin for RP2350B (always GPIO47)
#define PSRAM_PIN_RP2350B 47

// Runtime function to get PSRAM pin based on chip package
static inline uint get_psram_pin(void) {
#ifdef BOARD_OLIMEX
    // Olimex RP2350PC (BOARD_OLIMEX): 8MB APS6404L on QMI CS1 = GPIO8
    // (hard-wired on board). Must come BEFORE the package auto-detection:
    // the chip is an RP2350B, which would otherwise wrongly report GPIO47
    // (the RP2350B QFN-80 QMI CS1 default; GPIO47 is also the USB DM pad
    // on this chip). Same fix as frank-c64-olimex BOARD_PC, proven here.
    return 8;
#endif
    // Check if RP2350A (bit 0 set) or RP2350B (bit 0 clear)
    uint32_t package_sel = *((io_ro_32*)(SYSINFO_BASE + SYSINFO_PACKAGE_SEL_OFFSET));
    if (package_sel & 1) {
        // RP2350A - use board-specific pin
        return PSRAM_PIN_RP2350A;
    } else {
        // RP2350B - always GPIO47
        return PSRAM_PIN_RP2350B;
    }
}

//=============================================================================
// M1 Layout Configuration
//=============================================================================
#ifdef BOARD_M1

// HDMI Pins
#define HDMI_PIN_CLKN 6
#define HDMI_PIN_CLKP 7
#define HDMI_PIN_D0N  8
#define HDMI_PIN_D0P  9
#define HDMI_PIN_D1N  10
#define HDMI_PIN_D1P  11
#define HDMI_PIN_D2N  12
#define HDMI_PIN_D2P  13

// Undef first: some translation units include HDMI.h (fallback base 6)
// before this header, and the plain redefinition warns.
#undef HDMI_BASE_PIN
#define HDMI_BASE_PIN HDMI_PIN_CLKN

// SD Card Pins
#define SDCARD_PIN_CLK    2
#define SDCARD_PIN_CMD    3
#define SDCARD_PIN_D0     4
#define SDCARD_PIN_D3     5

// PS/2 Keyboard Pins
#define PS2_PIN_CLK  0
#define PS2_PIN_DATA 1

// PS/2 Mouse Pins (separate from keyboard; data must be CLK+1)
#define PS2_MOUSE_CLK  17
#define PS2_MOUSE_DATA 18

// I2S Audio Pins
#define I2S_DATA_PIN       26
#define I2S_CLOCK_PIN_BASE 27

#endif // BOARD_M1

//=============================================================================
// M2 Layout Configuration
//=============================================================================
#ifdef BOARD_M2

// HDMI Pins
#define HDMI_PIN_CLKN 12
#define HDMI_PIN_CLKP 13
#define HDMI_PIN_D0N  14
#define HDMI_PIN_D0P  15
#define HDMI_PIN_D1N  16
#define HDMI_PIN_D1P  17
#define HDMI_PIN_D2N  18
#define HDMI_PIN_D2P  19

// Undef first: some translation units include HDMI.h (fallback base 6)
// before this header, and the plain redefinition warns.
#undef HDMI_BASE_PIN
#define HDMI_BASE_PIN HDMI_PIN_CLKN

// SD Card Pins
#define SDCARD_PIN_CLK    6
#define SDCARD_PIN_CMD    7
#define SDCARD_PIN_D0     4
#define SDCARD_PIN_D3     5

// PS/2 Keyboard Pins
#define PS2_PIN_CLK  2
#define PS2_PIN_DATA 3

// PS/2 Mouse Pins (separate from keyboard; data must be CLK+1)
#define PS2_MOUSE_CLK  0
#define PS2_MOUSE_DATA 1

// I2S Audio Pins
#define I2S_DATA_PIN       9
#define I2S_CLOCK_PIN_BASE 10

#endif // BOARD_M2

//=============================================================================
// C2 Layout Configuration (FRANK Core 2 master, U3)
//=============================================================================
#ifdef BOARD_C2

// HDMI Pins — same as M2
#define HDMI_PIN_CLKN 12
#define HDMI_PIN_CLKP 13
#define HDMI_PIN_D0N  14
#define HDMI_PIN_D0P  15
#define HDMI_PIN_D1N  16
#define HDMI_PIN_D1P  17
#define HDMI_PIN_D2N  18
#define HDMI_PIN_D2P  19

// Undef first: some translation units include HDMI.h (fallback base 6)
// before this header, and the plain redefinition warns.
#undef HDMI_BASE_PIN
#define HDMI_BASE_PIN HDMI_PIN_CLKN

// SD Card Pins — same as M2
#define SDCARD_PIN_CLK    6
#define SDCARD_PIN_CMD    7
#define SDCARD_PIN_D0     4
#define SDCARD_PIN_D3     5

// I2S Audio Pins — same as M2. The DAC is wired to the master, so the
// slave's samples come back over the link and are played from here.
#define I2S_DATA_PIN       9
#define I2S_CLOCK_PIN_BASE 10

// No PS2_PIN_* / PS2_MOUSE_* and no NESPAD_GPIO_*: GPIO20..43 are the
// inter-processor link. Code that drives those peripherals is compiled
// out on C2 rather than pointed at a different pin.

// LD1 is a WS2812B, not a plain LED.
#define C2_WS2812_PIN 46

#endif // BOARD_C2

//=============================================================================
// OLIMEX Layout Configuration (Olimex RP2350PC Rev.A1, RP2350B QFN-80)
//=============================================================================
#ifdef BOARD_OLIMEX

// HDMI Pins - consecutive pairs with NON-sequential lane order (proven on
// hardware on this board across four ports, same as frank-c64-olimex
// BOARD_PC: upstream assumed contiguous 12..19 lane-ordered - WRONG):
//   D0 = 12/13, CK = 14/15 (in the middle!), D2 = 16/17, D1 = 18/19
// The PIO video serializer drives ALL 8 pins (12..19) as a single 8-bit
// "out pins, 8" window (bit0 -> pin 12 ... bit7 -> pin 19); the clock pair
// is embedded in the serialized data stream at bits 2/3 (no PIO side-set).
#define HDMI_PIN_D0N 12
#define HDMI_PIN_D0P 13
#define HDMI_PIN_CKN 14
#define HDMI_PIN_CKP 15
#define HDMI_PIN_D2N 16
#define HDMI_PIN_D2P 17
#define HDMI_PIN_D1N 18
#define HDMI_PIN_D1P 19

// Base of the contiguous 8-pin serializer window (pins 12..19)
// Undef first: some translation units include HDMI.h (fallback base 6)
// before this header, and the plain redefinition warns.
#undef HDMI_BASE_PIN
#define HDMI_BASE_PIN HDMI_PIN_D0N

// HDMI.h compatibility wrappers (HDMI.c uses these to set up the video SM).
// NOTE for BOARD_OLIMEX the data bits are NOT one contiguous lane-ordered
// run: pins 12..19 = [D0-, D0+, CK-, CK+, D2-, D2+, D1-, D1+].
// Undef first: TUs that include HDMI.h before this header already carry
// the fallback values, and a plain redefinition warns.
#undef beginHDMI_PIN_data
#define beginHDMI_PIN_data HDMI_PIN_D0N
#undef beginHDMI_PIN_clk
#define beginHDMI_PIN_clk  HDMI_PIN_CKN

// Differential pair polarity: the Olimex board runs the P/N data pairs
// inversely vs M1/M2, so the extra XOR must be DISABLED (proven upstream
// on this board: with 1 the colors come out complemented, red -> cyan).
// #undef for HDMI_PIN_invert_diffpairs: HDMI.h's fallback is (1) when it
// is included first, and the plain redefinition warns.
#define HDMI_PIN_RGB_notBGR       (1)
#undef HDMI_PIN_invert_diffpairs
#define HDMI_PIN_invert_diffpairs (0)

// SD Card Pins (Olimex RP2350PC Rev.A1 netlist, verified against the
// schematic): the uSD socket sits on SPI1 -
//   CS  = GPIO9  (DAT3, driven as plain GPIO output)
//   SCK = GPIO10 (SPI1 CLK funcsel)
//   MOSI= GPIO11 (CMD, SPI1 TX funcsel)
//   MISO= GPIO24 (DAT0, SPI1 RX funcsel)
// The standard sdcard driver applies the required MISO pull-up itself.
// Upstream M1/M2 wiring (CLK=6, CMD=7, D0=4, D3=5) does not exist on this
// board: GPIO22 is the codec LDO enable and GPIO9 is the uSD CS.
#ifndef SDCARD_SPI_BUS
#define SDCARD_SPI_BUS    spi1
#endif
#define SDCARD_PIN_CLK    10
#define SDCARD_PIN_CMD    11
#define SDCARD_PIN_D0     24
#define SDCARD_PIN_D3     9

// No PS/2 and no NES/SNES pad on this board: GPIO0/1 are the UEXT1 debug
// UART, GPIO9 is the SD CS, GPIO20/5 collide with SD/other functions.
// The nespad/ps2/ps2kbd drivers are left out of the build (CMake) and
// their API is answered by src/c2_input_stubs.c, exactly like C2. Input
// is USB HID only (onboard USB port, TinyUSB host, wizard gamepad).
#define NESPAD_ENABLED 0

// I2S Audio Pins — ES8311 codec on the jack. The board wires
// GP29 = LRCK and GP30 = BCK, i.e. the REVERSED order of M1/M2 (LRCK
// below BCK), so audio.c must use the audio_i2s_lrck_low PIO program
// whose side-set bits are swapped (bit0 = LRCK -> GP29, bit1 = BCK ->
// GP30); the waveform is bit-for-bit identical. I2C init of the codec
// (addr 0x18) runs on GP32(SDA)/GP33(SCL); GP22 = codec LDO enable.
#define I2S_DATA_PIN         31
#define I2S_CLOCK_PIN_BASE   29
#define I2S_LRCK_BELOW_BCK   1

// ES8311 codec wiring (drivers/es8311_init.c)
#define ES8311_I2C_SDA_PIN 32
#define ES8311_I2C_SCL_PIN 33
#define CODEC_PWR_PIN      22

#endif // BOARD_OLIMEX

#endif // BOARD_CONFIG_H
