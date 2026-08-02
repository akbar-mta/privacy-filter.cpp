// server/tests/test_redact.cpp
#include "../redact.h"

#include <cstdio>
#include <string>
#include <vector>

using pf::server::Entity;
using pf::server::apply_redaction;

static int failures = 0;

#define CHECK_MSG(cond, ...) do { \
    if (!(cond)) { failures++; std::fprintf(stderr, "FAIL %s:%d: ", __FILE__, __LINE__); \
                   std::fprintf(stderr, __VA_ARGS__); std::fprintf(stderr, "\n"); } \
} while (0)

int main() {
    // Basic two-entity redaction, PRD FR-4 example.
    {
        std::vector<Entity> ents = {
            { "first_name", 0, 4, 0.99f, "John" },
            { "last_name",  5, 8, 0.99f, "Doe" },
        };
        std::string out = apply_redaction("John Doe", ents);
        CHECK_MSG(out == "<FIRST_NAME> <LAST_NAME>", "got \"%s\"", out.c_str());
    }
    // No entities -> text unchanged.
    {
        std::string out = apply_redaction("hello world", {});
        CHECK_MSG(out == "hello world", "got \"%s\"", out.c_str());
    }
    // Entity at the very start and end, unsorted input order.
    {
        std::vector<Entity> ents = {
            { "email", 10, 23, 0.9f, "" },
            { "first_name", 0, 4, 0.9f, "" },
        };
        std::string out = apply_redaction("John says a@example.com now", ents);
        CHECK_MSG(out == "<FIRST_NAME> says <EMAIL> now", "got \"%s\"", out.c_str());
    }
    // Defensive: overlapping spans -- second span starting inside the first
    // is dropped rather than corrupting the splice.
    {
        std::vector<Entity> ents = {
            { "a", 0, 5, 0.9f, "" },
            { "b", 2, 8, 0.9f, "" },
        };
        std::string out = apply_redaction("0123456789", ents);
        CHECK_MSG(out == "<A>56789", "got \"%s\"", out.c_str());
    }

    if (failures) {
        std::fprintf(stderr, "%d check(s) failed\n", failures);
        return 1;
    }
    std::printf("PASS\n");
    return 0;
}
