#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>    // For fork, execvp, dup2, close
#include <sys/types.h>
#include <pwd.h>
#include <string.h>
#include <limits.h>
#include <dirent.h>
#include <stdbool.h>
#include <sys/wait.h>
#include <fcntl.h>    // For open() and its flags like O_RDONLY
#include <errno.h>
#include <ctype.h>
#include <signal.h>




#define MAX_JOBS 128
enum job_state { JOB_RUNNING=0, JOB_STOPPED=1 };

struct job {
    int job_num;
    pid_t pid;
    char *cmdline;   // strdup'd printable commandline
    enum job_state state;
};

static struct job jobs[MAX_JOBS];
static int job_count = 0;
static int next_job_num = 1;




static void trim_inplace(char *s) {
    if (!s) return;
    // trim leading
    char *p = s;
    while (*p && isspace((unsigned char)*p)) p++;
    if (p != s) memmove(s, p, strlen(p) + 1);

    // trim trailing (also remove CR/LF and other non-printable trailing chars)
    int len = (int)strlen(s);
    while (len > 0 && (unsigned char)s[len-1] <= 32) {
        s[--len] = '\0';
    }
}




void execute_pipeline(const char *line);



void process_command(char* input);
char *args[2048];

void get_path(char * buffer, int size) {
    getcwd(buffer, size);
}

// llm generated code
enum token_type {
    name, PIPE, ampersand, semicolon, gthen, lthen,
    ggthen, hop, reveal, log, tilde, period, d_period, dash, end
} ;

struct token {
    enum token_type type;
    char text[1024];
};

const char* src;
struct token current_token;


void next_token() {
    
    while (*src == ' ' || *src == '\t' || *src == '\n' || *src == '\r') src++;

    if (*src == '\0') { current_token.type = end; return;}
    
    if (*src == '>' && *(src+1) == '>') {
        current_token.type = ggthen;
        strcpy(current_token.text, ">>");
        src += 2;
        return;
    }
    if (*src == '>') {
        current_token.type = gthen; 
        strcpy(current_token.text, ">");
        src++;
        return;
    } if (*src == '<') {
        current_token.type = lthen;
        strcpy(current_token.text, "<");
        src++;
        return;
    } if (*src == '|') {
        current_token.type = PIPE;
        strcpy(current_token.text, "|");
        src++;
        return;
    } if (*src == '&') {
        current_token.type = ampersand;
        strcpy(current_token.text, "&");
        src++;
        return;
    } if (*src == ';') {
        current_token.type = semicolon;
        strcpy(current_token.text, ";");
        src++;
        return;
    } 

    if (*src == '~') {
        current_token.type = tilde;
        strcpy(current_token.text, "~");
        src++;
        return;
    } if (*src == '-') {
        char next_char = *(src + 1);
        if (next_char == ' ' || next_char == '\t' || next_char == '\n' || next_char == '\r' || next_char == '\0') {
            current_token.type = dash;
            strncpy(current_token.text, "-", sizeof(current_token.text)-1);
            src++;
            return;
        }
    }

    char buffer[256]; int i = 0;
    while (*src && *src != ' ' && *src != '\t' && *src != '\n' 
    && *src != '\r' && *src != '|' && *src != ';' && *src != '>' 
    && *src != '<' && *src != '&') {
        buffer[i++] = *src++;
    }
    buffer[i] = '\0';
    if (i > 0) {
        current_token.type = name;
        strcpy(current_token.text, buffer);

        if (strcmp(buffer, "hop") == 0) {
            current_token.type = hop;
            strcpy(current_token.text, "hop");
            return;
        }

        if (strcmp(buffer, "reveal") == 0) {
            current_token.type = reveal;
            strcpy(current_token.text, "reveal");
            return;
        }

        if (strcmp(buffer, "log") == 0) {
            current_token.type = log;
            strcpy(current_token.text, "log");
            return;
        }
        
        return;
    }


    current_token.type = end;
}


int parse_name() {
    if (current_token.type != name) return 0;
    next_token();
    return 1;
}

int parse_input() {
    if (current_token.type != lthen) return 0;
    next_token();
    return parse_name();
}


int parse_output() {
    if (current_token.type != gthen && current_token.type != ggthen) return 0;
    next_token();
    return parse_name();
}

int parse_atomic() {
    if (!parse_name()) return 0;
    while (1) {
        if (current_token.type == name) {next_token(); continue;}
        if (parse_input()) continue;
        if (parse_output()) continue;
        break;
    }
    return 1;
}

int parse_cmd_grp() {
    if (!parse_atomic()) return 0;
    while (current_token.type == PIPE) {
        next_token();
        if (!parse_atomic()) return 0;
    }
    return 1;
}

int parse_shell_cmd() {
    if (!parse_cmd_grp()) return 0;

    while (current_token.type == semicolon) {   // only semicolons continue groups
        next_token();
        if (!parse_cmd_grp()) return 0;
    }

    while (current_token.type == ampersand) {   // handle & followed by cmd_group
        next_token();
        if (current_token.type == end) return 1; // final & at end is okay
        if (!parse_cmd_grp()) return 0;
    }

    return 1;
}
// llm generated code ends


