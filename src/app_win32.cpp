// app_win32.cpp - Giao diện App Chat Box AI Kiểu 2 (Win32 C++ thuần túy)
// Tích hợp đầy đủ 3 mảng của nhóm:
//   - Bích Vân : history_store.h (Lưu/Tải lịch sử JSON) + model_manager.h (Quét & đổi model .gguf)
//   - Đạt Văn  : context_manager.h (Tự cắt ngữ cảnh)    + perf_monitor.h  (Đo tokens/s & latency)
//   - Fún Tường: sys_metrics.h (Đo RAM/VRAM)            + model_benchmark.h (Xuất báo cáo so sánh) + Giao diện Win32

#ifndef UNICODE
#    define UNICODE
#endif
#ifndef _UNICODE
#    define _UNICODE
#endif
#ifndef NOMINMAX
#    define NOMINMAX
#endif

#include <windows.h>
#include <commctrl.h>
#include <richedit.h>

#include <atomic>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <string>
#include <thread>
#include <vector>

#include "engine.h"
#include "sys_metrics.h"
#include "model_benchmark.h"

// Tự động nhận diện các module của Bích Vân và Đạt Văn khi ghép nhánh (không gây lỗi khi chạy lẻ)
#if __has_include("model_manager.h")
#    define HAS_MODEL_MANAGER 1
#    include "model_manager.h"
#else
#    define HAS_MODEL_MANAGER 0
#endif

#if __has_include("history_store.h")
#    define HAS_HISTORY_STORE 1
#    include "history_store.h"
#else
#    define HAS_HISTORY_STORE 0
#endif

#if __has_include("context_manager.h")
#    define HAS_CONTEXT_MANAGER 1
#    include "context_manager.h"
#else
#    define HAS_CONTEXT_MANAGER 0
#endif

#if __has_include("perf_monitor.h")
#    define HAS_PERF_MONITOR 1
#    include "perf_monitor.h"
#else
#    define HAS_PERF_MONITOR 0
#endif

namespace fs = std::filesystem;

enum {
    IDC_MODEL_COMBO = 101,
    IDC_BTN_SWITCH  = 102,
    IDC_BTN_NEW     = 103,
    IDC_BTN_SAVE    = 104,
    IDC_BTN_LOAD    = 105,
    IDC_BTN_REPORT  = 106,
    IDC_STATUS      = 107,
    IDC_CHAT_LOG    = 108,
    IDC_INPUT_BOX   = 109,
    IDC_BTN_SEND    = 110,
    IDT_STATS_TIMER = 201
};

enum {
    WM_APP_TOKEN     = WM_APP + 1,
    WM_APP_CHAT_DONE = WM_APP + 2,
    WM_APP_LOAD_DONE = WM_APP + 3
};

struct ChatDonePayload {
    bool        ok          = false;
    bool        hit_limit   = false;
    std::string error;
    std::string text;
    double      tps         = 0.0;
    double      latency_ms  = 0.0;
    double      reuse_pct   = 0.0;
    int         n_generated = 0;
    int         trimmed     = 0;
};

struct LoadDonePayload {
    bool        ok = false;
    std::string error;
    std::string model_name;
};

static HWND    g_hwnd         = nullptr;
static HWND    g_combo_model  = nullptr;
static HWND    g_btn_switch   = nullptr;
static HWND    g_btn_new      = nullptr;
static HWND    g_btn_save     = nullptr;
static HWND    g_btn_load     = nullptr;
static HWND    g_btn_report   = nullptr;
static HWND    g_lbl_status   = nullptr;
static HWND    g_chat_log     = nullptr;
static HWND    g_input_box    = nullptr;
static HWND    g_btn_send     = nullptr;
static HFONT   g_font_ui      = nullptr;
static WNDPROC g_orig_edit_wp = nullptr;

static Engine                   g_engine;
static EngineConfig             g_cfg;
static std::string              g_models_dir = "C:\\models";
static std::vector<ChatMessage> g_history;
static std::atomic_bool         g_busy{ false };
static std::thread              g_worker;

