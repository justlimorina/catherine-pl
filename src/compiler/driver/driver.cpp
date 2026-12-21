#include "compiler/driver/driver.hpp"
#include "compiler/codegen_cpp/codegen_cpp.hpp"
#include <sys/wait.h>
#include <unistd.h>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <vector>

namespace cath::compiler {

namespace fs = std::filesystem;

static bool executableExistsOnPath(const std::string& name) {
    const char* path_env = std::getenv("PATH");
    if (!path_env) return false;
    std::string path_str(path_env);
    size_t start = 0;
    while (start <= path_str.size()) {
        size_t sep = path_str.find(':', start);
        std::string dir = (sep == std::string::npos) ? path_str.substr(start) : path_str.substr(start, sep - start);
        if (!dir.empty()) {
            fs::path candidate = fs::path(dir) / name;
            if (access(candidate.c_str(), X_OK) == 0) {
                return true;
            }
        }
        if (sep == std::string::npos) break;
        start = sep + 1;
    }
    return false;
}

std::string findHostCppCompiler() {
    if (const char* cxx = std::getenv("CXX")) {
        if (*cxx && executableExistsOnPath(cxx)) {
            return cxx;
        }
    }
    if (executableExistsOnPath("g++")) return "g++";
    if (executableExistsOnPath("clang++")) return "clang++";
    return "";
}

std::string resolveStdlibIncludeDir(const std::string& exe_dir) {
    auto valid = [](const fs::path& p) {
        return fs::exists(p / "catherine" / "runtime.hpp");
    };

    if (const char* env = std::getenv("CATHERINE_STDLIB")) {
        if (*env && valid(env)) {
            return fs::path(env).string();
        }
    }
    if (!exe_dir.empty()) {
        fs::path parent_stdlib = fs::path(exe_dir) / ".." / "stdlib";
        if (valid(parent_stdlib)) {
            return fs::weakly_canonical(parent_stdlib).string();
        }
        fs::path sibling_stdlib = fs::path(exe_dir) / "stdlib";
        if (valid(sibling_stdlib)) {
            return fs::weakly_canonical(sibling_stdlib).string();
        }
    }
    fs::path cwd_stdlib = fs::current_path() / "stdlib";
    if (valid(cwd_stdlib)) {
        return fs::weakly_canonical(cwd_stdlib).string();
    }
    return "";
}

struct TempFileGuard {
    fs::path path;
    bool active = false;
    ~TempFileGuard() {
        if (active && !path.empty()) {
            std::error_code ec;
            fs::remove(path, ec);
        }
    }
};

static int runProcess(const std::vector<std::string>& args) {
    std::vector<char*> argv;
    argv.reserve(args.size() + 1);
    for (const auto& a : args) {
        argv.push_back(const_cast<char*>(a.c_str()));
    }
    argv.push_back(nullptr);

    pid_t pid = fork();
    if (pid < 0) {
        return -1;
    }
    if (pid == 0) {
        execvp(argv[0], argv.data());
        _exit(127);
    }
    int status = 0;
    if (waitpid(pid, &status, 0) < 0) {
        return -1;
    }
    if (WIFEXITED(status)) {
        return WEXITSTATUS(status);
    }
    return -1;
}

BuildResult buildExecutable(
    const Program& program,
    const std::unordered_set<std::string>& imported_stdlibs,
    const BuildOptions& opts) {
    BuildResult result;
    result.output_binary = opts.output_path;

    std::string cxx = findHostCppCompiler();
    if (cxx.empty()) {
        result.error = "no C++17 compiler found (install g++ or clang++)";
        return result;
    }

    std::string stdlib_dir = resolveStdlibIncludeDir(opts.exe_dir);
    if (stdlib_dir.empty()) {
        result.error = "could not locate Catherine stdlib headers (set CATHERINE_STDLIB)";
        return result;
    }

    CppCodegen codegen;
    std::string cpp_code = codegen.generate(program, imported_stdlibs);

    fs::path cpp_path;
    TempFileGuard guard;
    if (opts.emit_cpp) {
        cpp_path = fs::path(opts.output_path + ".cpp");
        result.emitted_cpp_path = cpp_path.string();
    } else {
        auto now = std::chrono::steady_clock::now().time_since_epoch().count();
        std::string fname = "catherine_" + std::to_string(getpid()) + "_" + std::to_string(now) + ".cpp";
        cpp_path = fs::temp_directory_path() / fname;
        guard.path = cpp_path;
        guard.active = true;
    }

    {
        std::ofstream ofs(cpp_path);
        if (!ofs.is_open()) {
            result.error = "failed to write intermediate C++ file: " + cpp_path.string();
            return result;
        }
        ofs << cpp_code;
    }

    std::vector<std::string> cmd = {
        cxx,
        "-std=c++17",
        "-O2",
        "-I" + stdlib_dir,
        cpp_path.string(),
        "-o",
        opts.output_path,
    };

    int rc = runProcess(cmd);
    if (rc != 0) {
        result.error = "host C++ compiler failed with exit code " + std::to_string(rc);
        return result;
    }

    result.ok = true;
    return result;
}

} // namespace cath::compiler
