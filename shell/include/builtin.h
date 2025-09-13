#ifndef BUILTIN_H
#define BUILTIN_H

#include "shell.h"

/* Builtin command functions */
void hop_home(void);
void hop_parent(void);
void hop_prev(void);
void hop_to(const char* path);
void parse_hop(void);
void hop_from_args(char *args[]);

int reveal_cmd(const char* path, bool flag_a, bool flag_l);
void parse_reveal(void);
void reveal_from_args(char *args[]);

void echo_from_args(char *args[]);
void run_builtin_redirection(char* command, char *args[], char *input_file, char *output_file, int append_mode);

#endif /* BUILTIN_H */