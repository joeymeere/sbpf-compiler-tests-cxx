#include "build.hpp"

#include <algorithm>
#include <stdexcept>

namespace {
    bool is_cpp(const fs::path &extension) {
        return extension == ".cc" || extension == ".cpp" || extension == ".cxx";
    }

    bool is_asm(const fs::path &extension) {
        return extension == ".s" || extension == ".S";
    }

    std::vector<fs::path> program_sources(const fs::path &directory) 
    {
        std::vector<fs::path> sources;

        for (const auto &file : fs::recursive_directory_iterator(directory / "src")) 
        {
            if (!file.is_regular_file()) continue;
            const auto extension = file.path().extension();
            if (extension == ".c" || is_cpp(extension) || is_asm(extension))
                sources.push_back(file.path().lexically_relative(directory));
        }

        if (sources.empty()) throw std::runtime_error("No sources under src/");
        std::sort(sources.begin(), sources.end());
        
        return sources;
    }
} // namespace

ProgramBuilder::ProgramBuilder(const fs::path &sdk) : sdk_(sdk) {}

fs::path ProgramBuilder::build(const fs::path &directory, const Toolchain &tools,
                               const Profile &profile) const 
{
    const auto log = directory / "build.log";
    const CmdRunner commands(directory, log);

    Strings objects;
    for (const auto &source : program_sources(directory)) 
    {
        objects.push_back(compile(directory, source, commands, tools, profile));
    }

    link(std::move(objects), commands, tools, profile);

    const auto elf = directory / "build/program.so";

    if (!fs::is_regular_file(elf))
        throw std::runtime_error("Linker did not produce build/program.so (see " + log.string() + ")");

    return elf;
}

std::string ProgramBuilder::compile(const fs::path &directory, const fs::path &source,
                                    const CmdRunner &commands, const Toolchain &tools,
                                    const Profile &profile) const 
{
    const auto extension = source.extension();
    const bool cpp = is_cpp(extension);
    const bool asmb = is_asm(extension);
    const bool bc = profile.pipeline == Pipeline::Bitcode;

    if (bc && asmb)
        throw std::runtime_error(source.string() + " is assembly. sbpf-linker needs LLVM bitcode inputs.");

    const auto object = fs::path("build/obj") /
                        (source.lexically_relative("src").string() + (bc ? ".bc" : ".o"));

    fs::create_directories(directory / object.parent_path());

    Strings command{(cpp ? tools.cxx : tools.cc).string()};
    const auto &flags = asmb ? profile.assemble : profile.compile;
    command.insert(command.end(), flags.begin(), flags.end());

    if (cpp) command.insert(command.end(), profile.cxx.begin(), profile.cxx.end());
    if (bc) command.push_back("-emit-llvm");

    command.insert(command.end(), {"-I", sdk_.string(), "-I", "src",
                                  "-c", source.string(), "-o", object.string()});
    commands.check(command, "Compiling " + source.string());

    return object.string();
}

void ProgramBuilder::link(Strings objects, const CmdRunner &commands, const Toolchain &tools,
                          const Profile &profile) const 
{
    Strings command{tools.linker.string()};
    command.insert(command.end(), profile.link.begin(), profile.link.end());
    switch (profile.pipeline) 
    {
        case Pipeline::Gcc:
            if (objects.size() > 1) 
            {
                const std::string merged = "build/program.o";
                Strings partial{tools.partial_linker.string(), "-r", "-o", merged};
                partial.insert(partial.end(), objects.begin(), objects.end());
                commands.check(partial, "Merging native BPF objects");
                objects = {merged};
            }
            
            command.insert(command.end(), {"--relink-object", "-o", "build/program.so"});
            break;
        case Pipeline::Bitcode:
            command.insert(command.end(), {"-o", "build/program.o"});
            break;
        case Pipeline::PlatformTools:
            command.insert(command.end(), {"-T", profile.script.string(), "-o", "build/program.so"});
            break;
    }
    command.insert(command.end(), objects.begin(), objects.end());
    commands.check(command, "Linking");
}