// llm generated code starts
char shell_home_path[PATH_MAX];
char prev_wd[PATH_MAX] = "";

void hop_home() {
    if (chdir(shell_home_path) != 0) {
        perror("hop failed.\n");
    }
}

void hop_parent() {
    char temp[PATH_MAX];
    get_path(temp, sizeof(temp));
    if (chdir("..") != 0) {
        perror("hop failed.\n");
    } else {
        strcpy(prev_wd, temp);
    }
}

void hop_prev() {
    if (strlen(prev_wd) == 0) {
        return;
    }

    char temp[PATH_MAX];
    getcwd(temp, sizeof(temp));
    if (chdir(prev_wd) != 0) {
        perror("hop failed.\n");
    }
    strcpy(prev_wd, temp);
}

void hop_to(const char* path) {
    char temp[PATH_MAX];
    getcwd(temp, sizeof(temp));
    if (chdir(path) != 0) {
        printf("No such directory!\n");
    } else {
        strcpy(prev_wd, temp);
    }
}


void parse_hop() {
    next_token();

    if (current_token.type == end || current_token.type == semicolon) {
        hop_home();
        return;
    }

    while (current_token.type != end && current_token.type != semicolon) {
        if (current_token.type == tilde) {
            hop_home();
        } 
        // else if (current_token.type == d_period) {
        //     hop_parent();
        // } 
        else if (current_token.type == dash) {
            hop_prev();
        } else if (current_token.type == name) {
            hop_to(current_token.text);
        } else {
            printf("invalid hop argument: %s\n", current_token.text);
            break;
        }
        next_token();
    }

    
}
// llm generated code ends


int cmpstr(const void *a, const void *b) {
    return strcmp(*(const char **)a, *(const char **)b);
}


int reveal_cmd(const char* path, bool flag_a, bool flag_l) {
    DIR *dir = opendir(path);
    if (dir == NULL) {
        printf("No such directory!\n");
        return 1;
    }

    struct dirent *entry;

    char* file_list[1024];
    int count = 0;

    while ((entry = readdir(dir)) != NULL && count < 1024) {
        if (!flag_a && entry->d_name[0] == '.') {
            continue; // skip hidden files if -a is not set
        }
        file_list[count++] = strdup(entry->d_name);
    }
    closedir(dir);

    qsort(file_list, count, sizeof(char*), cmpstr);
    
    // Second, decide how to print the collected entries.
    for (int i = 0; i < count; i++) {
        if (flag_l) {
            printf("%s\n", file_list[i]); 
        } else {
            printf("%s ", file_list[i]); 
        }
        free(file_list[i]); // Free the duplicated string
    }

    if (!flag_l && count > 0) {
        printf("\n");
    }
    
    return 0;
}

void parse_reveal() {
    next_token(); 

    bool a_flag = false;
    bool l_flag = false;
    const char* path_arg = "."; 

    while (current_token.type == name && current_token.text[0] == '-') {
        for (int i = 1; current_token.text[i] != '\0'; i++) {
            char flag_char = current_token.text[i];
            if (flag_char == 'a') {
                a_flag = true;
            } else if (flag_char == 'l') {
                l_flag = true;
            } else {
                printf("reveal: invalid option -- '%c'\n", flag_char);
                // Skip the rest of the command on error
                while(current_token.type != end && current_token.type != semicolon) next_token();
                return;
            }
        }
        next_token(); 
    }

    if (current_token.type != end && current_token.type != semicolon) {
        if (current_token.type == tilde) {
            path_arg = shell_home_path;
        } else if (current_token.type == period) {
            path_arg = ".";
        } else if (current_token.type == d_period) {
            path_arg = "..";
        } else if (current_token.type == dash) {
            if (strcmp(prev_wd, "") != 0)
                path_arg = prev_wd;
            else 
                path_arg = NULL;
        }
        else {
            path_arg = current_token.text;
        }
        
        next_token(); 
        
    }
    
    if (current_token.type != end && current_token.type != semicolon) {
        printf("reveal: Invalid Syntax!\n");
        return;
    }

    reveal_cmd(path_arg, a_flag, l_flag);
}











