CC = gcc
CFLAGS = -Wall -Wextra -O2
TARGET = phison_getinfo
SRCS = phison_getinfo.c phison_vendor.c phison_usb_sysfs.c
OBJS = $(SRCS:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean
