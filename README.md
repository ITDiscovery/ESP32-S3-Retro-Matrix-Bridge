# ESP32-S3-Retro-Matrix-Bridge

An active **USB-to-Matrix retro keyboard adapter** powered by a **Seeed Studio XIAO ESP32-S3** running in native USB OTG Host mode[cite: 1, 6]. Plug any modern standard USB HID keyboard into classic 8-bit and 16-bit home computers that use passive scanned keyboard matrices[cite: 1, 6].

> **Looking for the legacy passive PS/2 version?**  
> If you are building the original ATmega/AVR128DB28 board for PS/2-compatible keyboards, see the original `AVR128PS2Keyboard` repository[cite: 6]. This repository targets the active **XIAO ESP32-S3** USB Host revision[cite: 1, 6].

---

## Supported Retro Platforms

All six keyboard matrices live inside a single unified sketch (`ESP32-S3KbdBridge.ino`) and can be switched on the fly without reflashing[cite: 1, 6]. Your selected platform is saved automatically to ESP32-S3 NVS flash across power cycles[cite: 1, 6].

| Blink # | Platform | Matrix Size | Gate 1E (`D9`) | Gate 2E (`D10`) | Gate 3E (`D6`) | Gate 4E (`D7`) | Hold (ms) |
| :---: | :--- | :---: | :---: | :---: | :---: | :---: | :---: |
| **1** | **Sinclair ZX-80 / ZX-81** | 5 × 8 | `SHIFT` | *(Unused)* | *(Unused)* | Reset | 30 ms |
| **2** | **Sinclair ZX Spectrum** | 5 × 8 | `CAPS SHIFT` | `SYMBOL SHIFT` | *(Unused)* | Reset | 25 ms |
| **3** | **Tandy CoCo 2/3 & Dragon 32/64** | 8 × 7 | `SHIFT` | `CTRL` *(CoCo 3)* | `ALT` *(CoCo 3)* | Reset | 25 ms |
| **4** | **TRS-80 Model I / III / 4 / 4P** | 8 × 7 | `SHIFT` | `CTRL` *(M4/4P)* | *(Unused)* | Reset | 25 ms |
| **5** | **Commodore VIC-20 / C64** | 8 × 8 | `L/R SHIFT` | `CTRL` | `CBM` *(Commodore)* | `RESTORE` | 20 ms |
| **6** | **Texas Instruments TI-99/4A** *(Default)* | 6 × 8 | `SHIFT` | `CTRL` | `FCTN` | Reset | 30 ms[cite: 1, 6] |

---

## Documentation & Schematics

* `docs/TI99-4A.md` — Tested `JP100` pinout, `H3A`/`H4A` → `H6` modifier strapping, and `FCTN` keymap
* `docs/Tandy-CoCo-Dragon-TRS80.md` — Dragon 32/64 `PL1` (with `H4` Pin 1 orientation notes), CoCo `J5`, and TRS-80 `J1` tables
* `docs/Sinclair-ZX81-Spectrum.md` — ZX-81 and ZX Spectrum / Harlequin matrix and modifier notes
* `docs/Commodore-VIC20-C64.md` — VIC-20, C64, and C128 `CN-1` hookups and `RESTORE` gate wiring
* `docs/` — Updated PCB layouts and schematics (verify Pin 1 clearance under mated `H3`/`H4` headers)[cite: 1, 2, 3, 4, 5, 6]

---

## Roadmap & To-Do

### Hardware & Bench Verification
- [x] Migrate TI-99/4A keymap to XIAO ESP32-S3 native USB OTG (`0bMM_CCC_RRR` schema)[cite: 1, 6]
- [x] Consolidate all 6 retro platforms (`ZX-81`, `ZX Spectrum`, `CoCo 2/3 & Dragon`, `TRS-80`, `VIC-20/C64`, `TI-99/4A`) into unified `ESP32-S3KbdBridge.ino`[cite: 1, 6]
- [x] Add single-key profile rotation (`Scroll Lock` / `F12`), NVS flash persistence (`Preferences`), onboard LED blink confirmation, and `Shift` + cycle-key Direct Hold Mode[cite: 1, 6]
- [x] Add platform wiring and pinout documentation under `docs/` (including updated PCB layouts and schematics)[cite: 2, 3, 4, 5, 6]
- [ ] Bench-verify the remaining migrated lookup tables on real hardware: `ZX-81`, `ZX Spectrum`, `CoCo 2/3`, `TRS-80`, `VIC-20/C64` *(Dragon 64 & TI-99/4A active on bench)*[cite: 1, 6]

