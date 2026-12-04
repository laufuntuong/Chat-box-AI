# Nhánh `fun-tuong` — Phần việc của Fún Tường

Phân công theo tài liệu đồ án (Đề 46):
- **Đo RAM tiến trình & VRAM GPU NVIDIA**.
- **So sánh nhiều model (Llama 3.2 vs Qwen2.5)** và xuất bảng báo cáo `.md` / `.csv`.
- **Giao diện App Win32 C++ (Kiểu 2)** làm khung tích hợp phần việc của cả 3 thành viên.

## Các file phụ trách
| File | Chức năng |
| :--- | :--- |
| `src/sys_metrics.h`, `src/sys_metrics.cpp` | `get_process_memory_stats()`, `get_gpu_vram_stats()` — đo RAM (PSAPI) và VRAM GPU NVIDIA. |
| `src/model_benchmark.h`, `src/model_benchmark.cpp` | `ModelBenchmark` — gom số liệu từng model và xuất bảng so sánh ra `reports/so_sanh_model.md` và `.csv`. |
| `src/app_win32.cpp` | Giao diện cửa sổ Windows Win32 (Kiểu 2), tự động nhận diện và ghép module của **Bích Vân** (`history_store`, `model_manager`) và **Đạt Văn** (`context_manager`, `perf_monitor`). |
| `CMakeLists.txt`, `Chay_App_Kieu2.bat` | Cấu hình build tự động nhận module khi merge 3 nhánh. |

## Cách ghép đủ 3 nhánh (không xung đột)
1. Merge lần lượt `bich-van`, `dat-van`, `fun-tuong` vào nhánh tích hợp hoặc `main`.
2. Build bản Release:
```powershell
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target chatbot_win32 -j 8
.\build\bin\Release\chatbot_win32.exe
```
