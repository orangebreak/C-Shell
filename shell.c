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







// --- New Data Structures for Background Job Management ---

// This structure defines our "job list". Each entry holds all the
// information we need to track a single background process.
#define MAX_JOBS 64
struct BackgroundJob {
    pid_t pid;                      // The Process ID of the child. This is how we track it.
    int job_id;                     // The simple job number we show to the user (e.g., [1], [2]).
    char command[1024];             // The original command string, for printing completion messages.
    bool is_running;                // A flag to know if this slot in the array is active.
};

// This is our global job list. It's an array of the structs we just defined.
struct BackgroundJob jobs[MAX_JOBS];

// This is a simple counter to generate unique job IDs ([1], [2], [3], ...).
int next_job_id = 1;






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
    // if (*src == '.' && *(src + 1) == '.') {
    //     current_token.type = d_period;
    //     strcpy(current_token.text, "..");
    //     src+=2;
    //     return;
    // } 
    // if (*src == '.') {
    //     current_token.type = period;
    //     strcpy(current_token.text, ".");
    //     src++;
    //     return;
    // } 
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

    char trimmed[1024];
    strcpy(trimmed, command);
    trimmed[strcspn(trimmed, "\n")] = '\0'; // Remove trailing newline

    if (strncmp(trimmed, "log",3) == 0 && (command[3] == ' ' || command[3] == '\0' || command[3] == '\n')) {
        return;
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
    
    if (count > 0 && strcmp(temp_history[count - 1], trimmed) == 0) {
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

    fprintf(file, "%s\n", command);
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
        
        // This line converts the user's 1-based, newest-to-oldest index
        // to a 0-based index for our temporary array.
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
        strcmp(cmd, "log") == 0
    );
}




// add these helpers

