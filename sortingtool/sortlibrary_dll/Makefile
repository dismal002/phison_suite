CC ?= gcc
CXX ?= g++
CFLAGS ?= -Wall -Wextra -O2 -fPIC -D_GNU_SOURCE -I. -I../massproduction_dll
CXXFLAGS ?= -Wall -Wextra -O2 -std=c++11 -I. -I../massproduction_dll
LDFLAGS ?= -shared -L../massproduction_dll -lmassproduction -Wl,-rpath,../massproduction_dll

LIB_NAME = libsortlibrary.so
LIB_SRCS = sort_library.c sort_cnt_command.c sort_sorting.c sort_bch.c sort_ini.c sort_isp.c
LIB_OBJS = $(LIB_SRCS:.c=.o)

TEST_SRC = test_sortlibrary.cpp
TEST_BIN = test_sortlibrary

.PHONY: all clean test

all: $(LIB_NAME) $(TEST_BIN)

$(LIB_NAME): $(LIB_OBJS)
	$(CC) $(LDFLAGS) -o $@ $(LIB_OBJS)
	@echo "Successfully built $(LIB_NAME)"

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

$(TEST_BIN): $(TEST_SRC) $(LIB_NAME)
	$(CXX) $(CXXFLAGS) $< -L. -lsortlibrary -L../massproduction_dll -lmassproduction -Wl,-rpath,. -Wl,-rpath,../massproduction_dll -o $@
	@echo "Successfully built test harness $(TEST_BIN)"

test: $(TEST_BIN)
	./$(TEST_BIN)

clean:
	rm -f $(LIB_OBJS) $(LIB_NAME) $(TEST_BIN)
