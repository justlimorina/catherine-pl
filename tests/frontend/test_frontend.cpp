#include "frontend/lexer/lexer.hpp"
#include "frontend/parser/parser.hpp"
#include "frontend/sema/sema.hpp"
#include <cassert>
#include <iostream>
#include <stdexcept>
#include <string>

static bool throwsSema(const std::string& code, const std::string& expect_substr = "") {
    try {
        cath::Program prog = cath::parseSource(code, "test.rine");
        cath::SemaContext sema;
        sema.checkProgram(prog);
    } catch (const cath::SemaError& e) {
        if (!expect_substr.empty()) {
            std::string msg = e.what();
            assert(msg.find(expect_substr) != std::string::npos);
        }
        return true;
    }
    return false;
}

int main() {
    // 1. Lexer interpolation & pipe token check
    {
        cath::Lexer lex(R"(echo "Allow: ${t.yesno() | "yes", "no"}!";)", "interp.rine");
        auto toks = lex.tokenize();
        bool saw_interp_part = false;
        bool saw_pipe = false;
        bool saw_interp_end = false;
        for (const auto& t : toks) {
            if (t.kind == cath::TokenKind::InterpPart) saw_interp_part = true;
            if (t.kind == cath::TokenKind::Pipe) saw_pipe = true;
            if (t.kind == cath::TokenKind::InterpEnd) saw_interp_end = true;
        }
        assert(saw_interp_part && saw_pipe && saw_interp_end);
    }

    // 2. Implicit lib basic; works without import
    {
        auto prog = cath::parseSource(R"(echo "Hello"; echo toString(42);)", "basic.rine");
        cath::SemaContext sema;
        sema.checkProgram(prog);
        assert(sema.hasStdlib("basic"));
    }

    // 3. Missing stdlib hints & enforcement
    assert(throwsSema(R"(echo sqrt(4.0);)", "lib math;"));
    assert(throwsSema(R"(echo upper("hi");)", "lib text;"));
    assert(throwsSema(R"(cls;)", "lib cleaning;"));
    assert(throwsSema(R"(end;)", "lib cleaning;"));
    assert(throwsSema(R"(list<int> a;)", "lib list;"));

    // 4. Private member access rejection
    assert(throwsSema(R"(
        class Secret {
            private:
                int code = 7;
            public:
                int peek() { return code; }
        }
        Secret s;
        echo s.code;
    )", "private field"));

    // 5. Public default (like struct in C++)
    {
        auto prog = cath::parseSource(R"(
            class Point {
                int x;
                int y;
            }
            Point p;
            p.x = 3;
            echo p.x;
        )", "point.rine");
        cath::SemaContext sema;
        sema.checkProgram(prog);
    }

    // 6. Function overloading resolution (exact & int->float promotion)
    {
        auto prog = cath::parseSource(R"(
            int f(int x) { return x + 1; }
            float f(float x) { return x + 0.5; }
            int a = f(2);
            float b = f(2.5);
            echo "${a}, ${b}";
        )", "overload.rine");
        cath::SemaContext sema;
        sema.checkProgram(prog);
    }

    // 7. list<T> type enforcement
    assert(throwsSema(R"(
        lib list;
        list<int> nums;
        nums.push("wrong");
    )", "cannot push string into list<int>"));

    // 8. clear unknown variable rejection
    assert(throwsSema(R"(
        lib cleaning;
        clear nope;
    )", "unknown variable 'nope'"));

    // 9. break / continue outside loop rejection
    assert(throwsSema(R"(break;)", "inside a loop"));
    assert(throwsSema(R"(continue;)", "inside a loop"));

    // 10. Compound assignment type checks
    assert(throwsSema(R"(
        int x = 1;
        x += 2.5;
    )", "operator '+='"));
    assert(throwsSema(R"(
        float x = 1.0;
        x %= 2;
    )", "operator '%='"));

    // 11. list<Class>.sort() rejected
    assert(throwsSema(R"(
        lib list;
        class Item { int id; }
        list<Item> items;
        items.sort();
    )", "primitive element type"));

    // 12. Missing stdlib hints for file, time, random
    assert(throwsSema(R"(echo fileExists("a");)", "lib file;"));
    assert(throwsSema(R"(echo nowSec();)", "lib time;"));
    assert(throwsSema(R"(echo randInt(1, 6);)", "lib random;"));

    // 13. Optional parens on if / else if / else / while / for, range-for, ++/--
    {
        auto prog = cath::parseSource(R"(
            lib list;
            int a = 2;
            if (a + 1) == 3 {
                a++;
            } else if a > 0 {
                --a;
            } else {
                a = 0;
            }
            while a < 5 {
                a++;
            }
            list<int> xs [1, 2, 3];
            for int i = 0; i < xs.len(); i++ {
                xs[i]++;
            }
            for int x : xs {
                echo x;
            }
        )", "ctrl.rine");
        cath::SemaContext sema;
        sema.checkProgram(prog);
    }

    // 14. Hybrid list, check(...) == int/Class, and safety rejections
    {
        auto prog = cath::parseSource(R"(
            lib list;
            class Person { string name; }
            Person p;
            list nums [10, 20, "Eva", 90];
            if check(nums[0]) == int { echo toInt(nums[0]); }
            if check(nums[2], string) { echo nums[2]; }
            if check(p) == Person { echo "ok"; }
        )", "hybrid.rine");
        cath::SemaContext sema;
        sema.checkProgram(prog);
    }

    assert(throwsSema(R"(
        lib list;
        list mixed [1, "a"];
        mixed.sort();
    )", "primitive element type"));

    assert(throwsSema(R"(
        string s = "hi";
        s[0] = "H";
    )", "immutable"));

    assert(throwsSema(R"(
        lib list;
        list nums [1, "a"];
        if check(nums[0]) == UnknownType { echo 1; }
    )", "unknown variable"));

    // 15. input statement valid & invalid forms
    {
        auto prog = cath::parseSource(R"(
            lib list;
            class Box { int v; }
            Box b;
            int x, y;
            float z;
            bool ok;
            string name;
            list<int> xs [1, 2];
            input "Name: ", name;
            input x, y, z, ok;
            input b.v, xs[0];
        )", "input_ok.rine");
        cath::SemaContext sema;
        sema.checkProgram(prog);
    }

    assert(throwsSema(R"(
        string s = "hi";
        input s[0];
    )", "immutable"));

    assert(throwsSema(R"(
        class Box { int v; }
        Box b;
        input b;
    )", "does not support target type"));

    {
        bool threw_parse = false;
        try {
            cath::parseSource(R"(
                int x;
                input 123, x;
            )", "input_bad.rine");
        } catch (const cath::ParseError& e) {
            std::string msg = e.what();
            assert(msg.find("invalid input target") != std::string::npos);
            threw_parse = true;
        }
        assert(threw_parse);
    }

    // 16. Pure-Catherine stdlib loading (`lib algebra;`) & unknown stdlib error
    {
        cath::Program prog = cath::loadProgramWithImports("examples/algebra_demo.rine");
        cath::SemaContext sema;
        sema.checkProgram(prog);
        assert(sema.hasStdlib("math"));
        assert(sema.hasStdlib("list"));
    }

    assert(throwsSema(R"(lib nonexistent;)", "unknown standard library"));

    std::cout << "[PASS] test_frontend\n";
    return 0;
}