static double         g_last_tps     = 0.0;
static double         g_last_latency = 0.0;
static GpuVramStats   g_last_vram{};
static ModelBenchmark g_benchmark;

#if HAS_MODEL_MANAGER
static std::vector<ModelInfo> g_models;
#endif
#if HAS_PERF_MONITOR
static SessionPerfTracker g_perf_tracker;
#endif

static const std::string kSystemPrompt =
    "Bạn là một trợ lý AI hữu ích. Hãy luôn trả lời bằng tiếng Việt, rõ ràng và ngắn gọn.";

static std::wstring utf8_to_wide(const std::string & s) {
    if (s.empty()) return L"";
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    std::wstring w(static_cast<size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), &w[0], n);
    return w;
}

static std::string wide_to_utf8(const std::wstring & w) {
    if (w.empty()) return "";
    int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    std::string s(static_cast<size_t>(n), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), &s[0], n, nullptr, nullptr);
    return s;
}

static std::string current_model_filename() {
    if (g_cfg.model_path.empty()) return "(Chưa chọn model)";
    return fs::u8path(g_cfg.model_path).filename().u8string();
}

static void append_rich_text(const std::wstring & text, COLORREF color, bool bold = false) {
    if (!g_chat_log || text.empty()) return;
    CHARRANGE cr{ -1, -1 };
    SendMessageW(g_chat_log, EM_EXSETSEL, 0, reinterpret_cast<LPARAM>(&cr));

    CHARFORMAT2W cf{};
    cf.cbSize      = sizeof(cf);
    cf.dwMask      = CFM_COLOR | CFM_BOLD | CFM_FACE | CFM_SIZE;
    cf.crTextColor = color;
    cf.dwEffects   = bold ? CFE_BOLD : 0;
    cf.yHeight     = 205;
    wcscpy_s(cf.szFaceName, L"Segoe UI");
    SendMessageW(g_chat_log, EM_SETCHARFORMAT, SCF_SELECTION, reinterpret_cast<LPARAM>(&cf));

    SendMessageW(g_chat_log, EM_REPLACESEL, FALSE, reinterpret_cast<LPARAM>(text.c_str()));
    SendMessageW(g_chat_log, WM_VSCROLL, SB_BOTTOM, 0);
}

static void update_status_bar(const std::wstring & prefix = L"") {
    auto mem = get_process_memory_stats();
    std::wstring st = prefix.empty() ? (g_engine.is_loaded() ? L"Sẵn sàng" : L"Chưa nạp model") : prefix;

    wchar_t vram_part[96];
    if (g_last_vram.available) {
        std::swprintf(vram_part, 96, L"VRAM: %.0f/%.0f MB", g_last_vram.used_mb, g_last_vram.total_mb);
    } else {
        wcscpy_s(vram_part, L"VRAM: CPU");
    }

    wchar_t buf[640];
    std::swprintf(buf, 640,
                  L" %s | Model: %s | Ngữ cảnh: %d/%d | RAM: %.0f MB | %s | %.1f tok/s | TTFT: %.0f ms",
                  st.c_str(), utf8_to_wide(current_model_filename()).c_str(),
                  g_engine.n_ctx_used(), g_engine.n_ctx(),
                  mem.working_set_mb, vram_part, g_last_tps, g_last_latency);
    SetWindowTextW(g_lbl_status, buf);
}

static void set_ui_busy(bool b, const std::wstring & status_msg) {
    g_busy.store(b);
    for (HWND h : { g_btn_send, g_btn_switch, g_btn_new, g_btn_save, g_btn_load, g_btn_report, g_combo_model }) {
        if (h) EnableWindow(h, !b);
    }
    update_status_bar(status_msg);
}

static void join_worker() {
    if (g_worker.joinable()) g_worker.join();
}

