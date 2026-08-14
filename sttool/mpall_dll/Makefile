# Makefile for Phison MPALL / STTOOL Linux Engine Library

CC ?= gcc
AR ?= ar
CFLAGS ?= -Wall -Wextra -O2 -fPIC -I.
LDFLAGS ?= -shared

SRCS = mp_cnt_command.c mp_controller.c mp_security.c mpall_dll.c
OBJS = $(SRCS:.c=.o)
TARGET_SO = libmpall.so
TARGET_A = libmpall.a

all: $(TARGET_SO) $(TARGET_A)

$(TARGET_SO): $(OBJS)
	$(CC) $(LDFLAGS) -o $@ $^

$(TARGET_A): $(OBJS)
	$(AR) rcs $@ $^

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET_SO) $(TARGET_A)

.PHONY: all clean
