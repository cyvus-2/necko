#include "necko.h"

#include <algorithm>
#include <cstring>
#include <deque>
#include <mutex>
#include <stdexcept>
#include <unordered_map>
#include <vector>

#include "Http2Session.h"
#include "Http2StreamTunnel.h"
#include <sslt.h>
#include "nsHttp.h"
#include "nsHttpConnection.h"
#include "nsHttpConnectionInfo.h"
#include "nsHttpHandler.h"
#include "nsHttpRequestHead.h"
#include "nsHttpResponseHead.h"
#include "nsHttpTransaction.h"
#include "nsIHttpHeaderVisitor.h"
#include "nsIInputStream.h"
#include "nsISocketTransport.h"
#include "nsITLSSocketControl.h"
#include "nsSocketTransportService2.h"

namespace necko {
namespace {

using namespace mozilla::net;

std::once_flag gAtomsOnce;
void EnsureNeckoInit() {
  std::call_once(gAtomsOnce, []() {
    nsHttp::CreateAtomTable();
    static nsSocketTransportService sSts;
    gSocketTransportService = &sSts;
  });
}

bool SplitAuthority(std::string_view authority, std::string& host,
                    int32_t& port) {
  host.clear();
  port = 443;
  if (authority.empty()) return false;
  if (authority.front() == '[') {
    auto close = authority.find(']');
    if (close == std::string_view::npos) return false;
    host.assign(authority.substr(1, close - 1));
    if (close + 1 < authority.size() && authority[close + 1] == ':') {
      port = std::stoi(std::string(authority.substr(close + 2)));
    }
    return !host.empty();
  }
  auto colon = authority.rfind(':');
  if (colon != std::string_view::npos &&
      authority.find(':') == colon) {
    host.assign(authority.substr(0, colon));
    port = std::stoi(std::string(authority.substr(colon + 1)));
  } else {
    host.assign(authority);
  }
  return !host.empty();
}

// Parse an HTTP/1.1 header block synthesized by official Http2Session into
// Event::HeadersReceived using official nsHttpResponseHead.
void ParseResponseHeaderBlock(std::string_view rawHeaders, uint32_t& statusOut,
                              std::string& formattedHeadersOut) {
  nsHttpResponseHead head;
  size_t pos = 0;
  bool firstLine = true;
  while (pos < rawHeaders.size()) {
    size_t eol = rawHeaders.find("\r\n", pos);
    if (eol == std::string_view::npos) eol = rawHeaders.size();
    std::string_view line = rawHeaders.substr(pos, eol - pos);
    pos = (eol + 2 <= rawHeaders.size()) ? (eol + 2) : rawHeaders.size();
    if (line.empty()) continue;
    nsCString lineStr(line.data(), line.size());
    if (firstLine) {
      head.ParseStatusLine(lineStr);
      firstLine = false;
    } else {
      head.ParseHeaderLine(lineStr);
    }
  }
  statusOut = head.Status();
  formattedHeadersOut.clear();
  struct Visitor final : public nsIHttpHeaderVisitor {
    NS_INLINE_DECL_THREADSAFE_REFCOUNTING(Visitor)
    nsresult QueryInterface(REFNSIID, void**) override {
      return NS_NOINTERFACE;
    }
    std::string& out;
    explicit Visitor(std::string& o) : out(o) {}
    nsresult VisitHeader(const nsACString& name,
                         const nsACString& value) override {
      out.append(name.Data(), name.Length());
      out.append(": ");
      out.append(value.Data(), value.Length());
      out.append("\r\n");
      return NS_OK;
    }
   private:
    ~Visitor() = default;
  };
  RefPtr<Visitor> visitor = new Visitor(formattedHeadersOut);
  head.VisitHeaders(visitor, nsHttpHeaderArray::eFilterResponse);
}

class BridgeTlsControl final : public nsITLSSocketControl {
 public:
  NS_INLINE_DECL_THREADSAFE_REFCOUNTING(BridgeTlsControl)
  nsresult QueryInterface(REFNSIID, void**) override { return NS_NOINTERFACE; }
  int16_t GetSSLVersionOffered() override { return TLS_VERSION_1_3; }
  int16_t GetSSLVersionUsed() override { return TLS_VERSION_1_3; }
  uint16_t GetKEAUsed() override { return ssl_kea_ecdh; }
  uint32_t GetKEAKeyBits() override { return 256; }
  int16_t GetMACAlgorithmUsed() override { return SSL_MAC_AEAD; }
 private:
  ~BridgeTlsControl() = default;
};

class BridgeSocketTransport final : public nsISocketTransport {
 public:
  NS_INLINE_DECL_THREADSAFE_REFCOUNTING(BridgeSocketTransport)
  nsresult QueryInterface(REFNSIID, void**) override { return NS_NOINTERFACE; }
  RefPtr<nsITLSSocketControl> mTls = new BridgeTlsControl();
  nsresult GetTlsSocketControl(nsITLSSocketControl** aOut) override {
    if (aOut) {
      *aOut = mTls.get();
      if (*aOut) (*aOut)->AddRef();
    }
    return NS_OK;
  }
 private:
  ~BridgeSocketTransport() = default;
};

class BridgeConnection final : public HttpConnectionBase {
 public:
  bool mWantWrite = false;
  bool mGoAwayEmitted = false;
  std::vector<Event>* mEvents = nullptr;

