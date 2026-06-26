#pragma once
#include <Arduino.h>
#include <ESP32Encoder.h>
#include "config.h"

// A debounced, active-low (to-GND, internal pull-up) push button. Reports both
// the held level and a one-shot press edge.
class DebouncedButton {
  uint8_t  pin_       = 0;
  int      stable_    = HIGH;
  int      reading_   = HIGH;
  uint32_t changedAt_ = 0;
  bool     pressEdge_ = false;
  static const uint32_t DEBOUNCE_MS = 15;

public:
  void begin(uint8_t pin) {
    pin_ = pin;
    pinMode(pin_, INPUT_PULLUP);
    reading_ = stable_ = digitalRead(pin_);
  }
  void update() {
    int r = digitalRead(pin_);
    if (r != reading_) {
      reading_ = r;
      changedAt_ = millis();
    } else if (r != stable_ && millis() - changedAt_ >= DEBOUNCE_MS) {
      stable_ = r;
      if (r == LOW) pressEdge_ = true;   // active-low: pressed == LOW
    }
  }
  bool held() const { return stable_ == LOW; }
  bool pressed() {                       // one-shot on the press edge
    bool e = pressEdge_;
    pressEdge_ = false;
    return e;
  }
};

// ============================================================================
//  InputController — rotary encoder + its push-switch + the horn button.
//
//    encoderDelta()  : detent steps since last call (scroll the tune list)
//    selectPressed() : one-shot, encoder SW pushed (arm the highlighted tune)
//    hornHeld()      : true while the horn button is held (play the tune)
// ============================================================================
class InputController {
  ESP32Encoder enc_;
  int64_t      lastCount_ = 0;
  int32_t      accum_     = 0;
  DebouncedButton encSw_;
  DebouncedButton horn_;

public:
  void begin() {
    ESP32Encoder::useInternalWeakPullResistors = puType::up;
    enc_.attachHalfQuad(ENC_CLK, ENC_DT);
    enc_.clearCount();
    encSw_.begin(ENC_SW);
    horn_.begin(HORN_BTN_PIN);
  }

  void update() {
    encSw_.update();
    horn_.update();
  }

  int encoderDelta() {
    int64_t c = enc_.getCount();
    accum_ += (int32_t)(c - lastCount_);
    lastCount_ = c;
    int steps = accum_ / (int)ENC_COUNTS_PER_DETENT;
    accum_   -= steps * (int)ENC_COUNTS_PER_DETENT;
    return steps;
  }

  bool selectPressed() { return encSw_.pressed(); }
  bool hornHeld()      { return horn_.held(); }
};
