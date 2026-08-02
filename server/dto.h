// server/dto.h — JSON (de)serialization for the HTTP layer. No inference
// logic lives here (SPEC.md "HTTP Server" responsibilities).
#pragma once

#include "pf_service.h"

#include <nlohmann/json.hpp>

#include <string>

namespace pf::server {

inline void to_json(nlohmann::json & j, const Entity & e) {
    j = nlohmann::json{
        { "entity_group", e.entity_group },
        { "start",        e.start },
        { "end",          e.end },
        { "score",        e.score },
        { "text",         e.text },
    };
}

inline nlohmann::json make_error(const std::string & code, const std::string & message) {
    return nlohmann::json{ { "error", { { "code", code }, { "message", message } } } };
}

} // namespace pf::server
