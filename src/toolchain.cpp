#include "build.hpp"

#include <stdexcept>

#include <unistd.h>

ToolchainResolver::ToolchainResolver(const fs::path &root)
    : root_(root),
      platform_cache_(fs::absolute(env("PLATFORM_TOOLS_CACHE", env("HOME") + "/.cache/solana"))) {}

Toolchain ToolchainResolver::resolve(const Profile &profile, const fs::path &log_directory) const 
{
    const bool platform = profile.pipeline == Pipeline::PlatformTools;
    const bool gcc = profile.pipeline == Pipeline::Gcc;
    auto tools = platform ? platform_tools(profile) : external_tools(profile);

    const auto compiler_log = log_directory / (gcc ? "gcc.log" : "clang.log");
    try 
    {
        tools.compiler_version = CmdRunner(root_, compiler_log).version(tools.cc);
    } catch (const std::runtime_error &error) 
    {
        if (!gcc) throw;

        throw std::runtime_error(std::string(error.what()) +
            ". Set GCC_BPF_BIN to the BPF cross-toolchain's bin directory or put " +
            tools.cc.filename().string() + " on PATH.");
    }

    const auto linker_log = log_directory / (platform ? "lld.log" : "sbpf-linker.log");
    tools.linker_version = CmdRunner(root_, linker_log).version(tools.linker, !platform);
    return tools;
}

Toolchain ToolchainResolver::platform_tools(const Profile &profile) const 
{
    Toolchain tools;
    tools.uses_platform_cache = profile.toolchain.find('/') == std::string::npos;
    tools.bin = tools.uses_platform_cache
        ? platform_cache_ / profile.toolchain / "platform-tools/llvm/bin"
        : fs::absolute(profile.toolchain);
    tools.cc = tools.bin / "clang";
    tools.cxx = tools.bin / "clang++";
    tools.linker = tools.bin / "ld.lld";

    if (!fs::is_regular_file(profile.script))
        throw std::runtime_error("Linker script is missing: " + profile.script.string());

    return tools;
}

Toolchain ToolchainResolver::external_tools(const Profile &profile) const 
{
    const bool gcc = profile.pipeline == Pipeline::Gcc;
    const auto compiler_dir = profile.toolchain == "PATH"
        ? env(gcc ? "GCC_BPF_BIN" : "LLVM_BIN")
        : profile.toolchain;

    Toolchain tools;
    if (!compiler_dir.empty()) tools.bin = fs::absolute(compiler_dir);
    tools.linker = profile.sbpf_linker;

    if (tools.linker == "sbpf-linker") 
    {
        tools.linker = gcc
            ? env("SBPF_NATIVE_LINKER", "build/deps/sbpf-linker-native/bin/sbpf-linker")
            : env("SBPF_LINKER", "build/deps/sbpf-linker/sbpf-linker");
        if (tools.linker.has_parent_path() && !fs::is_regular_file(tools.linker))
            throw std::runtime_error("sbpf-linker is missing at " + tools.linker.string() +
                (gcc ? ". Set SBPF_NATIVE_LINKER to a patched linker with --relink-object."
                     : ". Run make sbpf-linker or set SBPF_LINKER."));
    }
    if (tools.linker.has_parent_path()) tools.linker = fs::absolute(tools.linker);

    if (gcc) 
    {
        const auto prefix = env("GCC_BPF_PREFIX", "bpf-");
        const auto local = root_ / "build/deps/gcc-bpf/bin";
        if (tools.bin.empty() && access((local / (prefix + "gcc")).c_str(), X_OK) == 0)
            tools.bin = local;
        tools.cc = tools.bin / (prefix + "gcc");
        tools.cxx = tools.bin / (prefix + "g++");
        tools.partial_linker = tools.bin / (prefix + "ld");
    } else 
    {
        tools.cc = tools.bin / "clang";
        tools.cxx = tools.bin / "clang++";
    }
    
    return tools;
}
