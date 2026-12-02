#include "suite.hpp"

#include <stdexcept>

Suite::Suite(const fs::path &root, const Matrix &matrix, const RunOptions &options,
             const ReportWriter &writer)
    : root_(root), matrix_(matrix), options_(options), writer_(writer),
      shared_header_(root / "programs/common.h"), toolchains_(root),
      builder_(root / "thirdparty/caravel/include") {
    const auto sdk = root_ / "thirdparty/caravel/include";
    if (!fs::is_regular_file(sdk / "caravel.h"))
        throw std::runtime_error("Caravel headers are missing. Run git submodule update --init.");
    if (!fs::is_regular_file(shared_header_)) shared_header_.clear();
    if (!options_.builds_only()) tester_.emplace(root_, sdk);
}

int Suite::run() const 
{
    const auto directory = create_run_directory(root_);
    writer_.start(directory);

    RunReport report;
    report.mode = options_.mode;
    if (tester_) report.mollusk_directory = tester_->mollusk_directory();
    if (options_.measures()) report.baseline = options_.profiles.front();

    for (const auto &profile : options_.profiles) run_profile(directory, profile, report);

    writer_.write(directory, report);

    return report.failures.empty() ? 0 : 1;
}

void Suite::run_profile(const fs::path &directory, const std::string &name, RunReport &report) const 
{
    const auto &profile = matrix_.config.at(name);
    Strings programs;

    for (const auto &program : options_.programs) 
    {
        const auto *rule = matrix_.rule_for(program, profile.pipeline);
        if (rule && !rule->skip.empty()) 
        {
            report.skips.push_back({name, program, rule->skip});
            writer_.skip(report.skips.back());
        } else 
        {
            programs.push_back(program);
        }
    }
    if (programs.empty()) return;

    const auto profile_directory = directory / name;
    fs::create_directory(profile_directory);
    try 
    {
        report.profiles.push_back({name, profile, toolchains_.resolve(profile, profile_directory)});
    } catch (const std::exception &error) 
    {
        report.failures.push_back({name, {}, error.what()});
        writer_.failure(report.failures.back());
        return;
    }

    const auto &result = report.profiles.back();
    for (const auto &program : programs) run_program(profile_directory, result, program, report);
}

void Suite::run_program(const fs::path &directory, const ProfileResult &profile,
                        const std::string &program, RunReport &report) const 
{
    try 
    {
        const auto source = root_ / "programs" / program;
        const auto fixture = directory / program;
        fs::create_directory(fixture);
        fs::copy(source / "src", fixture / "src", fs::copy_options::recursive);
        
        if (!shared_header_.empty()) fs::copy_file(shared_header_, fixture / "src/common.h");

        const auto *rule = matrix_.rule_for(program, profile.profile.pipeline);
        const auto effective = profile.profile.with_overrides(rule);
        const auto elf = builder_.build(fixture, profile.tools, effective);

        report.builds.push_back({profile.name, program, fs::file_size(elf),
                                 rule ? std::optional<ProgramRule>(*rule) : std::nullopt});
        
        if (tester_) 
        {
            fs::copy(source / "tests", fixture / "tests", fs::copy_options::recursive);
            tester_->run(fixture, elf, options_.benchmarks_only());
        }

        if (options_.measures())
            report.record_measurements(profile.name, program, BenchmarkLogReader{}.read(fixture / "test.log"));

        writer_.success(profile.name, program, options_.builds_only());
    } catch (const std::exception &error) 
    {
        report.failures.push_back({profile.name, program, error.what()});
        writer_.failure(report.failures.back());
    }
}
