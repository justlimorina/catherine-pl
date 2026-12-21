#pragma once

#include "frontend/ast/ast.hpp"
#include <string>
#include <unordered_set>

namespace cath::compiler {

struct BuildOptions {
    std::string output_path;
    bool emit_cpp = false;
    std::string exe_dir;
};

struct BuildResult {
    bool ok = false;
    std::string error;
    std::string output_binary;
    std::string emitted_cpp_path;
};

std::string resolveStdlibIncludeDir(const std::string& exe_dir);
std::string findHostCppCompiler();

BuildResult buildExecutable(
    const Program& program,
    const std::unordered_set<std::string>& imported_stdlibs,
    const BuildOptions& opts);

} // namespace cath::compiler
