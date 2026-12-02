/*
 * ESP32-S3-Retro-Matrix-Bridge (Single-File Multi-Platform Edition)
 *
 * Hardware & Arduino IDE Settings:
 *   - Board: XIAO_ESP32S3
 *   - USB Mode: "USB-OTG (TinyUSB)"   <-- REQUIRED for USB Host on GPIO 19/20!
 *   - USB CDC On Boot: "Disabled"
 *   - Matrix Muxes: Dual 74HCT4051 (H3 = Rows, H4 = Cols), Inhibit on D8
 *   - Modifier Gates: 74HCT4066 (1E = D9, 2E = D10, 3E = D6, 4E = D7 Reset)
 *
 * Jumper Configuration:
 *   - Pins 2-3 (FTDI Debug): Uncomment #define DEBUG_SERIAL below.
 *   - Pins 1-2 (Production): Comment out #define DEBUG_SERIAL below so GPIO 43 (D6)
 *                            and GPIO 44 (D7) drive 74HCT4066 Gates 3E and 4E.
 *   - WARNING: Never tie the 5V rail of the target computer and FTDI at the same time.
 *
 * Bridge Controls:
 *   - Scroll Lock         : Rotate to next system profile (1..6), save to NVS, blink LED
 *   - Shift + Scroll Lock : Toggle Pulsed Typing Mode (1 blink) vs. Direct Hold Mode (2 blinks)
 *   - Pause / Break       : Pulse 74HCT4066 Gate 4E (H6-7/8) for 100ms (Reset / Restore)
 */

#include <Arduino.h>
#include <USBHost.h>
#include <USBHostHIDKeyboard.h>
#include <Preferences.h>

// Uncomment ONLY when TX/RX jumpers are on Pins 2-3 (FTDI Serial Debug).
// Comment out before moving jumpers to Pins 1-2 (Production Mode).
//#define DEBUG_SERIAL

#define ARRAY_LEN(arr) (sizeof(arr) / sizeof((arr)[0]))

// Dedicated single-key controls (Change 0x47 to 0x46 [PrintScreen] if using a ScrollLock-less keyboard)
const uint8_t KEY_CYCLE_PROFILE = 0x47; // USB HID Scroll Lock
const uint8_t KEY_SYSTEM_RESET  = 0x48; // USB HID Pause / Break

USBHostHIDKeyboard USBHostKeyboard;
Preferences preferences;

// --- Hardware Pin Mapping (XIAO ESP32-S3) ---
// 0..2: H3 Rows (D0..D2) | 3..5: H4 Cols (D3..D5) | 6: 1E (D9) | 7: 2E (D10)
// 8: 3E (D6 / GPIO 43)   | 9: 4E Reset (D7 / GPIO 44) | 10: 4051 Inhibit Active-LOW (D8)
const uint8_t kbdPins[11] = { D0, D1, D2, D3, D4, D5, D9, D10, D6, D7, D8 };

// muxByte format: 0bMM_CCC_RRR (MM: 00=None, 01=Gate 1E, 10=Gate 2E, 11=Gate 3E)
struct KeyMap {
  uint8_t hid;
  uint8_t muxByte;
};

// --- Platform Order (Matches Original AVR128PS2Keyboard Sequence) ---
enum SystemID : uint8_t {
  SYS_ZX81 = 0,     // 1 blink  : Sinclair ZX-80 / ZX-81
  SYS_SPECTRUM,     // 2 blinks : Sinclair ZX Spectrum
  SYS_COCO,         // 3 blinks : Tandy CoCo 2/3 & Dragon 32/64
  SYS_TRS80,        // 4 blinks : TRS-80 Model 1/3/4
  SYS_COMMODORE,    // 5 blinks : Commodore VIC-20 / C64
  SYS_TI99,         // 6 blinks : Texas Instruments TI-99/4A
  SYS_COUNT
};

const SystemID DEFAULT_SYSTEM = SYS_TI99;

struct SystemProfile {
  const char* name;
  uint32_t matrixHoldMs;
  uint8_t shiftGateMask;    // 0x40 = Gate 1E (D9),  0x00 = Disabled
  uint8_t ctrlGateMask;     // 0x80 = Gate 2E (D10), 0x00 = Disabled
  uint8_t altGateMask;      // 0x80 = Gate 2E (Spectrum SYM), 0xC0 = Gate 3E (TI99 FCTN / C64 CBM)
  const KeyMap* baseTable;  size_t baseCount;
  const KeyMap* shiftTable; size_t shiftCount;
  const KeyMap* ctrlTable;  size_t ctrlCount;
  const KeyMap* altTable;   size_t altCount;
};

const KeyMap EMPTY_LAYER[] = { {0x00, 0xFF} };