void execute_command(char *args[], char *input_file, char *output_file, int append_mode) {
    if (args[0] == NULL) {
        return;
    }

    pid_t pid = fork();

    if (pid < 0) {
        perror("fork failed.");
        exit(1);
    } else if (pid == 0) {
        signal(SIGINT, SIG_DFL);
        signal(SIGTSTP, SIG_DFL);
        signal(SIGQUIT, SIG_DFL);

        // child: handle input redirection if requested
        if (input_file != NULL) {
            int in_fd = open(input_file, O_RDONLY);
            
            if (in_fd < 0) {
                printf("No such file or directory\n");
                fflush(stdout);
                exit(1);
            }

            if (dup2(in_fd, STDIN_FILENO) < 0) {
                perror("dup2");
                close(in_fd);
                exit(1);
            }
            close(in_fd);
        }

        if (output_file != NULL) {
            int flags = O_WRONLY | O_CREAT | (append_mode ? O_APPEND : O_TRUNC);
            int out_fd = open(output_file, flags, 0644);
            if (out_fd < 0) {
                printf("Unable to create file for writing\n");
                fflush(stdout);
                exit(1);
            }
            if (dup2(out_fd, STDOUT_FILENO) < 0) {
                // Unexpected: dup2 should succeed for valid out_fd, but check anyway
                perror("dup2");
                close(out_fd);
                exit(1);
            }
            close(out_fd);
        }
        if (execvp(args[0], args) < 0) {
            printf("Command not found!\n");
            fflush(stdout);
            exit(1);
        }
    } else {
        wait(NULL);
    }

}











void get_history_filepath(char* path_buffer, int size) {
    const char* home_dir = getenv("HOME");
    if (home_dir) {
        snprintf(path_buffer, size, "%s/.myshell_history", home_dir);
    } else {
        snprintf(path_buffer, size, ".myshell_history"); // Fallback
    }
}


void add_to_history(const char* command) {

    char command_copy[1024];
    strncpy(command_copy, command, sizeof(command_copy) - 1);
    command_copy[sizeof(command_copy) - 1] = '\0';
    

    trim_inplace(command_copy);

  
    char parse_copy[1024];
    strcpy(parse_copy, command_copy);


    char* saveptr_semicolon;
    char* saveptr_pipe;

 
    char* sequential_command = strtok_r(parse_copy, ";", &saveptr_semicolon);
    while (sequential_command != NULL) {
        
      
        char* pipe_command = strtok_r(sequential_command, "|", &saveptr_pipe);
        while (pipe_command != NULL) {

            char* first_word = pipe_command;

            while (*first_word && isspace((unsigned char)*first_word)) {
                first_word++;
            }

 
            if (strncmp(first_word, "log", 3) == 0 && (isspace((unsigned char)first_word[3]) || first_word[3] == '\0')) {

                return;
            }

          
            pipe_command = strtok_r(NULL, "|", &saveptr_pipe);
        }


        sequential_command = strtok_r(NULL, ";", &saveptr_semicolon);
    }
    
    
    char filepath[PATH_MAX];
    get_history_filepath(filepath, sizeof(filepath));
    
    char temp_history[15][1024];
    int count = 0;

    FILE *file = fopen(filepath, "r");
    if (file != NULL) {
        while (count < 15 && fgets(temp_history[count], 1024, file)) {
            temp_history[count][strcspn(temp_history[count], "\n")] = 0;
            if (strlen(temp_history[count]) > 0) {
                count++;
            }
        }
        fclose(file);
    }
    
    if (count > 0 && strcmp(temp_history[count - 1], command_copy) == 0) {
        return; 
    }

    file = fopen(filepath, "w");
    if (file == NULL) {
        perror("Could not write to history");
        return;
    }

    int start_index = 0;
    if (count == 15) {
        start_index = 1;
    }
    
    for (int i = start_index; i < count; i++) {
        fprintf(file, "%s\n", temp_history[i]);
    }

    fprintf(file, "%s\n", command_copy);
    fclose(file);
}

void parse_log() {
    char filepath[1024];
    get_history_filepath(filepath, sizeof(filepath));

    next_token();


    // log with no arguments
    if (current_token.type == end || current_token.type == semicolon) {
        FILE *file = fopen(filepath, "r");
        if (file == NULL) return;

        char line[1024];
        while (fgets(line, sizeof(line), file)) {
            line[strcspn(line, "\n")] = 0;
            if (strlen(line) > 0) {
                printf("%s\n", line);
            } 
        }
        fclose(file);
        return;
    }


    // case 2 log purge 

    if (current_token.type == name && strcmp(current_token.text, "purge") == 0) {
        fclose(fopen(filepath, "w"));
        printf("History purged.\n");
        return;
    }


    // case 3: log execute  

    if (current_token.type == name && strcmp(current_token.text, "execute") == 0) {
        next_token();
        if (current_token.type != name) {
            printf("log: execute requires an index.\n");
            return;
        }

        int user_index = atoi(current_token.text);
        
        // We must read the file into memory to find the command by index.
        char temp_history[15][1024];
        int count = 0;
        FILE *file = fopen(filepath, "r");
        if (file != NULL) {
            while (count < 15 && fgets(temp_history[count], 1024, file)) {
                temp_history[count][strcspn(temp_history[count], "\n")] = 0;
                count++;
            }
            fclose(file);
        }

        // We check if the user's index (1-based) is valid for the number of commands we found.
        if (user_index <= 0 || user_index > count) {
            printf("log: invalid history index.\n");
            return;
        }
        

        int internal_index = count - user_index;
        
        char command_to_run[1024];
        strcpy(command_to_run, temp_history[internal_index]);
        
        // This line passes the retrieved command back to your main processing engine.
        
        process_command(command_to_run);
        return;
    }

    // If no case matches, the argument is invalid.
    printf("log: invalid argument '%s'. Usage: log [purge | execute <index>]\n", current_token.text);
}





