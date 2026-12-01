#pragma once
#include "nsString.h"
struct JSContext;
namespace xpc {
inline bool IsInAutomation() { return false; }
}
class nsContentUtils {
 public:
  static JSContext* GetCurrentJSContext() { return nullptr; }
  static void ASCIIToLower(nsAString& s) {
    for (auto& c : s) {
      if (c >= u'A' && c <= u'Z') c += 32;
    }
  }
  static void ASCIIToLower(nsACString& s) {
    for (auto& c : s) {
      if (c >= 'A' && c <= 'Z') c += 32;
    }
  }
  static void ASCIIToLower(const nsACString& src, nsACString& dst) {
    dst = src;
    ASCIIToLower(dst);
  }
  static void ASCIIToLower(const nsAString& src, nsAString& dst) {
    dst = src;
    ASCIIToLower(dst);
  }
};