// ============================================================================
// PLATFORM 1: SINCLAIR ZX-80 / ZX-81
// Gate 1E (0x40) = SHIFT
// ============================================================================
const KeyMap zx81_base[] = {
  // Row 1: Numbers 1-0
  {0x1E, 0b00000000}, {0x1F, 0b00000001}, {0x20, 0b00000010}, {0x21, 0b00000011}, // 1, 2, 3, 4
  {0x22, 0b00000100}, {0x23, 0b00010100}, {0x24, 0b00010011}, {0x25, 0b00010010}, // 5, 6, 7, 8
  {0x26, 0b00010001}, {0x27, 0b00010000},                                         // 9, 0
  // Row 2: Q W E R T Y U I O P
  {0x14, 0b00001000}, {0x1A, 0b00001001}, {0x08, 0b00001010}, {0x15, 0b00001011}, // Q, W, E, R
  {0x17, 0b00001100}, {0x1C, 0b00100100}, {0x18, 0b00100011}, {0x0C, 0b00100010}, // T, Y, U, I
  {0x12, 0b00100001}, {0x13, 0b00100000},                                         // O, P
  // Row 3: A S D F G H J K L NEWLINE(Enter)
  {0x04, 0b00011000}, {0x16, 0b00011001}, {0x07, 0b00011010}, {0x09, 0b00011011}, // A, S, D, F
  {0x0A, 0b00011100}, {0x0B, 0b00110100}, {0x0D, 0b00110011}, {0x0E, 0b00110010}, // G, H, J, K
  {0x0F, 0b00110001}, {0x28, 0b00110000},                                         // L, ENTER
  // Row 4: Z X C V B N M . SPACE
  {0x1D, 0b00101001}, {0x1B, 0b00101010}, {0x06, 0b00101011}, {0x19, 0b00101100}, // Z, X, C, V
  {0x05, 0b00111100}, {0x11, 0b00111011}, {0x10, 0b00111010}, {0x37, 0b00111001}, // B, N, M, .
  {0x2C, 0b00111000},                                                             // SPACE
  // Unshifted Modern Punctuation (Pre-baked SHIFT 0b01xxxxxx)
  {0x36, 0b01111001}, {0x2D, 0b01110011}, {0x38, 0b01101100}, {0x2E, 0b01110001}, // ,(SH+.), -(SH+J), /(SH+V), =(SH+L)
  {0x33, 0b01101010}, {0x34, 0b01100000},                                         // ;(SH+X), '(SH+P -> ")
  // Navigation & Editing Shortcuts (Pre-baked SHIFT 0b01xxxxxx)
  {0x2A, 0b01010000}, {0x4C, 0b01010000}, {0x29, 0b01000000}, {0x2B, 0b01010001}, // Bksp(SH+0), Del(SH+0), Esc(SH+1 EDIT), Tab(SH+9 GRAPHICS)
  {0x50, 0b01000100}, {0x51, 0b01010100}, {0x52, 0b01010011}, {0x4F, 0b01010010}  // Left(SH+5), Down(SH+6), Up(SH+7), Right(SH+8)
};

const KeyMap zx81_shift[] = {
  {0x34, 0b01100000}, {0x38, 0b01101011}, {0x33, 0b01101001}, {0x2E, 0b01110010}, // "(SH+P), ?(SH+C), :(SH+Z), +(SH+K)
  {0x36, 0b01111011}, {0x37, 0b01111010}, {0x21, 0b01101000}, {0x25, 0b01111100}, // <(SH+N), >(SH+M), $(SH+U), *(SH+B)
  {0x26, 0b01100010}, {0x27, 0b01100001}                                          // ((SH+I), )(SH+O)
};

