// context_manager.cpp - Phần của Đạt Văn: Cài đặt tự động cắt bớt lịch sử khi sắp đầy ngữ cảnh
#include "context_manager.h"

#include <algorithm>

ContextTrimReport trim_history_to_fit(
    const Engine & engine,
    std::vector<ChatMessage> & history,
    int reserve_tokens) {
    ContextTrimReport rep;
    if (!engine.is_loaded() || history.empty()) {
        return rep;
    }

    rep.n_ctx_limit = engine.n_ctx();
    const int budget = std::max(64, rep.n_ctx_limit - std::max(64, reserve_tokens));

    int cur = engine.count_tokens(history, true);
    if (cur < 0) {
        return rep;
    }
    rep.tokens_before = cur;
    rep.tokens_after  = cur;

    const size_t first_removable = (!history.empty() && history[0].role == "system") ? 1 : 0;

    // Giữ lại ít nhất 1 tin nhắn cuối cùng (câu hỏi hiện tại của user)
    while (cur > budget && history.size() > first_removable + 1) {
        // Nếu có cặp (user, assistant) cũ ở đầu, xóa cả cặp để giữ hội thoại cân đối
        if (history.size() > first_removable + 2 &&
            history[first_removable].role == "user" &&
            history[first_removable + 1].role == "assistant") {
            history.erase(history.begin() + static_cast<long>(first_removable),
                          history.begin() + static_cast<long>(first_removable + 2));
            rep.removed_messages += 2;
        } else {
            history.erase(history.begin() + static_cast<long>(first_removable));
            rep.removed_messages += 1;
        }

        cur = engine.count_tokens(history, true);
        if (cur < 0) {
            break;
        }
        rep.tokens_after = cur;
    }

    return rep;
}

double context_usage_percent(const Engine & engine) {
    const int total = engine.n_ctx();
    if (total <= 0) return 0.0;
    return (static_cast<double>(engine.n_ctx_used()) * 100.0) / static_cast<double>(total);
}
