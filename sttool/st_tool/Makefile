# Makefile for STTOOL Linux Command Line Flashing Utility
CXX ?= g++
CXXFLAGS ?= -Wall -Wextra -O2 -std=c++17 -I../stlibrary_dll -I../mpall_dll
LDFLAGS ?= -L../stlibrary_dll -lstlibrary -L../mpall_dll -lmpall -Wl,-rpath,'$$ORIGIN/../stlibrary_dll:$$ORIGIN/../mpall_dll'

TARGET = st_tool
SRCS = st_tool.cpp
OBJS = $(SRCS:.cpp=.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(OBJS) $(LDFLAGS) -o $@

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean
