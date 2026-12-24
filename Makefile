# Prefer Clang when available, while honoring CXX from the user or CI.
ifeq ($(origin CXX),default)
ifneq ($(shell command -v clang++),)
CXX := clang++
endif
endif
AR ?= ar
CXXFLAGS ?= -std=c++20 -Wall -Wextra
INCLUDES := -Isrc/include

SRC := $(shell find src/core -name '*.cpp' | sort)
OBJ := $(patsubst src/%.cpp,build/%.o,$(SRC))
APP_OBJ := build/app/main.o build/app/legacy.o
TEST_SRC := $(shell find tests -name '*.cpp' | sort)
TEST_OBJ := $(patsubst tests/%.cpp,build/tests/%.o,$(TEST_SRC))
LIB := lib/libNovaC.a

.PHONY: all test typed-demo generic-demo legacy-demo test-cli check clean re
all: $(LIB) bin/novac

$(LIB): $(OBJ)
	@mkdir -p $(@D)
	@rm -f $@
	$(AR) rcs $@ $^

build/%.o: src/%.cpp
	@mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(INCLUDES) $(CXXFLAGS) -MMD -MP -c $< -o $@

build/tests/%.o: tests/%.cpp
	@mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(INCLUDES) $(CXXFLAGS) -Itests -MMD -MP -c $< -o $@

build/app/%.o: app/%.cpp
	@mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(INCLUDES) $(CXXFLAGS) -MMD -MP -c $< -o $@

bin/novac: $(APP_OBJ) $(LIB)
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) $(LDFLAGS) $^ $(LDLIBS) -o $@

build/examples/%.o: examples/%.cpp
	@mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(INCLUDES) $(CXXFLAGS) -MMD -MP -c $< -o $@

bin/typed_rules: build/examples/typed_rules.o $(LIB)
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) $(LDFLAGS) $^ $(LDLIBS) -o $@

bin/tests: $(TEST_OBJ) $(LIB)
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) $(LDFLAGS) $^ $(LDLIBS) -o $@

test: bin/tests
	./bin/tests

typed-demo: bin/typed_rules
	./bin/typed_rules

generic-demo: bin/novac
	./bin/novac --generic-demo examples/exemple.nc

legacy-demo: bin/novac
	./bin/novac --legacy tests/fixtures/legacy-demo.nc

test-cli: bin/novac
	sh tests/cli.sh ./bin/novac

check: test typed-demo generic-demo legacy-demo test-cli

clean:
	rm -rf build lib bin

re:
	$(MAKE) clean
	$(MAKE) all

-include $(OBJ:.o=.d) $(APP_OBJ:.o=.d) $(TEST_OBJ:.o=.d) build/examples/typed_rules.d
