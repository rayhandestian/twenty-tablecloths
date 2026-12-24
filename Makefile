CXX ?= g++
FLAGS = -O3 -march=native -std=c++17 -Wall
BIN = build

all: $(BIN)/search $(BIN)/evolve $(BIN)/seam $(BIN)/active $(BIN)/libcover.so

$(BIN)/search: src/search.cpp src/ils.hpp src/sym.hpp src/polish.hpp src/cover.hpp | $(BIN)
	$(CXX) $(FLAGS) -o $@ $<
$(BIN)/evolve: src/evolve.cpp src/ils.hpp src/sym.hpp src/polish.hpp src/cover.hpp | $(BIN)
	$(CXX) $(FLAGS) -o $@ $<
$(BIN)/seam: src/seam.cpp src/polish.hpp src/cover.hpp | $(BIN)
	$(CXX) $(FLAGS) -o $@ $<
$(BIN)/active: src/active.cpp src/polish.hpp src/cover.hpp | $(BIN)
	$(CXX) $(FLAGS) -o $@ $<
$(BIN)/libcover.so: src/capi.cpp src/cover.hpp | $(BIN)
	$(CXX) $(FLAGS) -shared -fPIC -o $@ $<
$(BIN)/test_%: src/test_%.cpp src/polish.hpp src/cover.hpp | $(BIN)
	$(CXX) $(FLAGS) -o $@ $<
$(BIN):
	mkdir -p $@

verify:
	python3 verify.py

test: all $(BIN)/test_energy $(BIN)/test_polish
	python3 verify.py
	python3 tests/test_verify.py
	python3 tools/compose.py 3 16
	python3 tools/compose.py corner 7
	python3 nineteen/prove.py --cases
	python3 nineteen/recheck.py simple
	node tests/test_page_math.js
	$(BIN)/test_energy
	python3 tests/test_aligned.py $(BIN)/libcover.so
	$(BIN)/test_polish
	python3 tests/test_escape.py
	python3 tests/test_search.py

clean:
	rm -rf $(BIN)

.PHONY: all verify test clean