### Firmware Enhancements
- [ ] **Bluetooth LE HID Keyboard Host (NimBLE):** Add an optional BLE HID central mode so wireless keyboards can pair with the bridge (note: verify ESP32-S3 Wi-Fi/BLE coexistence and USB OTG Host timing before enabling concurrently)
- [ ] **Wi-Fi / KVM Network Input Bridge:** Host a lightweight local web portal (`http://retrobridge.local`) or UDP/WebSocket receiver for **ESPHome/KVM-style** remote typing, BASIC listing paste buffers (with configurable char/line delays), and **barrier / Deskflow / Synergy** LAN keyboard forwarding
- [ ] **Live Web Matrix Monitor:** Add a real-time key/matrix visualizer to the local web dashboard so keypresses and `0bMM_CCC_RRR` states can be inspected even in Production Mode (`Pins 1–2`) when `UART0` (`D6`/`D7`) is occupied by Gates `3E`/`4E`[cite: 1, 6]
- [ ] **USB Keyboard Lock LED Sync (`SET_REPORT`):** Send USB HID output reports back to the attached keyboard so its physical `Caps Lock` / `Scroll Lock` LEDs reflect software Alpha-Lock state and active mode[cite: 6]
- [ ] **Software Alpha-Lock Toggle (`0x39`):** Add optional software `Caps Lock` state tracking for systems without a dedicated physical Alpha-Lock line (applying `SHIFT` automatically to `A–Z` while leaving numbers/punctuation unshifted)[cite: 6]
- [ ] **Configurable Auto-Repeat / Typematic Rate:** Support held-key typematic repeat in Pulsed Mode for text editors and BASIC line editing without interfering with Direct Hold gaming mode[cite: 6]
- [ ] **Custom User Profile Slot (`NVS` JSON/Web Config):** Allow users to define or tweak a 7th custom matrix profile in NVS flash via the web dashboard without recompiling the firmware[cite: 6]

### Future System Expansions
- [ ] **Acorn BBC Micro / Electron** (8 × 8 matrix + `BREAK` on Gate `4E`)[cite: 6]
- [ ] **Amstrad CPC 464 / 6128** (10 × 8 matrix — evaluate 8 × 8 subset or expansion header)[cite: 6]
- [ ] **Atari 8-Bit (400 / 800 / XL / XE)** (8 × 8 matrix + `SHIFT` / `CTRL` / `BREAK` gates)[cite: 6]
- [ ] **MSX / MSX2** (8 × 8 alphanumeric core + `SHIFT` / `CTRL` / `GRAPH` gates)[cite: 6]

---

## Runtime Controls & Hotkeys

| Key Combination | Action | LED Feedback (`GPIO 21`) |
| :--- | :--- | :--- |
| **`Scroll Lock`** *(or `F12` if patched)* | Rotate to the next retro platform (`1 → 2 → … → 6 → 1`) and save to NVS flash | Blinks `1` to `6` times matching active slot |
| **`Shift + Scroll Lock`** *(or `Shift + F12`)* | Toggle **Pulsed Typing Mode** vs. **Direct Hold (Gaming) Mode** | **1 fast blink** = Pulsed, **2 fast blinks** = Direct Hold |
| **`Pause / Break`** | Pulse Gate 4E (`H6-7/8`) for 100 ms | Triggers hardware **Reset** or **RESTORE** (NMI)[cite: 1, 6]

* **Pulsed Typing Mode (Default):** Asserts the matrix intersection and modifier gate for an atomic `20–30 ms` scan window per keypress, ensuring clean modifier transitions when typing shifted punctuation (e.g., typing `"` on a US keyboard sends `FCTN + P` on a TI-99/4A or `SYMBOL SHIFT + P` on a ZX Spectrum)[cite: 1, 6].
* **Direct Hold Mode:** Latches the `74HCT4051` Inhibit line `LOW` when a key is pressed and holds it closed until key-up for arcade games requiring continuous movement[cite: 1, 6].
* **Compact / Mac-Style Keyboards:** Boards missing `Scroll Lock` (such as compact 75%/83-key layouts) can remap `KEY_CYCLE_PROFILE` from `0x47` to `0x45` (`F12`), which also shifts the hold-mode toggle to `Shift + F12`[cite: 1, 6].

---

## Hardware Architecture

* **Microcontroller:** Seeed Studio **XIAO ESP32-S3**[cite: 1, 6]
* **USB Host Interface:** Native ESP32-S3 USB OTG on `GPIO 19` (`D-`) and `GPIO 20` (`D+`)[cite: 1, 6]
* **Matrix Multiplexers:** Dual **74HCT4051** 8-channel analog multiplexers (`U3` / `H3` = Rows, `U2` / `H4` = Columns) with active-LOW Inhibit (`KPress`) on `D8`[cite: 1, 6]
* **Modifier & Reset Switches:** Quad bilateral switch **74HCT4066** (`H6`) for independent simultaneous modifier closure alongside any matrix intersection[cite: 1, 6]

### GPIO Pinout (`kbdPins`)

