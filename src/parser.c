#include "../include/shell.h"

#define TOK_BUFSIZE 64
#define TOK_DELIM " \t\r\n\a"

// Read a single line of input from stdin
char *read_line(void) {
    char *line = NULL;
    size_t bufsize = 0; // getline will allocate the buffer

    if (getline(&line, &bufsize, stdin) == -1) {
        if (feof(stdin)) {
            exit(EXIT_SUCCESS); // Handle EOF (Ctrl+D)
        } else {
            perror("readline");
            exit(EXIT_FAILURE);
        }
    }
    return line;
}

// Split the line into a null-terminated array of tokens
char **split_line(char *line) {
    int bufsize = TOK_BUFSIZE;
    int position = 0;
    char **tokens = malloc(bufsize * sizeof(char*));

    if (!tokens) {
        fprintf(stderr, "harish: allocation error\n");
        exit(EXIT_FAILURE);
    }

    char *read_ptr = line;

    while (*read_ptr != '\0') {
        // Skip whitespace
        while (*read_ptr != '\0' && strchr(TOK_DELIM, *read_ptr)) {
            read_ptr++;
        }
        if (*read_ptr == '\0') break;

        // Handle operators (|, >>, >, <, &, &&, ||) as distinct tokens
        if (*read_ptr == '|' || *read_ptr == '>' || *read_ptr == '<' || *read_ptr == '&') {
            int len = 1;
            if ((*read_ptr == '>' && *(read_ptr + 1) == '>') ||
                (*read_ptr == '&' && *(read_ptr + 1) == '&') ||
                (*read_ptr == '|' && *(read_ptr + 1) == '|')) {
                len = 2; // Handle '>>', '&&', '||'
            }
            char *op = malloc(len + 1);
            strncpy(op, read_ptr, len);
            op[len] = '\0';
            tokens[position++] = op;
            read_ptr += len;
        } else {
            // Standard word token
            char *start = read_ptr;
            while (*read_ptr != '\0' && !strchr(TOK_DELIM, *read_ptr) &&
                   *read_ptr != '|' && *read_ptr != '>' && *read_ptr != '<' && *read_ptr != '&') {
                read_ptr++;
            }
            int len = read_ptr - start;
            char *token = malloc(len + 1);
            strncpy(token, start, len);
            token[len] = '\0';
            tokens[position++] = token;
        }

        if (position >= bufsize) {
            bufsize += TOK_BUFSIZE;
            tokens = realloc(tokens, bufsize * sizeof(char*));
            if (!tokens) {
                fprintf(stderr, "harish: allocation error\n");
                exit(EXIT_FAILURE);
            }
        }
    }

    tokens[position] = NULL;
    return tokens;
}