static void refresh_model_combo() {
    SendMessageW(g_combo_model, CB_RESETCONTENT, 0, 0);
#if HAS_MODEL_MANAGER
    g_models = scan_models(g_models_dir);
    int sel_idx = 0;
    for (size_t i = 0; i < g_models.size(); ++i) {
        std::string label = g_models[i].name + " (" + format_file_size(g_models[i].size_bytes) + ")";
        SendMessageW(g_combo_model, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(utf8_to_wide(label).c_str()));
        if (same_model_path(g_models[i].path, g_cfg.model_path)) sel_idx = static_cast<int>(i);
    }
    if (!g_models.empty()) SendMessageW(g_combo_model, CB_SETCURSEL, sel_idx, 0);
#else
    if (!g_cfg.model_path.empty()) {
        SendMessageW(g_combo_model, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(utf8_to_wide(current_model_filename()).c_str()));
        SendMessageW(g_combo_model, CB_SETCURSEL, 0, 0);
    }
#endif
}

static void start_load_model(const std::string & path) {
    if (g_busy.load() || path.empty()) return;
    join_worker();
    set_ui_busy(true, L"Đang nạp model...");
    append_rich_text(L"[Hệ thống] Đang nạp model: " + utf8_to_wide(fs::u8path(path).filename().u8string()) + L"...\r\n",
                     RGB(100, 116, 139), false);

    g_worker = std::thread([path]() {
        auto * p = new LoadDonePayload();
        std::string err;
#if HAS_MODEL_MANAGER
        p->ok = switch_model(g_engine, g_cfg, path, err);
#else
        g_cfg.model_path = path;
        p->ok = g_engine.load(g_cfg, &err);
#endif
        p->error      = err;
        p->model_name = current_model_filename();
        g_last_vram   = get_gpu_vram_stats();
        PostMessageW(g_hwnd, WM_APP_LOAD_DONE, 0, reinterpret_cast<LPARAM>(p));
    });
}

static void trigger_send_message() {
    if (g_busy.load() || !g_engine.is_loaded()) return;

    int len = GetWindowTextLengthW(g_input_box);
    if (len <= 0) return;
    std::wstring wtext(static_cast<size_t>(len), L'\0');
    GetWindowTextW(g_input_box, &wtext[0], len + 1);

    size_t a = wtext.find_first_not_of(L" \t\r\n");
    if (a == std::wstring::npos) return;
    size_t b = wtext.find_last_not_of(L" \t\r\n");
    wtext = wtext.substr(a, b - a + 1);
    SetWindowTextW(g_input_box, L"");

    g_history.push_back({ "user", wide_to_utf8(wtext) });

    // Tự động cắt ngữ cảnh cũ nếu sắp đầy (module của Đạt Văn)
    int trimmed_count = 0;
#if HAS_CONTEXT_MANAGER
    auto trim_rep = trim_history_to_fit(g_engine, g_history, 256);
    trimmed_count = trim_rep.removed_messages;
    if (trimmed_count > 0) {
        wchar_t tbuf[160];
        std::swprintf(tbuf, 160, L"[Context Manager] Ngữ cảnh sắp đầy — đã tự động cắt %d tin nhắn cũ.\r\n", trimmed_count);
        append_rich_text(tbuf, RGB(180, 83, 9), false);
    }
#endif

    append_rich_text(L"\r\nBạn: ", RGB(29, 78, 216), true);
    append_rich_text(wtext + L"\r\n", RGB(15, 23, 42), false);
    append_rich_text(L"AI: ", RGB(124, 58, 237), true);

    join_worker();
    set_ui_busy(true, L"AI đang trả lời...");

    std::vector<ChatMessage> snapshot = g_history;
    g_worker = std::thread([snapshot, trimmed_count]() {
        auto * done   = new ChatDonePayload();
        done->trimmed = trimmed_count;

        auto on_piece = [](const std::string & piece) {
            auto * wp = new std::wstring(utf8_to_wide(piece));
            PostMessageW(g_hwnd, WM_APP_TOKEN, 0, reinterpret_cast<LPARAM>(wp));
        };

#if HAS_PERF_MONITOR
        TurnPerfMetrics pm{};
        ChatResult r      = run_chat_measured(g_engine, snapshot, on_piece, pm);
        done->tps         = pm.tokens_per_sec;
        done->latency_ms  = pm.latency_ms;
        done->reuse_pct   = pm.cache_reuse_pct;
        done->n_generated = pm.n_generated;
        if (r.ok) g_perf_tracker.record(pm);
#else
        auto t0      = std::chrono::steady_clock::now();
        ChatResult r = g_engine.chat(snapshot, on_piece);
        double ms    = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        done->tps         = (ms > 0.0) ? (r.n_generated_tokens * 1000.0 / ms) : 0.0;
        done->latency_ms  = ms;
        done->n_generated = r.n_generated_tokens;
#endif

        done->ok        = r.ok;
        done->hit_limit = r.hit_context_limit;
        done->error     = r.error;
        done->text      = r.text;

        if (r.ok) {
            auto mem    = get_process_memory_stats();
            g_last_vram = get_gpu_vram_stats();
            BenchmarkSample bs;
            bs.model_name     = current_model_filename();
            bs.tokens_per_sec = done->tps;
            bs.latency_ms     = done->latency_ms;
            bs.ram_mb         = mem.working_set_mb;
            bs.vram_mb        = g_last_vram.available ? g_last_vram.used_mb : 0.0;
            bs.n_generated    = done->n_generated;
            bs.n_ctx          = g_engine.n_ctx();
            g_benchmark.add_sample(bs);
        }

        PostMessageW(g_hwnd, WM_APP_CHAT_DONE, 0, reinterpret_cast<LPARAM>(done));
    });
}

