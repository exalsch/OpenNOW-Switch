// Stand-in for wsl.exe, built by run_windows_host_script_test.ps1. WSL_STAND_IN
// selects the state of WSL. The exit codes and the streams are those of the real
// program: its own errors go to stdout as UTF-16 with exit code -1 and a command
// that the distribution does not have gives exit code 1.
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include <fcntl.h>
#include <io.h>

namespace
{

int WslError(const std::string& text)
{
    for (char c : text + "\r\n")
    {
        std::putchar(c);
        std::putchar('\0');
    }
    return -1;
}

int MissingCommand(const std::string& name)
{
    std::fprintf(stderr, "ERROR: execvpe(%s) failed: No such file or directory\n", name.c_str());
    return 1;
}

int QueryPackages(const std::string& state, const std::string& format, const std::vector<std::string>& names)
{
    const bool abbreviated = format.find("Status-Abbrev") != std::string::npos;
    int exit_code = 0;
    for (const std::string& name : names)
    {
        std::string status = abbreviated ? "ii " : "installed";
        if (name == "cmake" && state == "unknown-package")
        {
            std::fprintf(stderr, "dpkg-query: no packages found matching cmake\n");
            exit_code = 1;
            continue;
        }
        if (name == "cmake" && state == "removed-package")
            status = abbreviated ? "rc " : "config-files";
        if (name == "cmake" && state == "held-package" && abbreviated)
            status = "hi ";
        std::printf("%s %s\n", status.c_str(), name.c_str());
    }
    return exit_code;
}

} // namespace

int main(int argc, char** argv)
{
    _setmode(_fileno(stdout), _O_BINARY);
    const char* selected = std::getenv("WSL_STAND_IN");
    const std::string state = selected ? selected : "";
    std::vector<std::string> args(argv + 1, argv + argc);

    if (!args.empty() && args[0] == "--list")
    {
        if (state == "no-distribution")
            return WslError("Windows Subsystem for Linux has no installed distributions.");
        WslError("Ubuntu");
        return 0;
    }
    if (state == "no-start")
        return WslError("The virtual machine could not be started.");

    while (!args.empty() && args[0] != "--exec")
        args.erase(args.begin());
    if (args.size() < 2)
        return WslError("Invalid command line.");
    const std::string command = args[1];
    args.erase(args.begin(), args.begin() + 2);

    if (command == "printenv")
    {
        if (state == "warning")
            std::fprintf(stderr, "wsl: a warning that is not an error\n");
        std::printf("Ubuntu\n");
        return 0;
    }
    if (command == "dpkg-query")
    {
        if (state == "no-dpkg")
            return MissingCommand(command);
        if (args.size() == 1 && args[0] == "--version")
        {
            std::printf("Debian dpkg-query package management program query tool\n");
            return 0;
        }
        if (state == "broken-database")
        {
            std::fprintf(stderr, "dpkg-query: error: failed to open package info file\n");
            return 2;
        }
        // -W -f <format> <package>...
        return QueryPackages(state, args.at(2), {args.begin() + 3, args.end()});
    }
    if (command == "env")
    {
        std::printf("suite:");
        for (const std::string& arg : args)
            std::printf(" %s", arg.c_str());
        std::printf("\n");
        return 7;
    }
    return MissingCommand(command);
}
