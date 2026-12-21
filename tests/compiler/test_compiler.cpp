#include "compiler/codegen_cpp/codegen_cpp.hpp"
#include "compiler/driver/driver.hpp"
#include "frontend/parser/parser.hpp"
#include "frontend/sema/sema.hpp"
#include <cassert>
#include <filesystem>
#include <iostream>
#include <string>

namespace fs = std::filesystem;

int main() {
    // 1. Codegen output structure check
    {
        auto prog = cath::parseSource(R"(
            lib cleaning;
            class Box {
                private:
                    int v;
                public:
                    Box(int n) { v = n; }
                    int get() { return v; }
            }
            Box b [10];
            echo "val=${b.get()}";
            clear b;
            end(0);
        )", "box.rine");
        cath::SemaContext sema;
        sema.checkProgram(prog);
        cath::compiler::CppCodegen cg;
        std::string cpp = cg.generate(prog, sema.importedStdlibs());
        assert(cpp.find("struct Box") != std::string::npos);
        assert(cpp.find("catherine::basic::echo") != std::string::npos);
        assert(cpp.find("catherine::cath_clear(b)") != std::string::npos);
    }

    // 2. Default build deletes temp .cpp; --emit-cpp keeps <out>.cpp
    {
        fs::path tmp_dir = fs::temp_directory_path() / "catherine_compiler_test";
        fs::remove_all(tmp_dir);
        fs::create_directories(tmp_dir);

        auto prog = cath::parseSource(R"(
            lib cleaning;
            echo "compiled ok";
            end(7);
        )", "ok.rine");
        cath::SemaContext sema;
        sema.checkProgram(prog);

        fs::path bin_clean = tmp_dir / "app_clean";
        auto res1 = cath::compiler::buildExecutable(prog, sema.importedStdlibs(), {bin_clean.string(), false, ""});
        assert(res1.ok);
        assert(fs::exists(bin_clean));
        assert(!fs::exists(bin_clean.string() + ".cpp"));

        fs::path bin_emit = tmp_dir / "app_emit";
        auto res2 = cath::compiler::buildExecutable(prog, sema.importedStdlibs(), {bin_emit.string(), true, ""});
        assert(res2.ok);
        assert(fs::exists(bin_emit));
        assert(fs::exists(bin_emit.string() + ".cpp"));

        fs::remove_all(tmp_dir);
    }

    // 3. assert() emits cath_assert and new stdlib headers compile cleanly
    {
        fs::path tmp_dir = fs::temp_directory_path() / "catherine_compiler_test_ext";
        fs::remove_all(tmp_dir);
        fs::create_directories(tmp_dir);

        auto prog = cath::parseSource(R"(
            lib math;
            lib text;
            lib list;
            lib file;
            lib time;
            lib random;
            int x = 1;
            x += 4;
            assert(x == 5, "math check");
            echo gcd(12, 18);
        )", "ext.rine");
        cath::SemaContext sema;
        sema.checkProgram(prog);
        cath::compiler::CppCodegen cg;
        std::string cpp = cg.generate(prog, sema.importedStdlibs());
        assert(cpp.find("catherine::basic::cath_assert") != std::string::npos);
        assert(cpp.find("#include <catherine/file.hpp>") != std::string::npos);
        assert(cpp.find("#include <catherine/time.hpp>") != std::string::npos);
        assert(cpp.find("#include <catherine/random.hpp>") != std::string::npos);

        fs::path bin = tmp_dir / "ext_app";
        auto res = cath::compiler::buildExecutable(prog, sema.importedStdlibs(), {bin.string(), false, ""});
        assert(res.ok);
        assert(fs::exists(bin));
        fs::remove_all(tmp_dir);
    }

    // 4. Hybrid list, check(...) == int/Class, range-for, ++/-- compile cleanly
    {
        fs::path tmp_dir = fs::temp_directory_path() / "catherine_compiler_test_hybrid";
        fs::remove_all(tmp_dir);
        fs::create_directories(tmp_dir);

        auto prog = cath::parseSource(R"(
            lib list;
            class Person { string name; Person(string n) { name = n; } }
            list nums [10, 20, "Eva", 90];
            for int i = 0; i < nums.len(); i++ {
                if check(nums[i]) == int { echo nums[i]; }
            }
            Person p ["Ed"];
            echo check(p) == Person;
            list<int> xs [1, 2, 3];
            for int x : xs { echo x; }
            echo xs;
        )", "hybrid.rine");
        cath::SemaContext sema;
        sema.checkProgram(prog);

        fs::path bin = tmp_dir / "hybrid_app";
        auto res = cath::compiler::buildExecutable(prog, sema.importedStdlibs(), {bin.string(), false, ""});
        assert(res.ok);
        assert(fs::exists(bin));
        fs::remove_all(tmp_dir);
    }

    // 5. input statement emits catherine::basic::input_var and builds cleanly
    {
        fs::path tmp_dir = fs::temp_directory_path() / "catherine_compiler_test_input";
        fs::remove_all(tmp_dir);
        fs::create_directories(tmp_dir);

        auto prog = cath::parseSource(R"(
            lib list;
            string name;
            int a, b;
            list<int> xs [0, 1];
            input "Name: ", name;
            input a, b, xs[0];
            echo "${name}:${a + b}:${xs}";
        )", "input.rine");
        cath::SemaContext sema;
        sema.checkProgram(prog);
        cath::compiler::CppCodegen cg;
        std::string cpp = cg.generate(prog, sema.importedStdlibs());
        assert(cpp.find("catherine::basic::input_var(name)") != std::string::npos);
        assert(cpp.find("catherine::basic::echo_n(") != std::string::npos);

        fs::path bin = tmp_dir / "input_app";
        auto res = cath::compiler::buildExecutable(prog, sema.importedStdlibs(), {bin.string(), false, ""});
        assert(res.ok);
        assert(fs::exists(bin));
        fs::remove_all(tmp_dir);
    }

    // 6. Pure-Catherine stdlib `lib algebra;` compiles cleanly to native C++17
    {
        fs::path tmp_dir = fs::temp_directory_path() / "catherine_compiler_test_algebra";
        fs::remove_all(tmp_dir);
        fs::create_directories(tmp_dir);

        cath::Program prog = cath::loadProgramWithImports("examples/algebra_demo.rine");
        cath::SemaContext sema;
        sema.checkProgram(prog);

        fs::path bin = tmp_dir / "algebra_app";
        auto res = cath::compiler::buildExecutable(prog, sema.importedStdlibs(), {bin.string(), false, ""});
        assert(res.ok);
        assert(fs::exists(bin));
        fs::remove_all(tmp_dir);
    }

    std::cout << "[PASS] test_compiler\n";
    return 0;
}
