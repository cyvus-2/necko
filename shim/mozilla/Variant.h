#pragma once
#include <utility>
#include <variant>

namespace mozilla {
template <typename T>
struct VariantType {
  explicit VariantType() = default;
};

template <typename... Fs>
struct VariantOverload : Fs... {
  using Fs::operator()...;
};
template <typename... Fs>
VariantOverload(Fs...) -> VariantOverload<Fs...>;

template <typename T>
struct AsVariantHelper {
  T val;
};

template <typename... Ts>
class Variant {
 public:
  template <typename T>
  Variant(AsVariantHelper<T>&& aVal) : mVar(std::move(aVal.val)) {}
  template <typename T, std::enable_if_t<!std::is_same_v<std::decay_t<T>, Variant>, int> = 0>
  explicit Variant(T&& aVal) : mVar(std::forward<T>(aVal)) {}
  template <typename T, typename... Args>
  explicit Variant(VariantType<T>, Args&&... aArgs)
      : mVar(std::in_place_type<T>, std::forward<Args>(aArgs)...) {}
  Variant(const Variant&) = default;
  Variant(Variant&&) = default;
  Variant& operator=(const Variant&) = default;
  Variant& operator=(Variant&&) = default;

  template <typename T>
  bool is() const {
    return std::holds_alternative<T>(mVar);
  }
  template <size_t Idx>
  bool is() const {
    return mVar.index() == Idx;
  }
  template <typename T>
  T& as() {
    return std::get<T>(mVar);
  }
  template <typename T>
  const T& as() const {
    return std::get<T>(mVar);
  }
  template <size_t Idx>
  auto& as() {
    return std::get<Idx>(mVar);
  }
  template <size_t Idx>
  const auto& as() const {
    return std::get<Idx>(mVar);
  }
  template <typename T, typename... Args>
  T& emplace(Args&&... aArgs) {
    return mVar.template emplace<T>(std::forward<Args>(aArgs)...);
  }
  template <typename... Matchers>
  auto match(Matchers&&... aMatchers) -> decltype(auto) {
    return std::visit(VariantOverload{std::forward<Matchers>(aMatchers)...}, mVar);
  }
  template <typename... Matchers>
  auto match(Matchers&&... aMatchers) const -> decltype(auto) {
    return std::visit(VariantOverload{std::forward<Matchers>(aMatchers)...}, mVar);
  }
  bool operator==(const Variant& o) const { return mVar == o.mVar; }
  bool operator!=(const Variant& o) const { return mVar != o.mVar; }

 private:
  std::variant<Ts...> mVar;
};

template <typename T>
AsVariantHelper<std::decay_t<T>> AsVariant(T&& v) {
  return AsVariantHelper<std::decay_t<T>>{std::forward<T>(v)};
}
}  // namespace mozilla
