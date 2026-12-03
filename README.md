# Chat-box-AI — Đề 46: Chatbot AI offline (C++, llama.cpp, GGUF)

Lõi chatbot AI offline bằng C++17 sử dụng `llama.cpp` và model định dạng `GGUF`.

## Cấu trúc thư mục

```text
Chat-box-AI/
├── CMakeLists.txt              # Cấu hình build
├── src/
│   ├── main.cpp                # Nhập, xuất, vòng chat console
│   ├── engine.h                # Khai báo lớp Engine (lõi chatbot)
│   └── engine.cpp              # Cài đặt lớp Engine (bọc llama.cpp)
├── third_party/
│   └── llama.cpp/              # Mã nguồn llama.cpp (tự clone, không đưa lên Git)
└── build/                      # CMake tự tạo (không đưa lên Git)
```

## Hướng dẫn dựng môi trường & build (Windows)

### 1. Tải `llama.cpp` và cố định phiên bản

```powershell
git clone https://github.com/ggml-org/llama.cpp third_party/llama.cpp
cd third_party\llama.cpp
git checkout 848bbda90
cd ..\..
```

### 2. Tải model GGUF

Tải file model `Llama-3.2-3B-Instruct-Q4_K_M.gguf` (hoặc Qwen2.5 Instruct Q4_K_M) và đặt vào `C:\models\` (không đưa file `.gguf` lên Git).

### 3. Build bằng CMake (Visual Studio 2022, 64-bit, Release)

```powershell
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

### 4. Chạy chatbot

```powershell
.\build\bin\Release\chatbot.exe -m "C:\models\Llama-3.2-3B-Instruct-Q4_K_M.gguf" -c 2048 -t 4
```

Trong lúc chat: gõ `/moi` để bắt đầu cuộc trò chuyện mới, `/thoat` để thoát.

## Quy tắc làm việc nhóm

- **Không sửa trực tiếp lên `main`**, mỗi thành viên tách nhánh riêng từ `main`.
- Giữ nguyên chữ ký các hàm công khai trong `src/engine.h`.
- Không đưa `build/`, `third_party/llama.cpp/` và các file `*.gguf` lên Git.
