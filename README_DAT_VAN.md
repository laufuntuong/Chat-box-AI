# Nhánh `dat-van` — Phần việc của Đạt Văn

Phân công theo tài liệu đồ án (Đề 46):
- **Quản lý ngữ cảnh (Context Manager)**: Tự động đếm token bằng `engine.count_tokens()` và cắt bớt tin nhắn cũ khi hội thoại sắp vượt `n_ctx`.
- **Đo hiệu năng (`tokens/s` và `latency`/TTFT)**: Dùng `std::chrono` đo quanh `engine.chat()`, tính tốc độ sinh token, thời gian chờ chữ đầu tiên (TTFT) và tỷ lệ tái sử dụng KV cache.

## Các file phụ trách
| File | Chức năng |
| :--- | :--- |
| `src/context_manager.h`, `src/context_manager.cpp` | `trim_history_to_fit()`, `context_usage_percent()` — tự cắt cặp `(user, assistant)` cũ nhất khi vượt ngưỡng, luôn giữ `system prompt` và lượt hỏi mới nhất. |
| `src/perf_monitor.h`, `src/perf_monitor.cpp` | `run_chat_measured()`, `SessionPerfTracker` — đo `latency_ms` (TTFT), `decode_ms`, `tokens_per_sec`, `cache_reuse_pct` và trung bình cả phiên. |

## Cách ghép vào bản chung
Không sửa `src/engine.h`, `src/engine.cpp` hay `src/main.cpp`. Khi merge cùng nhánh `bich-van` và `fun-tuong`, `CMakeLists.txt` và `src/app_win32.cpp` sẽ tự động kích hoạt tính năng tự cắt ngữ cảnh và hiển thị `tok/s`, `TTFT`, `% KV cache` trên giao diện Win32.
