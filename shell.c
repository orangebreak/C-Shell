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
    } if (*src == '.' && *(src + 1) == '.') {
        current_token.type = d_period;
        strcpy(current_token.text, "..");
        src+=2;
        return;
    } if (*src == '.') {
        current_token.type = period;
        strcpy(current_token.text, ".");
        src++;
        return;
    } if (*src == '~') {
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
        } else if (current_token.type == d_period) {
            hop_parent();
        } else if (current_token.type == dash) {
            hop_prev();
        } else if (current_token.type == name) {
            hop_to(current_token.text);
        } else if (current_token.type == period) {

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
        printf("reveal: too many arguments\n");
        return;
    }

    reveal_cmd(path_arg, a_flag, l_flag);
}

void execute_command(char *args[]) {
    if (args[0] == NULL) {
        return;
    }

    pid_t pid = fork();

    if (pid < 0) {
        perror("fork failed.");
        exit(1);
    } else if (pid == 0) {
        if (execvp(args[0], args) < 0) {
            perror(args[0]);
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




/**
 * NEW: This is the central "brain" of the shell. It replaces the logic
 * that was previously inside your main loop.
 */
void process_command(char* command_string) {
    // We create two copies of the input string.
    // One for your custom parser, and one for strtok, so they don't interfere.
    char command_for_custom_parser[1024];
    strcpy(command_for_custom_parser, command_string);
    
    char command_for_strtok[1024];
    strcpy(command_for_strtok, command_string);

    // --- Part 1: Use your custom parser to identify built-in commands ---
    src = command_for_custom_parser;
    next_token();
    
    if (current_token.type == hop) {
        parse_hop();
    } else if (current_token.type == reveal) {
        parse_reveal();
    } else if (current_token.type == log) {
        parse_log();
    } else {
        // --- Part 2: If it's not a built-in, use strtok for external commands ---
        char *args[2048];
        int i = 0;
        char *token = strtok(command_for_strtok, " \t\n");

        while (token != NULL && i < 2047) {
            args[i++] = token;
            token = strtok(NULL, " \t\n");
        }
        args[i] = NULL;

        // Check for the exit command.
        if (args[0] != NULL && strcmp(args[0], "exit") == 0) {
            // We save history here before exiting.
            // save_history(); // You would create this function if needed.
            exit(0);
        }
        
        // Execute any other command.
        if(args[0] != NULL) {
            execute_command(args);
        }
    }
}

int main() {
    char host_name[256];

    

    gethostname(host_name, 256);
    

    struct passwd *user_info = getpwuid(getuid()); // get uid gets the user's id number and-
                                                    // -getpwuid return an struct with info about the user including the name.
    
    char user_name[256];
    strcpy(user_name, user_info->pw_name);
    printf("user name: %s\n", user_name);
    printf("host name: %s\n", host_name);

    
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
        


        printf("%s@%s:%s ", user_name, host_name, display_path);

        char input[1024];
        if (fgets(input, sizeof(input), stdin) == NULL) {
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

        process_command(command);
        
    }

    return 0;
}