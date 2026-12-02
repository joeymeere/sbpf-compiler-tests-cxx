#include "test.hpp"

#include <algorithm>
#include <charconv>
#include <fstream>
#include <stdexcept>
#include <string_view>

namespace {

#if defined(__APPLE__)
const Strings host_libraries{"-liconv", "-lm"};
#else
const Strings host_libraries{"-lgcc_s", "-lutil", "-lrt", "-lpthread", "-lm", "-ldl"};
#endif

    std::vector<fs::path> test_sources(const fs::path &directory) 
    {
        std::vector<fs::path> tests;
        for (const auto &file : fs::directory_iterator(directory / "tests")) 
        {
            if (file.is_regular_file() && file.path().extension() == ".c")
                tests.push_back(fs::path("tests") / file.path().filename());
        }

        if (tests.empty()) throw std::runtime_error("No C tests under tests/");
        std::sort(tests.begin(), tests.end());

        return tests;
    }

} // namespace

TestRunner::TestRunner(const fs::path &root, const fs::path &sdk)
    : sdk_(sdk), compiler_(env("CC", "cc")),
      mollusk_(fs::absolute(env("MOLLUSK_DIR", (root / "build/deps/mollusk").string()))) {
    if (compiler_.find('/') != std::string::npos) compiler_ = fs::absolute(compiler_).string();
    if (!fs::is_regular_file(mollusk_ / "include/mollusk.h") ||
        !fs::is_regular_file(mollusk_ / "lib/libmollusk.a")) {
        throw std::runtime_error("Mollusk is missing from " + mollusk_.string() +
                                 ". Run make mollusk or set MOLLUSK_DIR.");
    }
}

void TestRunner::run(const fs::path &directory, const fs::path &elf, bool benchmarks_only) const 
{
    const auto tests = test_sources(directory);
    const auto log = directory / "test.log";
    const CmdRunner commands(directory, log);
    const auto test_program = elf.string();
    fs::create_directories(directory / "build/tests");

    bool failed = false;

    for (const auto &source : tests) 
    {
        if (!run_case(source, test_program, commands, benchmarks_only)) failed = true;
    }

    if (failed) throw std::runtime_error("Native Mollusk tests failed (see " + log.string() + ")");
}

bool TestRunner::run_case(const fs::path &source, const std::string &elf,
                          const CmdRunner &commands, bool benchmarks_only) const 
{
    const auto executable = fs::path("build/tests") / source.stem();
    Strings compile{compiler_, "-std=c11", "-O1", "-g", "-Wall", "-Wextra", "-Wno-unused-function",
                    "-DCARAVEL_TEST_MOLLUSK", "-I", sdk_.string(), "-I",
                    (mollusk_ / "include").string(), "-iquote", "src", source.string(),
                    (mollusk_ / "lib/libmollusk.a").string()};
    
    compile.insert(compile.end(), host_libraries.begin(), host_libraries.end());
    compile.insert(compile.end(), {"-o", executable.string()});
    if (commands.run(compile) != 0) return false;

    Strings command{executable.string()};
    if (benchmarks_only) command.emplace_back("bench_");

    return commands.run(command, elf.c_str()) == 0;
}

Measurements BenchmarkLogReader::read(const fs::path &log) const 
{
    constexpr std::string_view prefix = "      bench/";
    constexpr std::string_view suffix = " CU";
    Measurements measurements;
    std::ifstream file(log);
    std::string line;

    while (std::getline(file, line)) 
    {
        if (line.compare(0, prefix.size(), prefix) != 0) continue;
        const size_t separator = line.find(": ", prefix.size());

        if (separator == std::string::npos ||
            separator + 2 >= line.size() - suffix.size() ||
            line.compare(line.size() - suffix.size(), suffix.size(), suffix) != 0)
            throw std::runtime_error("Invalid benchmark line in " + log.string());

        const auto name = line.substr(prefix.size(), separator - prefix.size());
        const char *first = line.data() + separator + 2;
        const char *last = line.data() + line.size() - suffix.size();

        long long units;
        const auto parsed = std::from_chars(first, last, units);

        if (!valid_name(name) || parsed.ec != std::errc{} || parsed.ptr != last || units < 0)
            throw std::runtime_error("Invalid benchmark line in " + log.string() + ": " + line);

        if (!measurements.emplace(name, units).second)
            throw std::runtime_error("Duplicate benchmark '" + name + "' in " + log.string());
    }
    
    return measurements;
}
