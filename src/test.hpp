#ifndef SBPF_TESTS_TEST_HPP
#define SBPF_TESTS_TEST_HPP

#include "utils.hpp"

#include <map>

class TestRunner {
public:
    TestRunner(const fs::path &root, const fs::path &sdk);

    const fs::path &mollusk_directory() const { return mollusk_; }
    void run(const fs::path &directory, const fs::path &elf, bool benchmarks_only) const;

private:
    bool run_case(const fs::path &source, const std::string &elf,
                  const CmdRunner &commands, bool benchmarks_only) const;

    fs::path sdk_;
    std::string compiler_;
    fs::path mollusk_;
};

using Measurements = std::map<std::string, long long>;

class BenchmarkLogReader {
public:
    Measurements read(const fs::path &log) const;
};

#endif
