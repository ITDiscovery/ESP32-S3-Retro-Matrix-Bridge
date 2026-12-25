# Commodore VIC-20, C64 & C128 Wiring & Keymap Guide
This guide covers connecting **ESP32-S3-Retro-Matrix-Bridge** to Commodore `CN-1` keyboard headers and documents **Profile 5 (`5: Commodore VIC20/C64` — 5 LED blinks, `20 ms` scan hold)**[cite: 1, 5].

## 1. Safety & Jumper Checklist

> **WARNING — 5V Power Isolation:** Never tie the Commodore `+5V` rail (`H7-5`) and an FTDI USB-to-Serial adapter together at the same time[cite: 1, 5].

* **Production Mode (Jumpers on Pins 1–2):** Comment out `// #define DEBUG_SERIAL` before flashing so `D6` (`GPIO 43`) and `D7` (`GPIO 44`) are released from UART0[cite: 1].
* **Runtime Controls:** Cycle profiles with `KEY_CYCLE_PROFILE` (`0x47` Scroll Lock in the baseline `.ino`, or your patched `0x45` F12 hotkey), toggle Pulsed (`20 ms`) vs. Direct Hold mode with `Shift` + cycle key, and pulse Gate `4E` (`100 ms`) on `RESTORE` with `Pause / Break` (`0x48`)[cite: 1, 5].

## 2. Motherboard Wiring (`CN-1`)

### VIC-20 Connections (`CN-1`)
| `CN-1` Pin | Bridge Connection | Signal / Matrix Role | `CN-1` Pin | Bridge Connection | Signal / Matrix Role |
| :---: | :--- | :--- | :---: | :--- | :--- |
| **1** | `H7-6` | `GND` | **11** | `H4-2` | Row 1 (`PA1`) |
| **2** | — | Key / Polarity | **12** | `H4-1` | Row 0 (`PA0`) |
| **3** | `H6-8` (`H6-7` → `GND`) | `RESTORE` (Gate 4E) | **13** | `H3-1` | Col 7 (`PB0`) |
| **4** | `H7-5` | `+5V` | **14** | `H3-2` | Col 6 (`PB1`) |
| **5** | `H4-8` | Row 7 (`PA7`) | **15** | `H3-3` | Col 5 (`PB2`) |
| **6** | `H4-7` | Row 6 (`PA6`) | **16** | `H3-4` | Col 4 (`PB3`) |
| **7** | `H4-6` | Row 5 (`PA5`) | **17** | `H3-5` | Col 3 (`PB4`) |
| **8** | `H4-5` | Row 4 (`PA4`) | **18** | `H3-6` | Col 2 (`PB5`) |
| **9** | `H4-4` | Row 3 (`PA3`) | **19** | `H3-7` | Col 1 (`PB6`) |
| **10** | `H4-3` | Row 2 (`PA2`) | **20** | `H3-8` | Col 0 (`PB7`) |

* **Legacy `Commodore.md` Modifier Straps (VIC-20):** Left Shift (`H4A-4` → `H6-1`, `H3A-2` → `H6-2`); CTRL (`H4A-1` → `H6-4`, `H3A-6` → `H6-3`)[cite: 5].

### C64 & C128 Connections (`CN-1`)

| `CN-1` Pin | Bridge Connection | Signal / Matrix Role | `CN-1` Pin | Bridge Connection | Signal / Matrix Role |
| :---: | :--- | :--- | :---: | :--- | :--- |
| **1** | `H7-6` | `GND` | **11** | `H3-7` | Row 1 (`PB1`) |
| **2** | — | Key / Polarity | **12** | `H3-8` | Row 0 (`PB0`) |
| **3** | `H6-8` (`H6-7` → `GND`) | `RESTORE` (Gate 4E) | **13** | `H4-1` | Col 0 (`PA0`) |
| **4** | `H7-5` | `+5V` | **14** | `H4-2` | Col 6 (`PA6`) |
| **5** | `H3-1` | Row 3 (`PB3`) | **15** | `H4-3` | Col 5 (`PA5`) |
| **6** | `H3-2` | Row 6 (`PB6`) | **16** | `H4-4` | Col 4 (`PA4`) |
| **7** | `H3-3` | Row 5 (`PB5`) | **17** | `H4-5` | Col 3 (`PA3`) |
| **8** | `H3-4` | Row 4 (`PB4`) | **18** | `H4-6` | Col 2 (`PA2`) |
| **9** | `H3-5` | Row 7 (`PB7`) | **19** | `H4-7` | Col 1 (`PA1`) |
| **10** | `H3-6` | Row 2 (`PB2`) | **20** | `H4-8` | Col 7 (`PA7`) |

* **Legacy `Commodore.md` Modifier Straps (C64/C128):** Left Shift (`H4A-7` → `H6-1`, `H3A-5` → `H6-2`); CTRL (`H3A-8` → `H6-3`, `H4A-8` → `H6-4`)[cite: 5].

## 3. Firmware Gate Routing & Key Highlights

* **Gate Masks (`SYS_COMMODORE`):** `shiftGateMask = 0x40` (Gate 1E), `ctrlGateMask = 0x80` (Gate 2E), `altGateMask = 0xC0` (Gate 3E / `CBM` via USB Alt)[cite: 1].
* **Special & Editing Keys (`commodore_base`):** `Esc` → `RUN/STOP` (`0b00011000`), `Bksp`/`Del` → `DEL` (`0b00000110`), `Ins` → `SHIFT+DEL` (`0b01000110`), `Home` → `CLR/HOME` (`0b00011110`), Arrows → `Up` (`0b01111110`), `Down` (`0b00111110`), `Left` (`0b01000111`), `Right` (`0b00000111`), `F1`–`F8` (`0x3A`–`0x41` → `0b00100111`..`0b01111111`)[cite: 1].
* **Punctuation & Shifted Overrides:** Unshifted `` ` `` maps to `←` (`0b00001000`), `\` maps to `£` (`0b00110110`), `[`/`]` map to `SHIFT+:`/`SHIFT+;` (`0b01101101`/`0b01010110`), and `commodore_shift` overrides `@` (`0b00110101`), `"` (`0b01111000`), `^` (`0b00110110`), `*` (`0b00110001`), `+` (`0b00000101`), `:` (`0b00101101`), `_` (`0b11101101` / `CBM+-`), and `Shift+Esc` (`0b01011000`)[cite: 1].