void reveal_from_args(char *args[]) {
    bool a_flag = false, l_flag = false;
    const char *path_arg = ".";
    int i = 1;

    // parse option flags: only treat tokens like "-la" as flags
    // If token is exactly "-" (single dash), it is NOT an option — it's the special "previous directory" token.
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

    // After flags, at most one argument (path) is allowed.
    // If there is more than one non-option argument, that's a syntax error.
    if (args[i] == NULL) {
        // no path argument, use current directory
        path_arg = ".";
    } else {
        // args[i] exists and is NOT an option (could be "~", "-", "." or a path)
        if (args[i+1] != NULL) {
            // more than one non-option argument => invalid syntax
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

    // Finally call the actual listing routine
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

        if (user_index <= 0 || user_index > count) {
            printf("log: invalid history index.\n");
            return;
        }

        int internal_index = count - user_index;
        char command_to_run[1024];
        strcpy(command_to_run, temp_history[internal_index]);
        process_command(command_to_run);
        return;
    }

    printf("log: invalid argument '%s'. Usage: log [purge | execute <index>]\n", args[1]);
}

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
    } else if (strcmp(cmd, "log") == 0) {
        if (args) log_from_args(args); else parse_log();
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









// execute_pipeline: run a full pipeline line (may be a single command too)
void execute_pipeline(const char *line) {
    if (!line) return;

    // 1) Split line into segments by '|'
    char buf[4096];
    strncpy(buf, line, sizeof(buf)-1);
    buf[sizeof(buf)-1] = '\0';

    char *segments[128];
    int n = 0;
    char *saveptr1;
    char *s = strtok_r(buf, "|", &saveptr1);
    while (s && n < 128) {
        // trim spaces
        while (*s == ' ' || *s == '\t') s++;
        char *end = s + strlen(s) - 1;
        while (end > s && (*end == ' ' || *end == '\t' || *end == '\n' || *end == '\r')) { *end = '\0'; end--; }
        segments[n++] = s;
        s = strtok_r(NULL, "|", &saveptr1);
    }
    if (n == 0) return;

    // 2) Parse each segment into args[], input_file, output_file, append_mode
    // We'll store copies (strdup) so children can use them.
    char **args_arr[128];
    char *input_file[128];
    char *output_file[128];
    int append_mode[128];
    int invalid[128]; // parse/validation error

    for (int i = 0; i < n; ++i) {
        input_file[i] = NULL;
        output_file[i] = NULL;
        append_mode[i] = 0;
        invalid[i] = 0;

        // temporary parse
        char tmp[1024];
        strncpy(tmp, segments[i], sizeof(tmp)-1);
        tmp[sizeof(tmp)-1] = '\0';
        char *saveptr2;
        char *tok = strtok_r(tmp, " \t\n", &saveptr2);

        // args list: build a dynamic array of char*
        char *alist[2048];
        int ai = 0;

        while (tok) {
            tok[strcspn(tok, "\r\n")] = '\0';
            if (strcmp(tok, "<") == 0) {
                tok = strtok_r(NULL, " \t\n", &saveptr2);
                if (!tok) { printf("No such file or directory\n"); invalid[i]=1; break; }
                tok[strcspn(tok, "\r\n")] = '\0';
                int fd = open(tok, O_RDONLY);
                if (fd < 0) { printf("No such file or directory\n"); invalid[i]=1; break; }
                close(fd);
                input_file[i] = strdup(tok);
            } else if (strcmp(tok, ">") == 0) {
                tok = strtok_r(NULL, " \t\n", &saveptr2);
                if (!tok) { printf("Unable to create file for writing\n"); invalid[i]=1; break; }
                tok[strcspn(tok, "\r\n")] = '\0';
                int fd = open(tok, O_WRONLY | O_CREAT | O_TRUNC, 0644);
                if (fd < 0) { printf("Unable to create file for writing\n"); invalid[i]=1; break; }
                close(fd);
                output_file[i] = strdup(tok);
                append_mode[i] = 0;
            } else if (strcmp(tok, ">>") == 0) {
                tok = strtok_r(NULL, " \t\n", &saveptr2);
                if (!tok) { printf("Unable to create file for writing\n"); invalid[i]=1; break; }
                tok[strcspn(tok, "\r\n")] = '\0';
                int fd = open(tok, O_WRONLY | O_CREAT | O_APPEND, 0644);
                if (fd < 0) { printf("Unable to create file for writing\n"); invalid[i]=1; break; }
                close(fd);
                output_file[i] = strdup(tok);
                append_mode[i] = 1;
            } else {
                alist[ai++] = strdup(tok); // keep a copy
            }
            tok = strtok_r(NULL, " \t\n", &saveptr2);
        }
        alist[ai] = NULL;
        // move to heap array
        args_arr[i] = malloc((ai+1) * sizeof(char*));
        for (int k=0;k<=ai;++k) args_arr[i][k] = (alist[k] ? alist[k] : NULL);
    }

    // 3) Create pipes: pipes[i] connects command i -> i+1, for i in 0..n-2
    int pipes[128][2];
    for (int i = 0; i < n-1; ++i) {
        if (pipe(pipes[i]) < 0) { perror("pipe"); pipes[i][0] = pipes[i][1] = -1; }
    }

    // 4) Fork children, set up redirections
    pid_t pids[128];
    for (int i = 0; i < n; ++i) {
        pid_t pid = fork();
        if (pid < 0) { perror("fork"); pids[i] = -1; continue; }
        if (pid == 0) {
            // ---- child ----
            signal(SIGINT, SIG_DFL);
            signal(SIGTSTP, SIG_DFL);
            signal(SIGQUIT, SIG_DFL);

            if (invalid[i]) _exit(1); // parse validation failed earlier

            // 4a) stdin: redirection or pipe from previous command
            if (input_file[i] != NULL) {
                int fd = open(input_file[i], O_RDONLY);
                if (fd < 0) { printf("No such file or directory\n"); fflush(stdout); _exit(1); }
                dup2(fd, STDIN_FILENO); close(fd);
            } else if (i > 0) {
                if (pipes[i-1][0] >= 0) { dup2(pipes[i-1][0], STDIN_FILENO); }
            }

            // 4b) stdout: redirection or pipe to next command
            if (output_file[i] != NULL) {
                int flags = O_WRONLY | O_CREAT | (append_mode[i] ? O_APPEND : O_TRUNC);
                int fd = open(output_file[i], flags, 0644);
                if (fd < 0) { printf("Unable to create file for writing\n"); fflush(stdout); _exit(1); }
                dup2(fd, STDOUT_FILENO); close(fd);
            } else if (i < n-1) {
                if (pipes[i][1] >= 0) { dup2(pipes[i][1], STDOUT_FILENO); }
            }

            // 4c) close all pipe fds in child
            for (int j=0;j<n-1;++j) {
                if (pipes[j][0] >= 0) close(pipes[j][0]);
                if (pipes[j][1] >= 0) close(pipes[j][1]);
            }

            // 4d) if builtin, run it here (child), then exit
            if (args_arr[i][0] && is_builtin(args_arr[i][0])) {
                const char *cmd = args_arr[i][0];
                if (strcmp(cmd, "reveal") == 0) reveal_from_args(args_arr[i]);
                else if (strcmp(cmd, "hop") == 0) hop_from_args(args_arr[i]);
                else if (strcmp(cmd, "log") == 0) log_from_args(args_arr[i]);
                else if (strcmp(cmd, "echo") == 0) echo_from_args(args_arr[i]);
                _exit(0);
            }

            // 4e) external command
            if (args_arr[i][0] == NULL) _exit(0);
            execvp(args_arr[i][0], args_arr[i]);
            // if execvp returns, it failed
            printf("Command not found!\n");
            fflush(stdout);
            _exit(1);
        } else {
            // ---- parent ----
            pids[i] = pid;
            // parent can continue to next iteration
        }
    }

    // 5) parent: close all pipe fds (no longer needed)
    for (int j=0;j<n-1;++j) {
        if (pipes[j][0] >= 0) close(pipes[j][0]);
        if (pipes[j][1] >= 0) close(pipes[j][1]);
    }

    // 6) wait for children to finish
    for (int i=0;i<n;++i) {
        if (pids[i] > 0) {
            int status;
            waitpid(pids[i], &status, 0);
        }
    }

    // 7) cleanup: free duplicated strings
    for (int i=0;i<n;++i) {
        for (int k=0; args_arr[i][k] != NULL; ++k) free(args_arr[i][k]);
        free(args_arr[i]);
        if (input_file[i]) free(input_file[i]);
        if (output_file[i]) free(output_file[i]);
    }
}










/**
 * NEW: This is the central "brain" of the shell. It replaces the logic
 * that was previously inside your main loop.
 */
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

    // Check for the exit command.
    if (args[0] != NULL && strcmp(args[0], "exit") == 0) {
        // We save history here before exiting.
        // save_history(); // You would create this function if needed.
        exit(0);
    }

    if (args[0] == NULL) {
        return;
    }
        
    else {
         // Execute any other command.
        if (is_builtin(args[0])) {
            run_builtin_redirection(args[0], args, input_file, output_file, append_mode);
        } else {
            execute_command(args, input_file, output_file, append_mode);
        }
    } 
   

}










