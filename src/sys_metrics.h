// sys_metrics.h - Phần của Fún Tường: Đo bộ nhớ RAM tiến trình và VRAM GPU NVIDIA trên Windows
#pragma once

#include <string>

struct ProcessMemoryStats {
    double working_set_mb   = 0.0;  // RAM vật lý tiến trình đang dùng (MB)
    double private_bytes_mb = 0.0;  // Bộ nhớ riêng đã cấp phát (MB)
    double system_avail_mb  = 0.0;  // RAM hệ thống còn trống (MB)
    double system_total_mb  = 0.0;  // Tổng RAM hệ thống (MB)
};

struct GpuVramStats {
    bool        available = false;
    std::string gpu_name;
    double      used_mb   = 0.0;
    double      total_mb  = 0.0;
};

// Đo RAM hiện tại của tiến trình và RAM tổng hệ thống.
ProcessMemoryStats get_process_memory_stats();

// Đo VRAM GPU NVIDIA qua nvidia-smi (chạy ẩn không nháy cửa sổ console).
// Nếu máy không có GPU NVIDIA hoặc không có nvidia-smi -> available = false.
GpuVramStats get_gpu_vram_stats();
