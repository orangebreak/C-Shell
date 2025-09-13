#include "pipeline.h"
#include "builtin.h"
#include "jobs.h"
#include "history.h"
#include "utils.h"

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
   
        trim_inplace(s); 
        if (strlen(s) == 0) {
            printf("Invalid Syntax!\n");
            fflush(stdout);
            return; 
        }

        while (*s == ' ' || *s == '\t') s++;
        char *end = s + strlen(s) - 1;
        while (end > s && (*end == ' ' || *end == '\t' || *end == '\n' || *end == '\r')) { *end = '\0'; end--; }
        segments[n++] = s;
        s = strtok_r(NULL, "|", &saveptr1);
    }
    if (n == 0) return;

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
                fflush(stderr);
            }

            signal(SIGINT, SIG_DFL);
            signal(SIGTSTP, SIG_DFL);
            signal(SIGQUIT, SIG_DFL);

            if (invalid[i]) _exit(1);

            // stdin: either redirected from file or from previous pipe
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

          
            for (int j = 0; j < n - 1; ++j) {
                if (pipes[j][0] >= 0) { close(pipes[j][0]); }
                if (pipes[j][1] >= 0) { close(pipes[j][1]); }
            }

      
            if (args_arr[i][0] && is_builtin(args_arr[i][0])) {
                const char *cmd = args_arr[i][0];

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
           
            pids[i] = pid;

  
            if (i > 0) {
                if (pipes[i-1][0] >= 0) { close(pipes[i-1][0]); pipes[i-1][0] = -1; }
            }
            if (i < n-1) {
                if (pipes[i][1] >= 0) { close(pipes[i][1]); pipes[i][1] = -1; }
            }
        }
    }

  
    for (int j = 0; j < n - 1; ++j) {
        if (pipes[j][0] >= 0) close(pipes[j][0]);
        if (pipes[j][1] >= 0) close(pipes[j][1]);
    }


    for (int i = 0; i < n; ++i) {
        if (pids[i] > 0) {
            int status;
            waitpid(pids[i], &status, 0);
        }
    }

   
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

   
    if (*p == '\0') {
        return;
    }

    // Safeguard: if a pipe somehow gets here, send it to the pipeline handler.
    if (strchr(command_string, '|') != NULL) {
        execute_pipeline(command_string);
        return;
    }
        
    // Create a modifiable copy for strtok
    char command_for_strtok[1024];
    strcpy(command_for_strtok, command_string);

    // Tokenize the command string into arguments and handle redirection
    char *args[2048];
    int i = 0;
    char *token = strtok(command_for_strtok, " \t\n");
    int redirection_error = 0;

    while (token != NULL && i < 2047) {
        token[strcspn(token, "\r\n")] = '\0';

        if (strcmp(token, "<") == 0) {
            token = strtok(NULL, " \t\n");
            if (token == NULL) {
                printf("Invalid Syntax!\n");
                redirection_error = 1;
                break;
            }
            // Check if file is readable
            int fd = open(token, O_RDONLY);
            if (fd < 0) {
                printf("No such file or directory\n");
                redirection_error = 1;
                break;
            }
            close(fd);
            // Free previous input file if set, then update to the new one
            if (input_file) free(input_file);
            input_file = strdup(token);
        } else if (strcmp(token, ">") == 0 || strcmp(token, ">>") == 0) {
            int is_append = (strcmp(token, ">>") == 0);
            token = strtok(NULL, " \t\n");
            if (token == NULL) {
                printf("Invalid Syntax!\n");
                redirection_error = 1;
                break;
            }
            // Attempt to open the file for writing to check permissions
            int flags = O_WRONLY | O_CREAT | (is_append ? O_APPEND : O_TRUNC);
            int fd = open(token, flags, 0644);
            if (fd < 0) {
                printf("Unable to create file for writing\n");
                redirection_error = 1;
                break;
            }
            close(fd);
            // Free previous output file if set, then update to the new one
            if (output_file) free(output_file);
            output_file = strdup(token);
            append_mode = is_append;
        } else {
            args[i++] = token;
        }
        token = strtok(NULL, " \t\n");
    }
    args[i] = NULL;

    // If a redirection error occurred, clean up and stop.
    if (redirection_error) {
        if (input_file) free(input_file);
        if (output_file) free(output_file);
        return;
    }

    // If there are no arguments (e.g., just redirection), do nothing.
    if (args[0] == NULL) {
        if (input_file) free(input_file);
        if (output_file) free(output_file);
        return;
    }
    
    // Handle the 'exit' command
    if (strcmp(args[0], "exit") == 0) {
        if (input_file) free(input_file);
        if (output_file) free(output_file);
        printf("logout\n");
        exit(0);
    }
    
    // Execute built-in or external command
    if (is_builtin(args[0])) {
        run_builtin_redirection(args[0], args, input_file, output_file, append_mode);
    } else {
        execute_command(args, input_file, output_file, append_mode);
    }

    // Clean up memory
    if (input_file) free(input_file);
    if (output_file) free(output_file);
}