  BridgeConnection(nsISocketTransport* trans, nsHttpConnectionInfo* ci) {
    mTransport = trans;
    mConnInfo = ci;
    trans->GetTlsSocketControl(getter_AddRefs(mTlsControl));
  }
  nsresult ResumeSend() override {
    mWantWrite = true;
    return NS_OK;
  }
  nsresult ForceSend() override {
    mWantWrite = true;
    return NS_OK;
  }
  void DontReuse() override {
    HttpConnectionBase::DontReuse();
    if (!mGoAwayEmitted && mEvents) {
      mGoAwayEmitted = true;
      mEvents->push_back({Event::GoAway, 0, 0, {}});
    }
  }
};

// Base transaction for GET / POST streams driven by official Http2Stream.
class BridgeTransaction final : public nsHttpTransaction {
 public:
  uint32_t mId = 0;
  nsHttpRequestHead mHead;
  RefPtr<nsHttpConnectionInfo> mConnInfo;
  RefPtr<nsAHttpConnection> mConn;
  std::vector<Event>* mEvents = nullptr;

  std::string mOutBuf;
  size_t mOutOffset = 0;
  bool mOutEnd = false;

  std::string mHeaderAccum;
  bool mHeadersDone = false;
  bool mClosed = false;

  BridgeTransaction(uint32_t id, nsHttpConnectionInfo* ci,
                    std::vector<Event>* events, bool streamingBody)
      : mId(id), mConnInfo(ci), mEvents(events) {
    mStreamingBody = streamingBody;
  }

  void SetConnection(nsAHttpConnection* conn) override { mConn = conn; }
  nsAHttpConnection* Connection() override { return mConn.get(); }
  nsHttpConnectionInfo* ConnectionInfo() override { return mConnInfo.get(); }
  const nsHttpRequestHead* RequestHead() override { return &mHead; }
  uint32_t Caps() override { return mCaps; }
  bool IsDone() override { return mClosed; }
  nsresult Status() override { return NS_OK; }

  nsresult ReadSegments(nsAHttpSegmentReader* reader, uint32_t count,
                        uint32_t* countRead) override {
    *countRead = 0;
    if (mOutOffset < mOutBuf.size()) {
      uint32_t avail = static_cast<uint32_t>(
          std::min<size_t>(count, mOutBuf.size() - mOutOffset));
      uint32_t consumed = 0;
      nsresult rv = reader->OnReadSegment(mOutBuf.data() + mOutOffset, avail,
                                          &consumed);
      if (consumed > 0) {
        mOutOffset += consumed;
        *countRead = consumed;
        if (mOutOffset == mOutBuf.size()) {
          mOutBuf.clear();
          mOutOffset = 0;
        }
      }
      return rv;
    }
    if (mOutEnd) {
      return NS_OK;
    }
    return NS_BASE_STREAM_WOULD_BLOCK;
  }

