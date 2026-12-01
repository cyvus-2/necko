#pragma once
#include <type_traits>
#include <utility>
#include <variant>

namespace mozilla {
struct Ok {};

template <typename E>
struct GenericErrorResult {
  E mErrorValue;
  explicit GenericErrorResult(E aErr) : mErrorValue(std::move(aErr)) {}
};

template <typename E>
GenericErrorResult<std::decay_t<E>> Err(E&& aErr) {
  return GenericErrorResult<std::decay_t<E>>(std::forward<E>(aErr));
}

template <typename V, typename E>
class Result {
 public:
  using ok_type = V;
  using err_type = E;

  Result(V aVal) : mStorage(std::in_place_index<0>, std::move(aVal)) {}
  Result(GenericErrorResult<E> aErr)
      : mStorage(std::in_place_index<1>, std::move(aErr.mErrorValue)) {}
  template <typename E2, std::enable_if_t<std::is_convertible_v<E2, E>, int> = 0>
  Result(GenericErrorResult<E2> aErr)
      : mStorage(std::in_place_index<1>, E(std::move(aErr.mErrorValue))) {}

  bool isOk() const { return mStorage.index() == 0; }
  bool isErr() const { return mStorage.index() == 1; }
  V unwrap() { return std::move(std::get<0>(mStorage)); }
  const V& inspect() const { return std::get<0>(mStorage); }
  V& inspect() { return std::get<0>(mStorage); }
  E unwrapErr() { return std::move(std::get<1>(mStorage)); }
  const E& inspectErr() const { return std::get<1>(mStorage); }
  GenericErrorResult<E> propagateErr() { return Err(unwrapErr()); }
  V unwrapOr(V aDefault) { return isOk() ? unwrap() : std::move(aDefault); }

 private:
  std::variant<V, E> mStorage;
};

#define MOZ_TRY(expr)                         \
  do {                                        \
    auto _moz_try_res = (expr);               \
    if (_moz_try_res.isErr()) {               \
      return _moz_try_res.propagateErr();     \
    }                                         \
  } while (0)

#define MOZ_TRY_VAR(target, expr)             \
  do {                                        \
    auto _moz_try_res = (expr);               \
    if (_moz_try_res.isErr()) {               \
      return _moz_try_res.propagateErr();     \
    }                                         \
    (target) = _moz_try_res.unwrap();         \
  } while (0)
}  // namespace mozilla
