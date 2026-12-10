# Builds both programs and the tests. Run `make` to build, `make test` to build and run every test.
CXX = clang++
CXXFLAGS = -std=c++17 -Wall -Wextra -Wpedantic

CORE = src/incident_desk.cpp src/device_index.cpp src/network_map.cpp src/text_algorithms.cpp
STORAGE = src/incident_storage.cpp
HEADERS = $(wildcard src/*.h)

TESTS = build/core_tests build/terminal_tests build/dashboard_tests

all: build/cyber_incident_desk build/incident_dashboard $(TESTS)

build/cyber_incident_desk: src/main.cpp $(CORE) $(STORAGE) $(HEADERS)
	@mkdir -p build
	$(CXX) $(CXXFLAGS) src/main.cpp $(CORE) $(STORAGE) -o $@

build/incident_dashboard: src/dashboard.cpp src/web_server.cpp $(CORE) $(STORAGE) $(HEADERS)
	@mkdir -p build
	$(CXX) $(CXXFLAGS) src/dashboard.cpp src/web_server.cpp $(CORE) $(STORAGE) -o $@

build/core_tests: tests/core_tests.cpp $(CORE) $(HEADERS)
	@mkdir -p build
	$(CXX) $(CXXFLAGS) tests/core_tests.cpp $(CORE) -o $@

# These two run the real programs in temporary folders and check what they print, save, and serve.
build/terminal_tests: tests/terminal_tests.cpp tests/test_support.h
	@mkdir -p build
	$(CXX) $(CXXFLAGS) tests/terminal_tests.cpp -o $@

build/dashboard_tests: tests/dashboard_tests.cpp tests/test_support.h
	@mkdir -p build
	$(CXX) $(CXXFLAGS) tests/dashboard_tests.cpp -o $@

test: all
	./build/core_tests
	./build/terminal_tests ./build/cyber_incident_desk
	./build/dashboard_tests ./build/incident_dashboard

clean:
	rm -f build/cyber_incident_desk build/incident_dashboard $(TESTS)

.PHONY: all test clean
