#pragma once
#include <tuple>
#include "mozilla/Maybe.h"
#include "mozilla/Variant.h"
#include "nsHttp.h"
#include "nsIDNSRecord.h"
#include "nsINetAddr.h"
#include "nsStringFwd.h"
#include "nsTArray.h"

namespace mozilla::net {
struct SVCB;
using TypeRecordResultType =
    Variant<Nothing, CopyableTArray<nsCString>, CopyableTArray<SVCB>>;
}  // namespace mozilla::net

#define NS_IDNSBYTYPERECORD_IID \
  {0x5d13241b, 0x9d46, 0x448a, {0x90, 0xd8, 0x77, 0xc4, 0x18, 0x49, 0x10, 0x26}}
#define NS_ISVCPARAM_IID \
  {0x2979ceaa, 0x9c7e, 0x49de, {0x84, 0xb8, 0xea, 0x81, 0xc1, 0x6a, 0xeb, 0xf1}}
#define NS_ISVCPARAMALPN_IID \
  {0x0dc58309, 0x4d67, 0x4fc4, {0xa4, 0xe3, 0x38, 0xdb, 0xde, 0x9d, 0x9f, 0x4c}}
#define NS_ISVCPARAMNODEFAULTALPN_IID \
  {0xb3ed89c3, 0x2ae6, 0x4c92, {0x81, 0x76, 0xb7, 0x6b, 0xc2, 0x43, 0x7f, 0xcb}}
#define NS_ISVCPARAMPORT_IID \
  {0xa37c7bcb, 0xbfcd, 0x4ab4, {0xb8, 0x26, 0xcc, 0x58, 0x38, 0x59, 0xba, 0x73}}
#define NS_ISVCPARAMIPV4HINT_IID \
  {0xd3163d2f, 0x0bbe, 0x47d4, {0xbc, 0xac, 0xdb, 0x3f, 0xb1, 0x43, 0x3b, 0x39}}
#define NS_ISVCPARAMECHCONFIG_IID \
  {0x1f31e41d, 0xb6d8, 0x4796, {0xb1, 0x2a, 0x82, 0xef, 0x8d, 0x2b, 0x0e, 0x43}}
#define NS_ISVCPARAMIPV6HINT_IID \
  {0x5100bce4, 0x9d3b, 0x42e1, {0xa3, 0xc9, 0x0f, 0x38, 0x6b, 0xbc, 0x9d, 0xad}}
#define NS_ISVCPARAMODOHCONFIG_IID \
  {0xbdcef040, 0x452e, 0x11eb, {0xb3, 0x78, 0x02, 0x42, 0xac, 0x13, 0x00, 0x02}}
#define NS_ISVCBRECORD_IID \
  {0xa4da5645, 0x2160, 0x4439, {0xbd, 0x11, 0x54, 0x0a, 0x2d, 0x26, 0xc9, 0x89}}
#define NS_IDNSHTTPSSVCRECORD_IID \
  {0x5b649e95, 0xe0d3, 0x422b, {0x99, 0xa6, 0x79, 0xd7, 0x0a, 0x04, 0x13, 0x87}}

class nsIDNSByTypeRecord : public nsIDNSRecord {
 public:
  NS_INLINE_DECL_STATIC_IID(NS_IDNSBYTYPERECORD_IID)
};
class nsISVCParam : public nsISupports {
 public:
  NS_INLINE_DECL_STATIC_IID(NS_ISVCPARAM_IID)
  virtual nsresult GetType(uint16_t* aType) = 0;
};
class nsISVCParamAlpn : public nsISupports {
 public:
  NS_INLINE_DECL_STATIC_IID(NS_ISVCPARAMALPN_IID)
  virtual nsresult GetAlpn(nsTArray<nsCString>& aAlpn) = 0;
};
class nsISVCParamNoDefaultAlpn : public nsISupports {
 public:
  NS_INLINE_DECL_STATIC_IID(NS_ISVCPARAMNODEFAULTALPN_IID)
};
class nsISVCParamPort : public nsISupports {
 public:
  NS_INLINE_DECL_STATIC_IID(NS_ISVCPARAMPORT_IID)
  virtual nsresult GetPort(uint16_t* aPort) = 0;
};
class nsISVCParamIPv4Hint : public nsISupports {
 public:
  NS_INLINE_DECL_STATIC_IID(NS_ISVCPARAMIPV4HINT_IID)
  virtual nsresult GetIpv4Hint(nsTArray<RefPtr<nsINetAddr>>& aOut) = 0;
};
class nsISVCParamEchConfig : public nsISupports {
 public:
  NS_INLINE_DECL_STATIC_IID(NS_ISVCPARAMECHCONFIG_IID)
  virtual nsresult GetEchconfig(nsACString& aOut) = 0;
};
class nsISVCParamIPv6Hint : public nsISupports {
 public:
  NS_INLINE_DECL_STATIC_IID(NS_ISVCPARAMIPV6HINT_IID)
  virtual nsresult GetIpv6Hint(nsTArray<RefPtr<nsINetAddr>>& aOut) = 0;
};
class nsISVCParamODoHConfig : public nsISupports {
 public:
  NS_INLINE_DECL_STATIC_IID(NS_ISVCPARAMODOHCONFIG_IID)
  virtual nsresult GetODoHConfig(nsACString& aOut) = 0;
};
class nsISVCBRecord : public nsISupports {
 public:
  NS_INLINE_DECL_STATIC_IID(NS_ISVCBRECORD_IID)
  virtual nsresult GetPriority(uint16_t* aOut) = 0;
  virtual nsresult GetName(nsACString& aOut) = 0;
  virtual mozilla::Maybe<uint16_t> GetPort() = 0;
  virtual mozilla::Maybe<std::tuple<nsCString, mozilla::net::SupportedAlpnRank>> GetAlpn() = 0;
  virtual nsresult GetSelectedAlpn(nsACString& aOut) = 0;
  virtual nsresult GetEchConfig(nsACString& aOut) = 0;
  virtual nsresult GetODoHConfig(nsACString& aOut) = 0;
  virtual nsresult GetHasIPHintAddress(bool* aOut) = 0;
  virtual nsresult GetValues(nsTArray<RefPtr<nsISVCParam>>& aOut) = 0;
};
class nsIDNSHTTPSSVCRecord : public nsISupports {
 public:
  NS_INLINE_DECL_STATIC_IID(NS_IDNSHTTPSSVCRECORD_IID)
  virtual nsresult GetRecords(nsTArray<RefPtr<nsISVCBRecord>>& aOut) = 0;
  virtual nsresult GetServiceModeRecord(bool aNoHttp2, bool aNoHttp3,
                                        nsISVCBRecord** aOut) = 0;
  virtual nsresult GetServiceModeRecordWithCname(bool aNoHttp2, bool aNoHttp3,
                                                 const nsACString& aCname,
                                                 nsISVCBRecord** aOut) = 0;
  virtual nsresult GetAllRecordsWithEchConfig(bool aNoHttp2, bool aNoHttp3,
                                              const nsACString& aCname,
                                              bool* aAllHaveEch,
                                              bool* aAllHaveIPHint,
                                              nsTArray<RefPtr<nsISVCBRecord>>& aOut) = 0;
  virtual nsresult GetHasIPHintAddress(bool* aOut) = 0;
  virtual nsresult GetTtl(uint32_t* aOut) = 0;
};

