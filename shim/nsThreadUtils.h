#pragma once
#include <functional>
#include <tuple>
#include "nsCOMPtr.h"
#include "nsError.h"
#include "nsISupports.h"

inline bool NS_IsMainThread() { return true; }
inline bool OnSocketThread() { return true; }
inline bool XRE_IsParentProcess() { return true; }
inline bool XRE_IsSocketProcess() { return false; }
inline bool XRE_IsUtilityProcess() { return false; }
inline bool XRE_IsContentProcess() { return false; }

class nsIRunnable : public nsISupports {
 public:
  virtual nsresult Run() = 0;
};

namespace mozilla {
class Runnable : public nsIRunnable {
 public:
  NS_INLINE_DECL_THREADSAFE_REFCOUNTING(Runnable)
  nsresult QueryInterface(REFNSIID, void**) override { return NS_NOINTERFACE; }
  explicit Runnable(const char* = nullptr) {}
  nsresult Run() override { return NS_OK; }
 protected:
  ~Runnable() override = default;
};

template <typename F>
class FunctionRunnable final : public Runnable {
 public:
  explicit FunctionRunnable(const char* name, F&& f)
      : Runnable(name), mFunc(std::move(f)) {}
  nsresult Run() override {
    mFunc();
    return NS_OK;
  }
 private:
  F mFunc;
};
}  // namespace mozilla

template <typename F>
inline already_AddRefed<mozilla::Runnable> NS_NewRunnableFunction(
    const char* name, F&& f) {
  return MakeAndAddRef<mozilla::FunctionRunnable<std::decay_t<F>>>(
      name, std::forward<F>(f));
}

namespace mozilla {
template <typename Obj, typename Method, typename... Args>
inline already_AddRefed<Runnable> NewRunnableMethod(const char* name,
                                                    Obj* obj,
                                                    Method method,
                                                    Args&&... args) {
  RefPtr<Obj> hold(obj);
  auto tup = std::make_tuple(std::forward<Args>(args)...);
  return NS_NewRunnableFunction(
      name, [hold = std::move(hold), method, tup = std::move(tup)]() mutable {
        std::apply([&](auto&&... a) { (hold.get()->*method)(std::forward<decltype(a)>(a)...); },
                   std::move(tup));
      });
}
template <typename Storage, typename Obj, typename Method, typename... Args>
inline already_AddRefed<Runnable> NewRunnableMethod(const char* name,
                                                    Obj* obj,
                                                    Method method,
                                                    Args&&... args) {
  return NewRunnableMethod(name, obj, method, std::forward<Args>(args)...);
}
}  // namespace mozilla

constexpr uint32_t NS_DISPATCH_NORMAL = 0;
constexpr uint32_t NS_DISPATCH_SYNC = 1;
constexpr uint32_t NS_DISPATCH_AT_END = 2;

class nsIEventTarget : public nsISupports {
 public:
  NS_INLINE_DECL_THREADSAFE_REFCOUNTING(nsIEventTarget)
  nsresult QueryInterface(REFNSIID, void**) override { return NS_NOINTERFACE; }
  virtual nsresult Dispatch(already_AddRefed<nsIRunnable> r, uint32_t = 0) {
    RefPtr<nsIRunnable> run(std::move(r));
    return run ? run->Run() : NS_OK;
  }
  virtual nsresult Dispatch(nsIRunnable* r, uint32_t = 0) {
    return r ? r->Run() : NS_OK;
  }
};
using nsISerialEventTarget = nsIEventTarget;
using nsIThread = nsIEventTarget;

inline nsIThread* NS_GetMainThread() {
  static RefPtr<nsIThread> mainThread = new nsIThread();
  return mainThread.get();
}
inline nsresult NS_GetMainThread(nsIThread** aOut) {
  *aOut = NS_GetMainThread();
  if (*aOut) (*aOut)->AddRef();
  return NS_OK;
}
inline nsresult NS_DispatchToMainThread(already_AddRefed<nsIRunnable> r) {
  return NS_GetMainThread()->Dispatch(std::move(r));
}
inline nsresult NS_DispatchToMainThread(nsIRunnable* r) {
  return NS_GetMainThread()->Dispatch(r);
}
inline nsresult DispatchToCurrent(already_AddRefed<nsIRunnable> r) {
  return NS_GetMainThread()->Dispatch(std::move(r));
}
inline nsresult DispatchToCurrent(nsIRunnable* r) {
  return NS_GetMainThread()->Dispatch(r);
}