// ============================================================================
// PLATFORM 2: SINCLAIR ZX SPECTRUM
// Gate 1E (0x40) = CAPS SHIFT | Gate 2E (0x80) = SYMBOL SHIFT (USB Alt)
// ============================================================================
const KeyMap spectrum_base[] = {
  // Row 1: Numbers 1-0
  {0x1E, 0b00000000}, {0x1F, 0b00000001}, {0x20, 0b00000010}, {0x21, 0b00000011}, // 1, 2, 3, 4
  {0x22, 0b00000100}, {0x23, 0b00011100}, {0x24, 0b00011011}, {0x25, 0b00011010}, // 5, 6, 7, 8
  {0x26, 0b00011001}, {0x27, 0b00011000},                                         // 9, 0
  // Row 2: Q W E R T Y U I O P
  {0x14, 0b00001000}, {0x1A, 0b00001001}, {0x08, 0b00001010}, {0x15, 0b00001011}, // Q, W, E, R
  {0x17, 0b00001100}, {0x1C, 0b00100100}, {0x18, 0b00100011}, {0x0C, 0b00100010}, // T, Y, U, I
  {0x12, 0b00100001}, {0x13, 0b00100000},                                         // O, P
  // Row 3: A S D F G H J K L ENTER
  {0x04, 0b00010000}, {0x16, 0b00010001}, {0x07, 0b00010010}, {0x09, 0b00010011}, // A, S, D, F
  {0x0A, 0b00010100}, {0x0B, 0b00110100}, {0x0D, 0b00110011}, {0x0E, 0b00110010}, // G, H, J, K
  {0x0F, 0b00110001}, {0x28, 0b00110000},                                         // L, ENTER
  // Row 4: Z X C V B N M SPACE
  {0x1D, 0b00101001}, {0x1B, 0b00101010}, {0x06, 0b00101011}, {0x19, 0b00101100}, // Z, X, C, V
  {0x05, 0b00111100}, {0x11, 0b00111011}, {0x10, 0b00111010}, {0x2C, 0b00111000}, // B, N, M, SPACE
  // Unshifted Modern Punctuation -> Pre-baked SYMBOL SHIFT (0b10xxxxxx = Gate 2E)
  {0x34, 0b10011011}, {0x36, 0b10111011}, {0x2D, 0b10110011}, {0x37, 0b10111010}, // '(SYM+7), ,(SYM+N), -(SYM+J), .(SYM+M)
  {0x38, 0b10101100}, {0x33, 0b10100001}, {0x2E, 0b10110001},                     // /(SYM+V), ;(SYM+O), =(SYM+L)
  // Navigation, Editing & Mode Keys -> Pre-baked CAPS SHIFT (0b01xxxxxx = Gate 1E)
  {0x2A, 0b01011000}, {0x4C, 0b01011000}, {0x39, 0b01000001}, {0x29, 0b01111000}, // Bksp(CS+0), Del(CS+0), CapsLk(CS+2), Esc(CS+SPACE BREAK)
  {0x2B, 0b01111001},                                                             // Tab -> EXTEND MODE (CS + SYM pos Col 7, Row 1)
  {0x50, 0b01000100}, {0x51, 0b01011100}, {0x52, 0b01011011}, {0x4F, 0b01011010}  // Left(CS+5), Down(CS+6), Up(CS+7), Right(CS+8)
};

const KeyMap spectrum_shift[] = {
  {0x34, 0b10100000}, {0x38, 0b10101011}, {0x33, 0b10101001}, {0x2E, 0b10110010}, // "(SYM+P), ?(SYM+C), :(SYM+Z), +(SYM+K)
  {0x2D, 0b10011000},                                                             // _(SYM+0)
  {0x36, 0b10001011}, {0x37, 0b10001100}, {0x2F, 0b10100100}, {0x30, 0b10100011}, // <(SYM+R), >(SYM+T), [(SYM+Y), ](SYM+U)
  {0x23, 0b10110100}, {0x24, 0b10011100}, {0x25, 0b10111100}, {0x26, 0b10011010}, // ^(SYM+H), &(SYM+6), *(SYM+B), ((SYM+8)
  {0x27, 0b10011001}, {0x31, 0b10010001}, {0x35, 0b10010000}                      // )(SYM+9), |(SYM+S), ~(SYM+A)
};

const KeyMap spectrum_alt[] = {
  {0x2B, 0b10111001}, {0x29, 0b01101000}                                          // Alt+Tab (SYM+Col7/Row1), Alt+Esc (CS+Col5/Row0)
};

// ============================================================================
// PLATFORM 3: TANDY COLOR COMPUTER 2/3 & DRAGON 32/64
// Gate 1E (0x40) = SHIFT | Gate 2E (0x80) = CTRL | Gate 3E (0xC0) = ALT
// ============================================================================
const KeyMap coco_base[] = {
  // Numbers 1-0 (Shifted ! # $ % match CoCo natively via fallback)
  {0x1E, 0b00001100}, {0x1F, 0b00010100}, {0x20, 0b00011100}, {0x21, 0b00100100}, // 1, 2, 3, 4
  {0x22, 0b00101100}, {0x23, 0b00110100}, {0x24, 0b00111100}, {0x25, 0b00000101}, // 5, 6, 7, 8
  {0x26, 0b00001101}, {0x27, 0b00000100},                                         // 9, 0
  // QWERTY Rows: Q-P, A-L, Z-M
  {0x14, 0b00001010}, {0x1A, 0b00111010}, {0x08, 0b00101000}, {0x15, 0b00010010}, // Q, W, E, R
  {0x17, 0b00100010}, {0x1C, 0b00001011}, {0x18, 0b00101010}, {0x0C, 0b00001001}, // T, Y, U, I
  {0x12, 0b00111001}, {0x13, 0b00000010},                                         // O, P
  {0x04, 0b00001000}, {0x16, 0b00011010}, {0x07, 0b00100000}, {0x09, 0b00110000}, // A, S, D, F
  {0x0A, 0b00111000}, {0x0B, 0b00000001}, {0x0D, 0b00010001}, {0x0E, 0b00011001}, // G, H, J, K
  {0x0F, 0b00100001}, {0x28, 0b00000110},                                         // L, ENTER
  {0x1D, 0b00010011}, {0x1B, 0b00000011}, {0x06, 0b00011000}, {0x19, 0b00110010}, // Z, X, C, V
  {0x05, 0b00010000}, {0x11, 0b00110001}, {0x10, 0b00101001}, {0x2C, 0b00111011}, // B, N, M, SPACE
  // Punctuation (Shifted < > ? match CoCo natively via fallback on , . /)
  {0x33, 0b00011101}, {0x36, 0b00100101}, {0x2D, 0b00101101}, {0x37, 0b00110101}, // ;, ,, -, .
  {0x38, 0b00111101}, {0x34, 0b01111100}, {0x2E, 0b01101101}, {0x35, 0b00000000}, // /, '(SH+7), =(SH+-), `(@)
  {0x2F, 0b01100011}, {0x30, 0b01110011},                                         // [(SH+Down), ](SH+Right)
  // Navigation, CoCo 3 F1/F2, Editing & Mode Keys
  {0x52, 0b00011011}, {0x51, 0b00100011}, {0x50, 0b00101011}, {0x4F, 0b00110011}, // Up, Down, Left, Right
  {0x2A, 0b00101011}, {0x4A, 0b00001110}, {0x4C, 0b00001110}, {0x29, 0b00010110}, // Bksp(Left), Home(CLEAR), Del(CLEAR), Esc(BREAK)
  {0x39, 0b01000100}, {0x3A, 0b00101110}, {0x3B, 0b00110110}                      // CapsLk(SH+0), F1, F2
};

