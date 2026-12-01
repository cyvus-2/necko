#pragma once
#include <atomic>
#include <cstdint>
#include <cstring>

#include "mozilla/RefPtr.h"
#include "nscore.h"

struct nsID {
  uint32_t m0;
  uint16_t m1;
  uint16_t m2;
  uint8_t m3[8];
  bool Equals(const nsID& o) const {
    return std::memcmp(this, &o, sizeof(nsID)) == 0;
  }
};
using nsIID = nsID;
using nsCID = nsID;
using REFNSIID = const nsIID&;

#define NS_INLINE_DECL_STATIC_IID(iid)               \
  static const nsIID& GetIID() {                     \
    static constexpr nsIID kIID = iid;               \
    return kIID;                                     \
  }
#define NS_GET_IID(T) (T::GetIID())
#define NS_DEFINE_STATIC_IID_ACCESSOR(T, iid) NS_INLINE_DECL_STATIC_IID(iid)

#define NS_ISUPPORTS_IID \
  {0x00000000, 0x0000, 0x0000, {0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46}}

class nsISupports {
 public:
  NS_INLINE_DECL_STATIC_IID(NS_ISUPPORTS_IID)
  virtual nsresult QueryInterface(REFNSIID aIID, void** aInstancePtr) = 0;
  virtual uint32_t AddRef() = 0;
  virtual uint32_t Release() = 0;
  virtual ~nsISupports() = default;
};

#define NS_DECL_OWNINGTHREAD
#define NS_ASSERT_OWNINGTHREAD(_class) ((void)0)

#define NS_INLINE_DECL_PURE_VIRTUAL_REFCOUNTING \
 public:                                        \
  virtual uint32_t AddRef() = 0;                \
  virtual uint32_t Release() = 0;

#define NS_INLINE_DECL_REFCOUNTING_IMPL(T)           \
 public:                                             \
  uint32_t AddRef() { return ++mRefCnt; }            \
  uint32_t Release() {                               \
    uint32_t c = --mRefCnt;                          \
    if (c == 0) delete this;                         \
    return c;                                        \
  }                                                  \
 protected:                                          \
  std::atomic<uint32_t> mRefCnt{0};                  \
 public:

#define NS_INLINE_DECL_THREADSAFE_REFCOUNTING(T, ...) \
  NS_INLINE_DECL_REFCOUNTING_IMPL(T)
#define NS_INLINE_DECL_REFCOUNTING(T, ...) \
  NS_INLINE_DECL_REFCOUNTING_IMPL(T)

#define NS_DECL_ISUPPORTS                                               \
 public:                                                                \
  nsresult QueryInterface(REFNSIID aIID, void** aInstancePtr) override; \
  uint32_t AddRef() override;                                           \
  uint32_t Release() override;                                          \
 protected:                                                             \
  std::atomic<uint32_t> mRefCnt{0};                                     \
 public:

#define NS_DECL_THREADSAFE_ISUPPORTS NS_DECL_ISUPPORTS
#define NS_DECL_ISUPPORTS_INHERITED                                     \
 public:                                                                \
  nsresult QueryInterface(REFNSIID aIID, void** aInstancePtr) override; \
  uint32_t AddRef() override;                                           \
  uint32_t Release() override;

using MozExternalRefCountType = uint32_t;
using nsrefcnt = uint32_t;
#define NS_LOG_ADDREF(...) ((void)0)
#define NS_LOG_RELEASE(...) ((void)0)

#define NS_INLINE_DECL_REFCOUNTING_INHERITED(T, Base) \
 public:                                              \
  uint32_t AddRef() override { return Base::AddRef(); } \
  uint32_t Release() override { return Base::Release(); }

#define NS_IMPL_QUERY_INTERFACE0(T) \
  NS_INTERFACE_MAP_BEGIN(T)         \
  NS_INTERFACE_MAP_END

#define NS_IMPL_ADDREF(T) \
  uint32_t T::AddRef() { return ++mRefCnt; }
#define NS_IMPL_RELEASE(T)   \
  uint32_t T::Release() {    \
    uint32_t c = --mRefCnt;  \
    if (c == 0) delete this; \
    return c;                \
  }
#define NS_IMPL_ADDREF_INHERITED(T, Base) \
  uint32_t T::AddRef() { return Base::AddRef(); }
#define NS_IMPL_RELEASE_INHERITED(T, Base) \
  uint32_t T::Release() { return Base::Release(); }