int is_builtin(const char *cmd) {
    return (
        strcmp(cmd, "hop") == 0  ||
        strcmp(cmd, "reveal") == 0 ||
        strcmp(cmd, "log") == 0 ||
        strcmp(cmd, "activities") == 0 ||
        strcmp(cmd, "ping") == 0 ||
        strcmp(cmd, "exit") == 0
    );
}












void reveal_from_args(char *args[]) {
    bool a_flag = false, l_flag = false;
    const char *path_arg = ".";
    int i = 1;


    while (args[i] && args[i][0] == '-' && args[i][1] != '\0') {
        for (int j = 1; args[i][j] != '\0'; ++j) {
            char c = args[i][j];
            if (c == 'a') a_flag = true;
            else if (c == 'l') l_flag = true;
            else {
                printf("reveal: invalid option -- '%c'\n", c);
                return;
            }
        }
        ++i;
    }


    if (args[i] == NULL) {
       
        path_arg = ".";
    } else {

        if (args[i+1] != NULL) {
 
            printf("reveal: Invalid Syntax!\n");
            return;
        }

        if (strcmp(args[i], "~") == 0) {
            path_arg = shell_home_path;
        } else if (strcmp(args[i], "-") == 0) {
            if (strlen(prev_wd) == 0) {
                printf("No such directory!\n");
                return;
            } else {
                path_arg = prev_wd;
            }
        } else {
            path_arg = args[i];
        }
    }


    reveal_cmd(path_arg, a_flag, l_flag);
}

void hop_from_args(char *args[]) {
    if (args[1] == NULL) {
        hop_home();
        return;
    }
    int i = 1;
    while (args[i]) {
        if (strcmp(args[i], "~") == 0) {
            hop_home();
        } else if (strcmp(args[i], "-") == 0) {
            hop_prev();
        } else {
            hop_to(args[i]);
        }
        ++i;
    }
}

void echo_from_args(char *args[]) {
    if (args[1] == NULL) {
        printf("\n");
        return;
    }
    for (int i = 1; args[i] != NULL; ++i) {
        if (i > 1) printf(" ");
        printf("%s", args[i]);
    }
    printf("\n");
}

void log_from_args(char *args[]) {
    char filepath[PATH_MAX];
    get_history_filepath(filepath, sizeof(filepath));

    
    if (args[1] == NULL) {
        FILE *file = fopen(filepath, "r");
        if (file == NULL) return;
        char line[1024];
        while (fgets(line, sizeof(line), file)) {
            line[strcspn(line, "\n")] = 0;
            if (strlen(line) > 0) printf("%s\n", line);
        }
        fclose(file);
        return;
    }

    if (strcmp(args[1], "purge") == 0) {
        fclose(fopen(filepath, "w"));
        printf("History purged.\n");
        return;
    }

    if (strcmp(args[1], "execute") == 0) {
        if (args[2] == NULL) {
            printf("log: execute requires an index.\n");
            return;
        }
        int user_index = atoi(args[2]);
        if (user_index <= 0) {
            printf("log: invalid history index.\n");
            return;
        }


        char temp_history[15][1024];
        int count = 0;
        FILE *file = fopen(filepath, "r");
        if (file != NULL) {
            char line[1024];
            while (count < 15 && fgets(line, sizeof(line), file)) {
                line[strcspn(line, "\n")] = 0;
                if (strlen(line) == 0) continue; // skip blank lines
                strncpy(temp_history[count], line, sizeof(temp_history[count]) - 1);
                temp_history[count][sizeof(temp_history[count]) - 1] = '\0';
                count++;
            }
            fclose(file);
        }


        if (user_index > count) {
            printf("log: invalid history index.\n");
            return;
        }

        // internal_index: 0 = oldest, count-1 = newest
        int internal_index = count - user_index;
        if (internal_index < 0 || internal_index >= count) {
            printf("log: invalid history index.\n");
            return;
        }

        char command_to_run[1024];
        strncpy(command_to_run, temp_history[internal_index], sizeof(command_to_run)-1);
        command_to_run[sizeof(command_to_run)-1] = '\0';


        execute_pipeline(command_to_run);
        return;
    }

    printf("log: invalid argument '%s'. Usage: log [purge | execute <index>]\n", args[1]);
}



void activities_cmd(void);
void ping_cmd(char *args[]);