const KeyMap coco_shift[] = {
  {0x1F, 0b00000000}, {0x33, 0b00010101},                                         // @(Unshifted Col0/Row0), :(Unshifted Col2/Row5)
  {0x34, 0b01010100}, {0x2E, 0b01011101}, {0x2D, 0b01101011},                     // "(SH+2), +(SH+;), _(SH+Left)
  {0x23, 0b01011011}, {0x24, 0b01110100}, {0x25, 0b01010101},                     // ^(SH+Up), &(SH+6), *(SH+:)
  {0x26, 0b01000101}, {0x27, 0b01001101}                                          // ((SH+8), )(SH+9)
};

// ============================================================================
// PLATFORM 4: TRS-80 MODEL I / III / 4 / 4P
// Gate 1E (0x40) = SHIFT | Gate 2E (0x80) = CTRL (Model 4/4P)
// ============================================================================
const KeyMap trs80_base[] = {
  // Numbers 1-0 (Shifted ! # $ % match TRS-80 natively via fallback)
  {0x1E, 0b00001100}, {0x1F, 0b00010100}, {0x20, 0b00011100}, {0x21, 0b00100100}, // 1, 2, 3, 4
  {0x22, 0b00101100}, {0x23, 0b00110100}, {0x24, 0b00111100}, {0x25, 0b00000101}, // 5, 6, 7, 8
  {0x26, 0b00001101}, {0x27, 0b00000100},                                         // 9, 0
  // QWERTY Rows: Q-P, A-L, Z-M
  {0x14, 0b00001010}, {0x1A, 0b00111010}, {0x08, 0b00101000}, {0x15, 0b00010010}, // Q, W, E, R
  {0x17, 0b00100010}, {0x1C, 0b00001011}, {0x18, 0b00101010}, {0x0C, 0b00001001}, // T, Y, U, I
  {0x12, 0b00111001}, {0x13, 0b00000010},                                         // O, P
  {0x04, 0b00001000}, {0x16, 0b00011010}, {0x07, 0b00100000}, {0x09, 0b00110000}, // A, S, D, F
  {0x0A, 0b00111000}, {0x0B, 0b00000001}, {0x0D, 0b00010001}, {0x0E, 0b00011001}, // G, H, J, K
  {0x0F, 0b00100001}, {0x28, 0b00000110},                                         // L, ENTER
  {0x1D, 0b00010011}, {0x1B, 0b00000011}, {0x06, 0b00011000}, {0x19, 0b00110010}, // Z, X, C, V
  {0x05, 0b00010000}, {0x11, 0b00110001}, {0x10, 0b00101001}, {0x2C, 0b00111011}, // B, N, M, SPACE
  // Punctuation (Shifted < > ? match TRS-80 natively via fallback on , . /)
  {0x33, 0b00011101}, {0x36, 0b00100101}, {0x2D, 0b00101101}, {0x37, 0b00110101}, // ;, ,, -, .
  {0x38, 0b00111101}, {0x34, 0b01111100}, {0x2E, 0b01101101}, {0x35, 0b00000000}, // /, '(SH+7), =(SH+-), `(@)
  // Navigation, Editing, BREAK, CLEAR & Model 4/4P Function Keys (F1-F3)
  {0x52, 0b00011110}, {0x51, 0b00100110}, {0x50, 0b00101110}, {0x4F, 0b00110110}, // Up, Down, Left, Right
  {0x2A, 0b00101110}, {0x4A, 0b00001110}, {0x4C, 0b00001110}, {0x29, 0b00010110}, // Bksp(Left), Home(CLEAR), Del(CLEAR), Esc(BREAK)
  {0x39, 0b01000100}, {0x3A, 0b00000111}, {0x3B, 0b00001111}, {0x3C, 0b00010111}  // CapsLk(SH+0), F1, F2, F3
};

