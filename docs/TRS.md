# Dragon 32/64, Tandy Color Computer 1/2/3 & TRS-80 Model I/III/4 Guide

This guide covers wiring and USB HID keymaps for two profiles in the **ESP32-S3 Retro Matrix Bridge** firmware:
* **Profile 3 (`3: CoCo 2/3 & Dragon` — 3 LED blinks):** Dragon 32, Dragon 64, and Tandy Color Computer 1 / 2 / 3 (`25 ms` scan hold)
* **Profile 4 (`4: TRS-80 Model 1/3/4` — 4 LED blinks):** TRS-80 Model I, Model III, Model 4, and Model 4P (`25 ms` scan hold)

---

## 1. Safety & Jumper Checklist

> **WARNING — 5V Power Isolation:** Never feed `+5V` from the retro computer (`H7-5`) and an FTDI USB-to-Serial adapter at the same time. If powering the bridge from the USB-C OTG wall/splitter supply or FTDI during bench testing, connect **Ground (`H7-6`) only** to the target computer and leave `H7-5` disconnected.

* **Production Mode (Jumpers on Pins 1–2):** Comment out `// #define DEBUG_SERIAL` in `ESP32-S3-Retro-Matrix-Bridge.ino` before flashing so `D6` (`GPIO 43`) drives **Gate 3E** (`CoCo 3 ALT`) and `D7` (`GPIO 44`) drives **Gate 4E** (`Pause/Break` Reset).
* **Selecting Your Profile:** Press **`Scroll Lock`** on the USB keyboard to rotate profiles (`3 blinks` = CoCo/Dragon, `4 blinks` = TRS-80 Model 1/3/4). Your selection is saved automatically in ESP32-S3 NVS flash.
* **Typing vs. Gaming Mode:** Press **`Shift + Scroll Lock`** to toggle between **Pulsed Typing Mode** (`1 fast blink`, 25 ms pulse) and **Direct Hold Mode** (`2 fast blinks`, switch stays closed while key is held).

---

## 2. Profile 3: Dragon 32 / Dragon 64 & Tandy CoCo 1 / 2 / 3

### How Dragon 32/64 & CoCo Share One Firmware Profile
The Dragon 32/64 and Tandy Color Computer use nearly identical 7×8 MC6821 PIA keyboard matrices (`PA0..PA6` rows × `PB0..PB7` columns; `PA7` is reserved for the DAC/joystick comparator and leaves `H3-8` unconnected). Dragon Data swapped row pair `PA0..PA1` (`0..7`, `8../`) with `PA2..PA5` (`@..G` through `X..SPACE`). By routing Dragon `PL1` pins `KR2..KR5` to `H3-1..H3-4` and `KR0..KR1` to `H3-5..H3-6`, **both systems map identically to Profile 3**.

---

### A. Dragon 32 / Dragon 64 Motherboard Wiring (`PL1`)

Connect `H3` (Rows) and `H4` (Columns) to the 16-pin single-row **`PL1`** keyboard header on the Dragon 32 or Dragon 64 mainboard:

