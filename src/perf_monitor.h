// perf_monitor.h - Phần của Đạt Văn: Đo tokens/s, latency (TTFT) và tỷ lệ tái sử dụng KV cache
#pragma once

#include <vector>

#include "engine.h"

struct TurnPerfMetrics {
    double latency_ms       = 0.0;  // Thời gian chờ mảnh chữ đầu tiên (TTFT - ms)
    double decode_ms        = 0.0;  // Thời gian sinh các token trả lời (ms)
    double total_ms         = 0.0;  // Tổng thời gian cả lượt chat (ms)
    double tokens_per_sec   = 0.0;  // Tốc độ sinh token (tokens/s)
    double cache_reuse_pct  = 0.0;  // Tỷ lệ token tái sử dụng từ KV cache (%)
    int    n_prompt_tokens  = 0;
    int    n_reused_tokens  = 0;
    int    n_generated      = 0;
};

// Gọi engine.chat() và đo chính xác latency (TTFT), tổng thời gian và tokens/s bằng std::chrono.
ChatResult run_chat_measured(
    Engine & engine,
    const std::vector<ChatMessage> & messages,
    const TokenCallback & on_piece,
    TurnPerfMetrics & out_metrics);

// Bộ tích lũy số liệu trung bình qua nhiều lượt chat trong một phiên.
class SessionPerfTracker {
public:
    void record(const TurnPerfMetrics & m);
    void reset();

    int    turns() const { return turns_; }
    int    total_generated_tokens() const { return total_gen_tokens_; }
    double avg_tokens_per_sec() const;
    double avg_latency_ms() const;

private:
    int    turns_            = 0;
    int    total_gen_tokens_ = 0;
    double sum_tps_          = 0.0;
    double sum_latency_ms_   = 0.0;
};