const KeyMap trs80_shift[] = {
  {0x1F, 0b00000000}, {0x33, 0b00010101},                                         // @(Unshifted Col0/Row0), :(Unshifted Col2/Row5)
  {0x34, 0b01010100}, {0x2E, 0b01011101}, {0x2D, 0b01101110},                     // "(SH+2), +(SH+;), _(SH+Left)
  {0x23, 0b01011110}, {0x24, 0b01110100}, {0x25, 0b01010101},                     // ^(SH+Up), &(SH+6), *(SH+:)
  {0x26, 0b01000101}, {0x27, 0b01001101}                                          // ((SH+8), )(SH+9)
};

// ============================================================================
// PLATFORM 5: COMMODORE VIC-20 / C64
// Gate 1E (0x40) = SHIFT | Gate 2E (0x80) = CTRL | Gate 3E (0xC0) = CBM (USB Alt)
// ============================================================================
const KeyMap commodore_base[] = {
  // Numbers 1-0 (Shifted ! # $ % match Commodore natively via fallback)
  {0x1E, 0b00000000}, {0x1F, 0b00111000}, {0x20, 0b00000001}, {0x21, 0b00111001}, // 1, 2, 3, 4
  {0x22, 0b00000010}, {0x23, 0b00111010}, {0x24, 0b00000011}, {0x25, 0b00111011}, // 5, 6, 7, 8
  {0x26, 0b00000100}, {0x27, 0b00111100},                                         // 9, 0
  // QWERTY Rows: Q-P, A-L, Z-M
  {0x14, 0b00110000}, {0x1A, 0b00001001}, {0x08, 0b00110001}, {0x15, 0b00001010}, // Q, W, E, R
  {0x17, 0b00110010}, {0x1C, 0b00001011}, {0x18, 0b00110011}, {0x0C, 0b00001100}, // T, Y, U, I
  {0x12, 0b00110100}, {0x13, 0b00001101},                                         // O, P
  {0x04, 0b00010001}, {0x16, 0b00101001}, {0x07, 0b00010010}, {0x09, 0b00101010}, // A, S, D, F
  {0x0A, 0b00010011}, {0x0B, 0b00101011}, {0x0D, 0b00010100}, {0x0E, 0b00101100}, // G, H, J, K
  {0x0F, 0b00010101}, {0x28, 0b00001111},                                         // L, RETURN
  {0x1D, 0b00100001}, {0x1B, 0b00011010}, {0x06, 0b00100010}, {0x19, 0b00011011}, // Z, X, C, V
  {0x05, 0b00100011}, {0x11, 0b00011100}, {0x10, 0b00100100}, {0x2C, 0b00100000}, // B, N, M, SPACE
  // Unshifted Modern Punctuation -> Exact Commodore Keys
  {0x33, 0b00010110}, {0x34, 0b01000011}, {0x36, 0b00111101}, {0x2D, 0b00101101}, // ;, '(SH+7), ,, -
  {0x37, 0b00100101}, {0x38, 0b00111110}, {0x2E, 0b00101110}, {0x35, 0b00001000}, // ., /, =, `(<- Left Arrow)
  {0x2F, 0b01101101}, {0x30, 0b01010110}, {0x31, 0b00110110},                     // [(SH+:), ](SH+;), \(British Pound)
  // Navigation, Editing, RUN/STOP & Function Keys F1..F8
  {0x52, 0b01111110}, {0x51, 0b00111110}, {0x50, 0b01000111}, {0x4F, 0b00000111}, // Up(SH+D), Down, Left(SH+R), Right
  {0x2A, 0b00000110}, {0x4C, 0b00000110}, {0x49, 0b01000110}, {0x4A, 0b00011110}, // Bksp(DEL), Del(DEL), Ins(SH+DEL), Home
  {0x29, 0b00011000},                                                             // Esc -> RUN/STOP
  {0x3A, 0b00100111}, {0x3B, 0b01100111}, {0x3C, 0b00101111}, {0x3D, 0b01101111}, // F1, F2(SH+F1), F3, F4(SH+F3)
  {0x3E, 0b00110111}, {0x3F, 0b01110111}, {0x40, 0b00111111}, {0x41, 0b01111111}  // F5, F6(SH+F5), F7, F8(SH+F7)
};

const KeyMap commodore_shift[] = {
  {0x1F, 0b00110101}, {0x34, 0b01111000}, {0x23, 0b00110110}, {0x24, 0b01000011}, // @(Col6/Row5), "(SH+2), ^(UpArrow Col6/Row6), &(SH+6)
  {0x25, 0b00110001}, {0x26, 0b01111011}, {0x27, 0b01000100}, {0x2E, 0b00000101}, // *(Col6/Row1), ((SH+8), )(SH+9), +(Col0/Row5)
  {0x33, 0b00101101}, {0x2D, 0b11101101}, {0x29, 0b01011000}                      // :(Col5/Row5), _(CBM+-), Shift+Esc(RUN/STOP+SHIFT)
};

