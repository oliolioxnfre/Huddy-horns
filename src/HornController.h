#pragma once
#include <Arduino.h>
#include "config.h"

// ============================================================================
//  HornController — owns the 12 solenoid outputs.
//
//  MIDI notes are folded onto pitch classes (note % 12). Because many notes can
//  fold onto the same horn, each horn keeps an "active note" counter: the horn
//  turns on at the first note-on and only off once every overlapping note has
//  released. This stops one note's release from cutting another short.
// ============================================================================
class HornController {
  uint8_t active_[12] = {0};

  void drive(uint8_t pc, bool on) {
    digitalWrite(HORN_GPIO[pc], (on == HORN_ACTIVE_HIGH) ? HIGH : LOW);
#if DEBUG_SERIAL_NOTES
    Serial.printf("[%8lu ms] horn %2u  %s\n",
                  (unsigned long)millis(), pc, on ? "ON " : "off");
#endif
  }

public:
  void begin() {
    for (uint8_t i = 0; i < 12; i++) pinMode(HORN_GPIO[i], OUTPUT);
    allOff();
  }

  void noteOn(uint8_t pc) {
    pc %= 12;
    if (active_[pc]++ == 0) drive(pc, true);
  }

  void noteOff(uint8_t pc) {
    pc %= 12;
    if (active_[pc] > 0 && --active_[pc] == 0) drive(pc, false);
  }

  // Force every horn silent (boot, stop, end-of-tune). No debug spam.
  void allOff() {
    for (uint8_t i = 0; i < 12; i++) {
      active_[i] = 0;
      digitalWrite(HORN_GPIO[i], HORN_ACTIVE_HIGH ? LOW : HIGH);
    }
  }
};
