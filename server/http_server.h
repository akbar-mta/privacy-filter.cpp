// server/http_server.h — routing, JSON parsing/serialization, HTTP status
// codes only. No inference logic (SPEC.md "HTTP Server" responsibilities).
#pragma once

#include "pf_service.h"

#include <httplib.h>

#include <string>

namespace pf::server {

class HttpServer {
  public:
    HttpServer(PrivacyFilterService & service, float default_threshold);

    // Blocks until stop() is called (from another thread) or listen fails.
    // Returns false if the socket could not be bound.
    bool listen(const std::string & host, int port);

    // Stops accepting new connections; safe to call from a signal handler's
    // context via a plain function pointer (see main.cpp).
    void stop();

  private:
    void register_routes();

    PrivacyFilterService & service_;
    float                  default_threshold_;
    httplib::Server        svr_;
};

} // namespace pf::server
