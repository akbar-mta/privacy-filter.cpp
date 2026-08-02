#include "redact.h"

#include <algorithm>
#include <cctype>

namespace pf::server {

std::string apply_redaction(const std::string & text, std::vector<Entity> entities) {
    std::sort(entities.begin(), entities.end(),
              [](const Entity & a, const Entity & b) { return a.start < b.start; });

    std::string out;
    out.reserve(text.size());
    size_t last = 0;
    for (const auto & e : entities) {
        if (e.start < 0 || e.end > (int32_t) text.size() || e.start >= e.end) continue;
        if ((size_t) e.start < last) continue;  // overlap: drop, keep splice consistent
        out.append(text, last, (size_t) e.start - last);
        out += '<';
        for (char c : e.entity_group) out += (char) std::toupper((unsigned char) c);
        out += '>';
        last = (size_t) e.end;
    }
    out.append(text, last, text.size() - last);
    return out;
}

} // namespace pf::server
