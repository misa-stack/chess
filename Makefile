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

release: program-release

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
-include build/release/tests/ladeni.d

.PHONY: all release test test-release benchmark benchmark-debug ladeni
test:
	@adresar=$$(mktemp -d /tmp/sachy-test.XXXXXX) || exit 1; \
	trap 'rm -f "$$adresar/test_sachy"; rmdir "$$adresar"' EXIT; \
	$(CXX) $(CFLAGS) -I. tests/test_sachy.cpp $(filter-out main.cpp,$(SOURCES)) -o "$$adresar/test_sachy" $(LFLAGS) && \
	"$$adresar/test_sachy"
