#include "SmfParser.h"
#include <string.h>
#include <algorithm>

namespace {

// Intermediate event with an absolute tick, before tempo is resolved to time.
// kind: 0 = tempo change, 1 = note off, 2 = note on. (Tempo sorts first within
// a tick so it applies before the notes at that tick.)
struct RawEvent {
  uint32_t tick;
  uint8_t  kind;
  uint8_t  pc;     // pitch class (note % 12) for note events
  uint32_t tempo;  // microseconds per quarter note, when kind == 0
};

inline uint32_t rd32(const uint8_t* p) {
  return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
         ((uint32_t)p[2] << 8)  |  (uint32_t)p[3];
}
inline uint16_t rd16(const uint8_t* p) {
  return ((uint16_t)p[0] << 8) | p[1];
}

}  // namespace

bool SmfParser::parse(File& file, PsramArray<NoteEvent>& out, SmfMeta& meta) {
  const size_t len = file.size();
  if (len < 14) return false;

  // Slurp the whole (small) file into PSRAM and parse from memory.
  PsramArray<uint8_t> buf;
  if (!buf.reserve(len)) return false;
  size_t got = 0;
  while (got < len) {
    int n = file.read(buf.begin() + got, len - got);
    if (n <= 0) break;
    got += n;
  }
  if (got != len) return false;
  buf.setSize(len);
  const uint8_t* d = buf.begin();

  // ---- Header chunk (MThd) ----
  if (memcmp(d, "MThd", 4) != 0) return false;
  const uint32_t headerLen = rd32(d + 4);
  const uint16_t format    = rd16(d + 8);
  const uint16_t ntrks     = rd16(d + 10);
  const uint16_t division  = rd16(d + 12);
  size_t pos = 8 + headerLen;  // first track chunk

  PsramArray<RawEvent> raw;

  // ---- Track chunks (MTrk) ----
  for (uint16_t t = 0; t < ntrks && pos + 8 <= len; ++t) {
    if (memcmp(d + pos, "MTrk", 4) != 0) break;  // misaligned; stop cleanly
    const uint32_t trackLen = rd32(d + pos + 4);
    const size_t   start    = pos + 8;
    size_t         end      = start + trackLen;
    if (end > len) end = len;

    size_t   p       = start;
    uint32_t absTick = 0;
    uint8_t  running = 0;  // running status byte

    while (p < end) {
      // Variable-length delta time.
      uint32_t delta = 0;
      uint8_t  c;
      do { c = d[p++]; delta = (delta << 7) | (c & 0x7F); } while ((c & 0x80) && p < end);
      absTick += delta;
      if (p >= end) break;

      // Status byte (or running status).
      uint8_t status = d[p];
      if (status & 0x80) { p++; if (status < 0xF0) running = status; }
      else               { status = running; if (!(status & 0x80)) break; }

      if (status == 0xFF) {                 // meta event
        if (p >= end) break;
        const uint8_t type = d[p++];
        uint32_t mlen = 0;
        do { c = d[p++]; mlen = (mlen << 7) | (c & 0x7F); } while ((c & 0x80) && p < end);
        if (type == 0x51 && mlen >= 3 && p + 3 <= end) {       // set tempo
          uint32_t tempo = ((uint32_t)d[p] << 16) | ((uint32_t)d[p + 1] << 8) | d[p + 2];
          raw.push_back(RawEvent{absTick, 0, 0, tempo});
        }
        if (type == 0x2F) break;            // end of track
        p += mlen;
      } else if (status == 0xF0 || status == 0xF7) {  // sysex — skip
        uint32_t slen = 0;
        do { c = d[p++]; slen = (slen << 7) | (c & 0x7F); } while ((c & 0x80) && p < end);
        p += slen;
      } else {                              // channel voice message
        const uint8_t hi   = status & 0xF0;
        const uint8_t chan = status & 0x0F;
        if (hi == 0xC0 || hi == 0xD0) {     // program change / channel pressure: 1 data byte
          if (p < end) p++;
        } else {                            // everything else: 2 data bytes
          if (p + 2 > end) break;
          const uint8_t a = d[p], b = d[p + 1];
          p += 2;
          if (chan != 9) {                  // channel 10 (index 9) = percussion: skip
            const uint8_t pc = a % 12;
            if (hi == 0x90 && b > 0)                 raw.push_back(RawEvent{absTick, 2, pc, 0});
            else if (hi == 0x80 || (hi == 0x90 && b == 0)) raw.push_back(RawEvent{absTick, 1, pc, 0});
          }
        }
      }
    }
    pos = end;
  }

  // ---- Merge: sort all events by tick (tempo first within a tick) ----
  std::sort(raw.begin(), raw.end(), [](const RawEvent& a, const RawEvent& b) {
    if (a.tick != b.tick) return a.tick < b.tick;
    return a.kind < b.kind;
  });

  // ---- Sweep: convert ticks -> microseconds using the global tempo map ----
  const bool smpte = (division & 0x8000) != 0;
  uint32_t ticksPerSec = 1;
  uint16_t ppqn        = 480;
  if (smpte) {
    const int8_t  fpsNeg = (int8_t)(division >> 8);   // negative frames/sec
    const uint8_t tpf    = division & 0xFF;           // ticks per frame
    ticksPerSec = (uint32_t)(-fpsNeg) * tpf;
    if (ticksPerSec == 0) ticksPerSec = 1;
  } else {
    ppqn = division ? division : 480;
  }

  if (!out.reserve(raw.size())) return false;
  uint64_t curUs        = 0;
  uint32_t lastTick     = 0;
  uint32_t usPerQuarter = 500000;  // default 120 BPM
  for (size_t i = 0; i < raw.size(); ++i) {
    const RawEvent& e = raw[i];
    const uint32_t dt = e.tick - lastTick;
    lastTick = e.tick;
    if (smpte) curUs += (uint64_t)dt * 1000000ULL / ticksPerSec;
    else       curUs += (uint64_t)dt * usPerQuarter / ppqn;

    if (e.kind == 0) {
      usPerQuarter = e.tempo;
    } else {
      const uint32_t tus = (curUs > 0xFFFFFFFFULL) ? 0xFFFFFFFFUL : (uint32_t)curUs;
      out.push_back(NoteEvent{tus, e.pc, e.kind == 2});
    }
  }

  meta.format     = format;
  meta.ntrks      = ntrks;
  meta.division   = division;
  meta.durationUs = (curUs > 0xFFFFFFFFULL) ? 0xFFFFFFFFUL : (uint32_t)curUs;
  meta.noteEvents = out.size();
  return true;
}
