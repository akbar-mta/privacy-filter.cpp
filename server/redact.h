// server/redact.h — pure text/entity splicing, no model dependency. Kept
// separate from pf_service.cpp so it has a fast unit test with no GGUF.
#pragma once

#include "pf_service.h"

#include <string>
#include <vector>

namespace pf::server {

// Replaces each entity span in text with "<UPPERCASE_ENTITY_GROUP>". entities
// need not be pre-sorted. Entities are applied left-to-right by start byte
// offset; an entity whose start falls before the end of a previously-applied
// entity is dropped (defensive against overlapping spans).
std::string apply_redaction(const std::string & text, std::vector<Entity> entities);

} // namespace pf::server