void process_sequential_commands(char* line) {
    
    char command_copy[4096];
    strncpy(command_copy, line, sizeof(command_copy) - 1);
    command_copy[sizeof(command_copy) - 1] = '\0';

    char *current_command_start = command_copy;
    char *p = command_copy;

    while (*p) {
        if (*p == ';' || *p == '&') {
            // We found a command terminator
            int is_background = (*p == '&');
            *p = '\0'; // Null-terminate the current command string

            trim_inplace(current_command_start);
            if (strlen(current_command_start) > 0) {
                if (is_background) {
                    // This command should run in the background
                    char *args[2048];
                    char temp_cmd[1024];
                    strcpy(temp_cmd, current_command_start);
                    
                    int i = 0;
                    char *token = strtok(temp_cmd, " \t\n");
                    while (token != NULL) {
                        args[i++] = token;
                        token = strtok(NULL, " \t\n");
                    }
                    args[i] = NULL;
                    if (args[0] != NULL) {
                       launch_background(args, NULL, NULL, 0, current_command_start);
                    }
                } else {
                    // This is a regular foreground command
                    process_command(current_command_start);
                }
            }
            
            current_command_start = p + 1;
        }
        p++;
    }

    // Process any remaining command after the last terminator
    trim_inplace(current_command_start);
    if (strlen(current_command_start) > 0) {
        process_command(current_command_start);
    }
}






// void process_command(char* command_string) {
//     char *p = command_string;
//     char *input_file = NULL;     // for input redirection 
//     char *output_file = NULL;
//     int append_mode = 0; // 0 => truncate (">"), 1 => append (">>")
    
//     while (*p == ' ' || *p == '\t' || *p == '\n')
//         p++;

//     // If only whitespace or empty, just return (do nothing)
//     if (*p == '\0') {
//         return;
//     }

//     // if the command line contains a pipe, handle it with execute_pipeline
//     if (strchr(command_string, '|') != NULL) {
//         execute_pipeline(command_string);
//         return;
//     }
        
//     char command_for_strtok[1024];
//     strcpy(command_for_strtok, command_string);

//     // --- If it's not a built-in, use strtok for external commands ---
//     char *args[2048];
//     int i = 0;
//     char *token = strtok(command_for_strtok, " \t\n");

//     while (token != NULL && i < 2047) {
//         token[strcspn(token, "\r\n")] = '\0';

//         if (strcmp(token, "<") == 0) {
//             token = strtok(NULL, " \t\n"); // next token
            
//             if (token == NULL) {
//                 printf("No such file or directory\n");
//                 input_file = NULL;
//                 break;
//             }

//             int fd = open(token, O_RDONLY);
//             if (fd < 0) {
//                 printf("No such file or directory\n");
//                 return;  // don't exec
//             }
//             close(fd);

//             input_file = token;
//         } else if (strcmp(token, ">") == 0) {
//             token = strtok(NULL, " \t\n");    // next token

//             if (token == NULL) {
//                 printf("Unable to create file for writing\n");
//                 fflush(stdout);
//                 i = 0;
//                 break;
//             }

//             int fd = open(token, O_WRONLY | O_CREAT | O_TRUNC, 0644);
//             if (fd < 0) {
//                 printf("Unable to create file for writing\n");
//                 return;
//             }
//             close(fd);

//             output_file = token;
//             append_mode = 0;
//         } else if (strcmp(token, ">>") == 0) {
//             token = strtok(NULL, " \t\n");    // next token

//             if (token == NULL) {
//                 printf("Unable to create file for writing\n");
//                 fflush(stdout);
//                 i = 0;
//                 break;
//             }
            
//             int fd = open(token, O_WRONLY | O_CREAT | O_APPEND, 0644);
//             if (fd < 0) {
//                 printf("Unable to create file for writing\n");
//                 return;
//             }
//             close(fd);

//             output_file = token;
//             append_mode = 1;
//         } else {
//             args[i++] = token;
//         }
//         token = strtok(NULL, " \t\n");
//     }

//     args[i] = NULL;

//     int background = 0;
//     if (i > 0 && strcmp(args[i-1], "&") == 0) {
//         background = 1;
//         args[i-1] = NULL; 
//     }

//     if (args[0] != NULL && strcmp(args[0], "exit") == 0) {
//         exit(0);
//     }

//     if (args[0] == NULL) {
//         return;
//     } 
    
//     if (background) {
//         // provide a printable commandline to store (you can use original command string).
//         launch_background(args, input_file, output_file, append_mode, command_string);
//     } else {
//         if (is_builtin(args[0])) {
//             run_builtin_redirection(args[0], args, input_file, output_file, append_mode);
//         } else {
//             execute_command(args, input_file, output_file, append_mode);
//         }
//     } 
// }






// void process_sequential_commands(char* line) {
//     // This line creates a modifiable copy of the user's input.
//     // We need this because strtok_r, the function we use for splitting,
//     // modifies the string it works on.
//     char line_copy[4096];
//     strncpy(line_copy, line, sizeof(line_copy) - 1);
//     line_copy[sizeof(line_copy) - 1] = '\0';

//     // This pointer is required by strtok_r to keep track of its position
//     // as it splits the string.
//     char* saveptr;

//     // This is the first call to strtok_r. It finds the first command
//     // before a semicolon and returns a pointer to it.
//     char* command = strtok_r(line_copy, ";", &saveptr);

//     // This loop continues as long as strtok_r can find more commands.
//     while (command != NULL) {
//         // This is the key step. We take each individual command chunk
//         // (e.g., "ls -l < file.txt") and pass it to your existing
//         // process_command function to be fully parsed and executed.
//         // Your shell will wait for it to complete before continuing the loop.
//         process_command(command);
        
//         // This line gets the *next* command chunk after the last semicolon.
//         // We call strtok_r with NULL to tell it to continue from where it left off.
//         command = strtok_r(NULL, ";", &saveptr);
//     }
// }



