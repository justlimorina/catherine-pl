CXX ?= g++
CXXFLAGS := -std=c++17 -Wall -Wextra -O2 -Isrc -Istdlib

CORE_SRCS := \
	src/frontend/lexer/lexer.cpp \
	src/frontend/parser/parser.cpp \
	src/frontend/sema/sema.cpp \
	src/interpreter/runtime/value.cpp \
	src/interpreter/env/env.cpp \
	src/interpreter/runtime/builtins.cpp \
	src/interpreter/eval/eval.cpp \
	src/compiler/codegen_cpp/codegen_cpp.cpp \
	src/compiler/driver/driver.cpp

CORE_OBJS := $(patsubst src/%.cpp,build/obj/%.o,$(CORE_SRCS))
CLI_OBJ := build/obj/cli/main.o
BIN := build/catherine

TEST_FRONTEND := build/test_frontend
TEST_INTERP := build/test_interpreter
TEST_COMPILER := build/test_compiler

.PHONY: all test clean

all: $(BIN)

build/obj/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BIN): $(CORE_OBJS) $(CLI_OBJ)
	@mkdir -p build
	$(CXX) $(CXXFLAGS) $^ -o $@

$(TEST_FRONTEND): $(CORE_OBJS) tests/frontend/test_frontend.cpp
	@mkdir -p build
	$(CXX) $(CXXFLAGS) $^ -o $@

$(TEST_INTERP): $(CORE_OBJS) tests/interpreter/test_interpreter.cpp
	@mkdir -p build
	$(CXX) $(CXXFLAGS) $^ -o $@

$(TEST_COMPILER): $(CORE_OBJS) tests/compiler/test_compiler.cpp
	@mkdir -p build
	$(CXX) $(CXXFLAGS) $^ -o $@

test: $(BIN) $(TEST_FRONTEND) $(TEST_INTERP) $(TEST_COMPILER)
	./$(TEST_FRONTEND)
	./$(TEST_INTERP)
	./$(TEST_COMPILER)
	bash tests/parity/run_parity.sh

clean:
	rm -rf build
