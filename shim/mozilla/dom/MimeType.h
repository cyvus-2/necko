#pragma once
#include "nsString.h"
#include "mozilla/UniquePtr.h"
namespace mozilla::dom {
class CMimeType {
 public:
  nsCString mType;
  nsCString mSubtype;
  nsCString mCharset;
  static UniquePtr<CMimeType> Parse(const nsACString& aStr) {
    auto slash = aStr.FindChar('/');
    if (slash == kNotFound) return nullptr;
    auto mt = MakeUnique<CMimeType>();
    auto semi = aStr.FindChar(';');
    nsCString mainPart = semi == kNotFound ? aStr : Substring(aStr, 0, semi);
    mt->mType = Substring(mainPart, 0, slash);
    mt->mSubtype = Substring(mainPart, slash + 1);
    mt->mType.Trim(" \t");
    mt->mSubtype.Trim(" \t");
    ToLowerCase(mt->mType);
    ToLowerCase(mt->mSubtype);
    if (semi != kNotFound) {
      nsCString rest = Substring(aStr, semi + 1);
      auto cs = rest.Find("charset=");
      if (cs != kNotFound) {
        nsCString v = Substring(rest, cs + 8);
        auto end = v.FindChar(';');
        if (end != kNotFound) v.Truncate(end);
        v.Trim(" \t\"'");
        mt->mCharset = v;
      }
    }
    return mt;
  }
  static bool Parse(const nsACString& aStr, nsACString& aOutType,
                    nsACString& aOutCharset) {
    auto mt = Parse(aStr);
    if (!mt) return false;
    mt->GetFullType(aOutType);
    aOutCharset = mt->mCharset;
    return true;
  }
  void GetFullType(nsACString& aOut) const {
    aOut = mType;
    aOut.Append('/');
    aOut.Append(mSubtype);
  }
  bool GetParameterValue(const nsACString& aName, nsACString& aOut) const {
    if (aName.LowerCaseEqualsLiteral("charset") && !mCharset.IsEmpty()) {
      aOut = mCharset;
      return true;
    }
    return false;
  }
};
}  // namespace mozilla::dom
using CMimeType = mozilla::dom::CMimeType;
