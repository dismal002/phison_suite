CXX ?= g++
CC ?= gcc
CXXFLAGS += -O2 -Wall -Wextra -std=c++17 \
            -I./src \
            -I../massproduction/Linux_ver/massproduction \
            -I../sortingtool/sortlibrary_dll \
            -I../sortingtool/sorting_tool \
            -I../sortingtool/massproduction_dll
CFLAGS += -O2 -Wall -Wextra \
          -I../sortingtool/sortlibrary_dll \
          -I../sortingtool/massproduction_dll

SUITE_SRCS = src/main.cpp \
             src/suite_common.cpp \
             src/controller_guard.cpp \
             src/sub_getinfo.cpp \
             src/sub_param.cpp \
             src/sub_sort.cpp \
             src/sub_flash.cpp \
             src/sub_auto.cpp \
             src/interactive_menu.cpp

MASSPRODUCTION_SRCS = ../massproduction/Linux_ver/massproduction/phison_scsi.cpp \
                      ../massproduction/Linux_ver/massproduction/ini_parser.cpp \
                      ../massproduction/Linux_ver/massproduction/param_config.cpp \
                      ../massproduction/Linux_ver/massproduction/isp_flasher.cpp \
                      ../massproduction/Linux_ver/massproduction/idblock_writer.cpp \
                      ../massproduction/Linux_ver/massproduction/preformat.cpp \
                      ../massproduction/Linux_ver/massproduction/mass_engine.cpp

SORTLIB_CSRCS = ../sortingtool/sortlibrary_dll/sort_sorting.c \
                ../sortingtool/sortlibrary_dll/sort_library.c \
                ../sortingtool/sortlibrary_dll/sort_bch.c \
                ../sortingtool/sortlibrary_dll/sort_cnt_command.c \
                ../sortingtool/sortlibrary_dll/sort_ini.c \
                ../sortingtool/sortlibrary_dll/sort_isp.c \
                ../sortingtool/massproduction_dll/mass_cnt_command.c \
                ../sortingtool/massproduction_dll/mass_controller.c \
                ../sortingtool/massproduction_dll/mass_security.c \
                ../sortingtool/massproduction_dll/massproduction_dll.c

SUITE_OBJS          = $(SUITE_SRCS:.cpp=.o)
MASSPRODUCTION_OBJS = $(MASSPRODUCTION_SRCS:.cpp=.o)
SORTLIB_OBJS        = $(SORTLIB_CSRCS:.c=.o)

TARGET = phison_suite

all: $(TARGET)

$(TARGET): $(SUITE_OBJS) $(MASSPRODUCTION_OBJS) $(SORTLIB_OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(SUITE_OBJS) $(MASSPRODUCTION_OBJS) $(SORTLIB_OBJS) $(TARGET)

.PHONY: all clean
