// ============================================================================
//  Huddy Horns — 12-note musical car-horn kit
//
//  ESP32-S3 reads Standard MIDI Files from internal flash (LittleFS), parses
//  them into a microsecond-accurate note timeline in PSRAM, and drives 12
//  solenoids (3x 4-channel MOSFET boards) to honk the tune. Notes fold onto the
//  12 horns via (note % 12).
//
//  UI:
//    - Rotary encoder rotate -> scroll the tune list on the 1602 LCD
//    - Encoder push (SW)     -> select/arm the highlighted tune
//    - Horn button (hold)    -> play the armed tune; release stops instantly
// ============================================================================
#include <Arduino.h>
#include <Wire.h>
#include "config.h"
#include "PsramArray.h"
#include "SmfParser.h"
#include "HornController.h"
#include "MidiPlayer.h"
#include "TuneLibrary.h"
#include "InputController.h"
#include "Display.h"

static HornController        horns;
static TuneLibrary           library;
static MidiPlayer            player;
static InputController       input;
static Display               display;
static PsramArray<NoteEvent> timeline;   // parsed events for the tune being played

enum class State { MENU, PLAYING, FINISHED };
static State state  = State::MENU;
static int   cursor = 0;   // highlighted tune in the list
static int   armed  = 0;   // selected tune the horn will play

static void drawBrowse() {
  if (library.count() == 0) { display.message("Huddy Horns", "No tunes found"); return; }
  display.showBrowse(library.name(cursor), cursor, (int)library.count(), cursor == armed);
}

static void i2cScan() {
  Serial.print(F("I2C scan:"));
  bool any = false;
  for (uint8_t a = 1; a < 127; ++a) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) { Serial.printf(" 0x%02X", a); any = true; }
  }
  Serial.println(any ? "" : " (none — check LCD wiring/address)");
}

// Parse + start the armed tune. Returns true if playback began.
static bool startArmedTune() {
  File f = library.open(armed);
  if (!f) { display.message("Open failed", library.name(armed)); return false; }

  timeline.clear();
  SmfMeta meta;
  const uint32_t t0 = millis();
  bool ok = SmfParser::parse(f, timeline, meta);
  f.close();
  if (!ok) {
    Serial.println(F("  ! parse failed"));
    display.message("Parse failed", library.name(armed));
    return false;
  }

  Serial.printf("  playing \"%s\": fmt %u, %u trk, %u events, %.1fs (%lu ms)\n",
                library.name(armed).c_str(), meta.format, meta.ntrks,
                (unsigned)meta.noteEvents, meta.durationUs / 1e6f,
                (unsigned long)(millis() - t0));

  player.start(timeline.begin(), timeline.size());
  display.showPlaying(library.name(armed));
  return true;
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println(F("\n=== Huddy Horns ==="));

  horns.begin();             // FIRST: drive all 12 solenoids LOW (grounded/silent)
  player.begin(&horns);
  input.begin();
  display.begin();
  display.message("Huddy Horns", "starting...");

  i2cScan();
  if (!library.begin())
    Serial.println(F("LittleFS mount FAILED — check partition table / filesystem image."));

  Serial.printf("PSRAM free: %u bytes\n", (unsigned)ESP.getFreePsram());
  Serial.printf("Tunes found: %u\n", (unsigned)library.count());
  for (size_t i = 0; i < library.count(); ++i)
    Serial.printf("  [%u] %s\n", (unsigned)(i + 1), library.name(i).c_str());

  Serial.println(F("Encoder: scroll. Push: select. Horn button: hold to play."));
  drawBrowse();
}

void loop() {
  input.update();

  switch (state) {
    case State::MENU: {
      int d = input.encoderDelta();
      if (d != 0 && library.count() > 0) {
        int n = (int)library.count();
        cursor = ((cursor + d) % n + n) % n;   // wrap both directions
        drawBrowse();
      }
      if (input.selectPressed() && library.count() > 0) {
        armed = cursor;
        Serial.printf("  armed: %s\n", library.name(armed).c_str());
        drawBrowse();                          // refresh to show "* ARMED"
      }
      if (input.hornHeld() && library.count() > 0) {
        if (startArmedTune()) state = State::PLAYING;
      }
      break;
    }

    case State::PLAYING: {
      bool finished = player.update();
      if (!input.hornHeld()) {                 // released -> cut off immediately
        player.stop();
        Serial.println(F("  released."));
        state = State::MENU;
        drawBrowse();
      } else if (finished) {                   // played all the way through while held
        Serial.println(F("  done (held)."));
        display.showFinished(library.name(armed));
        state = State::FINISHED;
      }
      break;
    }

    case State::FINISHED: {                    // tune ended but horn still held
      if (!input.hornHeld()) {
        state = State::MENU;
        drawBrowse();
      }
      break;
    }
  }
}
