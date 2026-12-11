CXX ?= g++
CXXFLAGS ?= -O3 -march=native -std=c++17 -Wall -Wextra -pedantic

SRC = src/instance.cpp src/solution.cpp src/constructive.cpp src/local_search.cpp src/grasp.cpp
HDR = $(wildcard src/*.hpp)

all: vrptwmd checker

vrptwmd: $(SRC) src/main.cpp $(HDR)
	$(CXX) $(CXXFLAGS) -o $@ $(SRC) src/main.cpp

checker: src/instance.cpp src/solution.cpp tools/checker.cpp $(HDR)
	$(CXX) $(CXXFLAGS) -o $@ src/instance.cpp src/solution.cpp tools/checker.cpp

clean:
	rm -f vrptwmd checker

.PHONY: all clean
