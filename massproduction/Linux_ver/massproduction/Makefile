CXX ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -O2
INCLUDES = -I.

TARGET = massproduction

SRCS = ini_parser.cpp \
       param_config.cpp \
       phison_scsi.cpp \
       isp_flasher.cpp \
       preformat.cpp \
       idblock_writer.cpp \
       mass_engine.cpp \
       main.cpp

OBJS = $(SRCS:.cpp=.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -o $@ $(OBJS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)
	rm -rf Reports

.PHONY: all clean
