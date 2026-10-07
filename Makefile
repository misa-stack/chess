SOURCES = $(wildcard *.cpp)
OBJECTS = $(SOURCES:.cpp=.o)
DEPENDS = $(SOURCES:.cpp=.d)
TARGET = program

CFLAGS = -ggdb -O0 -std=c++11 -pthread
RELEASE_CFLAGS = -g -O2 -std=c++11 -pthread

LFLAGS = -lSDL -lSDL_image -pthread

.DEFAULT_GOAL := all

RELEASE_OBJECTS = $(addprefix build/release/,$(OBJECTS))
RELEASE_ENGINE = $(filter-out build/release/main.o,$(RELEASE_OBJECTS))
DEBUG_ENGINE = $(addprefix build/debug/,$(filter-out main.o,$(OBJECTS)))

all: $(TARGET)

release: program-release program-uci

program-uci: build/release/tools/uci_main.o $(RELEASE_ENGINE)
	$(CXX) $^ -o $@ $(LFLAGS)

program-release: $(RELEASE_OBJECTS)
	$(CXX) $(RELEASE_OBJECTS) -o $@ $(LFLAGS)

build/release/%.o: %.cpp
	@mkdir -p $(@D)
	$(CXX) -MMD -MP $(RELEASE_CFLAGS) -I. -c $< -o $@

build/debug/%.o: %.cpp
	@mkdir -p $(@D)
	$(CXX) -MMD -MP $(CFLAGS) -I. -c $< -o $@

build/release/benchmark: build/release/tests/benchmark.o $(RELEASE_ENGINE)
	$(CXX) $^ -o $@ $(LFLAGS)

build/debug/benchmark: build/debug/tests/benchmark.o $(DEBUG_ENGINE)
	$(CXX) $^ -o $@ $(LFLAGS)

build/release/test_sachy: build/release/tests/test_sachy.o $(RELEASE_ENGINE)
	$(CXX) $^ -o $@ $(LFLAGS)

build/release/ladeni: build/release/tests/ladeni.o $(RELEASE_ENGINE)
	$(CXX) $^ -o $@ $(LFLAGS)

build/release/taktika: build/release/tests/taktika.o $(RELEASE_ENGINE)
	$(CXX) $^ -o $@ $(LFLAGS)

build/release/test_openings: build/release/tests/test_openings.o $(RELEASE_ENGINE)
	$(CXX) $^ -o $@ $(LFLAGS)

test-openings: build/release/test_openings
	./build/release/test_openings

build/release/test_engine: build/release/tests/test_engine.o $(RELEASE_ENGINE)
	$(CXX) $^ -o $@ $(LFLAGS)

test-engine: build/release/test_engine
	./build/release/test_engine

build/release/test_table_threads: build/release/tests/test_table_threads.o build/release/tabulka.o
	$(CXX) $^ -o $@ $(LFLAGS)

test-threads: build/release/test_table_threads
	./build/release/test_table_threads

test-cli: program program-release
	$(PYTHON) tests/test_cli.py ./program ./program-release

test-uci: program-uci program-release
	$(PYTHON) tests/test_uci.py ./program-uci ./program-release

PYTHON ?= python3
openings-check:
	$(PYTHON) tools/import_openings.py --check

taktika: build/release/taktika
	./build/release/taktika $(TAKTIKA_ARGS)

ladeni: build/release/ladeni
	./build/release/ladeni $(LADENI_ARGS)

benchmark: build/release/benchmark
	./build/release/benchmark $(BENCH_ARGS)

benchmark-debug: build/debug/benchmark
	./build/debug/benchmark $(BENCH_ARGS)

test-release: build/release/test_sachy
	./build/release/test_sachy

$(TARGET): $(OBJECTS)
	g++ $(OBJECTS) -o $(TARGET) $(LFLAGS)

%.o: %.cpp
	g++ -MMD -MP $(CFLAGS) -c $< -o $@

-include $(DEPENDS) $(RELEASE_OBJECTS:.o=.d) $(DEBUG_ENGINE:.o=.d)
-include build/release/tests/benchmark.d build/debug/tests/benchmark.d build/release/tests/test_sachy.d
-include build/release/tests/ladeni.d build/release/tests/taktika.d
-include build/release/tests/test_openings.d
-include build/release/tests/test_engine.d
-include build/release/tests/test_table_threads.d
-include build/release/tools/uci_main.d

.PHONY: all release test test-release test-openings test-engine test-threads test-cli test-uci openings-check benchmark benchmark-debug ladeni taktika
test:
	@adresar=$$(mktemp -d /tmp/sachy-test.XXXXXX) || exit 1; \
	trap 'rm -f "$$adresar/test_sachy"; rmdir "$$adresar"' EXIT; \
	$(CXX) $(CFLAGS) -I. tests/test_sachy.cpp $(filter-out main.cpp,$(SOURCES)) -o "$$adresar/test_sachy" $(LFLAGS) && \
	"$$adresar/test_sachy"