| Bridge Header | 4051 Bits | Dragon 64 `PL1` Pin | Dragon Signal / PIA | Keys on Matrix Line |
| :--- | :---: | :---: | :--- | :--- |
| **H3-1** | `RRR = 000` | **PL1 Pin 4** | `KR2` (`PA2`) | `@`, `A`, `B`, `C`, `D`, `E`, `F`, `G` |
| **H3-2** | `RRR = 001` | **PL1 Pin 5** | `KR3` (`PA3`) | `H`, `I`, `J`, `K`, `L`, `M`, `N`, `O` |
| **H3-3** | `RRR = 010` | **PL1 Pin 6** | `KR4` (`PA4`) | `P`, `Q`, `R`, `S`, `T`, `U`, `V`, `W` |
| **H3-4** | `RRR = 011` | **PL1 Pin 7** | `KR5` (`PA5`) | `X`, `Y`, `Z`, `↑`, `↓`, `←`, `→`, `SPACE` |
| **H3-5** | `RRR = 100` | **PL1 Pin 1** | `KR0` (`PA0`) | `0`, `1`, `2`, `3`, `4`, `5`, `6`, `7` |
| **H3-6** | `RRR = 101` | **PL1 Pin 2** | `KR1` (`PA1`) | `8`, `9`, `:`, `;`, `,`, `-`, `.`, `/` |
| **H3-7** | `RRR = 110` | **PL1 Pin 8** | `KR6` (`PA6`) | `ENTER`, `CLEAR`, `BREAK`, `SHIFT` (at `KC7`) |
| **H3-8** | `RRR = 111` | **N/C** | *(Unused)* | Leave floating (`PA7` is DAC comparator) |
| **H4-1** | `CCC = 000` | **PL1 Pin 9** | `KC0` (`PB0`) | `@`, `H`, `P`, `X`, `0`, `8`, `ENTER` |
| **H4-2** | `CCC = 001` | **PL1 Pin 10** | `KC1` (`PB1`) | `A`, `I`, `Q`, `Y`, `1`, `9`, `CLEAR` |
| **H4-3** | `CCC = 010` | **PL1 Pin 11** | `KC2` (`PB2`) | `B`, `J`, `R`, `Z`, `2`, `:`, `BREAK` |
| **H4-4** | `CCC = 011` | **PL1 Pin 12** | `KC3` (`PB3`) | `C`, `K`, `S`, `↑`, `3`, `;` |
| **H4-5** | `CCC = 100` | **PL1 Pin 13** | `KC4` (`PB4`) | `D`, `L`, `T`, `↓`, `4`, `,` |
| **H4-6** | `CCC = 101` | **PL1 Pin 14** | `KC5` (`PB5`) | `E`, `M`, `U`, `←`, `5`, `-` |
| **H4-7** | `CCC = 110` | **PL1 Pin 15** | `KC6` (`PB6`) | `F`, `N`, `V`, `→`, `6`, `.` |
| **H4-8** | `CCC = 111` | **PL1 Pin 16** | `KC7` (`PB7`) | `G`, `O`, `W`, `SPACE`, `7`, `/`, `SHIFT` |
| **H7-6** | — | **PL1 Pin 3** | `GND` | Common Ground |
| **H7-5** | — | **+5V Rail** *(Optional)* | `+5V` | Connect **only** if powering bridge from Dragon |

---

### B. Tandy Color Computer 1 / 2 / 3 Motherboard Wiring (`J5`)

Connect `H3` and `H4` to the 16-pin **`J5`** keyboard connector on the CoCo mainboard (note that CoCo `J5` Pin 3 is typically key/ground/skipped depending on board revision—verify Pin 1 orientation on PCB silkscreen):

| Bridge Header | 4051 Bits | CoCo `J5` Pin | CoCo PIA Signal | Keys on Matrix Line |
| :--- | :---: | :---: | :--- | :--- |
| **H3-1** | `RRR = 000` | **J5-1** (Pin 2) | `R1` / `PA0` | `@`, `A`, `B`, `C`, `D`, `E`, `F`, `G` |
| **H3-2** | `RRR = 001` | **J5-2** (Pin 3) | `R2` / `PA1` | `H`, `I`, `J`, `K`, `L`, `M`, `N`, `O` |
| **H3-3** | `RRR = 010` | **J5-4** (Pin 4) | `R3` / `PA2` | `P`, `Q`, `R`, `S`, `T`, `U`, `V`, `W` |
| **H3-4** | `RRR = 011` | **J5-5** (Pin 5) | `R4` / `PA3` | `X`, `Y`, `Z`, `↑`, `↓`, `←`, `→`, `SPACE` |
| **H3-5** | `RRR = 100` | **J5-6** (Pin 6) | `R5` / `PA4` | `0`, `1`, `2`, `3`, `4`, `5`, `6`, `7` |
| **H3-6** | `RRR = 101` | **J5-7** (Pin 7) | `R6` / `PA5` | `8`, `9`, `:`, `;`, `,`, `-`, `.`, `/` |
| **H3-7** | `RRR = 110` | **J5-8** (Pin 8) | `R7` / `PA6` | `ENTER`, `CLEAR`, `BREAK`, `ALT`, `CTRL`, `F1`, `F2`, `SHIFT` |
| **H3-8** | `RRR = 111` | **N/C** | *(Unused)* | Leave floating (`PA7` goes to DAC) |
| **H4-1 .. H4-8** | `CCC = 000..111` | **J5-9 .. J5-16** | `C9..C16` (`PB0..PB7`) | Sequential 1-to-1 (`H4-1`→`J5-9` through `H4-8`→`J5-16`) |

---

### C. On-Board Modifier Strapping (`H3A` / `H4A` → `H6`) for Dragon & CoCo

All modifiers on CoCo and Dragon live on Row 7 (`H3A-7`). On Dragon 32/64 and CoCo 1/2, only **Gate 1E (`SHIFT`)** is required, though leaving the CoCo 3 `CTRL` and `ALT` jumpers installed is harmless on Dragon/CoCo 2 because those `R7` intersections are unpopulated (`N/C`) in the Dragon/CoCo 2 scan table.