// ============================================================================
// PLATFORM 6: TEXAS INSTRUMENTS TI-99/4A
// Gate 1E (0x40) = SHIFT | Gate 2E (0x80) = CTRL | Gate 3E (0xC0) = FCTN
// ============================================================================
const KeyMap ti99_base[] = {
  // Letters A-Z
  {0x04, 0b00000101}, {0x05, 0b00100111}, {0x06, 0b00010111}, {0x07, 0b00010101}, // A, B, C, D
  {0x08, 0b00010001}, {0x09, 0b00011101}, {0x0A, 0b00100101}, {0x0B, 0b00100110}, // E, F, G, H
  {0x0C, 0b00010011}, {0x0D, 0b00011110}, {0x0E, 0b00010110}, {0x0F, 0b00001110}, // I, J, K, L
  {0x10, 0b00011100}, {0x11, 0b00100100}, {0x12, 0b00001011}, {0x13, 0b00000011}, // M, N, O, P
  {0x14, 0b00000001}, {0x15, 0b00011001}, {0x16, 0b00001101}, {0x17, 0b00100001}, // Q, R, S, T
  {0x18, 0b00011011}, {0x19, 0b00011111}, {0x1A, 0b00001001}, {0x1B, 0b00001111}, // U, V, W, X
  {0x1C, 0b00100011}, {0x1D, 0b00000111},                                         // Y, Z
  // Numbers 1-0 (Shifted !@#$%^&*() match TI-99/4A natively via fallback)
  {0x1E, 0b00000000}, {0x1F, 0b00001000}, {0x20, 0b00010000}, {0x21, 0b00011000}, // 1, 2, 3, 4
  {0x22, 0b00100000}, {0x23, 0b00100010}, {0x24, 0b00011010}, {0x25, 0b00010010}, // 5, 6, 7, 8
  {0x26, 0b00001010}, {0x27, 0b00000010},                                         // 9, 0
  // Standard Action & Unshifted Punctuation
  {0x28, 0b00101011}, {0x2C, 0b00101110}, {0x2E, 0b00101100}, {0x36, 0b00010100}, // ENTER, SPACE, =, ,
  {0x37, 0b00001100}, {0x38, 0b00000100}, {0x33, 0b00000110},                     // ., /, ;
  // Unshifted USB Keys with Baked SHIFT (01) or FCTN (11)
  {0x2D, 0b01000100}, {0x34, 0b11001011}, {0x2F, 0b11011001}, {0x30, 0b11100001}, // -(SH+/), '(FN+O), [(FN+R), ](FN+T)
  {0x31, 0b11000111}, {0x35, 0b11010111},                                         // \(FN+Z), `(FN+C)
  // Navigation & TI BASIC FCTN Shortcuts
  {0x52, 0b11010001}, {0x51, 0b11001111}, {0x50, 0b11001101}, {0x4F, 0b11010101}, // Up, Down, Left, Right
  {0x2A, 0b11001101}, {0x4C, 0b11000000}, {0x49, 0b11001000}, {0x4D, 0b11010000}, // Bksp, Del(FN+1), Ins(FN+2), End(FN+3)
  {0x29, 0b11011000}, {0x4B, 0b11100010}, {0x4E, 0b11011010}, {0x2B, 0b11010010}, // Esc(FN+4), PgUp(FN+6), PgDn(FN+7), Tab(FN+8)
  {0x4A, 0b11001010}                                                              // Home(FN+9)
};

const KeyMap ti99_shift[] = {
  {0x34, 0b11000011}, {0x38, 0b11010011}, {0x2D, 0b11011011}, {0x2F, 0b11011101}, // "(FN+P), ?(FN+I), _(FN+U), {(FN+F)
  {0x30, 0b11100101}, {0x31, 0b11000101}, {0x35, 0b11001001}                      // }(FN+G), |(FN+A), ~(FN+W)
};

// ============================================================================
// MASTER SYSTEM PROFILE REGISTRY (6 Platforms)
// ============================================================================
const SystemProfile systemProfiles[SYS_COUNT] = {
  { "1: Sinclair ZX-81",      30, 0x40, 0x00, 0x00, zx81_base,      ARRAY_LEN(zx81_base),      zx81_shift,      ARRAY_LEN(zx81_shift),      EMPTY_LAYER, 1, EMPTY_LAYER,  1 },
  { "2: ZX Spectrum",         25, 0x40, 0x00, 0x80, spectrum_base,  ARRAY_LEN(spectrum_base),  spectrum_shift,  ARRAY_LEN(spectrum_shift),  EMPTY_LAYER, 1, spectrum_alt, ARRAY_LEN(spectrum_alt) },
  { "3: CoCo 2/3 & Dragon",   25, 0x40, 0x80, 0xC0, coco_base,      ARRAY_LEN(coco_base),      coco_shift,      ARRAY_LEN(coco_shift),      EMPTY_LAYER, 1, EMPTY_LAYER,  1 },
  { "4: TRS-80 Model 1/3/4",  25, 0x40, 0x80, 0x00, trs80_base,     ARRAY_LEN(trs80_base),     trs80_shift,     ARRAY_LEN(trs80_shift),     EMPTY_LAYER, 1, EMPTY_LAYER,  1 },
  { "5: Commodore VIC20/C64", 20, 0x40, 0x80, 0xC0, commodore_base, ARRAY_LEN(commodore_base), commodore_shift, ARRAY_LEN(commodore_shift), EMPTY_LAYER, 1, EMPTY_LAYER,  1 },
  { "6: TI-99/4A",            30, 0x40, 0x80, 0xC0, ti99_base,      ARRAY_LEN(ti99_base),      ti99_shift,      ARRAY_LEN(ti99_shift),      EMPTY_LAYER, 1, EMPTY_LAYER,  1 }
};

