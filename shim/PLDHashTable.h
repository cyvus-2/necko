#pragma once
#include <cstdint>
#include "mozilla/Atomics.h"
#include "nsTHashMap.h"
#include "nsString.h"
#include <unordered_set>

struct nsCStringASCIICaseInsensitiveHashKey {
  using KeyType = nsCString;
};

template <typename KeyClass>
class nsTHashtable {
 public:
  struct EntryType {
    nsCString mKey;
    const nsCString& GetKey() const { return mKey; }
    nsCString GetKey() { return mKey; }
  };

  bool IsEmpty() const { return mEntries.empty(); }
  uint32_t Count() const { return static_cast<uint32_t>(mEntries.size()); }
  void Clear() { mEntries.clear(); }

  static std::string Lower(const nsACString& s) {
    std::string out(s.data(), s.size());
    for (char& c : out) {
      if (c >= 'A' && c <= 'Z') c += 32;
    }
    return out;
  }

  EntryType* GetEntry(const nsACString& k) {
    auto it = mEntries.find(Lower(k));
    return it == mEntries.end() ? nullptr : it->second.get();
  }
  EntryType* PutEntry(const nsACString& k) {
    auto lk = Lower(k);
    auto& ptr = mEntries[lk];
    if (!ptr) {
      ptr = std::make_unique<EntryType>();
      ptr->mKey = k;
    }
    return ptr.get();
  }
  EntryType* PutEntry(const nsACString& k, const mozilla::fallible_t&) {
    return PutEntry(k);
  }
  void RemoveEntry(const nsACString& k) { mEntries.erase(Lower(k)); }

 private:
  std::unordered_map<std::string, std::unique_ptr<EntryType>> mEntries;
};