static LRESULT CALLBACK InputEditProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_KEYDOWN && wParam == VK_RETURN) {
        if ((GetKeyState(VK_SHIFT) & 0x8000) == 0) {
            trigger_send_message();
            return 0;
        }
    }
    return CallWindowProcW(g_orig_edit_wp, hwnd, msg, wParam, lParam);
}

static void layout_controls(int w, int h) {
    const int pad   = 10;
    const int top_h = 30;
    const int st_h  = 24;
    const int in_h  = 68;
    const int bw    = 82;

    int right_total = bw * 5 + pad * 5;
    int combo_w     = w - pad * 2 - 52 - right_total;
    if (combo_w < 140) combo_w = 140;

    int x = pad + 52;
    MoveWindow(g_combo_model, x, pad, combo_w, 260, TRUE); x += combo_w + pad;
    MoveWindow(g_btn_switch,  x, pad, bw, top_h, TRUE);    x += bw + pad;
    MoveWindow(g_btn_new,     x, pad, bw, top_h, TRUE);    x += bw + pad;
    MoveWindow(g_btn_save,    x, pad, bw, top_h, TRUE);    x += bw + pad;
    MoveWindow(g_btn_load,    x, pad, bw, top_h, TRUE);    x += bw + pad;
    MoveWindow(g_btn_report,  x, pad, bw, top_h, TRUE);

    int y_st = pad + top_h + 6;
    MoveWindow(g_lbl_status, pad, y_st, w - pad * 2, st_h, TRUE);

    int y_chat = y_st + st_h + 6;
    int chat_h = h - y_chat - in_h - pad * 2;
    if (chat_h < 100) chat_h = 100;
    MoveWindow(g_chat_log, pad, y_chat, w - pad * 2, chat_h, TRUE);

    int y_in = y_chat + chat_h + pad;
    int in_w = w - pad * 3 - 92;
    if (in_w < 120) in_w = 120;
    MoveWindow(g_input_box, pad, y_in, in_w, in_h, TRUE);
    MoveWindow(g_btn_send, pad * 2 + in_w, y_in, 92, in_h, TRUE);
}

static void rerender_history_to_richedit() {
    SetWindowTextW(g_chat_log, L"");
    append_rich_text(L"=== Đã nạp lịch sử hội thoại ===\r\n", RGB(22, 163, 74), true);
    for (const auto & m : g_history) {
        if (m.role == "user") {
            append_rich_text(L"\r\nBạn: ", RGB(29, 78, 216), true);
            append_rich_text(utf8_to_wide(m.content) + L"\r\n", RGB(15, 23, 42), false);
        } else if (m.role == "assistant") {
            append_rich_text(L"AI: ", RGB(124, 58, 237), true);
            append_rich_text(utf8_to_wide(m.content) + L"\r\n", RGB(15, 23, 42), false);
        }
    }
}

