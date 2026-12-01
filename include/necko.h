// Source-extracted Mozilla HTTP/2 client. A session belongs to one I/O thread.
#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace necko {
using Headers = std::vector<std::pair<std::string, std::string>>;
struct Event {
  enum Kind { HeadersReceived, Data, End, Reset, GoAway } kind;
  uint32_t stream;
  uint32_t code;  // HTTP status or HTTP/2 error depending on kind
  std::string bytes;
};

// Drive over a verified TLS connection with negotiated ALPN "h2".
// TakeOutput returns bytes to write in full and in order. Feed accepts TLS
// plaintext. Drain events between reads. Discard the session on any protocol
// error or failed TLS write. One instance is bound to a single peer.
class Session {
 public:
  Session();
  ~Session();
  uint32_t Get(std::string_view authority, std::string_view path,
               const Headers& headers = {});
  uint32_t Post(std::string_view authority, std::string_view path,
                const Headers& headers = {});
  bool CanReuse() const;
  bool ReceivedSettings() const;
  size_t AvailableStreams() const;
  uint32_t Connect(std::string_view authority, const Headers& headers = {});
  // Returns bytes accepted; zero can indicate exhausted peer flow control.
  size_t Write(uint32_t stream, std::string_view data, bool end = false);
  void Feed(std::string_view bytes);
  std::string TakeOutput();
  std::vector<Event> TakeEvents();

 private:
  struct Impl;
  std::unique_ptr<Impl> impl;
};
}  // namespace necko
