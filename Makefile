# Build the Mars Rover project.
#   make         -> build the program (needs raylib installed)
#   make test    -> build and run the console tests (NO raylib needed)
# Windows (w64devkit / raylib installer): use build.bat instead.
RAYLIB ?= /usr/local
CXX    ?= g++
CXXFLAGS = -std=c++11 -Wall -Wextra -O2

UNAME := $(shell uname -s)
ifeq ($(UNAME),Darwin)
  LIBS = -lraylib -framework OpenGL -framework Cocoa -framework IOKit -framework CoreVideo
else
  LIBS = -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
endif

MarsRover: $(wildcard src/*.cpp) $(wildcard src/*.h)
	$(CXX) $(CXXFLAGS) src/*.cpp -Isrc -I$(RAYLIB)/include -L$(RAYLIB)/lib $(LIBS) -o MarsRover

test: tests/test_structures.cpp tests/test_algorithms.cpp $(wildcard src/*.h)
	$(CXX) $(CXXFLAGS) tests/test_structures.cpp -o test_structures && ./test_structures
	$(CXX) $(CXXFLAGS) tests/test_algorithms.cpp -o test_algorithms && ./test_algorithms

clean:
	rm -f MarsRover test_structures test_algorithms
