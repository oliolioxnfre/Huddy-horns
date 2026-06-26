#pragma once
#include <Arduino.h>
#include <LittleFS.h>
#include "config.h"

// ============================================================================
//  TuneLibrary — the file-source layer.
//
//  Mounts LittleFS and indexes every *.mid / *.midi file. This is the seam a
//  future BLE receiver plugs into: write incoming files to LittleFS, then call
//  rescan(). The player and UI never touch storage directly.
// ============================================================================
class TuneLibrary {
  String names_[MAX_TUNES];
  size_t count_ = 0;

  static bool isMid(const String& n) {
    int dot = n.lastIndexOf('.');
    if (dot < 0) return false;
    String ext = n.substring(dot + 1);
    ext.toLowerCase();
    return ext == "mid" || ext == "midi";
  }

public:
  // Mounts LittleFS (formatting on first run if needed) and scans for tunes.
  bool begin() {
    if (!LittleFS.begin(true)) return false;
    rescan();
    return true;
  }

  void rescan() {
    count_ = 0;
    File root = LittleFS.open("/");
    if (!root) return;
    for (File f = root.openNextFile(); f; f = root.openNextFile()) {
      if (!f.isDirectory() && isMid(f.name()) && count_ < MAX_TUNES) {
        names_[count_++] = f.name();
      }
    }
    // Simple alphabetical sort for a stable list order.
    for (size_t i = 0; i + 1 < count_; ++i)
      for (size_t j = i + 1; j < count_; ++j)
        if (names_[j] < names_[i]) { String t = names_[i]; names_[i] = names_[j]; names_[j] = t; }
  }

  size_t        count() const      { return count_; }
  const String& name(size_t i) const { return names_[i]; }

  File open(size_t i) {
    String path = names_[i];
    if (!path.startsWith("/")) path = "/" + path;
    return LittleFS.open(path, "r");
  }
};
