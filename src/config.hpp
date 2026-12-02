#ifndef SBPF_TESTS_CONFIG_HPP
#define SBPF_TESTS_CONFIG_HPP

#include "utils.hpp"

#include <map>

enum class Pipeline { PlatformTools, Bitcode, Gcc };

struct ProgramRule {
    Strings compile;
    Strings link;
    std::string skip;
};

struct Profile {
    Pipeline pipeline;
    std::string toolchain;
    fs::path script;
    fs::path sbpf_linker;
    Strings compile;
    Strings cxx;
    Strings assemble;
    Strings link;

    Profile with_overrides(const ProgramRule *rule) const;
};

struct Matrix {
    Strings profiles;
    Strings default_profiles;
    Strings programs;
    std::map<std::string, Profile> config;
    std::map<std::pair<std::string, Pipeline>, ProgramRule> rules;

    const ProgramRule *rule_for(const std::string &program, Pipeline pipeline) const;
};

class MatrixReader {
public:
    Matrix read(const fs::path &path) const;
};

struct RunOptions {
    std::string mode = "all";
    Strings profiles;
    Strings programs;
    bool help = false;

    static RunOptions parse(int argc, char **argv, const Matrix &matrix);
    bool builds_only() const { return mode == "build"; }
    bool benchmarks_only() const { return mode == "bench"; }
    bool measures() const { return mode == "all" || benchmarks_only(); }
};

#endif