uint8_t activeSystemIdx = DEFAULT_SYSTEM;
bool directHoldMode = false;

#ifdef DEBUG_SERIAL
void printBinary8(uint8_t val) {
  for (int i = 7; i >= 0; i--) Serial.print((val >> i) & 1 ? "1" : "0");
  Serial.println();
}
#endif

// Blinks onboard XIAO ESP32-S3 user LED (GPIO 21, active LOW) N times
void blinkStatusLED(uint8_t blinks, uint16_t onMs = 130, uint16_t offMs = 130) {
  #ifdef LED_BUILTIN
  for (uint8_t i = 0; i < blinks; i++) {
    digitalWrite(LED_BUILTIN, LOW);
    delay(onMs);
    digitalWrite(LED_BUILTIN, HIGH);
    delay(offMs);
  }
  #endif
}

uint8_t findInTable(const KeyMap* table, size_t count, uint8_t hid) {
  for (size_t i = 0; i < count; i++) {
    if (table[i].hid == hid && table[i].muxByte != 0xFF) return table[i].muxByte;
  }
  return 0xFF;
}

uint8_t resolveKey(const SystemProfile& sys, uint8_t modifiers, uint8_t keycode) {
  bool isShift = (modifiers & 0x02) || (modifiers & 0x20);
  bool isCtrl  = (modifiers & 0x01) || (modifiers & 0x10);
  bool isAlt   = (modifiers & 0x04) || (modifiers & 0x40);

  uint8_t result = 0xFF;
  if (isAlt)        result = findInTable(sys.altTable,   sys.altCount,   keycode);
  else if (isCtrl)  result = findInTable(sys.ctrlTable,  sys.ctrlCount,  keycode);
  else if (isShift) result = findInTable(sys.shiftTable, sys.shiftCount, keycode);

  if (result != 0xFF) return result;

  result = findInTable(sys.baseTable, sys.baseCount, keycode);
  if (result == 0xFF) return 0xFF;

  // Inject physical USB modifier using the active system's 4066 gate routing mask
  if ((result & 0b11000000) == 0) {
    if (isAlt && sys.altGateMask)          result |= sys.altGateMask;
    else if (isCtrl && sys.ctrlGateMask)   result |= sys.ctrlGateMask;
    else if (isShift && sys.shiftGateMask) result |= sys.shiftGateMask;
  }
  return result;
}

// --- Hardware Output Engine ---

void latchMatrix(uint8_t muxLogic) {
  digitalWrite(kbdPins[10], HIGH); // Open 4051 Inhibit before changing select lines
  if (kbdPins[6] != 255) digitalWrite(kbdPins[6], LOW);
  if (kbdPins[7] != 255) digitalWrite(kbdPins[7], LOW);
  #ifndef DEBUG_SERIAL
  if (kbdPins[8] != 255) digitalWrite(kbdPins[8], LOW);
  #endif

  // Drive Bits 0..5 to 74HCT4051 Row (H3) and Col (H4) select lines
  for (uint8_t q = 0; q < 6; q++) {
    if (kbdPins[q] != 255) {
      digitalWrite(kbdPins[q], ((muxLogic >> q) & 0x01) ? HIGH : LOW);
    }
  }

  // Decode Bits 7..6 exclusively onto 74HCT4066 Gates 1E, 2E, or 3E
  uint8_t modBits = (muxLogic >> 6) & 0x03;
  if (modBits == 0b01 && kbdPins[6] != 255)      digitalWrite(kbdPins[6], HIGH);
  else if (modBits == 0b10 && kbdPins[7] != 255) digitalWrite(kbdPins[7], HIGH);
  else if (modBits == 0b11 && kbdPins[8] != 255) {
    #ifndef DEBUG_SERIAL
    digitalWrite(kbdPins[8], HIGH); // Gate 3E on D6 (GPIO 43)
    #endif
  }

  delayMicroseconds(10);          // Allow 4051 decoders and 4066 gates to settle
  digitalWrite(kbdPins[10], LOW); // Pull 4051 Inhibit LOW to close matrix switch
}

void releaseMatrix() {
  digitalWrite(kbdPins[10], HIGH); // Open matrix first to prevent ghosting
  delayMicroseconds(10);
  if (kbdPins[6] != 255) digitalWrite(kbdPins[6], LOW);
  if (kbdPins[7] != 255) digitalWrite(kbdPins[7], LOW);
  #ifndef DEBUG_SERIAL
  if (kbdPins[8] != 255) digitalWrite(kbdPins[8], LOW);
  #endif
}