| Modifier | 74HCT4066 Gate | XIAO Pin | `muxByte` Bits `7..6` | Jumper Side A | Jumper Side B | Supported Hardware |
| :--- | :---: | :---: | :---: | :--- | :--- | :--- |
| **SHIFT** | Gate `1E` | `D9` | `01` (`0x40`) | **H4A-8** → **H6-1** | **H3A-7** → **H6-2** | Dragon 32/64, CoCo 1/2/3 |
| **CTRL** | Gate `2E` | `D10` | `10` (`0x80`) | **H6-2** (`H3A-7`) → **H6-3** | **H4A-5** → **H6-4** | CoCo 3 only |
| **ALT** | Gate `3E` | `D6` (`GPIO 43`) | `11` (`0xC0`) | **H6-3** (`H3A-7`) → **H6-5** | **H4A-4** → **H6-6** | CoCo 3 only |
| **Reset** | Gate `4E` | `D7` (`GPIO 44`) | `Pause/Break` | Target `/RESET` → **H6-7** | `GND` → **H6-8** | Optional |

---

### D. USB Keymap & Punctuation Reference (`Profile 3: CoCo 2/3 & Dragon`)

Modern US QWERTY legends are translated automatically so symbols like `"`, `'`, `@`, `:`, `+`, `=`, `&`, `*`, `(`, `)`, `[`, `]`, `^`, and `_` match what is printed on your USB keycaps:

| Modern USB Key | Emulated Matrix Action | CoCo / Dragon Function | `muxByte` (`0bMM_CCC_RRR`) |
| :--- | :--- | :--- | :---: |
| **Arrow Keys** (`↑` `↓` `←` `→`) | `↑`, `↓`, `←`, `→` (`R4` × `C3..C6`) | Native Cursor Arrows | `0b00011011` .. `0b00110011` |
| **Backspace** | `←` (Left Arrow) | Destructive Backspace in BASIC | `0b00101011` |
| **Home** or **Delete** (`Del`) | `CLEAR` (`R7` × `C1`) | Clear Screen (`CLS` / Home) | `0b00001110` |
| **Escape** (`Esc`) | `BREAK` (`R7` × `C2`) | Break / Stop BASIC execution | `0b00010110` |
| **Caps Lock** *(CoCo)* | `SHIFT + 0` | Toggle Uppercase/Lowercase on **CoCo** | `0b01000100` |
| **`Shift + Enter`** *(Dragon)* | `SHIFT + ENTER` | Toggle Caps Lock on **Dragon 32/64** | `0b01000110` |
| **F1** / **F2** | `F1` (`R7`×`C5`) / `F2` (`R7`×`C6`) | CoCo 3 Function Keys | `0b00101110` / `0b00110110` |
| **`Shift + 2`** (`@`) or **`` ` ``** | `@` (Unshifted `R1` × `C0`) | `@` Symbol | `0b00000000` |
| **`Shift + 6`** (`^`) | `SHIFT + ↑` | `^` Exponentiation (CoCo 3 / Dragon) | `0b01011011` |
| **`Shift + 7`** (`&`) | `SHIFT + 6` | `&` Ampersand | `0b01110100` |
| **`Shift + 8`** (`*`) | `SHIFT + :` | `*` Multiply / Asterisk | `0b01010101` |
| **`Shift + 9`** / **`Shift + 0`** | `SHIFT + 8` / `SHIFT + 9` | `(` and `)` Parentheses | `0b01000101` / `0b01001101` |
| **`'`** (Unshifted Quote) | `SHIFT + 7` | `'` Single Quote / Apostrophe | `0b01111100` |
| **`"`** (`Shift + '`) | `SHIFT + 2` | `"` Double Quote | `0b01010100` |
| **`;`** / **`:`** (`Shift + ;`) | `;` / Unshifted `:` (`R6` × `C2`) | `;` Semicolon and `:` Colon | `0b00011101` / `0b00010101` |
| **`=`** (Unshifted) | `SHIFT + -` | `=` Equals | `0b01101101` |
| **`+`** (`Shift + =`) | `SHIFT + ;` | `+` Plus | `0b01011101` |
| **`_`** (`Shift + -`) | `SHIFT + ←` | `_` Underscore (CoCo 3) | `0b01101011` |
| **`[`** / **`]`** (Unshifted) | `SHIFT + ↓` / `SHIFT + →` | `[` and `]` Brackets | `0b01100011` / `0b01110011` |
| **`! # $ %`** & **`< > ?`** | `SHIFT + 1,3,4,5` & `SHIFT + , . /` | Native Shifted Match | `0b01_CCC_RRR` |

