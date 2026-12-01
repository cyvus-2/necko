#pragma once
#include <vector>
#include "nsString.h"

enum class TokenizerFlags : uint32_t {
  Default = 0,
  IgnoreEmptyTokens = 1,
  IncludeEmptyTokenAtEnd = 2,
};
using nsTokenizerFlags = TokenizerFlags;

inline bool NS_IsAsciiWhitespace(char c) {
  return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\f';
}

template <bool (*IsWhitespace)(char) = NS_IsAsciiWhitespace,
          TokenizerFlags Flags = TokenizerFlags::Default>
class nsCCharSeparatedTokenizerTemplate {
 public:
  explicit nsCCharSeparatedTokenizerTemplate(const nsACString& aSource,
                                             char aDelim,
                                             TokenizerFlags aFlags = Flags) {
    size_t pos = 0;
    while (pos <= aSource.size()) {
      auto next = aSource.find(aDelim, pos);
      nsCString tok = (next == std::string::npos)
                          ? aSource.substr(pos)
                          : aSource.substr(pos, next - pos);
      size_t a = 0;
      while (a < tok.size() && IsWhitespace(tok[a])) ++a;
      size_t b = tok.size();
      while (b > a && IsWhitespace(tok[b - 1])) --b;
      tok = tok.substr(a, b - a);
      bool keep = true;
      if (tok.IsEmpty()) {
        if (aFlags == TokenizerFlags::IgnoreEmptyTokens) keep = false;
        if (next == std::string::npos && aFlags != TokenizerFlags::IncludeEmptyTokenAtEnd &&
            !mTokens.empty())
          keep = false;
      }
      if (keep) mTokens.push_back(std::move(tok));
      if (next == std::string::npos) break;
      pos = next + 1;
    }
  }
  bool hasMoreTokens() const { return mIdx < mTokens.size(); }
  nsCString nextToken() { return mTokens[mIdx++]; }
  std::vector<nsCString> ToRange() const { return mTokens; }

 private:
  std::vector<nsCString> mTokens;
  size_t mIdx = 0;
};

using nsCCharSeparatedTokenizer = nsCCharSeparatedTokenizerTemplate<>;
