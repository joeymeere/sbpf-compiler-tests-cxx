#ifndef SBPF_TESTS_REPORT_HPP
#define SBPF_TESTS_REPORT_HPP

#include "build.hpp"
#include "test.hpp"

#include <iosfwd>
#include <optional>

struct ProfileResult {
    std::string name;
    Profile profile;
    Toolchain tools;
};

struct BuildResult {
    std::string profile;
    std::string program;
    std::uintmax_t elf_bytes;
    std::optional<ProgramRule> overrides;
};

struct BenchmarkResult {
    std::string profile;
    std::string program;
    std::string name;
    long long units;
    std::optional<long long> delta;
};

struct Skip {
    std::string profile;
    std::string program;
    std::string reason;
};

struct Failure {
    std::string profile;
    std::string program;
    std::string message;
};

struct RunReport {
    std::string mode;
    fs::path mollusk_directory;
    std::string baseline;
    std::vector<ProfileResult> profiles;
    std::vector<BuildResult> builds;
    std::vector<BenchmarkResult> benchmarks;
    std::vector<Skip> skips;
    std::vector<Failure> failures;

    void record_measurements(const std::string &profile, const std::string &program,
                             const Measurements &measurements);

private:
    std::map<std::pair<std::string, std::string>, long long> baselines_;
};

class ReportWriter {
public:
    ReportWriter(std::ostream &output, std::ostream &errors);
    void help(const Matrix &matrix) const;
    void start(const fs::path &directory) const;
    void success(const std::string &profile, const std::string &program, bool build_only) const;
    void skip(const Skip &result) const;
    void failure(const Failure &result) const;
    void write(const fs::path &directory, const RunReport &report) const;

private:
    void write_benchmarks(const RunReport &report) const;

    std::ostream &output_;
    std::ostream &errors_;
};

#endif
