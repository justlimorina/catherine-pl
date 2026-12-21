#include "frontend/parser/parser.hpp"
#include "frontend/sema/sema.hpp"
#include "interpreter/eval/eval.hpp"
#include <cassert>
#include <iostream>
#include <sstream>
#include <string>

static std::pair<int, std::string> runCode(const std::string& code, const std::string& input = "", std::string* err_out = nullptr) {
    cath::Program prog = cath::parseSource(code, "test.rine");
    cath::SemaContext sema;
    sema.checkProgram(prog);
    std::ostringstream out;
    std::ostringstream err;
    std::istringstream in(input);
    cath::interp::Interpreter interp(out, in, err);
    int rc = interp.runProgram(prog);
    if (err_out) {
        *err_out = err.str();
    }
    return {rc, out.str()};
}

int main() {
    // 1. Class, interpolation, conditional pipe, clear, end
    {
        auto [rc, out] = runCode(R"(
            lib cleaning;
            class Person {
                private:
                    string name;
                    int age;
                public:
                    Person(string n, int g) {
                        name = n;
                        age = g;
                    }
                    void print() {
                        echo "${name}:${age}";
                    }
                    bool adult() {
                        return age >= 21;
                    }
            }
            Person p ["Ed", 23];
            p.print();
            echo "${p.adult() | "yes", "no"}";
            clear p;
            p.print();
            end(42);
            echo "unreachable";
        )");
        assert(rc == 42);
        assert(out == "Ed:23\nyes\n:0\n");
    }

    // 2. clear all only clears current scope
    {
        auto [rc, out] = runCode(R"(
            lib cleaning;
            int outer = 99;
            void testScope() {
                int inner = 123;
                clear all;
                echo "${inner},${outer}";
            }
            testScope();
        )");
        assert(rc == 0);
        assert(out == "0,99\n");
    }

    // 3. cls emits ANSI clear sequence without wiping vars
    {
        auto [rc, out] = runCode(R"(
            lib cleaning;
            int x = 7;
            cls;
            echo x;
        )");
        assert(rc == 0);
        assert(out == "\033[2J\033[H7\n");
    }

    // 4. basic read + conversions
    {
        auto [rc, out] = runCode(R"(
            string name = read("Name: ");
            int n = toInt(read());
            echo "${name}:${n + 1}:${toBool("1")}";
        )", "Alice\n20\n");
        assert(rc == 0);
        assert(out == "Name: Alice:21:true\n");
    }

    // 5. math, text, and list<T>
    {
        auto [rc, out] = runCode(R"(
            lib math;
            lib text;
            lib list;
            list<string> parts = split(trim("  a,b,c  "), ",");
            echo "${parts.len()}:${upper(parts.get(1))}:${sqrt(25)}";
        )");
        assert(rc == 0);
        assert(out == "3:B:5\n");
    }

    // 6. Runtime errors
    auto expectRuntimeErr = [](const std::string& code) {
        try {
            runCode(code);
        } catch (const cath::interp::RuntimeError&) {
            return true;
        }
        return false;
    };
    assert(expectRuntimeErr(R"(echo toInt("abc");)"));
    assert(expectRuntimeErr(R"(echo 10 / 0;)"));
    assert(expectRuntimeErr(R"(lib list; list<int> xs; echo xs.get(0);)"));
    assert(expectRuntimeErr(R"(lib math; echo sqrt(-4.0);)"));
    assert(expectRuntimeErr(R"(assert(false, "boom");)"));

    // 7. New basic helpers (readInt/readFloat/readBool, echoErr, assert)
    {
        std::string err;
        auto [rc, out] = runCode(R"(
            int a = readInt("i:");
            float b = readFloat("f:");
            bool c = readBool("b:");
            echoErr("oops");
            assert(a == 5 && c, "ok");
            echo "${a},${b},${c}";
        )", "5\n2.5\ntrue\n", &err);
        assert(rc == 0);
        assert(out == "i:f:b:5,2.5,true\n");
        assert(err == "oops\n");
    }

    // 8. break, continue, compound assignments in for & while
    {
        auto [rc, out] = runCode(R"(
            int s = 0;
            for (int i = 0; i < 6; i += 1) {
                if (i == 2) { continue; }
                if (i == 5) { break; }
                s += i;
            }
            string msg = "hi";
            msg += "!";
            int k = 10;
            k -= 3;
            k *= 2;
            k %= 5;
            echo "${s}|${msg}|${k}";
        )");
        assert(rc == 0);
        assert(out == "8|hi!|4\n");
    }

    // 9. Expanded math, text, list, file, time, random
    {
        auto [rc, out] = runCode(R"(
            lib math;
            lib text;
            lib list;
            lib file;
            lib time;
            lib random;
            string p = "/tmp/catherine_unit_io.txt";
            writeFile(p, "ab");
            appendFile(p, "cd");
            string content = readFile(p);
            bool ex = fileExists(p);
            bool del = deleteFile(p);
            seed(7);
            int r = randInt(1, 10);
            assert(r >= 1 && r <= 10);
            list<int> ns;
            ns.push(3);
            ns.push(1);
            ns.insert(1, 2);
            ns.sort();
            ns.reverse();
            echo "${gcd(12, 18)}:${lcm(4, 6)}:${clamp(9, 0, 5)}:${sign(-3)}:${join(split("x,y", ","), "-")}:${reverse("ab")}:${ns.first()}:${ns.last()}:${content}:${ex}:${del}:${nowMs() >= 0}";
        )");
        assert(rc == 0);
        assert(out == "6:12:5:-1:x-y:ba:3:1:abcd:true:true:true\n");
    }

    // 10. Hybrid list, check(...), indexing [], ++/--, optional parens, range-for
    {
        auto [rc, out] = runCode(R"(
            lib list;
            class Person { string name; Person(string n) { name = n; } }
            list nums [10, 20, "Eva", 90];
            int total = 0;
            for int i = 0; i < nums.len(); i++ {
                if check(nums[i]) == int {
                    total += toInt(nums[i]);
                } else if check(nums[i], string) {
                    echo nums[i];
                }
            }
            list<int> xs = [1, 2, 3];
            xs[0]++;
            int rsum = 0;
            for int x : xs {
                rsum += x;
            }
            int k = 5;
            int post = k++;
            int pre = --k;
            Person p ["Ed"];
            string w = "cat";
            echo "${total}|${xs}|${rsum}|${post}|${pre}|${check(p) == Person}|${w[1]}";
        )");
        assert(rc == 0);
        assert(out == "Eva\n120|[2, 2, 3]|7|5|5|true|a\n");
    }

    // 11. Runtime out-of-bounds on nums[4]
    assert(expectRuntimeErr(R"(
        lib list;
        list nums [10, 20, "Eva", 90];
        echo nums[4];
    )"));

    // 12. input statement (single, multi, prompt, field, list index) + readFloat intact
    {
        auto [rc, out] = runCode(R"(
            lib list;
            class Box { int v; }
            Box b;
            string name;
            int a, c;
            bool flag;
            list<int> xs [0, 9];
            input "Name: ", name;
            input a, c, flag, b.v, xs[0];
            float f = readFloat("F: ");
            echo "${name}|${a + c}|${flag}|${b.v}|${xs}|${f}";
        )", "Ed\n4\n6\ntrue\n11\n3\n2.5\n");
        assert(rc == 0);
        assert(out == "Name: F: Ed|10|true|11|[3, 9]|2.5\n");
    }

    // 13. Pure-Catherine stdlib `lib algebra;`
    {
        cath::Program raw = cath::parseSource(R"(
            lib algebra;
            echo primeFactors(12);
            echo divisors(6);
            echo "${isPrime(17)}|${isPrime(9)}|${factorial(5)}|${nCr(5, 2)}|${nPr(5, 2)}|${fibonacci(10)}";
            list<float> p [1.0, -3.0, 2.0];
            echo "${evalPoly(p, 4.0)}|${derivPoly(p)}";
            printSystem2(0.0, 0.0, 5.0, 0.0, 0.0, 0.0);
            printSystem2(1.0, 1.0, 5.0, 2.0, -1.0, 1.0);
            echo "${sumTo(10)}|${arithmeticSum(1.0, 2.0, 5)}|${geometricSum(2.0, 3.0, 4)}";
        )", "algebra_test.rine");
        cath::Program prog = cath::expandStdlibImports(std::move(raw));
        cath::SemaContext sema;
        sema.checkProgram(prog);
        std::ostringstream out;
        std::istringstream in;
        cath::interp::Interpreter interp(out, in);
        int rc = interp.runProgram(prog);
        assert(rc == 0);
        assert(out.str() == "[2, 2, 3]\n[1, 2, 3, 6]\ntrue|false|120|10|20|55\n6|[2, -3]\nNo solution\nx = 2, y = 3\n55|25|80\n");
    }

    std::cout << "[PASS] test_interpreter\n";
    return 0;
}
