// Host harness: parse real .mid files with the firmware's SmfParser and print
// the resulting horn timeline. Validates VLQ/running-status decoding, the
// global tempo map, channel-10 filtering and pitch-class folding off-device.
//
//   g++ -std=c++17 -I src -I test/host/shims \
//       test/host/run_parser_test.cpp src/SmfParser.cpp -o /tmp/parsertest
#include "SmfParser.h"
#include <cstdio>

int main(int argc, char** argv) {
  static const char* NAMES[12] =
      {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
  for (int i = 1; i < argc; ++i) {
    File f;
    if (!f.load(argv[i])) { printf("cannot open %s\n", argv[i]); return 1; }
    PsramArray<NoteEvent> ev;
    SmfMeta m;
    bool ok = SmfParser::parse(f, ev, m);
    printf("=== %s ===\n", argv[i]);
    if (!ok) { printf("  PARSE FAILED\n"); continue; }
    printf("  fmt=%u trks=%u div=%u dur=%.3fs events=%zu\n",
           m.format, m.ntrks, m.division, m.durationUs / 1e6, ev.size());
    for (size_t k = 0; k < ev.size(); ++k)
      printf("  t=%7.3fs  %-2s %s\n",
             ev[k].timeUs / 1e6, NAMES[ev[k].pitchClass], ev[k].on ? "ON" : "off");
  }
  return 0;
}
