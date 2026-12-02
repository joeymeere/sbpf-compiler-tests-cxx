#include "config.hpp"

#include <algorithm>
#include <fstream>
#include <iterator>
#include <sstream>
#include <stdexcept>
#include <string_view>

namespace {
    const std::map<std::string, Pipeline> pipelines{
        {"profile", Pipeline::PlatformTools}, {"bitcode-profile", Pipeline::Bitcode},
        {"gcc-profile", Pipeline::Gcc},
    };

    const std::map<std::string, Strings Profile::*> flag_fields{
        {"compile", &Profile::compile}, {"cxx", &Profile::cxx},
        {"assemble", &Profile::assemble}, {"link", &Profile::link},
    };

    void append_flags(Strings &destination, std::istream &fields) 
    {
        destination.insert(destination.end(), std::istream_iterator<std::string>(fields),
                        std::istream_iterator<std::string>());
    }

    struct MatrixParser {
        Matrix matrix;
        Profile *current_profile = nullptr;
        std::string current_program;

        bool read_line(std::istream &fields) 
        {
            std::string kind;
            if (!(fields >> kind)) return true;
            if (!current_program.empty() && kind == "for") return read_rule(fields);

            const auto flag = flag_fields.find(kind);
            if (current_profile && flag != flag_fields.end()) {
                append_flags(current_profile->*flag->second, fields);
                return true;
            }

            std::string name;
            if (!(fields >> name) || !valid_name(name)) return false;
            if (kind == "program") return read_program(name, fields);

            const auto pipeline = pipelines.find(kind);

            return pipeline != pipelines.end() && read_profile(name, pipeline->second, fields);
        }

        bool read_profile(const std::string &name, Pipeline pipeline, std::istream &fields) 
        {
            Profile profile{};
            profile.pipeline = pipeline;
            std::string link_input, policy, extra;

            if (!(fields >> profile.toolchain >> link_input)) return false;
            if (fields >> policy && (policy != "opt-in" || fields >> extra)) return false;

            if (pipeline == Pipeline::PlatformTools) profile.script = fs::absolute(link_input);
            else profile.sbpf_linker = link_input;
            const auto [entry, inserted] = matrix.config.emplace(name, std::move(profile));
            if (!inserted) return false;

            matrix.profiles.push_back(name);
            if (policy.empty()) matrix.default_profiles.push_back(name);

            current_profile = &entry->second;
            current_program.clear();

            return true;
        }

        bool read_program(const std::string &name, std::istream &fields) 
        {
            std::string extra;
            const auto &programs = matrix.programs;
            if (fields >> extra || std::find(programs.begin(), programs.end(), name) != programs.end())
                return false;

            matrix.programs.push_back(name);
            current_profile = nullptr;
            current_program = name;

            return true;
        }

        bool read_rule(std::istream &fields) 
        {
            std::string name, action;
            if (!(fields >> name >> action)) return false;

            const auto pipeline = pipelines.find(name);
            if (pipeline == pipelines.end()) return false;

            auto &rule = matrix.rules[{current_program, pipeline->second}];
            if (action == "skip")
                return rule.skip.empty() && std::getline(fields >> std::ws, rule.skip) && !rule.skip.empty();

            if (action != "compile" && action != "link") return false;

            auto &flags = action == "compile" ? rule.compile : rule.link;
            const auto size = flags.size();
            append_flags(flags, fields);

            return flags.size() != size;
        }
    };

    Strings select(const std::string &option, const Strings &available, const char *kind) 
    {
        Strings selected;
        size_t start = 0;
        size_t comma;

        do {
            comma = option.find(',', start);
            const auto name = option.substr(start, comma - start);
            if (std::find(available.begin(), available.end(), name) == available.end())
                throw std::runtime_error("Unknown " + std::string(kind) + " '" + name + "'");
            if (std::find(selected.begin(), selected.end(), name) == selected.end())
                selected.push_back(name);
            start = comma + 1;
        } while (comma != std::string::npos);

        return selected;
    }

    void apply_flags(Strings &flags, const Strings &extra) 
    {
        for (const std::string_view prefix : {"-mcpu=", "--cpu="}) 
        {
            const auto matches_cpu = [prefix](const std::string &flag) {
                return flag.compare(0, prefix.size(), prefix) == 0;
            };

            if (std::any_of(extra.begin(), extra.end(), matches_cpu))
                flags.erase(std::remove_if(flags.begin(), flags.end(), matches_cpu), flags.end());
        }

        flags.insert(flags.end(), extra.begin(), extra.end());
    }
} // namespace

Matrix MatrixReader::read(const fs::path &path) const 
{
    std::ifstream file(path);
    if (!file) throw std::runtime_error("Run from the repository root (matrix.conf is missing)");

    MatrixParser parser;
    std::string line;
    for (size_t number = 1; std::getline(file, line); ++number) 
    {
        std::istringstream fields(line.substr(0, line.find('#')));
        if (!parser.read_line(fields))
            throw std::runtime_error("Invalid or duplicate entry on matrix.conf line " + std::to_string(number));
    }

    if (parser.matrix.profiles.empty() || parser.matrix.programs.empty())
        throw std::runtime_error("matrix.conf needs at least one profile and program");

    return std::move(parser.matrix);
}

const ProgramRule *Matrix::rule_for(const std::string &program, Pipeline pipeline) const 
{
    const auto rule = rules.find({program, pipeline});
    return rule == rules.end() ? nullptr : &rule->second;
}

Profile Profile::with_overrides(const ProgramRule *rule) const 
{
    Profile effective = *this;
    if (rule) 
    {
        apply_flags(effective.compile, rule->compile);
        apply_flags(effective.link, rule->link);
    }
    return effective;
}

RunOptions RunOptions::parse(int argc, char **argv, const Matrix &matrix) 
{
    RunOptions options;
    options.profiles = matrix.default_profiles;
    options.programs = matrix.programs;
    
    for (int i = 1; i < argc; ++i) 
    {
        const std::string option = argv[i];
        if (option == "--help" || option == "-h") 
        {
            options.help = true;
            return options;
        }

        const auto split = option.find('=');
        const auto name = option.substr(0, split);
        if (split == std::string::npos) throw std::runtime_error("Unknown option " + name);
        const auto value = option.substr(split + 1);

        if (name == "--mode") options.mode = value;
        else if (name == "--profiles") options.profiles = select(value, matrix.profiles, "profile");
        else if (name == "--programs") options.programs = select(value, matrix.programs, "program");
        else throw std::runtime_error("Unknown option " + name);
    }

    if (!options.measures() && !options.builds_only() && options.mode != "test")
        throw std::runtime_error("Unknown mode '" + options.mode + "'");

    if (options.profiles.empty())
        throw std::runtime_error("No default profiles. Use --profiles to select profiles.");

    return options;
}
