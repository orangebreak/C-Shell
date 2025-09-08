#include <stdio.h>
#include <unistd.h>
#include <sys/types.h>
#include <pwd.h>
#include <strings.h>
#include <limits.h>


void get_home(char* home_path) {

    char* temp = home_path;
    char* temp2;

    while (*temp != EOF) {
        if (*temp == '/') {
            temp2 = temp;
        }
        temp++;
    }
    temp2++;

    char home_name[1024];
    strcpy(home_name, temp2);
    printf("%s\n", home_name);
}


int main() {
    char home[1024];
    
    getcwd(home, 1024);

    get_home(home);
    
    
    return 0;
}






// void get_home(char* home_path, char* output) {

//     char* temp = home_path;
//     char* temp2 = home_path;

//     while (*temp != '\0') {
//         if (*temp == '/') {
//             temp2 = temp;
//         }
//         temp++;
//     }
//     if (*temp2 == '/')
//     temp2++;

//     strcpy(output, temp2);
// }


// void replace_with_tilde(char* cwd, char* home_folder_name) {
//     char* temp = strstr(cwd, home_folder_name);

//     while (*temp != '/') {
//         temp++;
//     }
//     temp++;

//     char buffer[1024];
//     strcpy(buffer, temp);
//     strcpy(cwd, "~/");
//     strcat(cwd, buffer);
// }