// Updated run_builtin_redirection: accepts either a command name (command!=NULL) or args[]
void run_builtin_redirection(char* command, char *args[], char *input_file, char *output_file, int append_mode) {
    int saved_stdin  = dup(STDIN_FILENO);
    int saved_stdout = dup(STDOUT_FILENO);
    if (saved_stdin < 0 || saved_stdout < 0) {
        // if dup fails, try to continue but avoid corrupting fds
    }

    if (input_file != NULL) {
        int in_fd = open(input_file, O_RDONLY);
        if (in_fd < 0) {
            printf("No such file or directory\n");
            fflush(stdout);
            if (saved_stdin >= 0) { dup2(saved_stdin, STDIN_FILENO); close(saved_stdin); }
            if (saved_stdout >= 0) { dup2(saved_stdout, STDOUT_FILENO); close(saved_stdout); }
            return;
        }
        dup2(in_fd, STDIN_FILENO);
        close(in_fd);
    }

    if (output_file != NULL) {
        int flags = O_WRONLY | O_CREAT | (append_mode ? O_APPEND : O_TRUNC);
        int out_fd = open(output_file, flags, 0644);
        if (out_fd < 0) {
            printf("Unable to create file for writing\n");
            fflush(stdout);
            if (saved_stdin >= 0) { dup2(saved_stdin, STDIN_FILENO); close(saved_stdin); }
            if (saved_stdout >= 0) { dup2(saved_stdout, STDOUT_FILENO); close(saved_stdout); }
            return;
        }
        dup2(out_fd, STDOUT_FILENO);
        close(out_fd);
    }

    const char *cmd = command ? command : (args ? args[0] : NULL);

    if (cmd == NULL) {
        // nothing to run
    } else if (strcmp(cmd, "hop") == 0) {
        if (args) hop_from_args(args); else parse_hop();
    } else if (strcmp(cmd, "reveal") == 0) {
        if (args) reveal_from_args(args); else parse_reveal();
    } else if (cmd && strcmp(cmd, "ping") == 0) {
        ping_cmd(args);
    } else if (strcmp(cmd, "log") == 0) {
        if (args) log_from_args(args); else parse_log();
    } else if (args && strcmp(args[0], "activities") == 0) {
        activities_cmd();
    } else if (strcmp(cmd, "echo") == 0) {
        if (args) echo_from_args(args); else {
            // fallback: simple lexer-based echo (if you have one), else nothing
            printf("\n");
        }
    } else {
        // unknown builtin name - nothing
    }

    // restore
    if (saved_stdin >= 0) { dup2(saved_stdin, STDIN_FILENO); close(saved_stdin); }
    if (saved_stdout >= 0) { dup2(saved_stdout, STDOUT_FILENO); close(saved_stdout); }
}








/* return the index in jobs[] for the given child pid, or -1 if not found */
static int find_job_index_by_pid(pid_t pid) {
    if (pid <= 0) return -1;
    for (int i = 0; i < job_count; ++i) {
        if (jobs[i].pid == pid) return i;
    }
    return -1;
}






/* add job to table, returns 0 on success, -1 on failure */
static int add_job(pid_t pid, const char *cmdline) {
    if (job_count >= MAX_JOBS) return -1;
    jobs[job_count].job_num = next_job_num++;
    jobs[job_count].pid = pid;
    jobs[job_count].cmdline = strdup(cmdline ? cmdline : "");
    jobs[job_count].state = JOB_RUNNING;
    job_count++;
    return job_count - 1;
}




