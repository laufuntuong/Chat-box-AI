// model_benchmark.cpp - Phần của Fún Tường: Cài đặt tổng hợp & xuất báo cáo so sánh model (Llama 3.2 vs Qwen2.5)
#include "model_benchmark.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <map>

namespace fs = std::filesystem;

void ModelBenchmark::add_sample(const BenchmarkSample & s) {
    if (!s.model_name.empty()) {
        samples_.push_back(s);
    }
}

void ModelBenchmark::clear() {
    samples_.clear();
}

std::vector<ModelBenchmarkSummary> ModelBenchmark::summarize() const {
    struct Acc {
        int    turns        = 0;
        double sum_tps      = 0.0;
        double sum_lat      = 0.0;
        double peak_ram     = 0.0;
        double peak_vram    = 0.0;
        int    total_tokens = 0;
    };
    std::map<std::string, Acc> by_model;
    for (const auto & s : samples_) {
        auto & a = by_model[s.model_name];
        a.turns += 1;
        a.sum_tps += s.tokens_per_sec;
        a.sum_lat += s.latency_ms;
        a.peak_ram  = std::max(a.peak_ram, s.ram_mb);
        a.peak_vram = std::max(a.peak_vram, s.vram_mb);
        a.total_tokens += s.n_generated;
    }

    std::vector<ModelBenchmarkSummary> result;
    for (const auto & kv : by_model) {
        ModelBenchmarkSummary m;
        m.model_name     = kv.first;
        m.turns          = kv.second.turns;
        m.avg_tps        = (m.turns > 0) ? (kv.second.sum_tps / m.turns) : 0.0;
        m.avg_latency_ms = (m.turns > 0) ? (kv.second.sum_lat / m.turns) : 0.0;
        m.peak_ram_mb    = kv.second.peak_ram;
        m.peak_vram_mb   = kv.second.peak_vram;
        m.total_tokens   = kv.second.total_tokens;
        result.push_back(std::move(m));
    }
    return result;
}

bool ModelBenchmark::export_reports(const std::string & out_dir, std::string & out_md_path, std::string & error) const {
    error.clear();
    if (samples_.empty()) {
        error = "Chưa có lượt chat nào để xuất báo cáo so sánh.";
        return false;
    }

    std::error_code ec;
    fs::create_directories(fs::u8path(out_dir), ec);

    const auto summaries = summarize();
    out_md_path          = out_dir + "\\so_sanh_model.md";
    const std::string csv_path = out_dir + "\\so_sanh_model.csv";

    // 1. Xuất bảng Markdown (dán trực tiếp vào báo cáo Word / GitHub)
    std::ofstream md(fs::u8path(out_md_path), std::ios::binary | std::ios::trunc);
    if (!md) {
        error = "Không tạo được file báo cáo: " + out_md_path;
        return false;
    }
    md << "# Báo cáo so sánh hiệu năng các model GGUF\n\n";
    md << "| Model | Số lượt | Tốc độ TB (tok/s) | Độ trễ TTFT TB (ms) | RAM đỉnh (MB) | VRAM đỉnh (MB) | Tổng token sinh |\n";
    md << "| :--- | :---: | :---: | :---: | :---: | :---: | :---: |\n";
    md << std::fixed << std::setprecision(1);
    for (const auto & m : summaries) {
        md << "| " << m.model_name
           << " | " << m.turns
           << " | " << m.avg_tps
           << " | " << m.avg_latency_ms
           << " | " << m.peak_ram_mb
           << " | " << m.peak_vram_mb
           << " | " << m.total_tokens << " |\n";
    }

    // 2. Xuất file CSV (mở bằng Excel vẽ biểu đồ)
    std::ofstream csv(fs::u8path(csv_path), std::ios::binary | std::ios::trunc);
    if (csv) {
        csv << "model,turns,avg_tokens_per_sec,avg_latency_ms,peak_ram_mb,peak_vram_mb,total_tokens\n";
        csv << std::fixed << std::setprecision(2);
        for (const auto & m : summaries) {
            csv << "\"" << m.model_name << "\","
                << m.turns << ","
                << m.avg_tps << ","
                << m.avg_latency_ms << ","
                << m.peak_ram_mb << ","
                << m.peak_vram_mb << ","
                << m.total_tokens << "\n";
        }
    }

    return true;
}
