CC = gcc
CFLAGS = -Wall -Wextra -O2
TARGET = shell.out
SRCS = shell.c

all: $(TARGET)

$(TARGET): $(SRCS)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRCS)

clean:
	rm -f $(TARGET)

.PHONY: all clean