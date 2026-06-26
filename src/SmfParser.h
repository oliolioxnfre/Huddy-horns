#pragma once
#include <Arduino.h>
#include <FS.h>
#include "PsramArray.h"

// A single solenoid action on the playback timeline, in absolute microseconds
// from the start of the tune. pitchClass is 0..11 (note % 12).
struct NoteEvent {
  uint32_t timeUs;
  uint8_t  pitchClass;
  bool     on;
};

struct SmfMeta {
  uint16_t format;      // 0, 1, or 2
  uint16_t ntrks;       // declared track count
  uint16_t division;    // raw division word (PPQN or SMPTE)
  uint32_t durationUs;  // time of the last event
  size_t   noteEvents;  // number of NoteEvents produced
};

// Parse a Standard MIDI File (Type 0 or 1) from `file` into a time-sorted list
// of NoteEvents in `out`.
//
//  - All tracks/channels are merged.
//  - MIDI channel 10 (percussion) is skipped.
//  - Note-on with velocity 0 is treated as note-off.
//  - Tempo meta events are applied across the whole file (global tempo map),
//    so `out` carries real microsecond timestamps and the player needs no
//    tempo logic of its own.
//
// Returns false on a malformed file or out-of-memory.
namespace SmfParser {
  bool parse(File& file, PsramArray<NoteEvent>& out, SmfMeta& meta);
}
