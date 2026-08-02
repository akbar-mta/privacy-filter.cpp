// server/pf_service.h — owns the single pf_ctx and exposes a thread-safe
// classify/redact API. See docs/superpowers/plans/2026-08-02-pf-server.md
// for why classify() takes both a shared_mutex AND a plain mutex.
#pragma once

#include "pf.h"

#include <cstdint>
#include <mutex>
#include <shared_mutex>
#include <string>
#include <vector>

namespace pf::server {

struct Entity {
    std::string entity_group;
    int32_t     start;
    int32_t     end;
    float       score;
    std::string text;
};

class PrivacyFilterService {
  public:
    PrivacyFilterService() = default;
    ~PrivacyFilterService();

    PrivacyFilterService(const PrivacyFilterService &)             = delete;
    PrivacyFilterService & operator=(const PrivacyFilterService &) = delete;

    // Loads the model once. Must complete before any concurrent classify()/
    // shutdown() call begins — unlike those methods, load() is not
    // synchronized by lifecycle_mutex_. Returns false and sets error on failure.
    bool load(const std::string & model_path, const std::string & device,
              int n_threads, int32_t window, std::string & error);

    // Frees the model. Blocks until any in-flight classify() returns, then
    // excludes future ones. Idempotent.
    void shutdown();

    // entity spans scoring >= threshold, plus the input's token count
    // (pf_tokenize). False + error on failure (no model loaded, or an
    // inference error from pf_classify).
    bool classify(const std::string & text, float threshold,
                  std::vector<Entity> & out, size_t & n_tokens, std::string & error);

    // text with every entity span replaced by "<UPPER_ENTITY_GROUP>".
    bool redact(const std::string & text, float threshold,
                std::string & out, std::string & error);

  private:
    pf_ctx *                  ctx_ = nullptr;
    mutable std::shared_mutex lifecycle_mutex_;  // shared: classify: unique: shutdown
    mutable std::mutex        infer_mutex_;      // serializes pf_classify calls
};

} // namespace pf::server
