# Makefile for Phison Mass Production Linux Engine Library

CC ?= gcc
AR ?= ar
CFLAGS ?= -Wall -Wextra -O2 -fPIC -I.
LDFLAGS ?= -shared

SRCS = mass_cnt_command.c mass_controller.c mass_security.c massproduction_dll.c
OBJS = $(SRCS:.c=.o)
TARGET_SO = libmassproduction.so
TARGET_A = libmassproduction.a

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
