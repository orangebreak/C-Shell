#ifndef TOKENIZER_H
#define TOKENIZER_H

#include "shell.h"

/* Tokenizer functions */
void next_token(void);
int parse_name(void);
int parse_input(void);
int parse_output(void);
int parse_atomic(void);
int parse_cmd_grp(void);
int parse_shell_cmd(void);

#endif /* TOKENIZER_H */