/**
 * This is the new top-level command processor.
 * It handles sequential execution by splitting the input by semicolons.
 */
void process_sequential_commands(char* line) {
    // This line creates a modifiable copy of the user's input.
    // We need this because strtok_r, the function we use for splitting,
    // modifies the string it works on.
    char line_copy[4096];
    strncpy(line_copy, line, sizeof(line_copy) - 1);
    line_copy[sizeof(line_copy) - 1] = '\0';

    // This pointer is required by strtok_r to keep track of its position
    // as it splits the string.
    char* saveptr;

    // This is the first call to strtok_r. It finds the first command
    // before a semicolon and returns a pointer to it.
    char* command = strtok_r(line_copy, ";", &saveptr);

    // This loop continues as long as strtok_r can find more commands.
    while (command != NULL) {
        // This is the key step. We take each individual command chunk
        // (e.g., "ls -l < file.txt") and pass it to your existing
        // process_command function to be fully parsed and executed.
        // Your shell will wait for it to complete before continuing the loop.
        process_command(command);
        
        // This line gets the *next* command chunk after the last semicolon.
        // We call strtok_r with NULL to tell it to continue from where it left off.
        command = strtok_r(NULL, ";", &saveptr);
    }
}









/**
 * This function checks for any completed background processes without blocking.
 * It's often called a "reaper" because it cleans up "zombie" processes.
 */
