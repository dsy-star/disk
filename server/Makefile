CXX := g++
TARGET := myserver
SOURCES := $(wildcard *.cpp)
OBJECTS := $(SOURCES:.cpp=.o)

CXXFLAGS := -std=c++17 -Wall -Wextra -Wpedantic -pthread
CPPFLAGS := $(shell mysql_config --cflags 2>/dev/null)
LDLIBS := $(shell mysql_config --libs 2>/dev/null) -pthread

.PHONY: all clean test

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CXX) $(CXXFLAGS) $^ $(LDLIBS) -o $@

%.o: %.cpp
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

test: tests/protocol_test.cpp packdef.cpp packdef.h
	$(CXX) $(CXXFLAGS) tests/protocol_test.cpp packdef.cpp -o /tmp/netdisk_protocol_test
	/tmp/netdisk_protocol_test

clean:
	rm -f $(OBJECTS) $(TARGET)