void ALDLOutput(uint8_t muxLogic, uint32_t holdMs) {
  latchMatrix(muxLogic);
  delay(holdMs);
  releaseMatrix();
}

void triggerReset() {
  releaseMatrix();
  #ifndef DEBUG_SERIAL
  if (kbdPins[9] != 255) {
    digitalWrite(kbdPins[9], HIGH); // Pulse Gate 4E (D7 / GPIO 44)
    delay(100);
    digitalWrite(kbdPins[9], LOW);
  }
  #else
  Serial.println("Reset/Restore triggered (Gate 4E disabled in DEBUG_SERIAL mode)");
  #endif
}

void selectSystemProfile(uint8_t newIdx, bool saveToNVS) {
  if (newIdx >= SYS_COUNT) newIdx = 0;
  releaseMatrix();
  activeSystemIdx = newIdx;

  if (saveToNVS) {
    preferences.putUChar("sys_id", activeSystemIdx);
  }

  #ifdef DEBUG_SERIAL
  Serial.print("Active Profile -> ");
  Serial.println(systemProfiles[activeSystemIdx].name);
  #endif

  blinkStatusLED(activeSystemIdx + 1);
}

// --- Native USB HID Keyboard Report Callback ---
static void onKeyboardReport(uint8_t modifiers, const uint8_t keys[6], void *) {
  uint8_t keycode = keys[0];

  if (keycode == 0) {
    if (directHoldMode) releaseMatrix();
    USBHostKeyboard.clear();
    return;
  }

  bool isShift = (modifiers & 0x02) || (modifiers & 0x20);

  // Single-Key Profile Rotation (Scroll Lock) & Hold Mode Toggle (Shift + Scroll Lock)
  if (keycode == KEY_CYCLE_PROFILE) {
    if (isShift) {
      releaseMatrix();
      directHoldMode = !directHoldMode;
      #ifdef DEBUG_SERIAL
      Serial.println(directHoldMode ? "Mode: Direct Hold (Gaming)" : "Mode: Pulsed (Typing)");
      #endif
      blinkStatusLED(directHoldMode ? 2 : 1, 60, 60);
    } else {
      selectSystemProfile((activeSystemIdx + 1) % SYS_COUNT, true);
    }
    USBHostKeyboard.clear();
    return;
  }

  // Dedicated Hardware Reset / Restore Line (Pause / Break)
  if (keycode == KEY_SYSTEM_RESET) {
    triggerReset();
    USBHostKeyboard.clear();
    return;
  }

  const SystemProfile& activeSys = systemProfiles[activeSystemIdx];
  uint8_t outMask = resolveKey(activeSys, modifiers, keycode);

  if (outMask != 0xFF) {
    #ifdef DEBUG_SERIAL
    Serial.print("[");
    Serial.print(activeSys.name);
    Serial.print("] HID 0x");
    Serial.print(keycode, HEX);
    Serial.print(" | Mod 0x");
    Serial.print(modifiers, HEX);
    Serial.print(" -> Mux ");
    printBinary8(outMask);
    #endif

    if (directHoldMode) latchMatrix(outMask);
    else                ALDLOutput(outMask, activeSys.matrixHoldMs);
  }

  USBHostKeyboard.clear();
}

void setup() {
  #ifdef LED_BUILTIN
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH);
  #endif

  for (uint8_t d = 0; d < 11; d++) {
    #ifdef DEBUG_SERIAL
    if (kbdPins[d] == D6 || kbdPins[d] == D7) continue; // Keep UART0 free for FTDI debug
    #endif
    if (kbdPins[d] != 255) {
      pinMode(kbdPins[d], OUTPUT);
      digitalWrite(kbdPins[d], LOW);
    }
  }
  digitalWrite(kbdPins[10], HIGH); // Keep 74HCT4051 Inhibit HIGH (open) at boot

  #ifdef DEBUG_SERIAL
  Serial.begin(115200);
  delay(1000);
  Serial.println("ESP32-S3 Retro Matrix Bridge — DEBUG_SERIAL Mode (Jumpers on 2-3)");
  #endif

  preferences.begin("retrobridge", false);
  uint8_t savedSys = preferences.getUChar("sys_id", DEFAULT_SYSTEM);
  if (savedSys >= SYS_COUNT) savedSys = DEFAULT_SYSTEM;
  selectSystemProfile(savedSys, false);

  USBHostKeyboard.registerWithHost();
  USBHostKeyboard.setNotifyOnChangeOnly(true);
  USBHostKeyboard.setReportCallback(onKeyboardReport, nullptr);

  if (!USBHost.begin()) {
    #ifdef DEBUG_SERIAL
    Serial.println("ERROR: USBHost.begin() failed");
    #endif
    return;
  }
}

void loop() {
  USBHost.task();
  delay(2);
}