#define NS_DECL_NSISVCPARAM \
  NS_IMETHOD GetType(uint16_t* aType) override;
#define NS_DECL_NSISVCPARAMALPN \
  NS_IMETHOD GetAlpn(nsTArray<nsCString>& aAlpn) override;
#define NS_DECL_NSISVCPARAMNODEFAULTALPN
#define NS_DECL_NSISVCPARAMPORT \
  NS_IMETHOD GetPort(uint16_t* aPort) override;
#define NS_DECL_NSISVCPARAMIPV4HINT \
  NS_IMETHOD GetIpv4Hint(nsTArray<RefPtr<nsINetAddr>>& aOut) override;
#define NS_DECL_NSISVCPARAMECHCONFIG \
  NS_IMETHOD GetEchconfig(nsACString& aOut) override;
#define NS_DECL_NSISVCPARAMIPV6HINT \
  NS_IMETHOD GetIpv6Hint(nsTArray<RefPtr<nsINetAddr>>& aOut) override;
#define NS_DECL_NSISVCPARAMODOHCONFIG \
  NS_IMETHOD GetODoHConfig(nsACString& aOut) override;
#define NS_DECL_NSISVCBRECORD                                                   \
  NS_IMETHOD GetPriority(uint16_t* aOut) override;                              \
  NS_IMETHOD GetName(nsACString& aOut) override;                                \
  mozilla::Maybe<uint16_t> GetPort() override;                                  \
  mozilla::Maybe<std::tuple<nsCString, mozilla::net::SupportedAlpnRank>>        \
  GetAlpn() override;                                                           \
  NS_IMETHOD GetSelectedAlpn(nsACString& aOut) override;                        \
  NS_IMETHOD GetEchConfig(nsACString& aOut) override;                           \
  NS_IMETHOD GetODoHConfig(nsACString& aOut) override;                          \
  NS_IMETHOD GetHasIPHintAddress(bool* aOut) override;                          \
  NS_IMETHOD GetValues(nsTArray<RefPtr<nsISVCParam>>& aOut) override;
#define NS_DECL_NSIDNSHTTPSSVCRECORD                                            \
  NS_IMETHOD GetRecords(nsTArray<RefPtr<nsISVCBRecord>>& aOut) override;        \
  NS_IMETHOD GetServiceModeRecord(bool aNoHttp2, bool aNoHttp3,                 \
                                  nsISVCBRecord** aOut) override;               \
  NS_IMETHOD GetServiceModeRecordWithCname(bool aNoHttp2, bool aNoHttp3,        \
                                           const nsACString& aCname,            \
                                           nsISVCBRecord** aOut) override;      \
  NS_IMETHOD GetAllRecordsWithEchConfig(                                        \
      bool aNoHttp2, bool aNoHttp3, const nsACString& aCname,                   \
      bool* aAllHaveEch, bool* aAllHaveIPHint,                                  \
      nsTArray<RefPtr<nsISVCBRecord>>& aOut) override;                          \
  NS_IMETHOD GetHasIPHintAddress(bool* aOut) override;                          \
  NS_IMETHOD GetTtl(uint32_t* aOut) override;
