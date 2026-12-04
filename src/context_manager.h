// context_manager.h - Phần của Đạt Văn: Quản lý ngữ cảnh (tự cắt tin nhắn cũ khi sắp đầy)
#pragma once

#include <vector>

#include "engine.h"

struct ContextTrimReport {
    int tokens_before    = 0;
    int tokens_after     = 0;
    int removed_messages = 0;
    int n_ctx_limit      = 0;
};

// Kiểm tra số token hiện tại bằng Engine::count_tokens() và cắt bớt các tin nhắn cũ nhất
// nếu hội thoại vượt quá (n_ctx - reserve_tokens).
// Luôn giữ lại system prompt (nếu ở vị trí đầu) và câu hỏi cuối cùng của người dùng.
ContextTrimReport trim_history_to_fit(
    const Engine & engine,
    std::vector<ChatMessage> & history,
    int reserve_tokens = 256);

// Tính phần trăm ngữ cảnh đang sử dụng (0..100).
double context_usage_percent(const Engine & engine);
