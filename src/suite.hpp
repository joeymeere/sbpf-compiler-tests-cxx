#ifndef SBPF_TESTS_SUITE_HPP
#define SBPF_TESTS_SUITE_HPP

#include "report.hpp"

class Suite {
public:
    Suite(const fs::path &root, const Matrix &matrix, const RunOptions &options,
          const ReportWriter &writer);
    int run() const;

private:
    void run_profile(const fs::path &directory, const std::string &name, RunReport &report) const;
    void run_program(const fs::path &directory, const ProfileResult &profile,
                     const std::string &program, RunReport &report) const;

    fs::path root_;
    const Matrix &matrix_;
    const RunOptions &options_;
    const ReportWriter &writer_;
    fs::path shared_header_;
    ToolchainResolver toolchains_;
    ProgramBuilder builder_;
    std::optional<TestRunner> tester_;
};

#endif
