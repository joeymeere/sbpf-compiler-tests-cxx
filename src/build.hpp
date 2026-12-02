#ifndef SBPF_TESTS_BUILD_HPP
#define SBPF_TESTS_BUILD_HPP

#include "config.hpp"

struct Toolchain {
    fs::path bin;
    fs::path cc;
    fs::path cxx;
    fs::path linker;
    fs::path partial_linker;
    bool uses_platform_cache = false;
    std::string compiler_version;
    std::string linker_version;
};

class ToolchainResolver {
public:
    explicit ToolchainResolver(const fs::path &root);
    Toolchain resolve(const Profile &profile, const fs::path &log_directory) const;

private:
    Toolchain platform_tools(const Profile &profile) const;
    Toolchain external_tools(const Profile &profile) const;

    fs::path root_;
    fs::path platform_cache_;
};

class ProgramBuilder {
public:
    explicit ProgramBuilder(const fs::path &sdk);

    fs::path build(const fs::path &directory, const Toolchain &tools,
                   const Profile &profile) const;

private:
    std::string compile(const fs::path &directory, const fs::path &source,
                        const CmdRunner &commands, const Toolchain &tools,
                        const Profile &profile) const;
    void link(Strings objects, const CmdRunner &commands, const Toolchain &tools,
              const Profile &profile) const;

    fs::path sdk_;
};

#endif