#define NS_INTERFACE_MAP_BEGIN(T)                                          \
  nsresult T::QueryInterface(REFNSIID aIID, void** aInstancePtr) {         \
    if (!aInstancePtr) return NS_ERROR_INVALID_POINTER;                    \
    *aInstancePtr = nullptr;                                               \
    nsISupports* foundInterface = nullptr;

#define NS_INTERFACE_MAP_ENTRY(iface)                                      \
    if (aIID.Equals(NS_GET_IID(iface)))                                    \
      foundInterface = static_cast<iface*>(this);                          \
    else

#define NS_INTERFACE_MAP_ENTRY_CONDITIONAL(iface, cond)                    \
    if ((cond) && aIID.Equals(NS_GET_IID(iface)))                          \
      foundInterface = static_cast<iface*>(this);                          \
    else

#define NS_INTERFACE_MAP_ENTRY_AMBIGUOUS(iface, base)                      \
    if (aIID.Equals(NS_GET_IID(iface)))                                    \
      foundInterface = static_cast<iface*>(static_cast<base*>(this));      \
    else

#define NS_INTERFACE_MAP_ENTRY_CONCRETE(T)                                 \
    if (aIID.Equals(NS_GET_IID(T)))                                        \
      foundInterface = reinterpret_cast<nsISupports*>(this);               \
    else

#define NS_INTERFACE_MAP_END                                               \
    if (aIID.Equals(NS_GET_IID(nsISupports)))                              \
      foundInterface = reinterpret_cast<nsISupports*>(this);               \
    if (!foundInterface) return NS_NOINTERFACE;                            \
    AddRef();                                                              \
    *aInstancePtr = foundInterface;                                        \
    return NS_OK;                                                          \
  }

#define NS_INTERFACE_MAP_END_INHERITING(Base)                              \
    if (foundInterface) {                                                  \
      AddRef();                                                            \
      *aInstancePtr = foundInterface;                                      \
      return NS_OK;                                                        \
    }                                                                      \
    return Base::QueryInterface(aIID, aInstancePtr);                       \
  }

#define NS_IMPL_ISUPPORTS_SINGLE(T, I) \
  NS_IMPL_ADDREF(T)                    \
  NS_IMPL_RELEASE(T)                   \
  NS_INTERFACE_MAP_BEGIN(T)            \
  NS_INTERFACE_MAP_ENTRY(I)            \
  NS_INTERFACE_MAP_END

#define NS_IMPL_ISUPPORTS0(T) \
  NS_IMPL_ADDREF(T)           \
  NS_IMPL_RELEASE(T)          \
  NS_INTERFACE_MAP_BEGIN(T)   \
  NS_INTERFACE_MAP_END

#define NS_IMPL_ISUPPORTS1(T, I1) NS_IMPL_ISUPPORTS_SINGLE(T, I1)
#define NS_IMPL_ISUPPORTS2(T, I1, I2) \
  NS_IMPL_ADDREF(T)                   \
  NS_IMPL_RELEASE(T)                  \
  NS_INTERFACE_MAP_BEGIN(T)           \
  NS_INTERFACE_MAP_ENTRY(I1)          \
  NS_INTERFACE_MAP_ENTRY(I2)          \
  NS_INTERFACE_MAP_END
#define NS_IMPL_ISUPPORTS3(T, I1, I2, I3) \
  NS_IMPL_ADDREF(T)                       \
  NS_IMPL_RELEASE(T)                      \
  NS_INTERFACE_MAP_BEGIN(T)               \
  NS_INTERFACE_MAP_ENTRY(I1)              \
  NS_INTERFACE_MAP_ENTRY(I2)              \
  NS_INTERFACE_MAP_ENTRY(I3)              \
  NS_INTERFACE_MAP_END

#define _NS_GET_ISUPP_MACRO(_1, _2, _3, _4, NAME, ...) NAME
#define NS_IMPL_ISUPPORTS(...) \
  _NS_GET_ISUPP_MACRO(__VA_ARGS__, NS_IMPL_ISUPPORTS3, NS_IMPL_ISUPPORTS2, NS_IMPL_ISUPPORTS1, NS_IMPL_ISUPPORTS0)(__VA_ARGS__)

#define NS_IMPL_ISUPPORTS_INHERITED0(T, Base) \
  NS_IMPL_ADDREF_INHERITED(T, Base)           \
  NS_IMPL_RELEASE_INHERITED(T, Base)          \
  NS_INTERFACE_MAP_BEGIN(T)                   \
  NS_INTERFACE_MAP_END_INHERITING(Base)

#define NS_IMPL_ISUPPORTS_INHERITED(T, Base, ...) \
  NS_IMPL_ISUPPORTS_INHERITED0(T, Base)

#define NS_ADDREF(p) ((p)->AddRef())
#define NS_IF_ADDREF(p) do { if (p) (p)->AddRef(); } while (0)
#define NS_RELEASE(p) do { if (p) { (p)->Release(); (p) = nullptr; } } while (0)
#define NS_IF_RELEASE(p) NS_RELEASE(p)
