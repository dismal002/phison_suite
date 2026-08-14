CXX ?= g++
CXXFLAGS ?= -Wall -Wextra -O2 -std=c++17

TARGET = phison_param_edit
OBJS = ini_parser.o param_config.o cli_ui.o main.o

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $(OBJS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean
