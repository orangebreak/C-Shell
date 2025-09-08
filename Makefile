CC = gcc
CFLAGS = -Wall -Wextra -O2
TARGET = shell.out
SRCS = shell.c

all: $(TARGET)

OBJS = $(SRCS:.c=.o)

$(TARGET): $(SRCS)
    $(CC) $(CFLAGS) -o $(TARGET) $(SRCS)

%.o: src/%.clean
    $(CC) $(CFLAGS) -c -o $@ $<

clean:
    rm -f $(TARGET)

.PHONY: all clean