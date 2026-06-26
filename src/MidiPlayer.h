#pragma once
#include <Arduino.h>
#include "HornController.h"
#include "SmfParser.h"

// ============================================================================
//  MidiPlayer — drives the horns from a parsed NoteEvent timeline.
//
//  Single-threaded by design: update() is polled from loop(). Playback does no
//  file I/O (the whole timeline is already in PSRAM) and loop() runs every few
//  microseconds, so polling micros() gives sub-millisecond note timing without
//  the hazards of a separate task. Plays once, then stops.
//
//  The event array is owned by the caller and must outlive playback.
// ============================================================================
class MidiPlayer {
  HornController*  horns_  = nullptr;
  const NoteEvent* events_ = nullptr;
  size_t           count_  = 0;
  size_t           idx_    = 0;
  uint32_t         startUs_ = 0;
  bool             playing_ = false;

public:
  void begin(HornController* h) { horns_ = h; }

  void start(const NoteEvent* events, size_t count) {
    events_  = events;
    count_   = count;
    idx_     = 0;
    startUs_ = micros();
    playing_ = (count > 0);
    if (!playing_) horns_->allOff();
  }

  void stop() {
    playing_ = false;
    idx_     = 0;
    horns_->allOff();
  }

  bool isPlaying() const { return playing_; }

  // Fire any events whose time has arrived. Returns true on the call where the
  // tune just finished (so the caller can return to idle).
  bool update() {
    if (!playing_) return false;
    const uint32_t elapsed = micros() - startUs_;
    while (idx_ < count_) {
      const NoteEvent& e = events_[idx_];
      if ((int32_t)(elapsed - e.timeUs) >= 0) {
        if (e.on) horns_->noteOn(e.pitchClass);
        else      horns_->noteOff(e.pitchClass);
        ++idx_;
      } else {
        break;
      }
    }
    if (idx_ >= count_) {
      playing_ = false;
      horns_->allOff();
      return true;
    }
    return false;
  }
};