static LRESULT CALLBACK MainWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            g_font_ui = CreateFontW(-15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                    DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                    CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");

            HWND lbl_m = CreateWindowW(L"STATIC", L"Model:", WS_CHILD | WS_VISIBLE | SS_CENTERIMAGE,
                                       10, 10, 48, 30, hwnd, nullptr, nullptr, nullptr);
            SendMessageW(lbl_m, WM_SETFONT, reinterpret_cast<WPARAM>(g_font_ui), TRUE);

            g_combo_model = CreateWindowW(L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL,
                                          62, 10, 260, 260, hwnd, reinterpret_cast<HMENU>(IDC_MODEL_COMBO), nullptr, nullptr);
            g_btn_switch  = CreateWindowW(L"BUTTON", L"Đổi model", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                          0, 0, 82, 30, hwnd, reinterpret_cast<HMENU>(IDC_BTN_SWITCH), nullptr, nullptr);
            g_btn_new     = CreateWindowW(L"BUTTON", L"Chat mới", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                          0, 0, 82, 30, hwnd, reinterpret_cast<HMENU>(IDC_BTN_NEW), nullptr, nullptr);
            g_btn_save    = CreateWindowW(L"BUTTON", L"Lưu JSON", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                          0, 0, 82, 30, hwnd, reinterpret_cast<HMENU>(IDC_BTN_SAVE), nullptr, nullptr);
            g_btn_load    = CreateWindowW(L"BUTTON", L"Tải JSON", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                          0, 0, 82, 30, hwnd, reinterpret_cast<HMENU>(IDC_BTN_LOAD), nullptr, nullptr);
            g_btn_report  = CreateWindowW(L"BUTTON", L"Báo cáo", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                          0, 0, 82, 30, hwnd, reinterpret_cast<HMENU>(IDC_BTN_REPORT), nullptr, nullptr);

            g_lbl_status = CreateWindowW(L"STATIC", L" Đang khởi tạo...", WS_CHILD | WS_VISIBLE | SS_CENTERIMAGE | WS_BORDER,
                                         10, 46, 900, 24, hwnd, reinterpret_cast<HMENU>(IDC_STATUS), nullptr, nullptr);

            g_chat_log = CreateWindowExW(WS_EX_CLIENTEDGE, MSFTEDIT_CLASS, L"",
                                         WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL,
                                         10, 76, 900, 420, hwnd, reinterpret_cast<HMENU>(IDC_CHAT_LOG), nullptr, nullptr);
            SendMessageW(g_chat_log, EM_SETBKGNDCOLOR, 0, RGB(248, 250, 252));

            g_input_box = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                                          WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_WANTRETURN | ES_AUTOVSCROLL,
                                          10, 506, 780, 68, hwnd, reinterpret_cast<HMENU>(IDC_INPUT_BOX), nullptr, nullptr);
            g_orig_edit_wp = reinterpret_cast<WNDPROC>(
                SetWindowLongPtrW(g_input_box, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(InputEditProc)));

            g_btn_send = CreateWindowW(L"BUTTON", L"Gửi", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
                                       800, 506, 92, 68, hwnd, reinterpret_cast<HMENU>(IDC_BTN_SEND), nullptr, nullptr);

            for (HWND c : { g_combo_model, g_btn_switch, g_btn_new, g_btn_save, g_btn_load, g_btn_report, g_lbl_status, g_input_box, g_btn_send }) {
                SendMessageW(c, WM_SETFONT, reinterpret_cast<WPARAM>(g_font_ui), TRUE);
            }

            refresh_model_combo();
            SetTimer(hwnd, IDT_STATS_TIMER, 2500, nullptr);

            append_rich_text(L"=== Chat Box AI Offline — Bản ghép 3 thành viên (Win32 Kiểu 2) ===\r\n", RGB(37, 99, 235), true);
            append_rich_text(L"• Bích Vân: Lưu/Tải lịch sử JSON + Chọn & đổi model .gguf\r\n"
                             L"• Đạt Văn : Tự động cắt ngữ cảnh + Đo tokens/s & latency (TTFT)\r\n"
                             L"• Fún Tường: Đo RAM/VRAM + So sánh model & Giao diện Win32\r\n",
                             RGB(100, 116, 139), false);

            if (!g_cfg.model_path.empty()) {
                start_load_model(g_cfg.model_path);
            } else {
                update_status_bar(L"Chưa có file .gguf trong C:\\models");
            }
            return 0;
        }
        case WM_SIZE:
            layout_controls(LOWORD(lParam), HIWORD(lParam));
            return 0;

        case WM_TIMER:
            if (wParam == IDT_STATS_TIMER && !g_busy.load()) update_status_bar();
            return 0;

        case WM_COMMAND: {
            int id = LOWORD(wParam);
            if (id == IDC_BTN_SEND) {
                trigger_send_message();
            } else if (id == IDC_BTN_NEW && !g_busy.load()) {
                g_history.clear();
                g_history.push_back({ "system", kSystemPrompt });
                g_engine.reset_cache();
                SetWindowTextW(g_chat_log, L"");
                append_rich_text(L"[Hệ thống] Đã bắt đầu cuộc trò chuyện mới.\r\n", RGB(100, 116, 139), false);
                update_status_bar();
            } else if (id == IDC_BTN_SWITCH && !g_busy.load()) {
#if HAS_MODEL_MANAGER
                int idx = static_cast<int>(SendMessageW(g_combo_model, CB_GETCURSEL, 0, 0));
                if (idx >= 0 && idx < static_cast<int>(g_models.size())) {
                    start_load_model(g_models[static_cast<size_t>(idx)].path);
                }
#else
                MessageBoxW(hwnd, L"Cần ghép nhánh bich-van (model_manager.h) để đổi nhiều model.", L"Thông báo", MB_OK | MB_ICONINFORMATION);
#endif
            } else if (id == IDC_BTN_SAVE && !g_busy.load()) {
#if HAS_HISTORY_STORE
                std::string err;
                const std::string path = default_history_path();
                if (save_history_json(path, g_history, err)) {
                    append_rich_text(L"[Bích Vân] Đã lưu lịch sử JSON vào: " + utf8_to_wide(path) + L"\r\n", RGB(22, 163, 74), false);
                } else {
                    MessageBoxW(hwnd, utf8_to_wide(err).c_str(), L"Lỗi lưu JSON", MB_OK | MB_ICONERROR);
                }
#else
                MessageBoxW(hwnd, L"Cần ghép nhánh bich-van (history_store.h) để lưu lịch sử JSON.", L"Thông báo", MB_OK | MB_ICONINFORMATION);
#endif
            } else if (id == IDC_BTN_LOAD && !g_busy.load()) {
#if HAS_HISTORY_STORE
                std::string err;
                std::vector<ChatMessage> loaded;
                const std::string path = default_history_path();
                if (load_history_json(path, loaded, err)) {
                    g_history = std::move(loaded);
                    g_engine.reset_cache();
                    rerender_history_to_richedit();
                    update_status_bar();
                } else {
                    MessageBoxW(hwnd, utf8_to_wide(err).c_str(), L"Lỗi tải JSON", MB_OK | MB_ICONWARNING);
                }
#else
                MessageBoxW(hwnd, L"Cần ghép nhánh bich-van (history_store.h) để tải lịch sử JSON.", L"Thông báo", MB_OK | MB_ICONINFORMATION);
#endif
            } else if (id == IDC_BTN_REPORT && !g_busy.load()) {
                std::string md_path, err;
                if (g_benchmark.export_reports("reports", md_path, err)) {
                    append_rich_text(L"[Fún Tường] Đã xuất báo cáo so sánh model tại: " + utf8_to_wide(md_path) +
                                         L" (và file .csv)\r\n",
                                     RGB(22, 163, 74), true);
                } else {
                    MessageBoxW(hwnd, utf8_to_wide(err).c_str(), L"Xuất báo cáo", MB_OK | MB_ICONINFORMATION);
                }
            }
            return 0;
        }
        case WM_APP_TOKEN: {
            auto * wp = reinterpret_cast<std::wstring *>(lParam);
            append_rich_text(*wp, RGB(15, 23, 42), false);
            delete wp;
            return 0;
        }
        case WM_APP_LOAD_DONE: {
            auto * p = reinterpret_cast<LoadDonePayload *>(lParam);
            join_worker();
            if (p->ok) {
                g_history.clear();
                g_history.push_back({ "system", kSystemPrompt });
                append_rich_text(L"[Hệ thống] Đã nạp xong model: " + utf8_to_wide(p->model_name) + L"!\r\n",
                                 RGB(22, 163, 74), true);
                set_ui_busy(false, L"Sẵn sàng");
                SetFocus(g_input_box);
            } else {
                append_rich_text(L"[Lỗi nạp model] " + utf8_to_wide(p->error) + L"\r\n", RGB(220, 38, 38), true);
                set_ui_busy(false, L"Lỗi nạp model");
            }
            delete p;
            return 0;
        }
        case WM_APP_CHAT_DONE: {
            auto * d = reinterpret_cast<ChatDonePayload *>(lParam);
            join_worker();
            g_last_tps     = d->tps;
            g_last_latency = d->latency_ms;
            if (d->ok) {
                g_history.push_back({ "assistant", d->text });
                wchar_t mbuf[256];
                std::swprintf(mbuf, 256, L"\r\n[%.1f tok/s | TTFT %.0f ms | KV cache %.0f%% | %d token%s]\r\n",
                              d->tps, d->latency_ms, d->reuse_pct, d->n_generated,
                              d->hit_limit ? L" | Hết ngữ cảnh" : L"");
                append_rich_text(mbuf, RGB(100, 116, 139), false);
            } else {
                if (!g_history.empty() && g_history.back().role == "user") g_history.pop_back();
                append_rich_text(L"\r\n[Lỗi] " + utf8_to_wide(d->error) + L"\r\n", RGB(220, 38, 38), true);
            }
            set_ui_busy(false, L"Sẵn sàng");
            SetFocus(g_input_box);
            delete d;
            return 0;
        }
        case WM_DESTROY:
            KillTimer(hwnd, IDT_STATS_TIMER);
            join_worker();
            if (g_font_ui) DeleteObject(g_font_ui);
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, PWSTR, int nCmdShow) {
    INITCOMMONCONTROLSEX icc{ sizeof(icc), ICC_STANDARD_CLASSES };
    InitCommonControlsEx(&icc);
    LoadLibraryW(L"Msftedit.dll");

    g_cfg.n_ctx     = 2048;
    g_cfg.n_threads = 8;

#if HAS_MODEL_MANAGER
    g_models_dir = detect_models_dir("");
    auto list    = scan_models(g_models_dir);
    if (!list.empty()) g_cfg.model_path = list[0].path;
#else
    if (fs::exists("C:\\models\\Llama-3.2-3B-Instruct-Q4_K_M.gguf")) {
        g_cfg.model_path = "C:\\models\\Llama-3.2-3B-Instruct-Q4_K_M.gguf";
    }
#endif

    llama_log_set([](enum ggml_log_level, const char *, void *) {}, nullptr);
    llama_backend_init();

    const wchar_t * kClass = L"ChatBoxAIWin32TeamClass";
    WNDCLASSEXW wc{};
    wc.cbSize        = sizeof(wc);
    wc.lpfnWndProc   = MainWndProc;
    wc.hInstance     = hInst;
    wc.hCursor       = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wc.lpszClassName = kClass;
    RegisterClassExW(&wc);

    g_hwnd = CreateWindowExW(0, kClass, L"Chat Box AI Offline — Win32 C++ (Nhóm 3 thành viên)",
                             WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 960, 660,
                             nullptr, nullptr, hInst, nullptr);
    ShowWindow(g_hwnd, nCmdShow);
    UpdateWindow(g_hwnd);

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    g_engine.unload();
    llama_backend_free();
    return 0;
}
