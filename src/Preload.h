#pragma once
#include <cstddef>
#include <string>
#include <vector>

#include "necko_client.h"

namespace necko {

// Extract eligible same-origin HTTPS preload Resources from response Link and
// Content-Security-Policy headers using official Firefox 160.0.1
// mozilla::net::ParseLinkHeader (from netwerk/base/nsNetUtil.cpp) and
// nsHttpHandler::UrgencyFromCoSFlags.
std::vector<Resource> SelectPreloads(const Origin& origin,
                                     const std::string& basePath,
                                     const Headers& responseHeaders,
                                     size_t maxPreloads);

}  // namespace necko
