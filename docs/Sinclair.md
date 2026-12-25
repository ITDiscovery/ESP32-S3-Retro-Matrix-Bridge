# Sinclair ZX-80/81 & ZX Spectrum (Harlequin) Wiring & Keymap Guide

This guide covers wiring and USB HID keymaps for the two Sinclair profiles in **ESP32-S3-Retro-Matrix-Bridge**:
* **Profile 1 (`1: Sinclair ZX-81` — 1 LED blink):** ZX-80 / ZX-81 (`30 ms` scan hold)
* **Profile 2 (`2: ZX Spectrum` — 2 LED blinks):** ZX Spectrum & Harlequin clones (`25 ms` scan hold)

## 1. Safety & Jumper Checklist

> **WARNING — 5V Power Isolation:** Never tie the target Sinclair computer's `+5V` rail (`H7-5`) and an FTDI USB-to-Serial adapter together at the same time.

* **Production Mode (Jumpers on Pins 1–2):** Comment out `// #define DEBUG_SERIAL` before flashing for production so `D6` (`GPIO 43`) and `D7` (`GPIO 44`) stay free from UART0.
* **Runtime Controls:** Cycle profiles with `KEY_CYCLE_PROFILE` (`0x47` Scroll Lock in the baseline `.ino`, or `0x45` F12 if patched for compact boards), toggle Pulsed vs. Direct Hold mode with `Shift` + cycle key, and pulse Gate 4E (`100 ms`) with `Pause / Break` (`0x48`).

## 2. Profile 1: Sinclair ZX-80 / ZX-81

### Matrix Connections (`H3` / `H4` → ZX-81)

| Bridge Header | 4051 Bits | ZX-81 Signal | Notes |
| :--- | :---: | :--- | :--- |
| **H3-1 .. H3-5** | `RRR = 000..100` | `KBD0 .. KBD4` | Row address lines (`H3-6..8` unused) |
| **H4-1 .. H4-8** | `CCC = 000..111` | `D1 .. D8` | Column/data lines |
| **H7-5 / H7-6** | — | `+5V` / `GND` | Power/ground reference (isolate from FTDI) |

### Modifier & Gate Routing (`zx81_base` / `zx81_shift`)
* **Gate 1E (`D9`, `0x40`):** `SHIFT` (`0b01_CCC_RRR` pre-baked for punctuation, `Bksp`/`Del` -> `SH+0`, `Esc` -> `SH+1` EDIT, `Tab` -> `SH+9` GRAPHICS, Arrows -> `SH+5..8`).
* **Gates 2E / 3E:** Unused (`ctrlGateMask = 0x00`, `altGateMask = 0x00`).
* **Legacy `Sinclair.md` Note:** Your AVR note listed `H3A-1` to `H6-1` and `H4A-6` to `H6-2`; verify your PCB's `H6` silkscreen against Gate 1E (`D9`) before strapping.

### ZX-81 Special & Shifted Keys (`muxByte` = `0bMM_CCC_RRR`)

| USB Key | ZX-81 Action | `muxByte` | USB Shifted Key | ZX-81 Action | `muxByte` |
| :--- | :--- | :---: | :--- | :--- | :---: |
| `,` (`0x36`) | `SH + .` | `0b01111001` | `<` (`Shift + ,`) | `SH + N` | `0b01111011` |
| `-` (`0x2D`) | `SH + J` | `0b01110011` | `>` (`Shift + .`) | `SH + M` | `0b01111010` |
| `/` (`0x38`) | `SH + V` | `0b01101100` | `?` (`Shift + /`) | `SH + C` | `0b01101011` |
| `=` (`0x2E`) | `SH + L` | `0b01110001` | `+` (`Shift + =`) | `SH + K` | `0b01110010` |
| `;` (`0x33`) | `SH + X` | `0b01101010` | `:` (`Shift + ;`) | `SH + Z` | `0b01101001` |
| `'` (`0x34`) | `SH + P` (`"`) | `0b01100000` | `"` (`Shift + '`) | `SH + P` | `0b01100000` |
| `Bksp` / `Del` | `SH + 0` | `0b01010000` | `$` (`Shift + 4`) | `SH + U` | `0b01101000` |
| `Esc` (`0x29`) | `SH + 1` (EDIT) | `0b01000000` | `*` (`Shift + 8`) | `SH + B` | `0b01111100` |
| `Tab` (`0x2B`) | `SH + 9` (GRAPHICS) | `0b01010001` | `(` / `)` | `SH + I` / `SH + O` | `0b01100010` / `0b01100001` |

## 3. Profile 2: ZX Spectrum & Harlequin

### Matrix Connections (`H3` / `H4` → Spectrum)
Uses the same `H3-1..5` (`KBD0..KBD4`), `H4-1..8` (`D1..D8`), and `H7-5/6` (`+5V`/`GND`) connections as the ZX-81.

### Modifier & Gate Routing (`spectrum_base` / `spectrum_shift` / `spectrum_alt`)
* **Gate 1E (`D9`, `0x40`):** `CAPS SHIFT` (navigation arrows, `Bksp`/`Del` -> `CS+0`, `CapsLock` -> `CS+2`, `Esc` -> `CS+SPACE` BREAK, `Tab` -> EXTEND).
* **Gate 2E (`D10`, `0x80`):** `SYMBOL SHIFT` (`altGateMask = 0x80`; unshifted punctuation and shifted symbols like `"`, `?`, `:`, `+`, `_`, `<`, `>`, `[`, `]`, `^`, `&`, `*`, `(`, `)`, `|`, `~`).

### Spectrum Key Highlights (`muxByte`)

| USB Key | Spectrum Mapping | `muxByte` | USB Key | Spectrum Mapping | `muxByte` |
| :--- | :--- | :---: | :--- | :--- | :---: |
| `'` (`0x34`) | `SYM + 7` | `0b10011011` | `"` (`Shift + '`) | `SYM + P` | `0b10100000` |
| `,` / `.` | `SYM + N` / `SYM + M` | `0b10111011` / `0b10111010` | `_` (`Shift + -`) | `SYM + 0` | `0b10011000` |
| `-` / `=` | `SYM + J` / `SYM + L` | `0b10110011` / `0b10110001` | `<` / `>` | `SYM + R` / `SYM + T` | `0b10001011` / `0b10001100` |
| `/` / `;` | `SYM + V` / `SYM + O` | `0b10101100` / `0b10100001` | `[` / `]` | `SYM + Y` / `SYM + U` | `0b10100100` / `0b10100011` |
| `Bksp` / `Del` | `CS + 0` | `0b01011000` | `^` / `&` / `*` | `SYM + H` / `6` / `B` | `0b10110100` / `0b10011100` / `0b10111100` |
| `Esc` (`0x29`) | `CS + SPACE` (BREAK) | `0b01111000` | `\|` / `~` | `SYM + S` / `SYM + A` | `0b10010001` / `0b10010000` |
