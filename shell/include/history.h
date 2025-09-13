#ifndef HISTORY_H
#define HISTORY_H

#include "shell.h"

/* History functions */
void add_to_history(const char* command);
void parse_log(void);
void log_from_args(char *args[]);
void get_history_filepath(char* path_buffer, int size);

#endif /* HISTORY_H */