void reap_background_jobs() {
    // This loop iterates through our entire job list.
    for (int i = 0; i < MAX_JOBS; i++) {
        // We only check the slots in our job list that are currently marked as running.
        if (jobs[i].is_running) {
            // This is the status variable where the OS will put information
            // about how the child process terminated.
            int status;

            // This is the key to the entire background process system.
            // `waitpid()` is like `wait()`, but it gives us more control.
            // Argument 1: jobs[i].pid - We are asking for the status of a SPECIFIC child.
            // Argument 2: &status - A pointer to our integer to store the exit status.
            // Argument 3: WNOHANG - This is a special flag. It tells waitpid:
            // "DO NOT WAIT". If the child is still running, return 0 immediately.
            // If the child HAS terminated, return its PID.
            pid_t result = waitpid(jobs[i].pid, &status, WNOHANG);

            // If `waitpid` returns 0, it means the child process is still running.
            // In that case, we do nothing and just move on to check the next job.
            if (result == 0) {
                continue;
            } 
            // If `waitpid` returns a positive number, it's the PID of the
            // child that has just completed.
            else if (result > 0) {
                // We have found a completed job.

                // WIFEXITED is a special macro that checks the 'status' integer.
                // It returns true if the child terminated normally (e.g., by calling exit()
                // or returning from main). It returns false if the child was killed by a signal.
                if (WIFEXITED(status)) {
                    // WEXITSTATUS gets the actual exit code (e.g., 0 for success).
                    // We don't need the code itself, just to know it was a normal exit.
                    printf("\n%s with pid %d exited normally\n", jobs[i].command, jobs[i].pid);
                } else {
                    // If WIFEXITED was false, the process terminated abnormally.
                    printf("\n%s with pid %d exited abnormally\n", jobs[i].command, jobs[i].pid);
                }
                
                // Now that the job is complete, we mark its slot in our array as free.
                jobs[i].is_running = false;
            } 
            // If waitpid returns -1, an error occurred (e.g., the process doesn't exist).
            // We can also mark the job as not running in this case.
            else {
                // This case is less common but good to handle.
                perror("waitpid");
                jobs[i].is_running = false;
            }
        }
    }
}











int main() {
    //printf("--- MY SHELL IS STARTING ---\n");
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
    
    // used this printf statements for deubgging
    // printf("user name: %s\n", user_name);
    // printf("host name: %s\n", host_name);

    
    get_path(shell_home_path, sizeof(shell_home_path));

    while (1) {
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
        


        printf("<%s@%s:%s> ", user_name, host_name, display_path);

        fflush(stdout);

        char input[1024];
        if (fgets(input, sizeof(input), stdin) == NULL) {
            printf("logout\n");
            fflush(stdout);
            break;
        }




        // --- THIS IS THE NEW LINE ---
        // Per the requirements, we check for any completed background jobs
        // right after the user provides input and before we do anything else.
        reap_background_jobs();





        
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

        process_sequential_commands(command);
        
    }

    return 0;
}