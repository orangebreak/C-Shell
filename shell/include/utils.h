#ifndef UTILS_H
#define UTILS_H

#include "shell.h"

/* Utility functions */
void trim_inplace(char *s);
void get_path(char * buffer, int size);
int is_builtin(const char *cmd);
int cmpstr(const void *a, const void *b);

#endif /* UTILS_H */