---

## 3. Profile 4: TRS-80 Model I / III / 4 / 4P

Profile 4 shares the same alphanumeric `R1..R6` layout as the CoCo, but moves the **Arrow Keys**, **`SPACE`**, and **Model 4 Function Keys (`F1`–`F3`)** to Rows `R7` and `R8`, and places **`SHIFT`** on Row 8 (`H3-8`).

### A. Motherboard Wiring (`J1`)

Connect `H3-1..8` and `H4-1..8` 1-to-1 to the 16-pin **`J1`** keyboard header:
* **`H3-1 .. H3-8`** → **`J1-1 .. J1-8`** (`R1/A0` through `R8/A7`)
* **`H4-1 .. H4-8`** → **`J1-9 .. J1-16`** (`C9/D0` through `C16/D7`)
* **`H7-6`** → **`GND`** (and **`H7-5`** → **`+5V`** only if powered by the TRS-80 without FTDI attached)

### B. On-Board Modifier Strapping (`H3A` / `H4A` → `H6`) for TRS-80 Model I/III/4

| Modifier | 74HCT4066 Gate | XIAO Pin | Jumper Side A | Jumper Side B | Notes |
| :--- | :---: | :---: | :--- | :--- | :--- |
| **Left SHIFT** | Gate `1E` | `D9` | **H3A-8** → **H6-1** | **H4A-1** → **H6-2** | Model I / III / 4 / 4P (`R8` × `C9`) |
| **CTRL** | Gate `2E` | `D10` | **H3A-8** → **H6-3** | **H4A-3** → **H6-4** | Model 4 / 4P (`R8` × `C11`) |

### C. Key Differences from Profile 3 (`trs80_base` / `trs80_shift`)
* **`SPACE`**: `R7 × C16` (`0b00111011` on CoCo vs. `0b00111011`—note: check `SPACE` on Model III if `R4×C16` vs `R7×C16` differs on your keyboard PCB revision!)
* **Arrow Keys (`↑ ↓ ← →`)**: `R7 × C12..C15` (`0b00011110`, `0b00100110`, `0b00101110`, `0b00110110`)
* **Backspace**: `←` (`R7 × C14`, `0b00101110`)
* **`CLEAR` (`Home` / `Del`)**: `R7 × C10` (`0b00001110`)
* **`BREAK` (`Esc`)**: `R7 × C11` (`0b00010110`)
* **Model 4 / 4P `F1`, `F2`, `F3`**: `R8 × C13..C15` (`0b00000111`, `0b00001111`, `0b00010111` — check `CCC`/`RRR` orientation on Model 4 if testing `F1..F3`)

---

## 4. Complete CoCo / Dragon Base Matrix Table (`coco_base`)

Format: `0bMM_CCC_RRR` (`CCC` = `H4` Column `0..7` / `KC0..KC7`; `RRR` = `H3` Row `0..6`).

