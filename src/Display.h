#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "config.h"

// ============================================================================
//  Display — the 1602 LCD UI.
//
//  Two lines, 16 cols. Each line is cached and only rewritten when its text
//  actually changes, so the slow I2C bus isn't hammered every loop and the
//  screen never flickers. All text is padded/truncated to exactly 16 chars.
// ============================================================================
class Display {
  LiquidCrystal_I2C lcd_{LCD_ADDR, LCD_COLS, LCD_ROWS};
  String cache_[2];

  void writeLine(uint8_t row, const String& s) {
    String t = s;
    if (t.length() > LCD_COLS) t = t.substring(0, LCD_COLS);
    while (t.length() < LCD_COLS) t += ' ';
    if (t == cache_[row]) return;
    cache_[row] = t;
    lcd_.setCursor(0, row);
    lcd_.print(t);
  }

  void show(const String& a, const String& b) { writeLine(0, a); writeLine(1, b); }

public:
  void begin() {
    Wire.begin(LCD_SDA, LCD_SCL);
    lcd_.init();
    lcd_.backlight();
    lcd_.clear();
    cache_[0] = ""; cache_[1] = "";
  }

  // Free-text two-liner (boot banner, errors, "no tunes", ...).
  void message(const String& a, const String& b) { show(a, b); }

  // Browsing the menu: tune name on top, position + armed flag below.
  void showBrowse(const String& name, int idx, int count, bool armed) {
    String pos = String(idx + 1) + "/" + String(count);
    show(name, pos + (armed ? "  * ARMED" : "  select?"));
  }

  void showPlaying(const String& name)  { show(name, "** PLAYING **"); }
  void showFinished(const String& name) { show(name, "done-release"); }
};
