// Just enough of Arduino to compile MeshCore's ArduinoSerialInterface.cpp
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <deque>
struct Stream {
  std::deque<uint8_t> in, out;
  int available() { return in.size(); }
  int read() { if (in.empty()) return -1; int c = in.front(); in.pop_front(); return c; }
  size_t write(const uint8_t* b, size_t n) { out.insert(out.end(), b, b + n); return n; }
};
