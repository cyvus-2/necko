#pragma once
#include <array>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <unordered_map>

namespace mozilla::psm {
constexpr size_t SHA512_LENGTH_IN_BYTES = 64;

struct SignatureCache {
  std::mutex lock;
  size_t capacity;
  std::unordered_map<std::string, bool> entries;
  explicit SignatureCache(uint16_t cap) : capacity(cap) {}
};

struct TrustCache {
  std::mutex lock;
  size_t capacity;
  std::unordered_map<std::string, uint8_t> entries;
  explicit TrustCache(uint16_t cap) : capacity(cap) {}
};

inline SignatureCache* signature_cache_new(uint16_t capacity) {
  return new SignatureCache(capacity);
}
inline void signature_cache_free(SignatureCache* c) { delete c; }
inline bool signature_cache_get(SignatureCache* c, const uint8_t* sha512) {
  if (!c || !sha512 || !c->capacity) return false;
  std::lock_guard<std::mutex> g(c->lock);
  return c->entries.find(std::string(reinterpret_cast<const char*>(sha512),
                                     SHA512_LENGTH_IN_BYTES)) !=
         c->entries.end();
}
inline void signature_cache_insert(SignatureCache* c, const uint8_t* sha512) {
  if (!c || !sha512 || !c->capacity) return;
  std::lock_guard<std::mutex> g(c->lock);
  if (c->entries.size() >= c->capacity) c->entries.clear();
  c->entries.emplace(
      std::string(reinterpret_cast<const char*>(sha512), SHA512_LENGTH_IN_BYTES),
      true);
}

inline TrustCache* trust_cache_new(uint16_t capacity) {
  return new TrustCache(capacity);
}
inline void trust_cache_free(TrustCache* c) { delete c; }
inline bool trust_cache_get(TrustCache* c, const uint8_t* sha512, uint8_t* trust) {
  if (!c || !sha512 || !trust || !c->capacity) return false;
  std::lock_guard<std::mutex> g(c->lock);
  auto it = c->entries.find(
      std::string(reinterpret_cast<const char*>(sha512), SHA512_LENGTH_IN_BYTES));
  if (it == c->entries.end()) return false;
  *trust = it->second;
  return true;
}
inline void trust_cache_insert(TrustCache* c, const uint8_t* sha512, uint8_t trust) {
  if (!c || !sha512 || !c->capacity) return;
  std::lock_guard<std::mutex> g(c->lock);
  if (c->entries.size() >= c->capacity) c->entries.clear();
  c->entries[std::string(reinterpret_cast<const char*>(sha512),
                         SHA512_LENGTH_IN_BYTES)] = trust;
}
inline void trust_cache_clear(TrustCache* c) {
  if (!c) return;
  std::lock_guard<std::mutex> g(c->lock);
  c->entries.clear();
}
}  // namespace mozilla::psm

using mozilla::psm::SignatureCache;
using mozilla::psm::TrustCache;
using mozilla::psm::signature_cache_new;
using mozilla::psm::signature_cache_free;
using mozilla::psm::signature_cache_get;
using mozilla::psm::signature_cache_insert;
using mozilla::psm::trust_cache_new;
using mozilla::psm::trust_cache_free;
using mozilla::psm::trust_cache_get;
using mozilla::psm::trust_cache_insert;
using mozilla::psm::trust_cache_clear;
