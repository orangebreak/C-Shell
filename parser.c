#include <stdio.h>
#include <stdlib.h>
#include <string.h>


enum token_type {
    name, pipe, ampersand, semicolon, gthen, lthen,
    ggthen, end
} ;

struct token {
    enum token_type type;
    char text[256];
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
        current_token.type = pipe;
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

    char buffer[256]; int i = 0;
    while (*src && *src != ' ' && *src != '\t' && *src != '\n' 
    && *src != '\r' && *src != '|' && *src != ';' && *src != '>' 
    && *src != '<') {
        buffer[i++] = *src++;
    }
    buffer[i] = '\0';
    if (i > 0) {
        current_token.type = name;
        strcpy(current_token.text, buffer);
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
    while (current_token.type == pipe) {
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

int main() {
    char input[1024];
    printf("Enter expression: ");
    fgets(input, sizeof(input), stdin);

    src = input;
    next_token();
    if (parse_shell_cmd() && current_token.type == end) {

    } else {
        printf("invalid\n");
    }

    return 0;
}