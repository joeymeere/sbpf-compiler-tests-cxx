/* this file deserves its own circle of hell*/
#include "report.hpp"

#include <nlohmann/json.hpp>

#include <fstream>
#include <stdexcept>

namespace {
    using Json = nlohmann::ordered_json;

    Json nullable_string(const std::string &value) 
    {
        return value.empty() ? Json(nullptr) : Json(value);
    }
} // namespace

void to_json(Json &json, const ProfileResult &result) 
{
    const auto &profile = result.profile;
    const auto &tools = result.tools;
    const bool platform = profile.pipeline == Pipeline::PlatformTools;
    const bool gcc = profile.pipeline == Pipeline::Gcc;

    json = {
        {"name", result.name},
        {"platformTools", tools.uses_platform_cache ? Json(profile.toolchain) : Json(nullptr)},
        {"toolchainBin", tools.bin.empty() ? "PATH" : tools.bin.string()},
        {gcc ? "gcc" : "clang", tools.compiler_version},
        {"linkerBinary", tools.linker.string()},
        {platform ? "lld" : "sbpfLinker", tools.linker_version},
        {"linkerScript", nullable_string(profile.script.string())}
    };

    if (gcc) json["partialLinkerBinary"] = tools.partial_linker.string();

    json["compileFlags"] = profile.compile;
    json["cxxFlags"] = profile.cxx;
    json["assemblerFlags"] = profile.assemble;
    json["linkFlags"] = profile.link;
}

void to_json(Json &json, const BuildResult &result) 
{
    json = {
        {"profile", result.profile},
        {"program", result.program},
        {"elfBytes", result.elf_bytes}
    };

    if (result.overrides) {
        json["extraCompileFlags"] = result.overrides->compile;
        json["extraLinkFlags"] = result.overrides->link;
    }
}

void to_json(Json &json, const BenchmarkResult &result) 
{
    json = {
        {"profile", result.profile},
        {"program", result.program},
        {"case", result.name},
        {"computeUnits", result.units},
        {"delta", result.delta ? Json(*result.delta) : Json(nullptr)}
    };
}

void to_json(Json &json, const Skip &result) 
{
    json = {{"profile", result.profile}, {"program", result.program}, {"reason", result.reason}};
}

void to_json(Json &json, const Failure &result) 
{
    json = {{"profile", result.profile}, {"program", nullable_string(result.program)},
            {"message", result.message}};
}

void RunReport::record_measurements(const std::string &profile, const std::string &program,
                                    const Measurements &measurements) 
{
    for (const auto &[name, units] : measurements) 
    {
        const auto key = std::make_pair(program, name);
        if (profile == baseline) baselines_.emplace(key, units);

        const auto base = baselines_.find(key);
        std::optional<long long> delta;

        if (base != baselines_.end()) delta = units - base->second;

        benchmarks.push_back({profile, program, name, units, delta});
    }
}

ReportWriter::ReportWriter(std::ostream &output, std::ostream &errors)
    : output_(output), errors_(errors) {}

void ReportWriter::help(const Matrix &matrix) const 
{
    output_ << "Usage: build/sbpf-compiler-tests-cxx [--mode=all|build|test|bench]"
               " [--profiles=list] [--programs=list]\n";
    output_ << "Profiles:";
    for (const auto &profile : matrix.profiles) output_ << ' ' << profile;
    output_ << "\nDefault profiles:";
    for (const auto &profile : matrix.default_profiles) output_ << ' ' << profile;
    output_ << '\n';
}

void ReportWriter::start(const fs::path &directory) const 
{
    output_ << "Artifacts in " << directory.string() << std::endl;
}

void ReportWriter::success(const std::string &profile, const std::string &program, bool build_only) const 
{
    output_ << profile << '/' << program << (build_only ? " built" : " passed") << '\n';
}

void ReportWriter::skip(const Skip &result) const 
{
    output_ << "SKIP " << result.profile << '/' << result.program << ": " << result.reason << '\n';
}

void ReportWriter::failure(const Failure &result) const 
{
    errors_ << "FAIL " << result.profile;
    if (!result.program.empty()) errors_ << '/' << result.program;
    errors_ << ": " << result.message << '\n';
}

void ReportWriter::write_benchmarks(const RunReport &report) const 
{
    if (report.benchmarks.empty()) return;

    output_ << "\nProfile\tProgram\tBenchmark\tCU\tDelta vs " << report.baseline << '\n';
    for (const auto &result : report.benchmarks) {
        output_ << result.profile << '\t' << result.program << '\t' << result.name << '\t'
                << result.units << '\t' << (result.delta ? std::to_string(*result.delta) : "-") << '\n';
    }
}

void ReportWriter::write(const fs::path &directory, const RunReport &report) const 
{
    write_benchmarks(report);

    const Json document = {
        {"mode", report.mode},
        {"molluskDirectory", nullable_string(report.mollusk_directory.string())},
        {"baseline", nullable_string(report.baseline)},
        {"profiles", report.profiles},
        {"builds", report.builds},
        {"benchmarks", report.benchmarks},
        {"skips", report.skips},
        {"failures", report.failures}
    };

    const auto path = directory / "report.json";
    std::ofstream file(path);
    // Subprocess diagnostics and filesystem paths can contain non-UTF-8 bytes.
    file << document.dump(2, ' ', false, Json::error_handler_t::replace) << '\n';
    file.close();
    
    if (!file) throw std::runtime_error("Could not write " + path.string());
}
