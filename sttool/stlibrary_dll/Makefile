CC ?= gcc
CXX ?= g++
CFLAGS ?= -Wall -Wextra -O2 -fPIC -D_GNU_SOURCE -I. -I../mpall_dll
CXXFLAGS ?= -Wall -Wextra -O2 -std=c++11 -I. -I../mpall_dll
LDFLAGS ?= -shared -L../mpall_dll -lmpall -Wl,-rpath,../mpall_dll

LIB_NAME = libstlibrary.so
LIB_SRCS = st_library.c st_cnt_command.c st_sorting.c st_bch.c st_ini.c st_isp.c
LIB_OBJS = $(LIB_SRCS:.c=.o)

TEST_SRC = test_stlibrary.cpp
TEST_BIN = test_stlibrary

.PHONY: all clean test

all: $(LIB_NAME) $(TEST_BIN)

$(LIB_NAME): $(LIB_OBJS)
	$(CC) $(LDFLAGS) -o $@ $(LIB_OBJS)
	@echo "Successfully built $(LIB_NAME)"

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

$(TEST_BIN): $(TEST_SRC) $(LIB_NAME)
	$(CXX) $(CXXFLAGS) $< -L. -lstlibrary -L../mpall_dll -lmpall -Wl,-rpath,. -Wl,-rpath,../mpall_dll -o $@
	@echo "Successfully built test harness $(TEST_BIN)"

test: $(TEST_BIN)
	./$(TEST_BIN)

clean:
	rm -f $(LIB_OBJS) $(LIB_NAME) $(TEST_BIN)
