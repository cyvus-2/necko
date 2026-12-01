#pragma once
#include <cstdint>
#include <functional>
#include <memory>
#include <unordered_map>
#include <vector>

#include "mozilla/Maybe.h"
#include "mozilla/RefPtr.h"
#include "mozilla/UniquePtr.h"
#include "nsString.h"

struct nsCStringHashKey { using KeyType = nsCString; };
struct nsStringHashKey { using KeyType = nsString; };
struct nsUint32HashKey { using KeyType = uint32_t; };
struct nsUint64HashKey { using KeyType = uint64_t; };
template <typename T>
struct nsPtrHashKey { using KeyType = T*; };

template <typename KeyClass, typename ValueType>
class nsTHashMap {
 public:
  using KeyType = typename KeyClass::KeyType;
  using MapType = std::unordered_map<KeyType, ValueType>;

  uint32_t Count() const { return static_cast<uint32_t>(mMap.size()); }
  bool IsEmpty() const { return mMap.empty(); }
  void Clear() { mMap.clear(); }
  bool Contains(const KeyType& k) const { return mMap.find(k) != mMap.end(); }
  bool Get(const KeyType& k, ValueType* aOut) const {
    auto it = mMap.find(k);
    if (it == mMap.end()) return false;
    if (aOut) *aOut = it->second;
    return true;
  }
  ValueType Get(const KeyType& k) const {
    auto it = mMap.find(k);
    return it == mMap.end() ? ValueType{} : it->second;
  }
  mozilla::Maybe<ValueType> MaybeGet(const KeyType& k) const {
    auto it = mMap.find(k);
    if (it == mMap.end()) return mozilla::Nothing();
    return mozilla::Some(it->second);
  }
  void InsertOrUpdate(const KeyType& k, ValueType v) {
    mMap[k] = std::move(v);
  }
  template <typename F>
  auto WithEntryHandle(const KeyType& k, F&& f) {
    struct Handle {
      MapType& map;
      const KeyType& key;
      explicit operator bool() const { return map.find(key) != map.end(); }
      ValueType& Data() { return map.at(key); }
      void Insert(ValueType v) { map[key] = std::move(v); }
      ValueType& OrInsert(ValueType v) {
        auto it = map.find(key);
        if (it == map.end()) it = map.emplace(key, std::move(v)).first;
        return it->second;
      }
    };
    Handle h{mMap, k};
    return f(h);
  }
  void Remove(const KeyType& k) { mMap.erase(k); }
  bool Remove(const KeyType& k, ValueType* aOut) {
    auto it = mMap.find(k);
    if (it == mMap.end()) return false;
    if (aOut) *aOut = std::move(it->second);
    mMap.erase(it);
    return true;
  }

  class ValuesRange {
   public:
    explicit ValuesRange(const MapType& m) {
      mVals.reserve(m.size());
      for (const auto& kv : m) mVals.push_back(kv.second);
    }
    auto begin() const { return mVals.begin(); }
    auto end() const { return mVals.end(); }
   private:
    std::vector<ValueType> mVals;
  };
  ValuesRange Values() const { return ValuesRange(mMap); }

  auto begin() { return mMap.begin(); }
  auto end() { return mMap.end(); }
  auto begin() const { return mMap.begin(); }
  auto end() const { return mMap.end(); }

 private:
  MapType mMap;
};

template <typename KeyClass, typename T>
class nsRefPtrHashtable {
 public:
  using KeyType = typename KeyClass::KeyType;
  using MapType = std::unordered_map<KeyType, RefPtr<T>>;

