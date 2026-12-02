CXXFLAGS ?= -O2 -Wall -Wextra -Wpedantic
RUNNER := build/sbpf-compiler-tests-cxx
RUNNER_SOURCES := $(wildcard src/*.cpp)
RUNNER_HEADERS := $(wildcard src/*.hpp) thirdparty/nlohmann/json.hpp

.PHONY: all run build test bench mollusk sbpf-linker
all: $(RUNNER)

$(RUNNER): $(RUNNER_SOURCES) $(RUNNER_HEADERS)
	mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -Ithirdparty $(RUNNER_SOURCES) $(LDFLAGS) $(LDLIBS) -o $@

mollusk sbpf-linker:
	sh etc/scripts/install-dep.sh $@

run: $(RUNNER)
	./$(RUNNER) $(ARGS)

build test bench: $(RUNNER)
	./$(RUNNER) --mode=$@ $(ARGS)
