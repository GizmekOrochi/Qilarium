# Prefer Clang when available, while honoring CXX from the user or CI.
ifeq ($(origin CXX),default)
ifneq ($(shell command -v clang++),)
CXX := clang++
endif
endif
AR ?= ar
CXXFLAGS ?= -std=c++20 -Wall -Wextra
INCLUDES := -Isrc/include

SRC := $(shell find src/core/qilarium -name '*.cpp' | sort)
CLI_SRC := $(shell find src/core/cli -name '*.cpp' | sort)
OBJ := $(patsubst src/%.cpp,build/%.o,$(SRC))
CLI_OBJ := $(patsubst src/%.cpp,build/%.o,$(CLI_SRC))
APP_OBJ := build/core/main.o $(CLI_OBJ)
TEST_SRC := $(shell find tests -name '*.cpp' | sort)
TEST_OBJ := $(patsubst tests/%.cpp,build/tests/%.o,$(TEST_SRC))
LIB := lib/libNovaC.a

.DEFAULT_GOAL := bin/novac
.PHONY: test compile-test clean

export FILTER
test: bin/novac $(if $(filter cli,$(FILTER)),,bin/tests)
	sh tests/layout.sh
	@if [ "$$FILTER" != cli ]; then ./bin/tests "$$FILTER"; fi
	@if [ -z "$$FILTER" ] || [ "$$FILTER" = cli ]; then sh tests/cli/commands.sh ./bin/novac; fi

CLANG_DRIVER ?= clang++
compile-test: bin/novac
	sh tests/cli/compile.sh ./bin/novac "$(CLANG_DRIVER)"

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

bin/tests: $(TEST_OBJ) $(CLI_OBJ) $(LIB)
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) $(LDFLAGS) $^ $(LDLIBS) -o $@

-include $(OBJ:.o=.d) $(APP_OBJ:.o=.d) $(TEST_OBJ:.o=.d)

DOXYGEN ?= doxygen
DOC_HTML := doc/_build/html
DOC_HEADERS := $(shell find src/include -path src/include/internal -prune -o -path src/include/cli -prune -o -type f -name '*.hpp' -print | LC_ALL=C sort)
DOC_HOSTS := $(patsubst doc/examples/%.cpp,doc/_build/hosts/%,$(wildcard doc/examples/*.cpp))

.PHONY: doc doc-test doc-clean doc-sync
doc:
	@mkdir -p $(DOC_HTML)
	@cp -R doc/site/. $(DOC_HTML)/
	@LC_ALL=C awk -f doc/examples.awk doc/examples/cases.tsv doc/site/index.html > $(DOC_HTML)/index.html.tmp
	@mv $(DOC_HTML)/index.html.tmp $(DOC_HTML)/index.html
	@LC_ALL=C awk -f doc/headers.awk $(DOC_HEADERS) > $(DOC_HTML)/headers.js
	@if command -v "$(DOXYGEN)" >/dev/null 2>&1; then \
		"$(DOXYGEN)" doc/Doxyfile && test -s $(DOC_HTML)/api/index.html && \
		printf '%s\n' 'window.DOC_API = "api/index.html"' > $(DOC_HTML)/extra.js; \
	else \
		echo "Doxygen unavailable. The built-in header reference is included."; \
	fi
	@echo "Open $(DOC_HTML)/index.html"

doc/_build/hosts/%: doc/examples/%.cpp $(LIB)
	@mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(INCLUDES) $(CXXFLAGS) $(LDFLAGS) $^ $(LDLIBS) -o $@

doc-sync: doc
	@cp $(DOC_HTML)/index.html $(DOC_HTML)/headers.js doc/site/

doc-test: bin/novac $(DOC_HOSTS)
	@sh doc/test-examples.sh
	@LC_ALL=C awk -f doc/examples.awk doc/examples/cases.tsv doc/site/index.html > doc/_build/checked.html
	@cmp -s doc/site/index.html doc/_build/checked.html || { echo "Stale example listings. Run make doc-sync."; exit 1; }

doc-clean:
	rm -rf doc/_build
