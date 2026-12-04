// sys_metrics.cpp - Phần của Fún Tường: Cài đặt đo RAM (PSAPI) và VRAM GPU (nvidia-smi)
#include "sys_metrics.h"

#include <cstdio>
#include <sstream>

#ifdef _WIN32
#    ifndef NOMINMAX
#        define NOMINMAX
#    endif
#    ifndef WIN32_LEAN_AND_MEAN
#        define WIN32_LEAN_AND_MEAN
#    endif
#    include <windows.h>
#    include <psapi.h>
#endif

ProcessMemoryStats get_process_memory_stats() {
    ProcessMemoryStats s;
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS_EX pmc{};
    if (GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS *>(&pmc), sizeof(pmc))) {
        s.working_set_mb   = static_cast<double>(pmc.WorkingSetSize) / (1024.0 * 1024.0);
        s.private_bytes_mb = static_cast<double>(pmc.PrivateUsage) / (1024.0 * 1024.0);
    }
    MEMORYSTATUSEX ms{};
    ms.dwLength = sizeof(ms);
    if (GlobalMemoryStatusEx(&ms)) {
        s.system_total_mb = static_cast<double>(ms.ullTotalPhys) / (1024.0 * 1024.0);
        s.system_avail_mb = static_cast<double>(ms.ullAvailPhys) / (1024.0 * 1024.0);
    }
#endif
    return s;
}

static std::string trim_str(const std::string & s) {
    const size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    const size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

GpuVramStats get_gpu_vram_stats() {
    GpuVramStats g;
#ifdef _WIN32
    SECURITY_ATTRIBUTES sa{};
    sa.nLength        = sizeof(sa);
    sa.bInheritHandle = TRUE;

    HANDLE read_pipe  = nullptr;
    HANDLE write_pipe = nullptr;
    if (!CreatePipe(&read_pipe, &write_pipe, &sa, 0)) {
        return g;
    }
    SetHandleInformation(read_pipe, HANDLE_FLAG_INHERIT, 0);

    STARTUPINFOA si{};
    si.cb          = sizeof(si);
    si.dwFlags     = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    si.hStdOutput  = write_pipe;
    si.hStdError   = write_pipe;

    PROCESS_INFORMATION pi{};
    char cmd[] = "nvidia-smi --query-gpu=name,memory.used,memory.total --format=csv,noheader,nounits";
    BOOL ok    = CreateProcessA(nullptr, cmd, nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi);
    CloseHandle(write_pipe);

    if (!ok) {
        CloseHandle(read_pipe);
        return g;
    }

    std::string output;
    char        buf[512];
    DWORD       read_bytes = 0;
    while (ReadFile(read_pipe, buf, sizeof(buf) - 1, &read_bytes, nullptr) && read_bytes > 0) {
        output.append(buf, read_bytes);
    }
    WaitForSingleObject(pi.hProcess, 1500);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    CloseHandle(read_pipe);

    // Lấy dòng đầu tiên: "NVIDIA GeForce RTX 3050 ..., 512, 6144"
    size_t nl = output.find('\n');
    std::string line = (nl == std::string::npos) ? output : output.substr(0, nl);
    std::stringstream ss(line);
    std::string name, used, total;
    if (std::getline(ss, name, ',') && std::getline(ss, used, ',') && std::getline(ss, total, ',')) {
        try {
            g.gpu_name  = trim_str(name);
            g.used_mb   = std::stod(trim_str(used));
            g.total_mb  = std::stod(trim_str(total));
            g.available = !g.gpu_name.empty() && g.total_mb > 0.0;
        } catch (...) {
            g.available = false;
        }
    }
#endif
    return g;
}
