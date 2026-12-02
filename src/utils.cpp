#include "utils.hpp"

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <stdexcept>
#include <system_error>

#include <fcntl.h>
#include <sys/wait.h>
#include <unistd.h>

std::string env(const char *key, const std::string &fallback) 
{
    const char *value = std::getenv(key);
    return value && *value ? value : fallback;
}

/* todo @joey whyyyyyyyyyy */
bool valid_name(const std::string &name) 
{
    return !name.empty() &&
           name.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789-_.") == std::string::npos &&
           name != "." && name != "..";
}

fs::path create_run_directory(const fs::path &root) 
{
    const auto parent = root / "results";
    fs::create_directories(parent);
    auto path = (parent / "run-XXXXXX").string();
    if (!mkdtemp(path.data())) throw std::system_error(errno, std::generic_category(), parent.string());
    return path;
}

CmdRunner::CmdRunner(const fs::path &directory, const fs::path &log)
    : directory_(directory), log_(log) {}

int CmdRunner::run(const Strings &command, const char *test_program) const 
{
    return execute(command, true, test_program);
}

void CmdRunner::check(const Strings &command, const std::string &step) const 
{
    const auto status = run(command);
    if (status != 0)
        throw std::runtime_error(step + " failed (exit " + std::to_string(status) +
                                 ", see " + log_.string() + ")");
}

std::string CmdRunner::version(const fs::path &tool, bool full) const 
{
    if (execute({tool.string(), "--version"}, false, nullptr) != 0)
        throw std::runtime_error("Cannot run " + tool.string() + " (see " + log_.string() + ")");

    std::ifstream file(log_);
    std::string line;
    std::getline(file, line);

    if (full) 
    {
        std::string detail;
        while (std::getline(file, detail)) line += "\n" + detail;
    }

    return line;
}

int CmdRunner::execute(const Strings &command, bool append, const char *test_program) const 
{
    if (append) 
    {
        std::ofstream trace(log_, std::ios::app);
        trace << '$';
        for (const auto &arg : command) trace << ' ' << std::quoted(arg);
        trace << '\n';
        trace.close();
        if (!trace) throw std::runtime_error("Cannot write " + log_.string());
    }

    std::vector<char *> argv;
    for (const auto &arg : command) argv.push_back(const_cast<char *>(arg.c_str()));
    argv.push_back(nullptr);

    const int fd = open(log_.c_str(), O_WRONLY | O_CREAT | (append ? O_APPEND : O_TRUNC), 0666);
    if (fd == -1) throw std::system_error(errno, std::generic_category(), log_.string());

    const pid_t child = fork();
    if (child == 0) 
    {
        if (dup2(fd, STDOUT_FILENO) == -1 || dup2(fd, STDERR_FILENO) == -1) _exit(127);
        if (fd > STDERR_FILENO) close(fd);
        if (chdir(directory_.c_str()) != 0) 
        {
            perror("chdir");
            _exit(127);
        }
        if (test_program && setenv("CARAVEL_TEST_PROGRAM", test_program, 1) != 0) _exit(127);

        execvp(argv[0], argv.data());
        perror(argv[0]);

        _exit(127);
    }

    const int fork_error = errno;
    close(fd);

    if (child == -1) throw std::system_error(fork_error, std::generic_category(), "fork");

    int status;
    while (waitpid(child, &status, 0) == -1) 
    {
        if (errno != EINTR) throw std::system_error(errno, std::generic_category(), "waitpid");
    }

    return WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
}
