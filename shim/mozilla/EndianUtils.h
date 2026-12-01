#pragma once
#include <cstdint>
#include <cstring>

namespace mozilla {
struct BigEndian {
  static uint16_t readUint16(const void* ptr) {
    auto* p = static_cast<const uint8_t*>(ptr);
    return (uint16_t(p[0]) << 8) | p[1];
  }
  static uint32_t readUint32(const void* ptr) {
    auto* p = static_cast<const uint8_t*>(ptr);
    return (uint32_t(readUint16(p)) << 16) | readUint16(p + 2);
  }
  static uint64_t readUint64(const void* ptr) {
    auto* p = static_cast<const uint8_t*>(ptr);
    return (uint64_t(readUint32(p)) << 32) | readUint32(p + 4);
  }
  static int16_t readInt16(const void* ptr) { return int16_t(readUint16(ptr)); }
  static int32_t readInt32(const void* ptr) { return int32_t(readUint32(ptr)); }
  static int64_t readInt64(const void* ptr) { return int64_t(readUint64(ptr)); }
  static void writeUint16(void* ptr, uint16_t v) {
    auto* p = static_cast<uint8_t*>(ptr);
    p[0] = uint8_t(v >> 8);
    p[1] = uint8_t(v);
  }
  static void writeUint32(void* ptr, uint32_t v) {
    auto* p = static_cast<uint8_t*>(ptr);
    writeUint16(p, uint16_t(v >> 16));
    writeUint16(p + 2, uint16_t(v));
  }
  static void writeUint64(void* ptr, uint64_t v) {
    auto* p = static_cast<uint8_t*>(ptr);
    writeUint32(p, uint32_t(v >> 32));
    writeUint32(p + 4, uint32_t(v));
  }
};
using NetworkEndian = BigEndian;

struct LittleEndian {
  static uint16_t readUint16(const void* ptr) {
    auto* p = static_cast<const uint8_t*>(ptr);
    return uint16_t(p[0]) | (uint16_t(p[1]) << 8);
  }
  static uint32_t readUint32(const void* ptr) {
    auto* p = static_cast<const uint8_t*>(ptr);
    return uint32_t(readUint16(p)) | (uint32_t(readUint16(p + 2)) << 16);
  }
  static uint64_t readUint64(const void* ptr) {
    auto* p = static_cast<const uint8_t*>(ptr);
    return uint64_t(readUint32(p)) | (uint64_t(readUint32(p + 4)) << 32);
  }
  static void writeUint16(void* ptr, uint16_t v) {
    auto* p = static_cast<uint8_t*>(ptr);
    p[0] = uint8_t(v);
    p[1] = uint8_t(v >> 8);
  }
  static void writeUint32(void* ptr, uint32_t v) {
    auto* p = static_cast<uint8_t*>(ptr);
    writeUint16(p, uint16_t(v));
    writeUint16(p + 2, uint16_t(v >> 16));
  }
};
struct NativeEndian {
  template <typename T>
  static void swapFromLittleEndianInPlace(T*, size_t) {
    // x86_64 / arm64 little-endian host: no-op
  }
};
}  // namespace mozilla
