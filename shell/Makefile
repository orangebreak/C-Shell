# Makefile for modular shell

# Compiler and flags
CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -g -Iinclude

# Target executable
TARGET = shell.out

# Object files
OBJS = main.o utils.o tokenizer.o builtin.o jobs.o pipeline.o history.o fg_bg.o

# Header dependencies
HEADERS = include/shell.h include/utils.h include/tokenizer.h include/builtin.h include/jobs.h include/pipeline.h include/history.h include/fg_bg.h

# Default target
all: $(TARGET)

# Link object files to create executable
$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS)

# Compile main.c
main.o: src/main.c $(HEADERS)
	$(CC) $(CFLAGS) -c src/main.c

# Compile utils.c
utils.o: src/utils.c include/utils.h include/shell.h
	$(CC) $(CFLAGS) -c src/utils.c

# Compile tokenizer.c
tokenizer.o: src/tokenizer.c include/tokenizer.h include/shell.h
	$(CC) $(CFLAGS) -c src/tokenizer.c

# Compile builtin.c
builtin.o: src/builtin.c include/builtin.h include/shell.h include/tokenizer.h include/history.h include/jobs.h
	$(CC) $(CFLAGS) -c src/builtin.c

# Compile jobs.c
jobs.o: src/jobs.c include/jobs.h include/shell.h include/builtin.h
	$(CC) $(CFLAGS) -c src/jobs.c

# Compile pipeline.c
pipeline.o: src/pipeline.c include/pipeline.h include/shell.h include/builtin.h include/jobs.h include/history.h
	$(CC) $(CFLAGS) -c src/pipeline.c

# Compile history.c
history.o: src/history.c include/history.h include/shell.h include/tokenizer.h include/pipeline.h
	$(CC) $(CFLAGS) -c src/history.c

# Compile fg_bg.c
fg_bg.o: src/fg_bg.c include/fg_bg.h include/shell.h include/builtin.h include/jobs.h
	$(CC) $(CFLAGS) -c src/fg_bg.c

# Clean up object files and executable
clean:
	rm -f $(OBJS) $(TARGET)

# Clean and rebuild
rebuild: clean all

# Install (optional - copy to a directory in PATH)
install: $(TARGET)
	cp $(TARGET) /usr/local/bin/

# Uninstall
uninstall:
	rm -f /usr/local/bin/$(TARGET)

# Run the shell
run: $(TARGET)
	./$(TARGET)

# Debug version with additional flags
debug: CFLAGS += -DDEBUG -O0
debug: $(TARGET)

# Release version with optimization
release: CFLAGS += -O2 -DNDEBUG
release: clean $(TARGET)

.PHONY: all clean rebuild install uninstall run debug release