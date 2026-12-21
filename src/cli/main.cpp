#include "compiler/driver/driver.hpp"
#include "frontend/lexer/lexer.hpp"
#include "frontend/parser/parser.hpp"
#include "frontend/sema/sema.hpp"
#include "interpreter/eval/eval.hpp"
#include <cstdio>
#include <filesystem>
#include <iostream>
#include <memory>
#include <string>
#include <unistd.h>
#include <vector>

namespace fs = std::filesystem;

static void printUsage() {
    std::cout << "Catherine Programming Language (v0.1.0)\n"
              << "Usage:\n"
              << "  catherine run <file.rine>                        Run a script using the interpreter\n"
              << "  catherine build <file.rine> [-o <out>] [--emit-cpp]\n"
              << "                                                   Compile to native executable via C++17\n"
              << "  catherine check <file.rine>                      Parse and type-check without running\n"
              << "  catherine repl                                   Start interactive REPL session\n"
              << "  catherine --help | --version\n";
}

static int computeBraceDelta(const std::string& line) {
    int delta = 0;
    bool in_str = false;
    bool esc = false;
    for (size_t i = 0; i < line.size(); ++i) {
        char c = line[i];
        if (!in_str && c == '/' && i + 1 < line.size() && line[i + 1] == '/') {
            break;
        }
        if (in_str) {
            if (esc) {
                esc = false;
            } else if (c == '\\') {
                esc = true;
            } else if (c == '"') {
                in_str = false;
            }
            continue;
        }
        if (c == '"') {
            in_str = true;
        } else if (c == '{') {
            ++delta;
        } else if (c == '}') {
            --delta;
        }
    }
    return delta;
}

static int runRepl(const std::string& exe_dir) {
    cath::SemaContext sema;
    cath::interp::Interpreter interp(std::cout, std::cin);
    // Keep AST allocations alive for functions/classes defined in earlier REPL turns.
    std::vector<std::unique_ptr<cath::Program>> history;

    std::cout << "Catherine REPL v0.1.0 (type 'end;' or Ctrl+D to exit)\n";
    std::string buffer;
    int brace_depth = 0;
    std::string line;

    while (true) {
        if (std::cin.rdbuf()->in_avail() >= 0 && isatty(fileno(stdin))) {
            std::cout << (buffer.empty() ? "catherine> " : "... ") << std::flush;
        }
        if (!std::getline(std::cin, line)) {
            break;
        }
        if (buffer.empty() && line.find_first_not_of(" \t\r\n") == std::string::npos) {
            continue;
        }
        buffer += line + "\n";
        brace_depth += computeBraceDelta(line);
        if (brace_depth > 0) {
            continue;
        }
        brace_depth = 0;

        try {
            cath::Program raw = cath::parseSource(buffer, "<repl>");
            auto prog = std::make_unique<cath::Program>(cath::expandStdlibImports(std::move(raw), exe_dir));
            // Snapshot sema on error? Simple copy for v0 so failed lines don't leave partial state.
            cath::SemaContext trial = sema;
            trial.checkProgram(*prog);
            sema = std::move(trial);

            auto exit_code = interp.evalReplProgram(*prog);
            history.push_back(std::move(prog));
            if (exit_code.has_value()) {
                return *exit_code;
            }
        } catch (const std::exception& e) {
            std::cerr << e.what() << '\n';
        }
        buffer.clear();
    }
    return 0;
}

int main(int argc, char** argv) {
    if (argc < 2) {
        printUsage();
        return 1;
    }

    std::string cmd = argv[1];
    std::string exe_dir;
    if (argv[0] && *argv[0]) {
        std::error_code ec;
        fs::path exe_path = fs::weakly_canonical(fs::path(argv[0]), ec);
        if (!ec) {
            exe_dir = exe_path.parent_path().string();
        }
    }

    if (cmd == "--help" || cmd == "-h") {
        printUsage();
        return 0;
    }
    if (cmd == "--version" || cmd == "-v") {
        std::cout << "catherine 0.1.0\n";
        return 0;
    }
    if (cmd == "repl") {
        return runRepl(exe_dir);
    }

    if (cmd == "check") {
        if (argc < 3) {
            std::cerr << "error: 'check' requires a source file path\n";
            return 1;
        }
        try {
            cath::Program prog = cath::loadProgramWithImports(argv[2], exe_dir);
            cath::SemaContext sema;
            sema.checkProgram(prog);
            return 0;
        } catch (const std::exception& e) {
            std::cerr << e.what() << '\n';
            return 1;
        }
    }

    if (cmd == "run") {
        if (argc < 3) {
            std::cerr << "error: 'run' requires a source file path\n";
            return 1;
        }
        try {
            cath::Program prog = cath::loadProgramWithImports(argv[2], exe_dir);
            cath::SemaContext sema;
            sema.checkProgram(prog);
            cath::interp::Interpreter interp;
            return interp.runProgram(prog);
        } catch (const std::exception& e) {
            std::cerr << e.what() << '\n';
            return 1;
        }
    }

    if (cmd == "build") {
        if (argc < 3) {
            std::cerr << "error: 'build' requires a source file path\n";
            return 1;
        }
        std::string input_file = argv[2];
        fs::path input_path(input_file);
        std::string output_path = input_path.stem().string();
        bool emit_cpp = false;

        for (int i = 3; i < argc; ++i) {
            std::string arg = argv[i];
            if (arg == "-o" && i + 1 < argc) {
                output_path = argv[++i];
            } else if (arg == "--emit-cpp") {
                emit_cpp = true;
            } else {
                std::cerr << "error: unknown build option '" << arg << "'\n";
                return 1;
            }
        }

        try {
            cath::Program prog = cath::loadProgramWithImports(input_file, exe_dir);
            cath::SemaContext sema;
            sema.checkProgram(prog);

            cath::compiler::BuildOptions opts;
            opts.output_path = output_path;
            opts.emit_cpp = emit_cpp;
            opts.exe_dir = exe_dir;

            auto res = cath::compiler::buildExecutable(prog, sema.importedStdlibs(), opts);
            if (!res.ok) {
                std::cerr << "build error: " << res.error << '\n';
                return 1;
            }
            return 0;
        } catch (const std::exception& e) {
            std::cerr << e.what() << '\n';
            return 1;
        }
    }

    std::cerr << "error: unknown command '" << cmd << "'\n";
    printUsage();
    return 1;
}
