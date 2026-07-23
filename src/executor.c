#include "../include/shell.h"

int execute(char **args) {
    if (args[0] == NULL) {
        // An empty command was entered
        return 1;
    }

    // --- Built-in Commands ---
    if (strcmp(args[0], "exit") == 0) {
        return 0; // Returning 0 breaks the REPL loop in main
    }

    if (strcmp(args[0], "help") == 0) {
        printf("harish - A simple custom shell\n");
        printf("Type program names and arguments, and hit enter.\n");
        printf("Built-in commands: cd, help, exit\n");
        return 1;
    }

    if (strcmp(args[0], "cd") == 0) {
        if (args[1] == NULL) {
            fprintf(stderr, "harish: expected argument to \"cd\"\n");
        } else {
            if (chdir(args[1]) != 0) {
                perror("harish");
            }
        }
        return 1;
    }

    // --- System Commands ---
    pid_t pid = fork();

    if (pid == 0) {
        // Child process: execute the program
        if (execvp(args[0], args) == -1) {
            perror("harish");
        }
        exit(EXIT_FAILURE);
    } else if (pid < 0) {
        // Error forking
        perror("harish");
    } else {
        // Parent process: wait for the child to complete
        int status;
        do {
            waitpid(pid, &status, WUNTRACED);
        } while (!WIFEXITED(status) && !WIFSIGNALED(status));
    }

    return 1;
}
