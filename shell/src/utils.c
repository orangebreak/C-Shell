#include "utils.h"

/* Global argument array */
char *args[2048];

void trim_inplace(char *s) {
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

void get_path(char * buffer, int size) {
    getcwd(buffer, size);
}

int cmpstr(const void *a, const void *b) {
    return strcmp(*(const char **)a, *(const char **)b);
}

int is_builtin(const char *cmd) {
    return (
        strcmp(cmd, "hop") == 0  ||
        strcmp(cmd, "reveal") == 0 ||
        strcmp(cmd, "log") == 0 ||
        strcmp(cmd, "activities") == 0 ||
        strcmp(cmd, "ping") == 0 ||
        strcmp(cmd, "exit") == 0 ||
        strcmp(cmd, "fg") == 0 ||
        strcmp(cmd, "bg") == 0
    );
}