/* remove job at index i (0 <= i < job_count) */
static void remove_job_by_index(int i) {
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












// execute_pipeline: run a full pipeline line (may be a single command too)
void execute_pipeline(const char *line) {
    if (!line) return;

    char buf[4096];
    strncpy(buf, line, sizeof(buf)-1);
    buf[sizeof(buf)-1] = '\0';

    // 1) split into segments by '|'
    char *segments[128];
    int n = 0;
    char *saveptr1;
    char *s = strtok_r(buf, "|", &saveptr1);
    while (s && n < 128) {
        while (*s == ' ' || *s == '\t') s++;
        char *end = s + strlen(s) - 1;
        while (end > s && (*end == ' ' || *end == '\t' || *end == '\n' || *end == '\r')) { *end = '\0'; end--; }
        segments[n++] = s;
        s = strtok_r(NULL, "|", &saveptr1);
    }
    if (n == 0) return;

    // 2) parse each segment into args[], input_file, output_file, append_mode
    char **args_arr[128];
    char *input_file[128];
    char *output_file[128];
    int append_mode[128];
    int invalid[128];

    for (int i = 0; i < n; ++i) {
        input_file[i] = NULL;
        output_file[i] = NULL;
        append_mode[i] = 0;
        invalid[i] = 0;

        char tmp[1024];
        strncpy(tmp, segments[i], sizeof(tmp)-1);
        tmp[sizeof(tmp)-1] = '\0';

        char *saveptr2;
        char *tok = strtok_r(tmp, " \t\n", &saveptr2);

        // temporary list of tokens for this segment
        char *alist[2048];
        int ai = 0;

        while (tok) {
            tok[strcspn(tok, "\r\n")] = '\0';
            trim_inplace(tok);

            if (strcmp(tok, "<") == 0) {
                tok = strtok_r(NULL, " \t\n", &saveptr2);
                if (!tok) { printf("No such file or directory\n"); invalid[i] = 1; break; }
                tok[strcspn(tok, "\r\n")] = '\0';
                trim_inplace(tok);
                int fd = open(tok, O_RDONLY);
                if (fd < 0) { printf("No such file or directory\n"); invalid[i] = 1; break; }
                close(fd);
                input_file[i] = strdup(tok);
            } else if (strcmp(tok, ">") == 0) {
                tok = strtok_r(NULL, " \t\n", &saveptr2);
                if (!tok) { printf("Unable to create file for writing\n"); invalid[i] = 1; break; }
                tok[strcspn(tok, "\r\n")] = '\0';
                trim_inplace(tok);
                int fd = open(tok, O_WRONLY | O_CREAT | O_TRUNC, 0644);
                if (fd < 0) { printf("Unable to create file for writing\n"); invalid[i] = 1; break; }
                close(fd);
                output_file[i] = strdup(tok);
                append_mode[i] = 0;
            } else if (strcmp(tok, ">>") == 0) {
                tok = strtok_r(NULL, " \t\n", &saveptr2);
                if (!tok) { printf("Unable to create file for writing\n"); invalid[i] = 1; break; }
                tok[strcspn(tok, "\r\n")] = '\0';
                trim_inplace(tok);
                int fd = open(tok, O_WRONLY | O_CREAT | O_APPEND, 0644);
                if (fd < 0) { printf("Unable to create file for writing\n"); invalid[i] = 1; break; }
                close(fd);
                output_file[i] = strdup(tok);
                append_mode[i] = 1;
            } else {
                alist[ai++] = strdup(tok);
            }
            tok = strtok_r(NULL, " \t\n", &saveptr2);
        }
        alist[ai] = NULL;

        // move tokens to heap-allocated argv array
        args_arr[i] = malloc((ai + 1) * sizeof(char *));
        for (int k = 0; k <= ai; ++k) {
            args_arr[i][k] = (alist[k] ? alist[k] : NULL);
        }
    }



  
    if (n == 1 && args_arr[0][0] != NULL && is_builtin(args_arr[0][0])) {
        const char *cmd = args_arr[0][0];


        if (strcmp(cmd, "hop") == 0) {
            run_builtin_redirection(NULL, args_arr[0], input_file[0], output_file[0], append_mode[0]);
        } 

        else if (strcmp(cmd, "exit") == 0) {
            printf("logout\n");
            exit(0);
        }
        

        for (int k=0; args_arr[0][k] != NULL; ++k) free(args_arr[0][k]);
        free(args_arr[0]);
        if (input_file[0]) free(input_file[0]);
        if (output_file[0]) free(output_file[0]);
        

        return;
        
    }




   
    int pipes[128][2];
    for (int i = 0; i < n - 1; ++i) {
        if (pipe(pipes[i]) < 0) { perror("pipe"); pipes[i][0] = pipes[i][1] = -1; }
    }

    
    pid_t pids[128];
    for (int i = 0; i < n; ++i) {
        pid_t pid = fork();
        if (pid < 0) { perror("fork"); pids[i] = -1; continue; }

        if (pid == 0) {
            // ---- child ----
            if (args_arr[i][0]) {
                fprintf(stderr, "DEBUG: pipeline seg %d cmd token = '%s'\n", i, args_arr[i][0]);
                fflush(stderr);
            }

            signal(SIGINT, SIG_DFL);
            signal(SIGTSTP, SIG_DFL);
            signal(SIGQUIT, SIG_DFL);

            if (invalid[i]) _exit(1);


            if (input_file[i] != NULL) {
                int fd = open(input_file[i], O_RDONLY);
                if (fd < 0) { printf("No such file or directory\n"); fflush(stdout); _exit(1); }
                dup2(fd, STDIN_FILENO);
                close(fd);
            } else if (i > 0) {
                if (pipes[i-1][0] >= 0) dup2(pipes[i-1][0], STDIN_FILENO);
            }


            if (output_file[i] != NULL) {
                int flags = O_WRONLY | O_CREAT | (append_mode[i] ? O_APPEND : O_TRUNC);
                int fd = open(output_file[i], flags, 0644);
                if (fd < 0) { printf("Unable to create file for writing\n"); fflush(stdout); _exit(1); }
                dup2(fd, STDOUT_FILENO);
                close(fd);
            } else if (i < n-1) {
                if (pipes[i][1] >= 0) dup2(pipes[i][1], STDOUT_FILENO);
            }

            // close all pipe fds in child
            for (int j = 0; j < n - 1; ++j) {
                if (pipes[j][0] >= 0) { close(pipes[j][0]); }
                if (pipes[j][1] >= 0) { close(pipes[j][1]); }
            }

            // builtin handling
            if (args_arr[i][0] && is_builtin(args_arr[i][0])) {
                const char *cmd = args_arr[i][0];

                // Special-case: "log execute N" -> replace this child with the saved command
                if (strcmp(cmd, "log") == 0 && args_arr[i][1] && strcmp(args_arr[i][1], "execute") == 0) {
                    if (!args_arr[i][2]) {
                        printf("log: execute requires an index.\n");
                        fflush(stdout);
                        _exit(1);
                    }
                    int user_index = atoi(args_arr[i][2]);
                    if (user_index <= 0) {
                        printf("log: invalid history index.\n");
                        fflush(stdout);
                        _exit(1);
                    }

                    // read history (up to 15 lines)
                    char filepath[PATH_MAX];
                    get_history_filepath(filepath, sizeof(filepath));
                    char temp_history[15][1024];
                    int count = 0;
                    FILE *file = fopen(filepath, "r");
                    if (file != NULL) {
                        char line[1024];
                        while (count < 15 && fgets(line, sizeof(line), file)) {
                            line[strcspn(line, "\n")] = 0;
                            if (strlen(line) == 0) continue;
                            strncpy(temp_history[count], line, sizeof(temp_history[count]) - 1);
                            temp_history[count][sizeof(temp_history[count]) - 1] = '\0';
                            count++;
                        }
                        fclose(file);
                    }

                    if (user_index > count) {
                        printf("log: invalid history index.\n");
                        fflush(stdout);
                        _exit(1);
                    }

                    int internal_index = count - user_index; // newest->oldest mapping
                    char *command_to_run = temp_history[internal_index];

                    // replace child with a shell that executes the saved command
                    execl("/bin/sh", "sh", "-c", command_to_run, (char *)NULL);
                    // if execl fails:
                    perror("execl");
                    _exit(127);
                }

                // non-execute builtins: run wrapper and exit
                if (strcmp(cmd, "reveal") == 0) {
                    reveal_from_args(args_arr[i]);
                } else if (strcmp(cmd, "hop") == 0) {
                    hop_from_args(args_arr[i]);
                } else if (strcmp(cmd, "log") == 0) {
                    log_from_args(args_arr[i]);
                } else if (strcmp(cmd, "echo") == 0) {
                    echo_from_args(args_arr[i]);
                }
                _exit(0);
            }

            // external command
            if (args_arr[i][0] == NULL) _exit(0);
            execvp(args_arr[i][0], args_arr[i]);
            // exec failed
            printf("Command not found!\n");
            fflush(stdout);
            _exit(1);
        } else {
            // ---- parent ----
            pids[i] = pid;

            // close pipe ends the parent doesn't need anymore
            if (i > 0) {
                if (pipes[i-1][0] >= 0) { close(pipes[i-1][0]); pipes[i-1][0] = -1; }
            }
            if (i < n-1) {
                if (pipes[i][1] >= 0) { close(pipes[i][1]); pipes[i][1] = -1; }
            }
        }
    }

    // 5) parent: close remaining pipe fds
    for (int j = 0; j < n - 1; ++j) {
        if (pipes[j][0] >= 0) close(pipes[j][0]);
        if (pipes[j][1] >= 0) close(pipes[j][1]);
    }

    // 6) wait for children
    for (int i = 0; i < n; ++i) {
        if (pids[i] > 0) {
            int status;
            waitpid(pids[i], &status, 0);
        }
    }

    // 7) cleanup duplicated strings
    for (int i = 0; i < n; ++i) {
        for (int k = 0; args_arr[i][k] != NULL; ++k) free(args_arr[i][k]);
        free(args_arr[i]);
        if (input_file[i]) free(input_file[i]);
        if (output_file[i]) free(output_file[i]);
    }
}







void process_command(char* command_string) {
    char *p = command_string;
    char *input_file = NULL;     // for input redirection 
    char *output_file = NULL;
    int append_mode = 0; // 0 => truncate (">"), 1 => append (">>")
    
    while (*p == ' ' || *p == '\t' || *p == '\n')
        p++;

    // If only whitespace or empty, just return (do nothing)
    if (*p == '\0') {
        return;
    }


    // if the command line contains a pipe, handle it with execute_pipeline
    if (strchr(command_string, '|') != NULL) {
        execute_pipeline(command_string);
        return;
    }
        
    char command_for_strtok[1024];
    strcpy(command_for_strtok, command_string);


    // --- If it's not a built-in, use strtok for external commands ---
    char *args[2048];
    int i = 0;
    char *token = strtok(command_for_strtok, " \t\n");

    while (token != NULL && i < 2047) {
      
        token[strcspn(token, "\r\n")] = '\0';
        


        if (strcmp(token, "<") == 0) {
            token = strtok(NULL, " \t\n"); // next token

            
            if (token == NULL) {
                printf("No such file or directory\n");
                input_file = NULL;
                break;
            }


            int fd = open(token, O_RDONLY);
            if (fd < 0) {
                printf("No such file or directory\n");
                return;  // don’t exec
            }
            close(fd);

            input_file = token;
        } else if (strcmp(token, ">") == 0) {
            token = strtok(NULL, " \t\n");    // next token

            if (token == NULL) {
                printf("Unable to create file for writing\n");
                fflush(stdout);
                i = 0;
                break;
            }

            int fd = open(token, O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (fd < 0) {
                printf("Unable to create file for writing\n");
                return;
            }
            close(fd);

            output_file = token;
            append_mode = 0;
        } else if (strcmp(token, ">>") == 0) {
            token = strtok(NULL, " \t\n");    // next token

            if (token == NULL) {
                printf("Unable to create file for writing\n");
                fflush(stdout);
                i = 0;
                break;
            }
            
            int fd = open(token, O_WRONLY | O_CREAT | O_APPEND, 0644);
            if (fd < 0) {
                printf("Unable to create file for writing\n");
                return;
            }
            close(fd);

            output_file = token;
            append_mode = 1;
        } else {
            args[i++] = token;
        }
        token = strtok(NULL, " \t\n");
        
    }

    args[i] = NULL;




    int background = 0;
    if (i > 0 && strcmp(args[i-1], "&") == 0) {
        background = 1;
        args[i-1] = NULL; // remove '&' from argv
    }




    // Check for the exit command.
    if (args[0] != NULL && strcmp(args[0], "exit") == 0) {

        exit(0);
    }

    if (args[0] == NULL) {
        return;
    } 
    
    if (background) {
        // provide a printable commandline to store (you can use original command string).
        launch_background(args, input_file, output_file, append_mode, command_string);
    } else {
        if (is_builtin(args[0])) {
            run_builtin_redirection(args[0], args, input_file, output_file, append_mode);
        } else {
            execute_command(args, input_file, output_file, append_mode);
        }
    } 
   

}












void process_sequential_commands(char* line) {

    char line_copy[4096];
    strncpy(line_copy, line, sizeof(line_copy) - 1);
    line_copy[sizeof(line_copy) - 1] = '\0';


    char* saveptr;

 
    char* command = strtok_r(line_copy, ";", &saveptr);


    while (command != NULL) {

        process_command(command);
        

        command = strtok_r(NULL, ";", &saveptr);
    }
}








   static const char *job_cmd_name(const char *cmdline) {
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



static int job_ptr_cmp(const void *a, const void *b) {
    const struct job * const *pa = (const struct job * const *)a;
    const struct job * const *pb = (const struct job * const *)b;
    const char *na = job_cmd_name((*pa)->cmdline);
    const char *nb = job_cmd_name((*pb)->cmdline);
    return strcmp(na, nb);
}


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

    // 2) Build an array of pointers to remaining jobs for sorting.
    struct job *ptrs[MAX_JOBS];
    int n = job_count;
    for (int i = 0; i < n; ++i) ptrs[i] = &jobs[i];

    // 3) Sort by command name (lexicographic).
    qsort(ptrs, n, sizeof(ptrs[0]), job_ptr_cmp);

    // 4) Print each entry in required format:
    //    [pid] : command_name - State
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










int main() {
    signal(SIGINT, SIG_IGN);
    signal(SIGTSTP, SIG_IGN);
    signal(SIGQUIT, SIG_IGN);
    

    char host_name[256];
    gethostname(host_name, 256);
    
// get uid gets the user's id number and-
// -getpwuid return an struct with info about the user including the name.
    struct passwd *user_info = getpwuid(getuid());
    char user_name[256];

    // ADD THIS CHECK
    if (user_info) {
        strcpy(user_name, user_info->pw_name);
    } else {
        // Provide a default name if the lookup fails
        strcpy(user_name, "user"); 
    }

    
    get_path(shell_home_path, sizeof(shell_home_path));


    while (1) {
        check_jobs();

        char cwd[1024];
        get_path(cwd, sizeof(cwd));

        // code to replace with tilde when necessary 
        char display_path[1024];
        if (strstr(cwd, shell_home_path) == cwd) {
            if (strcmp(cwd, shell_home_path) == 0) {
                strcpy(display_path, "~");
            } else {
                snprintf(display_path, sizeof(display_path), "~%s", cwd + strlen(shell_home_path));
            }
        } else {
            strcpy(display_path, cwd);
        }
        
        check_jobs();

        printf("<%s@%s:%s> ", user_name, host_name, display_path);

        fflush(stdout);

        char input[1024];
        if (fgets(input, sizeof(input), stdin) == NULL) {
            printf("logout\n");
            fflush(stdout);


            for (int i = 0; i < job_count; ++i) {

                kill(jobs[i].pid, SIGKILL);
            }
            // --- END OF NEW LOGIC ---

            break;
        }


        
        // Trim leading whitespace from the command to prevent saving
        // empty commands or commands that would fool the 'log' check.
        char *command = input;
        while(*command == ' ' || *command == '\t') {
            command++;
        }
        
        // If the command is empty after trimming, just show a new prompt.
        if (strlen(command) == 0) {
            continue;
        }

        // 3. Add the clean, original command to history BEFORE processing it.
        add_to_history(command);


        // call check_jobs() now (so results printed before parsing)
        check_jobs();


        process_sequential_commands(command);
        
    }

    return 0;
}