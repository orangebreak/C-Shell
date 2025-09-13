#include "history.h"
#include "tokenizer.h"
#include "pipeline.h"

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

void log_from_args(char *args[]) {
    char filepath[PATH_MAX];
    get_history_filepath(filepath, sizeof(filepath));

    // If no arguments: print the history (existing behavior)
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

        // Read up to 15 non-empty history lines, oldest -> newest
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