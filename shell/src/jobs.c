#include "jobs.h"
#include "builtin.h"

/* Global job management variables */
struct job jobs[MAX_JOBS];
int job_count = 0;
int next_job_num = 1;
pid_t fg_pgid = 0;





/* find job index by job number; returns -1 if not found */
int find_job_index_by_jobnum(int jobnum) {
    for (int i = 0; i < job_count; ++i) {
        if (jobs[i].job_num == jobnum) return i;
    }
    return -1;
}

/* return index of most recent job (largest job_num), -1 if none */
int find_most_recent_job_index(void) {
    if (job_count == 0) return -1;
    int best = 0;
    for (int i = 1; i < job_count; ++i) {
        if (jobs[i].job_num > jobs[best].job_num) best = i;
    }
    return best;
}



/* return the index in jobs[] for the given child pid, or -1 if not found */
int find_job_index_by_pid(pid_t pid) {
    if (pid <= 0) return -1;
    for (int i = 0; i < job_count; ++i) {
        if (jobs[i].pid == pid) return i;
    }
    return -1;
}

/* add job to table, returns 0 on success, -1 on failure */
int add_job(pid_t pid, const char *cmdline) {
    if (job_count >= MAX_JOBS) return -1;
    jobs[job_count].job_num = next_job_num++;
    jobs[job_count].pid = pid;
    jobs[job_count].cmdline = strdup(cmdline ? cmdline : "");
    jobs[job_count].state = JOB_RUNNING;
    job_count++;
    return job_count - 1;
}

/* remove job at index i (0 <= i < job_count) */
void remove_job_by_index(int i) {
    if (i < 0 || i >= job_count) return;
    free(jobs[i].cmdline);
    for (int j = i; j + 1 < job_count; ++j) {
        jobs[j] = jobs[j+1];
    }
    job_count--;
}

/* check background jobs for completion; call before printing prompt */
void check_jobs(void) {
    for (int i = 0; i < job_count; ++i) {
        int status;
        pid_t r = waitpid(jobs[i].pid, &status, WNOHANG);
        if (r == 0) {
            /* still running */
            continue;
        } else if (r == -1) {
            /* error (maybe no such process) -> remove job */
            printf("%s with pid %d exited abnormally\n",
                jobs[i].cmdline ? jobs[i].cmdline : "job", (int)jobs[i].pid);
            remove_job_by_index(i);
            i--; // adjust index
        } else {
            /* child exited */
            if (WIFEXITED(status)) {
                printf("%s with pid %d exited normally\n",
                       jobs[i].cmdline ? jobs[i].cmdline : "job", jobs[i].pid);
            } else {
                printf("%s with pid %d exited abnormally\n",
                       jobs[i].cmdline ? jobs[i].cmdline : "job", jobs[i].pid);
            }
            fflush(stdout);
            remove_job_by_index(i);
            i--; /* adjust index after removal */
        }
    }
}


int launch_background(char *args[], char *input_file, char *output_file, int append_mode, const char *cmdline) {
    if (args == NULL || args[0] == NULL) return -1;

    pid_t pid = fork();
    if (pid < 0) {
        perror("fork failed");
        return -1;
    }

    if (pid == 0) {
        /* child */
        /* restore default signals for the child */
        signal(SIGINT, SIG_DFL);
        signal(SIGTSTP, SIG_DFL);
        signal(SIGQUIT, SIG_DFL);

        /* make child leader of new pg (avoid race by doing it in child) */
        if (setpgid(0, 0) < 0) {
            /* ignore errors - best-effort */
        }

        /* 1) disconnect stdin so background jobs cannot read from the terminal */
        int devnull = open("/dev/null", O_RDONLY);
        if (devnull >= 0) {
            dup2(devnull, STDIN_FILENO);
            close(devnull);
        }

        /* 2) apply input redirection (if requested) */
        if (input_file != NULL) {
            int in_fd = open(input_file, O_RDONLY);
            if (in_fd < 0) {
                printf("No such file or directory\n");
                fflush(stdout);
                _exit(1);
            }
            if (dup2(in_fd, STDIN_FILENO) < 0) {
                perror("dup2");
                close(in_fd);
                _exit(1);
            }
            close(in_fd);
        }

        /* 3) apply output redirection (if requested) */
        if (output_file != NULL) {
            int flags = O_WRONLY | O_CREAT | (append_mode ? O_APPEND : O_TRUNC);
            int out_fd = open(output_file, flags, 0644);
            if (out_fd < 0) {
                printf("Unable to create file for writing\n");
                fflush(stdout);
                _exit(1);
            }
            if (dup2(out_fd, STDOUT_FILENO) < 0) {
                perror("dup2");
                close(out_fd);
                _exit(1);
            }
            close(out_fd);
        }

        if (is_builtin(args[0])) {
            run_builtin_redirection(NULL, args, NULL, NULL, 0);
            _exit(0);
        }

        execvp(args[0], args);
        printf("Command not found!\n");
        fflush(stdout);
        _exit(127);
    } else {
        /* parent: record job and print job info */
        setpgid(pid, pid); // best-effort; parent puts child in its own pg
        int idx = add_job(pid, cmdline ? cmdline : args[0]);
        if (idx < 0) {
            /* unable to add job, but we still don't wait */
            printf("[%d] %d\n", next_job_num - 1, (int)pid);
            fflush(stdout);
            return 0; /* started but couldn't save */
        } else {
            printf("[%d] %d\n", jobs[idx].job_num, jobs[idx].pid);
        }

        fflush(stdout);
        return 0;
    }
}