| Key | USB HID | Col (`H4`) | Row (`H3`) | `muxByte` | | Key | USB HID | Col (`H4`) | Row (`H3`) | `muxByte` |
| :---: | :---: | :---: | :---: | :---: | --- | :---: | :---: | :---: | :---: | :---: |
| **`@` (`` ` ``)** | `0x35` | `0` (`H4-1`) | `0` (`H3-1`) | `0b00000000` | | **0** | `0x27` | `0` (`H4-1`) | `4` (`H3-5`) | `0b00000100` |
| **A** | `0x04` | `1` (`H4-2`) | `0` (`H3-1`) | `0b00001000` | | **1** | `0x1E` | `1` (`H4-2`) | `4` (`H3-5`) | `0b00001100` |
| **B** | `0x05` | `2` (`H4-3`) | `0` (`H3-1`) | `0b00010000` | | **2** | `0x1F` | `2` (`H4-3`) | `4` (`H3-5`) | `0b00010100` |
| **C** | `0x06` | `3` (`H4-4`) | `0` (`H3-1`) | `0b00011000` | | **3** | `0x20` | `3` (`H4-4`) | `4` (`H3-5`) | `0b00011100` |
| **D** | `0x07` | `4` (`H4-5`) | `0` (`H3-1`) | `0b00100000` | | **4** | `0x21` | `4` (`H4-5`) | `4` (`H3-5`) | `0b00100100` |
| **E** | `0x08` | `5` (`H4-6`) | `0` (`H3-1`) | `0b00101000` | | **5** | `0x22` | `5` (`H4-6`) | `4` (`H3-5`) | `0b00101100` |
| **F** | `0x09` | `6` (`H4-7`) | `0` (`H3-1`) | `0b00110000` | | **6** | `0x23` | `6` (`H4-7`) | `4` (`H3-5`) | `0b00110100` |
| **G** | `0x0A` | `7` (`H4-8`) | `0` (`H3-1`) | `0b00111000` | | **7** | `0x24` | `7` (`H4-8`) | `4` (`H3-5`) | `0b00111100` |
| **H** | `0x0B` | `0` (`H4-1`) | `1` (`H3-2`) | `0b00000001` | | **8** | `0x25` | `0` (`H4-1`) | `5` (`H3-6`) | `0b00000101` |
| **I** | `0x0C` | `1` (`H4-2`) | `1` (`H3-2`) | `0b00001001` | | **9** | `0x26` | `1` (`H4-2`) | `5` (`H3-6`) | `0b00001101` |
| **J** | `0x0D` | `2` (`H4-3`) | `1` (`H3-2`) | `0b00010001` | | **`;`** | `0x33` | `3` (`H4-4`) | `5` (`H3-6`) | `0b00011101` |
| **K** | `0x0E` | `3` (`H4-4`) | `1` (`H3-2`) | `0b00011001` | | **`,`** | `0x36` | `4` (`H4-5`) | `5` (`H3-6`) | `0b00100101` |
| **L** | `0x0F` | `4` (`H4-5`) | `1` (`H3-2`) | `0b00100001` | | **`-`** | `0x2D` | `5` (`H4-6`) | `5` (`H3-6`) | `0b00101101` |
| **M** | `0x10` | `5` (`H4-6`) | `1` (`H3-2`) | `0b00101001` | | **`.`** | `0x37` | `6` (`H4-7`) | `5` (`H3-6`) | `0b00110101` |
| **N** | `0x11` | `6` (`H4-7`) | `1` (`H3-2`) | `0b00110001` | | **`/`** | `0x38` | `7` (`H4-8`) | `5` (`H3-6`) | `0b00111101` |
| **O** | `0x12` | `7` (`H4-8`) | `1` (`H3-2`) | `0b00111001` | | **↑** | `0x52` | `3` (`H4-4`) | `3` (`H3-4`) | `0b00011011` |
| **P** | `0x13` | `0` (`H4-1`) | `2` (`H3-3`) | `0b00000010` | | **↓** | `0x51` | `4` (`H4-5`) | `3` (`H3-4`) | `0b00100011` |
| **Q** | `0x14` | `1` (`H4-2`) | `2` (`H3-3`) | `0b00001010` | | **← / Bksp** | `0x50` | `5` (`H4-6`) | `3` (`H3-4`) | `0b00101011` |
| **R** | `0x15` | `2` (`H4-3`) | `2` (`H3-3`) | `0b00010010` | | **→** | `0x4F` | `6` (`H4-7`) | `3` (`H3-4`) | `0b00110011` |
| **S** | `0x16` | `3` (`H4-4`) | `2` (`H3-3`) | `0b00011010` | | **SPACE** | `0x2C` | `7` (`H4-8`) | `3` (`H3-4`) | `0b00111011` |
| **T** | `0x17` | `4` (`H4-5`) | `2` (`H3-3`) | `0b00100010` | | **ENTER** | `0x28` | `0` (`H4-1`) | `6` (`H3-7`) | `0b00000110` |
| **U** | `0x18` | `5` (`H4-6`) | `2` (`H3-3`) | `0b00101010` | | **CLEAR** | `0x4A` | `1` (`H4-2`) | `6` (`H3-7`) | `0b00001110` |
| **V** | `0x19` | `6` (`H4-7`) | `2` (`H3-3`) | `0b00110010` | | **BREAK** | `0x29` | `2` (`H4-3`) | `6` (`H3-7`) | `0b00010110` |
| **W** | `0x1A` | `7` (`H4-8`) | `2` (`H3-3`) | `0b00111010` | | **F1** | `0x3A` | `5` (`H4-6`) | `6` (`H3-7`) | `0b00101110` |
| **X** | `0x1B` | `0` (`H4-1`) | `3` (`H3-4`) | `0b00000011` | | **F2** | `0x3B` | `6` (`H4-7`) | `6` (`H3-7`) | `0b00110110` |
| **Y** | `0x1C` | `1` (`H4-2`) | `3` (`H3-4`) | `0b00001011` | | | | | | |
| **Z** | `0x1D` | `2` (`H4-3`) | `3` (`H3-4`) | `0b00010011` | | | | | | |
