#pragma once
#include "nsIX509Cert.h"
#include "ScopedNSSTypes.h"
#include "nsString.h"
#include "nsTArray.h"
class nsNSSCertificate : public nsIX509Cert {};
class nsNSSCertificateDB : public nsIX509CertDB {};
