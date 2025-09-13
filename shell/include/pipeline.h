#ifndef PIPELINE_H
#define PIPELINE_H

#include "shell.h"

/* Pipeline and execution functions */
void execute_command(char *args[], char *input_file, char *output_file, int append_mode);
void execute_pipeline(const char *line);
void process_command(char* input);
void process_sequential_commands(char* line);

#endif /* PIPELINE_H */