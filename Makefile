CXX ?= g++
CXXFLAGS ?= -O2 -Wall -Wextra -pedantic
CORE := src/train.cpp src/planner.cpp
HEADER := include/train.hpp
APP := build/lastticket
TESTS := build/tests

.PHONY: all run demo test clean
all: $(APP)

build:
	mkdir -p $@

$(APP): $(CORE) src/main.cpp $(HEADER) Makefile | build
	$(CXX) $(CPPFLAGS) -Iinclude $(CXXFLAGS) -std=c++11 $(filter %.cpp,$^) $(LDFLAGS) $(LDLIBS) -o $@

$(TESTS): $(CORE) tests/tests.cpp $(HEADER) Makefile | build
	$(CXX) $(CPPFLAGS) -Iinclude $(CXXFLAGS) -std=c++11 $(filter %.cpp,$^) $(LDFLAGS) $(LDLIBS) -o $@

run: $(APP)
	./$(APP)

demo: $(APP)
	./$(APP) --demo

test: $(TESTS) $(APP)
	./$(TESTS)
	sh tests/restart.sh

clean:
	rm -f $(APP) $(TESTS)