  nsresult WriteSegments(nsAHttpSegmentWriter* writer, uint32_t count,
                         uint32_t* countWritten) override {
    char buf[16384];
    uint32_t toRead = std::min<uint32_t>(count, sizeof(buf));
    nsresult rv = writer->OnWriteSegment(buf, toRead, countWritten);
    if (NS_FAILED(rv) || *countWritten == 0) {
      return rv;
    }
    std::string_view chunk(buf, *countWritten);
    if (!mHeadersDone) {
      mHeaderAccum.append(chunk);
      for (;;) {
        auto endPos = mHeaderAccum.find("\r\n\r\n");
        if (endPos == std::string::npos) {
          break;
        }
        uint32_t status = 0;
        std::string hdrs;
        ParseResponseHeaderBlock(
            std::string_view(mHeaderAccum.data(), endPos + 2), status, hdrs);
        mEvents->push_back(
            {Event::HeadersReceived, mId, status, std::move(hdrs)});
        mHeaderAccum.erase(0, endPos + 4);
        if (status >= 200 || status < 100) {
          mHeadersDone = true;
          if (!mHeaderAccum.empty()) {
            mEvents->push_back(
                {Event::Data, mId, 0, std::move(mHeaderAccum)});
            mHeaderAccum.clear();
          }
          break;
        }
      }
    } else {
      mEvents->push_back({Event::Data, mId, 0, std::string(chunk)});
    }
    return NS_OK;
  }

