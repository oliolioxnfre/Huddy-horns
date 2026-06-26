#pragma once
#include <Arduino.h>

// ============================================================================
//  Huddy Horns — pin map & build-time configuration  (ESP32-S3 DevKitC-1 N16R8)
// ============================================================================
//
//  Pins were chosen to avoid every reserved/unsafe GPIO on this module:
//    0, 3, 45, 46  -> strapping pins (affect boot)        => not used
//    19, 20        -> native USB D-/D+                     => not used
//    26..32        -> SPI flash                            => not used
//    33..37        -> octal PSRAM (the "R8")               => not used
//    43, 44        -> UART0 TX/RX (Serial monitor)         => not used
//
// ----------------------------------------------------------------------------
//  SOLENOID OUTPUTS (12)  — index = pitch class (0=C, 1=C#, ... 11=B)
// ----------------------------------------------------------------------------
//  Any MIDI note is folded onto these 12 horns via (note % 12). Each pin goes
//  to one MOSFET channel across your three 4-channel boards.
//
//  IDLE = GROUNDED: with HORN_ACTIVE_HIGH = true, a horn is silent when its
//  GPIO is driven LOW (0 V). begin() drives all 12 LOW before anything else, so
//  they sit grounded whenever a tune isn't actively playing.
//  NOTE: during the brief power-on/reset window (before firmware runs) ESP32
//  GPIOs are high-impedance. For a hardware guarantee that the horns can't blip
//  on boot, fit a 10k pulldown from each MOSFET gate to GND.
static const uint8_t HORN_GPIO[12] = {
  //  C   C#    D   D#    E    F   F#    G   G#    A   A#    B
      4,   5,   6,   7,  10,  11,  12,  13,  15,  16,  17,  18
};
static const bool HORN_ACTIVE_HIGH = true;   // GPIO HIGH energizes solenoid; LOW = grounded/silent

// ----------------------------------------------------------------------------
//  1602 LCD  (I2C / PCF8574 backpack) — 2 pins
// ----------------------------------------------------------------------------
//  GPIO 8/9 are the ESP32-S3 hardware I2C defaults, so the driver's internal
//  Wire init lands on the right pins automatically.
static const uint8_t LCD_SDA  = 8;
static const uint8_t LCD_SCL  = 9;
static const uint8_t LCD_ADDR = 0x27;        // common PCF8574 address; try 0x3F if the screen stays blank
static const uint8_t LCD_COLS = 16;
static const uint8_t LCD_ROWS = 2;

// ----------------------------------------------------------------------------
//  ROTARY ENCODER — 3 pins (scroll + push-to-select)
// ----------------------------------------------------------------------------
static const uint8_t ENC_CLK = 39;           // "CLK" / channel A
static const uint8_t ENC_DT  = 40;           // "DT"  / channel B
static const uint8_t ENC_SW  = 41;           // "SW"  / push switch (to GND) = select
static const uint8_t ENC_COUNTS_PER_DETENT = 2;  // half-quad decoding => ~2 counts/detent

// ----------------------------------------------------------------------------
//  HORN BUTTON — 1 pin (momentary: hold to honk the selected tune)
// ----------------------------------------------------------------------------
static const uint8_t HORN_BTN_PIN = 42;      // to GND, uses internal pull-up

// ----------------------------------------------------------------------------
//  Debug / limits
// ----------------------------------------------------------------------------
// When 1, every horn on/off is printed to Serial with a timestamp — lets you
// validate the whole MIDI pipeline with NO solenoids connected.
#define DEBUG_SERIAL_NOTES 1

static const size_t MAX_TUNES = 128;         // max .mid files indexed from LittleFS
