#pragma once
#include <cstdint>
#include "nsISupports.h"

class nsIInputStreamCallback;
class nsIOutputStreamCallback;
class nsIEventTarget;
class nsIInputStream;
class nsIOutputStream;

using nsWriteSegmentFun = nsresult (*)(nsIInputStream*, void*, const char*,
                                       uint32_t, uint32_t, uint32_t*);
using nsReadSegmentFun = nsresult (*)(nsIOutputStream*, void*, char*, uint32_t,
                                      uint32_t, uint32_t*);

#define NS_IINPUTSTREAM_IID \
  {0x53cdbc97, 0xc2d7, 0x4e30, {0xb2, 0xc3, 0x45, 0xb2, 0xee, 0x79, 0xdb, 0x18}}
#define NS_IASYNCOUTPUTSTREAM_IID \
  {0xbeb632d3, 0xd77a, 0x4690, {0x91, 0xdb, 0x2a, 0xbf, 0x9a, 0xeb, 0xa4, 0x67}}
#define NS_IASYNCINPUTSTREAM_IID \
  {0xa5f255ab, 0x4801, 0x4161, {0x88, 0x16, 0x27, 0x7a, 0xc9, 0x2f, 0x6a, 0xd1}}
#define NS_IOUTPUTSTREAM_IID \
  {0x0d0acd2a, 0x61b4, 0x11d4, {0x98, 0x77, 0x00, 0xc0, 0x4f, 0xa0, 0xcf, 0x4a}}

class nsIInputStream : public nsISupports {
 public:
  NS_INLINE_DECL_STATIC_IID(NS_IINPUTSTREAM_IID)
  virtual nsresult Close() = 0;
  virtual nsresult Available(uint64_t* aResult) = 0;
  virtual nsresult Read(char* aBuf, uint32_t aCount, uint32_t* aResult) = 0;
  using ReadSegmentFun = nsresult (*)(nsIInputStream*, void*, const char*,
                                      uint32_t, uint32_t, uint32_t*);
  virtual nsresult ReadSegments(ReadSegmentFun aWriter, void* aClosure,
                                uint32_t aCount, uint32_t* aResult) = 0;
  virtual nsresult IsNonBlocking(bool* aResult) = 0;
  virtual nsresult StreamStatus() { return NS_OK; }
};

class nsIAsyncInputStream : public nsIInputStream {
 public:
  NS_INLINE_DECL_STATIC_IID(NS_IASYNCINPUTSTREAM_IID)
  enum : uint32_t { WAIT_CLOSURE_ONLY = 1 << 0 };
  virtual nsresult CloseWithStatus(nsresult aStatus) = 0;
  virtual nsresult AsyncWait(nsIInputStreamCallback* aCallback, uint32_t aFlags,
                             uint32_t aRequestedCount,
                             nsIEventTarget* aEventTarget) = 0;
};

class nsIInputStreamCallback : public nsISupports {
 public:
  virtual nsresult OnInputStreamReady(nsIAsyncInputStream* aStream) = 0;
};

class nsIOutputStream : public nsISupports {
 public:
  NS_INLINE_DECL_STATIC_IID(NS_IOUTPUTSTREAM_IID)
  virtual nsresult Close() = 0;
  virtual nsresult Flush() = 0;
  virtual nsresult StreamStatus() { return NS_OK; }
  virtual nsresult Write(const char* aBuf, uint32_t aCount, uint32_t* aResult) = 0;
  virtual nsresult WriteFrom(nsIInputStream*, uint32_t, uint32_t*) {
    return NS_ERROR_NOT_IMPLEMENTED;
  }
  using WriteSegmentFun = nsresult (*)(nsIOutputStream*, void*, char*, uint32_t,
                                       uint32_t, uint32_t*);
  virtual nsresult WriteSegments(WriteSegmentFun, void*, uint32_t, uint32_t*) {
    return NS_ERROR_NOT_IMPLEMENTED;
  }
  virtual nsresult IsNonBlocking(bool* aResult) = 0;
};

class nsIAsyncOutputStream : public nsIOutputStream {
 public:
  NS_INLINE_DECL_STATIC_IID(NS_IASYNCOUTPUTSTREAM_IID)
  enum : uint32_t { WAIT_CLOSURE_ONLY = 1 << 0 };
  virtual nsresult CloseWithStatus(nsresult aStatus) = 0;
  virtual nsresult AsyncWait(nsIOutputStreamCallback* aCallback, uint32_t aFlags,
                             uint32_t aRequestedCount,
                             nsIEventTarget* aEventTarget) = 0;
};

class nsIOutputStreamCallback : public nsISupports {
 public:
  virtual nsresult OnOutputStreamReady(nsIAsyncOutputStream* aStream) = 0;
};

#define NS_DECL_NSIINPUTSTREAM                                                \
  NS_IMETHOD Close() override;                                                \
  NS_IMETHOD Available(uint64_t* aResult) override;                           \
  NS_IMETHOD StreamStatus() override;                                         \
  NS_IMETHOD Read(char* aBuf, uint32_t aCount, uint32_t* aResult) override;   \
  NS_IMETHOD ReadSegments(ReadSegmentFun aWriter, void* aClosure,             \
                          uint32_t aCount, uint32_t* aResult) override;       \
  NS_IMETHOD IsNonBlocking(bool* aResult) override;

#define NS_DECL_NSIASYNCINPUTSTREAM                                           \
  NS_IMETHOD CloseWithStatus(nsresult aStatus) override;                      \
  NS_IMETHOD AsyncWait(nsIInputStreamCallback* aCallback, uint32_t aFlags,    \
                       uint32_t aRequestedCount,                              \
                       nsIEventTarget* aEventTarget) override;

#define NS_DECL_NSIOUTPUTSTREAM                                               \
  NS_IMETHOD Close() override;                                                \
  NS_IMETHOD Flush() override;                                                \
  NS_IMETHOD StreamStatus() override;                                         \
  NS_IMETHOD Write(const char* aBuf, uint32_t aCount,                         \
                   uint32_t* aResult) override;                               \
  NS_IMETHOD WriteFrom(nsIInputStream* aFromStream, uint32_t aCount,          \
                       uint32_t* aResult) override;                           \
  NS_IMETHOD WriteSegments(WriteSegmentFun aReader, void* aClosure,           \
                           uint32_t aCount, uint32_t* aResult) override;      \
  NS_IMETHOD IsNonBlocking(bool* aResult) override;

#define NS_DECL_NSIASYNCOUTPUTSTREAM                                          \
  NS_IMETHOD CloseWithStatus(nsresult aStatus) override;                      \
  NS_IMETHOD AsyncWait(nsIOutputStreamCallback* aCallback, uint32_t aFlags,   \
                       uint32_t aRequestedCount,                              \
                       nsIEventTarget* aEventTarget) override;
