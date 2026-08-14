# Makefile for Sorting Tool Linux Command Line Flashing Utility
CXX ?= g++
CXXFLAGS ?= -Wall -Wextra -O2 -std=c++17 -I../sortlibrary_dll -I../massproduction_dll
LDFLAGS ?= -L../sortlibrary_dll -lsortlibrary -L../massproduction_dll -lmassproduction -Wl,-rpath,'$$ORIGIN/../sortlibrary_dll:$$ORIGIN/../massproduction_dll'

TARGET = sorting_tool
SRCS = sorting_tool.cpp
OBJS = $(SRCS:.cpp=.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(OBJS) $(LDFLAGS) -o $@

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean
