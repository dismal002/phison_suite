CXX ?= g++
CC ?= gcc
CXXFLAGS += -O2 -Wall -Wextra -std=c++17 -I./src -I../mpall/Linux_ver/mpall -I../mpall/Linux_ver/idblk -I../sttool/stlibrary_dll -I../sttool/st_tool -I../sttool/mpall_dll
CFLAGS += -O2 -Wall -Wextra -I../sttool/stlibrary_dll -I../sttool/mpall_dll

SUITE_SRCS = src/main.cpp \
             src/suite_common.cpp \
             src/controller_guard.cpp \
             src/sub_getinfo.cpp \
             src/sub_param.cpp \
             src/sub_sort.cpp \
             src/sub_flash.cpp \
             src/sub_auto.cpp \
             src/interactive_menu.cpp

MPALL_SRCS = ../mpall/Linux_ver/mpall/phison_scsi.cpp \
             ../mpall/Linux_ver/mpall/ini_parser.cpp \
             ../mpall/Linux_ver/mpall/param_config.cpp \
             ../mpall/Linux_ver/mpall/isp_flasher.cpp \
             ../mpall/Linux_ver/mpall/idblock_writer.cpp \
             ../mpall/Linux_ver/mpall/preformat.cpp \
             ../mpall/Linux_ver/mpall/mp_engine.cpp \
             ../mpall/Linux_ver/idblk/chip_timing.cpp

STLIB_CSRCS = ../sttool/stlibrary_dll/st_sorting.c \
              ../sttool/stlibrary_dll/st_library.c \
              ../sttool/stlibrary_dll/st_bch.c \
              ../sttool/stlibrary_dll/st_cnt_command.c \
              ../sttool/stlibrary_dll/st_ini.c \
              ../sttool/stlibrary_dll/st_isp.c \
              ../sttool/mpall_dll/mp_cnt_command.c \
              ../sttool/mpall_dll/mp_controller.c \
              ../sttool/mpall_dll/mp_security.c \
              ../sttool/mpall_dll/mpall_dll.c

SUITE_OBJS = $(SUITE_SRCS:.cpp=.o)
MPALL_OBJS = $(MPALL_SRCS:.cpp=.o)
STLIB_OBJS = $(STLIB_CSRCS:.c=.o)

TARGET = phison_suite

all: $(TARGET)

$(TARGET): $(SUITE_OBJS) $(MPALL_OBJS) $(STLIB_OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(SUITE_OBJS) $(MPALL_OBJS) $(STLIB_OBJS) $(TARGET)

.PHONY: all clean
