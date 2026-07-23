#include "../include/shell.h"

#define TOK_BUFSIZE 64
#define TOK_DELIM " \t\r\n\a"

// Helper function to expand environment variables ($VAR) and home directory (~)
static char *expand_token(char *token) {
    if (token[0] == '$') {
        // Expand $VAR
        char *env_val = getenv(token + 1); // Get string after '$'
        free(token);                       // Free the unexpanded token
        
        if (env_val != NULL) {
            char *expanded = malloc(strlen(env_val) + 1);
            strcpy(expanded, env_val);
            return expanded;
        } else {
            // Variable not found: return an empty string (like bash does)
            char *empty = malloc(1);
            empty[0] = '\0';
            return empty;
        }
    } else if (token[0] == '~') {
        // Expand ~ to $HOME
        char *home = getenv("HOME");
        if (home != NULL) {
            // Allocate space for HOME + the rest of the string (e.g., /Desktop)
            char *expanded = malloc(strlen(home) + strlen(token + 1) + 1);
            strcpy(expanded, home);
            strcat(expanded, token + 1);
            free(token);
            return expanded;
        }
    }
    
    return token; // Return unchanged if no expansion is needed
}

char *read_line(void) {
    char *line = NULL;
    size_t bufsize = 0; 

    if (getline(&line, &bufsize, stdin) == -1) {
        if (feof(stdin)) {
            printf("\n");
            exit(EXIT_SUCCESS); 
        } else {
            perror("harish: readline");
            exit(EXIT_FAILURE);
        }
    }
    return line;
}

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
                len = 2; 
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
            
            // --- EXPANSION HAPPENS HERE ---
            token = expand_token(token);
            
            // Only add the token if it's not empty (handles undefined $VARS cleanly)
            if (strlen(token) > 0) {
                tokens[position++] = token;
            } else {
                free(token);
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
    }

    tokens[position] = NULL; 
    return tokens;
}
