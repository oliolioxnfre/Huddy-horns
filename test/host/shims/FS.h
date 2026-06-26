// Host-test shim — a File that reads a real file off disk into memory.
#pragma once
#include <cstdio>
#include <cstdint>
#include <cstddef>
#include <cstring>
#include <algorithm>
#include <vector>

class File {
  std::vector<uint8_t> data_;
  size_t pos_ = 0;
public:
  bool load(const char* path) {
    FILE* f = fopen(path, "rb");
    if (!f) return false;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    data_.resize(n > 0 ? n : 0);
    if (n > 0) { size_t r = fread(data_.data(), 1, n, f); (void)r; }
    fclose(f);
    return true;
  }
  size_t size() const { return data_.size(); }
  int read(uint8_t* dst, size_t len) {
    size_t n = std::min(len, data_.size() - pos_);
    memcpy(dst, data_.data() + pos_, n);
    pos_ += n;
    return (int)n;
  }
};
