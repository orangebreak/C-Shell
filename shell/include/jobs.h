#ifndef JOBS_H
#define JOBS_H

#include "shell.h"

/* Job management functions */
int find_job_index_by_pid(pid_t pid);
int add_job(pid_t pid, const char *cmdline);
void remove_job_by_index(int i);
void check_jobs(void);
int launch_background(char *args[], char *input_file, char *output_file, int append_mode, const char *cmdline);
void activities_cmd(void);
void ping_cmd(char *args[]);
int find_job_index_by_jobnum(int jobnum);
int find_most_recent_job_index(void);
const char *job_cmd_name(const char *cmdline);
extern pid_t fg_pgid;

#endif /* JOBS_H */