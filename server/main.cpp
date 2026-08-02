// pf-server — REST API for privacy-filter.cpp.
//   pf-server --model <model.gguf> [--device cpu|cuda|gpu|vulkan] [--threads N]
//             [--window N] [--threshold F] [--port 8000] [--host 0.0.0.0]
#include "http_server.h"
#include "pf_service.h"

#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace {

pf::server::HttpServer * g_server = nullptr;

extern "C" void handle_signal(int) {
    if (g_server) g_server->stop();
}

} // namespace

int main(int argc, char ** argv) {
    std::string model_path, device = "cpu", host = "0.0.0.0";
    int         threads = 0, port = 8000;
    int32_t     window  = 4096;
    float       threshold = 0.5f;

    for (int i = 1; i < argc; i++) {
        std::string a = argv[i];
        if (i + 1 >= argc) {
            std::fprintf(stderr, "missing value for %s\n", a.c_str());
            return 2;
        }
        const char * v = argv[++i];
        if      (a == "--model")     model_path = v;
        else if (a == "--device")    device     = v;
        else if (a == "--threads")   threads    = std::atoi(v);
        else if (a == "--window")    window     = std::atoi(v);
        else if (a == "--threshold") threshold  = (float) std::atof(v);
        else if (a == "--port")      port       = std::atoi(v);
        else if (a == "--host")      host       = v;
        else {
            std::fprintf(stderr, "unknown arg: %s\n", a.c_str());
            return 2;
        }
    }
    if (model_path.empty()) {
        std::fprintf(stderr,
            "usage: pf-server --model <model.gguf> [--device cpu|cuda|gpu|vulkan]\n"
            "                 [--threads N] [--window N] [--threshold F]\n"
            "                 [--port 8000] [--host 0.0.0.0]\n");
        return 2;
    }

    pf::server::PrivacyFilterService service;
    std::string                     error;
    if (!service.load(model_path, device, threads, window, error)) {
        std::fprintf(stderr, "model load failed: %s\n", error.c_str());
        return 1;  // FR-1: failure to load terminates the application
    }

    pf::server::HttpServer server(service, threshold);
    g_server = &server;
    std::signal(SIGINT, handle_signal);
    std::signal(SIGTERM, handle_signal);

    std::fprintf(stderr, "pf-server listening on %s:%d (model: %s)\n",
                 host.c_str(), port, model_path.c_str());
    if (!server.listen(host, port)) {
        std::fprintf(stderr, "failed to bind %s:%d\n", host.c_str(), port);
        service.shutdown();
        return 1;
    }

    // listen() returned because stop() was called (SIGINT/SIGTERM): finish
    // in-flight requests already dispatched to worker threads, then free
    // the model (FR-10).
    service.shutdown();
    std::fprintf(stderr, "pf-server stopped\n");
    return 0;
}
