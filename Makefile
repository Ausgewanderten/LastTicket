CXX ?= g++
CXXFLAGS ?= -O2 -Wall -Wextra -pedantic
CORE := src/train.cpp src/planner.cpp src/storage.cpp
HEADER := include/train.hpp include/storage.hpp include/numbers.hpp
APP := build/lastticket
TESTS := build/tests

.PHONY: all run demo demo-fresh demo-resume test clean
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

demo-fresh: $(APP)
	./$(APP) --demo-fresh

demo-resume: $(APP)
	./$(APP) --demo-resume

test: $(TESTS) $(APP)
	./$(TESTS)
	sh tests/restart.sh

clean:
	rm -f $(APP) $(TESTS)
