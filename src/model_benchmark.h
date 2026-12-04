// model_benchmark.h - Phần của Fún Tường: Lưu số liệu nhiều model và xuất bảng so sánh (CSV & Markdown)
#pragma once

#include <string>
#include <vector>

struct BenchmarkSample {
    std::string model_name;
    double      tokens_per_sec = 0.0;
    double      latency_ms     = 0.0;
    double      ram_mb         = 0.0;
    double      vram_mb        = 0.0;
    int         n_generated    = 0;
    int         n_ctx          = 0;
};

struct ModelBenchmarkSummary {
    std::string model_name;
    int         turns          = 0;
    double      avg_tps        = 0.0;
    double      avg_latency_ms = 0.0;
    double      peak_ram_mb    = 0.0;
    double      peak_vram_mb   = 0.0;
    int         total_tokens   = 0;
};

class ModelBenchmark {
public:
    void add_sample(const BenchmarkSample & s);
    void clear();

    size_t sample_count() const { return samples_.size(); }
    std::vector<ModelBenchmarkSummary> summarize() const;

    // Xuất bảng so sánh các model ra file Markdown (.md) và CSV (.csv) trong `out_dir`.
    bool export_reports(const std::string & out_dir, std::string & out_md_path, std::string & error) const;

private:
    std::vector<BenchmarkSample> samples_;
};
