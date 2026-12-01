#pragma once
#include <charconv>
#include <cstdint>
#include <cstring>
#include <string>
#include "nsString.h"

namespace mozilla {
class Tokenizer {
 public:
  struct Token {
    int value = -1;
    static Token Char(char c) { return {static_cast<unsigned char>(c)}; }
    static Token EndOfFile() { return {-1}; }
    bool Equals(Token t) const { return value == t.value; }
  };

  explicit Tokenizer(const nsACString& aInput, const char* aWhitespaces = nullptr,
                     const char* aAdditionalWordChars = nullptr)
      : mInput(aInput),
        mWhitespaces(aWhitespaces ? aWhitespaces : " \t"),
        mWordChars(aAdditionalWordChars ? aAdditionalWordChars : "") {}

  bool CheckChar(char c) {
    if (mPos < mInput.size() && mInput[mPos] == c) {
      ++mPos;
      return true;
    }
    return false;
  }
  bool CheckEOF() const { return mPos >= mInput.size(); }
  bool CheckWhite() {
    if (mPos < mInput.size() &&
        mWhitespaces.find(mInput[mPos]) != std::string::npos) {
      ++mPos;
      return true;
    }
    return false;
  }
  void SkipWhites() {
    while (CheckWhite()) {}
  }
  bool ReadWord(nsACString& aOut) {
    size_t start = mPos;
    while (mPos < mInput.size()) {
      char c = mInput[mPos];
      bool isWord = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                    (c >= '0' && c <= '9') ||
                    mWordChars.find(c) != std::string::npos;
      if (!isWord) break;
      ++mPos;
    }
    if (mPos == start) return false;
    aOut.Assign(mInput.data() + start, mPos - start);
    return true;
  }
  bool ReadInteger(uint32_t* aOut) {
    auto start = mInput.data() + mPos, end = mInput.data() + mInput.size();
    auto parsed = std::from_chars(start, end, *aOut);
    if (parsed.ec != std::errc{}) return false;
    mPos += size_t(parsed.ptr - start);
    return true;
  }
  bool Next(Token& t) {
    mLast = mPos;
    t = CheckEOF() ? Token::EndOfFile() : Token::Char(mInput[mPos++]);
    return true;
  }
  void Rollback() { mPos = mLast; }
  void SkipUntil(Token t) {
    while (!CheckEOF() && static_cast<unsigned char>(mInput[mPos]) != t.value)
      ++mPos;
  }
  void SkipUntil(char delim) {
    while (!CheckEOF() && mInput[mPos] != delim) ++mPos;
  }
  bool ReadUntil(char delim, nsACString& aOut) {
    size_t start = mPos;
    while (!CheckEOF() && mInput[mPos] != delim) ++mPos;
    aOut.Assign(mInput.data() + start, mPos - start);
    return true;
  }
  bool Check(const char* lit) {
    size_t n = std::strlen(lit);
    if (mPos + n <= mInput.size() && mInput.compare(mPos, n, lit) == 0) {
      mPos += n;
      return true;
    }
    return false;
  }
  bool CheckWord(const char* lit) { return Check(lit); }

 private:
  nsCString mInput;
  std::string mWhitespaces;
  std::string mWordChars;
  size_t mPos = 0;
  size_t mLast = 0;
};
}  // namespace mozilla
