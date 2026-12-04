// perf_monitor.cpp - Phần của Đạt Văn: Đo thời gian quanh Engine::chat() bằng std::chrono
#include "perf_monitor.h"

#include <chrono>

using Clock = std::chrono::steady_clock;

ChatResult run_chat_measured(
    Engine & engine,
    const std::vector<ChatMessage> & messages,
    const TokenCallback & on_piece,
    TurnPerfMetrics & out_metrics) {
    out_metrics = TurnPerfMetrics{};

    bool got_first_token = false;
    const auto t_start   = Clock::now();
    auto       t_first   = t_start;

    ChatResult r = engine.chat(messages, [&](const std::string & piece) {
        if (!got_first_token) {
            got_first_token = true;
            t_first         = Clock::now();
        }
        if (on_piece) {
            on_piece(piece);
        }
    });

    const auto t_end = Clock::now();

    out_metrics.total_ms        = std::chrono::duration<double, std::milli>(t_end - t_start).count();
    out_metrics.latency_ms      = got_first_token
                                      ? std::chrono::duration<double, std::milli>(t_first - t_start).count()
                                      : out_metrics.total_ms;
    out_metrics.decode_ms       = got_first_token
                                      ? std::chrono::duration<double, std::milli>(t_end - t_first).count()
                                      : 0.0;
    out_metrics.n_prompt_tokens = r.n_prompt_tokens;
    out_metrics.n_reused_tokens = r.n_reused_tokens;
    out_metrics.n_generated     = r.n_generated_tokens;

    if (r.n_prompt_tokens > 0) {
        out_metrics.cache_reuse_pct =
            (static_cast<double>(r.n_reused_tokens) * 100.0) / static_cast<double>(r.n_prompt_tokens);
    }

    const double gen_sec = (out_metrics.decode_ms > 1.0)
                               ? (out_metrics.decode_ms / 1000.0)
                               : (out_metrics.total_ms / 1000.0);
    if (r.n_generated_tokens > 0 && gen_sec > 0.0) {
        out_metrics.tokens_per_sec = static_cast<double>(r.n_generated_tokens) / gen_sec;
    }

    return r;
}

void SessionPerfTracker::record(const TurnPerfMetrics & m) {
    ++turns_;
    total_gen_tokens_ += m.n_generated;
    sum_tps_ += m.tokens_per_sec;
    sum_latency_ms_ += m.latency_ms;
}

void SessionPerfTracker::reset() {
    turns_            = 0;
    total_gen_tokens_ = 0;
    sum_tps_          = 0.0;
    sum_latency_ms_   = 0.0;
}

double SessionPerfTracker::avg_tokens_per_sec() const {
    return (turns_ > 0) ? (sum_tps_ / static_cast<double>(turns_)) : 0.0;
}

double SessionPerfTracker::avg_latency_ms() const {
    return (turns_ > 0) ? (sum_latency_ms_ / static_cast<double>(turns_)) : 0.0;
}
