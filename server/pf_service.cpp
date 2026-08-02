#include "pf_service.h"
#include "redact.h"

namespace pf::server {

PrivacyFilterService::~PrivacyFilterService() { shutdown(); }

bool PrivacyFilterService::load(const std::string & model_path, const std::string & device,
                                 int n_threads, int32_t window, std::string & error) {
    ctx_ = pf_load(model_path.c_str(), device.empty() ? nullptr : device.c_str(), n_threads);
    if (const char * err = pf_last_error(ctx_)) {
        error = err;
        pf_free(ctx_);
        ctx_ = nullptr;
        return false;
    }
    pf_set_window(ctx_, window);
    return true;
}

void PrivacyFilterService::shutdown() {
    std::unique_lock lock(lifecycle_mutex_);
    if (ctx_) {
        pf_free(ctx_);
        ctx_ = nullptr;
    }
}

bool PrivacyFilterService::classify(const std::string & text, float threshold,
                                     std::vector<Entity> & out, size_t & n_tokens,
                                     std::string & error) {
    std::shared_lock lock(lifecycle_mutex_);
    if (!ctx_) {
        error = "model not loaded";
        return false;
    }

    // pf::model::forward reuses one persistent compute buffer per pf_ctx
    // (src/backend.h); concurrent calls would race on it, so only one
    // classify() actually runs inference at a time even though several may
    // hold the shared lifecycle lock simultaneously.
    std::lock_guard<std::mutex> infer_lock(infer_mutex_);

    int32_t * tok_ids     = nullptr;
    int32_t * tok_offsets = nullptr;
    n_tokens = 0;
    if (pf_tokenize(ctx_, text.data(), text.size(), &tok_ids, &tok_offsets, &n_tokens) != 0) {
        const char * err = pf_last_error(ctx_);
        error = err ? err : "tokenize failed";
        return false;
    }
    pf_buf_free(tok_ids);
    pf_buf_free(tok_offsets);

    pf_entity * ents  = nullptr;
    size_t      n_ents = 0;
    if (pf_classify(ctx_, text.data(), text.size(), threshold, &ents, &n_ents) != 0) {
        const char * err = pf_last_error(ctx_);
        error = err ? err : "classify failed";
        return false;
    }

    out.clear();
    out.reserve(n_ents);
    try {
        for (size_t i = 0; i < n_ents; i++) {
            if (ents[i].start < 0 || ents[i].end > (int32_t) text.size() || ents[i].start >= ents[i].end) continue;
            out.push_back(Entity{
                ents[i].label,
                ents[i].start,
                ents[i].end,
                ents[i].score,
                text.substr((size_t) ents[i].start, (size_t) (ents[i].end - ents[i].start)),
            });
        }
    } catch (...) {
        pf_entities_free(ents, n_ents);
        throw;
    }
    pf_entities_free(ents, n_ents);
    return true;
}

bool PrivacyFilterService::redact(const std::string & text, float threshold,
                                   std::string & out, std::string & error) {
    std::vector<Entity> entities;
    size_t               n_tokens = 0;
    if (!classify(text, threshold, entities, n_tokens, error)) return false;
    out = apply_redaction(text, std::move(entities));
    return true;
}

} // namespace pf::server
