#include "shell.h"
#include "utils.h"
#include "builtin.h"
#include "jobs.h"
#include "pipeline.h"
#include "history.h"

int main() {
    signal(SIGINT, SIG_IGN);
    signal(SIGTSTP, SIG_IGN);
    signal(SIGQUIT, SIG_IGN);
    
    char host_name[256];
    gethostname(host_name, 256);
    
    // get uid gets the user's id number and
    // getpwuid return an struct with info about the user including the name.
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
    

            break;
        }


        char *command = input;
        while(*command == ' ' || *command == '\t') {
            command++;
        }
        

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