| Index | XIAO Pin | ESP32-S3 GPIO | Hardware Signal | Description |
| :---: | :---: | :---: | :--- | :--- |
| `0..2` | `D0, D1, D2` | `GPIO 1, 2, 3` | `H3` Row Select (`A, B, C`) | `74HCT4051` (`U3`) Row address bits `0..2` |
| `3..5` | `D3, D4, D5` | `GPIO 4, 5, 6` | `H4` Col Select (`A, B, C`) | `74HCT4051` (`U2`) Column address bits `3..5` |
| `6` | `D9` | `GPIO 8` | `74HCT4066` Gate `1E` (`H6-1/2`) | Modifier Gate `01` (`SHIFT` / `CAPS SHIFT`) |
| `7` | `D10` | `GPIO 9` | `74HCT4066` Gate `2E` (`H6-3/4`) | Modifier Gate `10` (`CTRL` / Spectrum `SYMBOL SHIFT`) |
| `8` | `D6` *(TX)* | `GPIO 43` | `74HCT4066` Gate `3E` (`H6-5/6`) | Modifier Gate `11` (`FCTN` / `ALT` / `CBM`) — *Jumper 1-2* |
| `9` | `D7` *(RX)* | `GPIO 44` | `74HCT4066` Gate `4E` (`H6-7/8`) | Reset / `RESTORE` pulse (`100 ms`) — *Jumper 1-2* |
| `10` | `D8` | `GPIO 7` | `74HCT4051` Inhibit (`KPress`) | Active-LOW strobe (`HIGH` = open/idle, `LOW` = closed)[cite: 1, 6] |

---

## Jumper Configuration & Power Safety

> **CRITICAL POWER WARNING:**  
> **Never connect the `+5V` rail of the target retro computer and an FTDI USB-to-Serial adapter at the same time.** Isolate or disconnect the target computer's 5V supply when powering/debugging via FTDI[cite: 1, 6].

Because `D6` (`GPIO 43`) and `D7` (`GPIO 44`) are shared between `UART0` and `74HCT4066` Gates `3E`/`4E`, configure the TX/RX board jumpers and `#define DEBUG_SERIAL` together[cite: 1, 6]:

1. **Production Mode (Jumpers on Pins 1–2):**
   * Comment out `// #define DEBUG_SERIAL` at the top of `ESP32-S3KbdBridge.ino`[cite: 1, 6].
   * Releases `GPIO 43` (`D6`) and `GPIO 44` (`D7`) from `UART0` so Gates `3E` (`FCTN`/`ALT`/`CBM`) and `4E` (`Reset`/`RESTORE`) operate normally[cite: 1, 6].
2. **FTDI Serial Debug Mode (Jumpers or crossover wires on Pins 2–3):**
   * Uncomment `#define DEBUG_SERIAL` at the top of `ESP32-S3KbdBridge.ino`[cite: 1, 6].
   * Outputs HID keycodes, modifier bytes, and `0bMM_CCC_RRR` mux masks at `115200 baud` over FTDI while safely keeping `D6` and `D7` isolated from the 4066 gates[cite: 1, 6].
   * Most FTDI adapters swap TXD and RXD, so use crossover jumper wires between Pins 2 and 3[cite: 6].

---

## Building & Flashing (Arduino IDE)

1. Install the **esp32** board package (`3.x` / `4.x` with built-in `USBHost` library) in Arduino IDE[cite: 6].
2. Open `firmware/ESP32-S3KbdBridge/ESP32-S3KbdBridge.ino`[cite: 1, 6].
3. Configure the **Tools** menu **exactly** as follows (required for native USB Host on `GPIO 19/20`)[cite: 1, 6]:
   * **Board:** `XIAO_ESP32S3`[cite: 1, 6]
   * **USB Mode:** `USB-OTG (TinyUSB)` *(Do **not** use `Hardware CDC and JTAG`)*[cite: 1, 6]
   * **USB CDC On Boot:** `Disabled`[cite: 1, 6]
4. Hold the **BOOT** button on the XIAO ESP32-S3 while plugging it into your PC via USB-C, select the port, and click **Upload**[cite: 6].

---

## 8-Bit `muxByte` Keymap Schema

Every key entry maps a USB HID Usage ID (`uint8_t hid`) to a single compact byte (`0bMM_CCC_RRR`)[cite: 1, 6]:

```text
  Bit:   7   6  |  5   4   3  |  2   1   0
       +--------+-------------+-------------+
       |  M  M  |  C   C   C  |  R   R   R  |
       +--------+-------------+-------------+
          │            │             └── H3 Row Select (74HCT4051 U3 -> D0..D2)
          │            └──────────────── H4 Col Select (74HCT4051 U2 -> D3..D5)
          └───────────────────────────── 74HCT4066 Gate Select:
                                           00 = None
                                           01 = Gate 1E (D9)
                                           10 = Gate 2E (D10)
                                           11 = Gate 3E (D6)
```[cite: 1, 6]
