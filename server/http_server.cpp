#include "http_server.h"
#include "dto.h"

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
        if (!service_.classify(text, default_threshold_, entities, n_tokens, error)) {
            res.status = 500;
            res.set_content(make_error("MODEL_ERROR", error).dump(), "application/json");
            std::fprintf(stderr, "  error: %s\n", error.c_str());
            return;
        }
        res.set_content(json{ { "tokens", n_tokens }, { "entities", entities } }.dump(),
                         "application/json");
        std::fprintf(stderr, "  → %zu tokens, %zu entities\n", n_tokens, entities.size());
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
        if (!service_.redact(text, default_threshold_, redacted, error)) {
            res.status = 500;
            res.set_content(make_error("MODEL_ERROR", error).dump(), "application/json");
            std::fprintf(stderr, "  error: %s\n", error.c_str());
            return;
        }
        res.set_content(json{ { "text", redacted } }.dump(), "application/json");
        std::fprintf(stderr, "  → %zu bytes\n", redacted.size());
    });
}

} // namespace pf::server