  void Close(nsresult reason) override {
    if (mClosed) return;
    mClosed = true;
    mConn = nullptr;
    if (NS_SUCCEEDED(reason) || reason == NS_BASE_STREAM_CLOSED) {
      mEvents->push_back({Event::End, mId, 0, {}});
    } else {
      uint32_t code = (reason == NS_ERROR_NET_RESET) ? 8 : 1;
      mEvents->push_back({Event::Reset, mId, code, {}});
    }
  }
};

// Bridge for CONNECT tunnels driven by official Http2StreamTunnel.
class TunnelBridge final : public nsIInputStreamCallback,
                           public nsIOutputStreamCallback {
 public:
  NS_INLINE_DECL_THREADSAFE_REFCOUNTING(TunnelBridge)
  nsresult QueryInterface(REFNSIID, void**) override { return NS_NOINTERFACE; }

  uint32_t mId = 0;
  RefPtr<nsHttpConnection> mTunnelConn;
  RefPtr<BridgeTransaction> mAnchorTx;
  std::vector<Event>* mEvents = nullptr;
  std::string mOutBuf;
  size_t mOutOff = 0;
  std::string mHeaderAccum;
  bool mHeadersDone = false;
  bool mClosed = false;

  TunnelBridge(uint32_t id, nsHttpConnection* conn, BridgeTransaction* tx,
               std::vector<Event>* events)
      : mId(id), mTunnelConn(conn), mAnchorTx(tx), mEvents(events) {}

  void ArmRead() {
    if (mClosed || !mTunnelConn || !mTunnelConn->mInput) return;
    mTunnelConn->mInput->AsyncWait(this, 0, 0, nullptr);
  }

  void ArmWrite() {
    if (mClosed || !mTunnelConn || !mTunnelConn->mOutput) return;
    if (mOutOff < mOutBuf.size()) {
      mTunnelConn->mOutput->AsyncWait(this, 0, 0, nullptr);
    }
  }

  nsresult OnOutputStreamReady(nsIAsyncOutputStream* stream) override {
    if (mClosed || !stream) return NS_OK;
    if (mOutOff >= mOutBuf.size()) {
      return NS_BASE_STREAM_WOULD_BLOCK;
    }
    uint32_t avail = static_cast<uint32_t>(mOutBuf.size() - mOutOff);
    uint32_t written = 0;
    nsresult rv = stream->Write(mOutBuf.data() + mOutOff, avail, &written);
    if (written > 0) {
      mOutOff += written;
      if (mOutOff == mOutBuf.size()) {
        mOutBuf.clear();
        mOutOff = 0;
      }
    }
    if (mOutOff < mOutBuf.size()) {
      ArmWrite();
    }
    return rv;
  }

  void DrainInput() {
    if (mClosed || !mTunnelConn || !mTunnelConn->mInput) return;
    char buf[16384];
    for (;;) {
      uint32_t n = 0;
      nsresult rv = mTunnelConn->mInput->Read(buf, sizeof(buf), &n);
      if (n > 0) {
        std::string_view chunk(buf, n);
        if (!mHeadersDone) {
          mHeaderAccum.append(chunk);
          auto endPos = mHeaderAccum.find("\r\n\r\n");
          if (endPos != std::string::npos) {
            uint32_t status = 0;
            std::string hdrs;
            ParseResponseHeaderBlock(
                std::string_view(mHeaderAccum.data(), endPos + 2), status,
                hdrs);
            mEvents->push_back(
                {Event::HeadersReceived, mId, status, std::move(hdrs)});
            mHeaderAccum.erase(0, endPos + 4);
            mHeadersDone = true;
            if (!mHeaderAccum.empty()) {
              mEvents->push_back(
                  {Event::Data, mId, 0, std::move(mHeaderAccum)});
              mHeaderAccum.clear();
            }
          }
        } else {
          mEvents->push_back({Event::Data, mId, 0, std::string(chunk)});
        }
        continue;
      }
      if (rv == NS_BASE_STREAM_WOULD_BLOCK) {
        ArmRead();
        break;
      }
      mClosed = true;
      if (NS_SUCCEEDED(rv) || rv == NS_BASE_STREAM_CLOSED) {
        mEvents->push_back({Event::End, mId, 0, {}});
      } else {
        mEvents->push_back({Event::Reset, mId, 1, {}});
      }
      break;
    }
  }

  nsresult OnInputStreamReady(nsIAsyncInputStream*) override {
    DrainInput();
    return NS_OK;
  }

 private:
  ~TunnelBridge() = default;
};

struct OutputCollector final : public nsAHttpSegmentReader {
  NS_INLINE_DECL_THREADSAFE_REFCOUNTING(OutputCollector)
  std::string& out;
  explicit OutputCollector(std::string& o) : out(o) {}
  nsresult OnReadSegment(const char* seg, uint32_t count,
                         uint32_t* countRead) override {
    out.append(seg, count);
    *countRead = count;
    return NS_OK;
  }
 private:
  ~OutputCollector() = default;
};

struct InputFeeder final : public nsAHttpSegmentWriter {
  NS_INLINE_DECL_THREADSAFE_REFCOUNTING(InputFeeder)
  const char* data = nullptr;
  size_t len = 0;
  size_t offset = 0;
  InputFeeder() = default;
  void Reset(const char* d, size_t l) {
    data = d;
    len = l;
    offset = 0;
  }
  nsresult OnWriteSegment(char* seg, uint32_t count,
                          uint32_t* countWritten) override {
    if (offset >= len) {
      *countWritten = 0;
      return NS_BASE_STREAM_WOULD_BLOCK;
    }
    uint32_t n = static_cast<uint32_t>(std::min<size_t>(count, len - offset));
    std::memcpy(seg, data + offset, n);
    offset += n;
    *countWritten = n;
    return NS_OK;
  }
 private:
  ~InputFeeder() = default;
};

}  // namespace

struct Session::Impl {
  RefPtr<BridgeSocketTransport> transport;
  RefPtr<nsHttpConnectionInfo> connInfo;
  RefPtr<BridgeConnection> conn;
  RefPtr<Http2Session> h2;
  RefPtr<OutputCollector> outputCollector;
  RefPtr<InputFeeder> inputFeeder;

