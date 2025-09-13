[![Review Assignment Due Date](https://classroom.github.com/assets/deadline-readme-button-22041afd0340ce965d47ae6ef1cefeee28c7c493a6346c4f15d667ab976d596c.svg)](https://classroom.github.com/a/fkrRRp25)



# Modular Shell

This is a modular shell implementation split from a single `shell.c` file into multiple organized modules.

## File Structure

### Header Files
- `shell.h` - Main header with common includes, structures, and function declarations
- `utils.h` - Utility function declarations
- `tokenizer.h` - Tokenizer and parser function declarations
- `builtin.h` - Built-in command function declarations
- `jobs.h` - Job management function declarations
- `pipeline.h` - Pipeline execution function declarations
- `history.h` - Command history function declarations

### Source Files
- `main.c` - Main shell loop and initialization
- `utils.c` - Utility functions (trim, path operations, etc.)
- `tokenizer.c` - Tokenizer and parser implementation
- `builtin.c` - Built-in commands (hop, reveal, echo)
- `jobs.c` - Background job management (activities, ping)
- `pipeline.c` - Pipeline execution and command processing
- `history.c` - Command history management (log command)

### Build System
- `Makefile` - Build configuration for compiling all modules

## Module Organization

### 1. Utils Module (`utils.c/.h`)
- String trimming functions
- Path operations
- Built-in command detection
- String comparison utilities

### 2. Tokenizer Module (`tokenizer.c/.h`)
- Lexical analysis of command input
- Token parsing for different command types
- Grammar parsing for shell commands

### 3. Builtin Module (`builtin.c/.h`)
- `hop` - Directory navigation command
- `reveal` - Directory listing command  
- `echo` - Text output command
- I/O redirection handling for built-ins

### 4. Jobs Module (`jobs.c/.h`)
- Background job management
- `activities` - List running jobs
- `ping` - Send signals to processes
- Job state tracking and cleanup

### 5. Pipeline Module (`pipeline.c/.h`)
- Pipeline execution with pipes
- Command parsing and execution
- Sequential command processing (semicolon separation)
- I/O redirection handling

### 6. History Module (`history.c/.h`)
- Command history storage and retrieval
- `log` - Display, execute, or purge history
- History file management

## Building and Running

### Compile the shell:
```bash
make
```

### Clean build files:
```bash
make clean
```

### Run the shell:
```bash
make run
# or
./shell
```

### Debug build:
```bash
make debug
```

### Release build (optimized):
```bash
make release
```

## Features

The modular shell maintains all the functionality of the original single-file implementation:

- Built-in commands: `hop`, `reveal`, `log`, `activities`, `ping`, `exit`
- Pipeline support with `|`
- I/O redirection with `<`, `>`, `>>`
- Background job execution with `&`
- Sequential command execution with `;`
- Command history with execution capability
- Signal handling and job control

