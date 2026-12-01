#pragma once
#include "mozilla/glean/bindings/MetricTypes.h"

namespace mozilla::glean {
namespace spdy {
inline DummyMetric continued_headers;
inline DummyMetric settings_max_streams;
inline DummyMetric chunk_reads;
inline DummyMetric parallel_streams;
inline DummyMetric request_size;
inline DummyMetric response_size;
inline DummyMetric request_per_conn;
inline DummyMetric goaway_local;
inline DummyMetric goaway_peer;
inline DummyMetric server_initiated_streams;
}  // namespace spdy
namespace http {
enum class Http2FailBeforeSettingsLabel { eTrue = 0, eFalse = 1 };
struct EnumDummyMetric {
  template <typename L>
  const DummyMetric& EnumGet(L) const {
    static DummyMetric m;
    return m;
  }
};
inline EnumDummyMetric http2_fail_before_settings;
}  // namespace http
namespace network {
inline DummyMetric trr_idle_close_time_h2;
}  // namespace network
namespace networking {
inline DummyMetric http_2_goaway_received;
inline DummyMetric http_2_rst_stream_received;
inline DummyMetric https_rr_not_used;
inline DummyMetric https_rr_received_stage;
inline DummyMetric https_record_state;
inline DummyMetric http_content_range_type;
inline DummyMetric http_header_size;
inline DummyMetric trr_request_count_per_conn;
}  // namespace networking
namespace cert_compression {
inline DummyMetric failures;
}  // namespace cert_compression
namespace pkcs11 {
inline DummyMetric builtin_roots_module_source;
}  // namespace pkcs11
namespace ssl {
inline DummyMetric cert_verification_errors;
inline DummyMetric ocsp_stapling;
inline DummyMetric ct_policy_compliance;
inline DummyMetric ct_verification_results;
inline DummyMetric crlite_status;
inline DummyMetric delegated_credentials;
inline DummyMetric ech_config_used;
inline DummyMetric handshake_result;
inline DummyMetric signature_cache_hit;
inline DummyMetric signature_cache_total;
}  // namespace ssl
namespace cert_verifier {
inline DummyMetric signature_cache_hits;
inline DummyMetric signature_cache_misses;
inline DummyMetric trust_cache_hits;
inline DummyMetric trust_cache_misses;
inline DummyMetric cert_revocation_mechanisms;
inline DummyMetric crlite_not_covered_cert_age;
inline DummyMetric crlite_status;
}  // namespace cert_verifier
namespace cert_trust_cache {
inline impl::DenominatorMetric total;
inline impl::NumeratorMetric hits;
}  // namespace cert_trust_cache
namespace cert_signature_cache {
inline impl::DenominatorMetric total;
inline impl::NumeratorMetric hits;
}  // namespace cert_signature_cache
}  // namespace mozilla::glean
