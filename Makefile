# Prefer Clang when available, while honoring CXX from the user or CI.
ifeq ($(origin CXX),default)
ifneq ($(shell command -v clang++),)
CXX := clang++
endif
endif
AR ?= ar
CXXFLAGS ?= -std=c++20 -Wall -Wextra
INCLUDES := -Isrc/include

SRC := $(shell find src/core -name '*.cpp' ! -path 'src/core/main.cpp' | sort)
OBJ := $(patsubst src/%.cpp,build/%.o,$(SRC))
APP_OBJ := build/core/main.o
TEST_SRC := $(shell find tests -name '*.cpp' | sort)
TEST_OBJ := $(patsubst tests/%.cpp,build/tests/%.o,$(TEST_SRC))
LIB := lib/libNovaC.a

.DEFAULT_GOAL := bin/novac
.PHONY: test clean

export FILTER
test: bin/novac $(if $(filter cli,$(FILTER)),,bin/tests)
	sh tests/layout.sh
	@if [ "$$FILTER" != cli ]; then ./bin/tests "$$FILTER"; fi
	@if [ -z "$$FILTER" ] || [ "$$FILTER" = cli ]; then sh tests/cli/commands.sh ./bin/novac; fi

clean:
	rm -rf build lib bin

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

build/%.o: %.cpp
	@mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(INCLUDES) $(CXXFLAGS) -MMD -MP -c $< -o $@

bin/novac: $(APP_OBJ) $(LIB)
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) $(LDFLAGS) $^ $(LDLIBS) -o $@

bin/tests: $(TEST_OBJ) $(LIB)
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) $(LDFLAGS) $^ $(LDLIBS) -o $@

-include $(OBJ:.o=.d) $(APP_OBJ:.o=.d) $(TEST_OBJ:.o=.d)
