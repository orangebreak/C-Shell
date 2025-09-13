#ifndef SHELL_H
#define SHELL_H

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <pwd.h>
#include <string.h>
#include <limits.h>
#include <dirent.h>
#include <stdbool.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <errno.h>
#include <ctype.h>
#include <signal.h>

/* Constants */
#define MAX_JOBS 128

/* Global variables */
extern char shell_home_path[PATH_MAX];
extern char prev_wd[PATH_MAX];
extern char *args[2048];

/* Job management structures */
enum job_state { JOB_RUNNING=0, JOB_STOPPED=1 };

struct job {
    int job_num;
    pid_t pid;
    char *cmdline;
    enum job_state state;
};

extern struct job jobs[MAX_JOBS];
extern int job_count;
extern int next_job_num;

/* Token types for parser */
enum token_type {
    name, PIPE, ampersand, semicolon, gthen, lthen,
    ggthen, hop, reveal, log, tilde, period, d_period, dash, end
};

struct token {
    enum token_type type;
    char text[1024];
};

extern const char* src;
extern struct token current_token;

/* Function declarations */

/* Tokenizer functions */
void next_token(void);
int parse_name(void);
int parse_input(void);
int parse_output(void);
int parse_atomic(void);
int parse_cmd_grp(void);
int parse_shell_cmd(void);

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

void add_to_history(const char* command);
void parse_log(void);
void log_from_args(char *args[]);
void get_history_filepath(char* path_buffer, int size);

void echo_from_args(char *args[]);

/* Job management functions */
int find_job_index_by_pid(pid_t pid);
int add_job(pid_t pid, const char *cmdline);
void remove_job_by_index(int i);
void check_jobs(void);
int launch_background(char *args[], char *input_file, char *output_file, int append_mode, const char *cmdline);
void activities_cmd(void);
void ping_cmd(char *args[]);

/* Pipeline and execution functions */
void execute_command(char *args[], char *input_file, char *output_file, int append_mode);
void execute_pipeline(const char *line);
void process_command(char* input);
void process_sequential_commands(char* line);
void run_builtin_redirection(char* command, char *args[], char *input_file, char *output_file, int append_mode);

/* Utility functions */
void trim_inplace(char *s);
void get_path(char * buffer, int size);
int is_builtin(const char *cmd);
int cmpstr(const void *a, const void *b);

#endif /* SHELL_H */