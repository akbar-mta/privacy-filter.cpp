#include "http_server.h"
#include "dto.h"

#include <chrono>
#include <cstdio>
#include <nlohmann/json.hpp>

namespace pf::server {

using json = nlohmann::json;

namespace {

bool extract_text(const httplib::Request & req, std::string & text, json & err_body) {
    json body;
    try {
        body = json::parse(req.body);
    } catch (const std::exception & e) {
        err_body = make_error("BAD_REQUEST", std::string("invalid JSON: ") + e.what());
        return false;
    }
    if (!body.contains("text") || !body["text"].is_string()) {
        err_body = make_error("BAD_REQUEST", "missing or non-string \"text\" field");
        return false;
    }
    text = body["text"].get<std::string>();
    return true;
}

} // namespace

HttpServer::HttpServer(PrivacyFilterService & service, float default_threshold)
    : service_(service), default_threshold_(default_threshold) {
    register_routes();
}

bool HttpServer::listen(const std::string & host, int port) { return svr_.listen(host, port); }

void HttpServer::stop() { svr_.stop(); }

void HttpServer::register_routes() {
    svr_.Get("/health", [](const httplib::Request &, httplib::Response & res) {
        res.set_content(json{ { "status", "ok" } }.dump(), "application/json");
    });

    svr_.Post("/classify", [this](const httplib::Request & req, httplib::Response & res) {
        std::string text;
        json        err_body;
        if (!extract_text(req, text, err_body)) {
            res.status = 400;
            res.set_content(err_body.dump(), "application/json");
            std::fprintf(stderr, "POST /classify — bad request: %s\n", err_body["error"]["message"].get<std::string>().c_str());
            return;
        }
        std::fprintf(stderr, "POST /classify — %zu bytes\n", text.size());
        std::vector<Entity> entities;
        size_t              n_tokens = 0;
        std::string         error;
        auto start = std::chrono::steady_clock::now();
        if (!service_.classify(text, default_threshold_, entities, n_tokens, error)) {
            res.status = 500;
            res.set_content(make_error("MODEL_ERROR", error).dump(), "application/json");
            std::fprintf(stderr, "  error: %s\n", error.c_str());
            return;
        }
        auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - start).count();
        double speed_tps = (elapsed_ms > 0) ? (n_tokens * 1000.0 / elapsed_ms) : 0.0;
        res.set_content(json{ { "inference_time_ms", elapsed_ms }, { "tokens", n_tokens }, { "speed_tokens_per_second", speed_tps }, { "entities", entities } }.dump(),
                         "application/json");
        std::fprintf(stderr, "  → %zu tokens, %zu entities, %lld ms, %.1f tok/s\n", n_tokens, entities.size(), (long long)elapsed_ms, speed_tps);
    });

    svr_.Post("/redact", [this](const httplib::Request & req, httplib::Response & res) {
        std::string text;
        json        err_body;
        if (!extract_text(req, text, err_body)) {
            res.status = 400;
            res.set_content(err_body.dump(), "application/json");
            std::fprintf(stderr, "POST /redact — bad request: %s\n", err_body["error"]["message"].get<std::string>().c_str());
            return;
        }
        std::fprintf(stderr, "POST /redact — %zu bytes\n", text.size());
        std::string redacted, error;
        auto start = std::chrono::steady_clock::now();
        if (!service_.redact(text, default_threshold_, redacted, error)) {
            res.status = 500;
            res.set_content(make_error("MODEL_ERROR", error).dump(), "application/json");
            std::fprintf(stderr, "  error: %s\n", error.c_str());
            return;
        }
        auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - start).count();
        double speed_tps = (elapsed_ms > 0) ? (text.size() * 1000.0 / elapsed_ms) : 0.0;
        res.set_content(json{ { "inference_time_ms", elapsed_ms }, { "speed_bytes_per_second", speed_tps }, { "text", redacted } }.dump(), "application/json");
        std::fprintf(stderr, "  → %zu bytes, %lld ms, %.1f B/s\n", redacted.size(), (long long)elapsed_ms, speed_tps);
    });
}

} // namespace pf::server