  uint32_t Count() const { return static_cast<uint32_t>(mMap.size()); }
  bool IsEmpty() const { return mMap.empty(); }
  void Clear() { mMap.clear(); }
  bool Contains(const KeyType& k) const { return mMap.find(k) != mMap.end(); }
  T* GetWeak(const KeyType& k) const {
    auto it = mMap.find(k);
    return it == mMap.end() ? nullptr : it->second.get();
  }
  already_AddRefed<T> Get(const KeyType& k) const {
    auto it = mMap.find(k);
    return it == mMap.end() ? already_AddRefed<T>(nullptr) : do_AddRef(it->second.get());
  }
  bool Get(const KeyType& k, RefPtr<T>* aOut) const {
    auto it = mMap.find(k);
    if (it == mMap.end()) return false;
    if (aOut) *aOut = it->second;
    return true;
  }
  void InsertOrUpdate(const KeyType& k, RefPtr<T> v) { mMap[k] = std::move(v); }
  void Remove(const KeyType& k) { mMap.erase(k); }
  bool Remove(const KeyType& k, RefPtr<T>* aOut) {
    auto it = mMap.find(k);
    if (it == mMap.end()) return false;
    if (aOut) *aOut = std::move(it->second);
    mMap.erase(it);
    return true;
  }
  std::vector<RefPtr<T>> Values() const {
    std::vector<RefPtr<T>> vals;
    vals.reserve(mMap.size());
    for (const auto& kv : mMap) vals.push_back(kv.second);
    return vals;
  }
  class Iterator {
   public:
    explicit Iterator(MapType& m) : mMap(m), mIt(m.begin()) {}
    bool Done() const { return mIt == mMap.end(); }
    void Next() {
      if (mRemoved) {
        mRemoved = false;
      } else if (mIt != mMap.end()) {
        ++mIt;
      }
    }
    const KeyType& Key() const { return mIt->first; }
    T* Data() const { return mIt->second.get(); }
    RefPtr<T>& UserData() { return mIt->second; }
    void Remove() {
      mIt = mMap.erase(mIt);
      mRemoved = true;
    }
   private:
    MapType& mMap;
    typename MapType::iterator mIt;
    bool mRemoved = false;
  };
  Iterator Iter() { return Iterator(mMap); }
  auto begin() { return mMap.begin(); }
  auto end() { return mMap.end(); }
  auto begin() const { return mMap.begin(); }
  auto end() const { return mMap.end(); }

 private:
  MapType mMap;
};

template <typename KeyClass, typename T>
class nsClassHashtable {
 public:
  using KeyType = typename KeyClass::KeyType;
  using MapType = std::unordered_map<KeyType, mozilla::UniquePtr<T>>;

  uint32_t Count() const { return static_cast<uint32_t>(mMap.size()); }
  bool IsEmpty() const { return mMap.empty(); }
  void Clear() { mMap.clear(); }
  T* Get(const KeyType& k) const {
    auto it = mMap.find(k);
    return it == mMap.end() ? nullptr : it->second.get();
  }
  T* LookupOrInsert(const KeyType& k) {
    auto& ptr = mMap[k];
    if (!ptr) ptr = mozilla::MakeUnique<T>();
    return ptr.get();
  }
  T* GetOrInsertNew(const KeyType& k) { return LookupOrInsert(k); }
  template <typename F>
  T* WithEntryHandle(const KeyType& k, F&& f) {
    struct Handle {
      MapType& map;
      const KeyType& key;
      explicit operator bool() const { return map.find(key) != map.end(); }
      T* Data() const { return map.at(key).get(); }
      T* OrInsertWith(std::function<mozilla::UniquePtr<T>()> fn) {
        auto it = map.find(key);
        if (it == map.end()) {
          it = map.emplace(key, fn()).first;
        }
        return it->second.get();
      }
    };
    Handle h{mMap, k};
    return f(h);
  }
  void InsertOrUpdate(const KeyType& k, mozilla::UniquePtr<T> v) {
    mMap[k] = std::move(v);
  }
  void Remove(const KeyType& k) { mMap.erase(k); }
  auto begin() { return mMap.begin(); }
  auto end() { return mMap.end(); }
  auto begin() const { return mMap.begin(); }
  auto end() const { return mMap.end(); }

 private:
  MapType mMap;
};