const char *job_cmd_name(const char *cmdline) {
    static char buf[1024];
    if (!cmdline || cmdline[0] == '\0') { buf[0] = '\0'; return buf; }
    // copy up to first whitespace
    size_t i = 0;
    while (cmdline[i] != '\0' && !isspace((unsigned char)cmdline[i]) && i + 1 < sizeof(buf)) {
        buf[i] = cmdline[i];
        i++;
    }
    buf[i] = '\0';
    return buf;
}

/* comparator for qsort: compare two job pointers by command name lexicographically */
static int job_ptr_cmp(const void *a, const void *b) {
    const struct job * const *pa = (const struct job * const *)a;
    const struct job * const *pb = (const struct job * const *)b;
    const char *na = job_cmd_name((*pa)->cmdline);
    const char *nb = job_cmd_name((*pb)->cmdline);
    return strcmp(na, nb);
}

/* activities_cmd: prune terminated jobs, sort remaining by command name,
   print in required format: [pid] : command_name - State  */
void activities_cmd(void) {
    if (job_count == 0) {
        // nothing to print
        return;
    }

    for (int i = 0; i < job_count; ++i) {
        int status;
        pid_t r = waitpid(jobs[i].pid, &status, WNOHANG);
        if (r == 0) {
            // still running / no status change
            continue;
        } else if (r == -1) {
            // treat as terminated/invalid -> remove job
            // we will print nothing here; check_jobs() normally notifies
            remove_job_by_index(i);
            i--; // adjust index after removal
            continue;
        } else {
            // got a status for this pid (r == jobs[i].pid)
            if (WIFEXITED(status) || WIFSIGNALED(status)) {
                // job finished -> remove from list
                remove_job_by_index(i);
                i--; // adjust index after removal
                continue;
            } else if (WIFSTOPPED(status)) {
                // child's state changed to stopped; mark it stopped
                jobs[i].state = JOB_STOPPED;
                // keep it in job list (will be printed as stopped)
            } else if (WIFCONTINUED(status)) {
                // resumed
                jobs[i].state = JOB_RUNNING;
            } else {
                // no change we care about; continue
            }
        }
    }

    if (job_count == 0) return; // after pruning nothing left

 
    struct job *ptrs[MAX_JOBS];
    int n = job_count;
    for (int i = 0; i < n; ++i) ptrs[i] = &jobs[i];

    
    qsort(ptrs, n, sizeof(ptrs[0]), job_ptr_cmp);

   
    for (int i = 0; i < n; ++i) {
        const char *cmdname = job_cmd_name(ptrs[i]->cmdline);
        if (cmdname[0] == '\0') {
            // fallback: if empty, print entire cmdline or "job"
            if (ptrs[i]->cmdline && ptrs[i]->cmdline[0] != '\0') {
                // extract first token fallback
                const char *s = ptrs[i]->cmdline;
                // if there's whitespace, show up to it; otherwise whole string
                char tmp[1024];
                size_t j = 0;
                while (*s && !isspace((unsigned char)*s) && j + 1 < sizeof(tmp)) tmp[j++] = *s++;
                tmp[j] = '\0';
                printf("[%d] : %s - %s\n", (int)ptrs[i]->pid, tmp,
                       (ptrs[i]->state == JOB_RUNNING) ? "Running" : "Stopped");
            } else {
                printf("[%d] : %s - %s\n", (int)ptrs[i]->pid, "job",
                       (ptrs[i]->state == JOB_RUNNING) ? "Running" : "Stopped");
            }
        } else {
            printf("[%d] : %s - %s\n", (int)ptrs[i]->pid, cmdname,
                   (ptrs[i]->state == JOB_RUNNING) ? "Running" : "Stopped");
        }
    }
    fflush(stdout);
}

void ping_cmd(char *args[]) {
    if (!args || !args[1] || !args[2]) {
        printf("Invalid syntax!\n");
        fflush(stdout);
        return;
    }

    char *endptr = NULL;
    long pid_val = strtol(args[1], &endptr, 10);
    if (*endptr != '\0') {
        printf("Invalid syntax!\n");
        fflush(stdout);
        return;
    }

    long sig_val = strtol(args[2], &endptr, 10);
    if (*endptr != '\0') {
        printf("Invalid syntax!\n");
        fflush(stdout);
        return;
    }

    int actual_sig = (int)(sig_val % 32);
    if (actual_sig < 0) actual_sig += 32;

    pid_t target = (pid_t)pid_val;

    errno = 0;
    if (kill(target, actual_sig) == 0) {
        printf("Sent signal %ld to process with pid %ld\n", sig_val, pid_val);
        fflush(stdout);

        /* Immediately update job table if we track this pid */
        int idx = find_job_index_by_pid(target);
        if (idx >= 0) {
            if (actual_sig == SIGSTOP || actual_sig == SIGTSTP) {
                jobs[idx].state = JOB_STOPPED;
            } else if (actual_sig == SIGCONT) {
                jobs[idx].state = JOB_RUNNING;
            }
        }

        return;
    }

    /* If kill failed, check errno */
    if (errno == ESRCH) {
        printf("No such process found\n");
        fflush(stdout);
        return;
    }

    /* Try sending to process group (negative pid) as a fallback */
    errno = 0;
    if (kill(-target, actual_sig) == 0) {
        printf("Sent signal %ld to process with pid %ld\n", sig_val, pid_val);
        fflush(stdout);
        int idx = find_job_index_by_pid(target);
        if (idx >= 0) {
            if (actual_sig == SIGSTOP || actual_sig == SIGTSTP) {
                jobs[idx].state = JOB_STOPPED;
            } else if (actual_sig == SIGCONT) {
                jobs[idx].state = JOB_RUNNING;
            }
        }
        return;
    }

    if (errno == ESRCH) {
        printf("No such process found\n");
    } else {
        printf("Failed to send signal: %s\n", strerror(errno));
    }
    fflush(stdout);
}