#include "builtin.h"
#include "tokenizer.h"
#include "history.h"
#include "jobs.h"
#include "fg_bg.h"

/* Global variables for directory tracking */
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
        } else if (current_token.type == dash) {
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






int cmpstr_case_insensitive(const void *a, const void *b) {
    const char *s1 = *(const char **)a;
    const char *s2 = *(const char **)b;
    return strcasecmp(s1, s2);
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

    qsort(file_list, count, sizeof(char*), cmpstr_case_insensitive);
    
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





// In shell/src/builtin.c

void hop_from_args(char *args[]) {
    if (args[1] == NULL) {
        hop_home();
        return;
    }
    int i = 1;
    // Corrected loop condition
    while (args[i]) { // <-- This is the fix!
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
    } else if (strcmp(cmd, "bg") == 0) {
    bg_cmd(args);
    } else if (strcmp(cmd, "fg") == 0) {
        fg_cmd(args);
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