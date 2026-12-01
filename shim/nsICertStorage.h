#pragma once
#include "nsCOMPtr.h"
#include "nsISupports.h"
#include "nsString.h"
#include "nsTArray.h"

#define NS_CERT_STORAGE_CID \
  {0x16e9223c, 0x3b60, 0x4164, {0x9d, 0x2b, 0x16, 0x56, 0x31, 0x14, 0x37, 0x1e}}
#define NS_ICERTSTORAGE_IID \
  {0x327100a7, 0x3401, 0x45ef, {0xb4, 0xcf, 0x4f, 0x4c, 0x09, 0x89, 0x77, 0x05}}

#define NS_ICRLITETIMESTAMP_IID \
  {0x8c7b1e23, 0x4567, 0x489a, {0xbc, 0xde, 0xf0, 0x12, 0x34, 0x56, 0x78, 0x90}}

class nsICRLiteTimestamp : public nsISupports {
 public:
  NS_INLINE_DECL_STATIC_IID(NS_ICRLITETIMESTAMP_IID)
  virtual nsresult GetLogID(nsTArray<uint8_t>& aLogID) = 0;
  virtual nsresult GetTimestamp(uint64_t* aTimestamp) = 0;
};

#define NS_DECL_NSICRLITETIMESTAMP                                \
  NS_IMETHOD GetLogID(nsTArray<uint8_t>& aLogID) override;        \
  NS_IMETHOD GetTimestamp(uint64_t* aTimestamp) override;

class nsICertStorage : public nsISupports {
 public:
  NS_INLINE_DECL_STATIC_IID(NS_ICERTSTORAGE_IID)
  enum : int16_t {
    STATE_UNSET = 0,
    STATE_ENFORCE = 1,
    STATE_NOT_ENFORCE = 2,
    STATE_NOT_COVERED = 3,
    STATE_NOT_ENROLLED = 4,
    STATE_NO_FILTER = 5,
    STATE_CERT_REVOKED = 6,
    STATE_CERT_NOT_REVOKED = 7,
  };
  virtual nsresult GetRevocationState(const nsTArray<uint8_t>&,
                                      const nsTArray<uint8_t>&,
                                      const nsTArray<uint8_t>&,
                                      const nsTArray<uint8_t>&,
                                      int16_t* aState) {
    *aState = STATE_UNSET;
    return NS_OK;
  }
  virtual nsresult GetCRLiteState(const nsTArray<uint8_t>&,
                                  const nsTArray<uint8_t>&,
                                  int16_t* aState) {
    *aState = STATE_NOT_COVERED;
    return NS_OK;
  }
  virtual nsresult GetCRLiteRevocationState(
      const nsTArray<uint8_t>&, const nsTArray<uint8_t>&,
      const nsTArray<RefPtr<nsICRLiteTimestamp>>&, int16_t* aState) {
    *aState = STATE_NOT_COVERED;
    return NS_OK;
  }
  virtual nsresult FindCertsBySubject(const nsTArray<uint8_t>&,
                                      nsTArray<nsTArray<uint8_t>>& aCerts) {
    aCerts.Clear();
    return NS_OK;
  }
};
