#pragma once
#include <Arduino.h>
#include <esp_heap_caps.h>

// ============================================================================
//  PsramArray<T> — a minimal growable array backed by PSRAM.
//
//  The parsed MIDI timeline can be large, so it lives in the 8 MB PSRAM rather
//  than the ~320 KB internal heap. Falls back to internal RAM if PSRAM is
//  unavailable. No exceptions: allocation failure returns false from the caller.
// ============================================================================
template <typename T>
class PsramArray {
  T*     data_ = nullptr;
  size_t size_ = 0;
  size_t cap_  = 0;

public:
  PsramArray() = default;
  ~PsramArray() { if (data_) free(data_); }

  PsramArray(const PsramArray&)            = delete;
  PsramArray& operator=(const PsramArray&) = delete;

  // Ensure capacity for at least n elements. Returns false on OOM.
  bool reserve(size_t n) {
    if (n <= cap_) return true;
    T* p = static_cast<T*>(heap_caps_realloc(data_, n * sizeof(T), MALLOC_CAP_SPIRAM));
    if (!p) p = static_cast<T*>(heap_caps_realloc(data_, n * sizeof(T), MALLOC_CAP_8BIT));
    if (!p) return false;
    data_ = p;
    cap_  = n;
    return true;
  }

  // Append. Returns false on OOM (element not added).
  bool push_back(const T& v) {
    if (size_ == cap_) {
      size_t nc = cap_ ? cap_ * 2 : 64;
      if (!reserve(nc)) return false;
    }
    data_[size_++] = v;
    return true;
  }

  // Mark the first n elements as valid (used after a bulk read into begin()).
  void setSize(size_t n) { if (n <= cap_) size_ = n; }

  void   clear()             { size_ = 0; }
  size_t size() const        { return size_; }
  T*     begin()             { return data_; }
  T*     end()               { return data_ + size_; }
  T&       operator[](size_t i)       { return data_[i]; }
  const T& operator[](size_t i) const { return data_[i]; }
};
