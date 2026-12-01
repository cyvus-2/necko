#include <charconv>
#include <cstdio>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>

#include "necko.h"
#include "necko_client.h"
#include "necko_tls.h"
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

int main(int argc, char** argv) {
  bool page = argc > 1 && std::string_view(argv[1]) == "--page";
  if (argc != (page ? 6 : 5)) {
    std::cerr << "usage: necko-get [--page] <sql:NSS-db-directory> <host> "
                 "<port> </path>\n";
    return 2;
  }
  try {
#ifdef _WIN32
    if (_setmode(_fileno(stdout), _O_BINARY) == -1)
      throw std::runtime_error("cannot set binary stdout");
#endif
    const int offset = page ? 1 : 0;
    std::string host = argv[offset + 2], port = argv[offset + 3];
    unsigned number = 0;
    auto result =
        std::from_chars(port.data(), port.data() + port.size(), number);
    if (result.ec != std::errc{} || result.ptr != port.data() + port.size() ||
        !number || number > 65535)
      throw std::invalid_argument("invalid port");

    necko::TrustStore trust(argv[offset + 1]);
    necko::Client client(trust);
    if (page) {
      auto res = client.Load({host, static_cast<uint16_t>(number)},
                             {argv[offset + 4]});
      std::cerr << "HTTP " << res.document.status << ", "
                << res.preloads.size() << " preload(s)\n";
      const auto& body = res.document.body;
      if (std::fwrite(body.data(), 1, body.size(), stdout) != body.size())
        throw std::runtime_error("output failed");
      return res.document.status >= 200 && res.document.status < 400 ? 0 : 1;
    }

    auto resp = client.Get({host, static_cast<uint16_t>(number)}, {argv[4]});
    std::cerr << "HTTP " << resp.status << "\n";
    if (std::fwrite(resp.body.data(), 1, resp.body.size(), stdout) !=
        resp.body.size()) {
      throw std::runtime_error("output failed");
    }
    return resp.status >= 200 && resp.status < 400 ? 0 : 1;
  } catch (const std::exception& e) {
    std::cerr << e.what() << "\n";
    return 1;
  }
}
