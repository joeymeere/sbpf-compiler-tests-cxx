#ifndef SBPF_TESTS_UTILS_HPP
#define SBPF_TESTS_UTILS_HPP

#include <filesystem>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using Strings = std::vector<std::string>;

std::string env(const char *key, const std::string &fallback = {});

bool valid_name(const std::string &name);

fs::path create_run_directory(const fs::path &root);

class CmdRunner {
public:
    CmdRunner(const fs::path &directory, const fs::path &log);

    int run(const Strings &command, const char *test_program = nullptr) const;
    void check(const Strings &command, const std::string &step) const;
    std::string version(const fs::path &tool, bool full = false) const;

private:
    int execute(const Strings &command, bool append, const char *test_program) const;

    fs::path directory_;
    fs::path log_;
};

#endif
