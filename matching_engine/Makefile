CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Iinclude
SRC      := $(wildcard src/*.cpp)

.PHONY: test examples clean
test: build/tests
	./build/tests
examples: build/examples
	./build/examples

build/tests: $(SRC) tests/test_main.cpp tests/test_matching.cpp tests/mini_test.hpp $(wildcard include/engine/*.hpp)
	@mkdir -p build
	$(CXX) $(CXXFLAGS) -Itests $(SRC) tests/test_main.cpp tests/test_matching.cpp -o $@
build/examples: $(SRC) run_examples.cpp $(wildcard include/engine/*.hpp)
	@mkdir -p build
	$(CXX) $(CXXFLAGS) $(SRC) run_examples.cpp -o $@
clean:
	rm -rf build
