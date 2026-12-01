#pragma once
#include "mozilla/Span.h"
#include "mozpkix/pkixnss.h"
#include "mozpkix/pkixtypes.h"
#include "nsTArray.h"
namespace mozilla::psm {
// Minimal TrustDomain used only by CertVerifier::CertIsSelfSigned to verify
// self-signatures via mozpkix + NSS crypto.
class AppTrustDomain : public mozilla::pkix::TrustDomain {
 public:
  explicit AppTrustDomain(nsTArray<mozilla::Span<const uint8_t>>&&) {}
  AppTrustDomain() = default;
  mozilla::pkix::Result GetCertTrust(mozilla::pkix::EndEntityOrCA,
                                     const mozilla::pkix::CertPolicyId&,
                                     mozilla::pkix::Input,
                                     mozilla::pkix::TrustLevel& out) override {
    out = mozilla::pkix::TrustLevel::InheritsTrust;
    return mozilla::pkix::Success;
  }
  mozilla::pkix::Result FindIssuer(mozilla::pkix::Input, IssuerChecker&,
                                   mozilla::pkix::Time) override {
    return mozilla::pkix::Success;
  }
  mozilla::pkix::Result CheckRevocation(
      mozilla::pkix::EndEntityOrCA, const mozilla::pkix::CertID&,
      mozilla::pkix::Time, mozilla::pkix::Duration,
      const mozilla::pkix::Input*, const mozilla::pkix::Input*) override {
    return mozilla::pkix::Success;
  }
  mozilla::pkix::Result IsChainValid(const mozilla::pkix::DERArray&,
                                     mozilla::pkix::Time,
                                     const mozilla::pkix::CertPolicyId&) override {
    return mozilla::pkix::Success;
  }
  mozilla::pkix::Result CheckSignatureDigestAlgorithm(
      mozilla::pkix::DigestAlgorithm, mozilla::pkix::EndEntityOrCA,
      mozilla::pkix::Time) override {
    return mozilla::pkix::Success;
  }
  mozilla::pkix::Result CheckRSAPublicKeyModulusSizeInBits(
      mozilla::pkix::EndEntityOrCA, unsigned int bits) override {
    return bits >= 1024 ? mozilla::pkix::Success
                        : mozilla::pkix::Result::ERROR_INADEQUATE_KEY_SIZE;
  }
  mozilla::pkix::Result VerifyRSAPKCS1SignedData(
      mozilla::pkix::Input data, mozilla::pkix::DigestAlgorithm digestAlg,
      mozilla::pkix::Input sig, mozilla::pkix::Input spki) override {
    return mozilla::pkix::VerifyRSAPKCS1SignedDataNSS(data, digestAlg, sig,
                                                      spki, nullptr);
  }
  mozilla::pkix::Result VerifyRSAPSSSignedData(
      mozilla::pkix::Input data, mozilla::pkix::DigestAlgorithm digestAlg,
      mozilla::pkix::Input sig, mozilla::pkix::Input spki) override {
    return mozilla::pkix::VerifyRSAPSSSignedDataNSS(data, digestAlg, sig, spki,
                                                    nullptr);
  }
  mozilla::pkix::Result CheckECDSACurveIsAcceptable(
      mozilla::pkix::EndEntityOrCA, mozilla::pkix::NamedCurve) override {
    return mozilla::pkix::Success;
  }
  mozilla::pkix::Result VerifyECDSASignedData(
      mozilla::pkix::Input data, mozilla::pkix::DigestAlgorithm digestAlg,
      mozilla::pkix::Input sig, mozilla::pkix::Input spki) override {
    return mozilla::pkix::VerifyECDSASignedDataNSS(data, digestAlg, sig, spki,
                                                   nullptr);
  }
  mozilla::pkix::Result CheckValidityIsAcceptable(
      mozilla::pkix::Time, mozilla::pkix::Time, mozilla::pkix::EndEntityOrCA,
      mozilla::pkix::KeyPurposeId) override {
    return mozilla::pkix::Success;
  }
  void NoteAuxiliaryExtension(mozilla::pkix::AuxiliaryExtension,
                              mozilla::pkix::Input) override {}
  mozilla::pkix::Result DigestBuf(mozilla::pkix::Input item,
                                  mozilla::pkix::DigestAlgorithm digestAlg,
                                  uint8_t* digestBuf,
                                  size_t digestBufLen) override {
    return mozilla::pkix::DigestBufNSS(item, digestAlg, digestBuf,
                                       digestBufLen);
  }
};
}  // namespace mozilla::psm
