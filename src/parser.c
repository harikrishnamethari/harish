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
    char *token;

    if (!tokens) {
        fprintf(stderr, "harish: allocation error\n");
        exit(EXIT_FAILURE);
    }

    token = strtok(line, TOK_DELIM);
    while (token != NULL) {
        tokens[position] = token;
        position++;

        // Reallocate memory if we exceed the buffer size
        if (position >= bufsize) {
            bufsize += TOK_BUFSIZE;
            tokens = realloc(tokens, bufsize * sizeof(char*));
            if (!tokens) {
                fprintf(stderr, "harish: allocation error\n");
                exit(EXIT_FAILURE);
            }
        }
        token = strtok(NULL, TOK_DELIM);
    }
    tokens[position] = NULL; // execvp expects a null-terminated array
    return tokens;
}
