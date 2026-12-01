#pragma once
#include <cstdint>
#include <cstring>
#include "nsString.h"
#include "nsTArray.h"
#include "nsURLHelper.h"
#include "nsError.h"
#include "nsServiceManagerUtils.h"
#include "nsNetCID.h"
#include "nsThreadUtils.h"
#include "nsIURI.h"
#include "nsIInterfaceRequestor.h"

namespace mozilla::net {
inline nsresult NS_ParseRequestContentType(const nsACString& aHeader,
                                           nsACString& aContentType,
                                           nsACString& aCharset) {
  bool had = false;
  net_ParseContentType(aHeader, aContentType, aCharset, &had);
  return NS_OK;
}
}  // namespace mozilla::net
inline nsresult NS_CheckPortSafety(int32_t aPort, const char*) {
  return (aPort > 0 && aPort <= 65535) ? NS_OK : NS_ERROR_PORT_ACCESS_NOT_ALLOWED;
}
inline nsresult NS_NewURI(nsIURI** aOut, const nsACString&, const char* = nullptr, nsIURI* = nullptr) {
  if (aOut) *aOut = nullptr;
  return NS_ERROR_NOT_IMPLEMENTED;
}
inline nsresult NS_NewURI(nsIURI** aOut, const nsAString&, const char* = nullptr, nsIURI* = nullptr) {
  if (aOut) *aOut = nullptr;
  return NS_ERROR_NOT_IMPLEMENTED;
}

namespace mozilla::net {
struct LinkHeader {
  nsString mHref;
  nsString mRel;
  nsString mTitle;
  nsString mNonce;
  nsString mIntegrity;
  nsString mSrcset;
  nsString mSizes;
  nsString mType;
  nsString mMedia;
  nsString mAnchor;
  nsString mCrossOrigin;
  nsString mReferrerPolicy;
  nsString mAs;
  nsString mFetchPriority;

  LinkHeader();
  void Reset();
  nsresult NewResolveHref(nsIURI** aOutURI, nsIURI* aBaseURI) const;
  bool operator==(const LinkHeader& rhs) const;
  void MaybeUpdateAttribute(const nsAString& aAttribute,
                            const char16_t* aValue);
};

nsTArray<LinkHeader> ParseLinkHeader(const nsAString& aLinkData);
}  // namespace mozilla::net