  std::string outBuf;
  std::vector<Event> events;
  uint32_t nextStreamId = 1;
  bool receivedSettings = false;
  bool failed = false;

  std::unordered_map<uint32_t, RefPtr<BridgeTransaction>> streams;
  std::unordered_map<uint32_t, RefPtr<TunnelBridge>> tunnels;

  Impl() {
    EnsureNeckoInit();
    outputCollector = new OutputCollector(outBuf);
    inputFeeder = new InputFeeder();
    transport = new BridgeSocketTransport();
    connInfo = new nsHttpConnectionInfo("localhost"_ns, 443, false);
    conn = new BridgeConnection(transport, connInfo);
    conn->mEvents = &events;
    h2 = Http2Session::CreateSession(transport, SpdyVersion::HTTP_2, false);
    h2->SetConnection(conn);
    PumpOutput();
  }

  void PumpOutput() {
    if (failed) return;
    for (int guard = 0; guard < 1024; ++guard) {
      uint32_t n = 0;
      nsresult rv = h2->ReadSegments(outputCollector, 65536, &n);
      if (NS_FAILED(rv) && rv != NS_BASE_STREAM_WOULD_BLOCK) {
        failed = true;
        break;
      }
      if (n == 0) break;
    }
  }

  uint32_t StartHttpStream(const char* method, std::string_view authority,
                           std::string_view path, const Headers& headers,
                           bool hasBody) {
    if (failed || !h2->CanReuse()) {
      throw std::runtime_error("HTTP/2 session cannot open new streams");
    }
    std::string host;
    int32_t port = 443;
    if (!SplitAuthority(authority, host, port)) {
      throw std::invalid_argument("invalid :authority");
    }
    uint32_t id = nextStreamId;
    nextStreamId += 2;

    RefPtr<nsHttpConnectionInfo> ci = new nsHttpConnectionInfo(
        nsCString(host.data(), host.size()), port, false);
    bool explicitContentLength = false;
    for (const auto& [k, v] : headers) {
      nsCString ks(k.data(), k.size());
      if (ks.LowerCaseEqualsLiteral("content-length")) {
        explicitContentLength = true;
        break;
      }
    }
    RefPtr<BridgeTransaction> tx =
        new BridgeTransaction(id, ci, &events, hasBody && !explicitContentLength);
    tx->mHead.SetMethod(nsCString(method));
    tx->mHead.SetVersion(HttpVersion::v1_1);
    tx->mHead.SetHTTPS(true);
    std::string normPath = path.empty() ? "/" : std::string(path);
    tx->mHead.SetRequestURI(nsCString(normPath.data(), normPath.size()));
    tx->mHead.SetHeader(nsHttp::Host,
                        nsCString(authority.data(), authority.size()));
    for (const auto& [k, v] : headers) {
      nsHttpAtom atom = nsHttp::ResolveAtom(nsCString(k.data(), k.size()));
      if (atom) {
        tx->mHead.SetHeader(atom, nsCString(v.data(), v.size()), true);
      }
    }

    nsCString flat;
    tx->mHead.Flatten(flat, false);
    flat.AppendLiteral("\r\n");
    tx->mOutBuf.assign(flat.Data(), flat.Length());
    tx->mOutEnd = !hasBody;

    streams[id] = tx;
    if (!h2->AddStream(tx, nsISupportsPriority::PRIORITY_NORMAL, nullptr)) {
      streams.erase(id);
      throw std::runtime_error("Http2Session::AddStream rejected stream");
    }
    PumpOutput();
    return id;
  }
};

Session::Session() : impl(std::make_unique<Impl>()) {}
Session::~Session() = default;

uint32_t Session::Get(std::string_view authority, std::string_view path,
                      const Headers& headers) {
  return impl->StartHttpStream("GET", authority, path, headers, false);
}

uint32_t Session::Post(std::string_view authority, std::string_view path,
                       const Headers& headers) {
  return impl->StartHttpStream("POST", authority, path, headers, true);
}

uint32_t Session::Connect(std::string_view authority, const Headers& headers) {
  if (impl->failed || !impl->h2->CanReuse()) {
    throw std::runtime_error("HTTP/2 session cannot open CONNECT tunnel");
  }
  std::string host;
  int32_t port = 443;
  if (!SplitAuthority(authority, host, port)) {
    throw std::invalid_argument("invalid CONNECT authority");
  }
  uint32_t id = impl->nextStreamId;
  impl->nextStreamId += 2;

  RefPtr<nsHttpConnectionInfo> ci = new nsHttpConnectionInfo(
      nsCString(host.data(), host.size()), port, false);
  ci->SetUsingHttpProxy(true);
  ci->SetUsingConnect(true);

  RefPtr<BridgeTransaction> anchor =
      new BridgeTransaction(id, ci, &impl->events, true);
  auto res = impl->h2->CreateTunnelStream(anchor, nullptr, 0, false);
  if (res.isErr()) {
    throw std::runtime_error("Http2Session::CreateTunnelStream failed");
  }
  RefPtr<nsHttpConnection> tunnelConn = res.unwrap();
  RefPtr<TunnelBridge> bridge =
      new TunnelBridge(id, tunnelConn, anchor, &impl->events);
  impl->tunnels[id] = bridge;
  bridge->ArmRead();

  // Queue HTTP/1.1 CONNECT request block into TunnelBridge -> OutputStreamTunnel
  // AsyncWait drives official Http2StreamTunnel::ParseHttpRequestHeaders +
  // GenerateHeaders -> RFC 9113 HTTP/2 CONNECT (no :scheme, no :path).
  std::string req = "CONNECT " + std::string(authority) +
                    " HTTP/1.1\r\nHost: " + std::string(authority) + "\r\n";
  for (const auto& [k, v] : headers) {
    req += k + ": " + v + "\r\n";
  }
  req += "\r\n";
  bridge->mOutBuf = std::move(req);
  bridge->ArmWrite();
  impl->PumpOutput();
  return id;
}

size_t Session::Write(uint32_t stream, std::string_view data, bool end) {
  if (auto tit = impl->tunnels.find(stream); tit != impl->tunnels.end()) {
    auto& bridge = tit->second;
    if (!bridge || bridge->mClosed || !bridge->mTunnelConn ||
        !bridge->mTunnelConn->mOutput) {
      return 0;
    }
    constexpr size_t kMaxPending = 64 * 1024;
    size_t buffered = bridge->mOutBuf.size() - bridge->mOutOff;
    size_t accepted = 0;
    if (!data.empty()) {
      if (buffered >= kMaxPending) {
        bridge->ArmWrite();
        impl->PumpOutput();
        buffered = bridge->mOutBuf.size() - bridge->mOutOff;
        if (buffered >= kMaxPending) return 0;
      }
      accepted = std::min(data.size(), kMaxPending - buffered);
      bridge->mOutBuf.append(data.data(), accepted);
      bridge->ArmWrite();
    }
    impl->PumpOutput();
    (void)end;
    return accepted;
  }

  auto it = impl->streams.find(stream);
  if (it == impl->streams.end() || !it->second || it->second->mClosed) {
    return 0;
  }
  auto& tx = it->second;
  // Respect peer flow control by capping pending queued bytes per stream.
  constexpr size_t kMaxPending = 64 * 1024;
  size_t buffered = tx->mOutBuf.size() - tx->mOutOffset;
  size_t accepted = 0;
  if (!data.empty()) {
    if (buffered >= kMaxPending) {
      impl->h2->TransactionHasDataToWrite(tx);
      impl->PumpOutput();
      buffered = tx->mOutBuf.size() - tx->mOutOffset;
      if (buffered >= kMaxPending) {
        return 0;
      }
    }
    size_t room = kMaxPending - buffered;
    accepted = std::min(data.size(), room);
    tx->mOutBuf.append(data.data(), accepted);
  }
  if (end && accepted == data.size()) {
    tx->mOutEnd = true;
  }
  impl->h2->TransactionHasDataToWrite(tx);
  impl->PumpOutput();
  return accepted;
}

void Session::Feed(std::string_view bytes) {
  if (bytes.empty() || impl->failed) return;
  impl->inputFeeder->Reset(bytes.data(), bytes.size());
  int stallCount = 0;
  while (impl->inputFeeder->offset < impl->inputFeeder->len) {
    size_t prevOffset = impl->inputFeeder->offset;
    uint32_t consumed = 0;
    impl->conn->mWantWrite = false;
    nsresult rv = impl->h2->WriteSegments(
        impl->inputFeeder,
        static_cast<uint32_t>(impl->inputFeeder->len - impl->inputFeeder->offset),
        &consumed);
    if (NS_FAILED(rv) && rv != NS_BASE_STREAM_WOULD_BLOCK) {
      impl->failed = true;
      if (!impl->conn->mGoAwayEmitted) {
        impl->conn->mGoAwayEmitted = true;
        impl->events.push_back({Event::GoAway, 0, 1, {}});
      }
      break;
    }
    if (!impl->receivedSettings && impl->inputFeeder->offset > 0 && !impl->failed) {
      // RFC 9113 requires the server's first frame to be SETTINGS; official
      // Http2Session enforces this and rejects any non-SETTINGS first frame.
      impl->receivedSettings = true;
    }
    impl->PumpOutput();
    if (impl->inputFeeder->offset == prevOffset && consumed == 0) {
      if (++stallCount > 64) break;
    } else {
      stallCount = 0;
    }
  }
  // Drain any post-frame state transitions (e.g. final decompressed headers /
  // END_STREAM cleanup on 304/302 responses with no DATA frame) even after the
  // last byte of this TLS record was read. inputFeeder returns WOULD_BLOCK if
  // Http2Session asks for more network bytes.
  int tailStall = 0;
  for (int tail = 0; tail < 32 && !impl->failed; ++tail) {
    size_t prevEvents = impl->events.size();
    uint32_t consumed = 0;
    nsresult rv = impl->h2->WriteSegments(impl->inputFeeder, 16384, &consumed);
    if (NS_FAILED(rv) && rv != NS_BASE_STREAM_WOULD_BLOCK) {
      impl->failed = true;
      if (!impl->conn->mGoAwayEmitted) {
        impl->conn->mGoAwayEmitted = true;
        impl->events.push_back({Event::GoAway, 0, 1, {}});
      }
      break;
    }
    impl->PumpOutput();
    if (rv == NS_BASE_STREAM_WOULD_BLOCK) break;
    if (consumed == 0 && impl->events.size() == prevEvents) {
      if (++tailStall >= 2) break;
    } else {
      tailStall = 0;
    }
  }
  // Clean up completed streams from map.
  for (auto it = impl->streams.begin(); it != impl->streams.end();) {
    if (it->second->mClosed) {
      it = impl->streams.erase(it);
    } else {
      ++it;
    }
  }
  for (auto it = impl->tunnels.begin(); it != impl->tunnels.end();) {
    if (it->second->mClosed) {
      it = impl->tunnels.erase(it);
    } else {
      ++it;
    }
  }
}

std::string Session::TakeOutput() {
  impl->PumpOutput();
  std::string out;
  out.swap(impl->outBuf);
  return out;
}

std::vector<Event> Session::TakeEvents() {
  std::vector<Event> out;
  out.swap(impl->events);
  return out;
}

bool Session::CanReuse() const {
  return !impl->failed && impl->h2->CanReuse();
}

bool Session::ReceivedSettings() const { return impl->receivedSettings; }

size_t Session::AvailableStreams() const {
  if (!CanReuse() || !impl->h2->RoomForMoreStreams()) return 0;
  uint32_t maxConc = gHttpHandler->DefaultSpdyConcurrent();
  size_t active = impl->streams.size() + impl->tunnels.size();
  return active < maxConc ? (maxConc - active) : 0;
}

}  // namespace necko
