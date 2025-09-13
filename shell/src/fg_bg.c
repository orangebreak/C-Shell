#include "jobs.h"
#include <termios.h>
#include <sys/wait.h>




void bg_cmd(char *args[]) {
    int idx = -1;
    if (!args || !args[1]) {
        idx = find_most_recent_job_index();
        if (idx < 0) { printf("No such job\n"); fflush(stdout); return; }
    } else {
        int jnum = atoi(args[1]);
        if (jnum <= 0) { printf("No such job\n"); fflush(stdout); return; }
        idx = find_job_index_by_jobnum(jnum);
        if (idx < 0) { printf("No such job\n"); fflush(stdout); return; }
    }

    if (jobs[idx].state == JOB_RUNNING) {
        printf("Job already running\n");
        fflush(stdout);
        return;
    }

    pid_t pgid = jobs[idx].pid; /* we use pid as pgid when we setpgid earlier */
    /* send SIGCONT to process group */
    if (kill(-pgid, SIGCONT) < 0) {
        if (errno == ESRCH) {
            printf("No such job\n");
        } else {
            printf("Failed to resume job: %s\n", strerror(errno));
        }
        fflush(stdout);
        return;
    }

    jobs[idx].state = JOB_RUNNING;
    const char *name = job_cmd_name(jobs[idx].cmdline);
    printf("[%d] %s &\n", jobs[idx].job_num, name);
    fflush(stdout);
}

void fg_cmd(char *args[]) {
    int idx = -1;
    if (!args || !args[1]) {
        idx = find_most_recent_job_index();
        if (idx < 0) { printf("No such job\n"); fflush(stdout); return; }
    } else {
        int jnum = atoi(args[1]);
        if (jnum <= 0) { printf("No such job\n"); fflush(stdout); return; }
        idx = find_job_index_by_jobnum(jnum);
        if (idx < 0) { printf("No such job\n"); fflush(stdout); return; }
    }

    pid_t pid = jobs[idx].pid;
    pid_t pgid = pid;

    /* print the entire command as required */
    printf("%s\n", jobs[idx].cmdline ? jobs[idx].cmdline : "");
    fflush(stdout);

    /* ensure child is in its process group (best-effort) */
    if (setpgid(pid, pid) < 0) {
        /* ignore - may fail if already set */
    }

    /* give terminal to the job's process group */
    tcsetpgrp(STDIN_FILENO, pgid);

    /* if stopped, send SIGCONT to the group */
    if (jobs[idx].state == JOB_STOPPED) {
        if (kill(-pgid, SIGCONT) < 0) {
            if (errno == ESRCH) {
                printf("No such job\n");
                fflush(stdout);
                tcsetpgrp(STDIN_FILENO, getpgrp()); /* take terminal back */
                return;
            }
        }
    }

    /* wait for the job to terminate or stop again */
    fg_pgid = pgid;
    int status;
    pid_t r = waitpid(pid, &status, WUNTRACED);

    /* take terminal back */
    tcsetpgrp(STDIN_FILENO, getpgrp());
    fg_pgid = 0;

    if (r == -1) {
        /* waitpid error: remove job if gone */
        int j = find_job_index_by_pid(pid);
        if (j >= 0) remove_job_by_index(j);
        fflush(stdout);
        return;
    }

    if (WIFSTOPPED(status)) {
        /* move to job list as stopped (if not already present) */
        int j = find_job_index_by_pid(pid);
        if (j < 0) {
            j = add_job(pid, jobs[idx].cmdline ? jobs[idx].cmdline : "");
            if (j >= 0) jobs[j].state = JOB_STOPPED;
        } else {
            jobs[j].state = JOB_STOPPED;
        }
        printf("\n[%d] Stopped %s\n", (j >= 0 ? jobs[j].job_num : next_job_num-1),
               (j >= 0 ? jobs[j].cmdline : jobs[idx].cmdline));
        fflush(stdout);
    } else {
        /* finished: remove from job table if tracked */
        int j = find_job_index_by_pid(pid);
        if (j >= 0) {
            remove_job_by_index(j);
        }
        /* nothing to print here; check_jobs or existing code prints exit messages */
    }
}
